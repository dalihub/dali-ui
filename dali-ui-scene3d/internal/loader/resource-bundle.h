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
#include <string>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/buffer-definition.h>
#include <dali-ui-scene3d/internal/loader/material-definition.h>
#include <dali-ui-scene3d/internal/loader/mesh-definition.h>
#include <dali-ui-scene3d/internal/loader/mesh-geometry.h>
#include <dali-ui-scene3d/internal/loader/skinning-details.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Container owning all buffers, mesh definitions, material definitions, and shared GPU handles for a loaded model.
 */
class ResourceBundle
{
public:
  /**
   * @brief Pairs a MeshDefinition with its decoded CPU RawData and main-thread MeshGeometry.
   */
  struct MeshEntry
  {
    MeshDefinition          definition;
    MeshDefinition::RawData rawData;
    MeshGeometry            gpuGeometry;
  };

  /**
   * @brief Pairs a MaterialDefinition with its decoded PixelBuffer and main-thread GPU Texture/Sampler.
   */
  struct MaterialEntry
  {
    MaterialDefinition definition;
    MaterialResource   gpuResource;
  };

  /// @brief Default constructor.
  ResourceBundle() = default;

  /// @brief Destructor.
  ~ResourceBundle() = default;

  /// @brief Deleted copy constructor.
  ResourceBundle(const ResourceBundle&) = delete;

  /// @brief Deleted copy assignment operator.
  ResourceBundle& operator=(const ResourceBundle&) = delete;

  /// @brief Default move constructor.
  ResourceBundle(ResourceBundle&&) noexcept = default;

  /// @brief Default move assignment operator.
  ResourceBundle& operator=(ResourceBundle&&) noexcept = default;

  /**
   * @brief Decodes all binary buffers, mesh attributes, and material PixelBuffers on a worker thread.
   *
   * @param[in] resourceDirectoryUrl Base directory path for external .bin and image files
   * @return True if all raw resources loaded successfully, false otherwise
   */
  bool LoadRawResources(const std::string& resourceDirectoryUrl);

  /**
   * @brief Uploads decoded mesh and texture data into DALi GPU handles on the main thread and releases transient CPU buffers.
   */
  void GenerateGpuResources();

  /**
   * @brief Queries whether GenerateGpuResources() has already completed.
   *
   * @return True if GPU resources have been generated
   */
  bool IsGpuResourcesGenerated() const;

  std::vector<BufferDefinition>   mBuffers;
  std::vector<MeshEntry>          mMeshes;
  std::vector<MaterialEntry>      mMaterials;
  std::vector<SkeletonDefinition> mSkeletons;

private:
  bool mGpuResourcesGenerated{false};
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
