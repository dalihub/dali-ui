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
#include <cstdint>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/animation-definition.h>
#include <dali-ui-scene3d/internal/loader/index.h>
#include <dali-ui-scene3d/internal/loader/node-definition.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
class ResourceBundle;

/**
 * @brief Stores the parsed node hierarchy of a 3D scene and computes scene-level bounding boxes.
 */
class SceneDefinition
{
public:
  /// @brief Default constructor.
  SceneDefinition() = default;

  /// @brief Destructor.
  ~SceneDefinition() = default;

  /// @brief Deleted copy constructor.
  SceneDefinition(const SceneDefinition&) = delete;

  /// @brief Deleted copy assignment operator.
  SceneDefinition& operator=(const SceneDefinition&) = delete;

  /// @brief Default move constructor.
  SceneDefinition(SceneDefinition&&) noexcept = default;

  /// @brief Default move assignment operator.
  SceneDefinition& operator=(SceneDefinition&&) noexcept = default;

  /**
   * @brief Appends a node to the scene and registers it as a child of its parent if mParentIdx is valid.
   *
   * @param[in] node NodeDefinition to move into the scene
   * @return Assigned runtime node index
   */
  Index AddNode(NodeDefinition&& node);

  /**
   * @brief Registers an existing node index as a scene root node.
   *
   * @param[in] iNode Index of the root node in this SceneDefinition
   * @return Index into the roots list, or INVALID_INDEX if @p iNode is out of range
   */
  Index AddRootNode(Index iNode);

  /**
   * @brief Returns the list of root node indices.
   *
   * @return Const reference to root node index vector
   */
  const std::vector<Index>& GetRoots() const;

  /**
   * @brief Returns the total number of nodes in the scene.
   *
   * @return Node count
   */
  uint32_t GetNodeCount() const;

  /**
   * @brief Retrieves a const pointer to the node at @p iNode.
   *
   * @param[in] iNode Node index
   * @return Pointer to the NodeDefinition, or nullptr if out of range
   */
  const NodeDefinition* GetNode(Index iNode) const;

  /**
   * @brief Retrieves a mutable pointer to the node at @p iNode.
   *
   * @param[in] iNode Node index
   * @return Pointer to the NodeDefinition, or nullptr if out of range
   */
  NodeDefinition* GetNode(Index iNode);

  /**
   * @brief Appends a decoded animation definition to the scene.
   *
   * @param[in] animation AnimationDefinition to move into the scene
   * @return Assigned animation index
   */
  Index AddAnimation(AnimationDefinition&& animation);

  /**
   * @brief Returns all decoded animation definitions in the scene.
   *
   * @return Const reference to animation definitions vector
   */
  const std::vector<AnimationDefinition>& GetAnimations() const;

  /**
   * @brief Computes the world-space axis-aligned bounding box of all visible renderables in the scene.
   *
   * @param[in] resources ResourceBundle containing decoded mesh AABBs
   * @param[out] outMin World-space minimum corner
   * @param[out] outMax World-space maximum corner
   * @return True if at least one mesh primitive contributed to the bounding box, false otherwise
   */
  bool ComputeBoundingBox(const class ResourceBundle& resources, Dali::Vector3& outMin, Dali::Vector3& outMax) const;

private:
  std::vector<NodeDefinition>      mNodes;
  std::vector<Index>               mRootNodeIds;
  std::vector<AnimationDefinition> mAnimations;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
