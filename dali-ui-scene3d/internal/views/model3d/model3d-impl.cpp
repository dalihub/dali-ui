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
#include <dali-ui-scene3d/internal/views/model3d/model3d-impl.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/object/type-registry-helper.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/animation/key-frames.h>
#include <dali/public-api/math/math-utils.h>
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/devel-api/model-components/material3d.h>
#include <dali-ui-scene3d/devel-api/model-components/model-primitive3d.h>
#include <dali-ui-scene3d/internal/common/model-cache-manager.h>
#include <dali-ui-scene3d/internal/loader/blend-shape-details.h>
#include <dali-ui-scene3d/internal/loader/skinning-details.h>
#include <dali-ui-scene3d/internal/model-components/material3d-impl.h>
#include <dali-ui-scene3d/internal/model-components/model-node3d-impl.h>
#include <dali-ui-scene3d/internal/model-components/model-primitive3d-impl.h>
#include <dali-ui-scene3d/internal/views/scene-view/scene-view-impl.h>
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>

using Dali::Integration::ToDaliString;
using Dali::Integration::ToStdString;

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
BaseHandle CreateModel3D()
{
  return Scene3D::Model3D::New();
}

DALI_TYPE_REGISTRATION_BEGIN(Scene3D::Model3D, Scene3D::View3D, CreateModel3D);
DALI_TYPE_REGISTRATION_END()

static constexpr Vector3 Y_DIRECTION(1.0f, -1.0f, 1.0f);

Scene3D::Material3D CreateMaterialFromEntry(const Loader::ResourceBundle::MaterialEntry& entry)
{
  const Loader::MaterialDefinition& matDef   = entry.definition;
  const Loader::MaterialResource&   matRes   = entry.gpuResource;
  Scene3D::Material3D               material = Scene3D::Material3D::New();

  material.SetBaseColorFactor(matDef.mBaseColorFactor);
  material.SetMetallicFactor(matDef.mMetallicFactor);
  material.SetRoughnessFactor(matDef.mRoughnessFactor);
  material.SetNormalScale(matDef.mNormalScale);
  material.SetOcclusionStrength(matDef.mOcclusionStrength);
  material.SetEmissiveFactor(matDef.mEmissiveFactor);
  material.SetDoubleSidedEnabled(matDef.mDoubleSided);
  material.SetAlphaCutoff(matDef.mAlphaCutoff);

  switch(matDef.mAlphaMode)
  {
    case Loader::MaterialAlphaMode::OPAQUE:
      material.SetAlphaMode(Scene3D::Material3D::AlphaMode::OPAQUE);
      break;
    case Loader::MaterialAlphaMode::MASK:
      material.SetAlphaMode(Scene3D::Material3D::AlphaMode::MASK);
      break;
    case Loader::MaterialAlphaMode::BLEND:
      material.SetAlphaMode(Scene3D::Material3D::AlphaMode::BLEND);
      break;
  }

  if(matDef.mHasBaseColorTexture && matRes.mBaseColorTexture)
  {
    material.SetBaseColorTexture(matRes.mBaseColorTexture);
    if(matRes.mBaseColorSampler)
    {
      material.SetBaseColorSampler(matRes.mBaseColorSampler);
    }
    if(matDef.mBaseColorTexture.mHasTransform)
    {
      GetImpl(material).SetBaseColorTextureTransform(matDef.mBaseColorTexture.mTransform, true);
    }
  }

  if(matDef.mHasMetallicRoughnessTexture && matRes.mMetallicRoughnessTexture)
  {
    material.SetMetallicRoughnessTexture(matRes.mMetallicRoughnessTexture);
    if(matRes.mMetallicRoughnessSampler)
    {
      material.SetMetallicRoughnessSampler(matRes.mMetallicRoughnessSampler);
    }
    if(matDef.mMetallicRoughnessTexture.mHasTransform)
    {
      GetImpl(material).SetMetallicRoughnessTextureTransform(matDef.mMetallicRoughnessTexture.mTransform, true);
    }
  }

  if(matDef.mHasNormalTexture && matRes.mNormalTexture)
  {
    material.SetNormalTexture(matRes.mNormalTexture);
    if(matRes.mNormalSampler)
    {
      material.SetNormalSampler(matRes.mNormalSampler);
    }
    if(matDef.mNormalTexture.mHasTransform)
    {
      GetImpl(material).SetNormalTextureTransform(matDef.mNormalTexture.mTransform, true);
    }
  }

  if(matDef.mHasOcclusionTexture && matRes.mOcclusionTexture)
  {
    material.SetOcclusionTexture(matRes.mOcclusionTexture);
    if(matRes.mOcclusionSampler)
    {
      material.SetOcclusionSampler(matRes.mOcclusionSampler);
    }
    if(matDef.mOcclusionTexture.mHasTransform)
    {
      GetImpl(material).SetOcclusionTextureTransform(matDef.mOcclusionTexture.mTransform, true);
    }
  }

  if(matDef.mHasEmissiveTexture && matRes.mEmissiveTexture)
  {
    material.SetEmissiveTexture(matRes.mEmissiveTexture);
    if(matRes.mEmissiveSampler)
    {
      material.SetEmissiveSampler(matRes.mEmissiveSampler);
    }
    if(matDef.mEmissiveTexture.mHasTransform)
    {
      GetImpl(material).SetEmissiveTextureTransform(matDef.mEmissiveTexture.mTransform, true);
    }
  }

  return material;
}

