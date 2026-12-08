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

#include <dali-ui-scene3d/devel-api/model-components/model-node3d.h>
#include <dali-ui-scene3d/internal/common/model-cache-manager.h>
#include <dali-ui-scene3d/internal/views/model3d/model3d-impl.h>
#include <dali-ui-scene3d/public-api/views/model3d/model3d.h>
#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-event-thread-callback.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/public-api/common/dali-string.h>

#include <string>

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_model_cache_manager_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_model_cache_manager_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
constexpr const char* TRIANGLE_GLB_URL = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/minimal-triangle.glb";

bool PumpAsyncLoad(UiTestApplication& application, int triggerCount = 1)
{
  const bool triggered = Test::WaitForEventThreadTrigger(triggerCount, 5);
  Dali::Adaptor::Get().ProcessIdle();
  application.SendNotification();
  application.Render();
  return triggered;
}
} // namespace

int UtcDaliModelCacheManagerRefCountAndModelRootInternalP(void)
{
  UiTestApplication application;

  auto cacheManager = Dali::Ui::Scene3D::Internal::ModelCacheManager::Get();
  DALI_TEST_CHECK(cacheManager);

  const std::string cacheKey = Dali::Ui::Scene3D::Internal::ModelCacheManager::MakeCacheKey(TRIANGLE_GLB_URL, Dali::String());
  DALI_TEST_EQUALS(cacheManager.GetCacheRefCount(cacheKey), 0u, TEST_LOCATION);

  Model3D model1 = Model3D::New(TRIANGLE_GLB_URL);
  Model3D model2 = Model3D::New(TRIANGLE_GLB_URL);
  DALI_TEST_EQUALS(cacheManager.GetActiveTaskCount(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(cacheManager.GetCacheRefCount(cacheKey), 2u, TEST_LOCATION);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(cacheManager.GetActiveTaskCount(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(cacheManager.GetCacheRefCount(cacheKey), 2u, TEST_LOCATION);

  ModelNode3D root1 = Dali::Ui::Scene3D::Internal::GetImpl(model1).GetModelRoot();
  ModelNode3D root2 = Dali::Ui::Scene3D::Internal::GetImpl(model2).GetModelRoot();
  DALI_TEST_CHECK(root1);
  DALI_TEST_CHECK(root2);
  DALI_TEST_CHECK(root1 != root2);

  model1.Reset();
  DALI_TEST_EQUALS(cacheManager.GetCacheRefCount(cacheKey), 1u, TEST_LOCATION);
  model2.Reset();
  DALI_TEST_EQUALS(cacheManager.GetCacheRefCount(cacheKey), 0u, TEST_LOCATION);
  END_TEST;
}
