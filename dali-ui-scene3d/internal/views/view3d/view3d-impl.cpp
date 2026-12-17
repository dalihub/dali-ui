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
#include <dali-ui-scene3d/internal/views/view3d/view3d-impl.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/devel-api/object/type-registry-helper.h>
#include <dali/public-api/common/intrusive-ptr.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
BaseHandle CreateView3D()
{
  return Scene3D::View3D::New();
}

DALI_TYPE_REGISTRATION_BEGIN(Scene3D::View3D, Dali::CustomActor, CreateView3D);
DALI_TYPE_REGISTRATION_END()
} // namespace

Scene3D::View3D View3D::New()
{
  Dali::IntrusivePtr<View3D> impl(new View3D());
  Scene3D::View3D            handle(*impl);
  impl->Initialize();
  return handle;
}

void View3D::Initialize()
{
  Actor self = Self();
  DevelActor::SetRelayoutEnabled(self, false);
  self.SetParentOrigin(ParentOrigin::CENTER);
  self.SetPivot(Pivot::CENTER);
  OnInitialize();
}

void View3D::OnSceneConnection(int32_t)
{
  auto ancestor = Self().GetParent();
  while(ancestor && !Scene3D::SceneView::DownCast(ancestor))
  {
    ancestor = ancestor.GetParent();
  }
  DALI_ASSERT_ALWAYS(ancestor && "View3D must be displayed inside SceneView");
}

void View3D::OnChildAdd(Actor& child)
{
  DALI_ASSERT_ALWAYS(Scene3D::View3D::DownCast(child) && "View3D can only have View3D children");
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
