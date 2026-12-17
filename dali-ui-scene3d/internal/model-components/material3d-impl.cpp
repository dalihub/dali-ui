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
#include <dali-ui-scene3d/internal/model-components/material3d-impl.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/object/type-registry-helper.h>
#include <dali/public-api/common/dali-string-view.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/math/math-utils.h>
#include <algorithm>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
BaseHandle CreateMaterial3D()
{
  return Scene3D::Material3D::New();
}

DALI_TYPE_REGISTRATION_BEGIN(Scene3D::Material3D, Dali::BaseHandle, CreateMaterial3D);
DALI_TYPE_REGISTRATION_END()

template<typename T>
void SetOrRegisterUniform(Dali::Renderer& renderer, Dali::StringView name, const T& value)
{
  Dali::Property::Index index = renderer.GetPropertyIndex(name);
  if(index == Dali::Property::INVALID_INDEX)
  {
    renderer.RegisterProperty(Dali::String(name), value);
  }
  else
  {
    renderer.SetProperty(index, value);
  }
}

Dali::Sampler CreateDefaultSampler()
{
  Dali::Sampler sampler = Dali::Sampler::New();
  sampler.SetFilterMode(Dali::FilterMode::LINEAR, Dali::FilterMode::LINEAR);
  sampler.SetWrapMode(Dali::WrapMode::REPEAT, Dali::WrapMode::REPEAT);
  return sampler;
}
} // namespace

Material3DPtr Material3D::New()
{
  return Material3DPtr(new Material3D());
}

Material3D* Material3D::NewForBaseHandle()
{
  return new Material3D();
}

void Material3D::SetBaseColorFactor(const Vector4& factor)
{
  if(mBaseColorFactor != factor)
  {
    mBaseColorFactor = factor;
    NotifyObservers(MaterialModifyFlag::UNIFORM);
  }
}

Vector4 Material3D::GetBaseColorFactor() const
{
  return mBaseColorFactor;
}

void Material3D::SetBaseColorTexture(Dali::Texture texture)
{
  if(mBaseColorTexture != texture)
  {
    const bool hadTexture = static_cast<bool>(mBaseColorTexture);
    const bool hasTexture = static_cast<bool>(texture);
    mBaseColorTexture     = texture;

    MaterialModifyFlag flags = MaterialModifyFlag::TEXTURE;
    if(hadTexture != hasTexture)
    {
      flags |= MaterialModifyFlag::SHADER | MaterialModifyFlag::UNIFORM;
    }
    NotifyObservers(flags);
  }
}

Dali::Texture Material3D::GetBaseColorTexture() const
{
  return mBaseColorTexture;
}

void Material3D::SetBaseColorSampler(Dali::Sampler sampler)
{
  if(mBaseColorSampler != sampler)
  {
    mBaseColorSampler = sampler;
    if(mBaseColorTexture)
    {
      NotifyObservers(MaterialModifyFlag::TEXTURE);
    }
  }
}

Dali::Sampler Material3D::GetBaseColorSampler() const
{
  return mBaseColorSampler;
}

void Material3D::SetBaseColorTextureTransform(const Matrix3& transform, bool hasTransform)
{
  const bool hadTransform       = mHasBaseColorTextureTransform;
  mBaseColorTexCoordTransform   = transform;
  mHasBaseColorTextureTransform = hasTransform;

  MaterialModifyFlag flags = MaterialModifyFlag::UNIFORM;
  if(hadTransform != hasTransform)
  {
    flags |= MaterialModifyFlag::SHADER;
  }
  NotifyObservers(flags);
}

const Matrix3& Material3D::GetBaseColorTextureTransform() const
{
  return mBaseColorTexCoordTransform;
}

bool Material3D::HasBaseColorTextureTransform() const
{
  return mHasBaseColorTextureTransform;
}

void Material3D::SetMetallicFactor(float factor)
{
  if(!Dali::Equals(mMetallicFactor, factor))
  {
    mMetallicFactor = factor;
    NotifyObservers(MaterialModifyFlag::UNIFORM);
  }
}

float Material3D::GetMetallicFactor() const
{
  return mMetallicFactor;
}

