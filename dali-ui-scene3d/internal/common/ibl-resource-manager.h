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
#include <dali/public-api/object/base-handle.h>
#include <dali/public-api/rendering/sampler.h>
#include <dali/public-api/rendering/texture.h>
#include <cstdint>
#include <string>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/public-api/dali-ui-scene3d-common.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
/**
 * @brief Main-thread singleton managing shared IBL textures, samplers, and weak-referenced cubemap cache entries.
 *
 * Registered with Dali::SingletonService so all cached GPU handles are cleanly destroyed when DALi Core tears down.
 */
class DALI_UI_SCENE3D_API IblResourceManager : public Dali::BaseHandle
{
public:
  /**
   * @brief Creates an uninitialized IblResourceManager handle.
   */
  IblResourceManager();

  /**
   * @brief Non-virtual destructor.
   */
  ~IblResourceManager();

  /**
   * @brief Copy constructor.
   *
   * @param[in] rhs Handle to copy
   */
  IblResourceManager(const IblResourceManager& rhs) = default;

  /**
   * @brief Move constructor.
   *
   * @param[in] rhs Handle to move
   */
  IblResourceManager(IblResourceManager&& rhs) noexcept = default;

  /**
   * @brief Copy assignment operator.
   *
   * @param[in] rhs Handle to copy
   * @return Reference to this
   */
  IblResourceManager& operator=(const IblResourceManager& rhs) = default;

  /**
   * @brief Move assignment operator.
   *
   * @param[in] rhs Handle to move
   * @return Reference to this
   */
  IblResourceManager& operator=(IblResourceManager&& rhs) noexcept = default;

  /**
   * @brief Retrieves or creates the main-thread IblResourceManager singleton.
   *
   * @return A valid IblResourceManager handle when SingletonService is available, or an empty handle during teardown
   */
  static IblResourceManager Get();

  /**
   * @brief Returns a shared 1x1x6 white RGB888 cubemap fallback texture.
   *
   * @return Valid cubemap Texture handle
   */
  Dali::Texture GetEmptyCubeTextureWhiteRGB();

  /**
   * @brief Returns the shared default BRDF LUT texture, or a 1x1 RGBA8888 fallback if unavailable.
   *
   * @return Valid 2D Texture handle
   */
  Dali::Texture GetDefaultBrdfTexture();

  /**
   * @brief Returns the shared BRDF LUT sampler (LINEAR min/mag, CLAMP_TO_EDGE S/T).
   *
   * @return Valid Sampler handle
   */
  Dali::Sampler GetBrdfSampler();

  /**
   * @brief Returns the shared environment cubemap sampler (LINEAR_MIPMAP_LINEAR min, LINEAR mag, CLAMP_TO_EDGE R/S/T).
   *
   * @return Valid Sampler handle
   */
  Dali::Sampler GetEnvironmentMapSampler();

  /**
   * @brief Looks up a weakly cached cubemap texture by URL, evicting expired entries.
   *
   * @param[in] url Environment map URL key
   * @param[out] outTexture Receives the cached Texture handle on hit
   * @param[out] outMipmapLevels Receives the cached mipmap level count on hit
   * @return True if a live cached texture was found, false otherwise
   */
  bool GetCachedCubeTexture(const std::string& url, Dali::Texture& outTexture, uint32_t& outMipmapLevels);

  /**
   * @brief Stores a weak reference to @p texture and its @p mipmapLevels keyed by @p url.
   *
   * @param[in] url Environment map URL key
   * @param[in] texture Cubemap texture handle to cache weakly
   * @param[in] mipmapLevels Number of mipmap levels for the texture
   */
  void CacheCubeTexture(const std::string& url, const Dali::Texture& texture, uint32_t mipmapLevels);

  /**
   * @brief Releases all cached GPU resources and clears the URL cache.
   */
  void Clear();

private:
  class Impl;

  /**
   * @brief Creates a handle from an internal IblResourceManager::Impl pointer.
   *
   * @param[in] impl Pointer to the internal implementation
   */
  explicit DALI_INTERNAL IblResourceManager(Impl* impl);
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
