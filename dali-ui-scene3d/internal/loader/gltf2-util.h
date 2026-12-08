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
#include <dali/public-api/common/dali-vector.h>
#include <cstdint>
#include <string>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/gltf2-asset.h>
#include <dali-ui-scene3d/internal/loader/json-reader.h>
#include <dali-ui-scene3d/internal/loader/load-result.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Gltf2Util
{
/**
 * @brief Deserializes and validates a glTF 2.0 JSON tree into @p outDocument.
 *
 * @param[in] jsonDoc Parsed JsonDocument owning the TreeNode hierarchy
 * @param[out] outDocument Destination Gltf2::Document
 * @return True if the glTF 2.0 document structure and indices are valid, false otherwise
 */
bool ParseDocument(const Json::JsonDocument& jsonDoc, Gltf2::Document& outDocument);

/**
 * @brief Converts a validated Gltf2::Document into @p outResult's ResourceBundle and SceneDefinition.
 *
 * @param[in] document Validated Gltf2::Document
 * @param[in] resourceDirectoryUrl Directory path for resolving external buffers
 * @param[in,out] embeddedBinChunk Optional GLB BIN chunk bytes for buffer 0 (moved if non-null)
 * @param[out] outResult Destination LoadResult receiving buffers, meshes, materials, and scene nodes
 * @return True if conversion succeeded, false otherwise
 */
bool ConvertDocumentToLoadResult(const Gltf2::Document& document,
                                 const std::string&     resourceDirectoryUrl,
                                 Dali::Vector<uint8_t>* embeddedBinChunk,
                                 LoadResult&            outResult);
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Gltf2Util
