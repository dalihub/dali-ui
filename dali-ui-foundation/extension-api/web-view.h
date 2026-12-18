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

#include <dali-ui-foundation/extension-api/web-certificate-policy-decision.h>
#include <dali-ui-foundation/public-api/views/web/web-view.h>
#include <dali/public-api/signals/callback.h>
#include <dali/public-api/signals/dali-signal.h>
#include <cstdint>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Extension
{
namespace WebView
{

/**
 * @brief Synchronous callback for a certificate confirmation request.
 *
 * The first argument is the originating view. The second argument is the
 * decision object, which is valid only for the duration of the callback.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using CertificateConfirmationCallback = Dali::Callback<void(Ui::WebView, WebCertificatePolicyDecision&)>;

/**
 * @brief Sets or replaces this view's synchronous certificate confirmation callback.
 *
 * The callback receives the originating web view and a decision object.
 * A callback already executing may finish after replacement or removal.
 * If no callback is registered or the callback makes no decision, the web engine
 * applies its default policy.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] callback Callback to take ownership of, or empty to unregister
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetCertificateConfirmationCallback(Ui::WebView view, CertificateConfirmationCallback callback);

/**
 * @brief Signal emitted when a page requests to close its window.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using CloseRequestedSignalType = Dali::Signal<void(Ui::WebView)>;

/**
 * @brief Returns the signal emitted when the web engine requests that the page's window be closed.
 *
 * The signal supplies the originating view. The application decides whether to close its window or view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The close request signal
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API CloseRequestedSignalType& CloseRequestedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when the web engine opens the input method editor.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using ImeOpenedSignalType = Dali::Signal<void(Ui::WebView)>;

/**
 * @brief Signal emitted when the web engine closes the input method editor.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using ImeClosedSignalType = Dali::Signal<void(Ui::WebView)>;

/**
 * @brief Returns the signal emitted when the web engine reports the opening of the input method editor panel.
 *
 * The signal supplies the originating view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The input method editor opened signal
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API ImeOpenedSignalType& ImeOpenedSignal(Ui::WebView view);

/**
 * @brief Returns the signal emitted when the web engine reports the closing of the input method editor panel.
 *
 * The signal supplies the originating view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The input method editor closed signal
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API ImeClosedSignalType& ImeClosedSignal(Ui::WebView view);

/**
 * @brief Page visibility requested from the web engine.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
enum class PageVisibilityState
{
  VISIBLE,  ///< Request that the page become visible.
  HIDDEN,   ///< Request that the page become hidden.
  PRERENDER ///< Request that the page be prerendered.
};

/**
 * @brief Requests a page visibility change independent of the DALi actor's visibility.
 *
 * The web engine may change page visibility after this call.
 * When a VISIBLE request is applied while @p view is the key-input target,
 * the page receives key input again.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] state Requested page visibility
 * @return True if the request was applied, false on failure or if unsupported
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool RequestPageVisibility(Ui::WebView view, PageVisibilityState state);

/**
 * @brief Specifies whether the application allows the web engine to use the Accessibility Toolkit (ATK).
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] allowed True to allow the web engine to use ATK, false to disallow it
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetAtkUsageAllowed(Ui::WebView view, bool allowed);

/**
 * @brief Checks whether the web engine is ready.
 *
 * Loads the web engine plugin if it has not been loaded yet. This check does not
 * initialize the web engine or create a profile.
 * @SINCE_3_0.6
 * @return True if the web engine is ready, false if it is not ready or the web engine does not support this check
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool IsWebEngineReady();

/**
 * @brief Waits for the web engine to be ready within the given timeout.
 *
 * Blocks the calling thread for up to timeoutMs and returns immediately if the web engine is
 * already ready. Loads the web engine plugin if it has not been loaded yet. This wait
 * does not initialize the web engine or create a profile.
 * @SINCE_3_0.6
 * @param[in] timeoutMs Maximum time to wait, in milliseconds
 * @return True if the web engine is ready within timeoutMs, false on timeout or if the web engine does not support this wait
 * @see IsWebEngineReady()
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool WaitForWebEngineReady(uint32_t timeoutMs);

} // namespace WebView
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
