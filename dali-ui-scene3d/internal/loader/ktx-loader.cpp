/*
 * Copyright (c) 2026 Samsung Electronics Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 */

// CLASS HEADER
#include <dali-ui-scene3d/internal/loader/ktx-loader.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/adaptor-framework/file-stream.h>
#include <dali/integration-api/debug.h>
#include <dali/public-api/images/pixel-data.h>
#include <dali/public-api/images/pixel.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <ios>
#include <limits>
#include <locale>
#include <memory>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
namespace
{
// Khronos KTX 1.1 Specification: https://registry.khronos.org/KTX/specs/1.0/ktxspec.v1.html
constexpr uint8_t KTX_ID_HEAD[5]     = {0xABu, 0x4Bu, 0x54u, 0x58u, 0x20u};
constexpr uint8_t KTX_ID_TAIL[5]     = {0xBBu, 0x0Du, 0x0Au, 0x1Au, 0x0Au};
constexpr uint8_t KTX_VERSION_1_1[2] = {0x31u, 0x31u};
constexpr uint8_t KTX_VERSION_2_0[2] = {0x32u, 0x30u};

constexpr uint32_t KTX_ENDIANNESS_LITTLE = 0x04030201u;
constexpr uint32_t CUBEMAP_FACE_COUNT    = 6u;
constexpr uint32_t MAX_KTX_DIMENSION     = 8192u;
constexpr uint32_t MAX_KTX_MIPMAP_LEVELS = 16u;

struct KtxFileHeader
{
  uint8_t  identifier[12];
  uint32_t endianness;
  uint32_t glType;
  uint32_t glTypeSize;
  uint32_t glFormat;
  uint32_t glInternalFormat;
  uint32_t glBaseInternalFormat;
  uint32_t pixelWidth;
  uint32_t pixelHeight;
  uint32_t pixelDepth;
  uint32_t numberOfArrayElements;
  uint32_t numberOfFaces;
  uint32_t numberOfMipmapLevels;
  uint32_t bytesOfKeyValueData;

