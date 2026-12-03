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

#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>
#include <dali/public-api/signals/connection-tracker.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
class View3D : public CustomActorImpl, public ConnectionTracker
{
public:
  void Initialize();

  virtual void OnInitialize()
  {
  }

  void OnSceneConnection(int32_t depth) override;

  void OnSceneDisconnection() override
  {
  }

  void OnChildAdd(Actor& child) override
  {
  }

  void OnChildRemove(Actor& child) override
  {
  }

  void OnSizeSet(const Vector3& size) override
  {
  }

  void OnSizeAnimation(Animation& animation, const Vector3& size) override
  {
  }

  void GetOffScreenRenderTasks(Dali::Vector<RenderTask>& tasks, bool forward) override
  {
  }

  virtual bool IsResourceReady() const
  {
    return true;
  }

  void SetResourceReady();

  Scene3D::View3D::ResourceReadySignalType& ResourceReadySignal();

protected:
  View3D()           = default;
  ~View3D() override = default;

private:
  Scene3D::View3D::ResourceReadySignalType mResourceReadySignal;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
