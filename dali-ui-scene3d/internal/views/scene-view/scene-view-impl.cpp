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
#include <algorithm>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/views/camera3d/camera3d-impl.h>

using Dali::Integration::ToStdString;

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

static constexpr int32_t SCENE_ORDER_INDEX = 100;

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

bool SceneView::AddCamera(Scene3D::Camera3D camera)
{
  DALI_ASSERT_ALWAYS(camera);
  if(!AddCamera(Internal::GetNativeCamera(camera)))
  {
    return false;
  }
  if(!CheckInside(mRootLayer, camera))
  {
    mRootLayer.Add(camera);
  }
  return true;
}

bool SceneView::AddCamera(CameraActor camera)
{
  if(!camera)
  {
    return false;
  }
  if(std::find(mCameras.begin(), mCameras.end(), camera) != mCameras.end())
  {
    DALI_LOG_ERROR("Camera [%s] already exists.\n", ToStdString(camera.GetProperty(Actor::Property::NAME)).c_str());
    return false;
  }
  if(mCameras.empty())
  {
    UpdateCamera(camera);
  }
  mCameras.push_back(camera);
  return true;
}

void SceneView::RemoveCamera(Scene3D::Camera3D camera)
{
  auto native = Internal::GetNativeCamera(camera);
  if(!native || native == GetCamera(0u))
  {
    return;
  }
  if(std::find(mCameras.begin(), mCameras.end(), native) == mCameras.end())
  {
    return;
  }
  RemoveCamera(native);
  if(camera)
  {
    camera.Unparent();
  }
}

void SceneView::RemoveCamera(CameraActor camera)
{
  if(camera == mDefaultCamera)
  {
    DALI_LOG_ERROR("Default Camera cannot removed.\n");
    return;
  }

  if(camera)
  {
    for(uint32_t i = 0; i < mCameras.size(); ++i)
    {
      if(mCameras[i] == camera)
      {
        mCameras.erase(mCameras.begin() + i);
        break;
      }
    }

    if(mSelectedCamera == camera)
    {
      CameraActor newCurrentCamera = *mCameras.begin();
      UpdateCamera(newCurrentCamera);
    }
  }
}

uint32_t SceneView::GetCameraCount() const
{
  return mCameras.size();
}

CameraActor SceneView::GetSelectedCamera() const
{
  return (mInCameraTransition && mTransitionDestinationCamera) ? mTransitionDestinationCamera : mSelectedCamera;
}

CameraActor SceneView::GetCamera(uint32_t index) const
{
  if(index < mCameras.size())
  {
    return mCameras[index];
  }
  DALI_LOG_ERROR("Input index is out of bounds\n");
  return CameraActor();
}

CameraActor SceneView::GetCamera(const std::string& name) const
{
  CameraActor returnCamera;
  for(auto&& camera : mCameras)
  {
    if(ToStdString(camera.GetProperty(Actor::Property::NAME)) == name)
    {
      returnCamera = camera;
      break;
    }
  }
  return returnCamera;
}

bool SceneView::SelectCamera(uint32_t index)
{
  if(mInCameraTransition)
  {
    DALI_LOG_ERROR("Cannot change camera during Camera Transition.\n");
    return false;
  }
  CameraActor camera = GetCamera(index);
  if(!camera)
  {
    return false;
  }
  UpdateCamera(camera);
  return true;
}

bool SceneView::SelectCamera(const std::string& name)
{
  if(mInCameraTransition)
  {
    DALI_LOG_ERROR("Cannot change camera during Camera Transition.\n");
    return false;
  }
  CameraActor camera = GetCamera(name);
  if(!camera)
  {
    return false;
  }
  UpdateCamera(camera);
  return true;
}

void SceneView::StartCameraTransition(uint32_t index, float durationSeconds, Dali::AlphaFunction alphaFunction)
{
  RegisterCameraTransition(GetCamera(index), durationSeconds, alphaFunction);
}

void SceneView::StartCameraTransition(const std::string& name, float durationSeconds, Dali::AlphaFunction alphaFunction)
{
  RegisterCameraTransition(GetCamera(name), durationSeconds, alphaFunction);
}

uint8_t SceneView::GetSceneMultiSamplingLevel() const
{
  auto holder = mSceneHolder.GetHandle();
  return holder ? Dali::GetImplementation(holder).GetMultiSampledAntiAliasingLevel() : 0u;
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

    captureData->mCaptureInvertTask = taskList.CreateTask();
    captureData->mCaptureInvertTask.SetSourceActor(captureData->mCaptureImageView);
    captureData->mCaptureInvertTask.SetExclusive(true);
    captureData->mCaptureInvertTask.SetCullMode(false);
    captureData->mCaptureInvertTask.SetOrderIndex(SCENE_ORDER_INDEX + 2);
    captureData->mCaptureInvertTask.SetBuiltinCameraActor(Dali::RenderTask::BuiltinCameraType::ATTACHED_TO_SOURCE_ACTOR, size);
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

  CameraActor selectedCamera = GetSelectedCamera();
  selectedCamera             = selectedCamera ? selectedCamera : mDefaultCamera;
  if(selectedCamera)
  {
    UpdateCamera(selectedCamera);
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
  auto publicCamera = Internal::Camera3D::Wrap(mDefaultCamera);
  mRootLayer.Add(publicCamera);
  AddCamera(mDefaultCamera);
  UpdateCamera(mDefaultCamera);
}

void SceneView::OnChildAdd(Actor& child)
{
  if(child != mRootLayer)
  {
    mRootLayer.Add(child);
  }
  ViewImpl::OnChildAdd(child);
}

void SceneView::OnChildRemove(Actor& child)
{
  mRootLayer.Remove(child);
  ViewImpl::OnChildRemove(child);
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
      // OnSceneConnection can run before SceneView redirects its new child to the 3D layer.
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
  if(mRenderTask)
  {
    if(mSelectedCamera != mRenderTask.GetCameraActor())
    {
      mRenderTask.SetCameraActor(mSelectedCamera);
    }
    const auto width  = static_cast<uint32_t>(Self().GetProperty<float>(Actor::Property::SIZE_WIDTH));
    const auto height = static_cast<uint32_t>(Self().GetProperty<float>(Actor::Property::SIZE_HEIGHT));
    mRenderTask.SetOrderIndex(SCENE_ORDER_INDEX);
    mRenderTask.SetViewportGuideActor(Self());

    if(width > 0u && height > 0u)
    {
      float aspectRatio = static_cast<float>(width) / static_cast<float>(height);
      mSelectedCamera.SetAspectRatio(aspectRatio);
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

  mTransitionSourceCamera      = GetSelectedCamera();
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
      mRootLayer.Add(mTransitionDestinationCamera);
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
  CameraActor selectedCamera = GetSelectedCamera();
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
