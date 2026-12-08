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
