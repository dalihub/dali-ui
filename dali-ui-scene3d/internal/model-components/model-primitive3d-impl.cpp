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
#include <dali-ui-scene3d/internal/model-components/model-primitive3d-impl.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/object/type-registry-helper.h>
#include <dali/public-api/animation/constraint-source.h>
#include <dali/public-api/common/dali-string-view.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/math/vector3.h>
#include <algorithm>
#include <string>
#include <utility>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/common/ibl-resource-manager.h>
#include <dali-ui-scene3d/internal/loader/skinning-details.h>
#include <dali-ui-scene3d/internal/model-components/material3d-impl.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
BaseHandle CreateModelPrimitive3D()
{
  return Scene3D::ModelPrimitive3D::New();
}

DALI_TYPE_REGISTRATION_BEGIN(Scene3D::ModelPrimitive3D, Dali::BaseHandle, CreateModelPrimitive3D);
DALI_TYPE_REGISTRATION_END()

template<typename T>
void SetOrRegisterUniform(Dali::Renderer& renderer, Dali::StringView name, const T& value)
{
  Dali::Property::Index index = renderer.GetPropertyIndex(name);
  if(index == Dali::Property::INVALID_INDEX)
  {
    renderer.RegisterProperty(Dali::String(name), value);
  }
  else
  {
    renderer.SetProperty(index, value);
  }
}
} // namespace

ModelPrimitive3DPtr ModelPrimitive3D::New()
{
  return ModelPrimitive3DPtr(new ModelPrimitive3D());
}

ModelPrimitive3D* ModelPrimitive3D::NewForBaseHandle()
{
  return new ModelPrimitive3D();
}

ModelPrimitive3D::~ModelPrimitive3D()
{
  ClearBoneConstraints();
  if(mMaterial)
  {
    GetImpl(mMaterial).RemoveObserver(this);
  }
}

void ModelPrimitive3D::SetGeometry(Dali::Geometry geometry)
{
  if(mGeometry == geometry)
  {
    return;
  }

  mGeometry = geometry;
  if(!mGeometry)
  {
    ClearBoneConstraints();
    if(mRenderer)
    {
      Dali::Renderer oldRenderer = mRenderer;
      mRenderer.Reset();
      NotifyRendererChanged(oldRenderer, Dali::Renderer());
    }
    return;
  }

  if(mRenderer)
  {
    mRenderer.SetGeometry(mGeometry);
  }
  else if(mMaterial)
  {
    UpdateRenderer(MaterialModifyFlag::NONE, true);
  }
}

Dali::Geometry ModelPrimitive3D::GetGeometry() const
{
  return mGeometry;
}

void ModelPrimitive3D::SetMaterial(Scene3D::Material3D material)
{
  if(mMaterial == material)
  {
    return;
  }

  if(mMaterial)
  {
    GetImpl(mMaterial).RemoveObserver(this);
  }

  mMaterial = material;

  if(!mMaterial)
  {
    ClearBoneConstraints();
    mShader.Reset();
    mTextureSet.Reset();
    if(mRenderer)
    {
      Dali::Renderer oldRenderer = mRenderer;
      mRenderer.Reset();
      NotifyRendererChanged(oldRenderer, Dali::Renderer());
    }
    return;
  }

  GetImpl(mMaterial).AddObserver(this);
  if(mGeometry)
  {
    UpdateRenderer(MaterialModifyFlag::NONE, true);
  }
}

Scene3D::Material3D ModelPrimitive3D::GetMaterial() const
{
  return mMaterial;
}

Dali::Renderer ModelPrimitive3D::GetRenderer() const
{
  return mRenderer;
}

void ModelPrimitive3D::SetShaderManager(ShaderManagerPtr shaderManager)
{
  if(mShaderManager == shaderManager)
  {
    return;
  }

  mShaderManager = shaderManager;
  if(mShaderManager && mGeometry && mMaterial)
  {
    UpdateRenderer(MaterialModifyFlag::SHADER, !mRenderer);
  }
}

