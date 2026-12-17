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
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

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
constexpr const char* SKINNED_MORPH_GLTF_URL    = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/skinned-morph-quantized.gltf";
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

class BinaryChunkBuilder
{
public:
  uint32_t AppendBytes(const void* src, size_t byteLen, size_t align = 4u)
  {
    while(mBytes.size() % align != 0u)
    {
      mBytes.push_back(0u);
    }
    const uint32_t offset = static_cast<uint32_t>(mBytes.size());
    const auto*    ptr    = static_cast<const uint8_t*>(src);
    mBytes.insert(mBytes.end(), ptr, ptr + byteLen);
    return offset;
  }

  const std::vector<uint8_t>& Finalize()
  {
    while(mBytes.size() % 4u != 0u)
    {
      mBytes.push_back(0u);
    }
    return mBytes;
  }

private:
  std::vector<uint8_t> mBytes;
};

void WriteSyntheticGlb(const std::string& path, std::string jsonChunk, const std::vector<uint8_t>& binChunk)
{
  while(jsonChunk.size() % 4u != 0u)
  {
    jsonChunk.push_back(' ');
  }

  std::vector<uint8_t> glb;
  auto                 appendU32 = [&glb](uint32_t v)
  {
    const uint8_t b[4] = {
      static_cast<uint8_t>(v & 0xFFu),
      static_cast<uint8_t>((v >> 8u) & 0xFFu),
      static_cast<uint8_t>((v >> 16u) & 0xFFu),
      static_cast<uint8_t>((v >> 24u) & 0xFFu)};
    glb.insert(glb.end(), b, b + 4);
  };

  const uint32_t binHeaderAndData = binChunk.empty() ? 0u : (8u + static_cast<uint32_t>(binChunk.size()));
  const uint32_t totalLen         = 12u + 8u + static_cast<uint32_t>(jsonChunk.size()) + binHeaderAndData;

  appendU32(0x46546C67u);
  appendU32(2u);
  appendU32(totalLen);
  appendU32(static_cast<uint32_t>(jsonChunk.size()));
  appendU32(0x4E4F534Au);
  glb.insert(glb.end(), jsonChunk.begin(), jsonChunk.end());

  if(!binChunk.empty())
  {
    appendU32(static_cast<uint32_t>(binChunk.size()));
    appendU32(0x004E4942u);
    glb.insert(glb.end(), binChunk.begin(), binChunk.end());
  }

  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out.write(reinterpret_cast<const char*>(glb.data()), static_cast<std::streamsize>(glb.size()));
}

