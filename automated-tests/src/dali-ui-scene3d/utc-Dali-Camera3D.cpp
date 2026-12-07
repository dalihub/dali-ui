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

#include <dali-ui-scene3d/internal/views/camera3d/camera3d-impl.h>
#include <dali-ui-scene3d/public-api/views/camera3d/camera3d.h>
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/actors/camera-actor.h>
#include <dali/public-api/math/radian.h>
#include <dali/public-api/math/vector3.h>

#include <utility>

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_camera3d_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_camera3d_cleanup(void)
{
  test_return_value = TET_PASS;
}

int UtcDaliCamera3DHandleOperationsP(void)
{
  UiTestApplication application;
  Camera3D          emptyCamera;
  DALI_TEST_CHECK(!emptyCamera);

  Camera3D camera = Camera3D::New();
  DALI_TEST_CHECK(camera);
  DALI_TEST_CHECK(Camera3D::DownCast(BaseHandle(camera)) == camera);
  DALI_TEST_CHECK(!Camera3D::DownCast(BaseHandle()));

  Camera3D copied(camera);
  DALI_TEST_CHECK(copied == camera);

  Camera3D copyAssigned;
  copyAssigned = copied;
  DALI_TEST_CHECK(copyAssigned == camera);

  Camera3D moved(std::move(copied));
  DALI_TEST_CHECK(moved == camera);

  Camera3D moveAssigned;
  moveAssigned = std::move(copyAssigned);
  DALI_TEST_CHECK(moveAssigned == camera);
  END_TEST;
}

int UtcDaliCamera3DTypeRegistryP(void)
{
  UiTestApplication application;
  TypeInfo          typeInfo = TypeRegistry::Get().GetTypeInfo("Camera3D");
  DALI_TEST_CHECK(typeInfo);

  Camera3D created = Camera3D::DownCast(typeInfo.CreateInstance());
  DALI_TEST_CHECK(created);
  END_TEST;
}

int UtcDaliCamera3DProjectionProperties(void)
{
  UiTestApplication application;
  Camera3D          camera = Camera3D::New();

  DALI_TEST_CHECK(Camera3D::DownCast(View3D(camera)) == camera);
  DALI_TEST_CHECK(!Camera3D::DownCast(Actor::New()));

  camera.SetProjectionMode(Camera3D::ProjectionMode::ORTHOGRAPHIC);
  DALI_TEST_CHECK(camera.GetProjectionMode() == Camera3D::ProjectionMode::ORTHOGRAPHIC);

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

int UtcDaliCamera3DAspectRatioAndTargetPositionP(void)
{
  UiTestApplication application;
  Camera3D          camera = Camera3D::New();

  camera.SetAspectRatio(1.75f);
  DALI_TEST_EQUALS(camera.GetAspectRatio(), 1.75f, TEST_LOCATION);

  const Vector3 target(12.0f, -24.0f, 36.0f);
  camera.SetTargetPosition(target);
  DALI_TEST_EQUALS(camera.GetTargetPosition(), target, TEST_LOCATION);
  END_TEST;
}

int UtcDaliCamera3DNameSyncAndInternalHelpersP(void)
{
  UiTestApplication application;
  Camera3D          camera = Camera3D::New();
  camera.SetProperty(Actor::Property::NAME, "primaryCamera");
  camera.SetProperty(Actor::Property::POSITION, Vector3(1.0f, 2.0f, 3.0f));

  CameraActor native = CameraActor::DownCast(camera.GetChildAt(0u));
  DALI_TEST_CHECK(native);
  DALI_TEST_EQUALS(native.GetProperty<Dali::String>(Actor::Property::NAME), Dali::String("primaryCamera"), TEST_LOCATION);
  DALI_TEST_CHECK(Dali::Ui::Scene3D::Internal::GetPublicCamera(native) == camera);
  DALI_TEST_CHECK(!Dali::Ui::Scene3D::Internal::GetPublicCamera(CameraActor()));
  DALI_TEST_CHECK(!Dali::Ui::Scene3D::Internal::GetNativeCamera(Camera3D()));

#if defined(DALI_SCENE3D_INTERNAL_SYMBOLS_AVAILABLE)
  DALI_TEST_CHECK(Dali::Ui::Scene3D::Internal::GetNativeCamera(camera) == native);
  DALI_TEST_CHECK(!Dali::Ui::Scene3D::Internal::Camera3D::New(CameraActor()));
#endif
  END_TEST;
}

int UtcDaliCamera3DUninitializedHandleN(void)
{
  UiTestApplication application;
  Camera3D          emptyCamera;

  try
  {
    emptyCamera.SetAspectRatio(1.0f);
    DALI_TEST_CHECK(false);
  }
  catch(Dali::DaliException&)
  {
    DALI_TEST_CHECK(true);
  }
  END_TEST;
}
