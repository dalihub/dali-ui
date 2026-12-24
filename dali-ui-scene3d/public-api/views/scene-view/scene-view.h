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
#include <dali-ui-foundation/public-api/views/view.h>
#include <dali/public-api/animation/alpha-function.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/math/quaternion.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/public-api/common/environment-map.h>
#include <dali-ui-scene3d/public-api/views/camera3d/camera3d.h>
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>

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
 * centered 3D coordinates. SceneView renders the scene through its active
 * Camera3D (wrapping a DALi Core CameraActor), creating a default camera on
 * initialization.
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

public: // 3D Scene Management
  /**
   * @brief Adds a View3D object to this SceneView's 3D scene.
   *
   * @SINCE_3_0.4
   * @param[in] view3d The View3D to add to the 3D scene
   */
  void AddView3D(Scene3D::View3D view3d);

  /**
   * @brief Removes a View3D object from this SceneView's 3D scene.
   *
   * @SINCE_3_0.4
   * @param[in] view3d The View3D to remove from the 3D scene
   */
  void RemoveView3D(Scene3D::View3D view3d);

  /**
   * @brief Sets the diffuse and specular Image-Based Lighting (IBL) environment map URLs for this SceneView.
   *
   * If either @p diffuseUrl or @p specularUrl is empty, IBL is reset to the default white fallback cubemap.
   * The current IBL intensity is preserved.
   *
   * @SINCE_3_0.4
   * @param[in] diffuseUrl Path to the diffuse irradiance environment map image
   * @param[in] specularUrl Path to the specular pre-filtered environment map image
   */
  void SetImageBasedLightSource(const Dali::String& diffuseUrl, const Dali::String& specularUrl);

  /**
   * @brief Sets the IBL intensity for models in this SceneView.
   *
   * The recommended range is [0.0f, 1.0f], but values outside this range are not clamped.
   * A value of 0.0f removes the IBL contribution, while 1.0f uses the environment maps
   * at their original intensity. The default value is 1.0f.
   * Changing the intensity does not reload the environment maps.
   *
   * @SINCE_3_0.7
   * @param[in] intensity Intensity multiplier for IBL
   */
  void SetImageBasedLightIntensity(float intensity);

  /**
   * @brief Gets the IBL intensity for models in this SceneView.
   *
   * @SINCE_3_0.7
   * @return The current IBL intensity, initially 1.0f
   */
  float GetImageBasedLightIntensity() const;

public: // Skybox Management
  /**
   * @brief Sets the skybox environment map image URL for this SceneView.
   *
   * The skybox texture starts loading asynchronously when this SceneView is connected to a scene.
   * Passing an empty string removes any active skybox and cancels pending loads.
   * By default, the environment map layout is auto-detected (EnvironmentMapType::AUTO).
   * Use SetSkyboxEnvironmentMapType() to explicitly specify CUBEMAP or EQUIRECTANGULAR.
   *
   * @SINCE_3_0.7
   * @param[in] skyboxUrl Image URL for the skybox, or empty to remove the skybox
   */
  void SetSkybox(const Dali::String& skyboxUrl);

  /**
   * @brief Sets the environment map layout type for this SceneView's skybox.
   *
   * If a skybox URL is already set and the type changes, any in-flight load request is canceled
   * and restarted with the new type.
   *
   * @SINCE_3_0.7
   * @param[in] skyboxEnvironmentMapType Environment map type for the skybox (default: EnvironmentMapType::AUTO)
   */
  void SetSkyboxEnvironmentMapType(Scene3D::EnvironmentMapType skyboxEnvironmentMapType);

  /**
   * @brief Gets the environment map layout type configured for this SceneView's skybox.
   *
   * @SINCE_3_0.7
   * @return The configured EnvironmentMapType
   */
  Scene3D::EnvironmentMapType GetSkyboxEnvironmentMapType() const;

  /**
   * @brief Sets the skybox intensity multiplier.
   *
   * The intensity is multiplied into the sampled skybox color. Negative values are clamped to 0.0f.
   * Default value is 1.0f.
   *
   * @SINCE_3_0.7
   * @param[in] intensity Non-negative intensity multiplier
   */
  void SetSkyboxIntensity(float intensity);

  /**
   * @brief Gets the skybox intensity multiplier.
   *
   * @SINCE_3_0.7
   * @return The current skybox intensity (default: 1.0f)
   */
  float GetSkyboxIntensity() const;

  /**
   * @brief Sets the orientation of the skybox.
   *
   * @SINCE_3_0.7
   * @param[in] orientation Quaternion representing the skybox orientation
   */
  void SetSkyboxOrientation(const Dali::Quaternion& orientation);

  /**
   * @brief Gets the orientation of the skybox.
   *
   * @SINCE_3_0.7
   * @return The current skybox orientation
   */
  Dali::Quaternion GetSkyboxOrientation() const;

public: // Camera Management
  /**
   * @brief Sets the active Camera3D for this SceneView.
   *
   * If @p camera is not already a descendant of this SceneView, it is added to
   * the SceneView's hierarchy. Has no effect while a camera transition is in progress.
   * The camera's aspect ratio follows this SceneView's size.
   *
   * @SINCE_3_0.4
   * @param[in] camera The Camera3D to set as active
   * @return True if the camera was set, false if @p camera is invalid or a camera transition is in progress
   */
  bool SetCamera(Scene3D::Camera3D camera);

  /**
   * @brief Gets the currently active Camera3D.
   *
   * During a camera transition, this returns the destination camera.
   *
   * @SINCE_3_0.4
   * @return The active Camera3D handle, or an uninitialized handle if none
   */
  Scene3D::Camera3D GetCamera() const;

  /**
   * @brief Starts an animated transition from the current camera to @p camera.
   *
   * If @p camera is not already a descendant of this SceneView, it is added to
   * the SceneView's hierarchy. Has no effect if @p camera is invalid or another
   * camera transition is already in progress.
   *
   * @SINCE_3_0.4
   * @param[in] camera The destination Camera3D to transition to
   * @param[in] durationSeconds The transition duration in seconds
   * @param[in] alphaFunction The easing alpha function for the transition animation
   */
  void StartCameraTransition(Scene3D::Camera3D camera, float durationSeconds, Dali::AlphaFunction alphaFunction = AlphaFunction::DEFAULT);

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
