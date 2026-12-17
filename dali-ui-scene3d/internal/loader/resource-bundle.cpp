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
#include <dali-ui-scene3d/internal/loader/resource-bundle.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/utils.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
bool ResourceBundle::LoadRawResources(const std::string& resourceDirectoryUrl)
{
  const std::string resolvedDir = EnsureTrailingSlash(resourceDirectoryUrl);

  for(auto& buffer : mBuffers)
  {
    if(!buffer.IsEmbedded() && !resolvedDir.empty())
    {
      buffer.SetResourcePath(resolvedDir);
    }
    if(!buffer.IsAvailable())
    {
      return false;
    }
  }

  for(auto& meshEntry : mMeshes)
  {
    if(!meshEntry.definition.LoadRaw(mBuffers, meshEntry.rawData))
    {
      return false;
    }
  }

  for(auto& materialEntry : mMaterials)
  {
    if(!materialEntry.definition.LoadRaw(resolvedDir, materialEntry.gpuResource))
    {
      return false;
    }
  }

  return true;
}

void ResourceBundle::GenerateGpuResources()
{
  if(mGpuResourcesGenerated)
  {
    return;
  }

  for(auto& meshEntry : mMeshes)
  {
    meshEntry.gpuGeometry = meshEntry.definition.LoadGpu(meshEntry.rawData);
    // Release transient CPU vertex/index byte buffers while retaining AABB and attribute presence flags.
    meshEntry.rawData.mAttribs.clear();
    meshEntry.rawData.mAttribs.shrink_to_fit();
    meshEntry.rawData.mIndices16.clear();
    meshEntry.rawData.mIndices16.shrink_to_fit();
    meshEntry.rawData.mIndices32.clear();
    meshEntry.rawData.mIndices32.shrink_to_fit();
    meshEntry.rawData.mBlendShapePixelData.Reset();
  }

  for(auto& materialEntry : mMaterials)
  {
    materialEntry.definition.LoadGpu(materialEntry.gpuResource);
    materialEntry.gpuResource.mBaseColorPixelBuffer.Reset();
    materialEntry.definition.mBaseColorTexture.mTextureBuffer.Clear();
  }

  mBuffers.clear();
  mBuffers.shrink_to_fit();

  mGpuResourcesGenerated = true;
}

bool ResourceBundle::IsGpuResourcesGenerated() const
{
  return mGpuResourcesGenerated;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
