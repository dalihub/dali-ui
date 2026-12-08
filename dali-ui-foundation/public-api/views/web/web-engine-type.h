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

// INTERNAL INCLUDES
#include <dali/public-api/common/dali-namespace.h>

namespace DALI_NAMESPACE
{
namespace Ui
{

/**
 * @brief Web engine used by WebView instances.
 *
 * The selected engine is process-wide because all WebView instances share
 * the same web engine plugin library.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 * @supported TIZEN_LWE
 * @supported WINDOWS_LWE
 */
enum class WebEngineType
{
  /**
   * @brief Chromium web engine
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  CHROMIUM = 0,
  /**
   * @brief Lightweight web engine
   * @SINCE_3_0.0
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  LWE = 1
};

} // namespace Ui
} //namespace DALI_NAMESPACE
