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
#include <dali-ui-foundation/public-api/image-loader/image-url.h>
#include <dali-ui-foundation/public-api/views/image/image-view.h>
#include <dali-ui-foundation/public-api/views/view-impl.h>
#include <dali/integration-api/adaptor-framework/scene-holder.h>
#include <dali/integration-api/processor-interface.h>
#include <dali/public-api/actors/camera-actor.h>
#include <dali/public-api/actors/layer.h>
#include <dali/public-api/adaptor-framework/timer.h>
#include <dali/public-api/adaptor-framework/window.h>
#include <dali/public-api/animation/animation.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/math/quaternion.h>
#include <dali/public-api/object/weak-handle.h>
#include <dali/public-api/render-tasks/render-task.h>
#include <dali/public-api/rendering/frame-buffer.h>
#include <dali/public-api/rendering/texture.h>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/common/environment-map-load-task.h>
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>

namespace DALI_NAMESPACE::Ui
{
namespace Scene3D
{
class SceneView;

namespace Internal
{
using SceneViewCaptureSignal    = Signal<void(Scene3D::SceneView, int32_t, Dali::Ui::ImageUrl)>;
using SceneViewTransitionSignal = Signal<void(Scene3D::SceneView)>;

/**
 * @brief Impl class for SceneView.
 */
class SceneView : public Dali::Ui::ViewImpl, public Dali::Integration::Processor
{
public:
  /**
   * @brief Creates a new SceneView.
   *
   * @return A public handle to the newly allocated SceneView.
   */
  static Dali::Ui::Scene3D::SceneView New();

  /**
   * @copydoc Scene3D::SceneView::AddView3D()
   */
  void AddView3D(Scene3D::View3D view3d);

  /**
   * @copydoc Scene3D::SceneView::RemoveView3D()
   */
  void RemoveView3D(Scene3D::View3D view3d);

  /**
   * @copydoc Scene3D::SceneView::SetImageBasedLightSource()
   */
  void SetImageBasedLightSource(const Dali::String& diffuseUrl, const Dali::String& specularUrl);

  /**
   * @copydoc Scene3D::SceneView::SetImageBasedLightIntensity()
   */
  void SetImageBasedLightIntensity(float intensity);

  /**
   * @copydoc Scene3D::SceneView::SetSkybox()
   */
  void SetSkybox(const Dali::String& skyboxUrl);

  /**
   * @copydoc Scene3D::SceneView::SetSkyboxEnvironmentMapType()
   */
  void SetSkyboxEnvironmentMapType(Scene3D::EnvironmentMapType skyboxEnvironmentMapType);

  /**
   * @copydoc Scene3D::SceneView::GetSkyboxEnvironmentMapType()
   */
  Scene3D::EnvironmentMapType GetSkyboxEnvironmentMapType() const;

  /**
   * @copydoc Scene3D::SceneView::SetSkyboxIntensity()
   */
  void SetSkyboxIntensity(float intensity);

  /**
   * @copydoc Scene3D::SceneView::GetSkyboxIntensity()
   */
  float GetSkyboxIntensity() const;

  /**
   * @copydoc Scene3D::SceneView::SetSkyboxOrientation()
   */
  void SetSkyboxOrientation(const Dali::Quaternion& orientation);

  /**
   * @copydoc Scene3D::SceneView::GetSkyboxOrientation()
   */
  Dali::Quaternion GetSkyboxOrientation() const;

  /**
   * @brief Returns the active diffuse IBL cubemap texture, or the default white fallback cubemap.
   *
   * @return Effective diffuse cubemap Texture handle
   */
  Dali::Texture GetEffectiveDiffuseIblTexture() const;

  /**
   * @brief Returns the active specular IBL cubemap texture, or the default white fallback cubemap.
   *
   * @return Effective specular cubemap Texture handle
   */
  Dali::Texture GetEffectiveSpecularIblTexture() const;

  /**
   * @brief Returns the mipmap level count for the active specular IBL cubemap, or 1 if using fallback.
   *
   * @return Effective specular mipmap level count
   */
  uint32_t GetEffectiveSpecularIblMipmapLevels() const;

  /**
   * @copydoc Scene3D::SceneView::GetImageBasedLightIntensity()
   */
  float GetImageBasedLightIntensity() const;

