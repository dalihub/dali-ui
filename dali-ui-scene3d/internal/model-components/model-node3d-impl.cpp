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
#include <dali-ui-scene3d/internal/model-components/model-node3d-impl.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/object/type-registry-helper.h>
#include <algorithm>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/model-components/model-primitive3d-impl.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
BaseHandle CreateModelNode3D()
{
  return Scene3D::ModelNode3D::New();
}

DALI_TYPE_REGISTRATION_BEGIN(Scene3D::ModelNode3D, Scene3D::View3D, CreateModelNode3D);
DALI_TYPE_REGISTRATION_END()
} // namespace

Scene3D::ModelNode3D ModelNode3D::New()
{
  Dali::IntrusivePtr<ModelNode3D> impl(new ModelNode3D());
  Scene3D::ModelNode3D            handle(*impl);
  impl->Initialize();
  return handle;
}

ModelNode3D::~ModelNode3D()
{
  for(auto& primitive : mPrimitives)
  {
    if(primitive)
    {
      GetImpl(primitive).RemovePrimitiveObserver(this);
    }
  }
}

uint32_t ModelNode3D::GetModelPrimitiveCount() const
{
  return static_cast<uint32_t>(mPrimitives.size());
}

Scene3D::ModelPrimitive3D ModelNode3D::GetModelPrimitive(uint32_t index) const
{
  if(index < mPrimitives.size())
  {
    return mPrimitives[index];
  }
  return {};
}

void ModelNode3D::AddModelPrimitive(Scene3D::ModelPrimitive3D primitive)
{
  if(!primitive)
  {
    return;
  }

  if(std::find(mPrimitives.begin(), mPrimitives.end(), primitive) != mPrimitives.end())
  {
    return;
  }

  mPrimitives.push_back(primitive);

  ModelPrimitive3D& primImpl = GetImpl(primitive);
  primImpl.AddPrimitiveObserver(this);
  if(mShaderManager)
  {
    primImpl.SetShaderManager(mShaderManager);
  }
  if(mHasIbl)
  {
    primImpl.SetImageBasedLightSource(mDiffuseIblTexture, mSpecularIblTexture, mSpecularIblMipmapLevels, mIblScaleFactor);
  }

  AttachRendererIfNeeded(primImpl.GetRenderer());
}

void ModelNode3D::RemoveModelPrimitive(Scene3D::ModelPrimitive3D primitive)
{
  if(!primitive)
  {
    return;
  }

  auto iter = std::find(mPrimitives.begin(), mPrimitives.end(), primitive);
  if(iter == mPrimitives.end())
  {
    return;
  }

  ModelPrimitive3D& primImpl = GetImpl(*iter);
  primImpl.RemovePrimitiveObserver(this);

  Dali::Renderer renderer = primImpl.GetRenderer();
  if(renderer)
  {
    Self().RemoveRenderer(renderer);
  }

  mPrimitives.erase(iter);
}

void ModelNode3D::SetShaderManager(ShaderManagerPtr shaderManager)
{
  if(mShaderManager == shaderManager)
  {
    return;
  }

  mShaderManager = shaderManager;
  for(auto& primitive : mPrimitives)
  {
    GetImpl(primitive).SetShaderManager(mShaderManager);
  }

  Actor          self       = Self();
  const uint32_t childCount = self.GetChildCount();
  for(uint32_t i = 0u; i < childCount; ++i)
  {
    Scene3D::ModelNode3D childNode = Scene3D::ModelNode3D::DownCast(self.GetChildAt(i));
    if(childNode)
    {
      GetImpl(childNode).SetShaderManager(mShaderManager);
    }
  }
}

void ModelNode3D::SetImageBasedLightSource(Dali::Texture diffuse, Dali::Texture specular, uint32_t specularMipmapLevels, float scaleFactor)
{
  mDiffuseIblTexture       = diffuse;
  mSpecularIblTexture      = specular;
  mSpecularIblMipmapLevels = (specularMipmapLevels > 0u) ? specularMipmapLevels : 1u;
  mIblScaleFactor          = scaleFactor;
  mHasIbl                  = true;

  for(auto& primitive : mPrimitives)
  {
    GetImpl(primitive).SetImageBasedLightSource(mDiffuseIblTexture, mSpecularIblTexture, mSpecularIblMipmapLevels, mIblScaleFactor);
  }

  Actor          self       = Self();
  const uint32_t childCount = self.GetChildCount();
  for(uint32_t i = 0u; i < childCount; ++i)
  {
    Scene3D::ModelNode3D childNode = Scene3D::ModelNode3D::DownCast(self.GetChildAt(i));
    if(childNode)
    {
      GetImpl(childNode).SetImageBasedLightSource(mDiffuseIblTexture, mSpecularIblTexture, mSpecularIblMipmapLevels, mIblScaleFactor);
    }
  }
}

void ModelNode3D::OnInitialize()
{
  View3D::OnInitialize();
  Actor self = Self();
  self.SetProperty(Actor::Property::PARENT_ORIGIN, ParentOrigin::CENTER);
  self.SetProperty(Actor::Property::PIVOT, Pivot::CENTER);
  self.SetProperty(Actor::Property::COLOR_MODE, ColorMode::USE_OWN_MULTIPLY_PARENT_COLOR);
}

void ModelNode3D::OnChildAdd(Actor& child)
{
  View3D::OnChildAdd(child);
  Scene3D::ModelNode3D childNode = Scene3D::ModelNode3D::DownCast(child);
  if(childNode)
  {
    if(mShaderManager)
    {
      GetImpl(childNode).SetShaderManager(mShaderManager);
    }
    if(mHasIbl)
    {
      GetImpl(childNode).SetImageBasedLightSource(mDiffuseIblTexture, mSpecularIblTexture, mSpecularIblMipmapLevels, mIblScaleFactor);
    }
  }
}

void ModelNode3D::OnPrimitiveRendererChanged(Dali::Renderer oldRenderer, Dali::Renderer newRenderer)
{
  if(oldRenderer)
  {
    Self().RemoveRenderer(oldRenderer);
  }
  AttachRendererIfNeeded(newRenderer);
}

void ModelNode3D::AttachRendererIfNeeded(Dali::Renderer renderer)
{
  if(!renderer)
  {
    return;
  }

  Actor          self          = Self();
  const uint32_t rendererCount = self.GetRendererCount();
  for(uint32_t i = 0u; i < rendererCount; ++i)
  {
    if(self.GetRendererAt(i) == renderer)
    {
      return;
    }
  }
  self.AddRenderer(renderer);
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
