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
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/object/base-handle.h>
#include <cstdint>
#include <string>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/common/model-load-observer.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
/**
 * @brief Main-thread singleton that deduplicates asynchronous model loading tasks and caches shared GPU resources.
 *
 * Multiple Model3D instances requesting the same canonical URL share a single background
 * ModelLoadTask and reuse the generated GPU Geometry, Texture, and Sampler handles.
 * Cache hits deliver completion via an Idle callback so post-New() signal connections
 * always receive ResourceReadySignal asynchronously on the main thread.
 */
class ModelCacheManager : public Dali::BaseHandle
{
public:
  /**
   * @brief Creates an uninitialized ModelCacheManager handle.
   */
  ModelCacheManager();

  /**
   * @brief Non-virtual destructor.
   */
  ~ModelCacheManager();

  /**
   * @brief Copy constructor.
   *
   * @param[in] rhs Handle to copy
   */
  ModelCacheManager(const ModelCacheManager& rhs) = default;

  /**
   * @brief Move constructor.
   *
   * @param[in] rhs Handle to move
   */
  ModelCacheManager(ModelCacheManager&& rhs) noexcept = default;

  /**
   * @brief Copy assignment operator.
   *
   * @param[in] rhs Handle to copy
   * @return Reference to this
   */
  ModelCacheManager& operator=(const ModelCacheManager& rhs) = default;

  /**
   * @brief Move assignment operator.
   *
   * @param[in] rhs Handle to move
   * @return Reference to this
   */
  ModelCacheManager& operator=(ModelCacheManager&& rhs) noexcept = default;

  /**
   * @brief Retrieves or creates the main-thread ModelCacheManager singleton.
   *
   * @return A valid ModelCacheManager handle when SingletonService is available, or an empty handle during teardown
   */
  static ModelCacheManager Get();

  /**
   * @brief Builds the normalized canonical cache key for @p modelUrl and @p resourceDirectoryUrl.
   *
   * @param[in] modelUrl Model file path
   * @param[in] resourceDirectoryUrl Optional resource directory path
   * @return Canonical cache key string
   */
  static std::string MakeCacheKey(const Dali::String& modelUrl, const Dali::String& resourceDirectoryUrl);

  /**
   * @brief Requests asynchronous loading (or cached retrieval) of @p modelUrl and increments the cache reference count.
   *
   * @param[in] modelUrl Path to the .glb or .gltf model file
   * @param[in] resourceDirectoryUrl Optional directory path for external buffers and textures
   * @param[in] observer Observer to notify on the main thread when complete
   * @param[out] outCacheKey Receives the canonical cache key for subsequent ReleaseModelCache()
   * @return Non-zero load request ID
   */
  uint32_t RequestModelLoad(const Dali::String& modelUrl,
                            const Dali::String& resourceDirectoryUrl,
                            ModelLoadObserver*  observer,
                            std::string&        outCacheKey);

  /**
   * @brief Cancels a pending observer notification before completion.
   *
   * @param[in] loadId Request ID returned by RequestModelLoad()
   * @param[in] observer Observer pointer registered with RequestModelLoad()
   */
  void CancelModelLoad(uint32_t loadId, ModelLoadObserver* observer);

  /**
   * @brief Decrements the reference count for @p cacheKey and evicts the cache entry when it reaches zero.
   *
   * @param[in] cacheKey Canonical cache key returned by RequestModelLoad()
   */
  void ReleaseModelCache(const std::string& cacheKey);

  /**
   * @brief Returns the current reference count for @p cacheKey (0 if not cached).
   *
   * @param[in] cacheKey Canonical cache key
   * @return Current reference count
   */
  uint32_t GetCacheRefCount(const std::string& cacheKey) const;

  /**
   * @brief Returns the number of background ModelLoadTasks currently in flight.
   *
   * @return Active worker task count
   */
  uint32_t GetActiveTaskCount() const;

private:
  class Impl;

  /**
   * @brief Creates a handle from an internal ModelCacheManager::Impl pointer.
   *
   * @param[in] impl Pointer to the internal implementation
   */
  explicit DALI_INTERNAL ModelCacheManager(Impl* impl);
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
