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
#include <dali/public-api/actors/camera-actor.h>
#include <dali/public-api/object/weak-handle.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/views/view3d/view3d-impl.h>
#include <dali-ui-scene3d/public-api/views/camera3d/camera3d.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
/**
 * @brief Internal implementation class for Camera3D.
 */
class Camera3D : public View3D
{
public:
  /**
   * @brief Creates a new public Camera3D handle with a default 3D DALi CameraActor.
   *
   * @return A public Camera3D handle
   */
  static Scene3D::Camera3D New();

  /**
   * @brief Creates a new public Camera3D handle wrapping the given DALi CameraActor.
   *
   * @param[in] native The underlying DALi CameraActor to wrap
   * @return A public Camera3D handle, or an uninitialized handle if @p native is empty
   */
  static Scene3D::Camera3D New(Dali::CameraActor native);

  /**
   * @copydoc Scene3D::Camera3D::SetProjectionMode()
   */
  void SetProjectionMode(Scene3D::Camera3D::ProjectionMode mode);

  /**
   * @copydoc Scene3D::Camera3D::GetProjectionMode()
   */
  Scene3D::Camera3D::ProjectionMode GetProjectionMode() const;

  /**
   * @copydoc Scene3D::Camera3D::SetFieldOfView()
   */
  void SetFieldOfView(Radian radians);

  /**
   * @copydoc Scene3D::Camera3D::GetFieldOfView()
   */
  Radian GetFieldOfView() const;

  /**
   * @copydoc Scene3D::Camera3D::SetAspectRatio()
   */
  void SetAspectRatio(float ratio);

  /**
   * @copydoc Scene3D::Camera3D::GetAspectRatio()
   */
  float GetAspectRatio() const;

  /**
   * @copydoc Scene3D::Camera3D::SetNearClippingPlane()
   */
  void SetNearClippingPlane(float distance);

  /**
   * @copydoc Scene3D::Camera3D::GetNearClippingPlane()
   */
  float GetNearClippingPlane() const;

  /**
   * @copydoc Scene3D::Camera3D::SetFarClippingPlane()
   */
  void SetFarClippingPlane(float distance);

  /**
   * @copydoc Scene3D::Camera3D::GetFarClippingPlane()
   */
  float GetFarClippingPlane() const;

  /**
   * @copydoc Scene3D::Camera3D::SetTargetPosition()
   */
  void SetTargetPosition(const Vector3& position);

  /**
   * @copydoc Scene3D::Camera3D::GetTargetPosition()
   */
  Vector3 GetTargetPosition() const;

  /**
   * @brief Returns the underlying DALi CameraActor owned by this Camera3D.
   *
   * @return The wrapped Dali::CameraActor handle
   */
  Dali::CameraActor GetNativeCamera() const;

  /**
   * @copydoc Internal::View3D::OnInitialize()
   */
  void OnInitialize() override;

  /**
   * @copydoc Internal::View3D::OnChildAdd()
   */
  void OnChildAdd(Actor& child) override;

  /**
   * @copydoc Internal::View3D::OnSceneConnection()
   */
  void OnSceneConnection(int32_t depth) override;

  /**
   * @copydoc Internal::View3D::OnSceneDisconnection()
   */
  void OnSceneDisconnection() override;

  /**
   * @copydoc CustomActorImpl::OnPropertySet()
   */
  void OnPropertySet(Property::Index index, const Property::Value& value) override;

protected:
  /**
   * @brief Constructs a new Camera3D implementation.
   */
  Camera3D() = default;

  /**
   * @brief Destructor. A reference-counted object may only be deleted via Unreference().
   */
  ~Camera3D() override = default;

private:
  Dali::CameraActor mNative;
  WeakHandle<Actor> mRegisteredScene;
  WeakHandle<Actor> mPreviousScene;
  bool              mWasSelected{false};
};

/**
 * @brief Retrieves the internal Camera3D implementation from a public handle.
 *
 * @param[in] camera The public Camera3D handle
 * @return A reference to the internal Camera3D implementation
 */
inline Camera3D& GetImpl(const Scene3D::Camera3D& camera)
{
  return static_cast<Camera3D&>(const_cast<Scene3D::Camera3D&>(camera).GetImplementation());
}

/**
 * @brief Retrieves the underlying DALi CameraActor from a public Camera3D handle.
 *
 * @param[in] camera The public Camera3D handle
 * @return The underlying Dali::CameraActor, or an uninitialized handle if @p camera is empty
 */
inline Dali::CameraActor GetNativeCamera(const Scene3D::Camera3D& camera)
{
  return camera ? GetImpl(camera).GetNativeCamera() : Dali::CameraActor();
}

/**
 * @brief Retrieves the owning public Camera3D handle for a wrapped DALi CameraActor.
 *
 * @param[in] camera The wrapped DALi CameraActor
 * @return The owning Camera3D handle, or an uninitialized handle if none
 */
inline Scene3D::Camera3D GetPublicCamera(Dali::CameraActor camera)
{
  return camera ? Scene3D::Camera3D::DownCast(camera.GetParent()) : Scene3D::Camera3D();
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
