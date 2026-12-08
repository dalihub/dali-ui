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
#include <dali-ui-scene3d/internal/loader/material-definition.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/adaptor-framework/image-loading-devel.h>
#include <dali/devel-api/images/pixel-buffer-devel.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/adaptor-framework/image-loading.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
namespace
{
constexpr SamplerFlags::Type FILTER_MODES_FROM_DALI[]{
  SamplerFlags::FILTER_LINEAR | SamplerFlags::FILTER_MIPMAP_NEAREST, // NONE
  SamplerFlags::FILTER_LINEAR,                                       // DEFAULT
  SamplerFlags::FILTER_NEAREST,                                      // NEAREST
  SamplerFlags::FILTER_LINEAR,                                       // LINEAR
  SamplerFlags::FILTER_NEAREST | SamplerFlags::FILTER_MIPMAP_NEAREST,
  SamplerFlags::FILTER_LINEAR | SamplerFlags::FILTER_MIPMAP_NEAREST,
  SamplerFlags::FILTER_NEAREST | SamplerFlags::FILTER_MIPMAP_LINEAR,
  SamplerFlags::FILTER_LINEAR | SamplerFlags::FILTER_MIPMAP_LINEAR,
};

constexpr SamplerFlags::Type WRAP_MODES_FROM_DALI[]{
  SamplerFlags::WRAP_CLAMP,  // DEFAULT
  SamplerFlags::WRAP_CLAMP,  // CLAMP_TO_EDGE
  SamplerFlags::WRAP_REPEAT, // REPEAT
  SamplerFlags::WRAP_MIRROR, // MIRRORED_REPEAT
};

constexpr Dali::FilterMode::Type FILTER_MODES_TO_DALI[]{
  Dali::FilterMode::NEAREST,
  Dali::FilterMode::LINEAR,
  Dali::FilterMode::NEAREST_MIPMAP_NEAREST,
  Dali::FilterMode::LINEAR_MIPMAP_NEAREST,
  Dali::FilterMode::NEAREST_MIPMAP_LINEAR,
  Dali::FilterMode::LINEAR_MIPMAP_LINEAR,
};

constexpr Dali::WrapMode::Type WRAP_MODES_TO_DALI[]{
  Dali::WrapMode::REPEAT,
  Dali::WrapMode::CLAMP_TO_EDGE,
  Dali::WrapMode::MIRRORED_REPEAT,
};

bool DecodeTextureRaw(bool                     hasTexture,
                      const TextureDefinition& textureDef,
                      const std::string&       resourceDirectoryUrl,
                      const char*              channelName,
                      Dali::PixelBuffer&       outPixelBuffer)
{
  outPixelBuffer = Dali::PixelBuffer();
  if(!hasTexture)
  {
    return true;
  }

  if(!textureDef.mTextureBuffer.Empty())
  {
    outPixelBuffer = Dali::LoadImageFromBuffer(textureDef.mTextureBuffer);
  }
  else if(!textureDef.mImageUri.empty())
  {
    const std::string fullImagePath = (textureDef.mImageUri.front() == '/')
                                        ? textureDef.mImageUri
                                        : (EnsureTrailingSlash(resourceDirectoryUrl) + textureDef.mImageUri);
    outPixelBuffer                  = Dali::LoadImageFromFile(Dali::Integration::ToDaliStringView(fullImagePath));
  }

  if(!outPixelBuffer)
  {
    DALI_LOG_ERROR("MaterialDefinition failed to decode %s '%s'\n", channelName, textureDef.mImageUri.c_str());
    return false;
  }
  return true;
}

void UploadTextureGpu(bool                     hasTexture,
                      const TextureDefinition& textureDef,
                      Dali::PixelBuffer&       inOutPixelBuffer,
                      Dali::Texture&           outTexture,
                      Dali::Sampler&           outSampler)
{
  if(!hasTexture)
  {
    inOutPixelBuffer.Reset();
    return;
  }

  outSampler = SamplerFlags::MakeSampler(textureDef.mSamplerFlags);
  if(inOutPixelBuffer)
  {
    Dali::PixelData pixelData = Dali::DevelPixelBuffer::Convert(inOutPixelBuffer, true);
    if(pixelData)
    {
      outTexture = Dali::Texture::New(
        Dali::TextureType::TEXTURE_2D,
        pixelData.GetPixelFormat(),
        pixelData.GetWidth(),
        pixelData.GetHeight());
      outTexture.Upload(pixelData);
      if(SamplerFlags::UsesMipmaps(textureDef.mSamplerFlags))
      {
        outTexture.GenerateMipmaps();
      }
    }
  }
  inOutPixelBuffer.Reset();
}
} // namespace

