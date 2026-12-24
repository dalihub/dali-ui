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
#include <dali-ui-scene3d/internal/views/scene-view/scene-view-impl.h>

// EXTERNAL INCLUDES
#include <dali-ui-foundation/integration-api/view-integ.h>
#include <dali-ui-foundation/public-api/image-loader/image-url-utils.h>
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/devel-api/actors/camera-actor-devel.h>
#include <dali/devel-api/actors/layer-devel.h>
#include <dali/devel-api/adaptor-framework/async-task-manager.h>
#include <dali/devel-api/adaptor-framework/image-loading-devel.h>
#include <dali/devel-api/adaptor-framework/window-devel.h>
#include <dali/devel-api/object/property-value-devel.h>
#include <dali/devel-api/object/type-registry-helper.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/devel-api/rendering/frame-buffer-devel.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/adaptor-framework/scene-holder-impl.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/common/dali-utility.h>
#include <dali/public-api/math/math-utils.h>
#include <dali/public-api/render-tasks/render-task-list.h>
#include <dali/public-api/rendering/geometry.h>
#include <dali/public-api/rendering/renderer.h>
#include <dali/public-api/rendering/sampler.h>
#include <dali/public-api/rendering/shader.h>
#include <dali/public-api/rendering/texture-set.h>
#include <dali/public-api/rendering/vertex-buffer.h>
#include <algorithm>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/common/ibl-resource-manager.h>
#include <dali-ui-scene3d/internal/graphics/builtin-shader-extern-gen.h>
#include <dali-ui-scene3d/internal/views/camera3d/camera3d-impl.h>
#include <dali-ui-scene3d/internal/views/model3d/model3d-impl.h>
#include <dali-ui-scene3d/public-api/views/model3d/model3d.h>

using namespace Dali;