struct PendingSkinPrimitive
{
  Loader::Index             skinIdx{Loader::INVALID_INDEX};
  Scene3D::ModelPrimitive3D primitive{};
};

void RegisterNodeMorphWeights(Scene3D::ModelNode3D&         node,
                              const Loader::NodeDefinition& nodeDef,
                              const std::vector<float>&     meshWeights)
{
  const size_t weightCount = std::min<size_t>(meshWeights.size(), Loader::BlendShapes::MAX_BLEND_SHAPE_NUMBER);
  for(size_t w = 0u; w < weightCount; ++w)
  {
    const std::string propName = std::string(Loader::BlendShapes::WEIGHTS_UNIFORM) + "[" + std::to_string(w) + "]";
    const float       initial  = (w < nodeDef.mMorphWeights.size()) ? nodeDef.mMorphWeights[w] : meshWeights[w];
    Dali::String      daliName = ToDaliString(propName);
    if(node.GetPropertyIndex(daliName) == Dali::Property::INVALID_INDEX)
    {
      node.RegisterProperty(daliName, initial);
    }
  }
}

Scene3D::ModelNode3D InstantiateSceneNode(const Loader::SceneDefinition&          scene,
                                          const Loader::ResourceBundle&           resources,
                                          const std::vector<Scene3D::Material3D>& instanceMaterials,
                                          Scene3D::Material3D&                    defaultMaterial,
                                          const ShaderManagerPtr&                 shaderManager,
                                          Loader::Index                           nodeIdx,
                                          std::vector<bool>&                      visited,
                                          std::vector<Scene3D::ModelNode3D>&      runtimeNodes,
                                          std::vector<PendingSkinPrimitive>&      pendingSkins)
{
  if(nodeIdx >= scene.GetNodeCount() || visited[nodeIdx])
  {
    return {};
  }

  const Loader::NodeDefinition* nodeDef = scene.GetNode(nodeIdx);
  if(!nodeDef)
  {
    return {};
  }

  visited[nodeIdx]          = true;
  Scene3D::ModelNode3D node = Scene3D::ModelNode3D::New();
  runtimeNodes[nodeIdx]     = node;
  GetImpl(node).SetShaderManager(shaderManager);

  if(!nodeDef->mName.empty())
  {
    node.SetProperty(Actor::Property::NAME, ToDaliString(nodeDef->mName));
  }
  node.SetProperty(Actor::Property::POSITION, nodeDef->mPosition);
  node.SetProperty(Actor::Property::ORIENTATION, nodeDef->mOrientation);
  node.SetProperty(Actor::Property::SCALE, nodeDef->mScale);
  node.SetProperty(Actor::Property::VISIBLE, nodeDef->mIsVisible);

  const bool nodeHasValidSkin = (nodeDef->mSkinIdx != Loader::INVALID_INDEX &&
                                 nodeDef->mSkinIdx < resources.mSkeletons.size() &&
                                 !resources.mSkeletons[nodeDef->mSkinIdx].mJoints.empty());

  for(const Loader::Renderable& renderable : nodeDef->mRenderables)
  {
    if(renderable.mMeshIdx >= resources.mMeshes.size())
    {
      continue;
    }

    const Loader::MeshGeometry& meshGeometry = resources.mMeshes[renderable.mMeshIdx].gpuGeometry;
    const Dali::Geometry&       geometry     = meshGeometry.geometry;
    if(!geometry)
    {
      continue;
    }

    Scene3D::Material3D material;
    if(renderable.mMaterialIdx < instanceMaterials.size())
    {
      material = instanceMaterials[renderable.mMaterialIdx];
    }
    else
    {
      if(!defaultMaterial)
      {
        defaultMaterial = Scene3D::Material3D::New();
      }
      material = defaultMaterial;
    }

    Scene3D::ModelPrimitive3D primitive     = Scene3D::ModelPrimitive3D::New();
    ModelPrimitive3D&         primitiveImpl = GetImpl(primitive);
    primitiveImpl.SetMeshAttributes(meshGeometry.hasNormals, meshGeometry.hasTexCoords, meshGeometry.hasTangents);

    if(nodeHasValidSkin && meshGeometry.jointSetCount > 0u)
    {
      primitiveImpl.SetSkinned(true, meshGeometry.jointSetCount);
      pendingSkins.push_back(PendingSkinPrimitive{nodeDef->mSkinIdx, primitive});
    }

    if(meshGeometry.blendShapeGeometry && !meshGeometry.blendShapeWeights.empty())
    {
      RegisterNodeMorphWeights(node, *nodeDef, meshGeometry.blendShapeWeights);

      ModelPrimitive3D::BlendShapeConfig blendConfig;
      blendConfig.texture             = meshGeometry.blendShapeGeometry;
      blendConfig.numberOfBlendShapes = static_cast<uint32_t>(meshGeometry.blendShapeWeights.size());
      blendConfig.componentSize       = meshGeometry.blendShapeBufferOffset;
      blendConfig.components          = meshGeometry.blendShapeComponents;
      blendConfig.version             = meshGeometry.blendShapeVersion;
      blendConfig.unnormalizeFactors  = meshGeometry.blendShapeUnnormalizeFactors;
      blendConfig.hasPositions        = meshGeometry.hasMorphPositions;
      blendConfig.hasNormals          = meshGeometry.hasMorphNormals;
      blendConfig.hasTangents         = meshGeometry.hasMorphTangents;
      primitiveImpl.SetBlendShapeConfig(std::move(blendConfig));
    }

    node.AddModelPrimitive(primitive);
    primitive.SetGeometry(geometry);
    primitive.SetMaterial(material);
  }

  for(Loader::Index childIdx : nodeDef->mChildren)
  {
    Scene3D::ModelNode3D childNode = InstantiateSceneNode(scene, resources, instanceMaterials, defaultMaterial, shaderManager, childIdx, visited, runtimeNodes, pendingSkins);
    if(childNode)
    {
      node.Add(childNode);
    }
  }

  visited[nodeIdx] = false;
  return node;
}

