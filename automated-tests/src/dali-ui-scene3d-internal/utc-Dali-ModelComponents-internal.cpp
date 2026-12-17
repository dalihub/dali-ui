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

#include <dali-ui-scene3d/internal/graphics/shader-manager.h>
#include <dali-ui-scene3d/internal/model-components/material3d-impl.h>
#include <dali-ui-scene3d/internal/model-components/model-primitive3d-impl.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/public-api/images/pixel-data.h>
#include <dali/public-api/images/pixel.h>
#include <dali/public-api/math/matrix3.h>
#include <dali/public-api/object/property-map.h>
#include <dali/public-api/rendering/geometry.h>
#include <dali/public-api/rendering/texture.h>
#include <dali/public-api/rendering/vertex-buffer.h>

using namespace Dali;

void utc_dali_model_components_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_model_components_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

int UtcDaliMaterial3DAndPrimitiveInternalP(void)
{
  UiTestApplication application;

  auto internalMaterial = Dali::Ui::Scene3D::Internal::Material3D::New();
  DALI_TEST_CHECK(internalMaterial);
  DALI_TEST_EQUALS(internalMaterial->HasBaseColorTextureTransform(), false, TEST_LOCATION);

  const Matrix3 uvTransform(2.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.25f, 0.5f, 1.0f);
  internalMaterial->SetBaseColorTextureTransform(uvTransform, true);
  DALI_TEST_EQUALS(internalMaterial->HasBaseColorTextureTransform(), true, TEST_LOCATION);
  DALI_TEST_EQUALS(internalMaterial->GetBaseColorTextureTransform(), uvTransform, 0.001f, TEST_LOCATION);

  internalMaterial->SetBaseColorTextureTransform(Matrix3::IDENTITY, false);
  DALI_TEST_EQUALS(internalMaterial->HasBaseColorTextureTransform(), false, TEST_LOCATION);

  auto internalPrimitive = Dali::Ui::Scene3D::Internal::ModelPrimitive3D::New();
  DALI_TEST_CHECK(internalPrimitive);
  DALI_TEST_CHECK(!internalPrimitive->GetRenderer());

  auto shaderManager = Dali::Ui::Scene3D::Internal::ShaderManager::New();
  DALI_TEST_CHECK(shaderManager);

  const Dali::Ui::Scene3D::Internal::ShaderKey plainKey{Dali::Ui::Scene3D::Material3D::AlphaMode::OPAQUE, false, false};
  const Dali::Ui::Scene3D::Internal::ShaderKey texMaskKey{Dali::Ui::Scene3D::Material3D::AlphaMode::MASK, true, true};
  DALI_TEST_CHECK(plainKey == plainKey);
  DALI_TEST_CHECK(plainKey != texMaskKey);

  Dali::Shader plainShader     = shaderManager->ProduceShader(plainKey);
  Dali::Shader plainShaderCopy = shaderManager->ProduceShader(plainKey);
  Dali::Shader texMaskShader   = shaderManager->ProduceShader(texMaskKey);
  DALI_TEST_CHECK(plainShader);
  DALI_TEST_CHECK(plainShader == plainShaderCopy);
  DALI_TEST_CHECK(texMaskShader);
  DALI_TEST_CHECK(texMaskShader != plainShader);

  // Exercise live ModelPrimitive3D attribute, skinning, bone-joint, and VERSION_1_0 blend-shape updates
  Property::Map fmt;
  fmt.Insert("aPosition", Property::VECTOR3);
  VertexBuffer vb       = VertexBuffer::New(fmt);
  const float  verts[9] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
  vb.SetData(verts, 3u);
  Geometry geom = Geometry::New();
  geom.AddVertexBuffer(vb);

  internalPrimitive->SetShaderManager(shaderManager);
  internalPrimitive->SetGeometry(geom);
  internalPrimitive->SetMaterial(Dali::Ui::Scene3D::Material3D::New());
  DALI_TEST_CHECK(internalPrimitive->GetRenderer());

  // Redundant SetSkinned(false, 0u) no-op, then live skinning toggle with live + expired joint actors
  internalPrimitive->SetSkinned(false, 0u);
  Actor liveJoint = Actor::New();
  std::vector<Dali::Ui::Scene3D::Internal::ModelPrimitive3D::SkinJointBinding> bindings(2u);
  bindings[0u].jointActor = WeakHandle<Actor>(liveJoint);
  bindings[1u].jointActor = WeakHandle<Actor>();
  internalPrimitive->SetBoneJoints(std::move(bindings));
  internalPrimitive->SetSkinned(true, 1u);
  internalPrimitive->SetSkinned(false, 0u);

  // Live SetBlendShapeConfig with VERSION_1_0 per-target unnormalizeFactors and SetMeshAttributes toggle
  uint8_t*  texBytes = new uint8_t[12u]{};
  PixelData pd       = PixelData::New(texBytes, 12u, 1u, 1u, Pixel::RGB32F, PixelData::DELETE_ARRAY);
  Texture   morphTex = Texture::New(TextureType::TEXTURE_2D, Pixel::RGB32F, 1u, 1u);
  morphTex.Upload(pd);

  Dali::Ui::Scene3D::Internal::ModelPrimitive3D::BlendShapeConfig bsCfg;
  bsCfg.texture             = morphTex;
  bsCfg.numberOfBlendShapes = 2u;
  bsCfg.componentSize       = 3u;
  bsCfg.components          = 1;
  bsCfg.version             = Dali::Ui::Scene3D::Loader::BlendShapeVersion::VERSION_1_0;
  bsCfg.unnormalizeFactors  = {1.5f, 2.5f};
  bsCfg.hasPositions        = true;
  internalPrimitive->SetBlendShapeConfig(std::move(bsCfg));
  internalPrimitive->SetMeshAttributes(true, false, false);

  DALI_TEST_CHECK(internalPrimitive->GetRenderer().GetPropertyIndex("uBlendShapeUnnormalizeFactor[0]") != Property::INVALID_INDEX);
  DALI_TEST_CHECK(internalPrimitive->GetRenderer().GetPropertyIndex("uBlendShapeUnnormalizeFactor[1]") != Property::INVALID_INDEX);
  END_TEST;
}
