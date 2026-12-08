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
#include <cstdint>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/resource-bundle.h>
#include <dali-ui-scene3d/internal/loader/scene-definition.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
/**
 * @brief Shared CPU scene definition and GPU resource bundle cached per canonical model URL.
 */
struct CachedModel
{
  Loader::ResourceBundle  mResources{};
  Loader::SceneDefinition mScene{};
};

/**
 * @brief Main-thread observer interface notified by ModelCacheManager when a model load completes.
 */
class ModelLoadObserver
{
public:
  /**
   * @brief Invoked on the main thread when a requested model load succeeds or fails.
   *
   * @param[in] loadId Request identifier returned by ModelCacheManager::RequestModelLoad()
   * @param[in] cachedModel Pointer to the cached model entry when @p succeeded is true, or nullptr on failure
   * @param[in] succeeded True if loading and resource preparation succeeded, false otherwise
   */
  virtual void OnModelLoaded(uint32_t loadId, const CachedModel* cachedModel, bool succeeded) = 0;

protected:
  /**
   * @brief Protected non-virtual destructor.
   */
  ~ModelLoadObserver() = default;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
