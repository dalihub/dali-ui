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
#include <dali/public-api/math/quaternion.h>
#include <dali/public-api/math/vector3.h>
#include <cstdint>
#include <string>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/index.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Describes a single animated property channel decoded from a glTF 2.0 animation.
 */
struct AnimationChannel
{
  /**
   * @brief Target transform property animated by this channel.
   */
  enum class TargetPath : uint32_t
  {
    TRANSLATION = 0u,
    ROTATION,
    SCALE,
    WEIGHTS
  };

  /**
   * @brief Keyframe interpolation algorithm defined in glTF 2.0.
   */
  enum class Interpolation : uint32_t
  {
    LINEAR = 0u,
    STEP,
    CUBICSPLINE
  };

  Index                         mTargetNodeIdx{INVALID_INDEX};
  TargetPath                    mTargetPath{TargetPath::TRANSLATION};
  Interpolation                 mInterpolation{Interpolation::LINEAR};
  uint32_t                      mWeightIndex{0u};
  std::vector<float>            mTimeStamps;
  std::vector<Dali::Vector3>    mVec3Values;
  std::vector<Dali::Quaternion> mQuatValues;
  std::vector<float>            mFloatValues;
};

/**
 * @brief Holds decoded CPU keyframe channels for a single glTF 2.0 animation.
 */
struct AnimationDefinition
{
  std::string                   mName;
  float                         mDuration{0.0f};
  std::vector<AnimationChannel> mChannels;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
