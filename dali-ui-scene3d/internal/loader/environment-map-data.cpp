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
#include <dali-ui-scene3d/internal/loader/environment-map-data.h>

// EXTERNAL INCLUDES
#include <dali/public-api/images/pixel.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
namespace
{
constexpr uint32_t CUBEMAP_FACE_COUNT = 6u;
} // namespace

Dali::Texture EnvironmentMapData::GetTexture()
{
  if(mEnvironmentMapTexture)
  {
    return mEnvironmentMapTexture;
  }

  if(mEnvironmentMapType == EnvironmentMapType::EQUIRECTANGULAR)
  {
    if(mPixelData.Count() != 1u || mPixelData[0u].Empty())
    {
      return Dali::Texture();
    }

    const Dali::PixelData& imageData = mPixelData[0u][0u];
    if(!imageData || imageData.GetWidth() == 0u || imageData.GetHeight() == 0u)
    {
      return Dali::Texture();
    }

    const Dali::Pixel::Format format = imageData.GetPixelFormat();
    const uint32_t            width  = imageData.GetWidth();
    const uint32_t            height = imageData.GetHeight();

    Dali::Texture texture2D = Dali::Texture::New(Dali::TextureType::TEXTURE_2D, format, width, height);
    texture2D.Upload(imageData, 0u, 0u, 0u, 0u, width, height);

    if(!Dali::Pixel::IsCompressed(format))
    {
      texture2D.GenerateMipmaps();
    }

    mEnvironmentMapTexture = texture2D;
    return mEnvironmentMapTexture;
  }

  if(mPixelData.Count() != CUBEMAP_FACE_COUNT || mPixelData[0u].Empty())
  {
    return Dali::Texture();
  }

  const uint32_t mipCount = static_cast<uint32_t>(mPixelData[0u].Count());
  for(uint32_t faceIndex = 0u; faceIndex < CUBEMAP_FACE_COUNT; ++faceIndex)
  {
    if(mPixelData[faceIndex].Count() != mipCount)
    {
      return Dali::Texture();
    }
    for(uint32_t mipLevel = 0u; mipLevel < mipCount; ++mipLevel)
    {
      const Dali::PixelData& faceData = mPixelData[faceIndex][mipLevel];
      if(!faceData || faceData.GetWidth() == 0u || faceData.GetHeight() == 0u)
      {
        return Dali::Texture();
      }
    }
  }

  const Dali::PixelData&    baseFace = mPixelData[0u][0u];
  const Dali::Pixel::Format format   = baseFace.GetPixelFormat();
  const uint32_t            width    = baseFace.GetWidth();
  const uint32_t            height   = baseFace.GetHeight();

  Dali::Texture cubeTexture = Dali::Texture::New(Dali::TextureType::TEXTURE_CUBE, format, width, height);
  for(uint32_t faceIndex = 0u; faceIndex < CUBEMAP_FACE_COUNT; ++faceIndex)
  {
    for(uint32_t mipLevel = 0u; mipLevel < mipCount; ++mipLevel)
    {
      const Dali::PixelData& faceData = mPixelData[faceIndex][mipLevel];
      cubeTexture.Upload(faceData,
                         Dali::CubeMapLayer::POSITIVE_X + faceIndex,
                         mipLevel,
                         0u,
                         0u,
                         faceData.GetWidth(),
                         faceData.GetHeight());
    }
  }

  if(mipCount == 1u && !Dali::Pixel::IsCompressed(format))
  {
    cubeTexture.GenerateMipmaps();
  }

  mEnvironmentMapTexture = cubeTexture;
  return mEnvironmentMapTexture;
}

void EnvironmentMapData::SetEnvironmentMapType(EnvironmentMapType type)
{
  if(mEnvironmentMapType != type)
  {
    mEnvironmentMapTexture.Reset();
    mEnvironmentMapType = type;
  }
}

EnvironmentMapType EnvironmentMapData::GetEnvironmentMapType() const
{
  return mEnvironmentMapType;
}

void EnvironmentMapData::SetMipmapLevels(uint32_t mipmapLevels)
{
  mMipmapLevels = mipmapLevels;
}

uint32_t EnvironmentMapData::GetMipmapLevels() const
{
  return mMipmapLevels;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
