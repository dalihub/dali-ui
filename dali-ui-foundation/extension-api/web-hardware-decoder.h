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

#include <dali-ui-foundation/public-api/dali-ui-common.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Extension
{
/**
 * @brief Hardware decoder of the platform.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
enum class WebHardwareDecoder
{
  NONE, ///< No hardware decoder.
  MAIN, ///< The main hardware decoder.
  SUB,  ///< The sub hardware decoder.
  BOTH  ///< Both the main and the sub hardware decoders.
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