  /**
   * @copydoc Scene3D::SceneView::SetCamera()
   */
  bool SetCamera(Scene3D::Camera3D camera);

  /**
   * @copydoc Scene3D::SceneView::GetCamera()
   */
  CameraActor GetCamera() const;

  /**
   * @copydoc Scene3D::SceneView::StartCameraTransition()
   */
  void StartCameraTransition(Scene3D::Camera3D camera, float durationSeconds, Dali::AlphaFunction alphaFunction);

  /**
   * @copydoc SceneView::Capture()
   */
  int32_t Capture(Dali::CameraActor camera, const Vector2& size);

  /**
   * @copydoc SceneView::CaptureFinishedSignal
   */
  Dali::Ui::Scene3D::Internal::SceneViewCaptureSignal& CaptureFinishedSignal();

  /**
   * @copydoc SceneView::CameraTransitionFinishedSignal
   */
  Dali::Ui::Scene3D::Internal::SceneViewTransitionSignal& CameraTransitionFinishedSignal();

  /**
   * @brief Gets current RenderTask
   */
  Dali::RenderTask GetRenderTask();

  // Properties

  /**
   * @copydoc Ui::Internal::View::GetOffScreenRenderableSourceActor
   */
  Dali::Actor GetOffScreenRenderableSourceActor() override;

  /**
   * @copydoc Ui::Internal::View::IsOffScreenRenderTaskExclusive
   */
  bool IsOffScreenRenderTaskExclusive() override;

protected:
  /**
   * @brief Constructs a new SceneView.
   */
  SceneView() = default;

  /**
   * A reference counted object may only be deleted by calling Unreference()
   */
  ~SceneView() override;

private:
  /**
   * Data to store Capture related objects.
   */
  struct CaptureData
  {
    int32_t             mStartTick;
    int32_t             mCaptureId;                        // Unique Key to distinguish requested Captures.
    float               mCaptureCameraOriginalAspectRatio; // Original AspectRatio of the input cameras
    Dali::Ui::ImageUrl  mCaptureUrl;                       // URL for first captured buffer, but it is Y-inverted.
    Dali::Ui::ImageView mCaptureImageView;                 // ImageView to draw first capture buffer to be transferred as input for invert.
    Dali::CameraActor   mCaptureCamera;                    // CameraActor to draw first capture buffer
    Dali::RenderTask    mCaptureTask;                      // RenderTask that is used to capture first buffer.
    Dali::Texture       mCaptureTexture;                   // First Captured texture, but it is Y-inverted.
    Dali::FrameBuffer   mCaptureFrameBuffer;               // First Captured FBO, but it is Y-inverted.
    Dali::CameraActor   mCaptureInvertCamera;              // CameraActor to invert first captured buffer by second pass.
    Dali::RenderTask    mCaptureInvertTask;                // RenderTask to invert first captured buffer.
    Dali::Texture       mCaptureInvertTexture;             // Result texture of second pass. This is final Texture result.
    Dali::FrameBuffer   mCaptureInvertFrameBuffer;         // FBO for final Texture result
  };
  /**
   * @copydoc CustomActorImpl::OnSceneConnection()
   */
  void OnSceneConnection(int depth) override;

  /**
   * @copydoc CustomActorImpl::OnSceneDisconnection()
   */
  void OnSceneDisconnection() override;

  /**
   * @copydoc CustomActorImpl::GetOffScreenRenderTasks()
   */
  void GetOffScreenRenderTasks(Dali::Vector<Dali::RenderTask>& tasks, bool isForward) override;

  /**
   * @copydoc Ui::View::OnInitialize()
   */
  void OnInitialize() override;

  /**
   * @copydoc Ui::ViewImpl::OnArrange()
   */
  LayoutRect OnArrange(const LayoutRect& bounds) override;

  /**
   * @copydoc Ui::ViewImpl::OnSizeSet()
   */
  void OnSizeSet(const Vector3& size) override;

  /**
   * @brief Changes main camera as a input camera
   *
   * @param camera CameraActor that will be a main camera of the SceneView
   */
  void UpdateCamera(CameraActor camera);

  /**
   * @brief Updates RenderTask to use the selected camera
   */
  void UpdateRenderTask();

  /**
   * @brief Updates the render task using the size selected by the layout pass.
   */
  void UpdateRenderTask(const Vector2& size);