Dali::Animation BuildAnimationFromDefinition(const Loader::AnimationDefinition&       animDef,
                                             const std::vector<Scene3D::ModelNode3D>& runtimeNodes)
{
  static constexpr float MIN_DURATION_SECONDS = 1e-2f;
  const float            duration             = (animDef.mDuration > MIN_DURATION_SECONDS) ? animDef.mDuration : MIN_DURATION_SECONDS;

  Dali::Animation animation = Dali::Animation::New(duration);
  for(const Loader::AnimationChannel& channel : animDef.mChannels)
  {
    if(channel.mTargetNodeIdx >= runtimeNodes.size() || channel.mTimeStamps.empty())
    {
      continue;
    }

    Scene3D::ModelNode3D targetNode = runtimeNodes[channel.mTargetNodeIdx];
    if(!targetNode)
    {
      continue;
    }

    Dali::Property::Index targetProperty = Dali::Property::INVALID_INDEX;
    if(channel.mTargetPath == Loader::AnimationChannel::TargetPath::TRANSLATION)
    {
      targetProperty = Actor::Property::POSITION;
    }
    else if(channel.mTargetPath == Loader::AnimationChannel::TargetPath::ROTATION)
    {
      targetProperty = Actor::Property::ORIENTATION;
    }
    else if(channel.mTargetPath == Loader::AnimationChannel::TargetPath::SCALE)
    {
      targetProperty = Actor::Property::SCALE;
    }
    else if(channel.mTargetPath == Loader::AnimationChannel::TargetPath::WEIGHTS)
    {
      const std::string propName = std::string(Loader::BlendShapes::WEIGHTS_UNIFORM) + "[" + std::to_string(channel.mWeightIndex) + "]";
      targetProperty             = targetNode.GetPropertyIndex(ToDaliString(propName));
      if(targetProperty == Dali::Property::INVALID_INDEX)
      {
        continue;
      }
    }
    else
    {
      continue;
    }

    const size_t    keyCount  = channel.mTimeStamps.size();
    const bool      isStep    = (channel.mInterpolation == Loader::AnimationChannel::Interpolation::STEP);
    Dali::KeyFrames keyFrames = Dali::KeyFrames::New();

    if(channel.mTargetPath == Loader::AnimationChannel::TargetPath::ROTATION)
    {
      if(channel.mQuatValues.size() < keyCount)
      {
        continue;
      }

      for(size_t k = 0u; k < keyCount; ++k)
      {
        const float progress = Dali::Clamp(channel.mTimeStamps[k] / duration, 0.0f, 1.0f);
        if(isStep && k > 0u)
        {
          const float prevProgress = Dali::Clamp(channel.mTimeStamps[k - 1u] / duration, 0.0f, 1.0f);
          const float holdProgress = std::nextafter(progress, prevProgress);
          if(holdProgress > prevProgress)
          {
            keyFrames.Add(holdProgress, channel.mQuatValues[k - 1u]);
          }
        }
        keyFrames.Add(progress, channel.mQuatValues[k]);
      }
    }
    else if(channel.mTargetPath == Loader::AnimationChannel::TargetPath::WEIGHTS)
    {
      if(channel.mFloatValues.size() < keyCount)
      {
        continue;
      }

      for(size_t k = 0u; k < keyCount; ++k)
      {
        const float progress = Dali::Clamp(channel.mTimeStamps[k] / duration, 0.0f, 1.0f);
        if(isStep && k > 0u)
        {
          const float prevProgress = Dali::Clamp(channel.mTimeStamps[k - 1u] / duration, 0.0f, 1.0f);
          const float holdProgress = std::nextafter(progress, prevProgress);
          if(holdProgress > prevProgress)
          {
            keyFrames.Add(holdProgress, channel.mFloatValues[k - 1u]);
          }
        }
        keyFrames.Add(progress, channel.mFloatValues[k]);
      }
    }
    else
    {
      if(channel.mVec3Values.size() < keyCount)
      {
        continue;
      }

      for(size_t k = 0u; k < keyCount; ++k)
      {
        const float progress = Dali::Clamp(channel.mTimeStamps[k] / duration, 0.0f, 1.0f);
        if(isStep && k > 0u)
        {
          const float prevProgress = Dali::Clamp(channel.mTimeStamps[k - 1u] / duration, 0.0f, 1.0f);
          const float holdProgress = std::nextafter(progress, prevProgress);
          if(holdProgress > prevProgress)
          {
            keyFrames.Add(holdProgress, channel.mVec3Values[k - 1u]);
          }
        }
        keyFrames.Add(progress, channel.mVec3Values[k]);
      }
    }

    animation.AnimateBetween(Dali::Property(targetNode, targetProperty), keyFrames, Dali::Animation::Interpolation::LINEAR);
  }

  return animation;
}

