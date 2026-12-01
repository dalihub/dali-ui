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

#include <dali-ui/dali-ui-scene3d/public-api/views/view3d/view3d.h>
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
