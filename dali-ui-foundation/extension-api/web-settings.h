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

#include <dali-ui-foundation/public-api/views/web/web-settings.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Extension
{
namespace WebSettings
{

/**
 * @brief Sets whether the web engine emits subtitle notifications.
 * @SINCE_3_0.6
 * @param[in] settings The settings of the web view to configure
 * @param[in] enabled Whether subtitle notifications are enabled
 * @pre The settings handle is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetSubtitleNotificationsEnabled(Ui::WebSettings settings, bool enabled);

/**
 * @brief Sets whether the web engine calls the media playback callbacks.
 * @SINCE_3_0.6
 * @param[in] settings The settings of the web view to configure
 * @param[in] enabled Whether media playback notifications are enabled
 * @pre The settings handle is initialized.
 * @note This is not implemented on the WV-based Chromium engine yet. Enabling it does not deliver the notifications there.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMediaPlaybackNotificationsEnabled(Ui::WebSettings settings, bool enabled);

/**
 * @brief Sets whether to use software audio decoding.
 * @SINCE_3_0.6
 * @param[in] settings The settings of the web view to configure
 * @param[in] enabled Whether software audio decoding is enabled
 * @pre The settings handle is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetSoftwareAudioDecodingEnabled(Ui::WebSettings settings, bool enabled);

/**
 * @brief Sets whether the web engine handles mouse pointer input.
 * @SINCE_3_0.6
 * @param[in] settings The settings of the web view to configure
 * @param[in] enabled Whether mouse pointer support is enabled
 * @pre The settings handle is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMousePointerSupportEnabled(Ui::WebSettings settings, bool enabled);

/**
 * @brief Sets whether JavaScript can open popups without user activation.
 * @SINCE_3_0.6
 * @param[in] settings The settings of the web view to configure
 * @param[in] allowed Whether automatic JavaScript popups are allowed
 * @pre The settings handle is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetAutomaticJavaScriptPopupsAllowed(Ui::WebSettings settings, bool allowed);

/**
 * @brief Sets whether the web engine enables drag and drop.
 * @SINCE_3_0.6
 * @param[in] settings The settings of the web view to configure
 * @param[in] enabled Whether drag and drop is enabled
 * @pre The settings handle is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetDragDropEnabled(Ui::WebSettings settings, bool enabled);

/**
 * @brief Sets the web engine's "Do not track" preference.
 * @SINCE_3_0.6
 * @param[in] settings The settings of the web view to configure
 * @param[in] enabled Whether the "Do not track" preference is enabled
 * @pre The settings handle is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetDoNotTrackEnabled(Ui::WebSettings settings, bool enabled);

} // namespace WebSettings
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
