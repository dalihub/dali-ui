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
#include <string>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/load-result.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Abstract format-specific loader backend interface used by ModelLoader.
 */
class ModelLoaderImpl
{
public:
  /// @brief Default constructor.
  ModelLoaderImpl() = default;

  /// @brief Virtual destructor.
  virtual ~ModelLoaderImpl() = default;

  /// @brief Deleted copy constructor.
  ModelLoaderImpl(const ModelLoaderImpl&) = delete;

  /// @brief Deleted copy assignment operator.
  ModelLoaderImpl& operator=(const ModelLoaderImpl&) = delete;

  /**
   * @brief Sets the resolved resource directory URL used for external buffers and images.
   *
   * @param[in] resourceDirectoryUrl Resolved directory path with trailing '/'
   */
  void SetResourceDirectoryUrl(const std::string& resourceDirectoryUrl)
  {
    mResourceDirectoryUrl = resourceDirectoryUrl;
  }

  /**
   * @brief Parses the model file at @p url and populates @p result.
   *
   * @param[in] url File path to the 3D model asset
   * @param[out] result Destination LoadResult receiving scene and resource definitions
   * @return True if parsing succeeded, false otherwise
   */
  virtual bool LoadModel(const Dali::String& url, LoadResult& result) = 0;

protected:
  std::string mResourceDirectoryUrl;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
