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
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/views/camera3d/camera3d-impl.h>
#include <dali-ui-scene3d/internal/views/scene-view/scene-view-impl.h>

namespace DALI_NAMESPACE::Ui
{
namespace Scene3D
{
SceneView::SceneView()
{
}

SceneView::SceneView(const SceneView& sceneView) = default;

SceneView::SceneView(SceneView&& rhs) noexcept = default;

SceneView& SceneView::operator=(const SceneView& sceneView) = default;

SceneView& SceneView::operator=(SceneView&& rhs) noexcept = default;

SceneView::~SceneView()
{
}

SceneView SceneView::New()
{
  return Internal::SceneView::New();
}

SceneView SceneView::DownCast(BaseHandle handle)
{
  return View::DownCast<SceneView, Internal::SceneView>(handle);
}

SceneView::SceneView(Internal::SceneView& implementation)
: View(implementation)
{
}

SceneView::SceneView(Dali::Internal::CustomActor* internal)
: View(internal)
{
  VerifyCustomActorPointer<Internal::SceneView>(internal);
}

void SceneView::AddView3D(Scene3D::View3D view3d)
{
  GetImpl(*this).AddView3D(view3d);
}

void SceneView::RemoveView3D(Scene3D::View3D view3d)
{
  GetImpl(*this).RemoveView3D(view3d);
}

void SceneView::SetImageBasedLightSource(const Dali::String& diffuseUrl, const Dali::String& specularUrl)
{
  GetImpl(*this).SetImageBasedLightSource(diffuseUrl, specularUrl);
}

void SceneView::SetImageBasedLightIntensity(float intensity)
{
  GetImpl(*this).SetImageBasedLightIntensity(intensity);
}

float SceneView::GetImageBasedLightIntensity() const
{
  return GetImpl(*this).GetImageBasedLightIntensity();
}

void SceneView::SetSkybox(const Dali::String& skyboxUrl)
{
  GetImpl(*this).SetSkybox(skyboxUrl);
}

void SceneView::SetSkyboxEnvironmentMapType(Scene3D::EnvironmentMapType skyboxEnvironmentMapType)
{
  GetImpl(*this).SetSkyboxEnvironmentMapType(skyboxEnvironmentMapType);
}

Scene3D::EnvironmentMapType SceneView::GetSkyboxEnvironmentMapType() const
{
  return GetImpl(*this).GetSkyboxEnvironmentMapType();
}

void SceneView::SetSkyboxIntensity(float intensity)
{
  GetImpl(*this).SetSkyboxIntensity(intensity);
}

float SceneView::GetSkyboxIntensity() const
{
  return GetImpl(*this).GetSkyboxIntensity();
}

void SceneView::SetSkyboxOrientation(const Dali::Quaternion& orientation)
{
  GetImpl(*this).SetSkyboxOrientation(orientation);
}

Dali::Quaternion SceneView::GetSkyboxOrientation() const
{
  return GetImpl(*this).GetSkyboxOrientation();
}

bool SceneView::SetCamera(Scene3D::Camera3D camera)
{
  return GetImpl(*this).SetCamera(camera);
}

Scene3D::Camera3D SceneView::GetCamera() const
{
  return Internal::GetPublicCamera(GetImpl(*this).GetCamera());
}

void SceneView::StartCameraTransition(Scene3D::Camera3D camera, float durationSeconds, Dali::AlphaFunction alphaFunction)
{
  GetImpl(*this).StartCameraTransition(camera, durationSeconds, alphaFunction);
}

} // namespace Scene3D

} //namespace DALI_NAMESPACE::Ui
