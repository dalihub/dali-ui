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
#include <dali/public-api/math/matrix3.h>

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
  END_TEST;
}