  bool IsIdentifierValid() const
  {
    return std::equal(std::begin(KTX_ID_HEAD), std::end(KTX_ID_HEAD), identifier) &&
           (std::equal(std::begin(KTX_VERSION_1_1), std::end(KTX_VERSION_1_1), identifier + sizeof(KTX_ID_HEAD)) ||
            std::equal(std::begin(KTX_VERSION_2_0), std::end(KTX_VERSION_2_0), identifier + sizeof(KTX_ID_HEAD))) &&
           std::equal(std::begin(KTX_ID_TAIL), std::end(KTX_ID_TAIL), identifier + sizeof(KTX_ID_HEAD) + sizeof(KTX_VERSION_1_1));
  }
};

static_assert(sizeof(KtxFileHeader) == 64u, "KtxFileHeader must match 64-byte KTX 1.1 header layout");

struct KtxFormatEntry
{
  uint32_t            glInternalFormat;
  Dali::Pixel::Format pixelFormat;
};

constexpr KtxFormatEntry KTX_FORMAT_TABLE[] = {
  // Uncompressed 8-bit / 16-bit formats
  {0x1906u, Dali::Pixel::A8},       // GL_ALPHA
  {0x803Cu, Dali::Pixel::A8},       // GL_ALPHA8
  {0x1909u, Dali::Pixel::L8},       // GL_LUMINANCE
  {0x8229u, Dali::Pixel::L8},       // GL_R8
  {0x190Au, Dali::Pixel::LA88},     // GL_LUMINANCE_ALPHA
  {0x822Bu, Dali::Pixel::LA88},     // GL_RG8
  {0x8D62u, Dali::Pixel::RGB565},   // GL_RGB565
  {0x8056u, Dali::Pixel::RGBA4444}, // GL_RGBA4
  {0x8057u, Dali::Pixel::RGBA5551}, // GL_RGB5_A1
  {0x1907u, Dali::Pixel::RGB888},   // GL_RGB
  {0x8051u, Dali::Pixel::RGB888},   // GL_RGB8
  {0x8C41u, Dali::Pixel::RGB888},   // GL_SRGB8
  {0x8D7Du, Dali::Pixel::RGB888},   // GL_RGB8UI
  {0x1908u, Dali::Pixel::RGBA8888}, // GL_RGBA
  {0x8058u, Dali::Pixel::RGBA8888}, // GL_RGBA8
  {0x8C43u, Dali::Pixel::RGBA8888}, // GL_SRGB8_ALPHA8
  {0x8D7Cu, Dali::Pixel::RGBA8888}, // GL_RGBA8UI

  // Floating-point HDR formats
  {0x881Bu, Dali::Pixel::RGB16F},     // GL_RGB16F
  {0x8815u, Dali::Pixel::RGB32F},     // GL_RGB32F
  {0x8C3Au, Dali::Pixel::R11G11B10F}, // GL_R11F_G11F_B10F

  // GLES 2 extension compressed formats
  {0x8D64u, Dali::Pixel::COMPRESSED_RGB8_ETC1},        // GL_ETC1_RGB8_OES
  {0x8C00u, Dali::Pixel::COMPRESSED_RGB_PVRTC_4BPPV1}, // GL_COMPRESSED_RGB_PVRTC_4BPPV1_IMG

  // GLES 3.0 ETC2 / EAC compressed formats
  {0x9270u, Dali::Pixel::COMPRESSED_R11_EAC},                        // GL_COMPRESSED_R11_EAC
  {0x9271u, Dali::Pixel::COMPRESSED_SIGNED_R11_EAC},                 // GL_COMPRESSED_SIGNED_R11_EAC
  {0x9272u, Dali::Pixel::COMPRESSED_RG11_EAC},                       // GL_COMPRESSED_RG11_EAC
  {0x9273u, Dali::Pixel::COMPRESSED_SIGNED_RG11_EAC},                // GL_COMPRESSED_SIGNED_RG11_EAC
  {0x9274u, Dali::Pixel::COMPRESSED_RGB8_ETC2},                      // GL_COMPRESSED_RGB8_ETC2
  {0x9275u, Dali::Pixel::COMPRESSED_SRGB8_ETC2},                     // GL_COMPRESSED_SRGB8_ETC2
  {0x9276u, Dali::Pixel::COMPRESSED_RGB8_PUNCHTHROUGH_ALPHA1_ETC2},  // GL_COMPRESSED_RGB8_PUNCHTHROUGH_ALPHA1_ETC2
  {0x9277u, Dali::Pixel::COMPRESSED_SRGB8_PUNCHTHROUGH_ALPHA1_ETC2}, // GL_COMPRESSED_SRGB8_PUNCHTHROUGH_ALPHA1_ETC2
  {0x9278u, Dali::Pixel::COMPRESSED_RGBA8_ETC2_EAC},                 // GL_COMPRESSED_RGBA8_ETC2_EAC
  {0x9279u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ETC2_EAC},          // GL_COMPRESSED_SRGB8_ALPHA8_ETC2_EAC

  // GLES 3.1 ASTC linear RGBA compressed formats
  {0x93B0u, Dali::Pixel::COMPRESSED_RGBA_ASTC_4x4_KHR},   // GL_COMPRESSED_RGBA_ASTC_4x4_KHR
  {0x93B1u, Dali::Pixel::COMPRESSED_RGBA_ASTC_5x4_KHR},   // GL_COMPRESSED_RGBA_ASTC_5x4_KHR
  {0x93B2u, Dali::Pixel::COMPRESSED_RGBA_ASTC_5x5_KHR},   // GL_COMPRESSED_RGBA_ASTC_5x5_KHR
  {0x93B3u, Dali::Pixel::COMPRESSED_RGBA_ASTC_6x5_KHR},   // GL_COMPRESSED_RGBA_ASTC_6x5_KHR
  {0x93B4u, Dali::Pixel::COMPRESSED_RGBA_ASTC_6x6_KHR},   // GL_COMPRESSED_RGBA_ASTC_6x6_KHR
  {0x93B5u, Dali::Pixel::COMPRESSED_RGBA_ASTC_8x5_KHR},   // GL_COMPRESSED_RGBA_ASTC_8x5_KHR
  {0x93B6u, Dali::Pixel::COMPRESSED_RGBA_ASTC_8x6_KHR},   // GL_COMPRESSED_RGBA_ASTC_8x6_KHR
  {0x93B7u, Dali::Pixel::COMPRESSED_RGBA_ASTC_8x8_KHR},   // GL_COMPRESSED_RGBA_ASTC_8x8_KHR
  {0x93B8u, Dali::Pixel::COMPRESSED_RGBA_ASTC_10x5_KHR},  // GL_COMPRESSED_RGBA_ASTC_10x5_KHR
  {0x93B9u, Dali::Pixel::COMPRESSED_RGBA_ASTC_10x6_KHR},  // GL_COMPRESSED_RGBA_ASTC_10x6_KHR
  {0x93BAu, Dali::Pixel::COMPRESSED_RGBA_ASTC_10x8_KHR},  // GL_COMPRESSED_RGBA_ASTC_10x8_KHR
  {0x93BBu, Dali::Pixel::COMPRESSED_RGBA_ASTC_10x10_KHR}, // GL_COMPRESSED_RGBA_ASTC_10x10_KHR
  {0x93BCu, Dali::Pixel::COMPRESSED_RGBA_ASTC_12x10_KHR}, // GL_COMPRESSED_RGBA_ASTC_12x10_KHR
  {0x93BDu, Dali::Pixel::COMPRESSED_RGBA_ASTC_12x12_KHR}, // GL_COMPRESSED_RGBA_ASTC_12x12_KHR

  // GLES 3.1 ASTC sRGB8_ALPHA8 compressed formats
  {0x93D0u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_4x4_KHR},   // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_4x4_KHR
  {0x93D1u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_5x4_KHR},   // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_5x4_KHR
  {0x93D2u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_5x5_KHR},   // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_5x5_KHR
  {0x93D3u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_6x5_KHR},   // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_6x5_KHR
  {0x93D4u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_6x6_KHR},   // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_6x6_KHR
  {0x93D5u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_8x5_KHR},   // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_8x5_KHR
  {0x93D6u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_8x6_KHR},   // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_8x6_KHR
  {0x93D7u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_8x8_KHR},   // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_8x8_KHR
  {0x93D8u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_10x5_KHR},  // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_10x5_KHR
  {0x93D9u, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_10x6_KHR},  // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_10x6_KHR
  {0x93DAu, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_10x8_KHR},  // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_10x8_KHR
  {0x93DBu, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_10x10_KHR}, // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_10x10_KHR
  {0x93DCu, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_12x10_KHR}, // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_12x10_KHR
  {0x93DDu, Dali::Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_12x12_KHR}, // GL_COMPRESSED_SRGB8_ALPHA8_ASTC_12x12_KHR
};

/**
 * @brief Converts a KTX OpenGL internal format constant to Dali::Pixel::Format.
 *
 * @param[in] glInternalFormat KTX glInternalFormat value
 * @param[out] outFormat Corresponding Dali::Pixel::Format
 * @return True if the internal format is supported, false otherwise
 */
bool ConvertKtxInternalFormat(uint32_t glInternalFormat, Dali::Pixel::Format& outFormat)
{
  for(const auto& entry : KTX_FORMAT_TABLE)
  {
    if(entry.glInternalFormat == glInternalFormat)
    {
      outFormat = entry.pixelFormat;
      return true;
    }
  }
  return false;
}
} // namespace