void Material3D::SetRoughnessFactor(float factor)
{
  if(!Dali::Equals(mRoughnessFactor, factor))
  {
    mRoughnessFactor = factor;
    NotifyObservers(MaterialModifyFlag::UNIFORM);
  }
}

float Material3D::GetRoughnessFactor() const
{
  return mRoughnessFactor;
}

void Material3D::SetMetallicRoughnessTexture(Dali::Texture texture)
{
  if(mMetallicRoughnessTexture != texture)
  {
    const bool hadTexture     = static_cast<bool>(mMetallicRoughnessTexture);
    const bool hasTexture     = static_cast<bool>(texture);
    mMetallicRoughnessTexture = texture;

    MaterialModifyFlag flags = MaterialModifyFlag::TEXTURE;
    if(hadTexture != hasTexture)
    {
      flags |= MaterialModifyFlag::SHADER | MaterialModifyFlag::UNIFORM;
    }
    NotifyObservers(flags);
  }
}

Dali::Texture Material3D::GetMetallicRoughnessTexture() const
{
  return mMetallicRoughnessTexture;
}

void Material3D::SetMetallicRoughnessSampler(Dali::Sampler sampler)
{
  if(mMetallicRoughnessSampler != sampler)
  {
    mMetallicRoughnessSampler = sampler;
    if(mMetallicRoughnessTexture)
    {
      NotifyObservers(MaterialModifyFlag::TEXTURE);
    }
  }
}

Dali::Sampler Material3D::GetMetallicRoughnessSampler() const
{
  return mMetallicRoughnessSampler;
}

void Material3D::SetMetallicRoughnessTextureTransform(const Matrix3& transform, bool hasTransform)
{
  const bool hadTransform               = mHasMetallicRoughnessTextureTransform;
  mMetallicRoughnessTexCoordTransform   = transform;
  mHasMetallicRoughnessTextureTransform = hasTransform;

  MaterialModifyFlag flags = MaterialModifyFlag::UNIFORM;
  if(hadTransform != hasTransform)
  {
    flags |= MaterialModifyFlag::SHADER;
  }
  NotifyObservers(flags);
}

const Matrix3& Material3D::GetMetallicRoughnessTextureTransform() const
{
  return mMetallicRoughnessTexCoordTransform;
}

bool Material3D::HasMetallicRoughnessTextureTransform() const
{
  return mHasMetallicRoughnessTextureTransform;
}

void Material3D::SetNormalTexture(Dali::Texture texture)
{
  if(mNormalTexture != texture)
  {
    const bool hadTexture = static_cast<bool>(mNormalTexture);
    const bool hasTexture = static_cast<bool>(texture);
    mNormalTexture        = texture;

    MaterialModifyFlag flags = MaterialModifyFlag::TEXTURE;
    if(hadTexture != hasTexture)
    {
      flags |= MaterialModifyFlag::SHADER | MaterialModifyFlag::UNIFORM;
    }
    NotifyObservers(flags);
  }
}

Dali::Texture Material3D::GetNormalTexture() const
{
  return mNormalTexture;
}

void Material3D::SetNormalSampler(Dali::Sampler sampler)
{
  if(mNormalSampler != sampler)
  {
    mNormalSampler = sampler;
    if(mNormalTexture)
    {
      NotifyObservers(MaterialModifyFlag::TEXTURE);
    }
  }
}

Dali::Sampler Material3D::GetNormalSampler() const
{
  return mNormalSampler;
}

void Material3D::SetNormalScale(float scale)
{
  if(!Dali::Equals(mNormalScale, scale))
  {
    mNormalScale = scale;
    NotifyObservers(MaterialModifyFlag::UNIFORM);
  }
}

float Material3D::GetNormalScale() const
{
  return mNormalScale;
}

void Material3D::SetNormalTextureTransform(const Matrix3& transform, bool hasTransform)
{
  const bool hadTransform    = mHasNormalTextureTransform;
  mNormalTexCoordTransform   = transform;
  mHasNormalTextureTransform = hasTransform;

  MaterialModifyFlag flags = MaterialModifyFlag::UNIFORM;
  if(hadTransform != hasTransform)
  {
    flags |= MaterialModifyFlag::SHADER;
  }
  NotifyObservers(flags);
}

