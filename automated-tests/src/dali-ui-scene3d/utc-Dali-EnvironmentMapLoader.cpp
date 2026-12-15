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

#include <dali-ui-scene3d/internal/loader/environment-map-data.h>
#include <dali-ui-scene3d/internal/loader/environment-map-loader.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/integration-api/pixel-data-integ.h>
#include <dali/public-api/images/pixel-data.h>
#include <dali/public-api/images/pixel.h>
#include <dali/public-api/rendering/texture.h>

#include <cstdint>
#include <string>

using namespace Dali;
using namespace Dali::Ui::Scene3D::Loader;

void utc_dali_environment_map_loader_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_environment_map_loader_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
constexpr const char* CUBEMAP_4X3_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-4x3.webp";
constexpr const char* CUBEMAP_6X1_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-6x1.webp";
constexpr const char* CUBEMAP_3X4_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-3x4.webp";
constexpr const char* CUBEMAP_1X6_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-1x6.webp";
constexpr const char* EQUIRECT_2X1_URL     = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-equirect-2x1.webp";
constexpr const char* CORRUPT_WEBP_URL     = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-corrupt.webp";
constexpr const char* NON_EXISTENT_ENV_URL = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/non-existent-env.webp";

struct RgbColor
{
  uint8_t r;
  uint8_t g;
  uint8_t b;
};

constexpr RgbColor EXPECTED_FACE_COLORS[6u] = {
  {255u, 0u, 0u},   // +X
  {0u, 255u, 0u},   // -X
  {0u, 0u, 255u},   // +Y
  {255u, 255u, 0u}, // -Y
  {255u, 0u, 255u}, // +Z
  {0u, 255u, 255u}, // -Z
};

bool SamplePixelRgb(PixelData pixelData, uint32_t x, uint32_t y, uint8_t& outR, uint8_t& outG, uint8_t& outB)
{
  const Pixel::Format format        = pixelData.GetPixelFormat();
  const uint32_t      bytesPerPixel = Pixel::GetBytesPerPixel(format);
  if(bytesPerPixel < 3u)
  {
    return false;
  }

  const auto     buffer = Integration::GetPixelDataBuffer(pixelData);
  const uint32_t width  = pixelData.GetWidth();
  const uint32_t offset = (y * width + x) * bytesPerPixel;
  if(!buffer.buffer || offset + 2u >= buffer.bufferSize)
  {
    return false;
  }

  outR = buffer.buffer[offset + 0u];
  outG = buffer.buffer[offset + 1u];
  outB = buffer.buffer[offset + 2u];
  return true;
}

void VerifyCubemapLayout(UiTestApplication& application, const char* url, uint32_t expectedFaceSize, uint32_t expectedMipmapLevels)
{
  EnvironmentMapData data;
  DALI_TEST_CHECK(LoadEnvironmentMap(url, data));
  DALI_TEST_CHECK(data.GetEnvironmentMapType() == EnvironmentMapType::CUBEMAP);
  DALI_TEST_EQUALS(data.mPixelData.Count(), 6u, TEST_LOCATION);
  DALI_TEST_EQUALS(data.GetMipmapLevels(), expectedMipmapLevels, TEST_LOCATION);

  for(uint32_t face = 0u; face < 6u; ++face)
  {
    DALI_TEST_EQUALS(data.mPixelData[face].Count(), 1u, TEST_LOCATION);
    PixelData faceData = data.mPixelData[face][0u];
    DALI_TEST_CHECK(faceData);
    DALI_TEST_EQUALS(faceData.GetWidth(), expectedFaceSize, TEST_LOCATION);
    DALI_TEST_EQUALS(faceData.GetHeight(), expectedFaceSize, TEST_LOCATION);

    uint8_t r = 0u;
    uint8_t g = 0u;
    uint8_t b = 0u;
    DALI_TEST_CHECK(SamplePixelRgb(faceData, expectedFaceSize / 2u, expectedFaceSize / 2u, r, g, b));
    DALI_TEST_EQUALS(static_cast<uint32_t>(r), static_cast<uint32_t>(EXPECTED_FACE_COLORS[face].r), TEST_LOCATION);
    DALI_TEST_EQUALS(static_cast<uint32_t>(g), static_cast<uint32_t>(EXPECTED_FACE_COLORS[face].g), TEST_LOCATION);
    DALI_TEST_EQUALS(static_cast<uint32_t>(b), static_cast<uint32_t>(EXPECTED_FACE_COLORS[face].b), TEST_LOCATION);
  }

  Texture cubeTexture = data.GetTexture();
  DALI_TEST_CHECK(cubeTexture);
  DALI_TEST_EQUALS(cubeTexture.GetWidth(), expectedFaceSize, TEST_LOCATION);
  DALI_TEST_EQUALS(cubeTexture.GetHeight(), expectedFaceSize, TEST_LOCATION);

  // Second GetTexture() call returns the cached cubemap handle.
  Texture cachedTexture = data.GetTexture();
  DALI_TEST_CHECK(cachedTexture == cubeTexture);

  application.SendNotification();
  application.Render();
}
} // namespace

