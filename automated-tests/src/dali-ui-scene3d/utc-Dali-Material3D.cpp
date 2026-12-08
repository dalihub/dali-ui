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
#include <dali-ui-test-suite-utils.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/images/pixel-data.h>
#include <dali/public-api/images/pixel.h>
#include <dali/public-api/math/vector4.h>
#include <dali/public-api/rendering/sampler.h>
#include <dali/public-api/rendering/sampling.h>
#include <dali/public-api/rendering/texture.h>

#include <cstdint>
#include <utility>

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_material3d_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_material3d_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
Texture CreateSolidTexture(uint32_t width, uint32_t height)
{
  const uint32_t byteCount = width * height * 4u;
  auto*          buffer    = new uint8_t[byteCount];
  for(uint32_t i = 0u; i < byteCount; ++i)
  {
    buffer[i] = 200u;
  }
  PixelData pixelData = PixelData::New(buffer, byteCount, width, height, Pixel::RGBA8888, PixelData::DELETE_ARRAY);
  Texture   texture   = Texture::New(TextureType::TEXTURE_2D, Pixel::RGBA8888, width, height);
  texture.Upload(pixelData);
  return texture;
}
} // namespace

int UtcDaliMaterial3DHandleOperationsAndTypeRegistryP(void)
{
  UiTestApplication application;
  Material3D        emptyMaterial;
  DALI_TEST_CHECK(!emptyMaterial);

  Material3D material = Material3D::New();
  DALI_TEST_CHECK(material);
  DALI_TEST_CHECK(Material3D::DownCast(BaseHandle(material)) == material);
  DALI_TEST_CHECK(!Material3D::DownCast(Actor::New()));
  DALI_TEST_CHECK(!Material3D::DownCast(BaseHandle()));

  Material3D copied(material);
  DALI_TEST_CHECK(copied == material);

  Material3D copyAssigned;
  copyAssigned = copied;
  DALI_TEST_CHECK(copyAssigned == material);

  Material3D moved(std::move(copied));
  DALI_TEST_CHECK(moved == material);

  Material3D moveAssigned;
  moveAssigned = std::move(copyAssigned);
  DALI_TEST_CHECK(moveAssigned == material);

  TypeInfo typeInfo = TypeRegistry::Get().GetTypeInfo("Material3D");
  DALI_TEST_CHECK(typeInfo);
  Material3D created = Material3D::DownCast(typeInfo.CreateInstance());
  DALI_TEST_CHECK(created);
  END_TEST;
}

int UtcDaliMaterial3DBaseColorFactorP(void)
{
  UiTestApplication application;
  Material3D        material = Material3D::New();

  DALI_TEST_EQUALS(material.GetBaseColorFactor(), Vector4::ONE, TEST_LOCATION);

  const Vector4 customColor(0.25f, 0.5f, 0.75f, 0.9f);
  material.SetBaseColorFactor(customColor);
  DALI_TEST_EQUALS(material.GetBaseColorFactor(), customColor, TEST_LOCATION);

  // Repeat identical value to exercise idempotent early-return path if present.
  material.SetBaseColorFactor(customColor);
  DALI_TEST_EQUALS(material.GetBaseColorFactor(), customColor, TEST_LOCATION);
  END_TEST;
}

int UtcDaliMaterial3DBaseColorTextureAndSamplerP(void)
{
  UiTestApplication application;
  Material3D        material = Material3D::New();

  DALI_TEST_CHECK(!material.GetBaseColorTexture());
  DALI_TEST_CHECK(!material.GetBaseColorSampler());

  Texture texture1 = CreateSolidTexture(2u, 2u);
  Texture texture2 = CreateSolidTexture(4u, 4u);
  material.SetBaseColorTexture(texture1);
  DALI_TEST_CHECK(material.GetBaseColorTexture() == texture1);
  material.SetBaseColorTexture(texture1);
  DALI_TEST_CHECK(material.GetBaseColorTexture() == texture1);
  material.SetBaseColorTexture(texture2);
  DALI_TEST_CHECK(material.GetBaseColorTexture() == texture2);
  material.SetBaseColorTexture(Texture());
  DALI_TEST_CHECK(!material.GetBaseColorTexture());

  Sampler sampler = Sampler::New();
  sampler.SetFilterMode(FilterMode::LINEAR, FilterMode::NEAREST);
  sampler.SetWrapMode(WrapMode::CLAMP_TO_EDGE, WrapMode::REPEAT);

  material.SetBaseColorSampler(sampler);
  DALI_TEST_CHECK(material.GetBaseColorSampler() == sampler);
  material.SetBaseColorSampler(sampler);
  DALI_TEST_CHECK(material.GetBaseColorSampler() == sampler);
  material.SetBaseColorSampler(Sampler());
  DALI_TEST_CHECK(!material.GetBaseColorSampler());
  END_TEST;
}

int UtcDaliMaterial3DAlphaAndDoubleSidedPropertiesP(void)
{
  UiTestApplication application;
  Material3D        material = Material3D::New();

  DALI_TEST_EQUALS(material.IsDoubleSidedEnabled(), false, TEST_LOCATION);
  DALI_TEST_CHECK(material.GetAlphaMode() == Material3D::AlphaMode::OPAQUE);
  DALI_TEST_EQUALS(material.GetAlphaCutoff(), 0.5f, TEST_LOCATION);

  material.SetDoubleSidedEnabled(true);
  DALI_TEST_EQUALS(material.IsDoubleSidedEnabled(), true, TEST_LOCATION);
  material.SetDoubleSidedEnabled(true);
  DALI_TEST_EQUALS(material.IsDoubleSidedEnabled(), true, TEST_LOCATION);
  material.SetDoubleSidedEnabled(false);
  DALI_TEST_EQUALS(material.IsDoubleSidedEnabled(), false, TEST_LOCATION);

  material.SetAlphaMode(Material3D::AlphaMode::MASK);
  DALI_TEST_CHECK(material.GetAlphaMode() == Material3D::AlphaMode::MASK);
  material.SetAlphaMode(Material3D::AlphaMode::MASK);
  DALI_TEST_CHECK(material.GetAlphaMode() == Material3D::AlphaMode::MASK);

  material.SetAlphaMode(Material3D::AlphaMode::BLEND);
  DALI_TEST_CHECK(material.GetAlphaMode() == Material3D::AlphaMode::BLEND);

  material.SetAlphaMode(Material3D::AlphaMode::OPAQUE);
  DALI_TEST_CHECK(material.GetAlphaMode() == Material3D::AlphaMode::OPAQUE);

  material.SetAlphaCutoff(0.25f);
  DALI_TEST_EQUALS(material.GetAlphaCutoff(), 0.25f, TEST_LOCATION);
  material.SetAlphaCutoff(0.25f);
  DALI_TEST_EQUALS(material.GetAlphaCutoff(), 0.25f, TEST_LOCATION);
  material.SetAlphaCutoff(0.8f);
  DALI_TEST_EQUALS(material.GetAlphaCutoff(), 0.8f, TEST_LOCATION);
  END_TEST;
}

int UtcDaliMaterial3DUninitializedHandleN(void)
{
  UiTestApplication application;
  Material3D        emptyMaterial;

  DALI_TEST_ASSERTION((void)emptyMaterial.GetBaseColorFactor(), "Material3D handle is empty");
  END_TEST;
}
