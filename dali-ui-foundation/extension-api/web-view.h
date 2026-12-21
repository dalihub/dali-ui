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

#include <dali-ui-foundation/extension-api/web-audio-tracks-info.h>
#include <dali-ui-foundation/extension-api/web-certificate-policy-decision.h>
#include <dali-ui-foundation/extension-api/web-downloadable-font-descriptor.h>
#include <dali-ui-foundation/extension-api/web-drm-error.h>
#include <dali-ui-foundation/extension-api/web-drm-init-completion-info.h>
#include <dali-ui-foundation/extension-api/web-drm-init-data.h>
#include <dali-ui-foundation/extension-api/web-hardware-decoder.h>
#include <dali-ui-foundation/extension-api/web-media-playback-info.h>
#include <dali-ui-foundation/extension-api/web-parental-rating-info.h>
#include <dali-ui-foundation/extension-api/web-subtitle-data.h>
#include <dali-ui-foundation/extension-api/web-subtitle-track-info.h>
#include <dali-ui-foundation/public-api/views/web/web-view.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/math/rect.h>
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

/**
 * @brief Synchronous callback for a media playback notification.
 *
 * The first argument is the originating view. The second argument is the
 * playback information, which is valid only for the duration of the callback.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using MediaPlaybackCallback = Dali::Callback<void(Ui::WebView, WebMediaPlaybackInfo&)>;

/**
 * @brief Sets or replaces this view's synchronous callback for when a media player starts loading media.
 *
 * The callback receives the originating web view and the playback information, which is valid only
 * for the duration of the callback. A callback already executing may finish after replacement or removal.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] callback Callback to take ownership of, or empty to unregister
 * @pre The web view is initialized.
 * @note The current web engine reads the translated URL and the DRM information set in this callback.
 * Depending on the platform player, the results may be ignored.
 * @note The callback is called only when media playback notifications are enabled with Extension::WebSettings::SetMediaPlaybackNotificationsEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMediaPlaybackLoadStartedCallback(Ui::WebView view, MediaPlaybackCallback callback);

/**
 * @brief Sets or replaces this view's synchronous callback for when a video-only media player prepares its video resource.
 *
 * The callback receives the originating web view and the playback information, which is valid only
 * for the duration of the callback. A callback already executing may finish after replacement or removal.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] callback Callback to take ownership of, or empty to unregister
 * @pre The web view is initialized.
 * @note The current web engine reads the media resource acquisition result set in this callback.
 * If the result is false, the media player does not acquire the resource and playback may fail.
 * @note The callback is called only when media playback notifications are enabled with Extension::WebSettings::SetMediaPlaybackNotificationsEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMediaPlaybackVideoReadyCallback(Ui::WebView view, MediaPlaybackCallback callback);

/**
 * @brief Sets or replaces this view's synchronous callback for when a media player with audio and video prepares its resources.
 *
 * The callback receives the originating web view and the playback information, which is valid only
 * for the duration of the callback. A callback already executing may finish after replacement or removal.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] callback Callback to take ownership of, or empty to unregister
 * @pre The web view is initialized.
 * @note The callback may be called more than once for the same media player, and may be called after
 * the video ready callback. The current web engine reads the media resource acquisition result set in this callback
 * only for some calls. If the result is false, playback may stop.
 * @note The callback is called only when media playback notifications are enabled with Extension::WebSettings::SetMediaPlaybackNotificationsEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMediaPlaybackReadyCallback(Ui::WebView view, MediaPlaybackCallback callback);

/**
 * @brief Sets or replaces this view's synchronous callback for when media playback starts.
 *
 * The callback receives the originating web view and the playback information, which is valid only
 * for the duration of the callback. A callback already executing may finish after replacement or removal.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] callback Callback to take ownership of, or empty to unregister
 * @pre The web view is initialized.
 * @note The current web engine does not read the results set in this callback.
 * Use this callback as a notification.
 * @note The callback is called only when media playback notifications are enabled with Extension::WebSettings::SetMediaPlaybackNotificationsEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMediaPlaybackStartedCallback(Ui::WebView view, MediaPlaybackCallback callback);

/**
 * @brief Sets or replaces this view's synchronous callback for when media playback reaches the end of the media.
 *
 * The callback receives the originating web view and the playback information, which is valid only
 * for the duration of the callback. A callback already executing may finish after replacement or removal.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] callback Callback to take ownership of, or empty to unregister
 * @pre The web view is initialized.
 * @note The current web engine does not read the results set in this callback.
 * Use this callback as a notification.
 * @note The callback is called only when media playback notifications are enabled with Extension::WebSettings::SetMediaPlaybackNotificationsEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMediaPlaybackFinishedCallback(Ui::WebView view, MediaPlaybackCallback callback);

/**
 * @brief Sets or replaces this view's synchronous callback for when media playback stops.
 *
 * The callback receives the originating web view and the playback information, which is valid only
 * for the duration of the callback. A callback already executing may finish after replacement or removal.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] callback Callback to take ownership of, or empty to unregister
 * @pre The web view is initialized.
 * @note The callback is also called right after the media resource acquisition is refused.
 * The current web engine does not read the results set in this callback.
 * Use this callback as a notification.
 * @note The callback is called only when media playback notifications are enabled with Extension::WebSettings::SetMediaPlaybackNotificationsEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMediaPlaybackStoppedCallback(Ui::WebView view, MediaPlaybackCallback callback);

/**
 * @brief Signal emitted when the number of audio tracks of a media player changes.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using AudioTracksChangedSignalType = Dali::Signal<void(Ui::WebView, const WebAudioTracksInfo&)>;

/**
 * @brief Returns the signal emitted when the number of audio tracks of a media player changes.
 *
 * The signal supplies the originating view and the audio track information.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The audio tracks changed signal
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API AudioTracksChangedSignalType& AudioTracksChangedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when a media player finds DRM initialization data.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using DrmInitDataReceivedSignalType = Dali::Signal<void(Ui::WebView, const WebDrmInitData&)>;

/**
 * @brief Returns the signal emitted when a media player finds DRM initialization data in protected media.
 *
 * The signal supplies the originating view and the DRM initialization data.
 * The signal is emitted for media that is played through the platform DRM system.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The DRM initialization data received signal
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API DrmInitDataReceivedSignalType& DrmInitDataReceivedSignal(Ui::WebView view);

/**
 * @brief Synchronous callback for a request for a DRM decryptor.
 *
 * The first argument is the originating view. The second argument is the
 * DRM initialization information, which is valid only for the duration of the callback.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using DrmInitCompletedCallback = Dali::Callback<void(Ui::WebView, WebDrmInitCompletionInfo&)>;

/**
 * @brief Sets or replaces this view's synchronous callback for when a media player requests a DRM decryptor.
 *
 * The web engine calls the callback when the platform DRM system is about to start decryption and needs
 * a decryptor handle. Set the handle with WebDrmInitCompletionInfo::SetDecryptor() in the callback.
 * A callback already executing may finish after replacement or removal.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] callback Callback to take ownership of, or empty to unregister
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetDrmInitCompletedCallback(Ui::WebView view, DrmInitCompletedCallback callback);

/**
 * @brief Signal emitted when the platform DRM system reports an error.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using DrmErrorSignalType = Dali::Signal<void(Ui::WebView, const WebDrmError&)>;

/**
 * @brief Returns the signal emitted when the platform DRM system reports an error.
 *
 * The signal supplies the originating view and the DRM error.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The DRM error signal
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API DrmErrorSignalType& DrmErrorSignal(Ui::WebView view);

/**
 * @brief Signal emitted when a media player sends a message to the application.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using MediaPlayerMessageReceivedSignalType = Dali::Signal<void(Ui::WebView, const Dali::String&)>;

/**
 * @brief Returns the signal emitted when a media player sends a message to the application.
 *
 * The signal supplies the originating view and the message.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The media player message received signal
 * @pre The web view is initialized.
 * @note The current web engine sends the value of a DASH MPD event whose scheme is urn:dvb:css (DVB-CSS CII).
 * Other messages may be added.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API MediaPlayerMessageReceivedSignalType& MediaPlayerMessageReceivedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when subtitle playback starts with a text track.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using SubtitlePlaybackStartedSignalType = Dali::Signal<void(Ui::WebView, const WebSubtitleTrackInfo&)>;

/**
 * @brief Returns the signal emitted when subtitle playback starts with a text track.
 *
 * The signal supplies the originating view and the text track information.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The subtitle playback started signal
 * @pre The web view is initialized.
 * @note The signal may be emitted again without SubtitlePlaybackStoppedSignal() when the text track changes during playback.
 * @note The signal is emitted only when subtitle notifications are enabled with
 * Extension::WebSettings::SetSubtitleNotificationsEnabled(). It is not emitted if the web engine does not support subtitle notifications.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API SubtitlePlaybackStartedSignalType& SubtitlePlaybackStartedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when subtitle playback pauses.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using SubtitlePlaybackPausedSignalType = Dali::Signal<void(Ui::WebView)>;

/**
 * @brief Returns the signal emitted when subtitle playback pauses.
 *
 * The signal supplies the originating view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The subtitle playback paused signal
 * @pre The web view is initialized.
 * @note The signal refers to the single active subtitle of the view, which was started by
 * SubtitlePlaybackStartedSignal().
 * @note The signal is emitted only when subtitle notifications are enabled with
 * Extension::WebSettings::SetSubtitleNotificationsEnabled(). It is not emitted if the web engine does not support subtitle notifications.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API SubtitlePlaybackPausedSignalType& SubtitlePlaybackPausedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when subtitle playback resumes.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using SubtitlePlaybackResumedSignalType = Dali::Signal<void(Ui::WebView)>;

/**
 * @brief Returns the signal emitted when subtitle playback resumes.
 *
 * The signal supplies the originating view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The subtitle playback resumed signal
 * @pre The web view is initialized.
 * @note The signal refers to the single active subtitle of the view, which was started by
 * SubtitlePlaybackStartedSignal().
 * @note The signal is emitted only when subtitle notifications are enabled with
 * Extension::WebSettings::SetSubtitleNotificationsEnabled(). It is not emitted if the web engine does not support subtitle notifications.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API SubtitlePlaybackResumedSignalType& SubtitlePlaybackResumedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when subtitle playback stops.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using SubtitlePlaybackStoppedSignalType = Dali::Signal<void(Ui::WebView)>;

/**
 * @brief Returns the signal emitted when subtitle playback stops.
 *
 * The signal supplies the originating view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The subtitle playback stopped signal
 * @pre The web view is initialized.
 * @note The signal refers to the single active subtitle of the view, which was started by
 * SubtitlePlaybackStartedSignal().
 * @note The signal is emitted only when subtitle notifications are enabled with
 * Extension::WebSettings::SetSubtitleNotificationsEnabled(). It is not emitted if the web engine does not support subtitle notifications.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API SubtitlePlaybackStoppedSignalType& SubtitlePlaybackStoppedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when the subtitle is shown or hidden.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using SubtitleVisibilityChangedSignalType = Dali::Signal<void(Ui::WebView, bool)>;

/**
 * @brief Returns the signal emitted when the subtitle is shown or hidden.
 *
 * The signal supplies the originating view and true if the subtitle is shown, false if it is hidden.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The subtitle visibility changed signal
 * @pre The web view is initialized.
 * @note The signal refers to the single active subtitle of the view, which was started by
 * SubtitlePlaybackStartedSignal().
 * @note The signal is emitted only when subtitle notifications are enabled with
 * Extension::WebSettings::SetSubtitleNotificationsEnabled(). It is not emitted if the web engine does not support subtitle notifications.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API SubtitleVisibilityChangedSignalType& SubtitleVisibilityChangedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when a subtitle seek starts.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using SubtitleSeekStartedSignalType = Dali::Signal<void(Ui::WebView, double)>;

/**
 * @brief Returns the signal emitted when a subtitle seek starts.
 *
 * The signal supplies the originating view and the seek target time in seconds.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The subtitle seek started signal
 * @pre The web view is initialized.
 * @note The signal refers to the single active subtitle of the view, which was started by
 * SubtitlePlaybackStartedSignal().
 * @note The signal is emitted only when subtitle notifications are enabled with
 * Extension::WebSettings::SetSubtitleNotificationsEnabled(). It is not emitted if the web engine does not support subtitle notifications.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API SubtitleSeekStartedSignalType& SubtitleSeekStartedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when a subtitle seek completes.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using SubtitleSeekCompletedSignalType = Dali::Signal<void(Ui::WebView)>;

/**
 * @brief Returns the signal emitted when a subtitle seek completes.
 *
 * The signal supplies the originating view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The subtitle seek completed signal
 * @pre The web view is initialized.
 * @note The signal refers to the single active subtitle of the view, which was started by
 * SubtitlePlaybackStartedSignal().
 * @note The signal is emitted only when subtitle notifications are enabled with
 * Extension::WebSettings::SetSubtitleNotificationsEnabled(). It is not emitted if the web engine does not support subtitle notifications.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API SubtitleSeekCompletedSignalType& SubtitleSeekCompletedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when a media player delivers subtitle data.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using SubtitleDataReceivedSignalType = Dali::Signal<void(Ui::WebView, const WebSubtitleData&)>;

/**
 * @brief Returns the signal emitted when a media player delivers subtitle data.
 *
 * The signal supplies the originating view and the subtitle data.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The subtitle data received signal
 * @pre The web view is initialized.
 * @note The signal is emitted only when subtitle notifications are enabled with
 * Extension::WebSettings::SetSubtitleNotificationsEnabled(). It is not emitted if the web engine does not support subtitle notifications.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API SubtitleDataReceivedSignalType& SubtitleDataReceivedSignal(Ui::WebView view);

/**
 * @brief Sets the preferred subtitle languages of the media in the view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] languages Comma-separated list of three-letter language codes, for example "eng,kor"
 * @pre The web view is initialized.
 * @note The list is passed to the web engine without validation.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetSubtitleLanguages(Ui::WebView view, const Dali::String& languages);

/**
 * @brief Signal emitted when a media player finds a DVB font download descriptor in a DASH MPD.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using DownloadableFontDescriptorReceivedSignalType = Dali::Signal<void(Ui::WebView, const WebDownloadableFontDescriptor&)>;

/**
 * @brief Returns the signal emitted when a media player finds a DVB font download descriptor in a DASH MPD.
 *
 * The signal supplies the originating view and the font download descriptor.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The downloadable font descriptor received signal
 * @pre The web view is initialized.
 * @note The web engine does not download the font. The application downloads and uses the font.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API DownloadableFontDescriptorReceivedSignalType& DownloadableFontDescriptorReceivedSignal(Ui::WebView view);

/**
 * @brief Signal emitted when a media player requests a parental rating check.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
using ParentalRatingCheckRequestedSignalType = Dali::Signal<void(Ui::WebView, const WebParentalRatingInfo&)>;

/**
 * @brief Returns the signal emitted when a media player finds parental rating information in the stream.
 *
 * The signal supplies the originating view and the parental rating information.
 * The media player stops playback and waits until SetParentalRatingCheckResult() is called
 * with WebParentalRatingInfo::GetMediaUrl() and the result.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The parental rating check requested signal
 * @pre The web view is initialized.
 * @note The result can be set after the signal handler returns, for example after the user enters a PIN.
 * @see SetParentalRatingCheckResult()
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API ParentalRatingCheckRequestedSignalType& ParentalRatingCheckRequestedSignal(Ui::WebView view);

/**
 * @brief Sets the result of a parental rating check requested through ParentalRatingCheckRequestedSignal().
 *
 * If the check is passed, playback of the media resumes. Otherwise, a playback error occurs for the media.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] mediaUrl The media URL of the request, as returned by WebParentalRatingInfo::GetMediaUrl()
 * @param[in] passed True if the check is passed, false otherwise
 * @pre The web view is initialized.
 * @note Set the result only once for each request.
 * @note The result applies to every media in the view whose source URL is mediaUrl.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetParentalRatingCheckResult(Ui::WebView view, const Dali::String& mediaUrl, bool passed);

/**
 * @brief Informs the web engine of the hardware decoder used by the broadcast for dual decoding.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] decoder The hardware decoder used by the broadcast, or WebHardwareDecoder::NONE if the broadcast does not use one
 * @pre The web view is initialized.
 * @note The media played in this web view is assigned a hardware decoder other than the specified one.
 * This applies to the media that prepares playback after this call.
 * @note Hardware decoders are shared by the whole device, so the assignment may also affect media in other web views.
 * @see GetHardwareDecoderCapability()
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetBroadcastDecoder(Ui::WebView view, WebHardwareDecoder decoder);

/**
 * @brief Returns the hardware video decoder configuration of the device.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The hardware decoder configuration
 * @pre The web view is initialized.
 * @note The value is for the whole device. It is the same for every web view and does not change at runtime.
 * @note WebHardwareDecoderCapability::UNKNOWN is returned if the decoder configuration of the device is unknown.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API WebHardwareDecoderCapability GetHardwareDecoderCapability(Ui::WebView view);

/**
 * @brief Releases all media players used to play the media in the page of this web view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @pre The web view is initialized.
 * @note The media in the page and their media IDs are kept. Only the media players used for playback are released.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void ReleaseMediaPlayers(Ui::WebView view);

/**
 * @brief Sets the media to switch to at the next media switch.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] mediaId The ID of the media, as returned by WebMediaPlaybackInfo::GetMediaId()
 * @pre The web view is initialized.
 * @note This has an effect only when software audio decoding is enabled with Extension::WebSettings::SetSoftwareAudioDecodingEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetNextMediaForMediaSwitch(Ui::WebView view, int32_t mediaId);

/**
 * @brief Starts playback of the specified media.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] mediaId The ID of the media, as returned by WebMediaPlaybackInfo::GetMediaId()
 * @pre The web view is initialized.
 * @note This has an effect only when software audio decoding is enabled with Extension::WebSettings::SetSoftwareAudioDecodingEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void PlayMedia(Ui::WebView view, int32_t mediaId);

/**
 * @brief Pauses playback of the specified media.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] mediaId The ID of the media, as returned by WebMediaPlaybackInfo::GetMediaId()
 * @pre The web view is initialized.
 * @note This has an effect only when software audio decoding is enabled with Extension::WebSettings::SetSoftwareAudioDecodingEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void PauseMedia(Ui::WebView view, int32_t mediaId);

/**
 * @brief Shows or hides the video of the specified media.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] mediaId The ID of the media, as returned by WebMediaPlaybackInfo::GetMediaId()
 * @param[in] visible True to show the video, false to hide it
 * @pre The web view is initialized.
 * @note This has an effect only when software audio decoding is enabled with Extension::WebSettings::SetSoftwareAudioDecodingEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMediaVisibility(Ui::WebView view, int32_t mediaId, bool visible);

/**
 * @brief Sets the video output area of the media used for media switch.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] geometry The video output area (x, y, width, height) in pixels
 * @pre The web view is initialized.
 * @note The area applies to all media used for media switch, not to a specific media.
 * @note This has an effect only when software audio decoding is enabled with Extension::WebSettings::SetSoftwareAudioDecodingEnabled().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API void SetMediaGeometry(Ui::WebView view, const Dali::Rect<int32_t>& geometry);

/**
 * @brief Returns the latest playback time reported by the media in the view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @return The media time in seconds, or 0 if no media has reported its time
 * @pre The web view is initialized.
 * @note A media player reports its playback time periodically while it plays, and when a seek completes,
 * playback reaches the end or playback resumes. If several media play at the same time, the value comes
 * from the media that reported last.
 * @note The value is kept after the media pauses, stops or is released.
 * @note Media played through Media Source Extensions does not report its playback time.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API double GetMediaCurrentTime(Ui::WebView view);

/**
 * @brief Sets the active DRM system.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] drmSystemId The ID of the DRM system to activate
 * @return True on success, false otherwise
 * @pre The web view is initialized.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool SetActiveDrmSystem(Ui::WebView view, const Dali::String& drmSystemId);

/**
 * @brief Delivers the URL to play to the media in this web view.
 * @SINCE_3_0.6
 * @param[in] view The web view
 * @param[in] url The translated URL to play
 * @return True on success, false otherwise
 * @pre The web view is initialized.
 * @note The URL is delivered to all media in the page, and each media reloads with the URL.
 * @note To set the translated URL for one media when it starts loading, use WebMediaPlaybackInfo::SetTranslatedUrl().
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API bool SetMediaTranslatedUrl(Ui::WebView view, const Dali::String& url);

} // namespace WebView
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
