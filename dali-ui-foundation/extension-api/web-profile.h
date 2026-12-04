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

#include <dali-ui-foundation/extension-api/web-request-cancellation-info.h>
#include <dali-ui-foundation/extension-api/web-request.h>
#include <dali-ui-foundation/public-api/views/web/web-profile.h>
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/signals/callback.h>
#include <cstdint>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Extension
{
namespace WebProfile
{

/**
 * @brief Creates a named profile with a native injected bundle.
 *
 * Call on the DALi event thread after application initialization and UiConfig::Apply().
 * Set the Tizen application ID with SetAppId() before loading content to start
 * the injected-bundle session. This extension depends on backend support.
 *
 * @SINCE_3_0.3
 * @param[in] name The case-sensitive profile lookup key
 * @param[in] incognito Whether browsing data is private
 * @param[in] injectedBundlePath Path to the shared library file, or an empty string for no bundle
 * @return The new profile, or an empty handle on failure or lack of support
 * @see Dali::Ui::WebProfile::New(const Dali::String&, bool)
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API Ui::WebProfile New(const Dali::String& name, bool incognito, const Dali::String& injectedBundlePath);

/**
 * @brief Sets the Tizen application ID before loading content.
 *
 * Required for injected-bundle session startup. Native application setup can
 * also affect process-wide state. Call on the DALi event thread. This operation
 * has no effect on unsupported backends or after context termination.
 *
 * @SINCE_3_0.3
 * @param[in] profile The profile to configure
 * @param[in] appId Application identifier used to initialize the context
 * @pre profile is an initialized handle
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetAppId(Ui::WebProfile profile, const Dali::String& appId);

/**
 * @brief Sets the Tizen application version associated with a profile.
 *
 * Call on the DALi event thread after setting the application ID with SetAppId().
 *
 * @SINCE_3_0.3
 * @param[in] profile The profile to configure
 * @param[in] version Application version associated with the previously set application ID
 * @pre profile is an initialized handle
 * @return True if the backend accepts the version; false on rejection, lack of support, or termination
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool SetAppVersion(Ui::WebProfile profile, const Dali::String& version);

/**
 * @brief Adjusts the engine clock for the selected profile.
 * Chromium applies the offset to the browser process and forwards it to all
 * existing renderers. New renderers read their own profile's value.
 * Call on the DALi event thread. Unsupported or terminated backends ignore the request.
 * @SINCE_3_0.3
 * @param[in] profile An initialized profile
 * @param[in] offset Offset added to the current system time, in milliseconds
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetTimeOffset(Ui::WebProfile profile, double offset);

/**
 * @brief Sets the time-zone and daylight-saving offsets through the selected profile.
 * The change can affect the entire process. The backend may skip repeated values for this
 * profile and may ignore a request with both offsets zero. Call on the DALi event thread.
 * Unsupported or terminated backends ignore the request.
 * @SINCE_3_0.3
 * @param[in] profile An initialized profile
 * @param[in] zoneOffset Offset from UTC in milliseconds, positive east of UTC
 * @param[in] daylightSavingTime Daylight-saving adjustment in milliseconds added to zoneOffset
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetTimeZoneOffset(Ui::WebProfile profile, double zoneOffset, double daylightSavingTime);

/**
 * @brief Enables or disables resource caching without clearing existing data.
 *
 * Returns false if the backend rejects the request or lacks result support.
 * Call on the DALi event thread. After context termination, this operation
 * returns false.
 * @SINCE_3_0.3
 * @param[in] profile An initialized profile
 * @param[in] enabled True to enable caching, false to disable it
 * @return True if the backend accepts the request; false on rejection, lack of support, or termination
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool SetCacheEnabled(Ui::WebProfile profile, bool enabled);

/**
 * @brief Sets CA certificate files, directories or a colon-separated list.
 *
 * This configures CA trust, independently of TLS client certificates.
 * Chromium imports into a shared certificate database, so trust is not isolated
 * by profile. True reports request acceptance, not successful certificate import.
 * Returns false on rejection or unsupported operation.
 * Call on the DALi event thread. After context termination, this operation
 * returns false.
 * @SINCE_3_0.3
 * @param[in] profile An initialized profile
 * @param[in] path CA certificate file, directory, or colon-separated list of paths
 * @return True if the import request is accepted, not necessarily completed; false on rejection, lack of support, or termination
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool SetCertificateFilePath(Ui::WebProfile profile, const Dali::String& path);

/**
 * @brief Requests deletion of all web storage belonging to this profile.
 *
 * True means request acceptance, not deletion completion. Returns false on rejection or unsupported operation.
 * Call on the DALi event thread. After context termination, this operation
 * returns false.
 * @SINCE_3_0.3
 * @param[in] profile An initialized profile
 * @return True if the deletion request is accepted, not necessarily completed; false on rejection, lack of support, or termination
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool DeleteAllWebStorage(Ui::WebProfile profile);

/**
 * @brief Requests deletion of all IndexedDB data belonging to this profile.
 *
 * True means request acceptance, not deletion completion. Returns false on rejection or unsupported operation.
 * Call on the DALi event thread. After context termination, this operation
 * returns false.
 * @SINCE_3_0.3
 * @param[in] profile An initialized profile
 * @return True if the deletion request is accepted, not necessarily completed; false on rejection, lack of support, or termination
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool DeleteAllWebIndexedDatabase(Ui::WebProfile profile);

/**
 * @brief Requests the maximum refresh rate through this profile's context.
 *
 * Call on the DALi event thread, before creating views that should use the cap.
 * The web engine implementation may apply this setting across contexts.
 * Rates outside 1 to 60 FPS are ignored, as are requests on unsupported
 * backends or after context termination.
 * @SINCE_3_0.3
 * @param[in] profile An initialized profile
 * @param[in] rate Maximum frame rate from 1 to 60 FPS
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMaxRefreshRate(Ui::WebProfile profile, int32_t rate);

/**
 * @brief Registers CORS-enabled URL schemes through this profile's context.
 *
 * Call on the DALi event thread. Does nothing after context termination.
 * The Chromium implementation stores the list process-wide; profile isolation
 * and immediate propagation to existing renderers are not guaranteed.
 * CORS registration does not register a request-interception callback.
 * @SINCE_3_0.3
 * @param[in] profile An initialized profile
 * @param[in] schemes URL schemes to register
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void RegisterUrlSchemesAsCorsEnabled(Ui::WebProfile profile, const Dali::Vector<Dali::String>& schemes);

/**
 * @brief Callback type for intercepted requests from this profile.
 *
 * Invoked on the engine IO thread with the intercepted request by value.
 * Copy the request to retain it for a later response.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
using RequestInterceptedCallback = Dali::Callback<void(Extension::WebRequest)>;

/**
 * @brief Callback type for interrupted pending response handling.
 *
 * Invoked on the engine IO thread with the cancellation information by const
 * reference. Copy the information to retain it after the callback returns.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
using RequestCancelledCallback = Dali::Callback<void(const Extension::WebRequestCancellationInfo&)>;

/**
 * @brief Sets the profile-wide asynchronous request handler.
 *
 * Call on the DALi event thread, outside callbacks of this profile.
 * Replacement or removal returns only after the previous callback has finished
 * and will not be invoked again. IO callbacks must not synchronously wait for
 * UI work or access UI handles.
 * The callback receives a WebRequest value that can be copied and retained
 * for worker responses. Requests reported by the web engine are passed to the
 * callback without additional URL scheme restrictions.
 * An empty callback lets new requests load normally. Previously retained
 * requests can still be answered while they remain active.
 * @SINCE_3_0.3
 * @param[in] profile An initialized profile
 * @param[in] callback Owning callback, or empty to remove
 * @return True if the callback was installed or removed, false if unsupported,
 * unavailable, or the engine has terminated
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool SetRequestInterceptedCallback(Ui::WebProfile profile, RequestInterceptedCallback callback);

/**
 * @brief Sets the profile's pending-request cancellation observer.
 *
 * Same thread/removal restrictions as SetRequestInterceptedCallback().
 * Removing the observer does not affect outstanding requests; response writes
 * are still rejected when those requests end.
 * Notifications report interrupted pending response handling, without a reason
 * or delivery result. A full response submission or an explicit chunked response
 * finish is not followed by this notification; neither guarantees delivery.
 * @SINCE_3_0.3
 * @param[in] profile An initialized profile
 * @param[in] callback Owning observer, or empty to remove
 * @return True if the callback was installed or removed, false if unsupported,
 * unavailable, or the engine has terminated
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool SetRequestCancelledCallback(Ui::WebProfile profile, RequestCancelledCallback callback);

/**
 * @brief Identifies the application category for web engine configuration.
 * @SINCE_3_0.5
 * @supported TIZEN_CHROMIUM
 */
enum class ApplicationType
{
  WEB_BROWSER, ///< Web browser application.
  HBB_TV,      ///< Hybrid Broadcast Broadband TV application.
  WEB_RUNTIME, ///< Tizen Web Runtime application.
  OTHER        ///< Other application type.
};

/**
 * @brief Sets the web engine application type through this profile's context.
 *
 * Views may already exist in the profile.
 * @SINCE_3_0.5
 * @param[in] profile An initialized profile
 * @param[in] type The application type
 * @pre The profile is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetApplicationType(Ui::WebProfile profile, ApplicationType type);

/**
 * @brief Starts the web inspector server for this profile.
 * @SINCE_3_0.5
 * @param[in] profile An initialized profile
 * @param[in] port The requested port
 * @return The port number on success, 0 on failure
 * @pre The profile is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API uint32_t StartInspectorServer(Ui::WebProfile profile, uint32_t port);

/**
 * @brief Stops the web inspector server for this profile.
 * @SINCE_3_0.5
 * @param[in] profile An initialized profile
 * @return True if the server was stopped, otherwise false
 * @pre The profile is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool StopInspectorServer(Ui::WebProfile profile);

/**
 * @brief Synchronous callback that may supply a replacement MIME type for a response.
 *
 * Receives the response URL, the original MIME type, and a writable replacement MIME type.
 * To override the MIME type, set the replacement to a nonempty value and return true.
 * Return false to keep the original MIME type. The arguments are valid during the call.
 * @SINCE_3_0.5
 * @supported TIZEN_CHROMIUM
 */
using MimeOverrideCallback = Dali::Callback<bool(const Dali::String&, const Dali::String&, Dali::String&)>;

/**
 * @brief Sets the MIME override callback for responses in a profile.
 *
 * The callback runs synchronously for this profile's responses.
 * Register, replace, or remove it outside this profile's callbacks.
 * A callback that has been replaced or removed will not be invoked again after this function
 * returns.
 * @SINCE_3_0.5
 * @param[in] profile An initialized profile
 * @param[in] callback Owning callback, or empty to remove
 * @pre The profile is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMimeOverrideCallback(Ui::WebProfile profile, MimeOverrideCallback callback);

/**
 * @brief Configures process-wide WebSDI client certificate selection.
 *
 * This setting applies to subsequent client certificate selections. Existing TLS connections keep their current certificates.
 * @SINCE_3_0.5
 * @param[in] enabled True to use WebSDI client certificate selection, false to disable it
 * @pre A WebProfile has been created successfully.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetWebSdiEnabled(bool enabled);

} // namespace WebProfile
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
