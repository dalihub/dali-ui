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

#include <dali/devel-api/adaptor-framework/web-engine/web-engine-async-request.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-browser-media.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-cookie-manager.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine.h>
#include <dali/devel-api/atspi-interfaces/accessible.h>
#include <functional>
#include <string>
#include <vector>

namespace Test
{
namespace WebEngine
{
struct AsyncRequestCallbacks
{
  Dali::WebEngineAsyncRequestContext::InterceptedCallback intercepted;
  Dali::WebEngineAsyncRequestContext::CancelledCallback cancelled;
  uint32_t viewId{0};
};
AsyncRequestCallbacks& GetAsyncRequestCallbacks(Dali::WebEngineContext* context);

struct ContextConfigurationState
{
  bool result = true;
  int calls = 0;
  bool cacheEnabled = true;
  int32_t refreshRate = 0;
  std::string certificatePath;
  std::vector<std::string> schemes;
  std::string appId;
  std::string appVersion;
  double offset = 0.0;
  double zoneOffset = 0.0;
  double daylightSavingTime = 0.0;
  int storageDeletes = 0;
  int indexedDatabaseDeletes = 0;
};
ContextConfigurationState& GetContextConfigurationState(Dali::WebEngineContext* context);

struct CookieState
{
  int storageCalls = 0;
  std::string path;
  Dali::WebEngineCookieManager::CookiePersistentStorage storage = Dali::WebEngineCookieManager::CookiePersistentStorage::TEXT;
};
CookieState& GetCookieState(Dali::WebEngineCookieManager* manager);
std::function<void()> CaptureCookieWatch(Dali::WebEngineCookieManager* manager);

struct RuntimeState
{
  int32_t type = -1;
  bool started = false;
  bool available = false;
  bool failInitialization = false;
  bool failProfile = false;
  bool legacyContext = false;
  bool nativeHandles = false;
  bool failView = false;
  bool backendUnavailable = false;
  bool lastIncognito = false;
  std::string lastBundlePath;
  std::vector<std::string> arguments;
  std::vector<std::string> initializedArguments;
  int initializationCalls = 0;
  int profileCreates = 0;
  int profileReleases = 0;
  int viewCreates = 0;
  int keyEventsSent = 0;
  bool keyEventResult = true;
  int cookieClearCalls = 0;
  int cacheClearCalls = 0;
  const void* lastViewContext = nullptr;
};
RuntimeState& GetRuntimeState();

struct BrowserControlsState
{
  bool ready = true;
  bool waitResult = true;
  uint32_t lastWaitTimeout = 0;
  int webSdiCalls = 0;
  bool webSdiEnabled = false;
  int applicationTypeCalls = 0;
  int lastApplicationType = -1;
  int pageVisibilityCalls = 0;
  int lastPageVisibility = -1;
  bool pageVisibilityResult = true;
  int atkCalls = 0;
  bool atkAllowed = false;
  int subtitleCalls = 0;
  int mediaPlaybackNotificationCalls = 0;
  int softwareAudioCalls = 0;
  int mousePointerCalls = 0;
  int javaScriptPopupCalls = 0;
  int dragDropCalls = 0;
  int doNotTrackCalls = 0;
  bool lastSettingValue = false;
  uint32_t inspectorPort = 0;
  uint32_t inspectorResult = 0;
  int inspectorStopCalls = 0;
  bool inspectorStopResult = true;
  int mimeCallbackCalls = 0;
  std::function<void()> closeRequested;
  std::function<void()> imeOpened;
  std::function<void()> imeClosed;
  std::function<bool(const std::string&, const std::string&, std::string&)> mimeOverride;
};
BrowserControlsState& GetBrowserControlsState();

struct MockMediaPlaybackInfo : public Dali::WebEngineMediaPlaybackInfo
{
  std::string GetUrl() const override
  {
    return url;
  }
  std::string GetMimeType() const override
  {
    return mimeType;
  }
  int32_t GetMediaId() const override
  {
    return mediaId;
  }
  Dali::WebEngineBrowserMediaView::HardwareDecoder GetDecoder() const override
  {
    return decoder;
  }
  void SetTranslatedUrl(const std::string& value) override
  {
    translatedUrl = value;
  }
  void SetDrmInfo(const std::string& value) override
  {
    drmInfo = value;
  }
  void SetMediaResourceAcquired(bool value) override
  {
    resourceAcquired = value;
  }

  std::string url;
  std::string mimeType;
  int32_t mediaId = 0;
  Dali::WebEngineBrowserMediaView::HardwareDecoder decoder = Dali::WebEngineBrowserMediaView::HardwareDecoder::NONE;
  std::string translatedUrl;
  std::string drmInfo;
  bool resourceAcquired = false;
};

struct MockDrmInitCompletionInfo : public Dali::WebEngineDrmInitCompletionInfo
{
  const uint8_t* GetPsshData() const override
  {
    return pssh.empty() ? nullptr : pssh.data();
  }
  uint32_t GetPsshDataSize() const override
  {
    return static_cast<uint32_t>(pssh.size());
  }
  void SetDecryptor(uint64_t value) override
  {
    decryptor = value;
  }

