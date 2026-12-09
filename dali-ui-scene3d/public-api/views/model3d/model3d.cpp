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
#include <dali-ui-scene3d/public-api/views/model3d/model3d.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/views/model3d/model3d-impl.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
Model3D::Model3D()                              = default;
Model3D::~Model3D()                             = default;
Model3D::Model3D(const Model3D&)                = default;
Model3D::Model3D(Model3D&&) noexcept            = default;
Model3D& Model3D::operator=(const Model3D&)     = default;
Model3D& Model3D::operator=(Model3D&&) noexcept = default;

Model3D::Model3D(Internal::Model3D& implementation)
: View3D(implementation)
{
}

Model3D::Model3D(Dali::Internal::CustomActor* internal)
: View3D(internal)
{
  VerifyCustomActorPointer<Internal::Model3D>(internal);
}

Model3D Model3D::New()
{
  return Internal::Model3D::New();
}

Model3D Model3D::New(const Dali::String& modelUrl, const Dali::String& resourceDirectoryUrl)
{
  return Internal::Model3D::New(modelUrl, resourceDirectoryUrl);
}

Model3D Model3D::DownCast(BaseHandle handle)
{
  return View3D::DownCast<Model3D, Internal::Model3D>(handle);
}

Model3D::ResourceStatus Model3D::GetResourceStatus() const
{
  return Internal::GetImpl(*this).GetResourceStatus();
}

Model3D::ResourceReadySignalType& Model3D::ResourceReadySignal()
{
  return Internal::GetImpl(*this).ResourceReadySignal();
}

uint32_t Model3D::GetAnimationCount() const
{
  return Internal::GetImpl(*this).GetAnimationCount();
}

Dali::Animation Model3D::GetAnimation(uint32_t index) const
{
  return Internal::GetImpl(*this).GetAnimation(index);
}

Dali::Animation Model3D::GetAnimation(const Dali::String& animationName) const
{
  return Internal::GetImpl(*this).GetAnimation(animationName);
}

Dali::String Model3D::GetAnimationName(uint32_t index) const
{
  return Internal::GetImpl(*this).GetAnimationName(index);
}
} // namespace DALI_NAMESPACE::Ui::Scene3D
