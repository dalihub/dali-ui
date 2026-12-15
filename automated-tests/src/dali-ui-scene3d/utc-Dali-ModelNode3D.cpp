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
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/math/vector2.h>
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/math/vector4.h>
#include <dali/public-api/object/property-map.h>
#include <dali/public-api/rendering/geometry.h>
#include <dali/public-api/rendering/vertex-buffer.h>

#include <cstdint>
#include <utility>

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_model_node3d_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_model_node3d_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
Geometry CreateSimpleTriangleGeometry()
{
  struct Vertex
  {
    Vector3 position;
    Vector3 normal;
    Vector2 uv;
  };

  const Vertex vertices[3] = {
    {Vector3(-0.5f, -0.5f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector2(0.0f, 1.0f)},
    {Vector3(0.5f, -0.5f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector2(1.0f, 1.0f)},
    {Vector3(0.0f, 0.5f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector2(0.5f, 0.0f)},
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
} // namespace

int UtcDaliModelNode3DHandleOperationsAndTypeRegistryP(void)
{
  UiTestApplication application;
  ModelNode3D       emptyNode;
  DALI_TEST_CHECK(!emptyNode);

  ModelNode3D node = ModelNode3D::New();
  DALI_TEST_CHECK(node);
  DALI_TEST_CHECK(View3D::DownCast(node) == node);
  DALI_TEST_CHECK(ModelNode3D::DownCast(BaseHandle(node)) == node);
  DALI_TEST_CHECK(ModelNode3D::DownCast(View3D(node)) == node);
  DALI_TEST_CHECK(!ModelNode3D::DownCast(Actor::New()));
  DALI_TEST_CHECK(!ModelNode3D::DownCast(BaseHandle()));

  ModelNode3D copied(node);
  DALI_TEST_CHECK(copied == node);

  ModelNode3D copyAssigned;
  copyAssigned = copied;
  DALI_TEST_CHECK(copyAssigned == node);

  ModelNode3D moved(std::move(copied));
  DALI_TEST_CHECK(moved == node);

  ModelNode3D moveAssigned;
  moveAssigned = std::move(copyAssigned);
  DALI_TEST_CHECK(moveAssigned == node);

  TypeInfo typeInfo = TypeRegistry::Get().GetTypeInfo("ModelNode3D");
  DALI_TEST_CHECK(typeInfo);
  ModelNode3D created = ModelNode3D::DownCast(typeInfo.CreateInstance());
  DALI_TEST_CHECK(created);
  END_TEST;
}

int UtcDaliModelNode3DHierarchyInSceneViewP(void)
{
  UiTestApplication application;
  SceneView         sceneView      = SceneView::New();
  ModelNode3D       rootNode       = ModelNode3D::New();
  ModelNode3D       childNode      = ModelNode3D::New();
  ModelNode3D       grandChildNode = ModelNode3D::New();

  application.GetWindow().Add(sceneView);
  rootNode.SetProperty(Actor::Property::POSITION, Vector3(10.0f, 20.0f, 30.0f));
  childNode.SetProperty(Actor::Property::SCALE, Vector3(0.5f, 0.5f, 0.5f));

  rootNode.Add(childNode);
  childNode.Add(grandChildNode);
  sceneView.AddView3D(rootNode);

  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(childNode.GetParent() == rootNode);
  DALI_TEST_CHECK(grandChildNode.GetParent() == childNode);
  DALI_TEST_CHECK(rootNode.GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE));
  DALI_TEST_CHECK(grandChildNode.GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE));

  rootNode.Remove(childNode);
  DALI_TEST_CHECK(!childNode.GetParent());

  sceneView.RemoveView3D(rootNode);
  DALI_TEST_CHECK(!rootNode.GetParent());
  END_TEST;
}

int UtcDaliModelNode3DPrimitivesManagementP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  ModelNode3D       node      = ModelNode3D::New();
  application.GetWindow().Add(sceneView);
  sceneView.AddView3D(node);

  DALI_TEST_EQUALS(node.GetModelPrimitiveCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!node.GetModelPrimitive(0u));

  // Adding or removing an empty handle should be a safe no-op.
  node.AddModelPrimitive(ModelPrimitive3D());
  DALI_TEST_EQUALS(node.GetModelPrimitiveCount(), 0u, TEST_LOCATION);
  node.RemoveModelPrimitive(ModelPrimitive3D());
  DALI_TEST_EQUALS(node.GetModelPrimitiveCount(), 0u, TEST_LOCATION);

  ModelPrimitive3D prim1 = ModelPrimitive3D::New();
  prim1.SetGeometry(CreateSimpleTriangleGeometry());
  Material3D mat1 = Material3D::New();
  mat1.SetBaseColorFactor(Vector4(1.0f, 0.2f, 0.2f, 1.0f));
  prim1.SetMaterial(mat1);

  ModelPrimitive3D prim2 = ModelPrimitive3D::New();
  prim2.SetGeometry(CreateSimpleTriangleGeometry());
  Material3D mat2 = Material3D::New();
  mat2.SetBaseColorFactor(Vector4(0.2f, 0.8f, 0.4f, 0.7f));
  mat2.SetAlphaMode(Material3D::AlphaMode::BLEND);
  prim2.SetMaterial(mat2);

  node.AddModelPrimitive(prim1);
  DALI_TEST_EQUALS(node.GetModelPrimitiveCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(node.GetModelPrimitive(0u) == prim1);
  DALI_TEST_CHECK(!node.GetModelPrimitive(1u));

  // Duplicate addition of the same primitive must not create a second entry.
  node.AddModelPrimitive(prim1);
  DALI_TEST_EQUALS(node.GetModelPrimitiveCount(), 1u, TEST_LOCATION);

  node.AddModelPrimitive(prim2);
  DALI_TEST_EQUALS(node.GetModelPrimitiveCount(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(node.GetModelPrimitive(0u) == prim1);
  DALI_TEST_CHECK(node.GetModelPrimitive(1u) == prim2);
  DALI_TEST_CHECK(!node.GetModelPrimitive(99u));

  application.SendNotification();
  application.Render();

  // Removing an unattached primitive leaves attached primitives intact.
  ModelPrimitive3D unattached = ModelPrimitive3D::New();
  node.RemoveModelPrimitive(unattached);
  DALI_TEST_EQUALS(node.GetModelPrimitiveCount(), 2u, TEST_LOCATION);

  node.RemoveModelPrimitive(prim1);
  DALI_TEST_EQUALS(node.GetModelPrimitiveCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(node.GetModelPrimitive(0u) == prim2);

  node.RemoveModelPrimitive(prim2);
  DALI_TEST_EQUALS(node.GetModelPrimitiveCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!node.GetModelPrimitive(0u));

  // Destroying a ModelNode3D while primitives remain attached detaches observers cleanly.
  {
    ModelNode3D scopedNode = ModelNode3D::New();
    scopedNode.AddModelPrimitive(prim1);
    DALI_TEST_EQUALS(scopedNode.GetModelPrimitiveCount(), 1u, TEST_LOCATION);
  }
  END_TEST;
}

int UtcDaliModelNode3DUninitializedHandleN(void)
{
  UiTestApplication application;
  ModelNode3D       emptyNode;

  DALI_TEST_ASSERTION((void)emptyNode.GetModelPrimitiveCount(), "ModelNode3D handle is empty");
  END_TEST;
}
