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
#include <dali-ui-scene3d/public-api/views/model3d/model3d.h>
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>
#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-event-thread-callback.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/math/vector3.h>

#include <utility>

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_model3d_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_model3d_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
constexpr const char* TRIANGLE_GLB_URL     = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/minimal-triangle.glb";
constexpr const char* QUAD_GLTF_URL        = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/minimal-textured-quad.gltf";
constexpr const char* TEST_RESOURCE_DIR    = DALI_UI_SCENE3D_TEST_RESOURCE_DIR;
constexpr const char* CORRUPT_GLB_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/corrupt.glb";
constexpr const char* MALFORMED_GLTF_URL   = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/malformed.gltf";
constexpr const char* MISSING_BUFFER_URL   = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/missing-buffer.gltf";
constexpr const char* UNSUPPORTED_OBJ_URL  = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/unsupported.obj";
constexpr const char* NON_EXISTENT_GLB_URL = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/non-existent.glb";
constexpr const char* NON_EXISTENT_GLTF    = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/non-existent.gltf";

struct ReadySignalTracker
{
  int     count{0};
  Model3D lastModel;
};

bool PumpAsyncLoad(UiTestApplication& application, int triggerCount = 1)
{
  const bool triggered = Test::WaitForEventThreadTrigger(triggerCount, 5);
  Dali::Adaptor::Get().ProcessIdle();
  application.SendNotification();
  application.Render();
  return triggered;
}
} // namespace

int UtcDaliModel3DHandleOperationsAndEmptyModelP(void)
{
  UiTestApplication application;
  Model3D           emptyHandle;
  DALI_TEST_CHECK(!emptyHandle);

  Model3D model = Model3D::New();
  DALI_TEST_CHECK(model);
  DALI_TEST_CHECK(model.IsResourceReady());
  DALI_TEST_CHECK(View3D::DownCast(model) == model);
  DALI_TEST_CHECK(Model3D::DownCast(BaseHandle(model)) == model);
  DALI_TEST_CHECK(Model3D::DownCast(View3D(model)) == model);
  DALI_TEST_CHECK(!Model3D::DownCast(Actor::New()));
  DALI_TEST_CHECK(!Model3D::DownCast(BaseHandle()));

  Model3D copied(model);
  DALI_TEST_CHECK(copied == model);

  Model3D copyAssigned;
  copyAssigned = copied;
  DALI_TEST_CHECK(copyAssigned == model);

  Model3D moved(std::move(copied));
  DALI_TEST_CHECK(moved == model);

  Model3D moveAssigned;
  moveAssigned = std::move(copyAssigned);
  DALI_TEST_CHECK(moveAssigned == model);

  Model3D emptyUrlModel = Model3D::New("");
  DALI_TEST_CHECK(emptyUrlModel);
  Dali::Adaptor::Get().ProcessIdle();
  DALI_TEST_CHECK(emptyUrlModel.IsResourceReady());

  TypeInfo typeInfo = TypeRegistry::Get().GetTypeInfo("Model3D");
  DALI_TEST_CHECK(typeInfo);
  Model3D created = Model3D::DownCast(typeInfo.CreateInstance());
  DALI_TEST_CHECK(created);
  DALI_TEST_CHECK(created.IsResourceReady());
  END_TEST;
}

