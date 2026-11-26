// Copyright (c) 2026 Samsung Electronics Co., Ltd.
// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <dali-ui/dali-scene3d/public-api/views/view3d/view3d.h>
#include <dali/public-api/signals/connection-tracker.h>

namespace Dali::Ui::Scene3D::Internal
{
class DALI_UI_SCENE3D_API View3D : public CustomActorImpl, public ConnectionTracker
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

  void                                     SetResourceReady();
  Scene3D::View3D::ResourceReadySignalType readySignal;

protected:
  ~View3D() override = default;
};
} //namespace Dali::Ui::Scene3D::Internal