Vector3 ComputeModelPivot(const Vector3& aabbMin, const Vector3& aabbMax)
{
  Vector3 pivot(0.5f, 0.5f, 0.5f);
  for(uint32_t i = 0u; i < 3u; ++i)
  {
    if(!Dali::Equals(aabbMin[i], aabbMax[i]))
    {
      pivot[i] = aabbMin[i] / (aabbMin[i] - aabbMax[i]);
    }
  }
  return pivot;
}
} // namespace

Scene3D::Model3D Model3D::New()
{
  return New(Dali::String(), Dali::String());
}

Scene3D::Model3D Model3D::New(const Dali::String& modelUrl, const Dali::String& resourceDirectoryUrl)
{
  Dali::IntrusivePtr<Model3D> impl(new Model3D(ToStdString(modelUrl), ToStdString(resourceDirectoryUrl)));
  Scene3D::Model3D            handle(*impl);
  impl->Initialize();
  return handle;
}

Model3D::Model3D(std::string modelUrl, std::string resourceDirectoryUrl)
: mModelUrl(std::move(modelUrl)),
  mResourceDirectoryUrl(std::move(resourceDirectoryUrl)),
  mShaderManager(ShaderManager::New()),
  mResourceStatus(mModelUrl.empty() ? Scene3D::Model3D::ResourceStatus::READY : Scene3D::Model3D::ResourceStatus::PREPARING)
{
}

