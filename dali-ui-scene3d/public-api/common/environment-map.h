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
#include <dali/public-api/common/dali-namespace.h>
#include <cstdint>

namespace DALI_NAMESPACE::Ui::Scene3D
{
/**
 * @brief Supported environment map input layout types.
 * @SINCE_3_0.7
 */
enum class EnvironmentMapType : uint32_t
{
  AUTO = 0u,      ///< Automatically detects the type of input environment map by aspect ratio.
  CUBEMAP,        ///< Environment map in cubemap format (cross/array image or KTX cubemap).
  EQUIRECTANGULAR ///< Environment map in equirectangular projection (typically 2:1 aspect ratio).
};
} // namespace DALI_NAMESPACE::Ui::Scene3D
