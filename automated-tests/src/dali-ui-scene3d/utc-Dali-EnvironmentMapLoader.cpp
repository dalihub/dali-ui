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

#include <dali-ui-scene3d/internal/loader/environment-map-data.h>
#include <dali-ui-scene3d/internal/loader/environment-map-loader.h>
#include <dali-ui-scene3d/internal/loader/ktx-loader.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/integration-api/pixel-data-integ.h>
#include <dali/public-api/images/pixel-data.h>
#include <dali/public-api/images/pixel.h>
#include <dali/public-api/rendering/texture.h>

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace Dali;
using namespace Dali::Ui::Scene3D::Loader;

void utc_dali_environment_map_loader_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_environment_map_loader_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
constexpr const char* CUBEMAP_4X3_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-4x3.webp";
constexpr const char* CUBEMAP_6X1_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-6x1.webp";
constexpr const char* CUBEMAP_3X4_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-3x4.webp";
constexpr const char* CUBEMAP_1X6_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-1x6.webp";
constexpr const char* EQUIRECT_2X1_URL     = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-equirect-2x1.webp";
constexpr const char* CORRUPT_WEBP_URL           = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-corrupt.webp";
constexpr const char* NON_EXISTENT_ENV_URL       = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/non-existent-env.webp";
constexpr const char* KTX_IRRADIANCE_RGB16F_URL  = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-irradiance-rgb16f.ktx";
constexpr const char* KTX_RADIANCE_RGB16F_URL    = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-radiance-rgb16f-mips.ktx";
constexpr const char* KTX_CUBEMAP_RGB8_MIPS_URL  = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-rgb8-mips.ktx";

struct RgbColor
{
  uint8_t r;
  uint8_t g;
  uint8_t b;
};

constexpr RgbColor EXPECTED_FACE_COLORS[6u] = {
  {255u, 0u, 0u},   // +X
  {0u, 255u, 0u},   // -X
  {0u, 0u, 255u},   // +Y
  {255u, 255u, 0u}, // -Y
  {255u, 0u, 255u}, // +Z
  {0u, 255u, 255u}, // -Z
};

bool SamplePixelRgb(PixelData pixelData, uint32_t x, uint32_t y, uint8_t& outR, uint8_t& outG, uint8_t& outB)
{
  const Pixel::Format format        = pixelData.GetPixelFormat();
  const uint32_t      bytesPerPixel = Pixel::GetBytesPerPixel(format);
  if(bytesPerPixel < 3u)
  {
    return false;
  }

  const auto     buffer = Integration::GetPixelDataBuffer(pixelData);
  const uint32_t width  = pixelData.GetWidth();
  const uint32_t offset = (y * width + x) * bytesPerPixel;
  if(!buffer.buffer || offset + 2u >= buffer.bufferSize)
  {
    return false;
  }

  outR = buffer.buffer[offset + 0u];
  outG = buffer.buffer[offset + 1u];
  outB = buffer.buffer[offset + 2u];
  return true;
}

void VerifyCubemapLayout(UiTestApplication& application, const char* url, uint32_t expectedFaceSize, uint32_t expectedMipmapLevels)
{
  EnvironmentMapData data;
  DALI_TEST_CHECK(LoadEnvironmentMap(url, data));
  DALI_TEST_CHECK(data.GetEnvironmentMapType() == EnvironmentMapType::CUBEMAP);
  DALI_TEST_EQUALS(data.mPixelData.Count(), 6u, TEST_LOCATION);
  DALI_TEST_EQUALS(data.GetMipmapLevels(), expectedMipmapLevels, TEST_LOCATION);

  for(uint32_t face = 0u; face < 6u; ++face)
  {
    DALI_TEST_EQUALS(data.mPixelData[face].Count(), 1u, TEST_LOCATION);
    PixelData faceData = data.mPixelData[face][0u];
    DALI_TEST_CHECK(faceData);
    DALI_TEST_EQUALS(faceData.GetWidth(), expectedFaceSize, TEST_LOCATION);
    DALI_TEST_EQUALS(faceData.GetHeight(), expectedFaceSize, TEST_LOCATION);

    uint8_t r = 0u;
    uint8_t g = 0u;
    uint8_t b = 0u;
    DALI_TEST_CHECK(SamplePixelRgb(faceData, expectedFaceSize / 2u, expectedFaceSize / 2u, r, g, b));
    DALI_TEST_EQUALS(static_cast<uint32_t>(r), static_cast<uint32_t>(EXPECTED_FACE_COLORS[face].r), TEST_LOCATION);
    DALI_TEST_EQUALS(static_cast<uint32_t>(g), static_cast<uint32_t>(EXPECTED_FACE_COLORS[face].g), TEST_LOCATION);
    DALI_TEST_EQUALS(static_cast<uint32_t>(b), static_cast<uint32_t>(EXPECTED_FACE_COLORS[face].b), TEST_LOCATION);
  }

  Texture cubeTexture = data.GetTexture();
  DALI_TEST_CHECK(cubeTexture);
  DALI_TEST_EQUALS(cubeTexture.GetWidth(), expectedFaceSize, TEST_LOCATION);
  DALI_TEST_EQUALS(cubeTexture.GetHeight(), expectedFaceSize, TEST_LOCATION);

  // Second GetTexture() call returns the cached cubemap handle.
  Texture cachedTexture = data.GetTexture();
  DALI_TEST_CHECK(cachedTexture == cubeTexture);

  application.SendNotification();
  application.Render();
}
} // namespace

