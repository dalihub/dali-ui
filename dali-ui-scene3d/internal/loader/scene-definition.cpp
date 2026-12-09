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
#include <dali-ui-scene3d/internal/loader/scene-definition.h>

// EXTERNAL INCLUDES
#include <dali/public-api/common/dali-utility.h>
#include <dali/public-api/math/vector4.h>
#include <algorithm>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/resource-bundle.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
namespace
{
/**
 * @brief Recursively accumulates transformed mesh AABB corners across a node subtree.
 *
 * @param[in] scene SceneDefinition owning the nodes
 * @param[in] resources ResourceBundle providing mesh AABBs
 * @param[in] nodeIdx Current node index
 * @param[in] parentWorld Accumulated parent world transform
 * @param[in,out] visited Visited node guard against cyclic references
 * @param[in,out] hasBounds Whether at least one renderable bound has been accumulated
 * @param[in,out] accumMin Accumulated minimum corner
 * @param[in,out] accumMax Accumulated maximum corner
 */
void AccumulateNodeBounds(const SceneDefinition& scene,
                          const ResourceBundle&  resources,
                          Index                  nodeIdx,
                          const Dali::Matrix&    parentWorld,
                          std::vector<bool>&     visited,
                          bool&                  hasBounds,
                          Dali::Vector3&         accumMin,
                          Dali::Vector3&         accumMax)
{
  const NodeDefinition* node = scene.GetNode(nodeIdx);
  if(!node || !node->mIsVisible || visited[nodeIdx])
  {
    return;
  }
  visited[nodeIdx] = true;

  Dali::Matrix worldMatrix{false};
  Dali::Matrix::Multiply(worldMatrix, node->GetLocalSpace(), parentWorld);

  for(const auto& renderable : node->mRenderables)
  {
    if(renderable.mMeshIdx >= resources.mMeshes.size())
    {
      continue;
    }
    const auto& meshEntry = resources.mMeshes[renderable.mMeshIdx];
    if(!meshEntry.rawData.hasPositions && !meshEntry.gpuGeometry.geometry)
    {
      continue;
    }

    const Dali::Vector3 localMin = resources.IsGpuResourcesGenerated() ? meshEntry.gpuGeometry.aabbMin : meshEntry.rawData.aabbMin;
    const Dali::Vector3 localMax = resources.IsGpuResourcesGenerated() ? meshEntry.gpuGeometry.aabbMax : meshEntry.rawData.aabbMax;

    for(uint32_t corner = 0u; corner < 8u; ++corner)
    {
      const Dali::Vector4 localCorner(
        (corner & 1u) ? localMax.x : localMin.x,
        (corner & 2u) ? localMax.y : localMin.y,
        (corner & 4u) ? localMax.z : localMin.z,
        1.0f);
      const Dali::Vector4 worldCorner = worldMatrix * localCorner;
      const Dali::Vector3 point(worldCorner.x, worldCorner.y, worldCorner.z);

      if(!hasBounds)
      {
        accumMin  = point;
        accumMax  = point;
        hasBounds = true;
      }
      else
      {
        accumMin.x = Dali::Min(accumMin.x, point.x);
        accumMin.y = Dali::Min(accumMin.y, point.y);
        accumMin.z = Dali::Min(accumMin.z, point.z);
        accumMax.x = Dali::Max(accumMax.x, point.x);
        accumMax.y = Dali::Max(accumMax.y, point.y);
        accumMax.z = Dali::Max(accumMax.z, point.z);
      }
    }
  }

  for(Index childIdx : node->mChildren)
  {
    AccumulateNodeBounds(scene, resources, childIdx, worldMatrix, visited, hasBounds, accumMin, accumMax);
  }
}
} // namespace

Index SceneDefinition::AddNode(NodeDefinition&& node)
{
  const Index newIdx = static_cast<Index>(mNodes.size());
  if(node.mParentIdx != INVALID_INDEX && node.mParentIdx < mNodes.size())
  {
    auto& parentChildren = mNodes[node.mParentIdx].mChildren;
    if(std::find(parentChildren.begin(), parentChildren.end(), newIdx) == parentChildren.end())
    {
      parentChildren.push_back(newIdx);
    }
  }
  mNodes.push_back(std::move(node));
  return newIdx;
}

Index SceneDefinition::AddRootNode(Index iNode)
{
  if(iNode >= mNodes.size())
  {
    return INVALID_INDEX;
  }
  const Index rootSlot = static_cast<Index>(mRootNodeIds.size());
  mRootNodeIds.push_back(iNode);
  return rootSlot;
}

const std::vector<Index>& SceneDefinition::GetRoots() const
{
  return mRootNodeIds;
}

uint32_t SceneDefinition::GetNodeCount() const
{
  return static_cast<uint32_t>(mNodes.size());
}

const NodeDefinition* SceneDefinition::GetNode(Index iNode) const
{
  return (iNode < mNodes.size()) ? &mNodes[iNode] : nullptr;
}

NodeDefinition* SceneDefinition::GetNode(Index iNode)
{
  return (iNode < mNodes.size()) ? &mNodes[iNode] : nullptr;
}

Index SceneDefinition::AddAnimation(AnimationDefinition&& animation)
{
  const Index newIdx = static_cast<Index>(mAnimations.size());
  mAnimations.push_back(std::move(animation));
  return newIdx;
}

const std::vector<AnimationDefinition>& SceneDefinition::GetAnimations() const
{
  return mAnimations;
}

bool SceneDefinition::ComputeBoundingBox(const ResourceBundle& resources, Dali::Vector3& outMin, Dali::Vector3& outMax) const
{
  if(mNodes.empty())
  {
    return false;
  }

  std::vector<bool> visited(mNodes.size(), false);
  bool              hasBounds = false;
  Dali::Vector3     accumMin  = Dali::Vector3::ZERO;
  Dali::Vector3     accumMax  = Dali::Vector3::ZERO;

  if(!mRootNodeIds.empty())
  {
    for(Index rootIdx : mRootNodeIds)
    {
      AccumulateNodeBounds(*this, resources, rootIdx, Dali::Matrix::IDENTITY, visited, hasBounds, accumMin, accumMax);
    }
  }
  else
  {
    for(Index i = 0u; i < static_cast<Index>(mNodes.size()); ++i)
    {
      if(mNodes[i].mParentIdx == INVALID_INDEX)
      {
        AccumulateNodeBounds(*this, resources, i, Dali::Matrix::IDENTITY, visited, hasBounds, accumMin, accumMax);
      }
    }
  }

  if(hasBounds)
  {
    outMin = accumMin;
    outMax = accumMax;
  }
  return hasBounds;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