namespace DALI_NAMESPACE::Ui
{
namespace Scene3D
{
namespace Internal
{
namespace
{
BaseHandle Create()
{
  return Scene3D::SceneView::New();
}

// Setup properties, signals and actions using the type-registry.
DALI_TYPE_REGISTRATION_BEGIN(Scene3D::SceneView, Ui::View, Create);
DALI_TYPE_REGISTRATION_END()

static constexpr float MIM_CAPTURE_SIZE = 1.0f;

static constexpr int32_t          SCENE_ORDER_INDEX       = 100;
static constexpr std::string_view SKYBOX_INTENSITY_STRING = "uIntensity";

Dali::Actor CreateSkybox()
{
  struct Vertex
  {
    Vector3 aPosition;
  };

  Vertex skyboxVertices[] = {
    // back
    {Vector3(-1.0f, 1.0f, -1.0f)},
    {Vector3(-1.0f, -1.0f, -1.0f)},
    {Vector3(1.0f, -1.0f, -1.0f)},
    {Vector3(1.0f, -1.0f, -1.0f)},
    {Vector3(1.0f, 1.0f, -1.0f)},
    {Vector3(-1.0f, 1.0f, -1.0f)},

    // left
    {Vector3(-1.0f, -1.0f, 1.0f)},
    {Vector3(-1.0f, -1.0f, -1.0f)},
    {Vector3(-1.0f, 1.0f, -1.0f)},
    {Vector3(-1.0f, 1.0f, -1.0f)},
    {Vector3(-1.0f, 1.0f, 1.0f)},
    {Vector3(-1.0f, -1.0f, 1.0f)},

    // right
    {Vector3(1.0f, -1.0f, -1.0f)},
    {Vector3(1.0f, -1.0f, 1.0f)},
    {Vector3(1.0f, 1.0f, 1.0f)},
    {Vector3(1.0f, 1.0f, 1.0f)},
    {Vector3(1.0f, 1.0f, -1.0f)},
    {Vector3(1.0f, -1.0f, -1.0f)},

    // front
    {Vector3(-1.0f, -1.0f, 1.0f)},
    {Vector3(-1.0f, 1.0f, 1.0f)},
    {Vector3(1.0f, 1.0f, 1.0f)},
    {Vector3(1.0f, 1.0f, 1.0f)},
    {Vector3(1.0f, -1.0f, 1.0f)},
    {Vector3(-1.0f, -1.0f, 1.0f)},

    // bottom
    {Vector3(-1.0f, 1.0f, -1.0f)},
    {Vector3(1.0f, 1.0f, -1.0f)},
    {Vector3(1.0f, 1.0f, 1.0f)},
    {Vector3(1.0f, 1.0f, 1.0f)},
    {Vector3(-1.0f, 1.0f, 1.0f)},
    {Vector3(-1.0f, 1.0f, -1.0f)},

    // top
    {Vector3(-1.0f, -1.0f, -1.0f)},
    {Vector3(-1.0f, -1.0f, 1.0f)},
    {Vector3(1.0f, -1.0f, -1.0f)},
    {Vector3(1.0f, -1.0f, -1.0f)},
    {Vector3(-1.0f, -1.0f, 1.0f)},
    {Vector3(1.0f, -1.0f, 1.0f)}};

  Dali::VertexBuffer vertexBuffer = Dali::VertexBuffer::New(Property::Map().Add("aPosition", Property::VECTOR3));
  vertexBuffer.SetData(skyboxVertices, sizeof(skyboxVertices) / sizeof(Vertex));

  Dali::Geometry skyboxGeometry = Geometry::New();
  skyboxGeometry.AddVertexBuffer(vertexBuffer);
  skyboxGeometry.SetType(Geometry::TRIANGLES);

  Dali::Shader   shaderSkybox   = Shader::New(Dali::Integration::ToDaliStringView(SHADER_SKYBOX_SHADER_VERT),
                                              Dali::Integration::ToDaliStringView(SHADER_SKYBOX_SHADER_FRAG),
                                              Shader::Hint::NONE,
                                              "SCENE3D_SKYBOX_CUBE");
  Dali::Renderer skyboxRenderer = Renderer::New(skyboxGeometry, shaderSkybox);
  skyboxRenderer.SetProperty(Renderer::Property::DEPTH_INDEX, 2);
  // Enables the depth test so opaque scene objects occlude the skybox.
  skyboxRenderer.SetProperty(Renderer::Property::DEPTH_TEST_MODE, DepthTestMode::ON);
  // The fragment shader runs only for pixels that still have the maximum depth value (1.0).
  skyboxRenderer.SetProperty(Renderer::Property::DEPTH_FUNCTION, DepthFunction::LESS_EQUAL);
  skyboxRenderer.SetProperty(Renderer::Property::DEPTH_WRITE_MODE, DepthWriteMode::OFF);

  Dali::Actor skyboxActor = Actor::New();
  skyboxActor.SetProperty(Dali::Actor::Property::NAME, "SkyBox");
  skyboxActor.SetProperty(Dali::Actor::Property::PARENT_ORIGIN, ParentOrigin::CENTER);
  skyboxActor.SetProperty(Dali::Actor::Property::PIVOT, Pivot::CENTER);
  skyboxActor.AddRenderer(skyboxRenderer);
  return skyboxActor;
}

bool CheckInside(Actor root, Actor actor)
{
  Actor currentActor = actor;
  while(currentActor)
  {
    if(currentActor == root)
    {
      return true;
      break;
    }
    currentActor = currentActor.GetParent();
  }
  return false;
}

void ConvertFovFromVerticalToHorizontal(float aspect, float& fov)
{
  fov = 2.0f * (float)std::atan(std::tan(fov * 0.5f) * aspect);
}

void ConvertFovFromHorizontalToVertical(float aspect, float& fov)
{
  fov = 2.0f * (float)std::atan(std::tan(fov * 0.5f) / aspect);
}

} // anonymous namespace

SceneView::~SceneView()
{
  CancelIblLoadTasks();
  CancelSkyboxLoadTask();

  if(Dali::Adaptor::IsAvailable())
  {
    mSelectedCamera.SceneDisconnectedSignal().Disconnect(this, &SceneView::OnCameraDisconnected);

    if(mInCameraTransition)
    {
      mTransitionAnimation.Stop();
      ResetTransition();
    }

    for(auto&& capture : mCaptureContainer)
    {
      ResetCaptureData(capture.second);
    }
    mCaptureContainer.clear();
    ResetCaptureTimer();

    if(mFailedCaptureCallbacks)
    {
      // Removes the callback from the callback manager in case the control is destroyed before the callback is executed.
      Adaptor::Get().RemoveIdle(mFailedCaptureCallbacks);
    }

    Adaptor::Get().UnregisterProcessorOnce(*this);
  }
}

Dali::Ui::Scene3D::SceneView SceneView::New()
{
  IntrusivePtr<SceneView> impl(new SceneView());

  Dali::Ui::Scene3D::SceneView handle(*impl);

  // Second-phase init of the implementation
  // This can only be done after the CustomActor connection has been made...
  impl->Initialize();

  return handle;
}

void SceneView::AddView3D(Scene3D::View3D view3d)
{
  if(view3d)
  {
    mRootLayer.Add(view3d);
    PropagateIblToSubtree(view3d, GetEffectiveDiffuseIblTexture(), GetEffectiveSpecularIblTexture(), GetEffectiveSpecularIblMipmapLevels(), mIblIntensity);
  }
  else
  {
    DALI_LOG_ERROR("Cannot add an uninitialized View3D to SceneView.\n");
  }
}

void SceneView::RemoveView3D(Scene3D::View3D view3d)
{
  if(view3d)
  {
    mRootLayer.Remove(view3d);
  }
  else
  {
    DALI_LOG_ERROR("Cannot remove an uninitialized View3D from SceneView.\n");
  }
}

void SceneView::SetImageBasedLightSource(const Dali::String& diffuseUrl, const Dali::String& specularUrl)
{
  const std::string diffuseStd  = Dali::Integration::ToStdString(diffuseUrl);
  const std::string specularStd = Dali::Integration::ToStdString(specularUrl);

  CancelIblLoadTasks();

  if(diffuseStd.empty() || specularStd.empty())
  {
    mDiffuseIblUrl.clear();
    mSpecularIblUrl.clear();
    mDiffuseIblTexture.Reset();
    mSpecularIblTexture.Reset();
    mSpecularIblMipmapLevels = 1u;
    mIblLoadPending          = false;
    mIblDiffuseCompleted     = false;
    mIblSpecularCompleted    = false;
    PropagateIblToScene();
    return;
  }

  mDiffuseIblUrl  = diffuseStd;
  mSpecularIblUrl = specularStd;

  if(!Self().GetProperty<bool>(Dali::Actor::Property::CONNECTED_TO_SCENE))
  {
    mIblLoadPending = true;
    return;
  }

  mIblLoadPending = false;
  StartIblLoad();
}

void SceneView::SetImageBasedLightIntensity(float intensity)
{
  if(!Dali::Equals(mIblIntensity, intensity))
  {
    mIblIntensity = intensity;
    PropagateIblToScene();
  }
}

void SceneView::SetSkybox(const Dali::String& skyboxUrl)
{
  const std::string skyboxStd = Dali::Integration::ToStdString(skyboxUrl);
  if(mSkyboxUrl != skyboxStd)
  {
    UpdateSkybox(skyboxStd, mSkyboxEnvironmentMapType);
  }
}

void SceneView::SetSkyboxEnvironmentMapType(Scene3D::EnvironmentMapType skyboxEnvironmentMapType)
{
  if(mSkyboxEnvironmentMapType != skyboxEnvironmentMapType)
  {
    UpdateSkybox(mSkyboxUrl, skyboxEnvironmentMapType);
  }
}

Scene3D::EnvironmentMapType SceneView::GetSkyboxEnvironmentMapType() const
{
  return mSkyboxEnvironmentMapType;
}

void SceneView::SetSkyboxIntensity(float intensity)
{
  mSkyboxIntensity = intensity;
  if(intensity < 0.0f)
  {
    DALI_LOG_ERROR("Intensity should be greater than or equal to 0.\n");
    mSkyboxIntensity = 0.0f;
  }

  if(mSkybox)
  {
    mSkybox.RegisterProperty(Dali::Integration::ToDaliString(SKYBOX_INTENSITY_STRING), mSkyboxIntensity);
  }
}

float SceneView::GetSkyboxIntensity() const
{
  return mSkyboxIntensity;
}

void SceneView::SetSkyboxOrientation(const Dali::Quaternion& orientation)
{
  mSkyboxOrientation = orientation;
  if(mSkybox)
  {
    mSkybox.SetProperty(Dali::Actor::Property::ORIENTATION, mSkyboxOrientation);
  }
}

Dali::Quaternion SceneView::GetSkyboxOrientation() const
{
  return mSkyboxOrientation;
}
Dali::Texture SceneView::GetEffectiveDiffuseIblTexture() const
{
  if(mDiffuseIblTexture)
  {
    return mDiffuseIblTexture;
  }
  IblResourceManager iblManager = IblResourceManager::Get();
  return iblManager ? iblManager.GetEmptyCubeTextureWhiteRGB() : Dali::Texture();
}

Dali::Texture SceneView::GetEffectiveSpecularIblTexture() const
{
  if(mSpecularIblTexture)
  {
    return mSpecularIblTexture;
  }
  IblResourceManager iblManager = IblResourceManager::Get();
  return iblManager ? iblManager.GetEmptyCubeTextureWhiteRGB() : Dali::Texture();
}

uint32_t SceneView::GetEffectiveSpecularIblMipmapLevels() const
{
  return mSpecularIblTexture ? mSpecularIblMipmapLevels : 1u;
}

float SceneView::GetImageBasedLightIntensity() const
{
  return mIblIntensity;
}

bool SceneView::SetCamera(Scene3D::Camera3D camera)
{
  if(mInCameraTransition)
  {
    DALI_LOG_ERROR("Cannot change camera during Camera Transition.\n");
    return false;
  }
  CameraActor native = Internal::GetNativeCamera(camera);
  if(!native)
  {
    return false;
  }
  UpdateCamera(native);
  return true;
}

CameraActor SceneView::GetCamera() const
{
  return (mInCameraTransition && mTransitionDestinationCamera) ? mTransitionDestinationCamera : mSelectedCamera;
}

void SceneView::StartCameraTransition(Scene3D::Camera3D camera, float durationSeconds, Dali::AlphaFunction alphaFunction)
{
  CameraActor native = Internal::GetNativeCamera(camera);
  if(!native)
  {
    return;
  }
  RegisterCameraTransition(native, durationSeconds, alphaFunction);
}

uint8_t SceneView::GetSceneMultiSamplingLevel() const
{
  auto holder = mSceneHolder.GetHandle();
  return holder ? Dali::GetImplementation(holder).GetMultiSampledAntiAliasingLevel() : 0u;
}

void SceneView::CancelIblLoadTasks()
{
  if(Dali::Adaptor::IsAvailable())
  {
    if(mIblDiffuseLoadTask)
    {
      Dali::AsyncTaskManager::Get().RemoveTask(mIblDiffuseLoadTask);
    }
    if(mIblSpecularLoadTask)
    {
      Dali::AsyncTaskManager::Get().RemoveTask(mIblSpecularLoadTask);
    }
  }
  mIblDiffuseLoadTask.Reset();
  mIblSpecularLoadTask.Reset();
}

void SceneView::StartIblLoad()
{
  mIblDiffuseCompleted  = false;
  mIblSpecularCompleted = false;

  IblResourceManager iblManager = IblResourceManager::Get();

  Dali::Texture cachedDiffuse;
  uint32_t      cachedDiffuseMipmaps = 1u;
  if(iblManager && iblManager.GetCachedCubeTexture(mDiffuseIblUrl, cachedDiffuse, cachedDiffuseMipmaps))
  {
    mDiffuseIblTexture   = cachedDiffuse;
    mIblDiffuseCompleted = true;
  }
  else if(Dali::Adaptor::IsAvailable())
  {
    mIblDiffuseLoadTask = EnvironmentMapLoadTask::New(mDiffuseIblUrl, Dali::MakeCallback(this, &SceneView::OnIblDiffuseLoadFinished));
    Dali::AsyncTaskManager::Get().AddTask(mIblDiffuseLoadTask);
  }
  else
  {
    mDiffuseIblTexture   = iblManager ? iblManager.GetEmptyCubeTextureWhiteRGB() : Dali::Texture();
    mIblDiffuseCompleted = true;
  }

  Dali::Texture cachedSpecular;
  uint32_t      cachedSpecularMipmaps = 1u;
  if(iblManager && iblManager.GetCachedCubeTexture(mSpecularIblUrl, cachedSpecular, cachedSpecularMipmaps))
  {
    mSpecularIblTexture      = cachedSpecular;
    mSpecularIblMipmapLevels = (cachedSpecularMipmaps > 0u) ? cachedSpecularMipmaps : 1u;
    mIblSpecularCompleted    = true;
  }
  else if(Dali::Adaptor::IsAvailable())
  {
    mIblSpecularLoadTask = EnvironmentMapLoadTask::New(mSpecularIblUrl, Dali::MakeCallback(this, &SceneView::OnIblSpecularLoadFinished));
    Dali::AsyncTaskManager::Get().AddTask(mIblSpecularLoadTask);
  }
  else
  {
    mSpecularIblTexture      = iblManager ? iblManager.GetEmptyCubeTextureWhiteRGB() : Dali::Texture();
    mSpecularIblMipmapLevels = 1u;
    mIblSpecularCompleted    = true;
  }

  if(mIblDiffuseCompleted && mIblSpecularCompleted)
  {
    PropagateIblToScene();
  }
}

void SceneView::OnIblDiffuseLoadFinished(Dali::AsyncTaskPtr task)
{
  if(!task || task.Get() != mIblDiffuseLoadTask.Get())
  {
    return;
  }

  auto* loadTask = static_cast<EnvironmentMapLoadTask*>(task.Get());
  mIblDiffuseLoadTask.Reset();

  IblResourceManager iblManager = IblResourceManager::Get();
  Dali::Texture      loadedTex;
  if(loadTask->HasSucceeded())
  {
    loadedTex = loadTask->GetLoadedTexture();
  }

  if(loadedTex)
  {
    mDiffuseIblTexture = loadedTex;
    if(iblManager)
    {
      iblManager.CacheCubeTexture(loadTask->GetUrl(), loadedTex, loadTask->GetMipmapLevels());
    }
  }
  else
  {
    mDiffuseIblTexture = iblManager ? iblManager.GetEmptyCubeTextureWhiteRGB() : Dali::Texture();
  }

  mIblDiffuseCompleted = true;
  if(mIblDiffuseCompleted && mIblSpecularCompleted)
  {
    PropagateIblToScene();
  }
}

void SceneView::OnIblSpecularLoadFinished(Dali::AsyncTaskPtr task)
{
  if(!task || task.Get() != mIblSpecularLoadTask.Get())
  {
    return;
  }

  auto* loadTask = static_cast<EnvironmentMapLoadTask*>(task.Get());
  mIblSpecularLoadTask.Reset();

  IblResourceManager iblManager = IblResourceManager::Get();
  Dali::Texture      loadedTex;
  if(loadTask->HasSucceeded())
  {
    loadedTex = loadTask->GetLoadedTexture();
  }

  if(loadedTex)
  {
    const uint32_t mipmapLevels = (loadTask->GetMipmapLevels() > 0u) ? loadTask->GetMipmapLevels() : 1u;
    mSpecularIblTexture         = loadedTex;
    mSpecularIblMipmapLevels    = mipmapLevels;
    if(iblManager)
    {
      iblManager.CacheCubeTexture(loadTask->GetUrl(), loadedTex, mipmapLevels);
    }
  }
  else
  {
    mSpecularIblTexture      = iblManager ? iblManager.GetEmptyCubeTextureWhiteRGB() : Dali::Texture();
    mSpecularIblMipmapLevels = 1u;
  }

  mIblSpecularCompleted = true;
  if(mIblDiffuseCompleted && mIblSpecularCompleted)
  {
    PropagateIblToScene();
  }
}

void SceneView::PropagateIblToScene()
{
  if(!mRootLayer)
  {
    return;
  }
  PropagateIblToSubtree(mRootLayer, GetEffectiveDiffuseIblTexture(), GetEffectiveSpecularIblTexture(), GetEffectiveSpecularIblMipmapLevels(), mIblIntensity);
}

void SceneView::PropagateIblToSubtree(Dali::Actor root, const Dali::Texture& diffuse, const Dali::Texture& specular, uint32_t specularMipmapLevels, float intensity)
{
  if(!root)
  {
    return;
  }

  Scene3D::Model3D model = Scene3D::Model3D::DownCast(root);
  if(model)
  {
    GetImpl(model).SetImageBasedLightSource(diffuse, specular, specularMipmapLevels, intensity);
  }

  const uint32_t childCount = root.GetChildCount();
  for(uint32_t i = 0u; i < childCount; ++i)
  {
    PropagateIblToSubtree(root.GetChildAt(i), diffuse, specular, specularMipmapLevels, intensity);
  }
}

void SceneView::CancelSkyboxLoadTask()
{
  if(Dali::Adaptor::IsAvailable() && mSkyboxLoadTask)
  {
    Dali::AsyncTaskManager::Get().RemoveTask(mSkyboxLoadTask);
  }
  mSkyboxLoadTask.Reset();
}

void SceneView::UpdateSkybox(const std::string& skyboxUrl, Scene3D::EnvironmentMapType skyboxEnvironmentMapType)
{
  mSkyboxUrl                = skyboxUrl;
  mSkyboxEnvironmentMapType = skyboxEnvironmentMapType;

  CancelSkyboxLoadTask();

  if(mSkyboxUrl.empty())
  {
    if(mSkybox)
    {
      mSkybox.Unparent();
      mSkybox.Reset();
    }
    mSkyboxTexture.Reset();
    mSkyboxLoadPending = false;
    return;
  }

  if(!Self().GetProperty<bool>(Dali::Actor::Property::CONNECTED_TO_SCENE))
  {
    mSkyboxLoadPending = true;
    return;
  }

  mSkyboxLoadPending = false;
  StartSkyboxLoad();
}

void SceneView::StartSkyboxLoad()
{
  CancelSkyboxLoadTask();

  if(Dali::Adaptor::IsAvailable())
  {
    mSkyboxLoadTask = EnvironmentMapLoadTask::New(mSkyboxUrl,
                                                  mSkyboxEnvironmentMapType,
                                                  false,
                                                  Dali::MakeCallback(this, &SceneView::OnSkyboxLoadFinished));
    Dali::AsyncTaskManager::Get().AddTask(mSkyboxLoadTask);
  }
}

void SceneView::OnSkyboxLoadFinished(Dali::AsyncTaskPtr task)
{
  if(!task || task.Get() != mSkyboxLoadTask.Get())
  {
    return;
  }

  auto* loadTask = static_cast<EnvironmentMapLoadTask*>(task.Get());
  mSkyboxLoadTask.Reset();

  Dali::Texture loadedTex;
  if(loadTask->HasSucceeded())
  {
    loadedTex = loadTask->GetLoadedTexture();
  }

  if(!loadedTex)
  {
    if(mSkybox)
    {
      mSkybox.Unparent();
      mSkybox.Reset();
    }
    mSkyboxTexture.Reset();
    return;
  }

  if(!mSkybox)
  {
    mSkybox = CreateSkybox();
    SetSkyboxIntensity(mSkyboxIntensity);
    SetSkyboxOrientation(mSkyboxOrientation);
    if(mRootLayer)
    {
      mRootLayer.Add(mSkybox);
    }
  }

  mSkyboxTexture = loadedTex;

  Shader  skyboxShader;
  Sampler skyboxSampler = Sampler::New();
  skyboxSampler.SetFilterMode(FilterMode::LINEAR, FilterMode::LINEAR);
  if(loadTask->GetEnvironmentMapType() == Scene3D::EnvironmentMapType::CUBEMAP)
  {
    skyboxShader = Shader::New(Dali::Integration::ToDaliStringView(SHADER_SKYBOX_SHADER_VERT),
                               Dali::Integration::ToDaliStringView(SHADER_SKYBOX_SHADER_FRAG),
                               Shader::Hint::NONE,
                               "SCENE3D_SKYBOX_CUBE");
    skyboxSampler.SetWrapMode(WrapMode::CLAMP_TO_EDGE, WrapMode::CLAMP_TO_EDGE, WrapMode::CLAMP_TO_EDGE);
  }
  else
  {
    skyboxShader = Shader::New(Dali::Integration::ToDaliStringView(SHADER_SKYBOX_SHADER_VERT),
                               Dali::Integration::ToDaliStringView(SHADER_SKYBOX_EQUIRECTANGULAR_SHADER_FRAG),
                               Shader::Hint::NONE,
                               "SCENE3D_SKYBOX_EQUIRECTANGULAR");
    skyboxSampler.SetWrapMode(WrapMode::REPEAT, WrapMode::CLAMP_TO_EDGE);
  }

  Renderer skyboxRenderer = (mSkybox.GetRendererCount() > 0u) ? mSkybox.GetRendererAt(0u) : Renderer();
  if(skyboxRenderer)
  {
    Dali::TextureSet skyboxTextures = TextureSet::New();
    skyboxTextures.SetTexture(0u, mSkyboxTexture);
    skyboxTextures.SetSampler(0u, skyboxSampler);
    skyboxRenderer.SetTextures(skyboxTextures);
    skyboxRenderer.SetShader(skyboxShader);
  }
}

int32_t SceneView::Capture(Dali::CameraActor camera, const Vector2& size)
{
  bool capturePossible = true;
  if(size.x < MIM_CAPTURE_SIZE || size.y < MIM_CAPTURE_SIZE)
  {
    DALI_LOG_ERROR("The width and height should be positive.\n");
    capturePossible = false;
  }

  uint32_t width  = Max(1u, unsigned(size.width));
  uint32_t height = Max(1u, unsigned(size.height));
  if(width > Dali::GetMaxTextureSize() || height > Dali::GetMaxTextureSize())
  {
    DALI_LOG_ERROR("The input size is too large.\n");
    capturePossible = false;
  }

  if(!mRootLayer.GetProperty<bool>(Dali::Actor::Property::CONNECTED_TO_SCENE))
  {
    DALI_LOG_ERROR("Current SceneView is not connected on scene tree\n");
    capturePossible = false;
  }

  if(!capturePossible)
  {
    mFailedCaptureRequests.push_back(mCaptureId);
    if(!mFailedCaptureCallbacks && DALI_LIKELY(Adaptor::IsAvailable()))
    {
      mFailedCaptureCallbacks = MakeCallback(this, &SceneView::OnCaptureFailedIdle);
      if(!Adaptor::Get().AddIdle(mFailedCaptureCallbacks, false))
      {
        mFailedCaptureCallbacks = nullptr;
      }
    }
  }
  else
  {
    if(!camera.GetProperty<bool>(Dali::Actor::Property::CONNECTED_TO_SCENE))
    {
      mRootLayer.Add(camera);
    }

    std::shared_ptr<CaptureData> captureData = std::make_shared<CaptureData>();
    captureData->mCaptureId                  = mCaptureId;
    captureData->mCaptureTexture             = Dali::Texture::New(TextureType::TEXTURE_2D, Pixel::RGBA8888, width, height);
    captureData->mCaptureFrameBuffer         = Dali::FrameBuffer::New(captureData->mCaptureTexture.GetWidth(), captureData->mCaptureTexture.GetHeight(), Dali::FrameBuffer::Attachment::DEPTH_STENCIL);
    DevelFrameBuffer::SetMultiSamplingLevel(captureData->mCaptureFrameBuffer, GetSceneMultiSamplingLevel());
    captureData->mCaptureFrameBuffer.AttachColorTexture(captureData->mCaptureTexture);

    captureData->mCaptureCamera                    = camera;
    captureData->mCaptureCameraOriginalAspectRatio = captureData->mCaptureCamera.GetAspectRatio();
    captureData->mCaptureCamera.SetAspectRatio((float)width / (float)height);

    RenderTaskList taskList   = mSceneHolder.GetHandle().GetRenderTaskList();
    captureData->mCaptureTask = taskList.CreateTask();
    captureData->mCaptureTask.SetInputEnabled(false);
    captureData->mCaptureTask.SetSourceActor(mRootLayer);
    captureData->mCaptureTask.SetExclusive(true);
    captureData->mCaptureTask.SetCullMode(false);
    captureData->mCaptureTask.SetOrderIndex(SCENE_ORDER_INDEX + 1);
    captureData->mCaptureTask.SetCameraActor(captureData->mCaptureCamera);
    captureData->mCaptureTask.SetFrameBuffer(captureData->mCaptureFrameBuffer);
    captureData->mCaptureTask.SetClearEnabled(true);
    captureData->mCaptureTask.SetClearColor(Color::TRANSPARENT);
    captureData->mCaptureTask.SetRefreshRate(Dali::RenderTask::REFRESH_ONCE);

    captureData->mCaptureUrl       = Dali::Ui::ImageUrlUtils::GenerateUrl(captureData->mCaptureFrameBuffer, 0u);
    captureData->mCaptureImageView = Dali::Ui::ImageView::New(captureData->mCaptureUrl.GetUrl());
    captureData->mCaptureImageView.SetProperty(Dali::Actor::Property::SIZE, size);

    Window window = Window::Get(Self());
    window.Add(captureData->mCaptureImageView);

    captureData->mCaptureInvertTexture     = Dali::Texture::New(TextureType::TEXTURE_2D, Pixel::RGBA8888, width, height);
    captureData->mCaptureInvertFrameBuffer = Dali::FrameBuffer::New(captureData->mCaptureInvertTexture.GetWidth(), captureData->mCaptureInvertTexture.GetHeight(), Dali::FrameBuffer::Attachment::NONE);
    captureData->mCaptureInvertFrameBuffer.AttachColorTexture(captureData->mCaptureInvertTexture);

    Dali::Ui::Integration::View::AllowToAddActorToChildBegin(captureData->mCaptureImageView);
    captureData->mCaptureInvertTask = taskList.CreateTask();
    captureData->mCaptureInvertTask.SetInputEnabled(false);
    captureData->mCaptureInvertTask.SetSourceActor(captureData->mCaptureImageView);
    captureData->mCaptureInvertTask.SetExclusive(true);
    captureData->mCaptureInvertTask.SetCullMode(false);
    captureData->mCaptureInvertTask.SetOrderIndex(SCENE_ORDER_INDEX + 2);
    captureData->mCaptureInvertTask.SetBuiltinCameraActor(Dali::RenderTask::BuiltinCameraType::ATTACHED_TO_SOURCE_ACTOR, size);
    Dali::Ui::Integration::View::AllowToAddActorToChildEnd(captureData->mCaptureImageView);
    captureData->mCaptureInvertTask.SetFrameBuffer(captureData->mCaptureInvertFrameBuffer);
    captureData->mCaptureInvertTask.SetClearEnabled(true);
    captureData->mCaptureInvertTask.SetClearColor(Color::TRANSPARENT);
    captureData->mCaptureInvertTask.SetRefreshRate(Dali::RenderTask::REFRESH_ONCE);
    captureData->mCaptureInvertTask.FinishedSignal().Connect(this, &SceneView::OnCaptureFinished);

    captureData->mStartTick = mTimerTickCount;

    mCaptureContainer.push_back(std::make_pair(captureData->mCaptureInvertTask, captureData));

    if(!mCaptureTimer)
    {
      mCaptureTimer = Dali::Timer::New(1000);
      mCaptureTimer.TickSignal().Connect(this, &SceneView::OnTimeOut);
      mCaptureTimer.Start();
    }
  }
  return mCaptureId++;
}

Dali::Ui::Scene3D::Internal::SceneViewCaptureSignal& SceneView::CaptureFinishedSignal()
{
  return mCaptureFinishedSignal;
}

Dali::Ui::Scene3D::Internal::SceneViewTransitionSignal& SceneView::CameraTransitionFinishedSignal()
{
  return mCameraTransitionFinishedSignal;
}

Dali::RenderTask SceneView::GetRenderTask()
{
  return mRenderTask;
}

Dali::Actor SceneView::GetOffScreenRenderableSourceActor()
{
  return (mRootLayer) ? mRootLayer : Dali::Actor();
}

bool SceneView::IsOffScreenRenderTaskExclusive()
{
  return (mRenderTask) ? mRenderTask.IsExclusive() : false;
}

///////////////////////////////////////////////////////////
//
// Private methods
//

void SceneView::OnSceneConnection(int depth)
{
  Window window = Window::Get(Self());
  if(window)
  {
    // Only for on-screen window
    window.ResizedSignal().Connect(this, &SceneView::OnWindowResized);

    mWindow            = window;
    mWindowOrientation = DevelWindow::GetPhysicalOrientation(window);
  }

  // On-screen / Off-screen window
  Dali::Integration::SceneHolder sceneHolder = Dali::Integration::SceneHolder::Get(Self());
  mSceneHolder                               = sceneHolder;
  if(mSceneHolder.GetHandle())
  {
    RenderTaskList taskList = mSceneHolder.GetHandle().GetRenderTaskList();
    mRenderTask             = taskList.CreateTask();
    mRenderTask.SetSourceActor(mRootLayer);
    mRenderTask.SetExclusive(true);
    mRenderTask.SetInputEnabled(true);
    mRenderTask.SetCullMode(false);
    mRenderTask.SetScreenToFrameBufferMappingActor(Self());

    UpdateRenderTask();
  }

  CameraActor selectedCamera = GetCamera();
  selectedCamera             = selectedCamera ? selectedCamera : mDefaultCamera;
  if(selectedCamera)
  {
    UpdateCamera(selectedCamera);
  }

  if(mIblLoadPending)
  {
    mIblLoadPending = false;
    StartIblLoad();
  }

  if(mSkyboxLoadPending && !mSkyboxUrl.empty())
  {
    mSkyboxLoadPending = false;
    StartSkyboxLoad();
  }

  ViewImpl::OnSceneConnection(depth);
}

void SceneView::OnSceneDisconnection()
{
  Window window = mWindow.GetHandle();
  if(window)
  {
    window.ResizedSignal().Disconnect(this, &SceneView::OnWindowResized);
  }
  mWindow.Reset();

  auto                                                                   self = Self();
  Dali::Ui::Scene3D::SceneView                                           handle(Dali::Ui::Scene3D::SceneView::DownCast(self));
  std::vector<std::pair<Dali::RenderTask, std::shared_ptr<CaptureData>>> tempContainer(mCaptureContainer);
  for(auto&& capture : tempContainer)
  {
    mCaptureFinishedSignal.Emit(handle, capture.second->mCaptureId, Dali::Ui::ImageUrl());
  }
  tempContainer.clear();

  for(auto&& capture : mCaptureContainer)
  {
    ResetCaptureData(capture.second);
  }
  mCaptureContainer.clear();

  ResetCaptureTimer();

  if(mSceneHolder.GetHandle())
  {
    if(mRenderTask)
    {
      RenderTaskList taskList = mSceneHolder.GetHandle().GetRenderTaskList();
      taskList.RemoveTask(mRenderTask);
      mRenderTask.Reset();
    }
    mSceneHolder.Reset();
  }
  if(mInCameraTransition)
  {
    mTransitionAnimation.Stop();
    ResetTransition();
  }

  ViewImpl::OnSceneDisconnection();
}

void SceneView::GetOffScreenRenderTasks(Dali::Vector<Dali::RenderTask>& tasks, bool isForward)
{
  if(isForward && mRenderTask)
  {
    tasks.PushBack(mRenderTask);
  }
}

void SceneView::OnInitialize()
{
  ViewImpl::OnInitialize();

  Actor self = Self();
  mRootLayer = DevelLayer::New();
  mRootLayer.SetProperty(Layer::Property::BEHAVIOR, Layer::LAYER_3D);
  mRootLayer.SetProperty(Layer::Property::DEPTH_TEST, true);
  // The models in the SceneView should be have independent coordinate with DALi default coordinate.
  mRootLayer.SetProperty(Dali::Actor::Property::INHERIT_POSITION, false);
  mRootLayer.SetProperty(Dali::Actor::Property::INHERIT_ORIENTATION, false);
  mRootLayer.SetProperty(Dali::Actor::Property::INHERIT_SCALE, false);
  Ui::View selfView = Ui::View::DownCast(self);
  Dali::Ui::Integration::View::AllowToAddActorToChildBegin(selfView);
  DevelActor::Add(self, mRootLayer);
  Dali::Ui::Integration::View::AllowToAddActorToChildEnd(selfView);

  selfView.AppendAccessibilityAttribute("forceChildSearch", "1");
  selfView.SetAccessibilityRole(Dali::Ui::Accessibility::Role::SCENE_3D);

  mDefaultCamera = Dali::CameraActor::New3DCamera();
  mDefaultCamera.SetProperty(Dali::Actor::Property::PARENT_ORIGIN, ParentOrigin::CENTER);
  mDefaultCamera.SetProperty(Dali::Actor::Property::PIVOT, Pivot::CENTER);
  auto publicCamera = Internal::Camera3D::New(mDefaultCamera);
  mRootLayer.Add(publicCamera);
  UpdateCamera(mDefaultCamera);
}

void SceneView::UpdateCamera(CameraActor camera)
{
  if(camera)
  {
    if(mSelectedCamera != camera)
    {
      if(mSelectedCamera)
      {
        mSelectedCamera.SceneDisconnectedSignal().Disconnect(this, &SceneView::OnCameraDisconnected);
      }

      mSelectedCamera = camera;
      camera.SceneDisconnectedSignal().Connect(this, &SceneView::OnCameraDisconnected);
    }

    bool isCameraIncluded = CheckInside(mRootLayer, camera);
    if(!isCameraIncluded)
    {
      auto publicCamera = Internal::GetPublicCamera(camera);
      if(publicCamera)
      {
        if(!CheckInside(Self(), publicCamera))
        {
          mRootLayer.Add(publicCamera);
        }
      }
      else
      {
        mRootLayer.Add(camera);
      }
    }
  }

  UpdateRenderTask();
}

void SceneView::UpdateRenderTask()
{
  UpdateRenderTask(Vector2(Self().GetProperty<float>(Actor::Property::SIZE_WIDTH), Self().GetProperty<float>(Actor::Property::SIZE_HEIGHT)));
}

void SceneView::UpdateRenderTask(const Vector2& size)
{
  if(mRenderTask)
  {
    if(mSelectedCamera != mRenderTask.GetCameraActor())
    {
      mRenderTask.SetCameraActor(mSelectedCamera);
    }
    mRenderTask.SetOrderIndex(SCENE_ORDER_INDEX);
    mRenderTask.SetViewportGuideActor(Self());

    if(size.width > 0.0f && size.height > 0.0f)
    {
      float             aspectRatio  = size.width / size.height;
      Scene3D::Camera3D publicCamera = Internal::GetPublicCamera(mSelectedCamera);
      if(publicCamera)
      {
        Internal::GetImpl(publicCamera).SetAspectRatio(aspectRatio);
      }
      else
      {
        // Camera transitions use a temporary CameraActor without a Camera3D wrapper.
        mSelectedCamera.SetAspectRatio(aspectRatio);
      }
    }

    RotateCamera();
  }
}

void SceneView::OnWindowResized(Window window, Window::WindowSize size)
{
  mWindowOrientation = DevelWindow::GetPhysicalOrientation(window);
  RotateCamera();
}

void SceneView::RotateCamera()
{
  DevelCameraActor::RotateProjection(mSelectedCamera, mWindowOrientation);
}

void SceneView::OnCaptureFinished(Dali::RenderTask task)
{
  auto iter = std::find_if(mCaptureContainer.begin(), mCaptureContainer.end(), [task](std::pair<Dali::RenderTask, std::shared_ptr<CaptureData>> item)
  { return item.first == task; });

  if(iter != mCaptureContainer.end())
  {
    int32_t            captureId = iter->second->mCaptureId;
    Dali::Ui::ImageUrl imageUrl  = Dali::Ui::ImageUrl::New(iter->second->mCaptureInvertTexture);

    ResetCaptureData(iter->second);
    mCaptureContainer.erase(iter);

    auto                         self = Self();
    Dali::Ui::Scene3D::SceneView handle(Dali::Ui::Scene3D::SceneView::DownCast(self));
    mCaptureFinishedSignal.Emit(handle, captureId, imageUrl);
  }

  ResetCaptureTimer();
}

bool SceneView::OnTimeOut()
{
  mTimerTickCount++;
  auto                                                                   self = Self();
  Dali::Ui::Scene3D::SceneView                                           handle(Dali::Ui::Scene3D::SceneView::DownCast(self));
  std::vector<std::pair<Dali::RenderTask, std::shared_ptr<CaptureData>>> tempContainer;
  for(auto&& capture : mCaptureContainer)
  {
    if(capture.second->mStartTick + 1 < mTimerTickCount)
    {
      tempContainer.push_back(capture);
    }
  }

  for(auto&& capture : tempContainer)
  {
    mCaptureFinishedSignal.Emit(handle, capture.second->mCaptureId, Dali::Ui::ImageUrl());
  }

  for(auto&& capture : tempContainer)
  {
    ResetCaptureData(capture.second);
  }
  tempContainer.clear();

  int32_t tickCount = mTimerTickCount;
  auto    it        = std::remove_if(mCaptureContainer.begin(), mCaptureContainer.end(), [tickCount](std::pair<Dali::RenderTask, std::shared_ptr<CaptureData>> item)
            { return item.second->mStartTick + 1 < tickCount; });
  mCaptureContainer.erase(it, mCaptureContainer.end());
  mCaptureContainer.shrink_to_fit();

  ResetCaptureTimer();

  return !mCaptureContainer.empty();
}

void SceneView::OnCameraDisconnected(Dali::Actor actor)
{
  if(!mIsProcessorRegistered)
  {
    mIsProcessorRegistered = true;
    Adaptor::Get().RegisterProcessorOnce(*this);
  }
}

void SceneView::RegisterCameraTransition(CameraActor destinationCamera, float durationSeconds, Dali::AlphaFunction alphaFunction)
{
  if(mInCameraTransition)
  {
    DALI_LOG_ERROR("Cannot start Camera transition before previous Camera transition is finished.\n");
    return;
  }

  if(destinationCamera && !CheckInside(mRootLayer, destinationCamera))
  {
    auto publicCamera = Internal::GetPublicCamera(destinationCamera);
    if(publicCamera)
    {
      if(!CheckInside(Self(), publicCamera))
      {
        mRootLayer.Add(publicCamera);
      }
    }
    else
    {
      mRootLayer.Add(destinationCamera);
    }
  }

  mTransitionSourceCamera      = GetCamera();
  mTransitionDestinationCamera = destinationCamera;
  mTransitionDurationSeconds   = durationSeconds;
  mTransitionAlphaFunction     = alphaFunction;
  mInCameraTransition          = true;

  if(!mIsProcessorRegistered)
  {
    mIsProcessorRegistered = true;
    Adaptor::Get().RegisterProcessorOnce(*this);
  }
}

void SceneView::RequestCameraTransition()
{
  if(mTransitionSourceCamera && mTransitionDestinationCamera && !(mTransitionSourceCamera == mTransitionDestinationCamera))
  {
    Vector3    sourceWorldPosition    = mTransitionSourceCamera.GetProperty<Vector3>(Dali::Actor::Property::WORLD_POSITION);
    Quaternion sourceWorldOrientation = mTransitionSourceCamera.GetProperty<Quaternion>(Dali::Actor::Property::WORLD_ORIENTATION);

    if(!CheckInside(mRootLayer, mTransitionDestinationCamera))
    {
      auto publicCamera = Internal::GetPublicCamera(mTransitionDestinationCamera);
      if(publicCamera)
      {
        if(!CheckInside(Self(), publicCamera))
        {
          mRootLayer.Add(publicCamera);
        }
      }
      else
      {
        mRootLayer.Add(mTransitionDestinationCamera);
      }
    }

    Vector3      destinationWorldPosition;
    Quaternion   destinationWorldOrientation;
    Vector3      destinationWorldScale;
    Dali::Matrix destinationWorldTransform = Dali::DevelActor::GetWorldTransform(mTransitionDestinationCamera);
    destinationWorldTransform.GetTransformComponents(destinationWorldPosition, destinationWorldOrientation, destinationWorldScale);

    if(!mTransitionAnimation)
    {
      mTransitionAnimation = Dali::Animation::New(mTransitionDurationSeconds);
    }

    if(mTransitionAnimation.GetState() != Animation::State::STOPPED)
    {
      mTransitionAnimation.Stop();
    }
    mTransitionAnimation.Clear();

    Dali::KeyFrames positionKeyFrames = Dali::KeyFrames::New();
    positionKeyFrames.Add(0.0f, sourceWorldPosition);
    positionKeyFrames.Add(1.0f, destinationWorldPosition);

    Dali::KeyFrames orientationKeyFrames = Dali::KeyFrames::New();
    orientationKeyFrames.Add(0.0f, sourceWorldOrientation);
    orientationKeyFrames.Add(1.0f, destinationWorldOrientation);

    mTransitionCamera = Dali::CameraActor::New3DCamera();
    mTransitionCamera.SetProperty(Dali::Actor::Property::PARENT_ORIGIN, ParentOrigin::CENTER);
    mTransitionCamera.SetProperty(Dali::Actor::Property::PIVOT, Pivot::CENTER);
    mRootLayer.Add(mTransitionCamera);

    mTransitionAnimation.AnimateBetween(Dali::Property(mTransitionCamera, Dali::Actor::Property::POSITION), positionKeyFrames, mTransitionAlphaFunction, Dali::Animation::Interpolation::LINEAR);
    mTransitionAnimation.AnimateBetween(Dali::Property(mTransitionCamera, Dali::Actor::Property::ORIENTATION), orientationKeyFrames, mTransitionAlphaFunction, Dali::Animation::Interpolation::LINEAR);

    Dali::DevelCameraActor::ProjectionDirection sourceProjectionDirection      = mTransitionSourceCamera.GetProperty<Dali::DevelCameraActor::ProjectionDirection>(Dali::DevelCameraActor::Property::PROJECTION_DIRECTION);
    Dali::DevelCameraActor::ProjectionDirection destinationProjectionDirection = mTransitionDestinationCamera.GetProperty<Dali::DevelCameraActor::ProjectionDirection>(Dali::DevelCameraActor::Property::PROJECTION_DIRECTION);
    if(mTransitionDestinationCamera.GetProjectionMode() == Dali::Camera::ProjectionMode::PERSPECTIVE_PROJECTION)
    {
      float sourceFieldOfView      = mTransitionSourceCamera.GetFieldOfView();
      float destinationFieldOfView = mTransitionDestinationCamera.GetFieldOfView();

      if(sourceProjectionDirection != destinationProjectionDirection)
      {
        float aspect = mTransitionDestinationCamera.GetAspectRatio();
        if(destinationProjectionDirection == Dali::DevelCameraActor::ProjectionDirection::VERTICAL)
        {
          ConvertFovFromHorizontalToVertical(aspect, sourceFieldOfView);
        }
        else
        {
          ConvertFovFromVerticalToHorizontal(aspect, sourceFieldOfView);
        }
      }

      KeyFrames fieldOfViewKeyFrames = KeyFrames::New();
      fieldOfViewKeyFrames.Add(0.0f, sourceFieldOfView);
      fieldOfViewKeyFrames.Add(1.0f, destinationFieldOfView);
      mTransitionAnimation.AnimateBetween(Dali::Property(mTransitionCamera, Dali::CameraActor::Property::FIELD_OF_VIEW), fieldOfViewKeyFrames, mTransitionAlphaFunction, Dali::Animation::Interpolation::LINEAR);
    }
    else
    {
      float sourceOrthographicSize      = mTransitionSourceCamera.GetProperty<float>(Dali::DevelCameraActor::Property::ORTHOGRAPHIC_SIZE);
      float destinationOrthographicSize = mTransitionDestinationCamera.GetProperty<float>(Dali::DevelCameraActor::Property::ORTHOGRAPHIC_SIZE);

      if(sourceProjectionDirection != destinationProjectionDirection)
      {
        float aspect = mTransitionDestinationCamera.GetAspectRatio();
        if(destinationProjectionDirection == Dali::DevelCameraActor::ProjectionDirection::VERTICAL)
        {
          sourceOrthographicSize = sourceOrthographicSize / aspect;
        }
        else
        {
          sourceOrthographicSize = sourceOrthographicSize * aspect;
        }
      }

      KeyFrames orthographicSizeKeyFrames = KeyFrames::New();
      orthographicSizeKeyFrames.Add(0.0f, sourceOrthographicSize);
      orthographicSizeKeyFrames.Add(1.0f, destinationOrthographicSize);
      mTransitionAnimation.AnimateBetween(Dali::Property(mTransitionCamera, Dali::DevelCameraActor::Property::ORTHOGRAPHIC_SIZE), orthographicSizeKeyFrames, mTransitionAlphaFunction, Dali::Animation::Interpolation::LINEAR);
    }

    float destinationNearPlaneDistance = mTransitionDestinationCamera.GetNearClippingPlane();
    float destinationFarPlaneDistance  = mTransitionDestinationCamera.GetFarClippingPlane();
    mTransitionCamera.SetNearClippingPlane(Min(mTransitionSourceCamera.GetNearClippingPlane(), destinationNearPlaneDistance));
    mTransitionCamera.SetFarClippingPlane(Max(mTransitionSourceCamera.GetFarClippingPlane(), destinationFarPlaneDistance));

    mTransitionCamera.SetProperty(Dali::DevelCameraActor::Property::PROJECTION_DIRECTION, destinationProjectionDirection);
    mTransitionCamera.SetProjectionMode(mTransitionDestinationCamera.GetProjectionMode());

    UpdateCamera(mTransitionCamera);

    mTransitionAnimation.FinishedSignal().Connect(this, &SceneView::OnTransitionFinished);

    mTransitionAnimation.Play();
  }
  else
  {
    ResetTransition();
  }
}

void SceneView::ResetTransition()
{
  mTransitionCamera.Reset();
  mTransitionSourceCamera.Reset();
  mTransitionDestinationCamera.Reset();
  mTransitionAnimation.Reset();
  mInCameraTransition = false;
}

void SceneView::OnTransitionFinished(Animation animation)
{
  UpdateCamera(mTransitionDestinationCamera);
  ResetTransition();
}

void SceneView::ResetCaptureData(std::shared_ptr<CaptureData> captureData)
{
  captureData->mCaptureCamera.SetAspectRatio(captureData->mCaptureCameraOriginalAspectRatio);
  if(mSceneHolder.GetHandle())
  {
    RenderTaskList taskList = mSceneHolder.GetHandle().GetRenderTaskList();
    taskList.RemoveTask(captureData->mCaptureTask);
    taskList.RemoveTask(captureData->mCaptureInvertTask);
  }
  captureData->mCaptureTask.Reset();
  captureData->mCaptureInvertTask.Reset();
  captureData->mCaptureTexture.Reset();
  captureData->mCaptureInvertTexture.Reset();
  captureData->mCaptureFrameBuffer.Reset();
  captureData->mCaptureInvertFrameBuffer.Reset();
  captureData->mCaptureUrl.Reset();
  captureData->mCaptureImageView.Unparent();
  captureData->mCaptureImageView.Reset();
}

void SceneView::ResetCaptureTimer()
{
  if(mCaptureContainer.empty() && mCaptureTimer)
  {
    mCaptureTimer.Stop();
    mCaptureTimer.Reset();
    mTimerTickCount = 0;
  }
}

void SceneView::Process(bool postProcessor)
{
  CameraActor selectedCamera = GetCamera();
  if(!selectedCamera || !CheckInside(mRootLayer, selectedCamera))
  {
    UpdateCamera(mDefaultCamera);
  }

  if(mInCameraTransition && !mTransitionCamera)
  {
    RequestCameraTransition();
  }

  mIsProcessorRegistered = false;
}

void SceneView::OnCaptureFailedIdle()
{
  for(auto&& captureId : mFailedCaptureRequests)
  {
    auto                         self = Self();
    Dali::Ui::Scene3D::SceneView handle(Dali::Ui::Scene3D::SceneView::DownCast(self));
    mCaptureFinishedSignal.Emit(handle, captureId, Dali::Ui::ImageUrl());
  }
  mFailedCaptureCallbacks = nullptr;
}

LayoutRect SceneView::OnArrange(const LayoutRect& bounds)
{
  LayoutRect arranged = Ui::ViewImpl::OnArrange(bounds);
  Vector2    size(arranged.width, arranged.height);
  // Layout applies each size axis separately, so it does not call OnSizeSet.
  if(mRootLayer)
  {
    mRootLayer.SetSize(Vector3(size.width, size.height, 0.0f));
  }
  UpdateRenderTask(size);
  return arranged;
}

void SceneView::OnSizeSet(const Vector3& size)
{
  Ui::ViewImpl::OnSizeSet(size);
  if(mRootLayer)
  {
    mRootLayer.SetSize(size);
  }
  UpdateRenderTask();
}

} // namespace Internal
} // namespace Scene3D
} // namespace DALI_NAMESPACE::Ui
