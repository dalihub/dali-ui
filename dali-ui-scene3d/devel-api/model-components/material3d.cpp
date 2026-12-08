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
#include <dali-ui-scene3d/devel-api/model-components/material3d.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/model-components/material3d-impl.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
Material3D::Material3D()                                 = default;
Material3D::~Material3D()                                = default;
Material3D::Material3D(const Material3D&)                = default;
Material3D::Material3D(Material3D&&) noexcept            = default;
Material3D& Material3D::operator=(const Material3D&)     = default;
Material3D& Material3D::operator=(Material3D&&) noexcept = default;

Material3D::Material3D(Internal::Material3D* internal)
: BaseHandle(internal)
{
}

Material3D Material3D::New()
{
  return Material3D(Internal::Material3D::NewForBaseHandle());
}

Material3D Material3D::DownCast(BaseHandle handle)
{
  return Material3D(dynamic_cast<Internal::Material3D*>(handle.GetObjectPtr()));
}

void Material3D::SetBaseColorFactor(const Vector4& factor)
{
  Internal::GetImpl(*this).SetBaseColorFactor(factor);
}

Vector4 Material3D::GetBaseColorFactor() const
{
  return Internal::GetImpl(*this).GetBaseColorFactor();
}

void Material3D::SetBaseColorTexture(Dali::Texture texture)
{
  Internal::GetImpl(*this).SetBaseColorTexture(texture);
}

Dali::Texture Material3D::GetBaseColorTexture() const
{
  return Internal::GetImpl(*this).GetBaseColorTexture();
}

void Material3D::SetBaseColorSampler(Dali::Sampler sampler)
{
  Internal::GetImpl(*this).SetBaseColorSampler(sampler);
}

Dali::Sampler Material3D::GetBaseColorSampler() const
{
  return Internal::GetImpl(*this).GetBaseColorSampler();
}

void Material3D::SetMetallicFactor(float factor)
{
  Internal::GetImpl(*this).SetMetallicFactor(factor);
}

float Material3D::GetMetallicFactor() const
{
  return Internal::GetImpl(*this).GetMetallicFactor();
}

void Material3D::SetRoughnessFactor(float factor)
{
  Internal::GetImpl(*this).SetRoughnessFactor(factor);
}

float Material3D::GetRoughnessFactor() const
{
  return Internal::GetImpl(*this).GetRoughnessFactor();
}

void Material3D::SetMetallicRoughnessTexture(Dali::Texture texture)
{
  Internal::GetImpl(*this).SetMetallicRoughnessTexture(texture);
}

Dali::Texture Material3D::GetMetallicRoughnessTexture() const
{
  return Internal::GetImpl(*this).GetMetallicRoughnessTexture();
}

void Material3D::SetMetallicRoughnessSampler(Dali::Sampler sampler)
{
  Internal::GetImpl(*this).SetMetallicRoughnessSampler(sampler);
}

Dali::Sampler Material3D::GetMetallicRoughnessSampler() const
{
  return Internal::GetImpl(*this).GetMetallicRoughnessSampler();
}

void Material3D::SetNormalTexture(Dali::Texture texture)
{
  Internal::GetImpl(*this).SetNormalTexture(texture);
}

Dali::Texture Material3D::GetNormalTexture() const
{
  return Internal::GetImpl(*this).GetNormalTexture();
}

void Material3D::SetNormalSampler(Dali::Sampler sampler)
{
  Internal::GetImpl(*this).SetNormalSampler(sampler);
}

Dali::Sampler Material3D::GetNormalSampler() const
{
  return Internal::GetImpl(*this).GetNormalSampler();
}

void Material3D::SetNormalScale(float scale)
{
  Internal::GetImpl(*this).SetNormalScale(scale);
}

float Material3D::GetNormalScale() const
{
  return Internal::GetImpl(*this).GetNormalScale();
}

void Material3D::SetOcclusionTexture(Dali::Texture texture)
{
  Internal::GetImpl(*this).SetOcclusionTexture(texture);
}

Dali::Texture Material3D::GetOcclusionTexture() const
{
  return Internal::GetImpl(*this).GetOcclusionTexture();
}

void Material3D::SetOcclusionSampler(Dali::Sampler sampler)
{
  Internal::GetImpl(*this).SetOcclusionSampler(sampler);
}

Dali::Sampler Material3D::GetOcclusionSampler() const
{
  return Internal::GetImpl(*this).GetOcclusionSampler();
}

void Material3D::SetOcclusionStrength(float strength)
{
  Internal::GetImpl(*this).SetOcclusionStrength(strength);
}

float Material3D::GetOcclusionStrength() const
{
  return Internal::GetImpl(*this).GetOcclusionStrength();
}

void Material3D::SetEmissiveFactor(const Dali::Vector3& factor)
{
  Internal::GetImpl(*this).SetEmissiveFactor(factor);
}

Dali::Vector3 Material3D::GetEmissiveFactor() const
{
  return Internal::GetImpl(*this).GetEmissiveFactor();
}

void Material3D::SetEmissiveTexture(Dali::Texture texture)
{
  Internal::GetImpl(*this).SetEmissiveTexture(texture);
}

Dali::Texture Material3D::GetEmissiveTexture() const
{
  return Internal::GetImpl(*this).GetEmissiveTexture();
}

void Material3D::SetEmissiveSampler(Dali::Sampler sampler)
{
  Internal::GetImpl(*this).SetEmissiveSampler(sampler);
}

Dali::Sampler Material3D::GetEmissiveSampler() const
{
  return Internal::GetImpl(*this).GetEmissiveSampler();
}

void Material3D::SetDoubleSidedEnabled(bool enabled)
{
  Internal::GetImpl(*this).SetDoubleSidedEnabled(enabled);
}

bool Material3D::IsDoubleSidedEnabled() const
{
  return Internal::GetImpl(*this).IsDoubleSidedEnabled();
}

void Material3D::SetAlphaMode(AlphaMode mode)
{
  Internal::GetImpl(*this).SetAlphaMode(mode);
}

Material3D::AlphaMode Material3D::GetAlphaMode() const
{
  return Internal::GetImpl(*this).GetAlphaMode();
}

void Material3D::SetAlphaCutoff(float cutoff)
{
  Internal::GetImpl(*this).SetAlphaCutoff(cutoff);
}

float Material3D::GetAlphaCutoff() const
{
  return Internal::GetImpl(*this).GetAlphaCutoff();
}
} // namespace DALI_NAMESPACE::Ui::Scene3D
