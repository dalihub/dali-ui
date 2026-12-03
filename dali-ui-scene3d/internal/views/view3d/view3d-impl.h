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

// EXTERNAL INCLUDES
#include <dali/public-api/signals/connection-tracker.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
/**
 * @brief Internal implementation base class for View3D.
 */
class View3D : public CustomActorImpl, public ConnectionTracker
{
public:
  /**
   * @brief Performs second-phase initialization after the CustomActor handle is created.
   */
  void Initialize();

  /**
   * @brief Hook called during Initialize() for derived 3D views to set up internal state.
   */
  virtual void OnInitialize()
  {
  }

  /**
   * @copydoc CustomActorImpl::OnSceneConnection()
   */
  void OnSceneConnection(int32_t depth) override;

  /**
   * @copydoc CustomActorImpl::OnSceneDisconnection()
   */
  void OnSceneDisconnection() override
  {
  }

  /**
   * @copydoc CustomActorImpl::OnChildAdd()
   */
  void OnChildAdd(Actor& child) override;

  /**
   * @copydoc CustomActorImpl::OnChildRemove()
   */
  void OnChildRemove(Actor& child) override
  {
  }

  /**
   * @copydoc CustomActorImpl::OnSizeSet()
   */
  void OnSizeSet(const Vector3& size) override
  {
  }

  /**
   * @copydoc CustomActorImpl::OnSizeAnimation()
   */
  void OnSizeAnimation(Animation& animation, const Vector3& size) override
  {
  }

  /**
   * @copydoc CustomActorImpl::GetOffScreenRenderTasks()
   */
  void GetOffScreenRenderTasks(Dali::Vector<RenderTask>& tasks, bool forward) override
  {
  }

  /**
   * @copydoc Scene3D::View3D::IsResourceReady()
   */
  virtual bool IsResourceReady() const
  {
    return true;
  }

  /**
   * @brief Emits ResourceReadySignal if all resources are ready and listeners are connected.
   */
  void SetResourceReady();

  /**
   * @copydoc Scene3D::View3D::ResourceReadySignal()
   */
  Scene3D::View3D::ResourceReadySignalType& ResourceReadySignal();

protected:
  /**
   * @brief Constructs a new View3D implementation.
   */
  View3D() = default;

  /**
   * @brief Destructor. A reference-counted object may only be deleted via Unreference().
   */
  ~View3D() override = default;

private:
  Scene3D::View3D::ResourceReadySignalType mResourceReadySignal;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
