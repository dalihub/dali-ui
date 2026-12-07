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
#include <dali-ui-foundation/public-api/views/view-impl.h>
#include <dali-ui-foundation/public-api/views/view.h>
#include <dali-ui-scene3d/internal/views/scene-view/scene-view-impl.h>
#include <dali-ui-scene3d/public-api/views/camera3d/camera3d.h>
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/devel-api/actors/camera-actor-devel.h>
#include <dali/devel-api/adaptor-framework/image-loading-devel.h>
#include <dali/devel-api/adaptor-framework/window-devel.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/actors/camera-actor.h>
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/math/vector2.h>
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/render-tasks/render-task-list.h>
#include <dali/public-api/render-tasks/render-task.h>

#include <utility>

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

void utc_dali_scene_view_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_scene_view_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
CameraActor GetUnderlyingCamera(Camera3D camera)
{
  return CameraActor::DownCast(camera.GetChildAt(0u));
}

#if defined(DALI_SCENE3D_INTERNAL_SYMBOLS_AVAILABLE)
struct CaptureResultData
{
  int       count{0};
  int32_t   lastId{-1};
  bool      hasValidUrl{false};
  SceneView lastView;
};
#endif
} // namespace

int UtcDaliSceneViewHandleOperationsAndTypeRegistryP(void)
{
  UiTestApplication application;
  SceneView         emptyView;
  DALI_TEST_CHECK(!emptyView);

  SceneView sceneView = SceneView::New();
  DALI_TEST_CHECK(sceneView);
  DALI_TEST_CHECK(!SceneView::DownCast(Actor::New()));
  DALI_TEST_CHECK(!SceneView::DownCast(BaseHandle()));

  SceneView copied(sceneView);
  DALI_TEST_CHECK(copied == sceneView);

  SceneView copyAssigned;
  copyAssigned = copied;
  DALI_TEST_CHECK(copyAssigned == sceneView);

  SceneView moved(std::move(copied));
  DALI_TEST_CHECK(moved == sceneView);

  SceneView moveAssigned;
  moveAssigned = std::move(copyAssigned);
  DALI_TEST_CHECK(moveAssigned == sceneView);

  TypeInfo typeInfo = TypeRegistry::Get().GetTypeInfo("SceneView");
  DALI_TEST_CHECK(typeInfo);
  SceneView created = SceneView::DownCast(typeInfo.CreateInstance());
  DALI_TEST_CHECK(created);
  END_TEST;
}

int UtcDaliSceneViewDefaultCamera(void)
{
  UiTestApplication application;

  SceneView sceneView = SceneView::New();
  DALI_TEST_CHECK(SceneView::DownCast(Actor(sceneView)) == sceneView);

  Camera3D defaultCamera = sceneView.GetCamera();
  DALI_TEST_CHECK(defaultCamera);
  DALI_TEST_CHECK(!sceneView.SetCamera(Camera3D()));
  DALI_TEST_CHECK(sceneView.GetCamera() == defaultCamera);
  END_TEST;
}

int UtcDaliSceneViewSetAndDisconnectCamera(void)
{
  UiTestApplication application;
  SceneView         sceneView     = SceneView::New();
  Camera3D          defaultCamera = sceneView.GetCamera();
  application.GetWindow().Add(sceneView);

  RenderTaskList taskList   = application.GetScene().GetRenderTaskList();
  RenderTask     renderTask = taskList.GetTask(taskList.GetTaskCount() - 1u);
  Camera3D       camera     = Camera3D::New();
  DALI_TEST_CHECK(sceneView.SetCamera(camera));
  DALI_TEST_CHECK(sceneView.GetCamera() == camera);
  DALI_TEST_CHECK(renderTask.GetCameraActor().GetParent() == camera);

  camera.Unparent();
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(!camera.GetParent());
  DALI_TEST_CHECK(sceneView.GetCamera() == defaultCamera);
  DALI_TEST_CHECK(renderTask.GetCameraActor().GetParent() == defaultCamera);
  END_TEST;
}

int UtcDaliSceneViewNestedCamera(void)
{
  UiTestApplication application;
  SceneView         sceneView     = SceneView::New();
  Camera3D          defaultCamera = sceneView.GetCamera();
  Camera3D          parent        = Camera3D::New();
  Camera3D          child         = Camera3D::New();
  View3D            view          = View3D::DownCast(parent);
  DALI_TEST_CHECK(view);
  view.Add(child);
  DALI_TEST_CHECK(sceneView.SetCamera(parent));
  application.GetWindow().Add(sceneView);

  DALI_TEST_CHECK(child.GetParent() == view);
  DALI_TEST_CHECK(sceneView.SetCamera(child));
  DALI_TEST_CHECK(child.GetParent() == view);
  DALI_TEST_CHECK(sceneView.GetCamera() == child);

  view.Remove(child);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(!child.GetParent());
  DALI_TEST_CHECK(sceneView.GetCamera() == defaultCamera);
  END_TEST;
}

