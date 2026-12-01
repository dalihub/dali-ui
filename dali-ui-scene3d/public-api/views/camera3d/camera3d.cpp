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

#include <dali-ui/dali-ui-scene3d/internal/views/camera3d/camera3d-impl.h>
#include <dali-ui/dali-ui-scene3d/internal/views/scene-view/scene-view-impl.h>
#include <dali/devel-api/actors/camera-actor-devel.h>
#include <dali/devel-api/object/type-registry-helper.h>

namespace Dali::Ui::Scene3D
{
Camera3D::Camera3D()                               = default;
Camera3D::~Camera3D()                              = default;
Camera3D::Camera3D(const Camera3D&)                = default;
Camera3D::Camera3D(Camera3D&&) noexcept            = default;
Camera3D& Camera3D::operator=(const Camera3D&)     = default;
Camera3D& Camera3D::operator=(Camera3D&&) noexcept = default;

Camera3D::Camera3D(Internal::Camera3D& impl)
: View3D(impl)
{
}

Camera3D::Camera3D(Dali::Internal::CustomActor* impl)
: View3D(impl)
{
  VerifyCustomActorPointer<Internal::Camera3D>(impl);
}

Camera3D Camera3D::New()
{
  return Internal::Camera3D::Wrap(CameraActor::New3DCamera());
}

Camera3D Camera3D::DownCast(BaseHandle handle)
{
  return View3D::DownCast<Camera3D, Internal::Camera3D>(handle);
}

void Camera3D::SetProjectionMode(ProjectionMode mode)
{
  Internal::GetNativeCamera(*this).SetProjectionMode(mode == ProjectionMode::PERSPECTIVE ? Dali::Camera::PERSPECTIVE_PROJECTION : Dali::Camera::ORTHOGRAPHIC_PROJECTION);
}

Camera3D::ProjectionMode Camera3D::GetProjectionMode() const
{
  return Internal::GetNativeCamera(*this).GetProjectionMode() == Dali::Camera::PERSPECTIVE_PROJECTION ? ProjectionMode::PERSPECTIVE : ProjectionMode::ORTHOGRAPHIC;
}

void Camera3D::SetFieldOfView(Radian value)
{
  Internal::GetNativeCamera(*this).SetFieldOfView(value);
}

Radian Camera3D::GetFieldOfView() const
{
  return Radian(Internal::GetNativeCamera(*this).GetFieldOfView());
}

void Camera3D::SetOrthographicSize(float value)
{
  Internal::GetNativeCamera(*this).SetProperty(DevelCameraActor::Property::ORTHOGRAPHIC_SIZE, value);
}

float Camera3D::GetOrthographicSize() const
{
  return Internal::GetNativeCamera(*this).GetProperty<float>(DevelCameraActor::Property::ORTHOGRAPHIC_SIZE);
}

void Camera3D::SetAspectRatio(float value)
{
  Internal::GetNativeCamera(*this).SetAspectRatio(value);
}

float Camera3D::GetAspectRatio() const
{
  return Internal::GetNativeCamera(*this).GetAspectRatio();
}

void Camera3D::SetNearClippingPlane(float value)
{
  Internal::GetNativeCamera(*this).SetNearClippingPlane(value);
}

float Camera3D::GetNearClippingPlane() const
{
  return Internal::GetNativeCamera(*this).GetNearClippingPlane();
}

void Camera3D::SetFarClippingPlane(float value)
{
  Internal::GetNativeCamera(*this).SetFarClippingPlane(value);
}

float Camera3D::GetFarClippingPlane() const
{
  return Internal::GetNativeCamera(*this).GetFarClippingPlane();
}

void Camera3D::SetTargetPosition(const Vector3& value)
{
  auto camera = Internal::GetNativeCamera(*this);
  camera.SetType(Dali::Camera::LOOK_AT_TARGET);
  camera.SetTargetPosition(value);
}

Vector3 Camera3D::GetTargetPosition() const
{
  return Internal::GetNativeCamera(*this).GetTargetPosition();
}

void Camera3D::UseOrientation()
{
  Internal::GetNativeCamera(*this).SetType(Dali::Camera::FREE_LOOK);
}

namespace Internal
{
Scene3D::Camera3D Camera3D::Wrap(CameraActor native)
{
  if(!native)
  {
    return {};
  }
  auto impl    = new Internal::Camera3D();
  impl->native = native;
  Scene3D::Camera3D handle(*impl);
  handle.SetPosition(native.GetProperty<Vector3>(Actor::Property::POSITION));
  handle.SetOrientation(native.GetProperty<Quaternion>(Actor::Property::ORIENTATION));
  handle.SetName(native.GetName());
  impl->Initialize();
  return handle;
}

void Camera3D::OnInitialize()
{
  native.SetPosition(Vector3::ZERO);
  native.SetOrientation(Quaternion());
  native.SetParentOrigin(ParentOrigin::CENTER);
  native.SetPivot(Pivot::CENTER);
  Self().SetParentOrigin(ParentOrigin::CENTER);
  Self().SetPivot(Pivot::CENTER);
  Self().Add(native);
}

void Camera3D::OnSceneConnection(int32_t depth)
{
  View3D::OnSceneConnection(depth);
  auto ancestor = Self().GetParent();
  while(ancestor)
  {
    auto scene = Scene3D::SceneView::DownCast(ancestor);
    if(scene)
    {
      registeredScene = scene;
      Scene3D::GetImpl(scene).AddCamera(native);
      if(wasSelected && previousScene.GetHandle() == scene)
      {
        scene.SelectCamera(native.GetName());
      }
      wasSelected = false;
      previousScene.Reset();
      break;
    }
    ancestor = ancestor.GetParent();
  }
}

void Camera3D::OnSceneDisconnection()
{
  auto scene    = Scene3D::SceneView::DownCast(registeredScene.GetHandle());
  previousScene = registeredScene;
  wasSelected   = scene && Scene3D::GetImpl(scene).GetSelectedCamera() == native;
  registeredScene.Reset();
  if(scene)
  {
    Scene3D::GetImpl(scene).RemoveCamera(native);
  }
}

void Camera3D::OnPropertySet(Property::Index index, const Property::Value& value)
{
  if(index == Actor::Property::NAME && native)
  {
    native.SetName(value.Get<Dali::String>());
  }
}
} //namespace Internal
} //namespace Dali::Ui::Scene3D

namespace Dali::Ui::Scene3D::Internal
{
namespace
{
BaseHandle CreateCamera3D()
{
  return Scene3D::Camera3D::New();
}

DALI_TYPE_REGISTRATION_BEGIN(Scene3D::Camera3D, Scene3D::View3D, CreateCamera3D);
DALI_TYPE_REGISTRATION_END()
} //namespace
} //namespace Dali::Ui::Scene3D::Internal
