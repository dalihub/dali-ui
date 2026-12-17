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
#include <dali/public-api/math/matrix.h>
#include <cstdint>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/index.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Constants for skeletal skinning shader uniforms and limits.
 */
struct Skinning
{
  /// @brief Maximum number of joints supported by UNIFORM_BLOCK Bones (256 mat4s).
  static constexpr uint32_t MAX_JOINTS = 256u;

  /// @brief Maximum number of VEC4 joint/weight attribute sets per vertex (JOINTS_0..3, WEIGHTS_0..3).
  static constexpr uint32_t MAX_JOINT_SETS = 4u;

  /// @brief Shader uniform array name inside UNIFORM_BLOCK Bones.
  static constexpr const char* BONE_UNIFORM_NAME = "uBone";

  Skinning() = delete;
};

/**
 * @brief Describes a parsed glTF skin (skeleton root and ordered joint list with inverse bind matrices).
 */
struct SkeletonDefinition
{
  /**
   * @brief Binds a runtime joint node index to its mesh-space inverse bind matrix.
   */
  struct Joint
  {
    Index        mNodeIdx{INVALID_INDEX};
    Dali::Matrix mInverseBindMatrix{Dali::Matrix::IDENTITY};
  };

  Index              mRootNodeIdx{INVALID_INDEX};
  std::vector<Joint> mJoints;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
