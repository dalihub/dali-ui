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
#include <dali/public-api/math/quaternion.h>
#include <dali/public-api/math/vector3.h>
#include <string>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/index.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Binds a mesh primitive entry to a material entry on a scene node.
 */
struct Renderable
{
  Index mMeshIdx{INVALID_INDEX};
  Index mMaterialIdx{INVALID_INDEX};
};

/**
 * @brief Describes a single node in a 3D scene hierarchy, including its local TRS transform and primitives.
 */
struct NodeDefinition
{
  std::string             mName;
  Dali::Vector3           mPosition{Dali::Vector3::ZERO};
  Dali::Quaternion        mOrientation{Dali::Quaternion::IDENTITY};
  Dali::Vector3           mScale{Dali::Vector3::ONE};
  bool                    mIsVisible{true};
  Index                   mParentIdx{INVALID_INDEX};
  Index                   mSkinIdx{INVALID_INDEX};
  std::vector<float>      mMorphWeights;
  std::vector<Renderable> mRenderables;
  std::vector<Index>      mChildren;

  /**
   * @brief Computes the local 4x4 transformation matrix from mScale, mOrientation, and mPosition.
   *
   * @return Column-major local transformation matrix
   */
  Dali::Matrix GetLocalSpace() const;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