const Matrix3& Material3D::GetNormalTextureTransform() const
{
  return mNormalTexCoordTransform;
}

bool Material3D::HasNormalTextureTransform() const
{
  return mHasNormalTextureTransform;
}

void Material3D::SetOcclusionTexture(Dali::Texture texture)
{
  if(mOcclusionTexture != texture)
  {
    const bool hadTexture = static_cast<bool>(mOcclusionTexture);
    const bool hasTexture = static_cast<bool>(texture);
    mOcclusionTexture     = texture;

    MaterialModifyFlag flags = MaterialModifyFlag::TEXTURE;
    if(hadTexture != hasTexture)
    {
      flags |= MaterialModifyFlag::SHADER | MaterialModifyFlag::UNIFORM;
    }
    NotifyObservers(flags);
  }
}

Dali::Texture Material3D::GetOcclusionTexture() const
{
  return mOcclusionTexture;
}

void Material3D::SetOcclusionSampler(Dali::Sampler sampler)
{
  if(mOcclusionSampler != sampler)
  {
    mOcclusionSampler = sampler;
    if(mOcclusionTexture)
    {
      NotifyObservers(MaterialModifyFlag::TEXTURE);
    }
  }
}

Dali::Sampler Material3D::GetOcclusionSampler() const
{
  return mOcclusionSampler;
}

void Material3D::SetOcclusionStrength(float strength)
{
  if(!Dali::Equals(mOcclusionStrength, strength))
  {
    mOcclusionStrength = strength;
    NotifyObservers(MaterialModifyFlag::UNIFORM);
  }
}

float Material3D::GetOcclusionStrength() const
{
  return mOcclusionStrength;
}

void Material3D::SetOcclusionTextureTransform(const Matrix3& transform, bool hasTransform)
{
  const bool hadTransform       = mHasOcclusionTextureTransform;
  mOcclusionTexCoordTransform   = transform;
  mHasOcclusionTextureTransform = hasTransform;

  MaterialModifyFlag flags = MaterialModifyFlag::UNIFORM;
  if(hadTransform != hasTransform)
  {
    flags |= MaterialModifyFlag::SHADER;
  }
  NotifyObservers(flags);
}

const Matrix3& Material3D::GetOcclusionTextureTransform() const
{
  return mOcclusionTexCoordTransform;
}

bool Material3D::HasOcclusionTextureTransform() const
{
  return mHasOcclusionTextureTransform;
}

void Material3D::SetEmissiveFactor(const Dali::Vector3& factor)
{
  if(mEmissiveFactor != factor)
  {
    mEmissiveFactor = factor;
    NotifyObservers(MaterialModifyFlag::UNIFORM);
  }
}

Dali::Vector3 Material3D::GetEmissiveFactor() const
{
  return mEmissiveFactor;
}

void Material3D::SetEmissiveTexture(Dali::Texture texture)
{
  if(mEmissiveTexture != texture)
  {
    const bool hadTexture = static_cast<bool>(mEmissiveTexture);
    const bool hasTexture = static_cast<bool>(texture);
    mEmissiveTexture      = texture;

    MaterialModifyFlag flags = MaterialModifyFlag::TEXTURE;
    if(hadTexture != hasTexture)
    {
      flags |= MaterialModifyFlag::SHADER | MaterialModifyFlag::UNIFORM;
    }
    NotifyObservers(flags);
  }
}

Dali::Texture Material3D::GetEmissiveTexture() const
{
  return mEmissiveTexture;
}

void Material3D::SetEmissiveSampler(Dali::Sampler sampler)
{
  if(mEmissiveSampler != sampler)
  {
    mEmissiveSampler = sampler;
    if(mEmissiveTexture)
    {
      NotifyObservers(MaterialModifyFlag::TEXTURE);
    }
  }
}

Dali::Sampler Material3D::GetEmissiveSampler() const
{
  return mEmissiveSampler;
}

void Material3D::SetEmissiveTextureTransform(const Matrix3& transform, bool hasTransform)
{
  const bool hadTransform      = mHasEmissiveTextureTransform;
  mEmissiveTexCoordTransform   = transform;
  mHasEmissiveTextureTransform = hasTransform;

  MaterialModifyFlag flags = MaterialModifyFlag::UNIFORM;
  if(hadTransform != hasTransform)
  {
    flags |= MaterialModifyFlag::SHADER;
  }
  NotifyObservers(flags);
}

