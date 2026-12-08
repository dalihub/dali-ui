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
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/images/pixel-data.h>
#include <dali/public-api/images/pixel.h>
#include <dali/public-api/math/vector2.h>
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/math/vector4.h>
#include <dali/public-api/object/property-map.h>
#include <dali/public-api/rendering/geometry.h>
#include <dali/public-api/rendering/sampler.h>
#include <dali/public-api/rendering/sampling.h>
#include <dali/public-api/rendering/texture.h>
#include <dali/public-api/rendering/vertex-buffer.h>

#include <cstdint>
#include <utility>

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_model_primitive3d_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_model_primitive3d_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
Geometry CreateTriangleGeometry(float halfExtent)
{
  struct Vertex
  {
    Vector3 position;
    Vector3 normal;
    Vector2 uv;
  };

  const Vertex vertices[3] = {
    {Vector3(-halfExtent, -halfExtent, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector2(0.0f, 1.0f)},
    {Vector3(halfExtent, -halfExtent, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector2(1.0f, 1.0f)},
    {Vector3(0.0f, halfExtent, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector2(0.5f, 0.0f)},
  };

  Property::Map format;
  format["aPosition"] = Property::VECTOR3;
  format["aNormal"]   = Property::VECTOR3;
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

Texture CreateTestTexture()
{
  auto*     pixels    = new uint8_t[2u * 2u * 4u]{255u, 128u, 64u, 255u, 64u, 255u, 128u, 255u, 128u, 64u, 255u, 255u, 255u, 255u, 255u, 255u};
  PixelData pixelData = PixelData::New(pixels, 2u * 2u * 4u, 2u, 2u, Pixel::RGBA8888, PixelData::DELETE_ARRAY);
  Texture   texture   = Texture::New(TextureType::TEXTURE_2D, Pixel::RGBA8888, 2u, 2u);
  texture.Upload(pixelData);
  return texture;
}
} // namespace

int UtcDaliModelPrimitive3DHandleOperationsAndTypeRegistryP(void)
{
  UiTestApplication application;
  ModelPrimitive3D  emptyPrimitive;
  DALI_TEST_CHECK(!emptyPrimitive);

  ModelPrimitive3D primitive = ModelPrimitive3D::New();
  DALI_TEST_CHECK(primitive);
  DALI_TEST_CHECK(ModelPrimitive3D::DownCast(BaseHandle(primitive)) == primitive);
  DALI_TEST_CHECK(!ModelPrimitive3D::DownCast(Actor::New()));
  DALI_TEST_CHECK(!ModelPrimitive3D::DownCast(BaseHandle()));

  ModelPrimitive3D copied(primitive);
  DALI_TEST_CHECK(copied == primitive);

  ModelPrimitive3D copyAssigned;
  copyAssigned = copied;
  DALI_TEST_CHECK(copyAssigned == primitive);

  ModelPrimitive3D moved(std::move(copied));
  DALI_TEST_CHECK(moved == primitive);

  ModelPrimitive3D moveAssigned;
  moveAssigned = std::move(copyAssigned);
  DALI_TEST_CHECK(moveAssigned == primitive);

  TypeInfo typeInfo = TypeRegistry::Get().GetTypeInfo("ModelPrimitive3D");
  DALI_TEST_CHECK(typeInfo);
  ModelPrimitive3D created = ModelPrimitive3D::DownCast(typeInfo.CreateInstance());
  DALI_TEST_CHECK(created);
  END_TEST;
}

int UtcDaliModelPrimitive3DGeometryAndMaterialP(void)
{
  UiTestApplication application;
  ModelPrimitive3D  primitive = ModelPrimitive3D::New();

  DALI_TEST_CHECK(!primitive.GetGeometry());
  DALI_TEST_CHECK(!primitive.GetMaterial());

  Geometry geometry1 = CreateTriangleGeometry(1.0f);
  Geometry geometry2 = CreateTriangleGeometry(2.0f);

  primitive.SetGeometry(geometry1);
  DALI_TEST_CHECK(primitive.GetGeometry() == geometry1);
  primitive.SetGeometry(geometry1);
  DALI_TEST_CHECK(primitive.GetGeometry() == geometry1);

  primitive.SetGeometry(geometry2);
  DALI_TEST_CHECK(primitive.GetGeometry() == geometry2);

  primitive.SetGeometry(Geometry());
  DALI_TEST_CHECK(!primitive.GetGeometry());

  Material3D material1 = Material3D::New();
  Material3D material2 = Material3D::New();
  material1.SetBaseColorFactor(Vector4(1.0f, 0.0f, 0.0f, 1.0f));
  material2.SetBaseColorFactor(Vector4(0.0f, 1.0f, 0.0f, 1.0f));

  primitive.SetMaterial(material1);
  DALI_TEST_CHECK(primitive.GetMaterial() == material1);
  primitive.SetMaterial(material1);
  DALI_TEST_CHECK(primitive.GetMaterial() == material1);

  primitive.SetMaterial(material2);
  DALI_TEST_CHECK(primitive.GetMaterial() == material2);

  primitive.SetMaterial(Material3D());
  DALI_TEST_CHECK(!primitive.GetMaterial());
  END_TEST;
}

int UtcDaliModelPrimitive3DLiveMaterialModificationInSceneViewP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  ModelNode3D       node      = ModelNode3D::New();
  ModelPrimitive3D  primitive = ModelPrimitive3D::New();
  Material3D        material  = Material3D::New();
  Geometry          geometry1 = CreateTriangleGeometry(10.0f);
  Geometry          geometry2 = CreateTriangleGeometry(20.0f);

  application.GetWindow().Add(sceneView);
  sceneView.AddView3D(node);

  primitive.SetGeometry(geometry1);
  primitive.SetMaterial(material);
  node.AddModelPrimitive(primitive);

  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(node.GetRendererCount(), 1u, TEST_LOCATION);

  // Mutate material properties live while attached to ModelNode3D in SceneView.
  Texture texture = CreateTestTexture();
  Sampler sampler = Sampler::New();
  sampler.SetFilterMode(FilterMode::LINEAR, FilterMode::LINEAR);
  sampler.SetWrapMode(WrapMode::REPEAT, WrapMode::REPEAT);

  material.SetBaseColorFactor(Vector4(0.4f, 0.6f, 0.9f, 0.75f));
  material.SetBaseColorTexture(texture);
  material.SetBaseColorSampler(sampler);
  material.SetDoubleSidedEnabled(true);
  material.SetAlphaMode(Material3D::AlphaMode::MASK);
  material.SetAlphaCutoff(0.35f);

  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(node.GetRendererCount(), 1u, TEST_LOCATION);

  material.SetAlphaMode(Material3D::AlphaMode::BLEND);
  application.SendNotification();
  application.Render();

  // Replace geometry and material while attached, then clear geometry/material.
  Material3D replacementMaterial = Material3D::New();
  replacementMaterial.SetBaseColorFactor(Vector4(0.9f, 0.5f, 0.2f, 1.0f));
  primitive.SetGeometry(geometry2);
  primitive.SetMaterial(replacementMaterial);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(node.GetRendererCount(), 1u, TEST_LOCATION);

  primitive.SetGeometry(Geometry());
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(node.GetRendererCount(), 0u, TEST_LOCATION);

  primitive.SetGeometry(geometry1);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(node.GetRendererCount(), 1u, TEST_LOCATION);

  primitive.SetMaterial(Material3D());
  application.SendNotification();
  application.Render();
  END_TEST;
}

int UtcDaliModelPrimitive3DUninitializedHandleN(void)
{
  UiTestApplication application;
  ModelPrimitive3D  emptyPrimitive;

  DALI_TEST_ASSERTION((void)emptyPrimitive.GetGeometry(), "ModelPrimitive3D handle is empty");
  END_TEST;
}