  std::vector<uint8_t> pssh;
  uint64_t decryptor = 0;
};

struct BrowserMediaState
{
  std::function<void(Dali::WebEngineMediaPlaybackInfo&)> playbackLoad;
  std::function<void(Dali::WebEngineMediaPlaybackInfo&)> playbackVideoReady;
  std::function<void(Dali::WebEngineMediaPlaybackInfo&)> playbackReady;
  std::function<void(Dali::WebEngineMediaPlaybackInfo&)> playbackStart;
  std::function<void(Dali::WebEngineMediaPlaybackInfo&)> playbackFinish;
  std::function<void(Dali::WebEngineMediaPlaybackInfo&)> playbackStop;
  std::function<void(const Dali::WebEngineAudioTracksInfo&)> audioTracksChanged;
  std::function<void(const Dali::WebEngineDrmInitData&)> drmInitDataReceived;
  std::function<void(Dali::WebEngineDrmInitCompletionInfo&)> drmInitCompleted;
  std::function<void(const Dali::WebEngineDrmError&)> drmError;
  std::function<void(const std::string&)> mediaPlayerMessageReceived;
  std::function<void(const Dali::WebEngineSubtitleTrackInfo&)> subtitlePlaybackStarted;
  std::function<void()> subtitlePlaybackPaused;
  std::function<void()> subtitlePlaybackResumed;
  std::function<void()> subtitlePlaybackStopped;
  std::function<void(bool)> subtitleVisibilityChanged;
  std::function<void(double)> subtitleSeekStarted;
  std::function<void()> subtitleSeekCompleted;
  std::function<void(const Dali::WebEngineSubtitleData&)> subtitleDataReceived;
  int subtitleLanguagesCalls = 0;
  std::string subtitleLanguages;
  std::function<void(const Dali::WebEngineDownloadableFontDescriptor&)> downloadableFontDescriptorReceived;
  std::function<void(const Dali::WebEngineParentalRatingInfo&)> parentalRatingCheckRequested;
  std::vector<std::pair<std::string, bool>> parentalRatingCheckResults;
  std::vector<Dali::WebEngineBrowserMediaView::HardwareDecoder> broadcastDecoders;
  Dali::WebEngineBrowserMediaView::HardwareDecoderCapability hardwareDecoderCapability = Dali::WebEngineBrowserMediaView::HardwareDecoderCapability::UNKNOWN;
  int releaseMediaPlayersCalls = 0;
  std::vector<int32_t> nextMediaIds;
  std::vector<int32_t> playedMediaIds;
  std::vector<int32_t> pausedMediaIds;
  std::vector<std::pair<int32_t, bool>> mediaVisibilities;
  std::vector<Dali::Rect<int32_t>> mediaGeometries;
  double mediaCurrentTime = 0.0;
  std::vector<std::string> activeDrmSystems;
  bool activeDrmSystemResult = false;
  std::vector<std::string> mediaTranslatedUrls;
  bool mediaTranslatedUrlResult = false;
  bool unsupported = false;
};
BrowserMediaState& GetBrowserMediaState();
void TerminateRuntime();
void SetNativeHandle(Dali::WebEngine engine, Dali::Any handle);
void SetNativeContextHandle(Dali::WebEngineContext* context, Dali::Any handle);

struct ResponsePolicyState
{
  int32_t statusCode = 500;
  int useCalls = 0;
  int ignoreCalls = 0;
  bool ignoreResult = true;
};
std::function<void(bool, bool)> CapturePageLoadErrorCallback(Dali::WebEngine engine);
std::function<void(ResponsePolicyState&)> CaptureResponsePolicyCallback(Dali::WebEngine engine);
struct CertificateConfirmationState
{
  int decisions = 0;
  bool allowed = false;
  bool fromMainFrame = true;
  int error = 1;
};
void RequestCertificateConfirmation(Dali::WebEngine engine, CertificateConfirmationState& state);
std::function<void(int)> CaptureConsoleMessageCallback(Dali::WebEngine engine);

Dali::WebEnginePlugin::WebEnginePageLoadCallback GetPageLoadStartedCallback(Dali::WebEngine engine);
void SetCreationEnabled(bool enabled);
void SetNativeImageInitializationResult(bool success);
std::function<bool()> CaptureViewCallbacks(Dali::WebEngine engine);
std::function<bool()> CaptureApplicationCallbacks(Dali::WebEngine engine);
void SetDirectRenderingSupported(bool supported);
std::function<void()> GetDirectFrameRequest(Dali::WebEngineDirectRenderingConnection connection);
std::function<void()> GetDirectFrameSubmitted(Dali::WebEngineDirectRenderingConnection connection);
bool IsDirectConnectionClosed(Dali::WebEngineDirectRenderingConnection connection);
void SetNativeImageInterface(Dali::WebEngine engine, Dali::NativeImageInterfacePtr nativeImage);
void SetWebViewAccessible(Dali::Accessibility::Accessible* webAccessible);
void SetWebAccessibleActivatedAddress(Dali::Devel::Accessibility::Address address);
int GetFocusSetCallCount(const Dali::WebEngine& webEngine);
bool GetLastFocus(const Dali::WebEngine& webEngine);
} // namespace WebEngine
} // namespace Test
