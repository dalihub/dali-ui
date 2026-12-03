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

#include <dali.h>
#include <dali-ui-scene3d/dali-ui-scene3d.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/devel-api/adaptor-framework/window-devel.h>

namespace Dali::DevelWindow
{
// UiTestApplication uses a stub window with no native display rotation.
int GetPhysicalOrientation(Window)
{
  return 0;
}
} // namespace Dali::DevelWindow

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_ui_scene3d_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_ui_scene3d_cleanup(void)
{
  test_return_value = TET_PASS;
}

int UtcDaliSceneViewDefaultCamera(void)
{
  UiTestApplication application;

  SceneView sceneView = SceneView::New();
  DALI_TEST_CHECK(SceneView::DownCast(Actor(sceneView)) == sceneView);
  DALI_TEST_EQUALS(sceneView.GetCameraCount(), 1u, TEST_LOCATION);

  Camera3D defaultCamera = sceneView.GetCamera(0u);
  DALI_TEST_CHECK(defaultCamera);
  DALI_TEST_CHECK(sceneView.GetSelectedCamera() == defaultCamera);

  sceneView.RemoveCamera(defaultCamera);
  DALI_TEST_EQUALS(sceneView.GetCameraCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(sceneView.GetSelectedCamera() == defaultCamera);
  END_TEST;
}

int UtcDaliSceneViewSelectAndRemoveCamera(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  RenderTaskList taskList   = application.GetScene().GetRenderTaskList();
  RenderTask     renderTask = taskList.GetTask(taskList.GetTaskCount() - 1u);
  Camera3D       camera     = Camera3D::New();
  camera.SetName("secondCamera");
  DALI_TEST_CHECK(sceneView.AddCamera(camera));
  DALI_TEST_CHECK(!sceneView.AddCamera(camera));

  DALI_TEST_EQUALS(sceneView.GetCameraCount(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(sceneView.GetCamera("secondCamera") == camera);

  DALI_TEST_CHECK(sceneView.SelectCamera(1u));
  DALI_TEST_CHECK(!sceneView.SelectCamera(99u));
  DALI_TEST_CHECK(!sceneView.SelectCamera("missingCamera"));
  DALI_TEST_CHECK(sceneView.GetSelectedCamera() == camera);
  DALI_TEST_CHECK(renderTask.GetCameraActor().GetParent() == camera);

  sceneView.RemoveCamera(camera);
  DALI_TEST_CHECK(!camera.GetParent());
  DALI_TEST_CHECK(!sceneView.GetCamera("secondCamera"));
  DALI_TEST_EQUALS(sceneView.GetCameraCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(sceneView.GetSelectedCamera() == sceneView.GetCamera(0u));
  DALI_TEST_CHECK(renderTask.GetCameraActor().GetParent() == sceneView.GetSelectedCamera());
  END_TEST;
}

int UtcDaliSceneViewRegistersNestedCamera(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  Camera3D          parent    = Camera3D::New();
  Camera3D          child     = Camera3D::New();
  View3D            view      = View3D::DownCast(parent);
  DALI_TEST_CHECK(view);
  child.SetName("nestedCamera");
  view.Add(child);
  sceneView.AddCamera(parent);
  application.GetWindow().Add(sceneView);

  DALI_TEST_CHECK(child.GetParent() == view);
  DALI_TEST_EQUALS(sceneView.GetCameraCount(), 3u, TEST_LOCATION);
  DALI_TEST_CHECK(sceneView.GetCamera("nestedCamera") == child);
  DALI_TEST_CHECK(sceneView.SelectCamera("nestedCamera"));
  DALI_TEST_CHECK(sceneView.GetSelectedCamera() == child);

  view.Remove(child);
  DALI_TEST_CHECK(!child.GetParent());
  DALI_TEST_CHECK(!sceneView.GetCamera("nestedCamera"));
  DALI_TEST_EQUALS(sceneView.GetCameraCount(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(sceneView.GetSelectedCamera() == sceneView.GetCamera(0u));
  END_TEST;
}

int UtcDaliSceneViewCameraTransition(void)
{
  UiTestApplication application;
  SceneView         sceneView   = SceneView::New();
  Camera3D          destination = Camera3D::New();
  destination.SetPosition(Vector3(10.0f, 20.0f, 100.0f));
  sceneView.AddCamera(destination);
  application.GetWindow().Add(sceneView);
  application.SendNotification();
  application.Render();

  RenderTaskList taskList      = application.GetScene().GetRenderTaskList();
  RenderTask     renderTask    = taskList.GetTask(taskList.GetTaskCount() - 1u);
  CameraActor    initialCamera = renderTask.GetCameraActor();

  sceneView.StartCameraTransition(1u, 0.2f);
  application.SendNotification();
  application.Render(16);
  application.SendNotification();

  DALI_TEST_CHECK(sceneView.GetSelectedCamera() == destination);
  CameraActor transitionCamera = renderTask.GetCameraActor();
  DALI_TEST_CHECK(transitionCamera != initialCamera);
  DALI_TEST_CHECK(transitionCamera.GetParent() != destination);

  application.Render(250);
  application.SendNotification();

  DALI_TEST_CHECK(sceneView.GetSelectedCamera() == destination);
  DALI_TEST_CHECK(renderTask.GetCameraActor().GetParent() == destination);
  END_TEST;
}

int UtcDaliCamera3DProjectionProperties(void)
{
  UiTestApplication application;
  Camera3D          camera = Camera3D::New();

  DALI_TEST_CHECK(Camera3D::DownCast(View3D(camera)) == camera);
  DALI_TEST_CHECK(!Camera3D::DownCast(Actor::New()));

  camera.SetProjectionMode(Camera3D::ProjectionMode::ORTHOGRAPHIC);
  camera.SetOrthographicSize(12.0f);
  DALI_TEST_CHECK(camera.GetProjectionMode() == Camera3D::ProjectionMode::ORTHOGRAPHIC);
  DALI_TEST_EQUALS(camera.GetOrthographicSize(), 12.0f, TEST_LOCATION);

  camera.SetProjectionMode(Camera3D::ProjectionMode::PERSPECTIVE);
  camera.SetFieldOfView(Radian(0.75f));
  camera.SetNearClippingPlane(2.0f);
  camera.SetFarClippingPlane(100.0f);
  DALI_TEST_CHECK(camera.GetProjectionMode() == Camera3D::ProjectionMode::PERSPECTIVE);
  DALI_TEST_EQUALS(camera.GetFieldOfView().radian, 0.75f, TEST_LOCATION);
  DALI_TEST_EQUALS(camera.GetNearClippingPlane(), 2.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(camera.GetFarClippingPlane(), 100.0f, TEST_LOCATION);
  END_TEST;
}

int UtcDaliView3DAddNonView3DChildN(void)
{
  UiTestApplication application;
  Camera3D          camera = Camera3D::New();
  View3D            view   = View3D::DownCast(camera);
  Actor             actor  = Actor::New();

  try
  {
    view.Add(actor);
    DALI_TEST_CHECK(false);
  }
  catch(Dali::DaliException&)
  {
    DALI_TEST_CHECK(true);
  }
  END_TEST;
}
