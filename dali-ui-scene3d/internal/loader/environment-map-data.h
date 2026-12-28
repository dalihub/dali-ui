#pragma once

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

// EXTERNAL INCLUDES
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/images/pixel-data.h>
#include <dali/public-api/rendering/texture.h>
#include <cstdint>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/public-api/dali-ui-scene3d-common.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Supported environment map input layout types.
 */
enum class EnvironmentMapType : uint32_t
{
  AUTO = 0u,
  CUBEMAP,
  EQUIRECTANGULAR
};

/**
 * @brief Stores decoded CPU pixel data for an environment map (6-face cubemap or 2D equirectangular) and lazily creates its GPU Texture.
 */
class DALI_UI_SCENE3D_API EnvironmentMapData
{
public:
  /**
   * @brief Retrieves or creates the GPU texture on the main thread.
   *
   * For EnvironmentMapType::EQUIRECTANGULAR, uploads the single 2D equirectangular image into a TEXTURE_2D.
   * Otherwise, validates that 6 cubemap faces with non-zero dimensions exist, uploads all mipmap levels
   * of each face into a TEXTURE_CUBE, generates mipmaps when only a single uncompressed base level is provided,
   * caches the resulting Texture handle, and returns it.
   *
   * @return Valid Texture handle, or an empty handle if the pixel data is invalid
   */
  Dali::Texture GetTexture();

  /**
   * @brief Sets the environment map layout type.
   *
   * @param[in] type Environment map type
   */
  void SetEnvironmentMapType(EnvironmentMapType type);

  /**
   * @brief Retrieves the environment map layout type.
   *
   * @return Environment map type
   */
  EnvironmentMapType GetEnvironmentMapType() const;

  /**
   * @brief Sets the number of mipmap levels for the environment map.
   *
   * @param[in] mipmapLevels Number of mipmap levels
   */
  void SetMipmapLevels(uint32_t mipmapLevels);

  /**
   * @brief Retrieves the number of mipmap levels for the environment map.
   *
   * @return Number of mipmap levels
   */
  uint32_t GetMipmapLevels() const;

public:
  Dali::Vector<Dali::Vector<Dali::PixelData>> mPixelData;

private:
  Dali::Texture      mEnvironmentMapTexture;
  EnvironmentMapType mEnvironmentMapType{EnvironmentMapType::AUTO};
  uint32_t           mMipmapLevels{1u};
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
