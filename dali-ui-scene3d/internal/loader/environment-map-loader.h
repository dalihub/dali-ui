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
 * @brief Decodes an environment map image file on CPU into 6 cubemap faces or a 2D equirectangular image.
 *
 * Worker-thread safe; performs no GPU/Texture operations.
 * Supports KTX (.ktx) cubemaps with pre-filtered mipmap chains, as well as
 * 4:3 horizontal cross, 6:1 horizontal array, 3:4 vertical cross,
 * 1:6 vertical array, and 2:1 equirectangular projections (auto-detected by aspect ratio
 * when @p outData has EnvironmentMapType::AUTO).
 *
 * @param[in] environmentMapUrl File path to the environment map image
 * @param[in,out] outData Input EnvironmentMapType controls detection; populated with pixel data and mipmap level count on success
 * @param[in] convertEquirectangularToCubemap If true, equirectangular inputs are resampled to 6 cubemap faces (for IBL);
 *                                            if false, equirectangular inputs are kept as a single 2D image (for Skybox)
 * @return True if decoding succeeded, false otherwise
 */
DALI_UI_SCENE3D_API bool LoadEnvironmentMap(const std::string&  environmentMapUrl,
                                            EnvironmentMapData& outData,
                                            bool                convertEquirectangularToCubemap = true);
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