void ModelPrimitive3D::SetMeshAttributes(bool hasNormals, bool hasTexCoords, bool hasTangents)
{
  if(mHasNormals == hasNormals && mHasTexCoords == hasTexCoords && mHasTangents == hasTangents)
  {
    return;
  }

  const bool hadEffectiveMorph = HasEffectiveMorphTargets();
  const bool texCoordChanged   = (mHasTexCoords != hasTexCoords);
  mHasNormals                  = hasNormals;
  mHasTexCoords                = hasTexCoords;
  mHasTangents                 = hasTangents;
  const bool hasEffectiveMorph = HasEffectiveMorphTargets();

  if(mGeometry && mMaterial && mRenderer)
  {
    MaterialModifyFlag flags = MaterialModifyFlag::SHADER;
    if(texCoordChanged || hadEffectiveMorph != hasEffectiveMorph)
    {
      flags |= MaterialModifyFlag::TEXTURE | MaterialModifyFlag::UNIFORM;
    }
    UpdateRenderer(flags, false);
  }
}

void ModelPrimitive3D::SetSkinned(bool hasSkinning, uint32_t jointSetCount)
{
  const bool     effectiveSkinning = hasSkinning && jointSetCount > 0u;
  const uint32_t effectiveSets     = effectiveSkinning ? std::min<uint32_t>(jointSetCount, Loader::Skinning::MAX_JOINT_SETS) : 0u;

  if(mHasSkinning == effectiveSkinning && mJointSetCount == effectiveSets)
  {
    return;
  }

  mHasSkinning   = effectiveSkinning;
  mJointSetCount = effectiveSets;

  if(!mHasSkinning)
  {
    ClearBoneConstraints();
  }

  if(mGeometry && mMaterial && mRenderer)
  {
    UpdateRenderer(MaterialModifyFlag::SHADER, false);
    if(mHasSkinning && !mSkinJoints.empty())
    {
      ApplyBoneConstraints();
    }
  }
}

void ModelPrimitive3D::SetBoneJoints(std::vector<SkinJointBinding>&& joints)
{
  mSkinJoints = std::move(joints);
  if(mRenderer && mHasSkinning)
  {
    ApplyBoneConstraints();
  }
}

void ModelPrimitive3D::SetBlendShapeConfig(BlendShapeConfig&& config)
{
  mBlendShapeConfig = std::move(config);
  if(mGeometry && mMaterial && mRenderer)
  {
    UpdateRenderer(MaterialModifyFlag::SHADER | MaterialModifyFlag::TEXTURE | MaterialModifyFlag::UNIFORM, false);
  }
}

bool ModelPrimitive3D::HasEffectiveMorphTargets() const
{
  if(!mBlendShapeConfig.texture || mBlendShapeConfig.numberOfBlendShapes == 0u)
  {
    return false;
  }
  const bool morphPos  = mBlendShapeConfig.hasPositions;
  const bool morphNorm = mHasNormals && mBlendShapeConfig.hasNormals;
  const bool morphTan  = mHasNormals && mHasTangents && mBlendShapeConfig.hasTangents;
  return morphPos || morphNorm || morphTan;
}