SamplerFlags::Type SamplerFlags::Encode(Dali::FilterMode::Type minFilter,
                                        Dali::FilterMode::Type magFilter,
                                        Dali::WrapMode::Type   wrapS,
                                        Dali::WrapMode::Type   wrapT) noexcept
{
  const auto minIdx = static_cast<size_t>(minFilter) < (sizeof(FILTER_MODES_FROM_DALI) / sizeof(FILTER_MODES_FROM_DALI[0]))
                        ? static_cast<size_t>(minFilter)
                        : 3u;
  const auto magIdx = static_cast<size_t>(magFilter) < (sizeof(FILTER_MODES_FROM_DALI) / sizeof(FILTER_MODES_FROM_DALI[0]))
                        ? static_cast<size_t>(magFilter)
                        : 3u;
  const auto sIdx   = static_cast<size_t>(wrapS) < (sizeof(WRAP_MODES_FROM_DALI) / sizeof(WRAP_MODES_FROM_DALI[0]))
                        ? static_cast<size_t>(wrapS)
                        : 2u;
  const auto tIdx   = static_cast<size_t>(wrapT) < (sizeof(WRAP_MODES_FROM_DALI) / sizeof(WRAP_MODES_FROM_DALI[0]))
                        ? static_cast<size_t>(wrapT)
                        : 2u;

  return static_cast<Type>(
    FILTER_MODES_FROM_DALI[minIdx] |
    ((FILTER_MODES_FROM_DALI[magIdx] & FILTER_MAG_MASK) << FILTER_MAG_SHIFT) |
    (WRAP_MODES_FROM_DALI[sIdx] << WRAP_S_SHIFT) |
    (WRAP_MODES_FROM_DALI[tIdx] << WRAP_T_SHIFT));
}

Dali::FilterMode::Type SamplerFlags::GetMinFilter(Type flags) noexcept
{
  const size_t idx = static_cast<size_t>(flags & FILTER_MIN_MASK);
  return (idx < sizeof(FILTER_MODES_TO_DALI) / sizeof(FILTER_MODES_TO_DALI[0]))
           ? FILTER_MODES_TO_DALI[idx]
           : Dali::FilterMode::LINEAR;
}

Dali::FilterMode::Type SamplerFlags::GetMagFilter(Type flags) noexcept
{
  const size_t idx = static_cast<size_t>((flags >> FILTER_MAG_SHIFT) & FILTER_MAG_MASK);
  return FILTER_MODES_TO_DALI[idx];
}

Dali::WrapMode::Type SamplerFlags::GetWrapS(Type flags) noexcept
{
  const size_t idx = static_cast<size_t>((flags >> WRAP_S_SHIFT) & WRAP_S_MASK);
  return (idx < sizeof(WRAP_MODES_TO_DALI) / sizeof(WRAP_MODES_TO_DALI[0]))
           ? WRAP_MODES_TO_DALI[idx]
           : Dali::WrapMode::REPEAT;
}

Dali::WrapMode::Type SamplerFlags::GetWrapT(Type flags) noexcept
{
  const size_t idx = static_cast<size_t>((flags >> WRAP_T_SHIFT) & WRAP_T_MASK);
  return (idx < sizeof(WRAP_MODES_TO_DALI) / sizeof(WRAP_MODES_TO_DALI[0]))
           ? WRAP_MODES_TO_DALI[idx]
           : Dali::WrapMode::REPEAT;
}

bool SamplerFlags::UsesMipmaps(Type flags) noexcept
{
  return (flags & MIPMAP_MASK) != 0u;
}

Dali::Sampler SamplerFlags::MakeSampler(Type flags)
{
  Dali::Sampler sampler = Dali::Sampler::New();
  sampler.SetFilterMode(GetMinFilter(flags), GetMagFilter(flags));
  sampler.SetWrapMode(GetWrapS(flags), GetWrapT(flags));
  return sampler;
}

bool MaterialDefinition::LoadRaw(const std::string& resourceDirectoryUrl, MaterialResource& outResource) const
{
  outResource = MaterialResource{};
  return DecodeTextureRaw(mHasBaseColorTexture, mBaseColorTexture, resourceDirectoryUrl, "baseColorTexture", outResource.mBaseColorPixelBuffer) &&
         DecodeTextureRaw(mHasMetallicRoughnessTexture, mMetallicRoughnessTexture, resourceDirectoryUrl, "metallicRoughnessTexture", outResource.mMetallicRoughnessPixelBuffer) &&
         DecodeTextureRaw(mHasNormalTexture, mNormalTexture, resourceDirectoryUrl, "normalTexture", outResource.mNormalPixelBuffer) &&
         DecodeTextureRaw(mHasOcclusionTexture, mOcclusionTexture, resourceDirectoryUrl, "occlusionTexture", outResource.mOcclusionPixelBuffer) &&
         DecodeTextureRaw(mHasEmissiveTexture, mEmissiveTexture, resourceDirectoryUrl, "emissiveTexture", outResource.mEmissivePixelBuffer);
}

void MaterialDefinition::LoadGpu(MaterialResource& inOutResource) const
{
  UploadTextureGpu(mHasBaseColorTexture, mBaseColorTexture, inOutResource.mBaseColorPixelBuffer, inOutResource.mBaseColorTexture, inOutResource.mBaseColorSampler);
  UploadTextureGpu(mHasMetallicRoughnessTexture, mMetallicRoughnessTexture, inOutResource.mMetallicRoughnessPixelBuffer, inOutResource.mMetallicRoughnessTexture, inOutResource.mMetallicRoughnessSampler);
  UploadTextureGpu(mHasNormalTexture, mNormalTexture, inOutResource.mNormalPixelBuffer, inOutResource.mNormalTexture, inOutResource.mNormalSampler);
  UploadTextureGpu(mHasOcclusionTexture, mOcclusionTexture, inOutResource.mOcclusionPixelBuffer, inOutResource.mOcclusionTexture, inOutResource.mOcclusionSampler);
  UploadTextureGpu(mHasEmissiveTexture, mEmissiveTexture, inOutResource.mEmissivePixelBuffer, inOutResource.mEmissiveTexture, inOutResource.mEmissiveSampler);
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
