// Copyright (c) 2026 Samsung Electronics Co., Ltd.
// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <dali-ui/dali-scene3d/internal/views/view3d/view3d-impl.h>
#include <dali-ui/dali-scene3d/public-api/views/camera3d/camera3d.h>
#include <dali/public-api/actors/camera-actor.h>
#include <dali/public-api/object/weak-handle.h>

namespace Dali::Ui::Scene3D::Internal
{
class Camera3D : public View3D
{
public:
  static Scene3D::Camera3D Wrap(Dali::CameraActor native);
  void                     OnInitialize() override;
  void                     OnSceneConnection(int32_t depth) override;
  void                     OnSceneDisconnection() override;
  void                     OnPropertySet(Property::Index index, const Property::Value& value) override;
  Dali::CameraActor        native;
  WeakHandle<Actor>        registeredScene;
  WeakHandle<Actor>        previousScene;
  bool                     wasSelected{false};
};

inline Camera3D& GetImpl(const Scene3D::Camera3D& camera)
{
  return static_cast<Camera3D&>(const_cast<Scene3D::Camera3D&>(camera).GetImplementation());
}

inline Dali::CameraActor GetNativeCamera(const Scene3D::Camera3D& camera)
{
  return camera ? GetImpl(camera).native : Dali::CameraActor();
}

inline Scene3D::Camera3D GetPublicCamera(Dali::CameraActor camera)
{
  return camera ? Scene3D::Camera3D::DownCast(camera.GetParent()) : Scene3D::Camera3D();
}
} //namespace Dali::Ui::Scene3D::Internal
