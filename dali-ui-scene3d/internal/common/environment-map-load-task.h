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
#include <dali/public-api/common/intrusive-ptr.h>
#include <dali/public-api/rendering/texture.h>
#include <dali/public-api/signals/callback.h>
#include <cstdint>
#include <string>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/environment-map-data.h>
#include <dali-ui-scene3d/public-api/dali-ui-scene3d-common.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
class EnvironmentMapLoadTask;
using EnvironmentMapLoadTaskPtr = Dali::IntrusivePtr<EnvironmentMapLoadTask>;

/**
 * @brief Worker-thread asynchronous task that decodes an environment map image into CPU cubemap faces.
 *
 * Never accesses GPU resources on the worker thread; GetLoadedTexture() must be called on the main thread.
 */
class DALI_UI_SCENE3D_API EnvironmentMapLoadTask : public Dali::AsyncTask
{
public:
  /**
   * @brief Creates a new reference-counted EnvironmentMapLoadTask for cubemap IBL loading.
   *
   * @param[in] url Path to the environment map image file
   * @param[in] callback Main-thread completion callback
   * @return An IntrusivePtr owning the newly created EnvironmentMapLoadTask
   */
  static EnvironmentMapLoadTaskPtr New(std::string url, Dali::CallbackBase* callback);

  /**
   * @brief Creates a new reference-counted EnvironmentMapLoadTask with explicit environment map options.
   *
   * @param[in] url Path to the environment map image file
   * @param[in] environmentMapType Requested environment map layout type (AUTO, CUBEMAP, or EQUIRECTANGULAR)
   * @param[in] convertEquirectangularToCubemap If true, converts equirectangular images to cubemap faces; if false, keeps 2D texture
   * @param[in] callback Main-thread completion callback
   * @return An IntrusivePtr owning the newly created EnvironmentMapLoadTask
   */
  static EnvironmentMapLoadTaskPtr New(std::string                 url,
                                       Scene3D::EnvironmentMapType environmentMapType,
                                       bool                        convertEquirectangularToCubemap,
                                       Dali::CallbackBase*         callback);

  /**
   * @brief Queries whether Process() completed environment map loading successfully.
   *
   * @return True if loading succeeded, false otherwise
   */
  bool HasSucceeded() const;

  /**
   * @brief Returns the URL associated with this task.
   *
   * @return Const reference to the URL string
   */
  const std::string& GetUrl() const;

  /**
   * @brief Creates and returns the GPU cubemap texture from decoded CPU pixel data (main-thread only).
   *
   * @return Valid cubemap Texture handle, or an empty handle if loading failed
   */
  Dali::Texture GetLoadedTexture();

  /**
   * @brief Returns the mipmap level count computed for the loaded environment map.
   *
   * @return Number of mipmap levels
   */
  uint32_t GetMipmapLevels() const;

  /**
   * @brief Returns the resolved environment map layout type of the loaded texture.
   *
   * @return Resolved EnvironmentMapType (CUBEMAP or EQUIRECTANGULAR)
   */
  Scene3D::EnvironmentMapType GetEnvironmentMapType() const;

  /**
   * @copydoc Dali::AsyncTask::Process()
   */
  void Process() override;

  /**
   * @copydoc Dali::AsyncTask::GetTaskName()
   */
  Dali::StringView GetTaskName() const override
  {
    return Dali::StringView("EnvironmentMapLoadTask");
  }

protected:
  /**
   * @brief Constructs an EnvironmentMapLoadTask.
   *
   * @param[in] url Path to the environment map image file
   * @param[in] callback Main-thread completion callback
   */
  EnvironmentMapLoadTask(std::string                 url,
                         Scene3D::EnvironmentMapType environmentMapType,
                         bool                        convertEquirectangularToCubemap,
                         Dali::CallbackBase*         callback);

  /**
   * @brief Destructor. A reference-counted object may only be deleted via Unreference().
   */
  ~EnvironmentMapLoadTask() override = default;

private:
  EnvironmentMapLoadTask(const EnvironmentMapLoadTask&)            = delete;
  EnvironmentMapLoadTask& operator=(const EnvironmentMapLoadTask&) = delete;

private:
  std::string                mUrl;
  Loader::EnvironmentMapData mEnvironmentMapData;
  bool                       mConvertEquirectangularToCubemap{true};
  bool                       mHasSucceeded{false};
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