ModelNode3D FindNodeByName(Actor root, const Dali::String& targetName)
{
  if(!root)
  {
    return ModelNode3D();
  }
  if(root.GetProperty<Dali::String>(Actor::Property::NAME) == targetName)
  {
    return ModelNode3D::DownCast(root);
  }
  const uint32_t count = root.GetChildCount();
  for(uint32_t i = 0u; i < count; ++i)
  {
    ModelNode3D found = FindNodeByName(root.GetChildAt(i), targetName);
    if(found)
    {
      return found;
    }
  }
  return ModelNode3D();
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

int UtcDaliModel3DSkeletalSkinningAndJointAnimationP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  sceneView.SetProperty(Actor::Property::SIZE, Vector2(400.0f, 400.0f));
  application.GetWindow().Add(sceneView);

  const Vector3  positions[3] = {Vector3(-1.0f, 0.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 2.0f, 0.0f)};
  const Vector3  normals[3]   = {Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, 1.0f)};
  const Vector4  tangents[3]  = {Vector4(1.0f, 0.0f, 0.0f, 1.0f), Vector4(1.0f, 0.0f, 0.0f, 1.0f), Vector4(1.0f, 0.0f, 0.0f, 1.0f)};
  const Vector2  uvs[3]       = {Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(0.5f, 1.0f)};
  const uint8_t  joints0[12]  = {0u, 1u, 0u, 0u, 1u, 0u, 0u, 0u, 0u, 1u, 0u, 0u};
  const uint8_t  weights0[12] = {255u, 0u, 0u, 0u, 128u, 127u, 0u, 0u, 0u, 255u, 0u, 0u};
  const uint16_t joints1[12]  = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
  const float    weights1[12] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
  const float    ibms[32]     = {
    1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
    1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f};
  const float   animTimes[2] = {0.0f, 1.0f};
  const Vector3 animTrans[2] = {Vector3(1.0f, 0.0f, 0.0f), Vector3(5.0f, 3.0f, 0.0f)};

  BinaryChunkBuilder bin;
  const uint32_t     posOff   = bin.AppendBytes(positions, sizeof(positions));
  const uint32_t     normOff  = bin.AppendBytes(normals, sizeof(normals));
  const uint32_t     tanOff   = bin.AppendBytes(tangents, sizeof(tangents));
  const uint32_t     uvOff    = bin.AppendBytes(uvs, sizeof(uvs));
  const uint32_t     j0Off    = bin.AppendBytes(joints0, sizeof(joints0));
  const uint32_t     w0Off    = bin.AppendBytes(weights0, sizeof(weights0));
  const uint32_t     j1Off    = bin.AppendBytes(joints1, sizeof(joints1));
  const uint32_t     w1Off    = bin.AppendBytes(weights1, sizeof(weights1));
  const uint32_t     ibmOff   = bin.AppendBytes(ibms, sizeof(ibms));
  const uint32_t     timeOff  = bin.AppendBytes(animTimes, sizeof(animTimes));
  const uint32_t     transOff = bin.AppendBytes(animTrans, sizeof(animTrans));
  const auto&        binBytes = bin.Finalize();

  const std::string json =
    R"({"asset":{"version":"2.0"},"buffers":[{"byteLength":)" + std::to_string(binBytes.size()) + R"(}],)"
                                                                                                  R"("bufferViews":[)"
                                                                                                  R"({"buffer":0,"byteOffset":)" +
    std::to_string(posOff) + R"(,"byteLength":36},)"
                             R"({"buffer":0,"byteOffset":)" +
    std::to_string(normOff) + R"(,"byteLength":36},)"
                              R"({"buffer":0,"byteOffset":)" +
    std::to_string(tanOff) + R"(,"byteLength":48},)"
                             R"({"buffer":0,"byteOffset":)" +
    std::to_string(uvOff) + R"(,"byteLength":24},)"
                            R"({"buffer":0,"byteOffset":)" +
    std::to_string(j0Off) + R"(,"byteLength":12},)"
                            R"({"buffer":0,"byteOffset":)" +
    std::to_string(w0Off) + R"(,"byteLength":12},)"
                            R"({"buffer":0,"byteOffset":)" +
    std::to_string(j1Off) + R"(,"byteLength":24},)"
                            R"({"buffer":0,"byteOffset":)" +
    std::to_string(w1Off) + R"(,"byteLength":48},)"
                            R"({"buffer":0,"byteOffset":)" +
    std::to_string(ibmOff) + R"(,"byteLength":128},)"
                             R"({"buffer":0,"byteOffset":)" +
    std::to_string(timeOff) + R"(,"byteLength":8},)"
                              R"({"buffer":0,"byteOffset":)" +
    std::to_string(transOff) + R"(,"byteLength":24}],)"
                               R"("accessors":[)"
                               R"({"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},)"
                               R"({"bufferView":1,"componentType":5126,"count":3,"type":"VEC3"},)"
                               R"({"bufferView":2,"componentType":5126,"count":3,"type":"VEC4"},)"
                               R"({"bufferView":3,"componentType":5126,"count":3,"type":"VEC2"},)"
                               R"({"bufferView":4,"componentType":5121,"count":3,"type":"VEC4"},)"
                               R"({"bufferView":5,"componentType":5121,"count":3,"type":"VEC4","normalized":true},)"
                               R"({"bufferView":6,"componentType":5123,"count":3,"type":"VEC4"},)"
                               R"({"bufferView":7,"componentType":5126,"count":3,"type":"VEC4"},)"
                               R"({"bufferView":8,"componentType":5126,"count":2,"type":"MAT4"},)"
                               R"({"bufferView":9,"componentType":5126,"count":2,"type":"SCALAR"},)"
                               R"({"bufferView":10,"componentType":5126,"count":2,"type":"VEC3"}],)"
                               R"("meshes":[)"
                               R"({"primitives":[{"attributes":{"POSITION":0,"NORMAL":1,"TANGENT":2,"TEXCOORD_0":3,"JOINTS_0":4,"WEIGHTS_0":5,"JOINTS_1":6,"WEIGHTS_1":7}}]},)"
                               R"({"primitives":[{"attributes":{"POSITION":0,"NORMAL":1,"TANGENT":2,"TEXCOORD_0":3,"JOINTS_0":4,"WEIGHTS_0":5}}]}],)"
                               R"("nodes":[)"
                               R"({"name":"MultiJointMesh","mesh":0,"skin":0},)"
                               R"({"name":"SingleJointMesh","mesh":1,"skin":0},)"
                               R"({"name":"RootJoint","children":[3]},)"
                               R"({"name":"ChildJoint","translation":[1.0,0.0,0.0]}],)"
                               R"("skins":[{"inverseBindMatrices":8,"skeleton":2,"joints":[2,3]}],)"
                               R"("animations":[{"name":"JointMove","samplers":[{"input":9,"interpolation":"LINEAR","output":10}],"channels":[{"sampler":0,"target":{"node":3,"path":"translation"}}]}],)"
                               R"("scene":0,"scenes":[{"nodes":[0,1,2]}]})";

  const std::string tmpSkinGlb = (std::filesystem::temp_directory_path() / "dali_scene3d_utc_skinning.glb").string();
  WriteSyntheticGlb(tmpSkinGlb, json, binBytes);

  Model3D model = Model3D::New(tmpSkinGlb.c_str());
  sceneView.AddView3D(model);
  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);

  ModelNode3D multiNode  = FindNodeByName(model, "MultiJointMesh");
  ModelNode3D singleNode = FindNodeByName(model, "SingleJointMesh");
  DALI_TEST_CHECK(multiNode);
  DALI_TEST_CHECK(singleNode);
  DALI_TEST_EQUALS(multiNode.GetRendererCount(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(singleNode.GetRendererCount(), 1u, TEST_LOCATION);

  Renderer multiRenderer  = multiNode.GetRendererAt(0u);
  Renderer singleRenderer = singleNode.GetRendererAt(0u);
  DALI_TEST_CHECK(multiRenderer);
  DALI_TEST_CHECK(singleRenderer);
  // Multi-set skinning (JOINTS_0..1 / WEIGHTS_0..1) produces a distinct shader from single-set skinning.
  DALI_TEST_CHECK(multiRenderer.GetShader() != singleRenderer.GetShader());

  Property::Index bone0Idx = multiRenderer.GetPropertyIndex("uBone[0]");
  Property::Index bone1Idx = multiRenderer.GetPropertyIndex("uBone[1]");
  DALI_TEST_CHECK(bone0Idx != Property::INVALID_INDEX);
  DALI_TEST_CHECK(bone1Idx != Property::INVALID_INDEX);

  application.SendNotification();
  application.Render(0);
  const Matrix bone1Start = multiRenderer.GetCurrentProperty<Matrix>(bone1Idx);

  Animation jointAnim = model.GetAnimation("JointMove");
  DALI_TEST_CHECK(jointAnim);
  jointAnim.Play();
  application.SendNotification();
  application.Render(0);
  application.Render(1000);
  application.SendNotification();

  const Matrix bone1End = multiRenderer.GetCurrentProperty<Matrix>(bone1Idx);
  DALI_TEST_CHECK(bone1End != bone1Start);
  DALI_TEST_CHECK(std::abs(bone1End.GetTranslation3().x - bone1Start.GetTranslation3().x) > 0.5f);

  std::remove(tmpSkinGlb.c_str());
  END_TEST;
}

int UtcDaliModel3DMorphTargetsDenseSparseAndWeightAnimationP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  sceneView.SetProperty(Actor::Property::SIZE, Vector2(400.0f, 400.0f));
  application.GetWindow().Add(sceneView);

  const Vector3  positions[3]     = {Vector3(-1.0f, -1.0f, 0.0f), Vector3(1.0f, -1.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f)};
  const Vector3  normals[3]       = {Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, 1.0f)};
  const Vector4  tangents[3]      = {Vector4(1.0f, 0.0f, 0.0f, 1.0f), Vector4(1.0f, 0.0f, 0.0f, 1.0f), Vector4(1.0f, 0.0f, 0.0f, 1.0f)};
  const Vector3  deltaPos0[3]     = {Vector3::ZERO, Vector3::ZERO, Vector3(0.0f, 1.5f, 0.0f)};
  const int8_t   deltaNorm0[9]    = {0, 0, 0, 0, 0, 0, 0, 127, 0};
  const Vector3  deltaTan0[3]     = {Vector3::ZERO, Vector3::ZERO, Vector3(0.0f, 0.5f, 0.0f)};
  const uint16_t sparseIndices[1] = {2u};
  const Vector3  sparseValues[1]  = {Vector3(2.0f, 0.0f, 0.0f)};
  const float    animTimes[2]     = {0.0f, 1.0f};
  const float    weightsLinear[4] = {0.0f, 1.0f, 1.0f, 0.2f};
  const float    weightsStep[4]   = {0.3f, 0.7f, 0.9f, 0.1f};

  BinaryChunkBuilder bin;
  const uint32_t     posOff    = bin.AppendBytes(positions, sizeof(positions));
  const uint32_t     normOff   = bin.AppendBytes(normals, sizeof(normals));
  const uint32_t     tanOff    = bin.AppendBytes(tangents, sizeof(tangents));
  const uint32_t     dPos0Off  = bin.AppendBytes(deltaPos0, sizeof(deltaPos0));
  const uint32_t     dNorm0Off = bin.AppendBytes(deltaNorm0, sizeof(deltaNorm0));
  const uint32_t     dTan0Off  = bin.AppendBytes(deltaTan0, sizeof(deltaTan0));
  const uint32_t     spIdxOff  = bin.AppendBytes(sparseIndices, sizeof(sparseIndices));
  const uint32_t     spValOff  = bin.AppendBytes(sparseValues, sizeof(sparseValues));
  const uint32_t     timeOff   = bin.AppendBytes(animTimes, sizeof(animTimes));
  const uint32_t     wLinOff   = bin.AppendBytes(weightsLinear, sizeof(weightsLinear));
  const uint32_t     wStepOff  = bin.AppendBytes(weightsStep, sizeof(weightsStep));
  const auto&        binBytes  = bin.Finalize();

  const std::string json =
    R"({"asset":{"version":"2.0"},"extensionsUsed":["KHR_mesh_quantization"],"buffers":[{"byteLength":)" + std::to_string(binBytes.size()) + R"(}],)"
                                                                                                                                             R"("bufferViews":[)"
                                                                                                                                             R"({"buffer":0,"byteOffset":)" +
    std::to_string(posOff) + R"(,"byteLength":36},)"
                             R"({"buffer":0,"byteOffset":)" +
    std::to_string(normOff) + R"(,"byteLength":36},)"
                              R"({"buffer":0,"byteOffset":)" +
    std::to_string(tanOff) + R"(,"byteLength":48},)"
                             R"({"buffer":0,"byteOffset":)" +
    std::to_string(dPos0Off) + R"(,"byteLength":36},)"
                               R"({"buffer":0,"byteOffset":)" +
    std::to_string(dNorm0Off) + R"(,"byteLength":9},)"
                                R"({"buffer":0,"byteOffset":)" +
    std::to_string(dTan0Off) + R"(,"byteLength":36},)"
                               R"({"buffer":0,"byteOffset":)" +
    std::to_string(spIdxOff) + R"(,"byteLength":2},)"
                               R"({"buffer":0,"byteOffset":)" +
    std::to_string(spValOff) + R"(,"byteLength":12},)"
                               R"({"buffer":0,"byteOffset":)" +
    std::to_string(timeOff) + R"(,"byteLength":8},)"
                              R"({"buffer":0,"byteOffset":)" +
    std::to_string(wLinOff) + R"(,"byteLength":16},)"
                              R"({"buffer":0,"byteOffset":)" +
    std::to_string(wStepOff) + R"(,"byteLength":16}],)"
                               R"("accessors":[)"
                               R"({"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},)"
                               R"({"bufferView":1,"componentType":5126,"count":3,"type":"VEC3"},)"
                               R"({"bufferView":2,"componentType":5126,"count":3,"type":"VEC4"},)"
                               R"({"bufferView":3,"componentType":5126,"count":3,"type":"VEC3"},)"
                               R"({"bufferView":4,"componentType":5120,"count":3,"type":"VEC3","normalized":true},)"
                               R"({"bufferView":5,"componentType":5126,"count":3,"type":"VEC3"},)"
                               R"({"componentType":5126,"count":3,"type":"VEC3","sparse":{"count":1,"indices":{"bufferView":6,"componentType":5123},"values":{"bufferView":7}}},)"
                               R"({"bufferView":8,"componentType":5126,"count":2,"type":"SCALAR"},)"
                               R"({"bufferView":9,"componentType":5126,"count":4,"type":"SCALAR"},)"
                               R"({"bufferView":10,"componentType":5126,"count":4,"type":"SCALAR"}],)"
                               R"("meshes":[{"weights":[0.25,0.5],"extras":{"targetNames":["Smile","SparseShift"]},"primitives":[{)"
                               R"("attributes":{"POSITION":0,"NORMAL":1,"TANGENT":2},)"
                               R"("targets":[{"POSITION":3,"NORMAL":4,"TANGENT":5},{"POSITION":6}]}]}],)"
                               R"("nodes":[{"name":"MorphMeshNode","mesh":0,"weights":[0.1,0.8]}],)"
                               R"("animations":[)"
                               R"({"name":"MorphLinear","samplers":[{"input":7,"interpolation":"LINEAR","output":8}],"channels":[{"sampler":0,"target":{"node":0,"path":"weights"}}]},)"
                               R"({"name":"MorphStep","samplers":[{"input":7,"interpolation":"STEP","output":9}],"channels":[{"sampler":0,"target":{"node":0,"path":"weights"}}]}],)"
                               R"("scene":0,"scenes":[{"nodes":[0]}]})";

  const std::string tmpMorphGlb = (std::filesystem::temp_directory_path() / "dali_scene3d_utc_morph.glb").string();
  WriteSyntheticGlb(tmpMorphGlb, json, binBytes);

  Model3D model = Model3D::New(tmpMorphGlb.c_str());
  sceneView.AddView3D(model);
  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);

  ModelNode3D morphNode = FindNodeByName(model, "MorphMeshNode");
  DALI_TEST_CHECK(morphNode);

  // Node weights [0.1, 0.8] override mesh weights [0.25, 0.5]
  Property::Index w0Idx = morphNode.GetPropertyIndex("uBlendShapeWeight[0]");
  Property::Index w1Idx = morphNode.GetPropertyIndex("uBlendShapeWeight[1]");
  DALI_TEST_CHECK(w0Idx != Property::INVALID_INDEX);
  DALI_TEST_CHECK(w1Idx != Property::INVALID_INDEX);
  DALI_TEST_EQUALS(morphNode.GetProperty<float>(w0Idx), 0.1f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(morphNode.GetProperty<float>(w1Idx), 0.8f, 0.001f, TEST_LOCATION);

  DALI_TEST_EQUALS(morphNode.GetRendererCount(), 1u, TEST_LOCATION);
  Renderer renderer = morphNode.GetRendererAt(0u);
  DALI_TEST_CHECK(renderer);

  Property::Index numShapesIdx = renderer.GetPropertyIndex("uNumberOfBlendShapes");
  Property::Index compSizeIdx  = renderer.GetPropertyIndex("uBlendShapeComponentSize");
  Property::Index unnormIdx    = renderer.GetPropertyIndex("uBlendShapeUnnormalizeFactor");
  Property::Index compMaskIdx  = renderer.GetPropertyIndex("blendShapeComponents");
  DALI_TEST_CHECK(numShapesIdx != Property::INVALID_INDEX);
  DALI_TEST_CHECK(compSizeIdx != Property::INVALID_INDEX);
  DALI_TEST_CHECK(unnormIdx != Property::INVALID_INDEX);
  DALI_TEST_CHECK(compMaskIdx != Property::INVALID_INDEX);
  DALI_TEST_EQUALS(renderer.GetProperty<int32_t>(numShapesIdx), 2, TEST_LOCATION);
  DALI_TEST_EQUALS(renderer.GetProperty<int32_t>(compSizeIdx), 3, TEST_LOCATION);
  // Sparse target 1 has max delta 2.0 (> dense target 0 max delta 1.5), so unnormalizeFactor = 2.0 * 2.0 = 4.0f
  DALI_TEST_EQUALS(renderer.GetProperty<float>(unnormIdx), 4.0f, 0.01f, TEST_LOCATION);
  DALI_TEST_EQUALS(renderer.GetProperty<int32_t>(compMaskIdx), 7, TEST_LOCATION);

  // sBlendShapeGeometry is bound at TextureSet slot 0 ahead of the 3 IBL textures
  TextureSet texSet = renderer.GetTextures();
  DALI_TEST_CHECK(texSet);
  DALI_TEST_EQUALS(texSet.GetTextureCount(), 4u, TEST_LOCATION);
  DALI_TEST_CHECK(texSet.GetTexture(0u));

  // Verify LINEAR weights animation
  Animation linearAnim = model.GetAnimation("MorphLinear");
  DALI_TEST_CHECK(linearAnim);
  linearAnim.Play();
  application.SendNotification();
  application.Render(0);
  application.Render(500);
  application.SendNotification();
  DALI_TEST_EQUALS(morphNode.GetCurrentProperty<float>(w0Idx), 0.5f, 0.05f, TEST_LOCATION);
  DALI_TEST_EQUALS(morphNode.GetCurrentProperty<float>(w1Idx), 0.6f, 0.05f, TEST_LOCATION);

  application.Render(500);
  application.SendNotification();
  DALI_TEST_EQUALS(morphNode.GetCurrentProperty<float>(w0Idx), 1.0f, 0.05f, TEST_LOCATION);
  DALI_TEST_EQUALS(morphNode.GetCurrentProperty<float>(w1Idx), 0.2f, 0.05f, TEST_LOCATION);

  // Verify STEP weights animation
  Animation stepAnim = model.GetAnimation("MorphStep");
  DALI_TEST_CHECK(stepAnim);
  stepAnim.Play();
  application.SendNotification();
  application.Render(0);
  application.Render(500);
  application.SendNotification();
  DALI_TEST_EQUALS(morphNode.GetCurrentProperty<float>(w0Idx), 0.3f, 0.05f, TEST_LOCATION);
  DALI_TEST_EQUALS(morphNode.GetCurrentProperty<float>(w1Idx), 0.7f, 0.05f, TEST_LOCATION);

  application.Render(500);
  application.SendNotification();
  DALI_TEST_EQUALS(morphNode.GetCurrentProperty<float>(w0Idx), 0.9f, 0.05f, TEST_LOCATION);
  DALI_TEST_EQUALS(morphNode.GetCurrentProperty<float>(w1Idx), 0.1f, 0.05f, TEST_LOCATION);

  std::remove(tmpMorphGlb.c_str());
  END_TEST;
}

