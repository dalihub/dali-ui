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

#include <dali-ui-scene3d/internal/views/view3d/view3d-impl.h>
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/devel-api/object/type-registry-helper.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
namespace
{
Internal::View3D& Impl(const View3D& actor)
{
  return static_cast<Internal::View3D&>(const_cast<View3D&>(actor).GetImplementation());
}
} //namespace

View3D::View3D()                             = default;
View3D::~View3D()                            = default;
View3D::View3D(const View3D&)                = default;
View3D::View3D(View3D&&) noexcept            = default;
View3D& View3D::operator=(const View3D&)     = default;
View3D& View3D::operator=(View3D&&) noexcept = default;

View3D::View3D(Internal::View3D& impl)
: CustomActor(impl)
{
}

View3D::View3D(Dali::Internal::CustomActor* impl)
: CustomActor(impl)
{
}

View3D View3D::DownCast(BaseHandle handle)
{
  return DownCast<View3D, Internal::View3D>(handle);
}

void View3D::Add(View3D child)
{
  Actor::Add(child);
}

void View3D::Remove(View3D child)
{
  Actor::Remove(child);
}

bool View3D::IsResourceReady() const
{
  return Impl(*this).IsResourceReady();
}

View3D::ResourceReadySignalType& View3D::ResourceReadySignal()
{
  return Impl(*this).ResourceReadySignal();
}

namespace Internal
{
void View3D::Initialize()
{
  DevelActor::SetRelayoutEnabled(Self(), false);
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

void View3D::SetResourceReady()
{
  if(IsResourceReady() && !mResourceReadySignal.Empty())
  {
    Scene3D::View3D handle(GetOwner());
    mResourceReadySignal.Emit(handle);
  }
}

Scene3D::View3D::ResourceReadySignalType& View3D::ResourceReadySignal()
{
  return mResourceReadySignal;
}
} // namespace Internal
} // namespace DALI_NAMESPACE::Ui::Scene3D

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
BaseHandle CreateView3D()
{
  return {};
}

DALI_TYPE_REGISTRATION_BEGIN(Scene3D::View3D, Dali::CustomActor, CreateView3D);
DALI_TYPE_REGISTRATION_END()
} // namespace
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
