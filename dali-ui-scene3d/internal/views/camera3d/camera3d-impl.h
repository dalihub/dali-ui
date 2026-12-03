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

#include <dali-ui-scene3d/internal/views/view3d/view3d-impl.h>
#include <dali-ui-scene3d/public-api/views/camera3d/camera3d.h>
#include <dali/public-api/actors/camera-actor.h>
#include <dali/public-api/object/weak-handle.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
class Camera3D : public View3D
{
public:
  static Scene3D::Camera3D Wrap(Dali::CameraActor native);

  void                              SetProjectionMode(Scene3D::Camera3D::ProjectionMode mode);
  Scene3D::Camera3D::ProjectionMode GetProjectionMode() const;
  void                              SetFieldOfView(Radian radians);
  Radian                            GetFieldOfView() const;
  void                              SetOrthographicSize(float size);
  float                             GetOrthographicSize() const;
  void                              SetAspectRatio(float ratio);
  float                             GetAspectRatio() const;
  void                              SetNearClippingPlane(float distance);
  float                             GetNearClippingPlane() const;
  void                              SetFarClippingPlane(float distance);
  float                             GetFarClippingPlane() const;
  void                              SetTargetPosition(const Vector3& position);
  Vector3                           GetTargetPosition() const;
  void                              UseOrientation();

  Dali::CameraActor GetNativeCamera() const;

  void OnInitialize() override;
  void OnChildAdd(Actor& child) override;
  void OnSceneConnection(int32_t depth) override;
  void OnSceneDisconnection() override;
  void OnPropertySet(Property::Index index, const Property::Value& value) override;

protected:
  Camera3D()           = default;
  ~Camera3D() override = default;

private:
  Dali::CameraActor mNative;
  WeakHandle<Actor> mRegisteredScene;
  WeakHandle<Actor> mPreviousScene;
  bool              mWasSelected{false};
};

inline Camera3D& GetImpl(const Scene3D::Camera3D& camera)
{
  return static_cast<Camera3D&>(const_cast<Scene3D::Camera3D&>(camera).GetImplementation());
}

inline Dali::CameraActor GetNativeCamera(const Scene3D::Camera3D& camera)
{
  return camera ? GetImpl(camera).GetNativeCamera() : Dali::CameraActor();
}

inline Scene3D::Camera3D GetPublicCamera(Dali::CameraActor camera)
{
  return camera ? Scene3D::Camera3D::DownCast(camera.GetParent()) : Scene3D::Camera3D();
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
