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
#include <dali-ui-scene3d/internal/common/environment-map-load-task.h>

// EXTERNAL INCLUDES
#include <dali/integration-api/debug.h>
#include <utility>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/environment-map-loader.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
EnvironmentMapLoadTaskPtr EnvironmentMapLoadTask::New(std::string url, Dali::CallbackBase* callback)
{
  return EnvironmentMapLoadTaskPtr(new EnvironmentMapLoadTask(std::move(url), Scene3D::EnvironmentMapType::AUTO, true, callback));
}

EnvironmentMapLoadTaskPtr EnvironmentMapLoadTask::New(std::string                 url,
                                                      Scene3D::EnvironmentMapType environmentMapType,
                                                      bool                        convertEquirectangularToCubemap,
                                                      Dali::CallbackBase*         callback)
{
  return EnvironmentMapLoadTaskPtr(new EnvironmentMapLoadTask(std::move(url), environmentMapType, convertEquirectangularToCubemap, callback));
}

EnvironmentMapLoadTask::EnvironmentMapLoadTask(std::string                 url,
                                               Scene3D::EnvironmentMapType environmentMapType,
                                               bool                        convertEquirectangularToCubemap,
                                               Dali::CallbackBase*         callback)
: Dali::AsyncTask(callback, Dali::AsyncTask::PriorityType::LOW),
  mUrl(std::move(url)),
  mConvertEquirectangularToCubemap(convertEquirectangularToCubemap)
{
  mEnvironmentMapData.SetEnvironmentMapType(environmentMapType);
}

bool EnvironmentMapLoadTask::HasSucceeded() const
{
  return mHasSucceeded;
}

const std::string& EnvironmentMapLoadTask::GetUrl() const
{
  return mUrl;
}

Dali::Texture EnvironmentMapLoadTask::GetLoadedTexture()
{
  return HasSucceeded() ? mEnvironmentMapData.GetTexture() : Dali::Texture();
}

uint32_t EnvironmentMapLoadTask::GetMipmapLevels() const
{
  return mEnvironmentMapData.GetMipmapLevels();
}

Scene3D::EnvironmentMapType EnvironmentMapLoadTask::GetEnvironmentMapType() const
{
  return mEnvironmentMapData.GetEnvironmentMapType();
}

void EnvironmentMapLoadTask::Process()
{
  mHasSucceeded = Loader::LoadEnvironmentMap(mUrl, mEnvironmentMapData, mConvertEquirectangularToCubemap);
  if(!mHasSucceeded)
  {
    DALI_LOG_ERROR("Failed to load environment map from '%s'\n", mUrl.c_str());
  }
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