const Matrix3& Material3D::GetEmissiveTextureTransform() const
{
  return mEmissiveTexCoordTransform;
}

bool Material3D::HasEmissiveTextureTransform() const
{
  return mHasEmissiveTextureTransform;
}

void Material3D::SetDoubleSidedEnabled(bool enabled)
{
  if(mDoubleSidedEnabled != enabled)
  {
    mDoubleSidedEnabled = enabled;
    NotifyObservers(MaterialModifyFlag::STATE);
  }
}

bool Material3D::IsDoubleSidedEnabled() const
{
  return mDoubleSidedEnabled;
}

void Material3D::SetAlphaMode(Scene3D::Material3D::AlphaMode mode)
{
  if(mAlphaMode != mode)
  {
    mAlphaMode = mode;
    NotifyObservers(MaterialModifyFlag::SHADER | MaterialModifyFlag::UNIFORM | MaterialModifyFlag::STATE);
  }
}

Scene3D::Material3D::AlphaMode Material3D::GetAlphaMode() const
{
  return mAlphaMode;
}

void Material3D::SetAlphaCutoff(float cutoff)
{
  if(!Dali::Equals(mAlphaCutoff, cutoff))
  {
    mAlphaCutoff = cutoff;
    NotifyObservers(MaterialModifyFlag::UNIFORM);
  }
}

float Material3D::GetAlphaCutoff() const
{
  return mAlphaCutoff;
}

ShaderKey Material3D::GetShaderKey() const
{
  ShaderKey key;
  key.alphaMode                     = mAlphaMode;
  key.hasBaseColorTexture           = static_cast<bool>(mBaseColorTexture);
  key.hasBaseColorTransform         = key.hasBaseColorTexture && mHasBaseColorTextureTransform;
  key.hasMetallicRoughnessTexture   = static_cast<bool>(mMetallicRoughnessTexture);
  key.hasMetallicRoughnessTransform = key.hasMetallicRoughnessTexture && mHasMetallicRoughnessTextureTransform;
  key.hasNormalTexture              = static_cast<bool>(mNormalTexture);
  key.hasNormalTransform            = key.hasNormalTexture && mHasNormalTextureTransform;
  key.hasOcclusionTexture           = static_cast<bool>(mOcclusionTexture);
  key.hasOcclusionTransform         = key.hasOcclusionTexture && mHasOcclusionTextureTransform;
  key.hasEmissiveTexture            = static_cast<bool>(mEmissiveTexture);
  key.hasEmissiveTransform          = key.hasEmissiveTexture && mHasEmissiveTextureTransform;
  return key;
}

uint32_t Material3D::PopulateTextureSet(Dali::TextureSet& textureSet, bool hasTexCoord, uint32_t startSlot) const
{
  if(!hasTexCoord)
  {
    return startSlot;
  }

  uint32_t slot = startSlot;
  auto     bind = [&](const Dali::Texture& texture, const Dali::Sampler& sampler)
  {
    if(texture)
    {
      textureSet.SetTexture(slot, texture);
      textureSet.SetSampler(slot, sampler ? sampler : CreateDefaultSampler());
      ++slot;
    }
  };

  bind(mBaseColorTexture, mBaseColorSampler);
  bind(mMetallicRoughnessTexture, mMetallicRoughnessSampler);
  bind(mNormalTexture, mNormalSampler);
  bind(mOcclusionTexture, mOcclusionSampler);
  bind(mEmissiveTexture, mEmissiveSampler);

  return slot;
}

Dali::TextureSet Material3D::CreateTextureSet() const
{
  Dali::TextureSet textureSet = Dali::TextureSet::New();
  PopulateTextureSet(textureSet, true);
  return textureSet;
}

