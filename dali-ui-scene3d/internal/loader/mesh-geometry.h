#pragma once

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

// EXTERNAL INCLUDES
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/rendering/geometry.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Holds the generated GPU Geometry handle and mesh metadata (local AABB and attribute availability).
 */
struct MeshGeometry
{
  Dali::Geometry geometry;
  Dali::Vector3  aabbMin{Dali::Vector3::ZERO};
  Dali::Vector3  aabbMax{Dali::Vector3::ZERO};
  bool           hasTexCoords{false};
  bool           hasNormals{false};
  bool           hasTangents{false};
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
