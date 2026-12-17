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

#include <dali-ui-scene3d/public-api/views/camera3d/camera3d.h>
#include <dali-ui-scene3d/public-api/views/model3d/model3d.h>
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/animation/animation.h>
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/render-tasks/render-task.h>

#include <utility>

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_view3d_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_view3d_cleanup(void)
{
  test_return_value = TET_PASS;
}

int UtcDaliView3DHandleOperationsP(void)
{
  UiTestApplication application;
  View3D            emptyView;
  DALI_TEST_CHECK(!emptyView);

  Camera3D camera = Camera3D::New();
  View3D   view   = View3D::DownCast(camera);
  DALI_TEST_CHECK(view);
  DALI_TEST_CHECK(!View3D::DownCast(Actor::New()));
  DALI_TEST_CHECK(!View3D::DownCast(BaseHandle()));

  View3D copied(view);
  DALI_TEST_CHECK(copied == view);

  View3D copyAssigned;
  copyAssigned = copied;
  DALI_TEST_CHECK(copyAssigned == view);

  View3D moved(std::move(copied));
  DALI_TEST_CHECK(moved == view);

  View3D moveAssigned;
  moveAssigned = std::move(copyAssigned);
  DALI_TEST_CHECK(moveAssigned == view);
  END_TEST;
}

int UtcDaliView3DTypeRegistryP(void)
{
  UiTestApplication application;
  TypeInfo          typeInfo = TypeRegistry::Get().GetTypeInfo("View3D");
  DALI_TEST_CHECK(typeInfo);

  BaseHandle handle = typeInfo.CreateInstance();
  DALI_TEST_CHECK(View3D::DownCast(handle));
  DALI_TEST_CHECK(!Camera3D::DownCast(handle));
  END_TEST;
}

int UtcDaliView3DContainerP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  View3D            root      = View3D::New();
  View3D            group     = View3D::New();
  Camera3D          camera    = Camera3D::New();
  Model3D           model     = Model3D::New();

  DALI_TEST_CHECK(root);
  DALI_TEST_CHECK(group);
  DALI_TEST_EQUALS(root.GetProperty<Vector3>(Actor::Property::PIVOT), Vector3(0.5f, 0.5f, 0.5f), TEST_LOCATION);
  DALI_TEST_EQUALS(root.GetProperty<Vector3>(Actor::Property::PARENT_ORIGIN), Vector3(0.5f, 0.5f, 0.5f), TEST_LOCATION);

  application.GetWindow().Add(sceneView);
  sceneView.AddView3D(root);
  root.Add(group);
  group.Add(camera);
  group.Add(model);

  DALI_TEST_EQUALS(root.GetChildCount(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(group.GetChildCount(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(group.GetParent() == root);
  DALI_TEST_CHECK(camera.GetParent() == group);
  DALI_TEST_CHECK(model.GetParent() == group);
  END_TEST;
}

int UtcDaliView3DSizeAndLifecycleCallbacksP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  Camera3D          parent    = Camera3D::New();
  Camera3D          child     = Camera3D::New();
  View3D            view      = View3D::DownCast(parent);

  application.GetWindow().Add(sceneView);
  sceneView.AddView3D(view);
  view.Add(child);

  view.SetProperty(Actor::Property::SIZE, Vector3(40.0f, 50.0f, 60.0f));
  application.SendNotification();
  application.Render();

  Animation animation = Animation::New(0.1f);
  animation.AnimateTo(Property(view, Actor::Property::SIZE), Vector3(80.0f, 90.0f, 100.0f));
  animation.Play();
  application.SendNotification();
  application.Render(50);

  Dali::Vector<RenderTask> tasks;
  CustomActorImpl&         customImpl = view.GetImplementation();
  customImpl.GetOffScreenRenderTasks(tasks, true);
  DALI_TEST_EQUALS(tasks.Count(), 0u, TEST_LOCATION);

  view.Remove(child);
  DALI_TEST_CHECK(!child.GetParent());

  sceneView.RemoveView3D(view);
  DALI_TEST_CHECK(!view.GetParent());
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

int UtcDaliView3DSceneConnectionOutsideSceneViewN(void)
{
  UiTestApplication application;
  Camera3D          camera = Camera3D::New();
  View3D            view   = View3D::DownCast(camera);
  Actor             root   = Actor::New();
  application.GetWindow().Add(root);

  try
  {
    root.Add(view);
    DALI_TEST_CHECK(false);
  }
  catch(Dali::DaliException&)
  {
    DALI_TEST_CHECK(true);
  }
  END_TEST;
}