void Material3D::ApplyRendererUniforms(Dali::Renderer& renderer) const
{
  SetOrRegisterUniform(renderer, "uBaseColorFactor", mBaseColorFactor);
  SetOrRegisterUniform(renderer, "uMetallicFactor", mMetallicFactor);
  SetOrRegisterUniform(renderer, "uRoughnessFactor", mRoughnessFactor);
  SetOrRegisterUniform(renderer, "uNormalScale", mNormalScale);
  SetOrRegisterUniform(renderer, "uOcclusionStrength", mOcclusionStrength);
  SetOrRegisterUniform(renderer, "uEmissiveFactor", mEmissiveFactor);
  if(mAlphaMode == Scene3D::Material3D::AlphaMode::MASK)
  {
    SetOrRegisterUniform(renderer, "uAlphaCutoff", mAlphaCutoff);
  }
  if(mBaseColorTexture && mHasBaseColorTextureTransform)
  {
    SetOrRegisterUniform(renderer, "uBaseColorTextureTransform", mBaseColorTexCoordTransform);
  }
  if(mMetallicRoughnessTexture && mHasMetallicRoughnessTextureTransform)
  {
    SetOrRegisterUniform(renderer, "uMetallicRoughnessTextureTransform", mMetallicRoughnessTexCoordTransform);
  }
  if(mNormalTexture && mHasNormalTextureTransform)
  {
    SetOrRegisterUniform(renderer, "uNormalTextureTransform", mNormalTexCoordTransform);
  }
  if(mOcclusionTexture && mHasOcclusionTextureTransform)
  {
    SetOrRegisterUniform(renderer, "uOcclusionTextureTransform", mOcclusionTexCoordTransform);
  }
  if(mEmissiveTexture && mHasEmissiveTextureTransform)
  {
    SetOrRegisterUniform(renderer, "uEmissiveTextureTransform", mEmissiveTexCoordTransform);
  }
}

void Material3D::ApplyRendererState(Dali::Renderer& renderer) const
{
  const bool isBlend = (mAlphaMode == Scene3D::Material3D::AlphaMode::BLEND);
  renderer.SetProperty(Dali::Renderer::Property::DEPTH_TEST_MODE, Dali::DepthTestMode::ON);
  renderer.SetProperty(Dali::Renderer::Property::DEPTH_FUNCTION, Dali::DepthFunction::LESS_EQUAL);
  renderer.SetProperty(Dali::Renderer::Property::DEPTH_WRITE_MODE, isBlend ? Dali::DepthWriteMode::OFF : Dali::DepthWriteMode::ON);
  renderer.SetProperty(Dali::Renderer::Property::BLEND_MODE, isBlend ? Dali::BlendMode::ON : Dali::BlendMode::USE_ACTOR_OPACITY);
  renderer.SetProperty(Dali::Renderer::Property::FACE_CULLING_MODE, mDoubleSidedEnabled ? Dali::FaceCullingMode::NONE : Dali::FaceCullingMode::BACK);
}

void Material3D::AddObserver(MaterialModifyObserver* observer)
{
  if(!observer)
  {
    return;
  }
  for(auto& entry : mObservers)
  {
    if(entry.first == observer)
    {
      entry.second = true;
      return;
    }
  }
  mObservers.emplace_back(observer, true);
}

void Material3D::RemoveObserver(MaterialModifyObserver* observer)
{
  for(size_t i = 0u; i < mObservers.size(); ++i)
  {
    if(mObservers[i].first == observer)
    {
      if(mObserverNotifying)
      {
        mObservers[i].second = false;
      }
      else
      {
        mObservers.erase(mObservers.begin() + static_cast<std::ptrdiff_t>(i));
      }
      return;
    }
  }
}

void Material3D::NotifyObservers(MaterialModifyFlag flags)
{
  if(flags == MaterialModifyFlag::NONE || mObserverNotifying || mObservers.empty())
  {
    return;
  }

  Scene3D::Material3D selfHandle(this);
  mObserverNotifying    = true;
  const size_t countNow = mObservers.size();
  for(size_t i = 0u; i < countNow; ++i)
  {
    if(mObservers[i].second)
    {
      mObservers[i].first->OnMaterialModified(selfHandle, flags);
    }
  }
  mObserverNotifying = false;

  mObservers.erase(std::remove_if(mObservers.begin(), mObservers.end(), [](const auto& entry)
  { return !entry.second; }),
                   mObservers.end());
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