int UtcDaliEnvironmentMapLoaderCubemap4x3P(void)
{
  UiTestApplication application;
  VerifyCubemapLayout(application, CUBEMAP_4X3_URL, 4u, 3u);
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderCubemap6x1P(void)
{
  UiTestApplication application;
  VerifyCubemapLayout(application, CUBEMAP_6X1_URL, 4u, 3u);
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderCubemap3x4P(void)
{
  UiTestApplication application;
  VerifyCubemapLayout(application, CUBEMAP_3X4_URL, 4u, 3u);
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderCubemap1x6P(void)
{
  UiTestApplication application;
  VerifyCubemapLayout(application, CUBEMAP_1X6_URL, 4u, 3u);
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderEquirectangular2x1P(void)
{
  UiTestApplication  application;
  EnvironmentMapData data;

  DALI_TEST_CHECK(LoadEnvironmentMap(EQUIRECT_2X1_URL, data));
  DALI_TEST_CHECK(data.GetEnvironmentMapType() == EnvironmentMapType::CUBEMAP);
  DALI_TEST_EQUALS(data.mPixelData.Count(), 6u, TEST_LOCATION);

  // 32x16 equirectangular -> face size = height / 2 = 8, mipmap levels = 1 + log2(8) = 4.
  constexpr uint32_t EXPECTED_FACE_SIZE = 8u;
  DALI_TEST_EQUALS(data.GetMipmapLevels(), 4u, TEST_LOCATION);

  for(uint32_t face = 0u; face < 6u; ++face)
  {
    DALI_TEST_EQUALS(data.mPixelData[face].Count(), 1u, TEST_LOCATION);
    PixelData faceData = data.mPixelData[face][0u];
    DALI_TEST_CHECK(faceData);
    DALI_TEST_EQUALS(faceData.GetWidth(), EXPECTED_FACE_SIZE, TEST_LOCATION);
    DALI_TEST_EQUALS(faceData.GetHeight(), EXPECTED_FACE_SIZE, TEST_LOCATION);
  }

  // Verify +Y face (index 2) samples the bright red top half and -Y face (index 3) samples the bright blue bottom half.
  uint8_t topR = 0u, topG = 0u, topB = 0u;
  DALI_TEST_CHECK(SamplePixelRgb(data.mPixelData[2u][0u], EXPECTED_FACE_SIZE / 2u, EXPECTED_FACE_SIZE / 2u, topR, topG, topB));
  DALI_TEST_CHECK(topR >= 250u);
  DALI_TEST_CHECK(topG <= 5u);
  DALI_TEST_CHECK(topB <= 5u);

  uint8_t botR = 0u, botG = 0u, botB = 0u;
  DALI_TEST_CHECK(SamplePixelRgb(data.mPixelData[3u][0u], EXPECTED_FACE_SIZE / 2u, EXPECTED_FACE_SIZE / 2u, botR, botG, botB));
  DALI_TEST_CHECK(botR <= 5u);
  DALI_TEST_CHECK(botG <= 5u);
  DALI_TEST_CHECK(botB >= 250u);

  Texture cubeTexture = data.GetTexture();
  DALI_TEST_CHECK(cubeTexture);
  DALI_TEST_EQUALS(cubeTexture.GetWidth(), EXPECTED_FACE_SIZE, TEST_LOCATION);
  DALI_TEST_EQUALS(cubeTexture.GetHeight(), EXPECTED_FACE_SIZE, TEST_LOCATION);

  application.SendNotification();
  application.Render();
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderEquirectangularDirect2DP(void)
{
  UiTestApplication application;

  // AUTO + convertEquirectangularToCubemap=false keeps 2:1 image as 2D equirectangular texture.
  {
    EnvironmentMapData data;
    DALI_TEST_CHECK(LoadEnvironmentMap(EQUIRECT_2X1_URL, data, false));
    DALI_TEST_CHECK(data.GetEnvironmentMapType() == EnvironmentMapType::EQUIRECTANGULAR);
    DALI_TEST_EQUALS(data.mPixelData.Count(), 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(data.mPixelData[0u].Count(), 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(data.mPixelData[0u][0u].GetWidth(), 32u, TEST_LOCATION);
    DALI_TEST_EQUALS(data.mPixelData[0u][0u].GetHeight(), 16u, TEST_LOCATION);

    Texture tex2d = data.GetTexture();
    DALI_TEST_CHECK(tex2d);
    DALI_TEST_EQUALS(tex2d.GetWidth(), 32u, TEST_LOCATION);
    DALI_TEST_EQUALS(tex2d.GetHeight(), 16u, TEST_LOCATION);
    DALI_TEST_CHECK(data.GetTexture() == tex2d);
  }

  // Explicit EQUIRECTANGULAR forces 2D equirectangular even on a 4:3 image when convertEquirectangularToCubemap=false.
  {
    EnvironmentMapData data;
    data.SetEnvironmentMapType(EnvironmentMapType::EQUIRECTANGULAR);
    DALI_TEST_CHECK(LoadEnvironmentMap(CUBEMAP_4X3_URL, data, false));
    DALI_TEST_CHECK(data.GetEnvironmentMapType() == EnvironmentMapType::EQUIRECTANGULAR);
    DALI_TEST_EQUALS(data.mPixelData.Count(), 1u, TEST_LOCATION);

    Texture tex2d = data.GetTexture();
    DALI_TEST_CHECK(tex2d);
    DALI_TEST_EQUALS(tex2d.GetWidth(), 16u, TEST_LOCATION);
    DALI_TEST_EQUALS(tex2d.GetHeight(), 12u, TEST_LOCATION);
  }

  // Invalid empty equirectangular EnvironmentMapData returns empty texture handle.
  {
    EnvironmentMapData emptyEquirect;
    emptyEquirect.SetEnvironmentMapType(EnvironmentMapType::EQUIRECTANGULAR);
    DALI_TEST_CHECK(!emptyEquirect.GetTexture());

    emptyEquirect.mPixelData.Resize(1u);
    emptyEquirect.mPixelData[0u].Resize(1u);
    DALI_TEST_CHECK(!emptyEquirect.GetTexture());
  }

  application.SendNotification();
  application.Render();
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderInvalidInputsN(void)
{
  UiTestApplication application;

  {
    EnvironmentMapData emptyPathData;
    DALI_TEST_CHECK(!LoadEnvironmentMap("", emptyPathData));
    DALI_TEST_EQUALS(emptyPathData.mPixelData.Count(), 0u, TEST_LOCATION);
    DALI_TEST_CHECK(!emptyPathData.GetTexture());
  }

  {
    EnvironmentMapData nonExistentData;
    DALI_TEST_CHECK(!LoadEnvironmentMap(NON_EXISTENT_ENV_URL, nonExistentData));
    DALI_TEST_EQUALS(nonExistentData.mPixelData.Count(), 0u, TEST_LOCATION);
    DALI_TEST_CHECK(!nonExistentData.GetTexture());
  }

  {
    EnvironmentMapData corruptData;
    DALI_TEST_CHECK(!LoadEnvironmentMap(CORRUPT_WEBP_URL, corruptData));
    DALI_TEST_EQUALS(corruptData.mPixelData.Count(), 0u, TEST_LOCATION);
    DALI_TEST_CHECK(!corruptData.GetTexture());
  }
  END_TEST;
}

namespace
{
struct TestKtxHeader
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
};

TestKtxHeader MakeValidKtxHeader(uint32_t glInternalFormat, uint32_t width, uint32_t height, uint32_t mipLevels = 1u)
{
  constexpr uint8_t validId[12] = {0xABu, 0x4Bu, 0x54u, 0x58u, 0x20u, 0x31u, 0x31u, 0xBBu, 0x0Du, 0x0Au, 0x1Au, 0x0Au};
  TestKtxHeader     hdr{};
  std::memcpy(hdr.identifier, validId, sizeof(validId));
  hdr.endianness            = 0x04030201u;
  hdr.glType                = 0u;
  hdr.glTypeSize            = 1u;
  hdr.glFormat              = 0u;
  hdr.glInternalFormat      = glInternalFormat;
  hdr.glBaseInternalFormat  = 0x1908u;
  hdr.pixelWidth            = width;
  hdr.pixelHeight           = height;
  hdr.pixelDepth            = 0u;
  hdr.numberOfArrayElements = 0u;
  hdr.numberOfFaces         = 6u;
  hdr.numberOfMipmapLevels  = mipLevels;
  hdr.bytesOfKeyValueData   = 0u;
  return hdr;
}

bool WriteTempKtxFile(const std::string& path, const TestKtxHeader& hdr, uint32_t faceByteSize, size_t actualPayloadBytesPerFace)
{
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if(!out)
  {
    return false;
  }
  out.write(reinterpret_cast<const char*>(&hdr), sizeof(hdr));
  if(hdr.bytesOfKeyValueData > 0u && hdr.bytesOfKeyValueData <= 1024u)
  {
    const std::vector<uint8_t> kvBytes(hdr.bytesOfKeyValueData, 0u);
    out.write(reinterpret_cast<const char*>(kvBytes.data()), static_cast<std::streamsize>(kvBytes.size()));
  }
  out.write(reinterpret_cast<const char*>(&faceByteSize), sizeof(faceByteSize));
  const std::vector<uint8_t> faceBytes(actualPayloadBytesPerFace, 0x7Fu);
  const uint32_t             padLen = (4u - (faceByteSize % 4u)) % 4u;
  const uint8_t              zeros[4]{0u, 0u, 0u, 0u};
  for(uint32_t face = 0u; face < 6u; ++face)
  {
    if(!faceBytes.empty())
    {
      out.write(reinterpret_cast<const char*>(faceBytes.data()), static_cast<std::streamsize>(faceBytes.size()));
    }
    if(padLen > 0u && actualPayloadBytesPerFace == faceByteSize)
    {
      out.write(reinterpret_cast<const char*>(zeros), static_cast<std::streamsize>(padLen));
    }
  }
  return out.good();
}

std::string MakeTempPath(const char* fileName)
{
  return (std::filesystem::temp_directory_path() / fileName).string();
}

struct ScopedTempFile
{
  explicit ScopedTempFile(std::string filePath)
  : path(std::move(filePath))
  {
  }
  ~ScopedTempFile()
  {
    std::remove(path.c_str());
  }
  std::string path;
};
} // namespace

int UtcDaliEnvironmentMapLoaderKtxSingleMipRgb16FP(void)
{
  UiTestApplication  application;
  EnvironmentMapData data;

  DALI_TEST_CHECK(LoadEnvironmentMap(KTX_IRRADIANCE_RGB16F_URL, data));
  DALI_TEST_CHECK(data.GetEnvironmentMapType() == EnvironmentMapType::CUBEMAP);
  DALI_TEST_EQUALS(data.GetMipmapLevels(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(data.mPixelData.Count(), 6u, TEST_LOCATION);

  for(uint32_t face = 0u; face < 6u; ++face)
  {
    DALI_TEST_EQUALS(data.mPixelData[face].Count(), 1u, TEST_LOCATION);
    PixelData faceData = data.mPixelData[face][0u];
    DALI_TEST_CHECK(faceData);
    DALI_TEST_EQUALS(faceData.GetWidth(), 4u, TEST_LOCATION);
    DALI_TEST_EQUALS(faceData.GetHeight(), 4u, TEST_LOCATION);
    DALI_TEST_EQUALS(faceData.GetPixelFormat(), Pixel::RGB16F, TEST_LOCATION);
  }

  Texture cubeTexture = data.GetTexture();
  DALI_TEST_CHECK(cubeTexture);
  DALI_TEST_EQUALS(cubeTexture.GetWidth(), 4u, TEST_LOCATION);
  DALI_TEST_EQUALS(cubeTexture.GetHeight(), 4u, TEST_LOCATION);

  application.SendNotification();
  application.Render();
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderKtxMultiMipRgb16FP(void)
{
  UiTestApplication  application;
  EnvironmentMapData data;

  DALI_TEST_CHECK(LoadEnvironmentMap(KTX_RADIANCE_RGB16F_URL, data));
  DALI_TEST_CHECK(data.GetEnvironmentMapType() == EnvironmentMapType::CUBEMAP);
  DALI_TEST_EQUALS(data.GetMipmapLevels(), 3u, TEST_LOCATION);
  DALI_TEST_EQUALS(data.mPixelData.Count(), 6u, TEST_LOCATION);

  const uint32_t expectedDims[3] = {8u, 4u, 2u};
  for(uint32_t face = 0u; face < 6u; ++face)
  {
    DALI_TEST_EQUALS(data.mPixelData[face].Count(), 3u, TEST_LOCATION);
    for(uint32_t mip = 0u; mip < 3u; ++mip)
    {
      PixelData mipData = data.mPixelData[face][mip];
      DALI_TEST_CHECK(mipData);
      DALI_TEST_EQUALS(mipData.GetWidth(), expectedDims[mip], TEST_LOCATION);
      DALI_TEST_EQUALS(mipData.GetHeight(), expectedDims[mip], TEST_LOCATION);
      DALI_TEST_EQUALS(mipData.GetPixelFormat(), Pixel::RGB16F, TEST_LOCATION);
    }
  }

  Texture cubeTexture = data.GetTexture();
  DALI_TEST_CHECK(cubeTexture);
  DALI_TEST_EQUALS(cubeTexture.GetWidth(), 8u, TEST_LOCATION);
  DALI_TEST_EQUALS(cubeTexture.GetHeight(), 8u, TEST_LOCATION);

  application.SendNotification();
  application.Render();
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderKtxMultiMipRgb8RowPaddingP(void)
{
  UiTestApplication  application;
  EnvironmentMapData data;

  DALI_TEST_CHECK(LoadEnvironmentMap(KTX_CUBEMAP_RGB8_MIPS_URL, data));
  DALI_TEST_CHECK(data.GetEnvironmentMapType() == EnvironmentMapType::CUBEMAP);
  DALI_TEST_EQUALS(data.GetMipmapLevels(), 3u, TEST_LOCATION);
  DALI_TEST_EQUALS(data.mPixelData.Count(), 6u, TEST_LOCATION);

  const uint32_t expectedDims[3] = {4u, 2u, 1u};
  for(uint32_t face = 0u; face < 6u; ++face)
  {
    DALI_TEST_EQUALS(data.mPixelData[face].Count(), 3u, TEST_LOCATION);
    for(uint32_t mip = 0u; mip < 3u; ++mip)
    {
      PixelData mipData = data.mPixelData[face][mip];
      DALI_TEST_CHECK(mipData);
      DALI_TEST_EQUALS(mipData.GetWidth(), expectedDims[mip], TEST_LOCATION);
      DALI_TEST_EQUALS(mipData.GetHeight(), expectedDims[mip], TEST_LOCATION);
      DALI_TEST_EQUALS(mipData.GetPixelFormat(), Pixel::RGB888, TEST_LOCATION);

      const auto buffer = Integration::GetPixelDataBuffer(mipData);
      DALI_TEST_EQUALS(buffer.bufferSize, expectedDims[mip] * expectedDims[mip] * 3u, TEST_LOCATION);

      uint8_t r = 0u;
      uint8_t g = 0u;
      uint8_t b = 0u;
      DALI_TEST_CHECK(SamplePixelRgb(mipData, expectedDims[mip] - 1u, expectedDims[mip] - 1u, r, g, b));
      DALI_TEST_EQUALS(static_cast<uint32_t>(r), static_cast<uint32_t>(EXPECTED_FACE_COLORS[face].r), TEST_LOCATION);
      DALI_TEST_EQUALS(static_cast<uint32_t>(g), static_cast<uint32_t>(EXPECTED_FACE_COLORS[face].g), TEST_LOCATION);
      DALI_TEST_EQUALS(static_cast<uint32_t>(b), static_cast<uint32_t>(EXPECTED_FACE_COLORS[face].b), TEST_LOCATION);
    }
  }

  Texture cubeTexture = data.GetTexture();
  DALI_TEST_CHECK(cubeTexture);
  DALI_TEST_EQUALS(cubeTexture.GetWidth(), 4u, TEST_LOCATION);
  DALI_TEST_EQUALS(cubeTexture.GetHeight(), 4u, TEST_LOCATION);

  application.SendNotification();
  application.Render();
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderKtxFormatsAndCaseInsensitiveP(void)
{
  UiTestApplication application;

  struct FormatEntry
  {
    uint32_t      glInternalFormat;
    Pixel::Format expectedFormat;
    uint32_t      faceByteSize;
  };

  const FormatEntry entries[] = {
    {0x8815u, Pixel::RGB32F, 4u * 4u * 12u},
    {0x8C3Au, Pixel::R11G11B10F, 4u * 4u * 12u},
    {0x8D7Du, Pixel::RGB888, 4u * 4u * 3u},
    {0x8D7Cu, Pixel::RGBA8888, 4u * 4u * 4u},
    {0x8058u, Pixel::RGBA8888, 4u * 4u * 4u},
    {0x8D64u, Pixel::COMPRESSED_RGB8_ETC1, 8u},
    {0x9274u, Pixel::COMPRESSED_RGB8_ETC2, 8u},
    {0x9278u, Pixel::COMPRESSED_RGBA8_ETC2_EAC, 16u},
    {0x93B0u, Pixel::COMPRESSED_RGBA_ASTC_4x4_KHR, 16u},
    {0x93B7u, Pixel::COMPRESSED_RGBA_ASTC_8x8_KHR, 16u},
    {0x93BDu, Pixel::COMPRESSED_RGBA_ASTC_12x12_KHR, 16u},
    {0x93D0u, Pixel::COMPRESSED_SRGB8_ALPHA8_ASTC_4x4_KHR, 16u},
  };

  ScopedTempFile upperFile(MakeTempPath("dali_ui_scene3d_test_env_upper.KTX"));
  for(const auto& entry : entries)
  {
    const TestKtxHeader hdr = MakeValidKtxHeader(entry.glInternalFormat, 4u, 4u, 1u);
    DALI_TEST_CHECK(WriteTempKtxFile(upperFile.path, hdr, entry.faceByteSize, entry.faceByteSize));

    EnvironmentMapData data;
    DALI_TEST_CHECK(LoadEnvironmentMap(upperFile.path, data));
    DALI_TEST_EQUALS(data.mPixelData.Count(), 6u, TEST_LOCATION);
    DALI_TEST_EQUALS(data.mPixelData[0u][0u].GetPixelFormat(), entry.expectedFormat, TEST_LOCATION);

    Texture cubeTexture = data.GetTexture();
    DALI_TEST_CHECK(cubeTexture);
    DALI_TEST_EQUALS(cubeTexture.GetWidth(), 4u, TEST_LOCATION);
    DALI_TEST_EQUALS(cubeTexture.GetHeight(), 4u, TEST_LOCATION);
  }

  // Verify KTX 2.0 identifier, non-empty key-value metadata skip, and non-zero cubePadding (3x3 RGB8 = 27 bytes -> 1 byte cubePadding).
  {
    TestKtxHeader hdr       = MakeValidKtxHeader(0x8051u, 3u, 3u, 1u);
    hdr.identifier[5]       = 0x32u;
    hdr.identifier[6]       = 0x30u;
    hdr.bytesOfKeyValueData = 8u;
    DALI_TEST_CHECK(WriteTempKtxFile(upperFile.path, hdr, 27u, 27u));

    EnvironmentMapData data;
    DALI_TEST_CHECK(LoadEnvironmentMap(upperFile.path, data));
    DALI_TEST_EQUALS(data.mPixelData.Count(), 6u, TEST_LOCATION);
    DALI_TEST_EQUALS(data.mPixelData[0u][0u].GetPixelFormat(), Pixel::RGB888, TEST_LOCATION);
  }

  application.SendNotification();
  application.Render();
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderKtxInvalidInputsN(void)
{
  UiTestApplication application;
  ScopedTempFile    tempKtx(MakeTempPath("dali_ui_scene3d_test_invalid.ktx"));

  // 1. Empty and non-existent KTX paths.
  {
    EnvironmentMapData data;
    DALI_TEST_CHECK(!LoadKtxData("", data));
    DALI_TEST_CHECK(!LoadEnvironmentMap(MakeTempPath("non_existent_scene3d_env.ktx"), data));
    DALI_TEST_EQUALS(data.mPixelData.Count(), 0u, TEST_LOCATION);
  }

  // 2. File smaller than 64-byte KTX header.
  {
    std::ofstream out(tempKtx.path, std::ios::binary | std::ios::trunc);
    out.write("short", 5);
    out.close();

    EnvironmentMapData data;
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));
    DALI_TEST_EQUALS(data.mPixelData.Count(), 0u, TEST_LOCATION);
  }

  // 3. Invalid KTX magic identifier.
  {
    TestKtxHeader hdr = MakeValidKtxHeader(0x881Bu, 4u, 4u, 1u);
    hdr.identifier[1] = 'X';
    DALI_TEST_CHECK(WriteTempKtxFile(tempKtx.path, hdr, 96u, 96u));

    EnvironmentMapData data;
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));
    DALI_TEST_EQUALS(data.mPixelData.Count(), 0u, TEST_LOCATION);
  }

  // 4. Big-endian / corrupt endianness.
  {
    TestKtxHeader hdr = MakeValidKtxHeader(0x881Bu, 4u, 4u, 1u);
    hdr.endianness    = 0x01020304u;
    DALI_TEST_CHECK(WriteTempKtxFile(tempKtx.path, hdr, 96u, 96u));

    EnvironmentMapData data;
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));
  }

  // 5. Non-cubemap face count (faces = 1) or unsupported glInternalFormat.
  {
    TestKtxHeader hdr = MakeValidKtxHeader(0x881Bu, 4u, 4u, 1u);
    hdr.numberOfFaces = 1u;
    DALI_TEST_CHECK(WriteTempKtxFile(tempKtx.path, hdr, 96u, 96u));

    EnvironmentMapData data;
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));

    hdr               = MakeValidKtxHeader(0xDEADu, 4u, 4u, 1u);
    DALI_TEST_CHECK(WriteTempKtxFile(tempKtx.path, hdr, 96u, 96u));
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));
  }

  // 6. Corrupt huge key-value length (headerOnly.ktx pattern) and huge imageSize (OOM guard).
  {
    TestKtxHeader hdr       = MakeValidKtxHeader(0x881Bu, 4u, 4u, 1u);
    hdr.bytesOfKeyValueData = 0xFFFFFFFFu;
    DALI_TEST_CHECK(WriteTempKtxFile(tempKtx.path, hdr, 96u, 0u));

    EnvironmentMapData data;
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));

    hdr = MakeValidKtxHeader(0x881Bu, 4u, 4u, 1u);
    DALI_TEST_CHECK(WriteTempKtxFile(tempKtx.path, hdr, 0xFFFFFFFFu, 0u));
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));
    DALI_TEST_EQUALS(data.mPixelData.Count(), 0u, TEST_LOCATION);
  }

  // 7. Zero imageSize, under-sized uncompressed face, truncated mip header, and truncated face payload.
  {
    TestKtxHeader hdr = MakeValidKtxHeader(0x881Bu, 4u, 4u, 1u);
    DALI_TEST_CHECK(WriteTempKtxFile(tempKtx.path, hdr, 0u, 0u));

    EnvironmentMapData data;
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));

    DALI_TEST_CHECK(WriteTempKtxFile(tempKtx.path, hdr, 16u, 16u));
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));

    TestKtxHeader twoMipHdr = MakeValidKtxHeader(0x881Bu, 4u, 4u, 2u);
    DALI_TEST_CHECK(WriteTempKtxFile(tempKtx.path, twoMipHdr, 96u, 96u));
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));

    DALI_TEST_CHECK(WriteTempKtxFile(tempKtx.path, hdr, 96u, 16u));
    DALI_TEST_CHECK(!LoadEnvironmentMap(tempKtx.path, data));
    DALI_TEST_EQUALS(data.mPixelData.Count(), 0u, TEST_LOCATION);
    DALI_TEST_CHECK(!data.GetTexture());
  }

  // 8. EnvironmentMapData::GetTexture() rejects mismatched mipmap counts or empty face handles.
  {
    EnvironmentMapData data;
    DALI_TEST_CHECK(LoadEnvironmentMap(KTX_RADIANCE_RGB16F_URL, data));
    data.mPixelData[0u][0u] = PixelData();
    DALI_TEST_CHECK(!data.GetTexture());

    DALI_TEST_CHECK(LoadEnvironmentMap(KTX_RADIANCE_RGB16F_URL, data));
    data.mPixelData[5u].Resize(1u);
    DALI_TEST_CHECK(!data.GetTexture());
  }

  END_TEST;
}
