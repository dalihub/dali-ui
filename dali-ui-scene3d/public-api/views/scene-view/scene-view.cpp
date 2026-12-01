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
#include <dali-ui/dali-ui-scene3d/public-api/views/scene-view/scene-view.h>

// EXTERNAL INCLUDES
#include <dali/integration-api/string-utils.h>

// INTERNAL INCLUDES
#include <dali-ui/dali-ui-scene3d/internal/views/camera3d/camera3d-impl.h>
#include <dali-ui/dali-ui-scene3d/internal/views/scene-view/scene-view-impl.h>

using Dali::Integration::ToStdString;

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

void SceneView::AddCamera(Scene3D::Camera3D camera)
{
  DALI_ASSERT_ALWAYS(camera);
  auto ancestor = camera.GetParent();
  while(ancestor && ancestor != *this)
  {
    ancestor = ancestor.GetParent();
  }
  if(!ancestor)
  {
    Actor::Add(camera);
  }
  GetImpl(*this).AddCamera(Internal::GetNativeCamera(camera));
}

void SceneView::RemoveCamera(Scene3D::Camera3D camera)
{
  auto native = Internal::GetNativeCamera(camera);
  if(!native || native == GetImpl(*this).GetCamera(0u))
  {
    return;
  }
  bool registered = false;
  for(uint32_t i = 0; i < GetCameraCount(); ++i)
  {
    if(GetImpl(*this).GetCamera(i) == native)
    {
      registered = true;
      break;
    }
  }
  if(!registered)
  {
    return;
  }
  GetImpl(*this).RemoveCamera(Internal::GetNativeCamera(camera));
  if(camera)
  {
    camera.Unparent();
  }
}

uint32_t SceneView::GetCameraCount() const
{
  return GetImpl(*this).GetCameraCount();
}

Scene3D::Camera3D SceneView::GetSelectedCamera() const
{
  return Internal::GetPublicCamera(GetImpl(*this).GetSelectedCamera());
}

Scene3D::Camera3D SceneView::GetCamera(uint32_t index) const
{
  return Internal::GetPublicCamera(GetImpl(*this).GetCamera(index));
}

Scene3D::Camera3D SceneView::GetCamera(const Dali::String& name) const
{
  return Internal::GetPublicCamera(GetImpl(*this).GetCamera(ToStdString(name)));
}

void SceneView::SelectCamera(uint32_t index)
{
  GetImpl(*this).SelectCamera(index);
}

void SceneView::SelectCamera(const Dali::String& name)
{
  GetImpl(*this).SelectCamera(ToStdString(name));
}

void SceneView::StartCameraTransition(uint32_t index, float durationSeconds, Dali::AlphaFunction alphaFunction)
{
  GetImpl(*this).StartCameraTransition(index, durationSeconds, alphaFunction);
}

void SceneView::StartCameraTransition(Dali::String name, float durationSeconds, Dali::AlphaFunction alphaFunction)
{
  GetImpl(*this).StartCameraTransition(ToStdString(name), durationSeconds, alphaFunction);
}

} // namespace Scene3D

} //namespace DALI_NAMESPACE::Ui