  /**
   * @brief Callback that will be called when window is resized.
   */
  void OnWindowResized(Window window, Window::WindowSize size);

  /**
   * @brief Updates camera's projection orientation according to the screen orientation.
   */
  void RotateCamera();

  /**
   * @brief CaptureFinished Callback that is called the capture rendering is finished.
   * @param[in] task RenderTask that draws requested capture scene.
   */
  void OnCaptureFinished(Dali::RenderTask task);

  /**
   * @brief Time out Callback to handle the case each capture request is not finished for long time.
   * @return True if the timer needs to go on.
   */
  bool OnTimeOut();

  /**
   * @brief OffScene Callback of camera actor to check whether the SceneView has valid camera or not.
   * @param[in] actor Disconnected Camera3D.
   */
  void OnCameraDisconnected(Dali::Actor actor);

  /**
   * @brief Registers Camera Transition to processor
   */
  void RegisterCameraTransition(CameraActor destinationCamera, float durationSeconds, Dali::AlphaFunction alphaFunction);

  /**
   * @brief Requests Camera Transition
   * @note This method is called in Process.
   */
  void RequestCameraTransition();

  /**
   * @brief Resets Transition information.
   * This method is called when the transition is finished or invalid transition is requested.
   */
  void ResetTransition();

  /**
   * @brief Camera Transition finished callback.
   * @param[in] animation animation for this Transition
   */
  void OnTransitionFinished(Animation animation);

  /**
   * @brief Reset CaptureData when the capture is finished or failed.
   * @param[in] captureData CaptureData to be reset.
   */
  void ResetCaptureData(std::shared_ptr<CaptureData> captureData);

  /**
   * @brief Reset Capture timer when there isn't any capture in progress.
   */
  void ResetCaptureTimer();

  /**
   * @brief Emit capture failed event on idle.
   */
  void OnCaptureFailedIdle();

  /**
   * @brief Gets the multi-sampling level for the current scene holder.
   */
  uint8_t GetSceneMultiSamplingLevel() const;

  /**
   * @brief Cancels any in-flight diffuse/specular IBL load tasks.
   */
  void CancelIblLoadTasks();

  /**
   * @brief Starts loading diffuse and specular IBL cubemaps (checking cache first).
   */
  void StartIblLoad();

  /**
   * @brief Main-thread callback invoked when the diffuse IBL load task finishes.
   *
   * @param[in] task Completed AsyncTask handle
   */
  void OnIblDiffuseLoadFinished(Dali::AsyncTaskPtr task);

  /**
   * @brief Main-thread callback invoked when the specular IBL load task finishes.
   *
   * @param[in] task Completed AsyncTask handle
   */
  void OnIblSpecularLoadFinished(Dali::AsyncTaskPtr task);

  /**
   * @brief Propagates the current effective IBL textures and intensity to all descendant Model3D views under mRootLayer.
   */
  void PropagateIblToScene();

  /**
   * @brief Recursively propagates IBL textures to all Model3D views within the subtree rooted at @p root.
   *
   * @param[in] root Root actor of the subtree to traverse
   * @param[in] diffuse Diffuse IBL cubemap texture
   * @param[in] specular Specular IBL cubemap texture
   * @param[in] specularMipmapLevels Specular cubemap mipmap level count
   * @param[in] intensity IBL intensity
   */
  void PropagateIblToSubtree(Dali::Actor root, const Dali::Texture& diffuse, const Dali::Texture& specular, uint32_t specularMipmapLevels, float intensity);

  /**
   * @brief Cancels any in-flight skybox environment map load task.
   */
  void CancelSkyboxLoadTask();

  /**
   * @brief Updates the skybox URL and environment map type and schedules loading when connected to the scene.
   *
   * @param[in] skyboxUrl File path to the skybox image (empty clears the skybox)
   * @param[in] skyboxEnvironmentMapType Requested environment map layout type
   */
  void UpdateSkybox(const std::string& skyboxUrl, Scene3D::EnvironmentMapType skyboxEnvironmentMapType);

  /**
   * @brief Starts asynchronously loading the configured skybox environment map.
   */
  void StartSkyboxLoad();

