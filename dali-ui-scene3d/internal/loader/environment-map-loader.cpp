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
} // namespace

bool LoadEnvironmentMap(const std::string& environmentMapUrl, EnvironmentMapData& outData)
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
