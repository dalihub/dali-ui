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
#include <dali-ui-scene3d/public-api/views/camera3d/camera3d.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/views/camera3d/camera3d-impl.h>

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
} // namespace DALI_NAMESPACE::Ui::Scene3D
