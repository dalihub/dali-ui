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
#include <dali/public-api/rendering/texture.h>
#include <cstdint>
#include <string>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/blend-shape-details.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Holds the generated GPU Geometry handle and mesh metadata (local AABB, skinning, and morph target data).
 */
struct MeshGeometry
{
  Dali::Geometry           geometry;
  Dali::Texture            blendShapeGeometry;
  Dali::Vector3            aabbMin{Dali::Vector3::ZERO};
  Dali::Vector3            aabbMax{Dali::Vector3::ZERO};
  bool                     hasTexCoords{false};
  bool                     hasNormals{false};
  bool                     hasTangents{false};
  uint32_t                 jointSetCount{0u};
  bool                     hasMorphPositions{false};
  bool                     hasMorphNormals{false};
  bool                     hasMorphTangents{false};
  BlendShapeVersion        blendShapeVersion{BlendShapeVersion::INVALID};
  uint32_t                 blendShapeBufferOffset{0u};
  int32_t                  blendShapeComponents{0};
  std::vector<float>       blendShapeUnnormalizeFactors;
  std::vector<float>       blendShapeWeights;
  std::vector<std::string> blendShapeNames;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
