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

#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>
#include <dali/public-api/math/radian.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
namespace Internal
{
class Camera3D;
}

/**
 * @brief Public 3D camera object for Scene3D.
 *
 * Position and orientation belong to this View3D handle, while lens and
 * projection settings are delegated to an internal rendering camera.
 * Field of view is specified in radians.
 * @SINCE_3_0.4
 */
class DALI_UI_SCENE3D_API Camera3D : public View3D
{
public:
  /**
   * @brief Enumeration for camera projection modes.
   * @SINCE_3_0.4
   */
  enum class ProjectionMode
  {
    PERSPECTIVE, ///< Perspective projection @SINCE_3_0.4
    ORTHOGRAPHIC ///< Orthographic projection @SINCE_3_0.4
  };

public: // Creation & Destruction
  /**
   * @brief Creates an initialized Camera3D.
   *
   * @SINCE_3_0.4
   * @return A handle to a newly allocated Camera3D
   */
  static Camera3D New();

  /**
   * @brief Creates an uninitialized Camera3D handle.
   *
   * Calling member functions with an uninitialized handle is not allowed.
   * @SINCE_3_0.4
   */
  Camera3D();

  /**
   * @brief Non-virtual destructor.
   *
   * Camera3D is a handle type and must not contain data or virtual methods.
   * @SINCE_3_0.4
   */
  ~Camera3D();

  /**
   * @brief Copy constructor.
   *
   * Creates another handle that points to the same real object.
   *
   * @SINCE_3_0.4
   * @param[in] camera Handle to copy
   */
  Camera3D(const Camera3D& camera);

  /**
   * @brief Move constructor.
   *
   * @SINCE_3_0.4
   * @param[in] rhs Handle to move
   */
  Camera3D(Camera3D&& rhs) noexcept;

public: // Operators
  /**
   * @brief Copy assignment operator.
   *
   * Changes this handle to point to another real object.
   *
   * @SINCE_3_0.4
   * @param[in] camera Object to assign this to
   * @return Reference to this
   */
  Camera3D& operator=(const Camera3D& camera);

  /**
   * @brief Move assignment operator.
   *
   * @SINCE_3_0.4
   * @param[in] rhs Object to assign this to
   * @return Reference to this
   */
  Camera3D& operator=(Camera3D&& rhs) noexcept;

public: // Static Methods
  /**
   * @brief Downcasts a handle to a Camera3D handle.
   *
   * If @p handle points to a Camera3D, the downcast produces a valid handle.
   * If not, the returned handle is left uninitialized.
   *
   * @SINCE_3_0.4
   * @param[in] handle Handle to an object
   * @return A handle to a Camera3D or an uninitialized handle
   */
  static Camera3D DownCast(BaseHandle handle);

public: // Projection & Lens
  /**
   * @brief Sets the camera projection mode.
   *
   * @SINCE_3_0.4
   * @param[in] mode The projection mode (PERSPECTIVE or ORTHOGRAPHIC)
   */
  void SetProjectionMode(ProjectionMode mode);

  /**
   * @brief Gets the camera projection mode.
   *
   * @SINCE_3_0.4
   * @return The current projection mode
   */
  ProjectionMode GetProjectionMode() const;

  /**
   * @brief Sets the camera's field of view in radians.
   *
   * @SINCE_3_0.4
   * @param[in] radians The field of view angle in radians
   */
  void SetFieldOfView(Radian radians);

  /**
   * @brief Gets the camera's field of view in radians.
   *
   * @SINCE_3_0.4
   * @return The field of view angle in radians
   */
  Radian GetFieldOfView() const;

  /**
   * @brief Sets the orthographic size used when in orthographic projection mode.
   *
   * @SINCE_3_0.4
   * @param[in] size The orthographic view size
   */
  void SetOrthographicSize(float size);

  /**
   * @brief Gets the orthographic size.
   *
   * @SINCE_3_0.4
   * @return The current orthographic view size
   */
  float GetOrthographicSize() const;

  /**
   * @brief Sets the camera's aspect ratio.
   *
   * @SINCE_3_0.4
   * @param[in] ratio The aspect ratio (width divided by height)
   */
  void SetAspectRatio(float ratio);

  /**
   * @brief Gets the camera's aspect ratio.
   *
   * @SINCE_3_0.4
   * @return The current aspect ratio
   */
  float GetAspectRatio() const;

  /**
   * @brief Sets the distance to the near clipping plane.
   *
   * @SINCE_3_0.4
   * @param[in] distance The near clipping plane distance
   */
  void SetNearClippingPlane(float distance);

  /**
   * @brief Gets the distance to the near clipping plane.
   *
   * @SINCE_3_0.4
   * @return The near clipping plane distance
   */
  float GetNearClippingPlane() const;

  /**
   * @brief Sets the distance to the far clipping plane.
   *
   * @SINCE_3_0.4
   * @param[in] distance The far clipping plane distance
   */
  void SetFarClippingPlane(float distance);

  /**
   * @brief Gets the distance to the far clipping plane.
   *
   * @SINCE_3_0.4
   * @return The far clipping plane distance
   */
  float GetFarClippingPlane() const;

public: // Target & Orientation
  /**
   * @brief Sets the world-space target position for the camera to look at.
   *
   * Switches the camera to look-at-target mode and orients it toward @p position.
   *
   * @SINCE_3_0.4
   * @param[in] position The target position in 3D space
   * @see UseOrientation()
   */
  void SetTargetPosition(const Vector3& position);

  /**
   * @brief Gets the camera's target position.
   *
   * @SINCE_3_0.4
   * @return The target position in 3D space
   */
  Vector3 GetTargetPosition() const;

  /**
   * @brief Switches the camera to free-look mode using its orientation property.
   *
   * @SINCE_3_0.4
   * @see SetTargetPosition()
   */
  void UseOrientation();

public: // Not intended for application developers
  /// @cond internal
  /**
   * @brief Creates a handle using the Internal implementation.
   *
   * @param[in] impl The Camera3D implementation
   */
  explicit DALI_INTERNAL Camera3D(Internal::Camera3D& impl);

  /**
   * @brief Allows the creation of this Camera3D from an Internal::CustomActor pointer.
   *
   * @param[in] impl A pointer to the internal CustomActor
   */
  explicit DALI_INTERNAL Camera3D(Dali::Internal::CustomActor* impl);
  /// @endcond
};
} // namespace DALI_NAMESPACE::Ui::Scene3D
