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
#include <dali-ui-test-suite-utils.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/actors/camera-actor.h>

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_camera3d_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_camera3d_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

int UtcDaliCamera3DInternalHelpersP(void)
{
  UiTestApplication application;
  Camera3D          camera = Camera3D::New();
  CameraActor       native = CameraActor::DownCast(camera.GetChildAt(0u));
  DALI_TEST_CHECK(native);

  DALI_TEST_CHECK(Dali::Ui::Scene3D::Internal::GetPublicCamera(native) == camera);
  DALI_TEST_CHECK(!Dali::Ui::Scene3D::Internal::GetPublicCamera(CameraActor()));
  DALI_TEST_CHECK(!Dali::Ui::Scene3D::Internal::GetNativeCamera(Camera3D()));
  DALI_TEST_CHECK(Dali::Ui::Scene3D::Internal::GetNativeCamera(camera) == native);
  DALI_TEST_CHECK(!Dali::Ui::Scene3D::Internal::Camera3D::New(CameraActor()));
  Dali::Ui::Scene3D::Internal::GetImpl(camera).SetAspectRatio(1.75f);
  DALI_TEST_EQUALS(camera.GetAspectRatio(), 1.75f, TEST_LOCATION);
  END_TEST;
}
