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
#include <cstdint>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Format version of encoded morph target / blend shape data.
 */
enum class BlendShapeVersion : uint32_t
{
  INVALID = 0u,
  VERSION_1_0,
  VERSION_2_0
};

/**
 * @brief Constants and component flags for morph target / blend shape uniforms.
 */
struct BlendShapes
{
  /// @brief Maximum number of morph targets supported by the PBR vertex shader.
  static constexpr uint32_t MAX_BLEND_SHAPE_NUMBER = 256u;

  /**
   * @brief Bitmask flags describing which vertex attributes are morphed.
   */
  struct Component
  {
    enum : int32_t
    {
      POSITIONS = 0x1,
      NORMALS   = 0x2,
      TANGENTS  = 0x4
    };
  };

  static constexpr const char* NUMBER_OF_BLEND_SHAPES = "uNumberOfBlendShapes";
  static constexpr const char* UNNORMALIZE_FACTOR     = "uBlendShapeUnnormalizeFactor";
  static constexpr const char* COMPONENT_SIZE         = "uBlendShapeComponentSize";
  static constexpr const char* COMPONENTS             = "blendShapeComponents";
  static constexpr const char* WEIGHTS_UNIFORM        = "uBlendShapeWeight";

  BlendShapes() = delete;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
