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

#include <dali-ui/dali-ui-scene3d/public-api/dali-ui-scene3d-common.h>
#include <dali/public-api/actors/custom-actor-impl.h>
#include <dali/public-api/actors/custom-actor.h>
#include <dali/public-api/signals/dali-signal.h>

namespace Dali::Ui::Scene3D
{
namespace Internal
{
class View3D;
}

/** Base for 3D objects. Detached trees are allowed; displayed trees require a SceneView ancestor.
 * Coordinates and size are 3D values and do not participate in Ui::View layout.
 * Actor upcasts cannot be prohibited; the SceneView requirement is checked on scene connection.
 */
class DALI_UI_SCENE3D_API View3D : public Dali::CustomActor
{
public:
  using ResourceReadySignalType                                         = Signal<void(View3D)>;
  static constexpr Dali::Property::Index SCENE_ACTOR_PROPERTY_END_INDEX = Dali::PROPERTY_REGISTRATION_START_INDEX + 1000;
  View3D();
  ~View3D();
  View3D(const View3D&);
  View3D(View3D&&) noexcept;
  View3D&                  operator=(const View3D&);
  View3D&                  operator=(View3D&&) noexcept;
  static View3D            DownCast(BaseHandle handle);
  void                     Add(View3D child);
  void                     Remove(View3D child);
  bool                     IsResourceReady() const;
  ResourceReadySignalType& ResourceReadySignal();
  DALI_INTERNAL            View3D(Internal::View3D& implementation);
  DALI_INTERNAL            View3D(Dali::Internal::CustomActor* internal);

  template<typename T, typename I>
  DALI_INTERNAL static T DownCast(BaseHandle handle)
  {
    auto custom = CustomActor::DownCast(handle);
    if(custom && dynamic_cast<I*>(&custom.GetImplementation()))
    {
      return T(custom.GetImplementation().GetOwner());
    }
    return T();
  }

  template<typename I>
  DALI_INTERNAL void VerifyCustomActorPointer(Dali::Internal::CustomActor* internal)
  {
    DALI_ASSERT_ALWAYS(!internal || dynamic_cast<I*>(&CustomActor(internal).GetImplementation()));
  }
};
} //namespace Dali::Ui::Scene3D