Model3D::~Model3D()
{
  ModelCacheManager cacheManager = ModelCacheManager::Get();
  if(cacheManager)
  {
    if(mLoadId != 0u)
    {
      cacheManager.CancelModelLoad(mLoadId, this);
      mLoadId = 0u;
    }
    if(!mCacheKey.empty())
    {
      cacheManager.ReleaseModelCache(mCacheKey);
      mCacheKey.clear();
    }
  }
}

Scene3D::Model3D::ResourceStatus Model3D::GetResourceStatus() const
{
  return mResourceStatus;
}

Scene3D::Model3D::ResourceReadySignalType& Model3D::ResourceReadySignal()
{
  return mResourceReadySignal;
}

uint32_t Model3D::GetAnimationCount() const
{
  return static_cast<uint32_t>(mAnimations.size());
}

Dali::Animation Model3D::GetAnimation(uint32_t index) const
{
  return (index < mAnimations.size()) ? mAnimations[index].animation : Dali::Animation();
}

Dali::Animation Model3D::GetAnimation(const Dali::String& animationName) const
{
  const std::string targetName = ToStdString(animationName);
  for(const auto& entry : mAnimations)
  {
    if(entry.name == targetName)
    {
      return entry.animation;
    }
  }
  return Dali::Animation();
}

Dali::String Model3D::GetAnimationName(uint32_t index) const
{
  return (index < mAnimations.size()) ? ToDaliString(mAnimations[index].name) : Dali::String();
}

Scene3D::ModelNode3D Model3D::GetModelRoot() const
{
  return mModelRoot;
}

void Model3D::SetImageBasedLightSource(Dali::Texture diffuse, Dali::Texture specular, uint32_t specularMipmapLevels, float intensity)
{
  mDiffuseIblTexture       = diffuse;
  mSpecularIblTexture      = specular;
  mSpecularIblMipmapLevels = (specularMipmapLevels > 0u) ? specularMipmapLevels : 1u;
  mIblIntensity            = intensity;
  mHasIbl                  = true;

  if(mModelRoot)
  {
    GetImpl(mModelRoot).SetImageBasedLightSource(mDiffuseIblTexture, mSpecularIblTexture, mSpecularIblMipmapLevels, mIblIntensity);
  }
}