void ModelPrimitive3D::ApplyMorphUniforms(Dali::Renderer& renderer) const
{
  if(!HasEffectiveMorphTargets())
  {
    return;
  }

  SetOrRegisterUniform(renderer, Loader::BlendShapes::NUMBER_OF_BLEND_SHAPES, static_cast<int32_t>(mBlendShapeConfig.numberOfBlendShapes));
  SetOrRegisterUniform(renderer, Loader::BlendShapes::COMPONENT_SIZE, static_cast<int32_t>(mBlendShapeConfig.componentSize));

  if(mBlendShapeConfig.version == Loader::BlendShapeVersion::VERSION_2_0)
  {
    const float unnormalizeFactor = mBlendShapeConfig.unnormalizeFactors.empty() ? 0.0f : mBlendShapeConfig.unnormalizeFactors[0u];
    SetOrRegisterUniform(renderer, Loader::BlendShapes::UNNORMALIZE_FACTOR, unnormalizeFactor);
  }
  else if(mBlendShapeConfig.version == Loader::BlendShapeVersion::VERSION_1_0)
  {
    for(size_t i = 0u; i < mBlendShapeConfig.unnormalizeFactors.size(); ++i)
    {
      const std::string propName = std::string(Loader::BlendShapes::UNNORMALIZE_FACTOR) + "[" + std::to_string(i) + "]";
      SetOrRegisterUniform(renderer, Dali::StringView(propName.c_str()), mBlendShapeConfig.unnormalizeFactors[i]);
    }
  }

  if(renderer.GetPropertyIndex(Loader::BlendShapes::COMPONENTS) == Dali::Property::INVALID_INDEX)
  {
    renderer.RegisterProperty(Dali::String(Loader::BlendShapes::COMPONENTS), mBlendShapeConfig.components, Dali::Property::READ_ONLY);
  }
}

void ModelPrimitive3D::ClearBoneConstraints()
{
  for(Dali::Constraint& constraint : mBoneConstraints)
  {
    if(constraint)
    {
      constraint.Remove();
    }
  }
  mBoneConstraints.clear();
}

void ModelPrimitive3D::ApplyBoneConstraints()
{
  ClearBoneConstraints();
  if(!mRenderer || !mHasSkinning || mSkinJoints.empty())
  {
    return;
  }

  const size_t boneCount = std::min<size_t>(mSkinJoints.size(), Loader::Skinning::MAX_JOINTS);
  mBoneConstraints.reserve(boneCount);

  for(size_t boneIdx = 0u; boneIdx < boneCount; ++boneIdx)
  {
    const std::string     propName = std::string(Loader::Skinning::BONE_UNIFORM_NAME) + "[" + std::to_string(boneIdx) + "]";
    Dali::Property::Index propIdx  = mRenderer.GetPropertyIndex(propName.c_str());
    if(propIdx == Dali::Property::INVALID_INDEX)
    {
      propIdx = mRenderer.RegisterProperty(Dali::String(propName.c_str()), Dali::Matrix::IDENTITY);
    }

    Dali::Actor jointActor = mSkinJoints[boneIdx].jointActor.GetHandle();
    if(!jointActor || propIdx == Dali::Property::INVALID_INDEX)
    {
      continue;
    }

    const Dali::Matrix inverseMatrix = mSkinJoints[boneIdx].inverseBindMatrix;
    Dali::Constraint   constraint    = Dali::Constraint::New<Dali::Matrix>(
      mRenderer,
      propIdx,
      [inverseMatrix](Dali::Matrix& output, const Dali::PropertyInputContainer& inputs)
    {
      Dali::Matrix::Multiply(output, inverseMatrix, inputs[0]->GetMatrix());
    });
    constraint.AddSource(Dali::Source(jointActor, Dali::Actor::Property::WORLD_MATRIX));
    constraint.ApplyPost();
    mBoneConstraints.push_back(std::move(constraint));
  }
}

