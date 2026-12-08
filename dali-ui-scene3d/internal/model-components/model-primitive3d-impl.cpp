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
#include <algorithm>

// INTERNAL INCLUDES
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

  const Material3D& materialImpl = GetImpl(mMaterial);

  if(fullRebuild || (flags & MaterialModifyFlag::SHADER))
  {
    mShader = mShaderManager->ProduceShader(materialImpl.GetShaderKey());
  }

  if(fullRebuild || (flags & MaterialModifyFlag::TEXTURE))
  {
    mTextureSet = materialImpl.CreateTextureSet();
  }

  const bool creatingRenderer = !mRenderer;
  if(creatingRenderer)
  {
    mRenderer = Dali::Renderer::New(mGeometry, mShader);
    mRenderer.SetTextures(mTextureSet);
    materialImpl.ApplyRendererUniforms(mRenderer);
    materialImpl.ApplyRendererState(mRenderer);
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
