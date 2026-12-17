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

#include <dali-ui-scene3d/devel-api/model-components/material3d.h>
#include <dali-ui-scene3d/devel-api/model-components/model-node3d.h>
#include <dali-ui-scene3d/devel-api/model-components/model-primitive3d.h>
#include <dali-ui-scene3d/public-api/views/model3d/model3d.h>
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>
#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-event-thread-callback.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/images/pixel-data.h>
#include <dali/public-api/images/pixel.h>
#include <dali/public-api/math/vector2.h>
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/math/vector4.h>
#include <dali/public-api/object/property-map.h>
#include <dali/public-api/rendering/geometry.h>
#include <dali/public-api/rendering/renderer.h>
#include <dali/public-api/rendering/shader.h>
#include <dali/public-api/rendering/texture-set.h>
#include <dali/public-api/rendering/texture.h>
#include <dali/public-api/rendering/vertex-buffer.h>

#include <cstdint>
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
constexpr const char* TRIANGLE_GLB_URL          = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/minimal-triangle.glb";
constexpr const char* ANIMATED_TRIANGLE_GLB_URL = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/animated-triangle.glb";
constexpr const char* PBR_FULL_GLB_URL          = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/pbr-full-material.glb";
constexpr const char* QUAD_GLTF_URL             = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/minimal-textured-quad.gltf";
constexpr const char* TEST_RESOURCE_DIR         = DALI_UI_SCENE3D_TEST_RESOURCE_DIR;
constexpr const char* CORRUPT_GLB_URL           = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/corrupt.glb";
constexpr const char* MALFORMED_GLTF_URL        = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/malformed.gltf";
constexpr const char* MISSING_BUFFER_URL        = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/missing-buffer.gltf";
constexpr const char* UNSUPPORTED_OBJ_URL       = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/unsupported.obj";
constexpr const char* NON_EXISTENT_GLB_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/non-existent.glb";
constexpr const char* NON_EXISTENT_GLTF         = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/non-existent.gltf";

struct ReadySignalTracker
{
  int                     count{0};
  Model3D                 lastModel;
  Model3D::ResourceStatus lastStatus{Model3D::ResourceStatus::PREPARING};
};

bool PumpAsyncLoad(UiTestApplication& application, int triggerCount = 1)
{
  const bool triggered = Test::WaitForEventThreadTrigger(triggerCount, 5);
  Dali::Adaptor::Get().ProcessIdle();
  application.SendNotification();
  application.Render();
  return triggered;
}

ModelNode3D FindFirstNodeWithPrimitive(Actor root)
{
  if(!root)
  {
    return ModelNode3D();
  }
  ModelNode3D node = ModelNode3D::DownCast(root);
  if(node && node.GetModelPrimitiveCount() > 0u)
  {
    return node;
  }
  const uint32_t childCount = root.GetChildCount();
  for(uint32_t i = 0u; i < childCount; ++i)
  {
    ModelNode3D found = FindFirstNodeWithPrimitive(root.GetChildAt(i));
    if(found)
    {
      return found;
    }
  }
  return ModelNode3D();
}

