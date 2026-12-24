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
#include <dali-ui-scene3d/internal/loader/environment-map-loader.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/images/pixel-buffer-devel.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/adaptor-framework/image-loading.h>
#include <dali/public-api/images/pixel-buffer.h>
#include <dali/public-api/images/pixel.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/ktx-loader.h>
#include <dali-ui-scene3d/internal/loader/utils.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
namespace
{
constexpr uint32_t CUBEMAP_FACE_COUNT             = 6u;
constexpr uint32_t NUMBER_OF_ENVIRONMENT_MAP_TYPE = 5u;
constexpr uint32_t NUMBER_OF_CUBE_MAP_TYPE        = 4u;
constexpr uint32_t MAX_EQUIRECT_FACE_SIZE         = 1024u;
constexpr float    PI_F                           = 3.14159265358979323846f;

enum CubeLayoutType : uint32_t
{
  CROSS_HORIZONTAL = 0u,
  ARRAY_HORIZONTAL = 1u,
  CROSS_VERTICAL   = 2u,
  ARRAY_VERTICAL   = 3u,
  EQUIRECTANGULAR  = 4u
};

constexpr uint32_t CUBEMAP_INDEX_X[NUMBER_OF_CUBE_MAP_TYPE][CUBEMAP_FACE_COUNT] = {
  {2u, 0u, 1u, 1u, 1u, 3u},
  {0u, 1u, 2u, 3u, 4u, 5u},
  {1u, 1u, 1u, 1u, 0u, 2u},
  {0u, 0u, 0u, 0u, 0u, 0u},
};

constexpr uint32_t CUBEMAP_INDEX_Y[NUMBER_OF_CUBE_MAP_TYPE][CUBEMAP_FACE_COUNT] = {
  {1u, 1u, 0u, 2u, 1u, 1u},
  {0u, 0u, 0u, 0u, 0u, 0u},
  {1u, 3u, 0u, 2u, 1u, 1u},
  {0u, 1u, 2u, 3u, 4u, 5u},
};

constexpr uint32_t CUBEMAP_GRID_COLS[NUMBER_OF_CUBE_MAP_TYPE] = {4u, 6u, 3u, 1u};
constexpr uint32_t CUBEMAP_GRID_ROWS[NUMBER_OF_CUBE_MAP_TYPE] = {3u, 1u, 4u, 6u};

constexpr float EXPECTED_ASPECT_RATIOS[NUMBER_OF_ENVIRONMENT_MAP_TYPE] = {
  4.0f / 3.0f,
  6.0f / 1.0f,
  3.0f / 4.0f,
  1.0f / 6.0f,
  2.0f / 1.0f,
};

bool IsSupportedEquirectangularFormat(Dali::Pixel::Format format)
{
  switch(format)
  {
    case Dali::Pixel::RGB888:
    case Dali::Pixel::RGBA8888:
    case Dali::Pixel::L8:
    case Dali::Pixel::LA88:
      return true;
    default:
      return false;
  }
}

uint32_t ComputeMipmapLevels(uint32_t width, uint32_t height)
{
  const uint32_t minDimension = std::min(width, height);
  if(minDimension == 0u)
  {
    return 1u;
  }
  return 1u + static_cast<uint32_t>(std::floor(std::log2(static_cast<double>(minDimension))));
}

CubeLayoutType DetectLayoutType(uint32_t imageWidth, uint32_t imageHeight, EnvironmentMapType requestedType)
{
  if(requestedType == EnvironmentMapType::EQUIRECTANGULAR)
  {
    return EQUIRECTANGULAR;
  }

  const float    aspectRatio = static_cast<float>(imageWidth) / static_cast<float>(imageHeight);
  const uint32_t typeCount   = (requestedType == EnvironmentMapType::CUBEMAP) ? NUMBER_OF_CUBE_MAP_TYPE : NUMBER_OF_ENVIRONMENT_MAP_TYPE;

  float          minDistance = FLT_MAX;
  CubeLayoutType bestType    = EQUIRECTANGULAR;
  for(uint32_t i = 0u; i < typeCount; ++i)
  {
    const float distance = std::fabs(aspectRatio - EXPECTED_ASPECT_RATIOS[i]);
    if(distance < minDistance)
    {
      minDistance = distance;
      bestType    = static_cast<CubeLayoutType>(i);
    }
  }
  return bestType;
}

Dali::PixelData CropCubeFace(const uint8_t*      sourceBuffer,
                             uint32_t            sourceWidth,
                             uint32_t            sourceHeight,
                             uint32_t            sourceStrideBytes,
                             Dali::Pixel::Format format,
                             uint32_t            bytesPerPixel,
                             uint32_t            xOffset,
                             uint32_t            yOffset,
                             uint32_t            faceWidth,
                             uint32_t            faceHeight)
{
  if(xOffset >= sourceWidth || yOffset >= sourceHeight)
  {
    return Dali::PixelData();
  }

  const uint32_t finalWidth  = std::min(faceWidth, sourceWidth - xOffset);
  const uint32_t finalHeight = std::min(faceHeight, sourceHeight - yOffset);
  if(finalWidth == 0u || finalHeight == 0u)
  {
    return Dali::PixelData();
  }

  const uint32_t destStride = finalWidth * bytesPerPixel;
  const uint32_t byteSize   = destStride * finalHeight;
  auto*          destBuffer = new uint8_t[byteSize];

  for(uint32_t row = 0u; row < finalHeight; ++row)
  {
    const uint8_t* srcRow = sourceBuffer + (yOffset + row) * sourceStrideBytes + xOffset * bytesPerPixel;
    std::memcpy(destBuffer + row * destStride, srcRow, destStride);
  }

  return Dali::PixelData::New(destBuffer, byteSize, finalWidth, finalHeight, format, Dali::PixelData::DELETE_ARRAY);
}

void GetCubeFaceDirection(uint32_t faceIndex, float s, float t, float& outDx, float& outDy, float& outDz)
{
  switch(faceIndex)
  {
    case 0u: // +X
      outDx = 1.0f;
      outDy = -t;
      outDz = -s;
      break;
    case 1u: // -X
      outDx = -1.0f;
      outDy = -t;
      outDz = s;
      break;
    case 2u: // +Y
      outDx = s;
      outDy = 1.0f;
      outDz = t;
      break;
    case 3u: // -Y
      outDx = s;
      outDy = -1.0f;
      outDz = -t;
      break;
    case 4u: // +Z
      outDx = s;
      outDy = -t;
      outDz = 1.0f;
      break;
    case 5u: // -Z
    default:
      outDx = -s;
      outDy = -t;
      outDz = -1.0f;
      break;
  }

  const float invLen = 1.0f / std::sqrt(outDx * outDx + outDy * outDy + outDz * outDz);
  outDx *= invLen;
  outDy *= invLen;
  outDz *= invLen;
}

bool ConvertEquirectangularToCubemap(const uint8_t*      sourceBuffer,
                                     uint32_t            sourceWidth,
                                     uint32_t            sourceHeight,
                                     uint32_t            sourceStrideBytes,
                                     Dali::Pixel::Format format,
                                     uint32_t            bytesPerPixel,
                                     EnvironmentMapData& outData)
{
  if(!IsSupportedEquirectangularFormat(format))
  {
    DALI_LOG_ERROR("Unsupported pixel format %d for equirectangular environment map\n", static_cast<int>(format));
    return false;
  }

  const uint32_t faceSize     = std::clamp(sourceHeight / 2u, 1u, MAX_EQUIRECT_FACE_SIZE);
  const uint32_t faceByteSize = faceSize * faceSize * bytesPerPixel;
  const int32_t  srcWidthI    = static_cast<int32_t>(sourceWidth);
  const int32_t  srcHeightI   = static_cast<int32_t>(sourceHeight);
  const float    invFaceSize  = 1.0f / static_cast<float>(faceSize);
  const float    srcWidthF    = static_cast<float>(sourceWidth);
  const float    srcHeightF   = static_cast<float>(sourceHeight);

  Dali::Vector<Dali::Vector<Dali::PixelData>> faces;
  faces.Resize(CUBEMAP_FACE_COUNT);

  for(uint32_t faceIndex = 0u; faceIndex < CUBEMAP_FACE_COUNT; ++faceIndex)
  {
    auto* destBuffer = new uint8_t[faceByteSize];

    for(uint32_t py = 0u; py < faceSize; ++py)
    {
      const float t = (2.0f * (static_cast<float>(py) + 0.5f) * invFaceSize) - 1.0f;

      for(uint32_t px = 0u; px < faceSize; ++px)
      {
        const float s = (2.0f * (static_cast<float>(px) + 0.5f) * invFaceSize) - 1.0f;

        float dx = 0.0f;
        float dy = 0.0f;
        float dz = 0.0f;
        GetCubeFaceDirection(faceIndex, s, t, dx, dy, dz);

        float u = std::atan2(dz, dx) / (2.0f * PI_F) + 0.5f;
        u -= std::floor(u);

        const float clampedDy = std::clamp(dy, -1.0f, 1.0f);
        const float v         = std::clamp(0.5f - std::asin(clampedDy) / PI_F, 0.0f, 1.0f);

        const float   srcX = u * srcWidthF - 0.5f;
        const float   srcY = v * srcHeightF - 0.5f;
        const int32_t x0I  = static_cast<int32_t>(std::floor(srcX));
        const int32_t y0I  = static_cast<int32_t>(std::floor(srcY));
        const float   fx   = srcX - static_cast<float>(x0I);
        const float   fy   = srcY - static_cast<float>(y0I);

        auto wrapX = [srcWidthI](int32_t x) -> uint32_t
        {
          int32_t wrapped = x % srcWidthI;
          if(wrapped < 0)
          {
            wrapped += srcWidthI;
          }
          return static_cast<uint32_t>(wrapped);
        };

        const uint32_t x0 = wrapX(x0I);
        const uint32_t x1 = wrapX(x0I + 1);
        const uint32_t y0 = static_cast<uint32_t>(std::clamp(y0I, 0, srcHeightI - 1));
        const uint32_t y1 = static_cast<uint32_t>(std::clamp(y0I + 1, 0, srcHeightI - 1));

        const uint8_t* p00 = sourceBuffer + y0 * sourceStrideBytes + x0 * bytesPerPixel;
        const uint8_t* p10 = sourceBuffer + y0 * sourceStrideBytes + x1 * bytesPerPixel;
        const uint8_t* p01 = sourceBuffer + y1 * sourceStrideBytes + x0 * bytesPerPixel;
        const uint8_t* p11 = sourceBuffer + y1 * sourceStrideBytes + x1 * bytesPerPixel;

        const float w00 = (1.0f - fx) * (1.0f - fy);
        const float w10 = fx * (1.0f - fy);
        const float w01 = (1.0f - fx) * fy;
        const float w11 = fx * fy;

        uint8_t* dstPixel = destBuffer + (py * faceSize + px) * bytesPerPixel;
        for(uint32_t channel = 0u; channel < bytesPerPixel; ++channel)
        {
          const float blended =
            static_cast<float>(p00[channel]) * w00 +
            static_cast<float>(p10[channel]) * w10 +
            static_cast<float>(p01[channel]) * w01 +
            static_cast<float>(p11[channel]) * w11;
          dstPixel[channel] = static_cast<uint8_t>(std::clamp(blended + 0.5f, 0.0f, 255.0f));
        }
      }
    }

    faces[faceIndex].Resize(1u);
    faces[faceIndex][0u] = Dali::PixelData::New(destBuffer, faceByteSize, faceSize, faceSize, format, Dali::PixelData::DELETE_ARRAY);
  }

  outData.mPixelData = std::move(faces);
  outData.SetEnvironmentMapType(EnvironmentMapType::CUBEMAP);
  outData.SetMipmapLevels(ComputeMipmapLevels(faceSize, faceSize));
  return true;
}
} // namespace