bool LoadKtxData(const std::string& environmentMapUrl, EnvironmentMapData& outData)
{
  outData.mPixelData.Clear();

  if(environmentMapUrl.empty())
  {
    return false;
  }

  Dali::FileStream fileStream(environmentMapUrl, Dali::FileStream::READ | Dali::FileStream::BINARY);
  auto&            stream = fileStream.GetStream();
  stream.imbue(std::locale::classic());
  if(!stream.good())
  {
    DALI_LOG_ERROR("Failed to open KTX file '%s'\n", environmentMapUrl.c_str());
    return false;
  }

  stream.clear();
  stream.seekg(0, std::ios::end);
  const auto fileEnd = stream.tellg();
  stream.seekg(0, std::ios::beg);
  if(!stream.good() || fileEnd < static_cast<std::streamoff>(sizeof(KtxFileHeader)))
  {
    DALI_LOG_ERROR("KTX file too small '%s'\n", environmentMapUrl.c_str());
    return false;
  }

  const uint64_t totalFileBytes = static_cast<uint64_t>(fileEnd);

  KtxFileHeader header{};
  if(!stream.read(reinterpret_cast<char*>(&header), sizeof(KtxFileHeader)))
  {
    DALI_LOG_ERROR("Unable to read KTX header in '%s'\n", environmentMapUrl.c_str());
    return false;
  }

  if(!header.IsIdentifierValid() || header.endianness != KTX_ENDIANNESS_LITTLE)
  {
    DALI_LOG_ERROR("Invalid KTX identifier or endianness in '%s'\n", environmentMapUrl.c_str());
    return false;
  }

  const uint32_t baseWidth    = header.pixelWidth;
  const uint32_t baseHeight   = std::max(header.pixelHeight, 1u);
  const uint32_t mipmapLevels = std::max(header.numberOfMipmapLevels, 1u);

  if(baseWidth == 0u || baseWidth > MAX_KTX_DIMENSION ||
     baseHeight > MAX_KTX_DIMENSION ||
     header.pixelDepth > 1u ||
     header.numberOfArrayElements > 1u ||
     header.numberOfFaces != CUBEMAP_FACE_COUNT ||
     mipmapLevels > MAX_KTX_MIPMAP_LEVELS)
  {
    DALI_LOG_ERROR("Unsupported KTX cubemap dimensions or layout in '%s' (w=%u, h=%u, d=%u, arr=%u, faces=%u, mips=%u)\n",
                   environmentMapUrl.c_str(),
                   header.pixelWidth,
                   header.pixelHeight,
                   header.pixelDepth,
                   header.numberOfArrayElements,
                   header.numberOfFaces,
                   header.numberOfMipmapLevels);
    return false;
  }

  Dali::Pixel::Format pixelFormat = Dali::Pixel::INVALID;
  if(!ConvertKtxInternalFormat(header.glInternalFormat, pixelFormat))
  {
    DALI_LOG_ERROR("Unsupported KTX glInternalFormat 0x%X in '%s'\n", header.glInternalFormat, environmentMapUrl.c_str());
    return false;
  }

  uint64_t currentOffset = sizeof(KtxFileHeader);
  if(static_cast<uint64_t>(header.bytesOfKeyValueData) > totalFileBytes - currentOffset)
  {
    DALI_LOG_ERROR("Invalid KTX key-value byte length in '%s'\n", environmentMapUrl.c_str());
    return false;
  }

  if(header.bytesOfKeyValueData > 0u)
  {
    if(!stream.seekg(static_cast<std::streamoff>(header.bytesOfKeyValueData), std::ios::cur))
    {
      DALI_LOG_ERROR("Unable to skip KTX key-value data in '%s'\n", environmentMapUrl.c_str());
      return false;
    }
    currentOffset += static_cast<uint64_t>(header.bytesOfKeyValueData);
  }

  const bool     isCompressed = Dali::Pixel::IsCompressed(pixelFormat);
  const uint32_t bpp          = (!isCompressed && pixelFormat != Dali::Pixel::R11G11B10F) ? Dali::Pixel::GetBytesPerPixel(pixelFormat) : 0u;

  Dali::Vector<Dali::Vector<Dali::PixelData>> faces;
  faces.Resize(CUBEMAP_FACE_COUNT);
  for(uint32_t face = 0u; face < CUBEMAP_FACE_COUNT; ++face)
  {
    faces[face].Resize(mipmapLevels);
  }

  uint32_t mipWidth  = baseWidth;
  uint32_t mipHeight = baseHeight;

  for(uint32_t mipLevel = 0u; mipLevel < mipmapLevels; ++mipLevel)
  {
    if(totalFileBytes - currentOffset < sizeof(uint32_t))
    {
      DALI_LOG_ERROR("Truncated KTX mipmap header at level %u in '%s'\n", mipLevel, environmentMapUrl.c_str());
      return false;
    }

    uint32_t faceByteSize = 0u;
    if(!stream.read(reinterpret_cast<char*>(&faceByteSize), sizeof(faceByteSize)) || faceByteSize == 0u)
    {
      DALI_LOG_ERROR("Invalid KTX imageSize at level %u in '%s'\n", mipLevel, environmentMapUrl.c_str());
      return false;
    }
    currentOffset += sizeof(uint32_t);

    const uint32_t cubePadding     = (4u - (faceByteSize % 4u)) % 4u;
    const uint64_t paddedFaceBytes = static_cast<uint64_t>(faceByteSize) + static_cast<uint64_t>(cubePadding);
    const uint64_t minMipBytes     = static_cast<uint64_t>(CUBEMAP_FACE_COUNT - 1u) * paddedFaceBytes + static_cast<uint64_t>(faceByteSize);

    if(minMipBytes > totalFileBytes - currentOffset ||
       static_cast<uint64_t>(faceByteSize) > static_cast<uint64_t>(std::numeric_limits<std::streamsize>::max()))
    {
      DALI_LOG_ERROR("Truncated KTX face data at level %u in '%s'\n", mipLevel, environmentMapUrl.c_str());
      return false;
    }

    const uint64_t tightStride   = static_cast<uint64_t>(mipWidth) * static_cast<uint64_t>(bpp);
    const uint64_t alignedStride = (tightStride + 3ull) & ~3ull;
    const uint64_t tightTotal    = tightStride * static_cast<uint64_t>(mipHeight);
    const uint64_t alignedTotal  = alignedStride * static_cast<uint64_t>(mipHeight);

    if(bpp > 0u && static_cast<uint64_t>(faceByteSize) < tightTotal)
    {
      DALI_LOG_ERROR("Under-sized KTX uncompressed face payload at level %u in '%s'\n", mipLevel, environmentMapUrl.c_str());
      return false;
    }

    const bool stripRowPadding = (bpp > 0u && alignedStride != tightStride && static_cast<uint64_t>(faceByteSize) == alignedTotal);

    for(uint32_t face = 0u; face < CUBEMAP_FACE_COUNT; ++face)
    {
      uint32_t                   uploadByteSize = faceByteSize;
      std::unique_ptr<uint8_t[]> pixelBuffer;

      if(stripRowPadding)
      {
        std::unique_ptr<uint8_t[]> paddedBuffer(new uint8_t[faceByteSize]);
        if(!stream.read(reinterpret_cast<char*>(paddedBuffer.get()), static_cast<std::streamsize>(faceByteSize)))
        {
          DALI_LOG_ERROR("Unable to read KTX face %u at level %u in '%s'\n", face, mipLevel, environmentMapUrl.c_str());
          return false;
        }

        uploadByteSize = static_cast<uint32_t>(tightTotal);
        pixelBuffer.reset(new uint8_t[uploadByteSize]);
        for(uint32_t row = 0u; row < mipHeight; ++row)
        {
          std::memcpy(pixelBuffer.get() + static_cast<size_t>(row) * static_cast<size_t>(tightStride),
                      paddedBuffer.get() + static_cast<size_t>(row) * static_cast<size_t>(alignedStride),
                      static_cast<size_t>(tightStride));
        }
      }
      else
      {
        pixelBuffer.reset(new uint8_t[faceByteSize]);
        if(!stream.read(reinterpret_cast<char*>(pixelBuffer.get()), static_cast<std::streamsize>(faceByteSize)))
        {
          DALI_LOG_ERROR("Unable to read KTX face %u at level %u in '%s'\n", face, mipLevel, environmentMapUrl.c_str());
          return false;
        }
      }
      currentOffset += static_cast<uint64_t>(faceByteSize);

      if(cubePadding > 0u && currentOffset + static_cast<uint64_t>(cubePadding) <= totalFileBytes)
      {
        if(!stream.seekg(static_cast<std::streamoff>(cubePadding), std::ios::cur))
        {
          DALI_LOG_ERROR("Unable to skip KTX cubePadding at face %u level %u in '%s'\n", face, mipLevel, environmentMapUrl.c_str());
          return false;
        }
        currentOffset += static_cast<uint64_t>(cubePadding);
      }

      faces[face][mipLevel] = Dali::PixelData::New(pixelBuffer.release(),
                                                   uploadByteSize,
                                                   mipWidth,
                                                   mipHeight,
                                                   pixelFormat,
                                                   Dali::PixelData::DELETE_ARRAY);
    }

    mipWidth  = std::max(1u, mipWidth / 2u);
    mipHeight = std::max(1u, mipHeight / 2u);
  }

  outData.mPixelData = std::move(faces);
  outData.SetEnvironmentMapType(EnvironmentMapType::CUBEMAP);
  outData.SetMipmapLevels(mipmapLevels);
  return true;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