Geometry CreatePbrTriangleGeometry()
{
  struct Vertex
  {
    Vector3 position;
    Vector3 normal;
    Vector4 tangent;
    Vector2 uv;
  };

  const Vertex vertices[3] = {
    {Vector3(-0.5f, -0.5f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector4(1.0f, 0.0f, 0.0f, 1.0f), Vector2(0.0f, 0.0f)},
    {Vector3(0.5f, -0.5f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector4(1.0f, 0.0f, 0.0f, 1.0f), Vector2(1.0f, 0.0f)},
    {Vector3(0.0f, 0.5f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector4(1.0f, 0.0f, 0.0f, 1.0f), Vector2(0.5f, 1.0f)},
  };

  Property::Map format;
  format["aPosition"] = Property::VECTOR3;
  format["aNormal"]   = Property::VECTOR3;
  format["aTangent"]  = Property::VECTOR4;
  format["aTexCoord"] = Property::VECTOR2;

  VertexBuffer vertexBuffer = VertexBuffer::New(format);
  vertexBuffer.SetData(vertices, 3u);

  const uint16_t indices[3] = {0u, 1u, 2u};
  Geometry       geometry   = Geometry::New();
  geometry.AddVertexBuffer(vertexBuffer);
  geometry.SetIndexBuffer(indices, 3u);
  geometry.SetType(Geometry::TRIANGLES);
  return geometry;
}

Texture CreateSolid2x2Texture(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
  auto* pixels = new uint8_t[16u];
  for(uint32_t i = 0u; i < 4u; ++i)
  {
    pixels[i * 4u + 0u] = r;
    pixels[i * 4u + 1u] = g;
    pixels[i * 4u + 2u] = b;
    pixels[i * 4u + 3u] = a;
  }
  PixelData pixelData = PixelData::New(pixels, 16u, 2u, 2u, Pixel::RGBA8888, PixelData::DELETE_ARRAY);
  Texture   texture   = Texture::New(TextureType::TEXTURE_2D, Pixel::RGBA8888, 2u, 2u);
  texture.Upload(pixelData);
  return texture;
}
} // namespace

int UtcDaliModel3DHandleOperationsAndEmptyModelP(void)
{
  UiTestApplication application;
  Model3D           emptyHandle;
  DALI_TEST_CHECK(!emptyHandle);

  ReadySignalTracker emptyTracker;
  Model3D            model = Model3D::New();
  DALI_TEST_EQUALS(model.GetProperty<Vector3>(Actor::Property::PIVOT), Vector3(0.5f, 0.5f, 0.5f), TEST_LOCATION);
  DALI_TEST_EQUALS(model.GetProperty<Vector3>(Actor::Property::PARENT_ORIGIN), Vector3(0.5f, 0.5f, 0.5f), TEST_LOCATION);
  model.ResourceReadySignal().Connect(&application, [&emptyTracker](Model3D readyModel, Model3D::ResourceStatus status)
  {
    ++emptyTracker.count;
    emptyTracker.lastModel  = readyModel;
    emptyTracker.lastStatus = status;
  });
  DALI_TEST_CHECK(model);
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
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
  emptyUrlModel.ResourceReadySignal().Connect(&application, [&emptyTracker](Model3D readyModel, Model3D::ResourceStatus status)
  {
    ++emptyTracker.count;
    emptyTracker.lastModel  = readyModel;
    emptyTracker.lastStatus = status;
  });
  DALI_TEST_CHECK(emptyUrlModel);
  Dali::Adaptor::Get().ProcessIdle();
  DALI_TEST_EQUALS(emptyUrlModel.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(emptyTracker.count, 0, TEST_LOCATION);

  TypeInfo typeInfo = TypeRegistry::Get().GetTypeInfo("Model3D");
  DALI_TEST_CHECK(typeInfo);
  Model3D created = Model3D::DownCast(typeInfo.CreateInstance());
  DALI_TEST_CHECK(created);
  DALI_TEST_EQUALS(created.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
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
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::PREPARING, TEST_LOCATION);

  model.ResourceReadySignal().Connect(&application, [&tracker](Model3D readyModel, Model3D::ResourceStatus status)
  {
    ++tracker.count;
    tracker.lastModel  = readyModel;
    tracker.lastStatus = status;
  });
  sceneView.AddView3D(model);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(tracker.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(tracker.lastModel == model);
  DALI_TEST_EQUALS(tracker.lastStatus, Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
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
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::PREPARING, TEST_LOCATION);
  model.ResourceReadySignal().Connect(&application, [&tracker](Model3D readyModel, Model3D::ResourceStatus status)
  {
    ++tracker.count;
    tracker.lastModel  = readyModel;
    tracker.lastStatus = status;
  });
  sceneView.AddView3D(model);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(tracker.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(tracker.lastModel == model);
  DALI_TEST_EQUALS(tracker.lastStatus, Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_CHECK(model.GetChildCount() > 0u);

  ModelNode3D modelRoot = ModelNode3D::DownCast(model.GetChildAt(0u));
  DALI_TEST_CHECK(modelRoot);
  DALI_TEST_CHECK(modelRoot.GetChildCount() > 0u);
  END_TEST;
}

int UtcDaliModel3DPivotReadyP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(QUAD_GLTF_URL);
  DALI_TEST_EQUALS(model.GetProperty<Vector3>(Actor::Property::PIVOT), Vector3(0.5f, 0.5f, 0.5f), TEST_LOCATION);

  Vector3 pivotInCallback     = Vector3::ZERO;
  Vector3 rootPivotInCallback = Vector3::ZERO;
  Vector3 rootSizeInCallback  = Vector3::ZERO;
  bool    callbackCalled      = false;
  model.ResourceReadySignal().Connect(&application, [&pivotInCallback, &rootPivotInCallback, &rootSizeInCallback, &callbackCalled](Model3D readyModel, Model3D::ResourceStatus status)
  {
    if(status == Model3D::ResourceStatus::READY)
    {
      callbackCalled      = true;
      pivotInCallback     = readyModel.GetProperty<Vector3>(Actor::Property::PIVOT);
      rootPivotInCallback = readyModel.GetChildAt(0u).GetProperty<Vector3>(Actor::Property::PIVOT);
      rootSizeInCallback  = readyModel.GetChildAt(0u).GetProperty<Vector3>(Actor::Property::SIZE);
    }
  });
  sceneView.AddView3D(model);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_CHECK(callbackCalled);
  DALI_TEST_CHECK(rootSizeInCallback.x > 0.0f);
  DALI_TEST_CHECK(rootSizeInCallback.y > 0.0f);
  DALI_TEST_CHECK(pivotInCallback.x != 0.5f);
  DALI_TEST_EQUALS(pivotInCallback.x + rootPivotInCallback.x, 1.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(pivotInCallback.y, rootPivotInCallback.y, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(pivotInCallback.z + rootPivotInCallback.z, 1.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(model.GetProperty<Vector3>(Actor::Property::SIZE), rootSizeInCallback, 0.001f, TEST_LOCATION);
  END_TEST;
}

int UtcDaliModel3DLoadGltfExplicitResourceDirP(void)
{
  UiTestApplication  application;
  SceneView          sceneView = SceneView::New();
  ReadySignalTracker tracker;

  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(QUAD_GLTF_URL, TEST_RESOURCE_DIR);
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::PREPARING, TEST_LOCATION);
  model.ResourceReadySignal().Connect(&application, [&tracker](Model3D readyModel, Model3D::ResourceStatus status)
  {
    ++tracker.count;
    tracker.lastModel  = readyModel;
    tracker.lastStatus = status;
  });
  sceneView.AddView3D(model);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(tracker.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(tracker.lastModel == model);
  DALI_TEST_EQUALS(tracker.lastStatus, Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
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
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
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
  model1.ResourceReadySignal().Connect(&application, [&tracker1](Model3D readyModel, Model3D::ResourceStatus status)
  {
    ++tracker1.count;
    tracker1.lastModel  = readyModel;
    tracker1.lastStatus = status;
  });
  model2.ResourceReadySignal().Connect(&application, [&tracker2](Model3D readyModel, Model3D::ResourceStatus status)
  {
    ++tracker2.count;
    tracker2.lastModel  = readyModel;
    tracker2.lastStatus = status;
  });
  sceneView.AddView3D(model1);
  sceneView.AddView3D(model2);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(tracker1.count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(tracker2.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(tracker1.lastModel == model1);
  DALI_TEST_CHECK(tracker2.lastModel == model2);
  DALI_TEST_EQUALS(tracker1.lastStatus, Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(tracker2.lastStatus, Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(model1.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(model2.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_CHECK(model1.GetChildAt(0u) != model2.GetChildAt(0u));

  // Create a third Model3D while cache is warm; signal must arrive on ProcessIdle() after Connect().
  ReadySignalTracker cachedTracker;
  Model3D            cached = Model3D::New(TRIANGLE_GLB_URL);
  cached.ResourceReadySignal().Connect(&application, [&cachedTracker](Model3D readyModel, Model3D::ResourceStatus status)
  {
    ++cachedTracker.count;
    cachedTracker.lastModel  = readyModel;
    cachedTracker.lastStatus = status;
  });
  DALI_TEST_EQUALS(cachedTracker.count, 0, TEST_LOCATION);

  sceneView.AddView3D(cached);
  Dali::Adaptor::Get().ProcessIdle();
  application.SendNotification();
  application.Render();

  DALI_TEST_EQUALS(cachedTracker.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(cachedTracker.lastModel == cached);
  DALI_TEST_EQUALS(cachedTracker.lastStatus, Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(cached.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);

  // Destroying a warm-cache Model3D before ProcessIdle() cancels its queued cache-hit notification cleanly.
  ReadySignalTracker canceledHitTracker;
  {
    Model3D canceledHit = Model3D::New(TRIANGLE_GLB_URL);
    canceledHit.ResourceReadySignal().Connect(&application, [&canceledHitTracker](Model3D readyModel, Model3D::ResourceStatus status)
    {
      ++canceledHitTracker.count;
      canceledHitTracker.lastModel  = readyModel;
      canceledHitTracker.lastStatus = status;
    });
  }
  Dali::Adaptor::Get().ProcessIdle();
  DALI_TEST_EQUALS(canceledHitTracker.count, 0, TEST_LOCATION);

  // AddIdle failure path on warm cache hit leaves ModelCacheManager consistent.
  {
    UiTestApplication::ADD_IDLE_SUCCESS = false;
    Model3D idleFailHit                 = Model3D::New(TRIANGLE_GLB_URL);
    UiTestApplication::ADD_IDLE_SUCCESS = true;
    DALI_TEST_EQUALS(idleFailHit.GetResourceStatus(), Model3D::ResourceStatus::PREPARING, TEST_LOCATION);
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
  survivor.ResourceReadySignal().Connect(&application, [&survivorTracker](Model3D readyModel, Model3D::ResourceStatus status)
  {
    ++survivorTracker.count;
    survivorTracker.lastModel  = readyModel;
    survivorTracker.lastStatus = status;
  });

  {
    Model3D transient = Model3D::New(TRIANGLE_GLB_URL);
    transient.ResourceReadySignal().Connect(&application, [&canceledTracker](Model3D readyModel, Model3D::ResourceStatus status)
    {
      ++canceledTracker.count;
      canceledTracker.lastModel  = readyModel;
      canceledTracker.lastStatus = status;
    });
  }

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(canceledTracker.count, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(survivorTracker.count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(survivorTracker.lastStatus, Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(survivor.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);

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
    DALI_TEST_EQUALS(soleTransient.GetResourceStatus(), Model3D::ResourceStatus::PREPARING, TEST_LOCATION);
  }
  Dali::Adaptor::Get().ProcessIdle();
  application.SendNotification();
  END_TEST;
}

int UtcDaliModel3DLoadPbrFullMaterialGlbP(void)
{
  UiTestApplication  application;
  SceneView          sceneView = SceneView::New();
  ReadySignalTracker tracker;

  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(PBR_FULL_GLB_URL);
  DALI_TEST_CHECK(model);
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::PREPARING, TEST_LOCATION);

  model.ResourceReadySignal().Connect(&application, [&tracker](Model3D readyModel, Model3D::ResourceStatus status)
  {
    ++tracker.count;
    tracker.lastModel  = readyModel;
    tracker.lastStatus = status;
  });
  sceneView.AddView3D(model);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(tracker.count, 1, TEST_LOCATION);
  DALI_TEST_CHECK(tracker.lastModel == model);
  DALI_TEST_EQUALS(tracker.lastStatus, Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);

  ModelNode3D meshNode = FindFirstNodeWithPrimitive(model);
  DALI_TEST_CHECK(meshNode);
  DALI_TEST_EQUALS(meshNode.GetModelPrimitiveCount(), 1u, TEST_LOCATION);

  ModelPrimitive3D primitive = meshNode.GetModelPrimitive(0u);
  DALI_TEST_CHECK(primitive);

  Material3D material = primitive.GetMaterial();
  DALI_TEST_CHECK(material);
  DALI_TEST_EQUALS(material.GetBaseColorFactor(), Vector4(0.8f, 0.4f, 0.2f, 1.0f), 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(material.GetMetallicFactor(), 0.75f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(material.GetRoughnessFactor(), 0.35f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(material.GetNormalScale(), 0.6f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(material.GetOcclusionStrength(), 0.85f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(material.GetEmissiveFactor(), Vector3(0.1f, 0.2f, 0.3f), 0.001f, TEST_LOCATION);

  DALI_TEST_CHECK(material.GetBaseColorTexture());
  DALI_TEST_CHECK(material.GetMetallicRoughnessTexture());
  DALI_TEST_CHECK(material.GetNormalTexture());
  DALI_TEST_CHECK(material.GetOcclusionTexture());
  DALI_TEST_CHECK(material.GetEmissiveTexture());

  DALI_TEST_EQUALS(meshNode.GetRendererCount(), 1u, TEST_LOCATION);
  Renderer renderer = meshNode.GetRendererAt(0u);
  DALI_TEST_CHECK(renderer);
  DALI_TEST_CHECK(renderer.GetShader());

  TextureSet textureSet = renderer.GetTextures();
  DALI_TEST_CHECK(textureSet);
  // 5 PBR textures (baseColor, metallicRoughness, normal, occlusion, emissive) + 3 IBL slots (BRDF, diffuse, specular) = 8 slots.
  DALI_TEST_EQUALS(textureSet.GetTextureCount(), 8u, TEST_LOCATION);
  for(uint32_t slot = 0u; slot < 8u; ++slot)
  {
    DALI_TEST_CHECK(textureSet.GetTexture(slot));
  }
  END_TEST;
}

int UtcDaliModel3DShaderKeyCachingP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  // Load a Model3D so its root ModelNode3D owns a shared ShaderManager.
  Model3D model = Model3D::New(TRIANGLE_GLB_URL);
  sceneView.AddView3D(model);
  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);

  ModelNode3D modelRoot = ModelNode3D::DownCast(model.GetChildAt(0u));
  DALI_TEST_CHECK(modelRoot);

  Geometry geometryA = CreatePbrTriangleGeometry();
  Geometry geometryB = CreatePbrTriangleGeometry();

  Texture baseTexA = CreateSolid2x2Texture(200u, 100u, 50u, 255u);
  Texture baseTexB = CreateSolid2x2Texture(50u, 100u, 200u, 255u);

  Material3D materialA = Material3D::New();
  materialA.SetBaseColorTexture(baseTexA);
  materialA.SetMetallicFactor(0.5f);

  Material3D materialB = Material3D::New();
  materialB.SetBaseColorTexture(baseTexB);
  materialB.SetMetallicFactor(0.2f);

  ModelPrimitive3D primitiveA = ModelPrimitive3D::New();
  primitiveA.SetGeometry(geometryA);
  primitiveA.SetMaterial(materialA);

  ModelPrimitive3D primitiveB = ModelPrimitive3D::New();
  primitiveB.SetGeometry(geometryB);
  primitiveB.SetMaterial(materialB);

  ModelNode3D nodeA = ModelNode3D::New();
  nodeA.AddModelPrimitive(primitiveA);
  ModelNode3D nodeB = ModelNode3D::New();
  nodeB.AddModelPrimitive(primitiveB);

  // Adding nodes under modelRoot propagates Model3D's shared ShaderManager to both.
  modelRoot.Add(nodeA);
  modelRoot.Add(nodeB);
  application.SendNotification();
  application.Render();

  DALI_TEST_EQUALS(nodeA.GetRendererCount(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(nodeB.GetRendererCount(), 1u, TEST_LOCATION);

  Renderer rendererA = nodeA.GetRendererAt(0u);
  Renderer rendererB = nodeB.GetRendererAt(0u);
  DALI_TEST_CHECK(rendererA.GetShader());
  DALI_TEST_CHECK(rendererB.GetShader());

  // Identical PBR feature flags share the exact same cached Shader instance.
  DALI_TEST_CHECK(rendererA.GetShader() == rendererB.GetShader());

  // Adding a normal texture to materialB changes its ShaderKey -> distinct Shader.
  Texture normalTex = CreateSolid2x2Texture(128u, 128u, 255u, 255u);
  materialB.SetNormalTexture(normalTex);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(rendererA.GetShader() != rendererB.GetShader());

  // Adding a normal texture to materialA restores matching ShaderKey -> same cached Shader.
  materialA.SetNormalTexture(normalTex);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(rendererA.GetShader() == rendererB.GetShader());

  // Adding an emissive texture to materialB changes its ShaderKey -> distinct Shader.
  Texture emissiveTex = CreateSolid2x2Texture(255u, 128u, 0u, 255u);
  materialB.SetEmissiveTexture(emissiveTex);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(rendererA.GetShader() != rendererB.GetShader());

  // Removing the emissive texture from materialB restores matching ShaderKey -> same cached Shader.
  materialB.SetEmissiveTexture(Texture());
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(rendererA.GetShader() == rendererB.GetShader());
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
    bool               statusMatchedInCallback = false;
    Model3D            badModel                = Model3D::New(url);
    DALI_TEST_EQUALS(badModel.GetResourceStatus(), Model3D::ResourceStatus::PREPARING, TEST_LOCATION);
    badModel.ResourceReadySignal().Connect(&application, [&tracker, &statusMatchedInCallback](Model3D readyModel, Model3D::ResourceStatus status)
    {
      ++tracker.count;
      tracker.lastModel       = readyModel;
      tracker.lastStatus      = status;
      statusMatchedInCallback = (readyModel.GetResourceStatus() == status);
    });

    DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
    DALI_TEST_EQUALS(tracker.count, 1, TEST_LOCATION);
    DALI_TEST_CHECK(tracker.lastModel == badModel);
    DALI_TEST_EQUALS(tracker.lastStatus, Model3D::ResourceStatus::FAILED, TEST_LOCATION);
    DALI_TEST_CHECK(statusMatchedInCallback);
    DALI_TEST_EQUALS(badModel.GetResourceStatus(), Model3D::ResourceStatus::FAILED, TEST_LOCATION);
    DALI_TEST_EQUALS(badModel.GetChildCount(), 0u, TEST_LOCATION);
  }

  Model3D uninitialized;
  DALI_TEST_ASSERTION((void)uninitialized.GetResourceStatus(), "Model3D handle is empty");
  END_TEST;
}

int UtcDaliModel3DAnimationLoadingAndLookupP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  // Static model without animations reports 0 animations.
  Model3D staticModel = Model3D::New(TRIANGLE_GLB_URL);
  sceneView.AddView3D(staticModel);
  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(staticModel.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(staticModel.GetAnimationCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!staticModel.GetAnimation(0u));
  DALI_TEST_CHECK(!staticModel.GetAnimation("MoveAndRotate"));
  DALI_TEST_CHECK(staticModel.GetAnimationName(0u).Empty());

  // Animated GLB reports 0 animations while preparing, then exposes named animations on READY.
  Model3D animModel = Model3D::New(ANIMATED_TRIANGLE_GLB_URL);
  DALI_TEST_EQUALS(animModel.GetResourceStatus(), Model3D::ResourceStatus::PREPARING, TEST_LOCATION);
  DALI_TEST_EQUALS(animModel.GetAnimationCount(), 0u, TEST_LOCATION);
  sceneView.AddView3D(animModel);

  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(animModel.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_EQUALS(animModel.GetAnimationCount(), 2u, TEST_LOCATION);

  DALI_TEST_EQUALS(animModel.GetAnimationName(0u), Dali::String("MoveAndRotate"), TEST_LOCATION);
  DALI_TEST_EQUALS(animModel.GetAnimationName(1u), Dali::String("CubicScale"), TEST_LOCATION);
  DALI_TEST_CHECK(animModel.GetAnimationName(2u).Empty());

  Animation anim0      = animModel.GetAnimation(0u);
  Animation anim0ByStr = animModel.GetAnimation("MoveAndRotate");
  DALI_TEST_CHECK(anim0);
  DALI_TEST_CHECK(anim0 == anim0ByStr);
  DALI_TEST_EQUALS(anim0.GetDuration(), 2.0f, 0.001f, TEST_LOCATION);

  Animation anim1      = animModel.GetAnimation(1u);
  Animation anim1ByStr = animModel.GetAnimation("CubicScale");
  DALI_TEST_CHECK(anim1);
  DALI_TEST_CHECK(anim1 == anim1ByStr);
  DALI_TEST_EQUALS(anim1.GetDuration(), 0.5f, 0.001f, TEST_LOCATION);

  DALI_TEST_CHECK(!animModel.GetAnimation(2u));
  DALI_TEST_CHECK(!animModel.GetAnimation("UnknownAnimation"));

  // Playing the animation updates the animated target node's transform over time.
  ModelNode3D animNode = FindFirstNodeWithPrimitive(animModel);
  DALI_TEST_CHECK(animNode);

  anim0.Play();
  application.SendNotification();
  application.Render(0);
  application.Render(1000); // t = 1.0s (midpoint: translation (5,0,0), step scale (2,2,2))
  application.SendNotification();
  const Vector3 midPos = animNode.GetCurrentProperty<Vector3>(Actor::Property::POSITION);
  DALI_TEST_EQUALS(midPos, Vector3(5.0f, 0.0f, 0.0f), 0.1f, TEST_LOCATION);

  application.Render(1000); // t = 2.0s (end: translation (10,2,0))
  application.SendNotification();
  const Vector3 endPos = animNode.GetCurrentProperty<Vector3>(Actor::Property::POSITION);
  DALI_TEST_EQUALS(endPos, Vector3(10.0f, 2.0f, 0.0f), 0.1f, TEST_LOCATION);

  Model3D uninitialized;
  DALI_TEST_ASSERTION((void)uninitialized.GetAnimationCount(), "Model3D handle is empty");
  DALI_TEST_ASSERTION((void)uninitialized.GetAnimation(0u), "Model3D handle is empty");
  DALI_TEST_ASSERTION((void)uninitialized.GetAnimation("MoveAndRotate"), "Model3D handle is empty");
  DALI_TEST_ASSERTION((void)uninitialized.GetAnimationName(0u), "Model3D handle is empty");
  END_TEST;
}