void Model3D::OnInitialize()
{
  View3D::OnInitialize();

  if(!mModelUrl.empty())
  {
    ModelCacheManager cacheManager = ModelCacheManager::Get();
    if(cacheManager)
    {
      mLoadId = cacheManager.RequestModelLoad(ToDaliString(mModelUrl), ToDaliString(mResourceDirectoryUrl), this, mCacheKey);
    }
    else
    {
      mResourceStatus = Scene3D::Model3D::ResourceStatus::FAILED;
    }
  }
}

void Model3D::OnSceneConnection(int32_t depth)
{
  View3D::OnSceneConnection(depth);

  Actor parent = Self().GetParent();
  while(parent)
  {
    Scene3D::SceneView sceneView = Scene3D::SceneView::DownCast(parent);
    if(sceneView)
    {
      const Internal::SceneView& sceneViewImpl = GetImpl(sceneView);
      SetImageBasedLightSource(sceneViewImpl.GetEffectiveDiffuseIblTexture(),
                               sceneViewImpl.GetEffectiveSpecularIblTexture(),
                               sceneViewImpl.GetEffectiveSpecularIblMipmapLevels(),
                               sceneViewImpl.GetImageBasedLightIntensity());
      break;
    }
    parent = parent.GetParent();
  }
}

void Model3D::OnSizeSet(const Vector3& size)
{
  UpdateModelFitToSize(size);
}

void Model3D::OnPropertySet(Property::Index index, const Property::Value& /*value*/)
{
  if(mModelRoot && (index == Actor::Property::SIZE || index == Actor::Property::SIZE_WIDTH || index == Actor::Property::SIZE_HEIGHT || index == Actor::Property::SIZE_DEPTH))
  {
    UpdateModelFitToSize(Self().GetProperty<Vector3>(Actor::Property::SIZE));
  }
}

void Model3D::OnModelLoaded(uint32_t loadId, const CachedModel* cachedModel, bool succeeded)
{
  if(loadId != mLoadId)
  {
    return;
  }

  Dali::IntrusivePtr<Model3D> selfKeepAlive(this);
  mLoadId = 0u;

  if(!succeeded || !cachedModel)
  {
    mCacheKey.clear();
    mResourceStatus = Scene3D::Model3D::ResourceStatus::FAILED;
  }
  else
  {
    InstantiateModelTree(*cachedModel);
    mResourceStatus = Scene3D::Model3D::ResourceStatus::READY;
  }

  if(!mResourceReadySignal.Empty())
  {
    Scene3D::Model3D handle(GetOwner());
    mResourceReadySignal.Emit(handle, mResourceStatus);
  }
}

