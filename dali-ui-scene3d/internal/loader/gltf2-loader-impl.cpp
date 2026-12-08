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
#include <dali-ui-scene3d/internal/loader/gltf2-loader-impl.h>

// EXTERNAL INCLUDES
#include <dali/integration-api/debug.h>
#include <dali/integration-api/string-utils.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/gltf2-util.h>
#include <dali-ui-scene3d/internal/loader/utils.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
bool Gltf2LoaderImpl::LoadModel(const Dali::String& url, LoadResult& result)
{
  const std::string stdUrl = Dali::Integration::ToStdString(url);
  bool              failed = false;
  const std::string source = LoadTextFile(stdUrl, failed);
  if(failed || source.empty())
  {
    DALI_LOG_ERROR("Failed to load glTF file '%s'\n", stdUrl.c_str());
    return false;
  }

  // Keep jsonDoc alive for the entire lifetime of gltfDoc so string_views remain valid.
  Json::JsonDocument jsonDoc;
  if(!jsonDoc.Parse(source))
  {
    DALI_LOG_ERROR("Failed to parse glTF JSON in '%s'\n", stdUrl.c_str());
    return false;
  }

  Gltf2::Document gltfDoc;
  if(!Gltf2Util::ParseDocument(jsonDoc, gltfDoc))
  {
    DALI_LOG_ERROR("Invalid glTF 2.0 document in '%s'\n", stdUrl.c_str());
    return false;
  }

  const std::string resolvedResourceDir = !mResourceDirectoryUrl.empty()
                                            ? mResourceDirectoryUrl
                                            : ExtractParentDirectory(stdUrl);
  return Gltf2Util::ConvertDocumentToLoadResult(gltfDoc, resolvedResourceDir, nullptr, result);
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