int UtcDaliSceneViewCameraTransition(void)
{
  UiTestApplication application;
  SceneView         sceneView   = SceneView::New();
  Camera3D          destination = Camera3D::New();
  destination.SetPosition(Vector3(10.0f, 20.0f, 100.0f));
  application.GetWindow().Add(sceneView);
  application.SendNotification();
  application.Render();

  RenderTaskList taskList      = application.GetScene().GetRenderTaskList();
  RenderTask     renderTask    = taskList.GetTask(taskList.GetTaskCount() - 1u);
  CameraActor    initialCamera = renderTask.GetCameraActor();

  sceneView.StartCameraTransition(destination, 0.2f);
  application.SendNotification();
  application.Render(16);
  application.SendNotification();

  DALI_TEST_CHECK(sceneView.GetCamera() == destination);
  DALI_TEST_CHECK(!sceneView.SetCamera(Camera3D::New()));
  CameraActor transitionCamera = renderTask.GetCameraActor();
  DALI_TEST_CHECK(transitionCamera != initialCamera);
  DALI_TEST_CHECK(transitionCamera.GetParent() != destination);

  application.Render(250);
  application.SendNotification();

  DALI_TEST_CHECK(sceneView.GetCamera() == destination);
  DALI_TEST_CHECK(renderTask.GetCameraActor().GetParent() == destination);
  END_TEST;
}

int UtcDaliSceneViewAddAndRemoveView3D(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  Camera3D camera = Camera3D::New();
  sceneView.AddView3D(View3D());
  sceneView.RemoveView3D(View3D());

  sceneView.AddView3D(camera);
  Actor rootLayer = camera.GetParent();
  DALI_TEST_CHECK(rootLayer);
  DALI_TEST_CHECK(rootLayer != sceneView);
  DALI_TEST_CHECK(rootLayer.GetParent() == sceneView);
  DALI_TEST_CHECK(camera.GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE));
  DALI_TEST_EQUALS(sceneView.GetChildViewCount(), 0u, TEST_LOCATION);

  sceneView.RemoveView3D(camera);
  DALI_TEST_CHECK(!camera.GetParent());
  END_TEST;
}