  /**
   * @brief Main-thread callback invoked when the skybox load task finishes.
   *
   * @param[in] task Completed AsyncTask handle
   */
  void OnSkyboxLoadFinished(Dali::AsyncTaskPtr task);

private: // Implementation of Processor
  /**
   * @copydoc Dali::Integration::Processor::Process()
   * @note This process check the SceneView has activated Camera3D or not.
   * If not, select default camera.
   * And, this process generates camera transition animation that is triggered by StartCameraTransition method.
   */
  void Process(bool postProcessor) override;

  /**
   * @copydoc Dali::Integration::Processor::GetProcessorName()
   */
  std::string_view GetProcessorName() const override
  {
    return "SceneViewImpl";
  }

  /////////////////////////////////////////////////////////////
  // RenderTask to render child objects as a 3D Scene
  Dali::WeakHandle<Dali::Window>                      mWindow;
  Dali::WeakHandle<Dali::Integration::SceneHolder>    mSceneHolder;
  CameraActor                                         mDefaultCamera;
  CameraActor                                         mSelectedCamera;
  Dali::RenderTask                                    mRenderTask;
  Layer                                               mRootLayer;
  int32_t                                             mWindowOrientation{0};
  Dali::Ui::Scene3D::Internal::SceneViewCaptureSignal mCaptureFinishedSignal;
  std::vector<int32_t>                                mFailedCaptureRequests;
  CallbackBase*                                       mFailedCaptureCallbacks{nullptr};

  // camera Transition
  CameraActor                                            mTransitionCamera;
  CameraActor                                            mTransitionSourceCamera;
  CameraActor                                            mTransitionDestinationCamera;
  float                                                  mTransitionDurationSeconds{0.0f};
  AlphaFunction                                          mTransitionAlphaFunction;
  bool                                                   mInCameraTransition{false};
  Animation                                              mTransitionAnimation;
  Dali::Ui::Scene3D::Internal::SceneViewTransitionSignal mCameraTransitionFinishedSignal;

  int32_t                                                                mCaptureId{0};     // Capture ID for requested capture, this is incrementally increasing.
  std::vector<std::pair<Dali::RenderTask, std::shared_ptr<CaptureData>>> mCaptureContainer; // Container that stores CaptureData until the Capture is finished.
  Dali::Timer                                                            mCaptureTimer;     // Timer to check the capture is time out or not.
  int32_t                                                                mTimerTickCount{0};

  bool mIsProcessorRegistered{false};

  // Image-Based Lighting (IBL)
  std::string               mDiffuseIblUrl;
  std::string               mSpecularIblUrl;
  Dali::Texture             mDiffuseIblTexture;
  Dali::Texture             mSpecularIblTexture;
  uint32_t                  mSpecularIblMipmapLevels{1u};
  float                     mIblIntensity{1.0f};
  EnvironmentMapLoadTaskPtr mIblDiffuseLoadTask;
  EnvironmentMapLoadTaskPtr mIblSpecularLoadTask;
  bool                      mIblLoadPending{false};
  bool                      mIblDiffuseCompleted{false};
  bool                      mIblSpecularCompleted{false};

  // Skybox
  Dali::Actor                 mSkybox;
  Dali::Quaternion            mSkyboxOrientation;
  float                       mSkyboxIntensity{1.0f};
  std::string                 mSkyboxUrl;
  Scene3D::EnvironmentMapType mSkyboxEnvironmentMapType{Scene3D::EnvironmentMapType::AUTO};
  Dali::Texture               mSkyboxTexture;
  EnvironmentMapLoadTaskPtr   mSkyboxLoadTask;
  bool                        mSkyboxLoadPending{false};
};

} // namespace Internal

// Helpers for public-api forwarding methods
inline Dali::Ui::Scene3D::Internal::SceneView& GetImpl(Dali::Ui::Scene3D::SceneView& obj)
{
  DALI_ASSERT_ALWAYS(obj);
  Dali::RefObject& handle = obj.GetImplementation();
  return static_cast<Dali::Ui::Scene3D::Internal::SceneView&>(handle);
}

inline const Dali::Ui::Scene3D::Internal::SceneView& GetImpl(const Dali::Ui::Scene3D::SceneView& obj)
{
  DALI_ASSERT_ALWAYS(obj);
  const Dali::RefObject& handle = obj.GetImplementation();
  return static_cast<const Dali::Ui::Scene3D::Internal::SceneView&>(handle);
}

} // namespace Scene3D

} //namespace DALI_NAMESPACE::Ui
