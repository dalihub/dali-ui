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
#include <dali/devel-api/adaptor-framework/async-task-manager.h>
#include <dali/public-api/common/dali-string-view.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/common/intrusive-ptr.h>
#include <dali/public-api/signals/callback.h>
#include <memory>
#include <string>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/common/model-load-observer.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
class ModelLoadTask;
using ModelLoadTaskPtr = Dali::IntrusivePtr<ModelLoadTask>;

/**
 * @brief Worker-thread asynchronous task that parses a glTF/GLB model and decodes its CPU buffers and images.
 *
 * Never accesses ModelCacheManager or GPU resources on the worker thread.
 */
class ModelLoadTask : public Dali::AsyncTask
{
public:
  /**
   * @brief Creates a new reference-counted ModelLoadTask.
   *
   * @param[in] cacheKey Canonical cache key identifying this model load in ModelCacheManager
   * @param[in] modelUrl Path to the .glb or .gltf file
   * @param[in] resourceDirectoryUrl Directory path for external buffers and textures
   * @param[in] callback Main-thread completion callback
   * @return An IntrusivePtr owning the newly created ModelLoadTask
   */
  static ModelLoadTaskPtr New(std::string         cacheKey,
                              const Dali::String& modelUrl,
                              const Dali::String& resourceDirectoryUrl,
                              Dali::CallbackBase* callback);

  /**
   * @brief Queries whether Process() completed model loading successfully.
   *
   * @return True if loading succeeded, false otherwise
   */
  bool HasSucceeded() const;

  /**
   * @brief Returns the canonical cache key associated with this task.
   *
   * @return Const reference to the cache key string
   */
  const std::string& GetCacheKey() const;

  /**
   * @brief Transfers ownership of the loaded CPU model data to the caller on the main thread.
   *
   * @return Shared pointer to the loaded CachedModel
   */
  std::shared_ptr<CachedModel> TakeLoadedModel();

  /**
   * @copydoc Dali::AsyncTask::Process()
   */
  void Process() override;

  /**
   * @copydoc Dali::AsyncTask::GetTaskName()
   */
  Dali::StringView GetTaskName() const override
  {
    return Dali::StringView("ModelLoadTask");
  }

protected:
  /**
   * @brief Constructs a ModelLoadTask.
   *
   * @param[in] cacheKey Canonical cache key
   * @param[in] modelUrl Path to the model file
   * @param[in] resourceDirectoryUrl Optional resource directory path
   * @param[in] callback Main-thread completion callback
   */
  ModelLoadTask(std::string         cacheKey,
                const Dali::String& modelUrl,
                const Dali::String& resourceDirectoryUrl,
                Dali::CallbackBase* callback);

  /**
   * @brief Destructor. A reference-counted object may only be deleted via Unreference().
   */
  ~ModelLoadTask() override = default;

private:
  ModelLoadTask(const ModelLoadTask&)            = delete;
  ModelLoadTask& operator=(const ModelLoadTask&) = delete;

private:
  std::string                  mCacheKey;
  Dali::String                 mModelUrl;
  Dali::String                 mResourceDirectoryUrl;
  std::shared_ptr<CachedModel> mLoadedModel;
  bool                         mHasSucceeded{false};
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
