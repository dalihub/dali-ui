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

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/environment-map-data.h>
#include <dali-ui-scene3d/public-api/dali-ui-scene3d-common.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Decodes a KTX cubemap environment map file on CPU into 6 cubemap faces and mipmap levels.
 *
 * Worker-thread safe; performs no GPU/Texture operations.
 * Supports floating-point HDR (RGB16F, RGB32F, R11G11B10F), uncompressed 8-bit/16-bit,
 * and compressed (ASTC, ETC2/EAC, ETC1, PVRTC) cubemap textures with single or multiple mipmaps.
 *
 * @param[in] environmentMapUrl File path to the KTX cubemap environment map
 * @param[out] outData Populated with 6 cubemap faces and mipmap level count on success
 * @return True if KTX header validation and cubemap face/mipmap loading succeeded, false otherwise
 */
DALI_UI_SCENE3D_API bool LoadKtxData(const std::string& environmentMapUrl, EnvironmentMapData& outData);
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