bool LoadEnvironmentMap(const std::string& environmentMapUrl, EnvironmentMapData& outData, bool convertEquirectangularToCubemap)
{
  outData.mPixelData.Clear();

  if(environmentMapUrl.empty())
  {
    return false;
  }

  if(GetLowercaseExtension(environmentMapUrl) == ".ktx")
  {
    return LoadKtxData(environmentMapUrl, outData);
  }

  Dali::PixelBuffer pixelBuffer = Dali::LoadImageFromFile(Dali::Integration::ToDaliStringView(environmentMapUrl));
  if(!pixelBuffer)
  {
    DALI_LOG_ERROR("Failed to load environment map image '%s'\n", environmentMapUrl.c_str());
    return false;
  }

  const uint32_t            imageWidth   = pixelBuffer.GetWidth();
  const uint32_t            imageHeight  = pixelBuffer.GetHeight();
  const Dali::Pixel::Format format       = pixelBuffer.GetPixelFormat();
  const uint8_t*            sourceBuffer = pixelBuffer.GetBuffer();

  if(!sourceBuffer || imageWidth == 0u || imageHeight == 0u || Dali::Pixel::IsCompressed(format))
  {
    DALI_LOG_ERROR("Invalid or compressed environment map image '%s'\n", environmentMapUrl.c_str());
    return false;
  }

  const uint32_t bytesPerPixel = Dali::Pixel::GetBytesPerPixel(format);
  if(bytesPerPixel == 0u)
  {
    return false;
  }

  const uint32_t rawStride         = pixelBuffer.GetStrideBytes();
  const uint32_t sourceStrideBytes = (rawStride > 0u) ? rawStride : (imageWidth * bytesPerPixel);

  const CubeLayoutType layoutType = DetectLayoutType(imageWidth, imageHeight, outData.GetEnvironmentMapType());
  if(layoutType == EQUIRECTANGULAR)
  {
    if(convertEquirectangularToCubemap)
    {
      return ConvertEquirectangularToCubemap(sourceBuffer, imageWidth, imageHeight, sourceStrideBytes, format, bytesPerPixel, outData);
    }

    Dali::PixelData pixelData = Dali::DevelPixelBuffer::Convert(pixelBuffer, true);
    if(!pixelData || pixelData.GetWidth() == 0u || pixelData.GetHeight() == 0u)
    {
      return false;
    }

    Dali::Vector<Dali::Vector<Dali::PixelData>> equirectData;
    equirectData.Resize(1u);
    equirectData[0u].Resize(1u);
    equirectData[0u][0u] = pixelData;

    outData.mPixelData = std::move(equirectData);
    outData.SetEnvironmentMapType(EnvironmentMapType::EQUIRECTANGULAR);
    outData.SetMipmapLevels(ComputeMipmapLevels(pixelData.GetWidth(), pixelData.GetHeight()));
    return true;
  }

  const uint32_t faceWidth  = imageWidth / CUBEMAP_GRID_COLS[layoutType];
  const uint32_t faceHeight = imageHeight / CUBEMAP_GRID_ROWS[layoutType];
  if(faceWidth == 0u || faceHeight == 0u)
  {
    return false;
  }

  Dali::Vector<Dali::Vector<Dali::PixelData>> faces;
  faces.Resize(CUBEMAP_FACE_COUNT);
  for(uint32_t faceIndex = 0u; faceIndex < CUBEMAP_FACE_COUNT; ++faceIndex)
  {
    const uint32_t xOffset = CUBEMAP_INDEX_X[layoutType][faceIndex] * faceWidth;
    const uint32_t yOffset = CUBEMAP_INDEX_Y[layoutType][faceIndex] * faceHeight;

    Dali::PixelData faceData = CropCubeFace(sourceBuffer,
                                            imageWidth,
                                            imageHeight,
                                            sourceStrideBytes,
                                            format,
                                            bytesPerPixel,
                                            xOffset,
                                            yOffset,
                                            faceWidth,
                                            faceHeight);
    if(!faceData)
    {
      return false;
    }

    faces[faceIndex].Resize(1u);
    faces[faceIndex][0u] = faceData;
  }

  outData.mPixelData = std::move(faces);
  outData.SetEnvironmentMapType(EnvironmentMapType::CUBEMAP);
  outData.SetMipmapLevels(ComputeMipmapLevels(faceWidth, faceHeight));
  return true;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
