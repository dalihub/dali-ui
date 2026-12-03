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
#include <dali-ui-foundation/public-api/views/view.h>
#include <dali-ui-scene3d/public-api/views/camera3d/camera3d.h>
#include <dali/public-api/animation/alpha-function.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
namespace Internal
{
class SceneView;
}
/**
 * @brief A View that renders its children in a separate 3D scene.
 *
 * Requested dimensions follow the UI layout system, while scene children use
 * centered 3D coordinates. SceneView manages a list of Camera3D instances
 * (each wrapping a DALi Core CameraActor) and renders the scene through the
 * currently selected camera.
 * @SINCE_3_0.4
 */
class DALI_UI_SCENE3D_API SceneView : public Dali::Ui::View
{
public: // Creation & Destruction
  /**
   * @brief Creates an initialized SceneView.
   *
   * @SINCE_3_0.4
   * @return A handle to a newly allocated SceneView
   */
  static SceneView New();

  /**
   * @brief Creates an uninitialized SceneView handle.
   *
   * Calling member functions with an uninitialized handle is not allowed.
   * @SINCE_3_0.4
   */
  SceneView();

  /**
   * @brief Non-virtual destructor.
   *
   * SceneView is a handle type and must not contain data or virtual methods.
   * @SINCE_3_0.4
   */
  ~SceneView();

  /**
   * @brief Copy constructor.
   *
   * Creates another handle that points to the same real object.
   *
   * @SINCE_3_0.4
   * @param[in] sceneView Handle to copy
   */
  SceneView(const SceneView& sceneView);

  /**
   * @brief Move constructor.
   *
   * @SINCE_3_0.4
   * @param[in] rhs Handle to move
   */
  SceneView(SceneView&& rhs) noexcept;

public: // Operators
  /**
   * @brief Copy assignment operator.
   *
   * Changes this handle to point to another real object.
   *
   * @SINCE_3_0.4
   * @param[in] sceneView Object to assign this to
   * @return Reference to this
   */
  SceneView& operator=(const SceneView& sceneView);

  /**
   * @brief Move assignment operator.
   *
   * @SINCE_3_0.4
   * @param[in] rhs Object to assign this to
   * @return Reference to this
   */
  SceneView& operator=(SceneView&& rhs) noexcept;

public: // Static Methods
  /**
   * @brief Downcasts a handle to a SceneView handle.
   *
   * If @p handle points to a SceneView, the downcast produces a valid handle.
   * If not, the returned handle is left uninitialized.
   *
   * @SINCE_3_0.4
   * @param[in] handle Handle to an object
   * @return A handle to a SceneView or an uninitialized handle
   */
  static SceneView DownCast(BaseHandle handle);

public: // Camera Management
  /**
   * @brief Adds a Camera3D to this SceneView.
   *
   * If @p camera is not already a descendant of this SceneView, it is added to
   * the SceneView's hierarchy.
   *
   * @SINCE_3_0.4
   * @param[in] camera The Camera3D to add
   * @return True if the camera was added, false if it is already registered or invalid
   */
  bool AddCamera(Scene3D::Camera3D camera);

  /**
   * @brief Removes a Camera3D from this SceneView.
   *
   * The default camera (index 0) cannot be removed. If the removed camera was
   * currently selected, the SceneView falls back to another registered camera.
   *
   * @SINCE_3_0.4
   * @param[in] camera The Camera3D to remove
   */
  void RemoveCamera(Scene3D::Camera3D camera);

  /**
   * @brief Gets the number of cameras registered in this SceneView.
   *
   * @SINCE_3_0.4
   * @return The number of registered cameras
   */
  uint32_t GetCameraCount() const;

  /**
   * @brief Gets the currently selected Camera3D.
   *
   * During a camera transition, this returns the destination camera.
   *
   * @SINCE_3_0.4
   * @return The selected Camera3D handle, or an uninitialized handle if none
   */
  Scene3D::Camera3D GetSelectedCamera() const;

  /**
   * @brief Gets the Camera3D at the given index.
   *
   * @SINCE_3_0.4
   * @param[in] index The zero-based index of the camera
   * @return The Camera3D at @p index, or an uninitialized handle if out of range
   */
  Scene3D::Camera3D GetCamera(uint32_t index) const;

  /**
   * @brief Gets the Camera3D matching the given name.
   *
   * @SINCE_3_0.4
   * @param[in] name The name of the camera to look up
   * @return The matching Camera3D handle, or an uninitialized handle if not found
   */
  Scene3D::Camera3D GetCamera(const Dali::String& name) const;

  /**
   * @brief Selects the Camera3D at the given index as the active camera.
   *
   * Has no effect while a camera transition is in progress.
   *
   * @SINCE_3_0.4
   * @param[in] index The zero-based index of the camera to select
   * @return True if the camera was selected, false if a transition is in progress or @p index is out of range
   */
  bool SelectCamera(uint32_t index);

  /**
   * @brief Selects the Camera3D with the given name as the active camera.
   *
   * Has no effect while a camera transition is in progress.
   *
   * @SINCE_3_0.4
   * @param[in] name The name of the camera to select
   * @return True if the camera was selected, false if a transition is in progress or no camera matches @p name
   */
  bool SelectCamera(const Dali::String& name);

  /**
   * @brief Starts an animated transition from the current camera to the camera at @p index.
   *
   * @SINCE_3_0.4
   * @param[in] index The zero-based index of the destination camera
   * @param[in] durationSeconds The transition duration in seconds
   * @param[in] alphaFunction The easing alpha function for the transition animation
   */
  void StartCameraTransition(uint32_t index, float durationSeconds, Dali::AlphaFunction alphaFunction = AlphaFunction::DEFAULT);

  /**
   * @brief Starts an animated transition from the current camera to the camera named @p name.
   *
   * @SINCE_3_0.4
   * @param[in] name The name of the destination camera
   * @param[in] durationSeconds The transition duration in seconds
   * @param[in] alphaFunction The easing alpha function for the transition animation
   */
  void StartCameraTransition(const Dali::String& name, float durationSeconds, Dali::AlphaFunction alphaFunction = AlphaFunction::DEFAULT);

public: // Not intended for application developers
  /// @cond internal
  /**
   * @brief Creates a handle using the Internal implementation.
   *
   * @param[in] implementation The SceneView implementation
   */
  explicit DALI_INTERNAL SceneView(Internal::SceneView& implementation);

  /**
   * @brief Allows the creation of this SceneView from an Internal::CustomActor pointer.
   *
   * @param[in] internal A pointer to the internal CustomActor
   */
  explicit DALI_INTERNAL SceneView(Dali::Internal::CustomActor* internal);
  /// @endcond
};
} // namespace DALI_NAMESPACE::Ui::Scene3D
