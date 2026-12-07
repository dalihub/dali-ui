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
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/public-api/actors/actor.h>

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

  View3D copied(view);
  DALI_TEST_CHECK(copied == view);

  View3D moved(std::move(copied));
  DALI_TEST_CHECK(moved == view);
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
