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
#include <dali/public-api/math/vector3.h>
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

int UtcDaliMaterial3DMetallicRoughnessPropertiesP(void)
{
  UiTestApplication application;
  Material3D        material = Material3D::New();

  // Defaults
  DALI_TEST_EQUALS(material.GetMetallicFactor(), 1.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(material.GetRoughnessFactor(), 1.0f, TEST_LOCATION);
  DALI_TEST_CHECK(!material.GetMetallicRoughnessTexture());
  DALI_TEST_CHECK(!material.GetMetallicRoughnessSampler());

  // MetallicFactor set + idempotency
  material.SetMetallicFactor(0.42f);
  DALI_TEST_EQUALS(material.GetMetallicFactor(), 0.42f, TEST_LOCATION);
  material.SetMetallicFactor(0.42f);
  DALI_TEST_EQUALS(material.GetMetallicFactor(), 0.42f, TEST_LOCATION);
  material.SetMetallicFactor(0.0f);
  DALI_TEST_EQUALS(material.GetMetallicFactor(), 0.0f, TEST_LOCATION);

  // RoughnessFactor set + idempotency
  material.SetRoughnessFactor(0.65f);
  DALI_TEST_EQUALS(material.GetRoughnessFactor(), 0.65f, TEST_LOCATION);
  material.SetRoughnessFactor(0.65f);
  DALI_TEST_EQUALS(material.GetRoughnessFactor(), 0.65f, TEST_LOCATION);
  material.SetRoughnessFactor(0.1f);
  DALI_TEST_EQUALS(material.GetRoughnessFactor(), 0.1f, TEST_LOCATION);

  // MetallicRoughnessTexture set + idempotency + replace + clear
  Texture texture1 = CreateSolidTexture(2u, 2u);
  Texture texture2 = CreateSolidTexture(4u, 4u);
  material.SetMetallicRoughnessTexture(texture1);
  DALI_TEST_CHECK(material.GetMetallicRoughnessTexture() == texture1);
  material.SetMetallicRoughnessTexture(texture1);
  DALI_TEST_CHECK(material.GetMetallicRoughnessTexture() == texture1);
  material.SetMetallicRoughnessTexture(texture2);
  DALI_TEST_CHECK(material.GetMetallicRoughnessTexture() == texture2);
  material.SetMetallicRoughnessTexture(Texture());
  DALI_TEST_CHECK(!material.GetMetallicRoughnessTexture());

  // MetallicRoughnessSampler set + idempotency + clear
  Sampler sampler = Sampler::New();
  sampler.SetFilterMode(FilterMode::LINEAR, FilterMode::LINEAR);
  material.SetMetallicRoughnessSampler(sampler);
  DALI_TEST_CHECK(material.GetMetallicRoughnessSampler() == sampler);
  material.SetMetallicRoughnessSampler(sampler);
  DALI_TEST_CHECK(material.GetMetallicRoughnessSampler() == sampler);
  material.SetMetallicRoughnessSampler(Sampler());
  DALI_TEST_CHECK(!material.GetMetallicRoughnessSampler());
  END_TEST;
}

int UtcDaliMaterial3DNormalPropertiesP(void)
{
  UiTestApplication application;
  Material3D        material = Material3D::New();

  // Defaults
  DALI_TEST_CHECK(!material.GetNormalTexture());
  DALI_TEST_CHECK(!material.GetNormalSampler());
  DALI_TEST_EQUALS(material.GetNormalScale(), 1.0f, TEST_LOCATION);

  // NormalTexture set + idempotency + replace + clear
  Texture texture1 = CreateSolidTexture(2u, 2u);
  Texture texture2 = CreateSolidTexture(4u, 4u);
  material.SetNormalTexture(texture1);
  DALI_TEST_CHECK(material.GetNormalTexture() == texture1);
  material.SetNormalTexture(texture1);
  DALI_TEST_CHECK(material.GetNormalTexture() == texture1);
  material.SetNormalTexture(texture2);
  DALI_TEST_CHECK(material.GetNormalTexture() == texture2);
  material.SetNormalTexture(Texture());
  DALI_TEST_CHECK(!material.GetNormalTexture());

  // NormalSampler set + idempotency + clear
  Sampler sampler = Sampler::New();
  sampler.SetWrapMode(WrapMode::REPEAT, WrapMode::REPEAT);
  material.SetNormalSampler(sampler);
  DALI_TEST_CHECK(material.GetNormalSampler() == sampler);
  material.SetNormalSampler(sampler);
  DALI_TEST_CHECK(material.GetNormalSampler() == sampler);
  material.SetNormalSampler(Sampler());
  DALI_TEST_CHECK(!material.GetNormalSampler());

  // NormalScale set + idempotency
  material.SetNormalScale(0.55f);
  DALI_TEST_EQUALS(material.GetNormalScale(), 0.55f, TEST_LOCATION);
  material.SetNormalScale(0.55f);
  DALI_TEST_EQUALS(material.GetNormalScale(), 0.55f, TEST_LOCATION);
  material.SetNormalScale(1.75f);
  DALI_TEST_EQUALS(material.GetNormalScale(), 1.75f, TEST_LOCATION);
  END_TEST;
}

int UtcDaliMaterial3DOcclusionAndEmissivePropertiesP(void)
{
  UiTestApplication application;
  Material3D        material = Material3D::New();

  // Occlusion defaults
  DALI_TEST_CHECK(!material.GetOcclusionTexture());
  DALI_TEST_CHECK(!material.GetOcclusionSampler());
  DALI_TEST_EQUALS(material.GetOcclusionStrength(), 1.0f, TEST_LOCATION);

  // OcclusionTexture set + idempotency + replace + clear
  Texture occTex1 = CreateSolidTexture(2u, 2u);
  Texture occTex2 = CreateSolidTexture(4u, 4u);
  material.SetOcclusionTexture(occTex1);
  DALI_TEST_CHECK(material.GetOcclusionTexture() == occTex1);
  material.SetOcclusionTexture(occTex1);
  DALI_TEST_CHECK(material.GetOcclusionTexture() == occTex1);
  material.SetOcclusionTexture(occTex2);
  DALI_TEST_CHECK(material.GetOcclusionTexture() == occTex2);
  material.SetOcclusionTexture(Texture());
  DALI_TEST_CHECK(!material.GetOcclusionTexture());

  // OcclusionSampler set + idempotency + clear
  Sampler occSampler = Sampler::New();
  material.SetOcclusionSampler(occSampler);
  DALI_TEST_CHECK(material.GetOcclusionSampler() == occSampler);
  material.SetOcclusionSampler(occSampler);
  DALI_TEST_CHECK(material.GetOcclusionSampler() == occSampler);
  material.SetOcclusionSampler(Sampler());
  DALI_TEST_CHECK(!material.GetOcclusionSampler());

  // OcclusionStrength set + idempotency
  material.SetOcclusionStrength(0.35f);
  DALI_TEST_EQUALS(material.GetOcclusionStrength(), 0.35f, TEST_LOCATION);
  material.SetOcclusionStrength(0.35f);
  DALI_TEST_EQUALS(material.GetOcclusionStrength(), 0.35f, TEST_LOCATION);
  material.SetOcclusionStrength(0.9f);
  DALI_TEST_EQUALS(material.GetOcclusionStrength(), 0.9f, TEST_LOCATION);

  // Emissive defaults
  DALI_TEST_EQUALS(material.GetEmissiveFactor(), Vector3::ZERO, TEST_LOCATION);
  DALI_TEST_CHECK(!material.GetEmissiveTexture());
  DALI_TEST_CHECK(!material.GetEmissiveSampler());

  // EmissiveFactor set + idempotency
  const Vector3 customEmissive(0.2f, 0.4f, 0.8f);
  material.SetEmissiveFactor(customEmissive);
  DALI_TEST_EQUALS(material.GetEmissiveFactor(), customEmissive, TEST_LOCATION);
  material.SetEmissiveFactor(customEmissive);
  DALI_TEST_EQUALS(material.GetEmissiveFactor(), customEmissive, TEST_LOCATION);

  // EmissiveTexture set + idempotency + replace + clear
  Texture emTex1 = CreateSolidTexture(2u, 2u);
  Texture emTex2 = CreateSolidTexture(4u, 4u);
  material.SetEmissiveTexture(emTex1);
  DALI_TEST_CHECK(material.GetEmissiveTexture() == emTex1);
  material.SetEmissiveTexture(emTex1);
  DALI_TEST_CHECK(material.GetEmissiveTexture() == emTex1);
  material.SetEmissiveTexture(emTex2);
  DALI_TEST_CHECK(material.GetEmissiveTexture() == emTex2);
  material.SetEmissiveTexture(Texture());
  DALI_TEST_CHECK(!material.GetEmissiveTexture());

  // EmissiveSampler set + idempotency + clear
  Sampler emSampler = Sampler::New();
  material.SetEmissiveSampler(emSampler);
  DALI_TEST_CHECK(material.GetEmissiveSampler() == emSampler);
  material.SetEmissiveSampler(emSampler);
  DALI_TEST_CHECK(material.GetEmissiveSampler() == emSampler);
  material.SetEmissiveSampler(Sampler());
  DALI_TEST_CHECK(!material.GetEmissiveSampler());
  END_TEST;
}

int UtcDaliMaterial3DUninitializedHandleN(void)
{
  UiTestApplication application;
  Material3D        emptyMaterial;

  DALI_TEST_ASSERTION((void)emptyMaterial.GetBaseColorFactor(), "Material3D handle is empty");
  END_TEST;
}
