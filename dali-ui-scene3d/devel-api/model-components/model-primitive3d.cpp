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
#include <dali-ui-scene3d/devel-api/model-components/model-primitive3d.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/model-components/model-primitive3d-impl.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
ModelPrimitive3D::ModelPrimitive3D()                                       = default;
ModelPrimitive3D::~ModelPrimitive3D()                                      = default;
ModelPrimitive3D::ModelPrimitive3D(const ModelPrimitive3D&)                = default;
ModelPrimitive3D::ModelPrimitive3D(ModelPrimitive3D&&) noexcept            = default;
ModelPrimitive3D& ModelPrimitive3D::operator=(const ModelPrimitive3D&)     = default;
ModelPrimitive3D& ModelPrimitive3D::operator=(ModelPrimitive3D&&) noexcept = default;

ModelPrimitive3D::ModelPrimitive3D(Internal::ModelPrimitive3D* internal)
: BaseHandle(internal)
{
}

ModelPrimitive3D ModelPrimitive3D::New()
{
  return ModelPrimitive3D(Internal::ModelPrimitive3D::NewForBaseHandle());
}

ModelPrimitive3D ModelPrimitive3D::DownCast(BaseHandle handle)
{
  return ModelPrimitive3D(dynamic_cast<Internal::ModelPrimitive3D*>(handle.GetObjectPtr()));
}

void ModelPrimitive3D::SetGeometry(Dali::Geometry geometry)
{
  Internal::GetImpl(*this).SetGeometry(geometry);
}

Dali::Geometry ModelPrimitive3D::GetGeometry() const
{
  return Internal::GetImpl(*this).GetGeometry();
}

void ModelPrimitive3D::SetMaterial(Material3D material)
{
  Internal::GetImpl(*this).SetMaterial(material);
}

Material3D ModelPrimitive3D::GetMaterial() const
{
  return Internal::GetImpl(*this).GetMaterial();
}
} // namespace DALI_NAMESPACE::Ui::Scene3D