int UtcDaliSceneViewAdd2DViewChild(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  Ui::View          childView = Ui::View::New();
  application.GetWindow().Add(sceneView);

  sceneView.Add(childView);
  DALI_TEST_CHECK(childView.GetParent() == sceneView);
  DALI_TEST_EQUALS(sceneView.GetChildViewCount(), 1u, TEST_LOCATION);

  sceneView.Remove(childView);
  DALI_TEST_CHECK(!childView.GetParent());
  DALI_TEST_EQUALS(sceneView.GetChildViewCount(), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliSceneViewSizeWindowResizeAndDisconnectionP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  Ui::View          asView    = sceneView;
  Ui::ViewImpl&     viewImpl  = Ui::GetImpl(asView);

  DALI_TEST_CHECK(viewImpl.GetOffScreenRenderableSourceActor());
  DALI_TEST_CHECK(!viewImpl.IsOffScreenRenderTaskExclusive());

  Window window = application.GetWindow();
  window.Add(sceneView);
  DALI_TEST_CHECK(viewImpl.IsOffScreenRenderTaskExclusive());

  Dali::Vector<RenderTask> tasks;
  CustomActorImpl&         customImpl = sceneView.GetImplementation();
  customImpl.GetOffScreenRenderTasks(tasks, false);
  DALI_TEST_EQUALS(tasks.Count(), 0u, TEST_LOCATION);
  customImpl.GetOffScreenRenderTasks(tasks, true);
  DALI_TEST_EQUALS(tasks.Count(), 1u, TEST_LOCATION);

  Actor(sceneView).SetProperty(Actor::Property::SIZE, Vector2(400.0f, 200.0f));
  application.SendNotification();
  application.Render();

  CameraActor nativeCamera = GetUnderlyingCamera(sceneView.GetCamera());
  DALI_TEST_EQUALS(nativeCamera.GetAspectRatio(), 2.0f, TEST_LOCATION);

  window.SetPositionSize(PositionSize(0, 0, 640, 480));
  application.SendNotification();
  application.Render();

  window.Remove(sceneView);
  DALI_TEST_CHECK(!viewImpl.IsOffScreenRenderTaskExclusive());
  END_TEST;
}

int UtcDaliSceneViewTransitionEdgeCasesP(void)
{
  UiTestApplication application;
  Window            window    = application.GetWindow();
  SceneView         sceneView = SceneView::New();
  window.Add(sceneView);
  application.SendNotification();
  application.Render();

  Camera3D defaultCamera = sceneView.GetCamera();
  sceneView.StartCameraTransition(Camera3D(), 0.2f);
  DALI_TEST_CHECK(sceneView.GetCamera() == defaultCamera);

  // Transition to the already active camera resets immediately in Process().
  sceneView.StartCameraTransition(defaultCamera, 0.2f);
  application.SendNotification();
  application.Render(16);
  DALI_TEST_CHECK(sceneView.SetCamera(defaultCamera));

  // Overlapping transition request is ignored; unparented destination is re-added on Process().
  Camera3D destination1 = Camera3D::New();
  Camera3D destination2 = Camera3D::New();
  destination1.SetPosition(Vector3(10.0f, 20.0f, 30.0f));
  sceneView.StartCameraTransition(destination1, 0.5f);
  sceneView.StartCameraTransition(destination2, 0.5f);
  DALI_TEST_CHECK(sceneView.GetCamera() == destination1);

  destination1.Unparent();
  DALI_TEST_CHECK(!destination1.GetParent());
  application.SendNotification();
  application.Render(16);
  DALI_TEST_CHECK(destination1.GetParent());

  // Disconnecting from scene while a transition is active stops and resets it.
  window.Remove(sceneView);
  DALI_TEST_CHECK(sceneView.SetCamera(destination2));

  // Destroying a SceneView while a transition animation is active cleans up safely.
  {
    SceneView transientView = SceneView::New();
    Camera3D  transientDest = Camera3D::New();
    transientDest.SetPosition(Vector3(5.0f, 15.0f, 25.0f));
    transientView.StartCameraTransition(transientDest, 0.5f);
    application.SendNotification();
    application.Render(16);
  }
  END_TEST;
}

int UtcDaliSceneViewTransitionOrthographicAndProjectionDirectionP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);
  application.SendNotification();
  application.Render();

  Camera3D perspHorizontal = Camera3D::New();
  Camera3D perspVertical   = Camera3D::New();
  GetUnderlyingCamera(perspHorizontal).SetProperty(DevelCameraActor::Property::PROJECTION_DIRECTION, DevelCameraActor::ProjectionDirection::HORIZONTAL);
  GetUnderlyingCamera(perspVertical).SetProperty(DevelCameraActor::Property::PROJECTION_DIRECTION, DevelCameraActor::ProjectionDirection::VERTICAL);

  DALI_TEST_CHECK(sceneView.SetCamera(perspHorizontal));
  sceneView.StartCameraTransition(perspVertical, 0.05f);
  application.SendNotification();
  application.Render(16);
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(sceneView.GetCamera() == perspVertical);

  Camera3D perspHorizontal2 = Camera3D::New();
  GetUnderlyingCamera(perspHorizontal2).SetProperty(DevelCameraActor::Property::PROJECTION_DIRECTION, DevelCameraActor::ProjectionDirection::HORIZONTAL);
  sceneView.StartCameraTransition(perspHorizontal2, 0.05f);
  application.SendNotification();
  application.Render(16);
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(sceneView.GetCamera() == perspHorizontal2);

  Camera3D orthoVertical = Camera3D::New();
  orthoVertical.SetProjectionMode(Camera3D::ProjectionMode::ORTHOGRAPHIC);
  GetUnderlyingCamera(orthoVertical).SetProperty(DevelCameraActor::Property::PROJECTION_DIRECTION, DevelCameraActor::ProjectionDirection::VERTICAL);
  sceneView.StartCameraTransition(orthoVertical, 0.05f);
  application.SendNotification();
  application.Render(16);
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(sceneView.GetCamera() == orthoVertical);

  Camera3D orthoHorizontal = Camera3D::New();
  orthoHorizontal.SetProjectionMode(Camera3D::ProjectionMode::ORTHOGRAPHIC);
  GetUnderlyingCamera(orthoHorizontal).SetProperty(DevelCameraActor::Property::PROJECTION_DIRECTION, DevelCameraActor::ProjectionDirection::HORIZONTAL);
  sceneView.StartCameraTransition(orthoHorizontal, 0.05f);
  application.SendNotification();
  application.Render(16);
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(sceneView.GetCamera() == orthoHorizontal);
  END_TEST;
}

int UtcDaliSceneViewInternalCaptureAndSignalsP(void)
{
#if defined(DALI_SCENE3D_INTERNAL_SYMBOLS_AVAILABLE)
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
#else
  tet_infoline("DALI_SCENE3D_INTERNAL_SYMBOLS_AVAILABLE is not defined, skipping internal capture test");
  DALI_TEST_CHECK(true);
#endif
  END_TEST;
}

int UtcDaliSceneViewUninitializedHandleN(void)
{
  UiTestApplication application;
  SceneView         emptyView;

  try
  {
    emptyView.AddView3D(View3D());
    DALI_TEST_CHECK(false);
  }
  catch(Dali::DaliException&)
  {
    DALI_TEST_CHECK(true);
  }
  END_TEST;
}
