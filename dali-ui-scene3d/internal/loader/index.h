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
#include <dali/public-api/common/dali-common.h>
#include <cstdint>
#include <limits>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Unsigned integer index type used across 3D scene and resource definitions.
 */
using Index = uint32_t;

/**
 * @brief Sentinel value indicating an unassigned or invalid index.
 */
constexpr Index INVALID_INDEX = std::numeric_limits<Index>::max();
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
