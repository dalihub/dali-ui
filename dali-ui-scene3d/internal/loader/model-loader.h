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
#include <memory>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/load-result.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
class ModelLoaderImpl;

/**
 * @brief Entry-point facade for loading glTF 2.0 (.gltf) and binary glTF (.glb) 3D models and their raw CPU resources.
 */
class ModelLoader
{
public:
  /**
   * @brief Constructs a ModelLoader for @p modelUrl and selects the matching format loader backend.
   *
   * @param[in] modelUrl File path to the .glb or .gltf model asset
   * @param[in] resourceDirectoryUrl Optional directory path for external buffers and textures (defaults to parent directory of @p modelUrl when empty)
   * @param[out] loadResult Destination LoadResult to populate
   */
  ModelLoader(const Dali::String& modelUrl, const Dali::String& resourceDirectoryUrl, LoadResult& loadResult);

  /**
   * @brief Destructor.
   */
  ~ModelLoader();

  /// @brief Deleted copy constructor.
  ModelLoader(const ModelLoader&) = delete;

  /// @brief Deleted copy assignment operator.
  ModelLoader& operator=(const ModelLoader&) = delete;

  /**
   * @brief Parses the model document and decodes all raw CPU buffers, meshes, and image PixelBuffers.
   *
   * @return True if both model parsing and raw resource decoding succeeded, false otherwise
   */
  bool LoadModel();

private:
  Dali::String                     mModelUrl;
  Dali::String                     mResourceDirectoryUrl;
  LoadResult&                      mLoadResult;
  std::unique_ptr<ModelLoaderImpl> mImpl;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
