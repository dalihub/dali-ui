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
#include <dali-ui-scene3d/internal/loader/model-loader.h>

// EXTERNAL INCLUDES
#include <dali/integration-api/debug.h>
#include <dali/integration-api/string-utils.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/glb-loader-impl.h>
#include <dali-ui-scene3d/internal/loader/gltf2-loader-impl.h>
#include <dali-ui-scene3d/internal/loader/model-loader-impl.h>
#include <dali-ui-scene3d/internal/loader/resource-bundle.h>
#include <dali-ui-scene3d/internal/loader/utils.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
namespace
{
constexpr std::string_view GLB_EXTENSION  = ".glb";
constexpr std::string_view GLTF_EXTENSION = ".gltf";
} // namespace

ModelLoader::ModelLoader(const Dali::String& modelUrl, const Dali::String& resourceDirectoryUrl, LoadResult& loadResult)
: mModelUrl(modelUrl),
  mResourceDirectoryUrl(resourceDirectoryUrl),
  mLoadResult(loadResult)
{
  const std::string stdModelUrl = Dali::Integration::ToStdString(mModelUrl);
  const std::string ext         = GetLowercaseExtension(stdModelUrl);
  if(ext == GLB_EXTENSION)
  {
    mImpl = std::make_unique<GlbLoaderImpl>();
  }
  else if(ext == GLTF_EXTENSION)
  {
    mImpl = std::make_unique<Gltf2LoaderImpl>();
  }
  else
  {
    DALI_LOG_ERROR("Unsupported 3D model format for URL '%s'\n", stdModelUrl.c_str());
  }
}

ModelLoader::~ModelLoader() = default;

bool ModelLoader::LoadModel()
{
  if(!mImpl)
  {
    return false;
  }

  const std::string stdModelUrl    = Dali::Integration::ToStdString(mModelUrl);
  const std::string stdResourceDir = mResourceDirectoryUrl.Empty()
                                       ? ExtractParentDirectory(stdModelUrl)
                                       : EnsureTrailingSlash(Dali::Integration::ToStdString(mResourceDirectoryUrl));

  mImpl->SetResourceDirectoryUrl(stdResourceDir);
  if(!mImpl->LoadModel(mModelUrl, mLoadResult))
  {
    return false;
  }

  return mLoadResult.mResources.LoadRawResources(stdResourceDir);
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
