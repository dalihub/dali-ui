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

// CLASS HEADER
#include <dali-ui-scene3d/internal/common/model-load-task.h>

// EXTERNAL INCLUDES
#include <dali/integration-api/debug.h>
#include <utility>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/load-result.h>
#include <dali-ui-scene3d/internal/loader/model-loader.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
ModelLoadTaskPtr ModelLoadTask::New(std::string         cacheKey,
                                    const Dali::String& modelUrl,
                                    const Dali::String& resourceDirectoryUrl,
                                    Dali::CallbackBase* callback)
{
  return ModelLoadTaskPtr(new ModelLoadTask(std::move(cacheKey), modelUrl, resourceDirectoryUrl, callback));
}

ModelLoadTask::ModelLoadTask(std::string         cacheKey,
                             const Dali::String& modelUrl,
                             const Dali::String& resourceDirectoryUrl,
                             Dali::CallbackBase* callback)
: Dali::AsyncTask(callback, Dali::AsyncTask::PriorityType::LOW),
  mCacheKey(std::move(cacheKey)),
  mModelUrl(modelUrl),
  mResourceDirectoryUrl(resourceDirectoryUrl),
  mLoadedModel(std::make_shared<CachedModel>())
{
}

bool ModelLoadTask::HasSucceeded() const
{
  return mHasSucceeded;
}

const std::string& ModelLoadTask::GetCacheKey() const
{
  return mCacheKey;
}

std::shared_ptr<CachedModel> ModelLoadTask::TakeLoadedModel()
{
  return std::move(mLoadedModel);
}

void ModelLoadTask::Process()
{
  Loader::LoadResult  loadResult{mLoadedModel->mResources, mLoadedModel->mScene};
  Loader::ModelLoader loader(mModelUrl, mResourceDirectoryUrl, loadResult);
  mHasSucceeded = loader.LoadModel();
  if(!mHasSucceeded)
  {
    DALI_LOG_ERROR("Failed to load 3D model from '%s'\n", mModelUrl.CStr());
  }
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