void ModelPrimitive3D::SetImageBasedLightSource(Dali::Texture diffuse, Dali::Texture specular, uint32_t specularMipmapLevels, float intensity)
{
  mDiffuseIblTexture       = diffuse;
  mSpecularIblTexture      = specular;
  mSpecularIblMipmapLevels = (specularMipmapLevels > 0u) ? specularMipmapLevels : 1u;
  mIblIntensity            = intensity;

  if(mRenderer && mTextureSet)
  {
    IblResourceManager iblManager = IblResourceManager::Get();
    if(iblManager)
    {
      Dali::Texture diffuseTex  = mDiffuseIblTexture ? mDiffuseIblTexture : iblManager.GetEmptyCubeTextureWhiteRGB();
      Dali::Texture specularTex = mSpecularIblTexture ? mSpecularIblTexture : iblManager.GetEmptyCubeTextureWhiteRGB();
      Dali::Sampler envSampler  = iblManager.GetEnvironmentMapSampler();

      mTextureSet.SetTexture(mIblBaseSlot + 1u, diffuseTex);
      mTextureSet.SetSampler(mIblBaseSlot + 1u, envSampler);
      mTextureSet.SetTexture(mIblBaseSlot + 2u, specularTex);
      mTextureSet.SetSampler(mIblBaseSlot + 2u, envSampler);
    }

    SetOrRegisterUniform(mRenderer, "uMaxLOD", static_cast<float>(mSpecularIblTexture ? mSpecularIblMipmapLevels : 1u));
    SetOrRegisterUniform(mRenderer, "uIblIntensity", mIblIntensity);
  }
}

void ModelPrimitive3D::AddPrimitiveObserver(ModelPrimitiveModifyObserver* observer)
{
  if(!observer)
  {
    return;
  }
  if(std::find(mObservers.begin(), mObservers.end(), observer) == mObservers.end())
  {
    mObservers.push_back(observer);
  }
}

void ModelPrimitive3D::RemovePrimitiveObserver(ModelPrimitiveModifyObserver* observer)
{
  auto iter = std::find(mObservers.begin(), mObservers.end(), observer);
  if(iter != mObservers.end())
  {
    mObservers.erase(iter);
  }
}

void ModelPrimitive3D::OnMaterialModified(Scene3D::Material3D /*material*/, MaterialModifyFlag flags)
{
  if(mGeometry && mMaterial)
  {
    UpdateRenderer(flags, !mRenderer);
  }
}

