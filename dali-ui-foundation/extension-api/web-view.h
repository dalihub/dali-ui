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
 * @brief Decision returned by a certificate confirmation callback.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
enum class CertificateConfirmationDecision
{
  ALLOW,      ///< Allow the request with the certificate error.
  DENY,       ///< Deny the request with the certificate error.
  USE_DEFAULT ///< Let the web engine decide.
};

/**
 * @brief Synchronous callback invoked on the DALi event thread for a certificate confirmation request.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
using CertificateConfirmationCallback = Dali::Callback<CertificateConfirmationDecision(Ui::WebView)>;

/**
 * @brief Sets or replaces this view's synchronous certificate confirmation callback.
 *
 * Call on the DALi event thread. The callback receives the originating web view and
 * returns the application's decision on that thread. A callback already executing
 * may finish after replacement or removal. If no callback is registered or the
 * callback returns CertificateConfirmationDecision::USE_DEFAULT, the web engine
 * applies its default policy.
 * @SINCE_3_0.3
 * @param[in] view The web view
 * @param[in] callback Callback to take ownership of, or empty to unregister
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetCertificateConfirmationCallback(Ui::WebView view, CertificateConfirmationCallback callback);

/**
 * @brief Signal emitted when a page requests to close its window.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
using CloseRequestedSignalType = Dali::Signal<void(Ui::WebView)>;

/**
 * @brief Returns the signal emitted when the web engine requests that the page's window be closed.
 *
 * Access the signal and manage its connections on the DALi event thread.
 * The signal supplies the originating view. The application decides whether to close its window or view.
 * @SINCE_3_0.3
 * @param[in] view The web view
 * @return The close request signal
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API CloseRequestedSignalType& CloseRequestedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when the web engine opens the input method editor.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
using ImeOpenedSignalType = Dali::Signal<void(Ui::WebView)>;

/**
 * @brief Signal emitted when the web engine closes the input method editor.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
using ImeClosedSignalType = Dali::Signal<void(Ui::WebView)>;

/**
 * @brief Returns the signal emitted when the web engine reports the opening of the input method editor panel.
 *
 * Access the signal and manage its connections on the DALi event thread.
 * The signal supplies the originating view.
 * @SINCE_3_0.3
 * @param[in] view The web view
 * @return The input method editor opened signal
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API ImeOpenedSignalType& ImeOpenedSignal(Ui::WebView view);

/**
 * @brief Returns the signal emitted when the web engine reports the closing of the input method editor panel.
 *
 * Access the signal and manage its connections on the DALi event thread.
 * The signal supplies the originating view.
 * @SINCE_3_0.3
 * @param[in] view The web view
 * @return The input method editor closed signal
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API ImeClosedSignalType& ImeClosedSignal(Ui::WebView view);

/**
 * @brief Page visibility requested from the web engine.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
enum class PageVisibilityState
{
  VISIBLE,  ///< Request that the page become visible.
  HIDDEN,   ///< Request that the page become hidden.
  PRERENDER ///< Request that the page be prerendered, if supported by the backend.
};

/**
 * @brief Requests a page visibility change independent of the DALi actor's visibility.
 *
 * Call on the DALi event thread. The web engine may change page visibility after this call.
 * @SINCE_3_0.3
 * @param[in] view The web view
 * @param[in] state Requested page visibility
 * @return The backend result, or false if the web engine is unavailable
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool RequestPageVisibility(Ui::WebView view, PageVisibilityState state);

/**
 * @brief Specifies whether the application allows the web engine to use the Accessibility Toolkit (ATK).
 *
 * Call on the DALi event thread. Actual activation depends on the system and the
 * backend. The backend may share this policy across views.
 * @SINCE_3_0.3
 * @param[in] view The web view
 * @param[in] allowed True to allow the web engine to use ATK, false to disallow it
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetAtkUsageAllowed(Ui::WebView view, bool allowed);

/**
 * @brief Queries the web engine backend's Chromium package preparation state.
 *
 * This query leaves engine initialization and profile creation to the caller.
 * Readiness describes Chromium package preparation. Profile creation can fail independently.
 * @SINCE_3_0.3
 * @return True if the backend reports readiness, otherwise false
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool IsWebEngineReady();

/**
 * @brief Waits synchronously for the backend's Chromium package preparation.
 *
 * Returns immediately if the backend is already ready. This wait leaves engine
 * initialization and profile creation to the caller.
 * @SINCE_3_0.3
 * @param[in] timeoutMs Maximum time to wait, in milliseconds
 * @return True if the backend reports readiness, otherwise false
 * @see IsWebEngineReady()
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool WaitForWebEngineReady(uint32_t timeoutMs);

/**
 * @brief Configures process-wide WebSDI client certificate selection.
 *
 * Call on the DALi event thread. This setting applies to subsequent client
 * certificate selections. Existing TLS connections keep their current certificates.
 * @SINCE_3_0.3
 * @param[in] enabled True to use WebSDI client certificate selection, false to disable it
 * @pre A WebProfile has been created successfully.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetWebSdiEnabled(bool enabled);

} // namespace WebView
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
