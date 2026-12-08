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
#include <dali-ui-scene3d/devel-api/model-components/model-node3d.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/model-components/model-node3d-impl.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
ModelNode3D::ModelNode3D()                                  = default;
ModelNode3D::~ModelNode3D()                                 = default;
ModelNode3D::ModelNode3D(const ModelNode3D&)                = default;
ModelNode3D::ModelNode3D(ModelNode3D&&) noexcept            = default;
ModelNode3D& ModelNode3D::operator=(const ModelNode3D&)     = default;
ModelNode3D& ModelNode3D::operator=(ModelNode3D&&) noexcept = default;

ModelNode3D::ModelNode3D(Internal::ModelNode3D& implementation)
: View3D(implementation)
{
}

ModelNode3D::ModelNode3D(Dali::Internal::CustomActor* internal)
: View3D(internal)
{
  VerifyCustomActorPointer<Internal::ModelNode3D>(internal);
}

ModelNode3D ModelNode3D::New()
{
  return Internal::ModelNode3D::New();
}

ModelNode3D ModelNode3D::DownCast(BaseHandle handle)
{
  return View3D::DownCast<ModelNode3D, Internal::ModelNode3D>(handle);
}

uint32_t ModelNode3D::GetModelPrimitiveCount() const
{
  return Internal::GetImpl(*this).GetModelPrimitiveCount();
}

ModelPrimitive3D ModelNode3D::GetModelPrimitive(uint32_t index) const
{
  return Internal::GetImpl(*this).GetModelPrimitive(index);
}

void ModelNode3D::AddModelPrimitive(ModelPrimitive3D primitive)
{
  Internal::GetImpl(*this).AddModelPrimitive(primitive);
}

void ModelNode3D::RemoveModelPrimitive(ModelPrimitive3D primitive)
{
  Internal::GetImpl(*this).RemoveModelPrimitive(primitive);
}
} // namespace DALI_NAMESPACE::Ui::Scene3D
