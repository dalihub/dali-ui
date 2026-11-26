// Copyright (c) 2026 Samsung Electronics Co., Ltd.
// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <dali-ui/dali-scene3d/public-api/views/view3d/view3d.h>
#include <dali/public-api/math/radian.h>

namespace Dali::Ui::Scene3D
{
namespace Internal
{
class Camera3D;
}

/** Public Scene3D camera. Position/orientation belong to this View3D.
 * Lens settings are delegated to a private rendering camera. Field of view is in radians.
 */
class DALI_UI_SCENE3D_API Camera3D : public View3D
{
public:
  enum class ProjectionMode
  {
    PERSPECTIVE,
    ORTHOGRAPHIC
  };
  static Camera3D New();
  Camera3D();
  ~Camera3D();
  Camera3D(const Camera3D&);
  Camera3D(Camera3D&&) noexcept;
  Camera3D&       operator=(const Camera3D&);
  Camera3D&       operator=(Camera3D&&) noexcept;
  static Camera3D DownCast(BaseHandle handle);
  void            SetProjectionMode(ProjectionMode mode);
  ProjectionMode  GetProjectionMode() const;
  void            SetFieldOfView(Radian radians);
  Radian          GetFieldOfView() const;
  void            SetOrthographicSize(float size);
  float           GetOrthographicSize() const;
  void            SetAspectRatio(float ratio);
  float           GetAspectRatio() const;
  void            SetNearClippingPlane(float distance);
  float           GetNearClippingPlane() const;
  void            SetFarClippingPlane(float distance);
  float           GetFarClippingPlane() const;
  void            SetTargetPosition(const Vector3& position);
  Vector3         GetTargetPosition() const;
  void            UseOrientation();
  DALI_INTERNAL   Camera3D(Internal::Camera3D& impl);
  DALI_INTERNAL   Camera3D(Dali::Internal::CustomActor* impl);
};
} //namespace Dali::Ui::Scene3D