int UtcDaliModel3DLoadGlbAsyncP(void)
{
  UiTestApplication  application;
  SceneView          sceneView = SceneView::New();
  ReadySignalTracker tracker;

  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(TRIANGLE_GLB_URL);
  DALI_TEST_CHECK(model);
  DALI_TEST_CHECK(!model.IsResourceReady());

  model.ResourceReadySignal().Connect(&application, [&tracker](Model3D readyModel)
  {
    ++tracker.count;
    tracker.lastModel = readyModel;
  });
  sceneView.AddView3D(model);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(tracker.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(tracker.lastModel == model);
  DALI_TEST_CHECK(model.IsResourceReady());
  DALI_TEST_CHECK(model.GetChildCount() > 0u);

  ModelNode3D modelRoot = ModelNode3D::DownCast(model.GetChildAt(0u));
  DALI_TEST_CHECK(modelRoot);

  // Adding a dynamic child ModelNode3D to a loaded ModelNode3D propagates ShaderManager cleanly.
  ModelNode3D extraChild = ModelNode3D::New();
  modelRoot.Add(extraChild);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(extraChild.GetParent() == modelRoot);
  END_TEST;
}

int UtcDaliModel3DLoadGltfDefaultResourceDirP(void)
{
  UiTestApplication  application;
  SceneView          sceneView = SceneView::New();
  ReadySignalTracker tracker;

  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(QUAD_GLTF_URL);
  DALI_TEST_CHECK(!model.IsResourceReady());
  model.ResourceReadySignal().Connect(&application, [&tracker](Model3D readyModel)
  {
    ++tracker.count;
    tracker.lastModel = readyModel;
  });
  sceneView.AddView3D(model);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(tracker.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(tracker.lastModel == model);
  DALI_TEST_CHECK(model.IsResourceReady());
  DALI_TEST_CHECK(model.GetChildCount() > 0u);

  ModelNode3D modelRoot = ModelNode3D::DownCast(model.GetChildAt(0u));
  DALI_TEST_CHECK(modelRoot);
  DALI_TEST_CHECK(modelRoot.GetChildCount() > 0u);
  END_TEST;
}

int UtcDaliModel3DLoadGltfExplicitResourceDirP(void)
{
  UiTestApplication  application;
  SceneView          sceneView = SceneView::New();
  ReadySignalTracker tracker;

  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(QUAD_GLTF_URL, TEST_RESOURCE_DIR);
  DALI_TEST_CHECK(!model.IsResourceReady());
  model.ResourceReadySignal().Connect(&application, [&tracker](Model3D readyModel)
  {
    ++tracker.count;
    tracker.lastModel = readyModel;
  });
  sceneView.AddView3D(model);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(tracker.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(tracker.lastModel == model);
  DALI_TEST_CHECK(model.IsResourceReady());
  END_TEST;
}

int UtcDaliModel3DFitToSizeBeforeAndAfterLoadP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(TRIANGLE_GLB_URL);
  model.SetProperty(Actor::Property::SIZE, Vector3(100.0f, 100.0f, 100.0f));
  sceneView.AddView3D(model);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_CHECK(model.IsResourceReady());
  DALI_TEST_CHECK(model.GetChildCount() > 0u);

  Actor         modelRoot  = model.GetChildAt(0u);
  const Vector3 scaleAt100 = modelRoot.GetProperty<Vector3>(Actor::Property::SCALE);
  DALI_TEST_CHECK(scaleAt100.x > 0.0f);
  DALI_TEST_EQUALS(scaleAt100.y, -scaleAt100.x, 0.001f, TEST_LOCATION);

  // Resize after load (OnSizeSet) and verify root node scale adjusts proportionally.
  model.SetProperty(Actor::Property::SIZE, Vector3(200.0f, 200.0f, 200.0f));
  application.SendNotification();
  application.Render();

  const Vector3 scaleAt200 = modelRoot.GetProperty<Vector3>(Actor::Property::SCALE);
  DALI_TEST_EQUALS(scaleAt200.x, scaleAt100.x * 2.0f, 0.01f, TEST_LOCATION);
  DALI_TEST_EQUALS(scaleAt200.y, -scaleAt200.x, 0.01f, TEST_LOCATION);

  // Non-uniform target size preserves uniform aspect ratio bounded by the smaller axis.
  model.SetProperty(Actor::Property::SIZE, Vector3(300.0f, 50.0f, 300.0f));
  application.SendNotification();
  application.Render();

  const Vector3 scaleAt50 = modelRoot.GetProperty<Vector3>(Actor::Property::SCALE);
  DALI_TEST_EQUALS(scaleAt50.x, scaleAt100.x * 0.5f, 0.01f, TEST_LOCATION);
  DALI_TEST_EQUALS(scaleAt50.y, -scaleAt50.x, 0.01f, TEST_LOCATION);

  // Per-axis SIZE_WIDTH / SIZE_HEIGHT / SIZE_DEPTH properties also update fit-to-size.
  model.SetProperty(Actor::Property::SIZE_WIDTH, 160.0f);
  model.SetProperty(Actor::Property::SIZE_HEIGHT, 160.0f);
  model.SetProperty(Actor::Property::SIZE_DEPTH, 160.0f);
  application.SendNotification();
  application.Render();

  const Vector3 scaleAt160 = modelRoot.GetProperty<Vector3>(Actor::Property::SCALE);
  DALI_TEST_EQUALS(scaleAt160.x, scaleAt100.x * 1.6f, 0.01f, TEST_LOCATION);
  DALI_TEST_EQUALS(scaleAt160.y, -scaleAt160.x, 0.01f, TEST_LOCATION);
  END_TEST;
}

int UtcDaliModel3DCacheDeduplicationAndWarmCacheIdleP(void)
{
  UiTestApplication  application;
  SceneView          sceneView = SceneView::New();
  ReadySignalTracker tracker1;
  ReadySignalTracker tracker2;

  application.GetWindow().Add(sceneView);

  // Request the same URL from two Model3D instances simultaneously; a single worker task serves both.
  Model3D model1 = Model3D::New(TRIANGLE_GLB_URL);
  Model3D model2 = Model3D::New(TRIANGLE_GLB_URL);
  model1.ResourceReadySignal().Connect(&application, [&tracker1](Model3D readyModel)
  {
    ++tracker1.count;
    tracker1.lastModel = readyModel;
  });
  model2.ResourceReadySignal().Connect(&application, [&tracker2](Model3D readyModel)
  {
    ++tracker2.count;
    tracker2.lastModel = readyModel;
  });
  sceneView.AddView3D(model1);
  sceneView.AddView3D(model2);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(tracker1.count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(tracker2.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(tracker1.lastModel == model1);
  DALI_TEST_CHECK(tracker2.lastModel == model2);
  DALI_TEST_CHECK(model1.IsResourceReady());
  DALI_TEST_CHECK(model2.IsResourceReady());
  DALI_TEST_CHECK(model1.GetChildAt(0u) != model2.GetChildAt(0u));

  // Create a third Model3D while cache is warm; signal must arrive on ProcessIdle() after Connect().
  ReadySignalTracker cachedTracker;
  Model3D            cached = Model3D::New(TRIANGLE_GLB_URL);
  cached.ResourceReadySignal().Connect(&application, [&cachedTracker](Model3D readyModel)
  {
    ++cachedTracker.count;
    cachedTracker.lastModel = readyModel;
  });
  DALI_TEST_EQUALS(cachedTracker.count, 0, TEST_LOCATION);

  sceneView.AddView3D(cached);
  Dali::Adaptor::Get().ProcessIdle();
  application.SendNotification();
  application.Render();

  DALI_TEST_EQUALS(cachedTracker.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(cachedTracker.lastModel == cached);
  DALI_TEST_CHECK(cached.IsResourceReady());

  // Destroying a warm-cache Model3D before ProcessIdle() cancels its queued cache-hit notification cleanly.
  ReadySignalTracker canceledHitTracker;
  {
    Model3D canceledHit = Model3D::New(TRIANGLE_GLB_URL);
    canceledHit.ResourceReadySignal().Connect(&application, [&canceledHitTracker](Model3D readyModel)
    {
      ++canceledHitTracker.count;
      canceledHitTracker.lastModel = readyModel;
    });
  }
  Dali::Adaptor::Get().ProcessIdle();
  DALI_TEST_EQUALS(canceledHitTracker.count, 0, TEST_LOCATION);

  // AddIdle failure path on warm cache hit leaves ModelCacheManager consistent.
  {
    UiTestApplication::ADD_IDLE_SUCCESS = false;
    Model3D idleFailHit                 = Model3D::New(TRIANGLE_GLB_URL);
    UiTestApplication::ADD_IDLE_SUCCESS = true;
    DALI_TEST_CHECK(!idleFailHit.IsResourceReady());
  }

  sceneView.RemoveView3D(model1);
  sceneView.RemoveView3D(model2);
  sceneView.RemoveView3D(cached);
  tracker1.lastModel.Reset();
  tracker2.lastModel.Reset();
  cachedTracker.lastModel.Reset();
  model1.Reset();
  model2.Reset();
  cached.Reset();
  END_TEST;
}

int UtcDaliModel3DCancellationBeforeCompletionP(void)
{
  // Co-observer cancellation: one observer is destroyed before completion while the other completes.
  UiTestApplication  application;
  ReadySignalTracker canceledTracker;
  ReadySignalTracker survivorTracker;

  Model3D survivor = Model3D::New(TRIANGLE_GLB_URL);
  survivor.ResourceReadySignal().Connect(&application, [&survivorTracker](Model3D readyModel)
  {
    ++survivorTracker.count;
    survivorTracker.lastModel = readyModel;
  });

  {
    Model3D transient = Model3D::New(TRIANGLE_GLB_URL);
    transient.ResourceReadySignal().Connect(&application, [&canceledTracker](Model3D readyModel)
    {
      ++canceledTracker.count;
      canceledTracker.lastModel = readyModel;
    });
  }

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(canceledTracker.count, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(survivorTracker.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(survivor.IsResourceReady());

  // Leave one warm-cache hit pending when UiTestApplication tears down to cover ~Impl() RemoveIdle cleanup.
  Model3D teardownPendingHit = Model3D::New(TRIANGLE_GLB_URL);
  DALI_TEST_CHECK(teardownPendingHit);
  END_TEST;
}

int UtcDaliModel3DSoleObserverCancellationP(void)
{
  UiTestApplication application;
  {
    Model3D soleTransient = Model3D::New(QUAD_GLTF_URL);
    DALI_TEST_CHECK(!soleTransient.IsResourceReady());
  }
  Dali::Adaptor::Get().ProcessIdle();
  application.SendNotification();
  END_TEST;
}

int UtcDaliModel3DInvalidAndCorruptAssetsN(void)
{
  UiTestApplication application;

  const char* const badUrls[] = {
    NON_EXISTENT_GLB_URL,
    NON_EXISTENT_GLTF,
    UNSUPPORTED_OBJ_URL,
    CORRUPT_GLB_URL,
    MALFORMED_GLTF_URL,
    MISSING_BUFFER_URL,
  };

  for(const char* url : badUrls)
  {
    ReadySignalTracker tracker;
    Model3D            badModel = Model3D::New(url);
    badModel.ResourceReadySignal().Connect(&application, [&tracker](Model3D readyModel)
    {
      ++tracker.count;
      tracker.lastModel = readyModel;
    });

    DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
    DALI_TEST_EQUALS(tracker.count, 0, TEST_LOCATION);
    DALI_TEST_CHECK(!badModel.IsResourceReady());
    DALI_TEST_EQUALS(badModel.GetChildCount(), 0u, TEST_LOCATION);
  }

  Model3D uninitialized;
  DALI_TEST_ASSERTION((void)uninitialized.IsResourceReady(), "Model3D handle is empty");
  END_TEST;
}