int UtcDaliModel3DQuantizedSkinnedMorphGltfP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  sceneView.SetProperty(Actor::Property::SIZE, Vector2(400.0f, 400.0f));
  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(SKINNED_MORPH_GLTF_URL, TEST_RESOURCE_DIR);
  sceneView.AddView3D(model);
  DALI_TEST_CHECK(PumpAsyncLoad(application, 1));
  DALI_TEST_EQUALS(model.GetResourceStatus(), Model3D::ResourceStatus::READY, TEST_LOCATION);

  ModelNode3D morphSkinnedNode = FindNodeByName(model, "QuantMorphSkinnedNode");
  DALI_TEST_CHECK(morphSkinnedNode);
  DALI_TEST_EQUALS(morphSkinnedNode.GetRendererCount(), 2u, TEST_LOCATION);

  Property::Index w0Idx = morphSkinnedNode.GetPropertyIndex("uBlendShapeWeight[0]");
  Property::Index w1Idx = morphSkinnedNode.GetPropertyIndex("uBlendShapeWeight[1]");
  DALI_TEST_CHECK(w0Idx != Property::INVALID_INDEX);
  DALI_TEST_CHECK(w1Idx != Property::INVALID_INDEX);
  DALI_TEST_EQUALS(morphSkinnedNode.GetProperty<float>(w0Idx), 0.25f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(morphSkinnedNode.GetProperty<float>(w1Idx), 0.5f, 0.001f, TEST_LOCATION);

  Animation anim = model.GetAnimation("QuantizedSparseClip");
  DALI_TEST_CHECK(anim);
  anim.Play();
  application.SendNotification();
  application.Render(0);
  application.Render(1000);
  application.SendNotification();

  DALI_TEST_EQUALS(morphSkinnedNode.GetCurrentProperty<float>(w0Idx), 1.0f, 0.05f, TEST_LOCATION);
  END_TEST;
}