void ModelPrimitive3D::UpdateRenderer(MaterialModifyFlag flags, bool fullRebuild)
{
  if(!mGeometry || !mMaterial)
  {
    return;
  }

  if(!mShaderManager)
  {
    mShaderManager = ShaderManager::New();
  }

  const Material3D& materialImpl      = GetImpl(mMaterial);
  const bool        hasEffectiveMorph = HasEffectiveMorphTargets();

  if(fullRebuild || (flags & MaterialModifyFlag::SHADER))
  {
    ShaderKey key     = materialImpl.GetShaderKey();
    key.hasNormal     = mHasNormals;
    key.hasTexCoord   = mHasTexCoords;
    key.hasTangent    = mHasTangents;
    key.hasSkinning   = mHasSkinning;
    key.jointSetCount = mJointSetCount;
    if(hasEffectiveMorph)
    {
      key.hasMorphPosition = mBlendShapeConfig.hasPositions;
      key.hasMorphNormal   = mBlendShapeConfig.hasNormals;
      key.hasMorphTangent  = mBlendShapeConfig.hasTangents;
      key.hasMorphVersion2 = (mBlendShapeConfig.version == Loader::BlendShapeVersion::VERSION_2_0);
    }
    mShader = mShaderManager->ProduceShader(key);
  }

  if(fullRebuild || (flags & MaterialModifyFlag::TEXTURE))
  {
    mTextureSet       = Dali::TextureSet::New();
    uint32_t nextSlot = 0u;

    if(hasEffectiveMorph)
    {
      Dali::Sampler morphSampler = Dali::Sampler::New();
      morphSampler.SetFilterMode(Dali::FilterMode::NEAREST, Dali::FilterMode::NEAREST);
      morphSampler.SetWrapMode(Dali::WrapMode::CLAMP_TO_EDGE, Dali::WrapMode::CLAMP_TO_EDGE);
      mTextureSet.SetTexture(0u, mBlendShapeConfig.texture);
      mTextureSet.SetSampler(0u, morphSampler);
      nextSlot = 1u;
    }

    mIblBaseSlot = materialImpl.PopulateTextureSet(mTextureSet, mHasTexCoords, nextSlot);

    IblResourceManager iblManager = IblResourceManager::Get();
    if(iblManager)
    {
      Dali::Texture diffuseTex  = mDiffuseIblTexture ? mDiffuseIblTexture : iblManager.GetEmptyCubeTextureWhiteRGB();
      Dali::Texture specularTex = mSpecularIblTexture ? mSpecularIblTexture : iblManager.GetEmptyCubeTextureWhiteRGB();
      Dali::Sampler envSampler  = iblManager.GetEnvironmentMapSampler();

      mTextureSet.SetTexture(mIblBaseSlot + 0u, iblManager.GetDefaultBrdfTexture());
      mTextureSet.SetSampler(mIblBaseSlot + 0u, iblManager.GetBrdfSampler());
      mTextureSet.SetTexture(mIblBaseSlot + 1u, diffuseTex);
      mTextureSet.SetSampler(mIblBaseSlot + 1u, envSampler);
      mTextureSet.SetTexture(mIblBaseSlot + 2u, specularTex);
      mTextureSet.SetSampler(mIblBaseSlot + 2u, envSampler);
    }
  }

  const bool creatingRenderer = !mRenderer;
  if(creatingRenderer)
  {
    mRenderer = Dali::Renderer::New(mGeometry, mShader);
    mRenderer.SetTextures(mTextureSet);
    materialImpl.ApplyRendererUniforms(mRenderer);
    ApplyMorphUniforms(mRenderer);
    SetOrRegisterUniform(mRenderer, "uIblIntensity", mIblIntensity);
    SetOrRegisterUniform(mRenderer, "uMaxLOD", static_cast<float>(mSpecularIblTexture ? mSpecularIblMipmapLevels : 1u));
    SetOrRegisterUniform(mRenderer, "uYDirection", Dali::Vector3(1.0f, -1.0f, 1.0f));
    materialImpl.ApplyRendererState(mRenderer);
    if(mHasSkinning && !mSkinJoints.empty())
    {
      ApplyBoneConstraints();
    }
    NotifyRendererChanged(Dali::Renderer(), mRenderer);
    return;
  }

  if(fullRebuild || (flags & MaterialModifyFlag::SHADER))
  {
    mRenderer.SetShader(mShader);
  }
  if(fullRebuild || (flags & MaterialModifyFlag::TEXTURE))
  {
    mRenderer.SetTextures(mTextureSet);
  }
  if(fullRebuild || (flags & (MaterialModifyFlag::UNIFORM | MaterialModifyFlag::SHADER)))
  {
    materialImpl.ApplyRendererUniforms(mRenderer);
    ApplyMorphUniforms(mRenderer);
    SetOrRegisterUniform(mRenderer, "uIblIntensity", mIblIntensity);
    SetOrRegisterUniform(mRenderer, "uMaxLOD", static_cast<float>(mSpecularIblTexture ? mSpecularIblMipmapLevels : 1u));
    SetOrRegisterUniform(mRenderer, "uYDirection", Dali::Vector3(1.0f, -1.0f, 1.0f));
  }
  if(fullRebuild || (flags & MaterialModifyFlag::STATE))
  {
    materialImpl.ApplyRendererState(mRenderer);
  }
}

void ModelPrimitive3D::NotifyRendererChanged(Dali::Renderer oldRenderer, Dali::Renderer newRenderer)
{
  if(oldRenderer == newRenderer)
  {
    return;
  }
  const auto observersCopy = mObservers;
  for(auto* observer : observersCopy)
  {
    if(std::find(mObservers.begin(), mObservers.end(), observer) != mObservers.end())
    {
      observer->OnPrimitiveRendererChanged(oldRenderer, newRenderer);
    }
  }
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