int UtcDaliEnvironmentMapLoaderCubemap4x3P(void)
{
  UiTestApplication application;
  VerifyCubemapLayout(application, CUBEMAP_4X3_URL, 4u, 3u);
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderCubemap6x1P(void)
{
  UiTestApplication application;
  VerifyCubemapLayout(application, CUBEMAP_6X1_URL, 4u, 3u);
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderCubemap3x4P(void)
{
  UiTestApplication application;
  VerifyCubemapLayout(application, CUBEMAP_3X4_URL, 4u, 3u);
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderCubemap1x6P(void)
{
  UiTestApplication application;
  VerifyCubemapLayout(application, CUBEMAP_1X6_URL, 4u, 3u);
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderEquirectangular2x1P(void)
{
  UiTestApplication  application;
  EnvironmentMapData data;

  DALI_TEST_CHECK(LoadEnvironmentMap(EQUIRECT_2X1_URL, data));
  DALI_TEST_CHECK(data.GetEnvironmentMapType() == EnvironmentMapType::CUBEMAP);
  DALI_TEST_EQUALS(data.mPixelData.Count(), 6u, TEST_LOCATION);

  // 32x16 equirectangular -> face size = height / 2 = 8, mipmap levels = 1 + log2(8) = 4.
  constexpr uint32_t EXPECTED_FACE_SIZE = 8u;
  DALI_TEST_EQUALS(data.GetMipmapLevels(), 4u, TEST_LOCATION);

  for(uint32_t face = 0u; face < 6u; ++face)
  {
    DALI_TEST_EQUALS(data.mPixelData[face].Count(), 1u, TEST_LOCATION);
    PixelData faceData = data.mPixelData[face][0u];
    DALI_TEST_CHECK(faceData);
    DALI_TEST_EQUALS(faceData.GetWidth(), EXPECTED_FACE_SIZE, TEST_LOCATION);
    DALI_TEST_EQUALS(faceData.GetHeight(), EXPECTED_FACE_SIZE, TEST_LOCATION);
  }

  // Verify +Y face (index 2) samples the bright red top half and -Y face (index 3) samples the bright blue bottom half.
  uint8_t topR = 0u, topG = 0u, topB = 0u;
  DALI_TEST_CHECK(SamplePixelRgb(data.mPixelData[2u][0u], EXPECTED_FACE_SIZE / 2u, EXPECTED_FACE_SIZE / 2u, topR, topG, topB));
  DALI_TEST_CHECK(topR >= 250u);
  DALI_TEST_CHECK(topG <= 5u);
  DALI_TEST_CHECK(topB <= 5u);

  uint8_t botR = 0u, botG = 0u, botB = 0u;
  DALI_TEST_CHECK(SamplePixelRgb(data.mPixelData[3u][0u], EXPECTED_FACE_SIZE / 2u, EXPECTED_FACE_SIZE / 2u, botR, botG, botB));
  DALI_TEST_CHECK(botR <= 5u);
  DALI_TEST_CHECK(botG <= 5u);
  DALI_TEST_CHECK(botB >= 250u);

  Texture cubeTexture = data.GetTexture();
  DALI_TEST_CHECK(cubeTexture);
  DALI_TEST_EQUALS(cubeTexture.GetWidth(), EXPECTED_FACE_SIZE, TEST_LOCATION);
  DALI_TEST_EQUALS(cubeTexture.GetHeight(), EXPECTED_FACE_SIZE, TEST_LOCATION);

  application.SendNotification();
  application.Render();
  END_TEST;
}

int UtcDaliEnvironmentMapLoaderInvalidInputsN(void)
{
  UiTestApplication application;

  {
    EnvironmentMapData emptyPathData;
    DALI_TEST_CHECK(!LoadEnvironmentMap("", emptyPathData));
    DALI_TEST_EQUALS(emptyPathData.mPixelData.Count(), 0u, TEST_LOCATION);
    DALI_TEST_CHECK(!emptyPathData.GetTexture());
  }

  {
    EnvironmentMapData nonExistentData;
    DALI_TEST_CHECK(!LoadEnvironmentMap(NON_EXISTENT_ENV_URL, nonExistentData));
    DALI_TEST_EQUALS(nonExistentData.mPixelData.Count(), 0u, TEST_LOCATION);
    DALI_TEST_CHECK(!nonExistentData.GetTexture());
  }

  {
    EnvironmentMapData corruptData;
    DALI_TEST_CHECK(!LoadEnvironmentMap(CORRUPT_WEBP_URL, corruptData));
    DALI_TEST_EQUALS(corruptData.mPixelData.Count(), 0u, TEST_LOCATION);
    DALI_TEST_CHECK(!corruptData.GetTexture());
  }
  END_TEST;
}
