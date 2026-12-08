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

#include <dali-ui-foundation/public-api/image-loader/image-url.h>
#include <dali-ui-scene3d/internal/views/scene-view/scene-view-impl.h>
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/devel-api/adaptor-framework/image-loading-devel.h>
#include <dali/devel-api/adaptor-framework/window-devel.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/actors/camera-actor.h>
#include <dali/public-api/math/vector2.h>

#include <cstdint>

namespace Dali::DevelWindow
{
// UiTestApplication uses a stub window with no native display rotation.
int GetPhysicalOrientation(Window)
{
  return 0;
}
} // namespace Dali::DevelWindow

namespace Test
{
void EmitGlobalTimerSignal();
} // namespace Test

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_scene_view_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_scene_view_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
struct CaptureResultData
{
  int       count{0};
  int32_t   lastId{-1};
  bool      hasValidUrl{false};
  SceneView lastView;
};
} // namespace

int UtcDaliSceneViewInternalCaptureAndSignalsP(void)
{
  UiTestApplication application;
  Window            window    = application.GetWindow();
  SceneView         sceneView = SceneView::New();
  auto&             impl      = Dali::Ui::Scene3D::GetImpl(sceneView);

  DALI_TEST_CHECK(!impl.GetRenderTask());
  DALI_TEST_CHECK(impl.CameraTransitionFinishedSignal().Empty());

  CaptureResultData result;
  impl.CaptureFinishedSignal().Connect(&application, [&result](SceneView view, int32_t captureId, Dali::Ui::ImageUrl url)
  {
    ++result.count;
    result.lastView    = view;
    result.lastId      = captureId;
    result.hasValidUrl = static_cast<bool>(url) && (url.GetUrl().Size() > 0u);
  });

  // Failed captures: unconnected SceneView, non-positive size, and oversized texture dimensions.
  CameraActor   captureCamera = CameraActor::New3DCamera();
  const float   maxPlusOne    = static_cast<float>(Dali::GetMaxTextureSize()) + 10.0f;
  const int32_t failId0       = impl.Capture(captureCamera, Vector2(0.0f, 0.0f));
  const int32_t failId1       = impl.Capture(captureCamera, Vector2(maxPlusOne, maxPlusOne));
  DALI_TEST_EQUALS(failId0, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(failId1, 1, TEST_LOCATION);

  application.RunIdles();
  DALI_TEST_EQUALS(result.count, 2, TEST_LOCATION);
  DALI_TEST_EQUALS(result.lastId, failId1, TEST_LOCATION);
  DALI_TEST_CHECK(!result.hasValidUrl);
  DALI_TEST_CHECK(result.lastView == sceneView);

  // AddIdle failure path and destructor cleanup of pending failed-capture idle callback.
  {
    UiTestApplication::ADD_IDLE_SUCCESS = false;
    SceneView idleFailView              = SceneView::New();
    Dali::Ui::Scene3D::GetImpl(idleFailView).Capture(CameraActor::New3DCamera(), Vector2(0.0f, 0.0f));
    UiTestApplication::ADD_IDLE_SUCCESS = true;
  }
  {
    SceneView pendingIdleView = SceneView::New();
    Dali::Ui::Scene3D::GetImpl(pendingIdleView).Capture(CameraActor::New3DCamera(), Vector2(0.0f, 0.0f));
  }

  // Successful capture completion via RenderTask FinishedSignal.
  window.Add(sceneView);
  DALI_TEST_CHECK(impl.GetRenderTask());
  Actor(sceneView).SetProperty(Actor::Property::SIZE, Vector2(128.0f, 128.0f));
  application.SendNotification();
  application.Render();

  result.count            = 0;
  const int32_t successId = impl.Capture(captureCamera, Vector2(64.0f, 64.0f));
  application.SendNotification();
  application.Render();
  application.SendNotification();
  application.Render();
  application.SendNotification();
  application.Render();
  application.SendNotification();

  DALI_TEST_EQUALS(result.count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(result.lastId, successId, TEST_LOCATION);
  DALI_TEST_CHECK(result.hasValidUrl);

  // Capture timeout path via timer ticks before rendering completes.
  result.count            = 0;
  const int32_t timeoutId = impl.Capture(captureCamera, Vector2(64.0f, 64.0f));
  Test::EmitGlobalTimerSignal();
  DALI_TEST_EQUALS(result.count, 0, TEST_LOCATION);
  Test::EmitGlobalTimerSignal();
  DALI_TEST_EQUALS(result.count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(result.lastId, timeoutId, TEST_LOCATION);
  DALI_TEST_CHECK(!result.hasValidUrl);

  // Scene disconnection while a capture is still in flight emits failure and cleans up.
  result.count               = 0;
  const int32_t disconnectId = impl.Capture(captureCamera, Vector2(64.0f, 64.0f));
  window.Remove(sceneView);
  DALI_TEST_EQUALS(result.count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(result.lastId, disconnectId, TEST_LOCATION);
  DALI_TEST_CHECK(!result.hasValidUrl);
  END_TEST;
}
