#ifndef DALI_UI_SCENE3D_SCENE_VIEW_H
#define DALI_UI_SCENE3D_SCENE_VIEW_H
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
#include <dali-ui-foundation/public-api/views/view.h>
#include <dali-ui/dali-scene3d/public-api/views/camera3d/camera3d.h>
#include <dali/public-api/animation/alpha-function.h>

namespace Dali::Ui::Scene3D
{
namespace Internal
{
class SceneView;
}
/**
 * A View that renders its children in a separate 3D scene.
 * Requested dimensions follow the UI layout system. Scene children use centered
 * 3D coordinates. Camera3D wraps a DALi Core CameraActor.
 */
class DALI_UI_SCENE3D_API SceneView : public Dali::Ui::View
{
public:
  static SceneView New();
  SceneView();
  ~SceneView();
  SceneView(const SceneView& sceneView);
  SceneView(SceneView&& rhs) noexcept;
  SceneView&        operator=(const SceneView& sceneView);
  SceneView&        operator=(SceneView&& rhs) noexcept;
  static SceneView  DownCast(BaseHandle handle);
  void              AddCamera(Scene3D::Camera3D camera);
  void              RemoveCamera(Scene3D::Camera3D camera);
  uint32_t          GetCameraCount() const;
  Scene3D::Camera3D GetSelectedCamera() const;
  Scene3D::Camera3D GetCamera(uint32_t index) const;
  Scene3D::Camera3D GetCamera(const Dali::String& name) const;
  void              SelectCamera(uint32_t index);
  void              SelectCamera(const Dali::String& name);
  void              StartCameraTransition(uint32_t index, float durationSeconds, Dali::AlphaFunction alphaFunction = AlphaFunction::DEFAULT);
  void              StartCameraTransition(Dali::String name, float durationSeconds, Dali::AlphaFunction alphaFunction = AlphaFunction::DEFAULT);
  DALI_INTERNAL     SceneView(Internal::SceneView& implementation);
  DALI_INTERNAL     SceneView(Dali::Internal::CustomActor* internal);
};
} //namespace Dali::Ui::Scene3D

#endif // DALI_UI_SCENE3D_SCENE_VIEW_H