void Model3D::InstantiateModelTree(const CachedModel& cachedModel)
{
  mModelRoot = Scene3D::ModelNode3D::New();
  mModelRoot.SetProperty(Actor::Property::COLOR_MODE, ColorMode::USE_OWN_MULTIPLY_PARENT_COLOR);
  GetImpl(mModelRoot).SetShaderManager(mShaderManager);
  Self().Add(mModelRoot);

  const Loader::ResourceBundle&  resources = cachedModel.mResources;
  const Loader::SceneDefinition& scene     = cachedModel.mScene;

  std::vector<Scene3D::Material3D> instanceMaterials;
  instanceMaterials.reserve(resources.mMaterials.size());
  for(const auto& matEntry : resources.mMaterials)
  {
    instanceMaterials.push_back(CreateMaterialFromEntry(matEntry));
  }

  Scene3D::Material3D               defaultMaterial;
  std::vector<bool>                 visited(scene.GetNodeCount(), false);
  std::vector<Scene3D::ModelNode3D> runtimeNodes(scene.GetNodeCount());
  std::vector<PendingSkinPrimitive> pendingSkins;
  for(Loader::Index rootIdx : scene.GetRoots())
  {
    Scene3D::ModelNode3D rootNode = InstantiateSceneNode(scene, resources, instanceMaterials, defaultMaterial, mShaderManager, rootIdx, visited, runtimeNodes, pendingSkins);
    if(rootNode)
    {
      mModelRoot.Add(rootNode);
    }
  }

  for(PendingSkinPrimitive& skinEntry : pendingSkins)
  {
    if(skinEntry.skinIdx >= resources.mSkeletons.size())
    {
      continue;
    }

    const Loader::SkeletonDefinition&               skeleton = resources.mSkeletons[skinEntry.skinIdx];
    std::vector<ModelPrimitive3D::SkinJointBinding> bindings;
    bindings.reserve(skeleton.mJoints.size());
    for(const Loader::SkeletonDefinition::Joint& joint : skeleton.mJoints)
    {
      Dali::Actor jointActor = (joint.mNodeIdx < runtimeNodes.size()) ? Dali::Actor(runtimeNodes[joint.mNodeIdx]) : Dali::Actor();
      bindings.push_back(ModelPrimitive3D::SkinJointBinding{
        jointActor ? Dali::WeakHandle<Dali::Actor>(jointActor) : Dali::WeakHandle<Dali::Actor>(),
        joint.mInverseBindMatrix});
    }
    GetImpl(skinEntry.primitive).SetBoneJoints(std::move(bindings));
  }

  mAnimations.clear();
  const auto& animationDefs = scene.GetAnimations();
  mAnimations.reserve(animationDefs.size());
  for(const Loader::AnimationDefinition& animDef : animationDefs)
  {
    mAnimations.push_back(NamedAnimation{animDef.mName, BuildAnimationFromDefinition(animDef, runtimeNodes)});
  }

  if(mHasIbl && mModelRoot)
  {
    GetImpl(mModelRoot).SetImageBasedLightSource(mDiffuseIblTexture, mSpecularIblTexture, mSpecularIblMipmapLevels, mIblIntensity);
  }

  Vector3 aabbMin = Vector3::ZERO;
  Vector3 aabbMax = Vector3::ZERO;
  if(scene.ComputeBoundingBox(resources, aabbMin, aabbMax))
  {
    mNaturalSize = aabbMax - aabbMin;
    mModelPivot  = ComputeModelPivot(aabbMin, aabbMax);
  }
  else
  {
    mNaturalSize = Vector3::ZERO;
    mModelPivot  = Vector3(0.5f, 0.5f, 0.5f);
  }

  mModelRoot.SetProperty(Actor::Property::SIZE, mNaturalSize);
  mModelRoot.SetProperty(Actor::Property::PARENT_ORIGIN, ParentOrigin::CENTER);
  mModelRoot.SetProperty(Actor::Property::PIVOT, Vector3::ONE - mModelPivot);

  Actor self = Self();
  self.SetProperty(Actor::Property::PIVOT, Vector3(mModelPivot.x, 1.0f - mModelPivot.y, mModelPivot.z));
  Vector3 currentSize = self.GetProperty<Vector3>(Actor::Property::SIZE);
  if(Dali::EqualsZero(currentSize.x) || Dali::EqualsZero(currentSize.y))
  {
    self.SetProperty(Actor::Property::SIZE, mNaturalSize);
    UpdateModelFitToSize(mNaturalSize);
  }
  else
  {
    UpdateModelFitToSize(currentSize);
  }
}

void Model3D::UpdateModelFitToSize(const Vector3& targetSize)
{
  if(!mModelRoot)
  {
    return;
  }

  float scale = 1.0f;
  if(targetSize.x > 0.0f && targetSize.y > 0.0f)
  {
    bool hasAxisScale = false;
    if(mNaturalSize.x > 0.0f)
    {
      scale        = targetSize.x / mNaturalSize.x;
      hasAxisScale = true;
    }
    if(mNaturalSize.y > 0.0f)
    {
      const float scaleY = targetSize.y / mNaturalSize.y;
      scale              = hasAxisScale ? std::min(scale, scaleY) : scaleY;
      hasAxisScale       = true;
    }
    if(targetSize.z > 0.0f && mNaturalSize.z > 0.0f)
    {
      const float scaleZ = targetSize.z / mNaturalSize.z;
      scale              = hasAxisScale ? std::min(scale, scaleZ) : scaleZ;
    }
  }

  mModelRoot.SetProperty(Actor::Property::SCALE, Y_DIRECTION * scale);
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
