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

#include <dali-ui-scene3d/internal/views/camera3d/camera3d-impl.h>
#include <dali-ui-scene3d/internal/views/scene-view/scene-view-impl.h>
#include <dali/devel-api/actors/camera-actor-devel.h>
#include <dali/devel-api/object/type-registry-helper.h>

namespace DALI_NAMESPACE::Ui::Scene3D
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
  Internal::GetImpl(*this).SetProjectionMode(mode);
}

Camera3D::ProjectionMode Camera3D::GetProjectionMode() const
{
  return Internal::GetImpl(*this).GetProjectionMode();
}

void Camera3D::SetFieldOfView(Radian radians)
{
  Internal::GetImpl(*this).SetFieldOfView(radians);
}

Radian Camera3D::GetFieldOfView() const
{
  return Internal::GetImpl(*this).GetFieldOfView();
}

void Camera3D::SetOrthographicSize(float size)
{
  Internal::GetImpl(*this).SetOrthographicSize(size);
}

float Camera3D::GetOrthographicSize() const
{
  return Internal::GetImpl(*this).GetOrthographicSize();
}

void Camera3D::SetAspectRatio(float ratio)
{
  Internal::GetImpl(*this).SetAspectRatio(ratio);
}

float Camera3D::GetAspectRatio() const
{
  return Internal::GetImpl(*this).GetAspectRatio();
}

void Camera3D::SetNearClippingPlane(float distance)
{
  Internal::GetImpl(*this).SetNearClippingPlane(distance);
}

float Camera3D::GetNearClippingPlane() const
{
  return Internal::GetImpl(*this).GetNearClippingPlane();
}

void Camera3D::SetFarClippingPlane(float distance)
{
  Internal::GetImpl(*this).SetFarClippingPlane(distance);
}

float Camera3D::GetFarClippingPlane() const
{
  return Internal::GetImpl(*this).GetFarClippingPlane();
}

void Camera3D::SetTargetPosition(const Vector3& position)
{
  Internal::GetImpl(*this).SetTargetPosition(position);
}

Vector3 Camera3D::GetTargetPosition() const
{
  return Internal::GetImpl(*this).GetTargetPosition();
}

void Camera3D::UseOrientation()
{
  Internal::GetImpl(*this).UseOrientation();
}

namespace Internal
{
Scene3D::Camera3D Camera3D::Wrap(CameraActor native)
{
  if(!native)
  {
    return {};
  }
  Dali::IntrusivePtr<Internal::Camera3D> impl(new Internal::Camera3D());
  impl->mNative = native;
  Scene3D::Camera3D handle(*impl);
  handle.SetPosition(native.GetProperty<Vector3>(Actor::Property::POSITION));
  handle.SetOrientation(native.GetProperty<Quaternion>(Actor::Property::ORIENTATION));
  handle.SetName(native.GetName());
  impl->Initialize();
  return handle;
}

void Camera3D::SetProjectionMode(Scene3D::Camera3D::ProjectionMode mode)
{
  mNative.SetProjectionMode(mode == Scene3D::Camera3D::ProjectionMode::PERSPECTIVE ? Dali::Camera::PERSPECTIVE_PROJECTION : Dali::Camera::ORTHOGRAPHIC_PROJECTION);
}

Scene3D::Camera3D::ProjectionMode Camera3D::GetProjectionMode() const
{
  return mNative.GetProjectionMode() == Dali::Camera::PERSPECTIVE_PROJECTION ? Scene3D::Camera3D::ProjectionMode::PERSPECTIVE : Scene3D::Camera3D::ProjectionMode::ORTHOGRAPHIC;
}

void Camera3D::SetFieldOfView(Radian radians)
{
  mNative.SetFieldOfView(radians);
}

Radian Camera3D::GetFieldOfView() const
{
  Dali::CameraActor camera = mNative;
  return Radian(camera.GetFieldOfView());
}

void Camera3D::SetOrthographicSize(float size)
{
  mNative.SetProperty(DevelCameraActor::Property::ORTHOGRAPHIC_SIZE, size);
}

float Camera3D::GetOrthographicSize() const
{
  return mNative.GetProperty<float>(DevelCameraActor::Property::ORTHOGRAPHIC_SIZE);
}

void Camera3D::SetAspectRatio(float ratio)
{
  mNative.SetAspectRatio(ratio);
}

float Camera3D::GetAspectRatio() const
{
  Dali::CameraActor camera = mNative;
  return camera.GetAspectRatio();
}

void Camera3D::SetNearClippingPlane(float distance)
{
  mNative.SetNearClippingPlane(distance);
}

float Camera3D::GetNearClippingPlane() const
{
  Dali::CameraActor camera = mNative;
  return camera.GetNearClippingPlane();
}

void Camera3D::SetFarClippingPlane(float distance)
{
  mNative.SetFarClippingPlane(distance);
}

float Camera3D::GetFarClippingPlane() const
{
  Dali::CameraActor camera = mNative;
  return camera.GetFarClippingPlane();
}

void Camera3D::SetTargetPosition(const Vector3& position)
{
  mNative.SetType(Dali::Camera::LOOK_AT_TARGET);
  mNative.SetTargetPosition(position);
}

Vector3 Camera3D::GetTargetPosition() const
{
  return mNative.GetTargetPosition();
}

void Camera3D::UseOrientation()
{
  mNative.SetType(Dali::Camera::FREE_LOOK);
}

Dali::CameraActor Camera3D::GetNativeCamera() const
{
  return mNative;
}

void Camera3D::OnInitialize()
{
  View3D::OnInitialize();
  mNative.SetPosition(Vector3::ZERO);
  mNative.SetOrientation(Quaternion());
  mNative.SetParentOrigin(ParentOrigin::CENTER);
  mNative.SetPivot(Pivot::CENTER);
  Self().SetParentOrigin(ParentOrigin::CENTER);
  Self().SetPivot(Pivot::CENTER);
  Self().Add(mNative);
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
      mRegisteredScene = scene;
      Scene3D::GetImpl(scene).AddCamera(mNative);
      if(mWasSelected && mPreviousScene.GetHandle() == scene)
      {
        scene.SelectCamera(mNative.GetName());
      }
      mWasSelected = false;
      mPreviousScene.Reset();
      break;
    }
    ancestor = ancestor.GetParent();
  }
}

void Camera3D::OnSceneDisconnection()
{
  auto scene     = Scene3D::SceneView::DownCast(mRegisteredScene.GetHandle());
  mPreviousScene = mRegisteredScene;
  mWasSelected   = scene && Scene3D::GetImpl(scene).GetSelectedCamera() == mNative;
  mRegisteredScene.Reset();
  if(scene)
  {
    Scene3D::GetImpl(scene).RemoveCamera(mNative);
  }
  View3D::OnSceneDisconnection();
}

void Camera3D::OnPropertySet(Property::Index index, const Property::Value& value)
{
  if(index == Actor::Property::NAME && mNative)
  {
    mNative.SetName(value.Get<Dali::String>());
  }
}
} // namespace Internal
} // namespace DALI_NAMESPACE::Ui::Scene3D

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
BaseHandle CreateCamera3D()
{
  return Scene3D::Camera3D::New();
}

DALI_TYPE_REGISTRATION_BEGIN(Scene3D::Camera3D, Scene3D::View3D, CreateCamera3D);
DALI_TYPE_REGISTRATION_END()
} // namespace
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
