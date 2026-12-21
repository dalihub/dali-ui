#include <dali/integration-api/adaptor-framework/web-engine-native-handle-provider.h>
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

#include <dali/devel-api/adaptor-framework/actor-accessible.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-back-forward-list-item.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-back-forward-list.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-browser-controls.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-certificate.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-console-message.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-context-menu-item.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-context-menu.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-context.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-cookie-manager.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-file-chooser-request.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-form-repost-decision.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-frame.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-hit-test.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-http-auth-handler.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-load-error.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-plugin.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-policy-decision.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-request-interceptor.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-security-origin.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-settings.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-user-media-permission-request.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/adaptor-framework/native-image.h>
#include <dali/public-api/images/pixel-data.h>
#include <dali/public-api/object/any.h>
#include <dali/public-api/object/base-object.h>
#include <dali/public-api/object/property-map.h>
#include <string.h>
#include <memory>
#include <climits>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-profile.h>

#include <ui-web-engine.h>
#include <ui-timer.h>

using Dali::Integration::ToDaliString;

namespace
{
bool gDirectRenderingSupported{false};
bool gCreationEnabled{true};
bool gNativeImageInitializationResult{true};
}

namespace DALI_NAMESPACE
{
namespace Internal
{
namespace Adaptor
{
class WebEngineDirectRenderingConnection : public BaseObject
{
public:
  WebEngineDirectRenderingConnection()
  {
    auto geometry = Dali::Geometry::New();
    auto shader = Dali::Shader::New("", "");
    renderer = Dali::Renderer::New(geometry, shader);
  }

  Dali::Renderer renderer;
  std::function<void()> request;
  std::function<void()> submitted;
  bool closed{false};
};

class WebEngine;
class MockWebEngineContext;
class MockWebEngineCookieManager;

namespace
{
// Generally only one WebEngine instance exists.
// If > 1, a new web engine has been created by CreateWindowSignal.
WebEngine*                  gInstance                   = nullptr;
int                         gInstanceCount              = 0;
MockWebEngineContext*       gWebEngineContextInstance   = nullptr;
MockWebEngineCookieManager* gMockWebEngineCookieManager = nullptr;

Dali::Accessibility::ActorAccessible* gWebAccessible = nullptr;
Dali::Devel::Accessibility::Address   gWebAccessibleActivatedAddress{};

bool OnGoBack();
bool OnGoForward();
bool OnLoadUrl();
bool OnEvaluteJavaScript();
bool OnJavaScriptAlert();
bool OnJavaScriptConfirm();
bool OnJavaScriptPrompt();
bool OnHitTestCreated();
bool OnScrollEdge();
bool OnScreenshotCaptured();
bool OnVideoPlaying();
bool OnGeolocationPermission();
bool OnClearHistory();
bool OnSecurityOriginAcquired();
bool OnStorageUsageAcquired();
bool OnFormPasswordAcquired();
bool OnDownloadStarted();
bool OnMimeOverridden();
bool OnRequestIntercepted();
bool OnChangesWatch();
bool OnPlainTextReceived();

static void ConnectToGlobalSignal(bool (*func)())
{
  Dali::Timer timer = Dali::Timer::New(0);
  timer.TickSignal().Connect(func);
}

static void DisconnectFromGlobalSignal(bool (*func)())
{
  Dali::Timer timer = Dali::Timer::New(0);
  timer.TickSignal().Disconnect(func);
}
} // namespace

inline void SetTestWebViewAccessible(Dali::Accessibility::ActorAccessible* webAccessible)
{
  gWebAccessible = webAccessible;
}

inline void SetTestWebAccessibleActivatedAddress(Dali::Devel::Accessibility::Address address)
{
  gWebAccessibleActivatedAddress = address;
}

class MockWebEngineContext : public Dali::WebEngineContext
{
public:
  MockWebEngineContext()
  : mockModel(Dali::WebEngineContext::CacheModel::DOCUMENT_VIEWER)
  {
  }

  Dali::WebEngineContext::CacheModel GetCacheModel() const override
  {
    return mockModel;
  }

  void SetCacheModel(Dali::WebEngineContext::CacheModel cacheModel) override
  {
    mockModel = cacheModel;
  }

  void SetProxyUri(const std::string& uri) override
  {
    mockProxyUri = uri;
  }

  std::string GetProxyUri() const override
  {
    return mockProxyUri;
  }

  void SetProxyBypassRule(const std::string& proxy, const std::string& bypass) override
  {
    mockBypassRule = bypass;
  }

  std::string GetProxyBypassRule() const override
  {
    return mockBypassRule;
  }

  void SetDefaultProxyAuth(const std::string& username, const std::string& password) override
  {
  }

  void SetCertificateFilePath(const std::string& certificatePath) override
  {
    mockCertificateFilePath = certificatePath;
  }

  std::string GetCertificateFilePath() const override
  {
    return mockCertificateFilePath;
  }

  void DeleteAllWebDatabase() override
  {
  }

  bool GetWebDatabaseOrigins(Dali::WebEngineContext::WebEngineSecurityOriginAcquiredCallback callback) override
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnSecurityOriginAcquired);
      mSecurityOriginAcquiredCallback = callback;
    }
    return true;
  }

  bool DeleteWebDatabase(Dali::WebEngineSecurityOrigin& origin) override
  {
    return true;
  }

  bool GetWebStorageOrigins(Dali::WebEngineContext::WebEngineSecurityOriginAcquiredCallback callback) override
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnSecurityOriginAcquired);
      mSecurityOriginAcquiredCallback = callback;
    }
    return true;
  }

  bool GetWebStorageUsageForOrigin(Dali::WebEngineSecurityOrigin& origin, Dali::WebEngineContext::WebEngineStorageUsageAcquiredCallback callback) override
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnStorageUsageAcquired);
      mStorageUsageAcquiredCallback = callback;
    }
    return true;
  }

  void DeleteAllWebStorage() override
  {
  }

  bool DeleteWebStorage(Dali::WebEngineSecurityOrigin& origin) override
  {
    return true;
  }

  void DeleteLocalFileSystem() override
  {
  }

  void ClearCache() override
  {
    ++Test::WebEngine::GetRuntimeState().cacheClearCalls;
  }

  bool DeleteApplicationCache(Dali::WebEngineSecurityOrigin& origin) override
  {
    return true;
  }

  void GetFormPasswordList(Dali::WebEngineContext::WebEngineFormPasswordAcquiredCallback callback) override
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnFormPasswordAcquired);
      mFormPasswordAcquiredCallback = callback;
    }
  }

  void RegisterDownloadStartedCallback(Dali::WebEngineContext::WebEngineDownloadStartedCallback callback) override
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnDownloadStarted);
      mDownloadStartedCallback = callback;
    }
  }

  void RegisterMimeOverriddenCallback(Dali::WebEngineContext::WebEngineMimeOverriddenCallback callback) override
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnMimeOverridden);
      mMimeOverriddenCallback = callback;
    }
  }

  void RegisterRequestInterceptedCallback(Dali::WebEngineContext::WebEngineRequestInterceptedCallback callback) override
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnRequestIntercepted);
      mRequestInterceptedCallback = callback;
    }
  }

  void EnableCache(bool cacheEnabled) override
  {
    mockCacheEnabled = cacheEnabled;
  }

  bool IsCacheEnabled() const override
  {
    return mockCacheEnabled;
  }

  void SetAppId(const std::string& appID) override
  {
  }

  bool SetAppVersion(const std::string& appVersion) override
  {
    return true;
  }

  void SetApplicationType(const Dali::WebEngineContext::ApplicationType applicationType) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.applicationTypeCalls;
    controls.lastApplicationType = static_cast<int>(applicationType);
  }

  void SetTimeOffset(float timeOffset) override
  {
  }

  void SetTimeZoneOffset(float timeZoneOffset, float daylightSavingTime) override
  {
  }

  void RegisterUrlSchemesAsCorsEnabled(const std::vector<std::string>& schemes) override
  {
  }

  void RegisterJsPluginMimeTypes(const std::vector<std::string>& mimeTypes) override
  {
  }

  void SetDefaultZoomFactor(float zoomFactor) override
  {
    mockZoomFactor = zoomFactor;
  }

  float GetDefaultZoomFactor() const override
  {
    return mockZoomFactor;
  }

  bool DeleteAllApplicationCache() override
  {
    return true;
  }

  bool DeleteAllWebIndexedDatabase() override
  {
    return true;
  }

  void DeleteFormPasswordDataList(const std::vector<std::string>& list) override
  {
  }

  void DeleteAllFormPasswordData() override
  {
  }

  void DeleteAllFormCandidateData() override
  {
  }

  bool FreeUnusedMemory() override
  {
    return true;
  }

public:
  Dali::WebEngineContext::WebEngineSecurityOriginAcquiredCallback mSecurityOriginAcquiredCallback;
  Dali::WebEngineContext::WebEngineStorageUsageAcquiredCallback   mStorageUsageAcquiredCallback;
  Dali::WebEngineContext::WebEngineFormPasswordAcquiredCallback   mFormPasswordAcquiredCallback;
  Dali::WebEngineContext::WebEngineDownloadStartedCallback        mDownloadStartedCallback;
  Dali::WebEngineContext::WebEngineMimeOverriddenCallback         mMimeOverriddenCallback;
  Dali::WebEngineContext::WebEngineRequestInterceptedCallback     mRequestInterceptedCallback;

private:
  Dali::WebEngineContext::CacheModel mockModel;
  std::string                        mockProxyUri;
  std::string                        mockBypassRule;
  std::string                        mockCertificateFilePath;
  bool                               mockCacheEnabled;
  float                              mockZoomFactor;
};

class MockConfiguredWebEngineContext : public MockWebEngineContext, public Dali::WebEngineBrowserContext, public Dali::WebEngineContextConfiguration, public Dali::WebEngineAsyncRequestContext, public Dali::Integration::WebEngineNativeHandleProvider
{
public:
  Dali::Any nativeHandle;
  Dali::Any GetNativeHandle() const override
  {
    return nativeHandle;
  }
  Test::WebEngine::ContextConfigurationState configuration;
  Test::WebEngine::AsyncRequestCallbacks asyncRequests;

  bool SetRequestInterceptedCallback(InterceptedCallback callback) override
  {
    asyncRequests.intercepted = std::move(callback);
    return true;
  }
  bool SetRequestCancelledCallback(CancelledCallback callback) override
  {
    asyncRequests.cancelled = std::move(callback);
    return true;
  }
  void SetRequestOrigin(Dali::WebEnginePlugin*, uint32_t id) override
  {
    asyncRequests.viewId = id;
  }

  void RegisterMimeOverriddenCallback(Dali::WebEngineContext::WebEngineMimeOverriddenCallback callback) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.mimeCallbackCalls;
    controls.mimeOverride = std::move(callback);
  }

  uint32_t StartInspectorServer(uint32_t port) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    controls.inspectorPort = port;
    return controls.inspectorResult;
  }

  bool StopInspectorServer() override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.inspectorStopCalls;
    return controls.inspectorStopResult;
  }


  // Notify to compiler that we don't hide MockWebEngineContext::SetTimeOffset(float) and MockWebEngineContext::SetTimeZoneOffset(float, float)
  using MockWebEngineContext::SetTimeOffset;
  using MockWebEngineContext::SetTimeZoneOffset;

  bool SetMaxRefreshRate(int32_t rate) override
  {
    ++configuration.calls;
    configuration.refreshRate = rate;
    return configuration.result;
  }

  bool SetCacheEnabled(bool enabled) override
  {
    ++configuration.calls;
    configuration.cacheEnabled = enabled;
    return configuration.result;
  }
  bool SetCertificatePath(const std::string& path) override
  {
    ++configuration.calls;
    configuration.certificatePath = path;
    return configuration.result;
  }
  bool RequestDeleteAllWebStorage() override
  {
    ++configuration.calls;
    ++configuration.storageDeletes;
    return configuration.result;
  }
  void SetTimeOffset(double offset) override
  {
    ++configuration.calls;
    configuration.offset = offset;
  }
  void SetTimeZoneOffset(double zoneOffset, double daylightSavingTime) override
  {
    ++configuration.calls;
    configuration.zoneOffset = zoneOffset;
    configuration.daylightSavingTime = daylightSavingTime;
  }
  void RegisterUrlSchemesAsCorsEnabled(const std::vector<std::string>& schemes) override
  {
    ++configuration.calls;
    configuration.schemes = schemes;
  }
  void SetAppId(const std::string& appId) override
  {
    ++configuration.calls;
    configuration.appId = appId;
  }
  bool SetAppVersion(const std::string& version) override
  {
    ++configuration.calls;
    configuration.appVersion = version;
    return configuration.result;
  }
  bool DeleteAllWebIndexedDatabase() override
  {
    ++configuration.calls;
    ++configuration.indexedDatabaseDeletes;
    return configuration.result;
  }
};

Dali::WebEngineContext* GetContext(bool isIncognito)
{
  if(!gWebEngineContextInstance)
  {
    gWebEngineContextInstance = new MockWebEngineContext();
  }
  return gWebEngineContextInstance;
}

class MockWebEngineCookieManager : public Dali::WebEngineCookieManager
{
public:
  MockWebEngineCookieManager()
  : mockCookieAcceptPolicy(Dali::WebEngineCookieManager::CookieAcceptPolicy::NO_THIRD_PARTY)
  {
  }

  void SetCookieAcceptPolicy(Dali::WebEngineCookieManager::CookieAcceptPolicy policy) override
  {
    mockCookieAcceptPolicy = policy;
  }

  Dali::WebEngineCookieManager::CookieAcceptPolicy GetCookieAcceptPolicy() const override
  {
    return mockCookieAcceptPolicy;
  }

  void ClearCookies() override
  {
    ++Test::WebEngine::GetRuntimeState().cookieClearCalls;
  }

  void SetPersistentStorage(const std::string& path, Dali::WebEngineCookieManager::CookiePersistentStorage storage) override
  {
    ++state.storageCalls;
    state.path = path;
    state.storage = storage;
  }

  void ChangesWatch(Dali::WebEngineCookieManager::WebEngineCookieManagerChangesWatchCallback callback) override
  {
    mChangesWatchCallback = std::move(callback);
    if(mChangesWatchCallback)
    {
      ConnectToGlobalSignal(&OnChangesWatch);
    }
  }

public:
  Test::WebEngine::CookieState state;
  Dali::WebEngineCookieManager::WebEngineCookieManagerChangesWatchCallback mChangesWatchCallback;

private:
  Dali::WebEngineCookieManager::CookieAcceptPolicy mockCookieAcceptPolicy;
};

Dali::WebEngineCookieManager* GetCookieManager(bool isIncognito)
{
  if(!gMockWebEngineCookieManager)
  {
    gMockWebEngineCookieManager = new MockWebEngineCookieManager();
  }
  return gMockWebEngineCookieManager;
}

class MockWebEngineBackForwardListItem : public Dali::WebEngineBackForwardListItem
{
public:
  MockWebEngineBackForwardListItem()
  : mockUrl("http://url"),
    mockTitle("title"),
    mockOriginalUrl("http://originalurl")
  {
  }

  std::string GetUrl() const override
  {
    return mockUrl;
  }

  std::string GetTitle() const override
  {
    return mockTitle;
  }

  std::string GetOriginalUrl() const override
  {
    return mockOriginalUrl;
  }

private:
  std::string mockUrl;
  std::string mockTitle;
  std::string mockOriginalUrl;
};

class MockWebEngineBackForwardList : public Dali::WebEngineBackForwardList
{
public:
  MockWebEngineBackForwardList()
  {
  }

  std::unique_ptr<Dali::WebEngineBackForwardListItem> GetCurrentItem() const override
  {
    std::unique_ptr<Dali::WebEngineBackForwardListItem> ret(new MockWebEngineBackForwardListItem());
    return ret;
  }

  std::unique_ptr<Dali::WebEngineBackForwardListItem> GetPreviousItem() const override
  {
    std::unique_ptr<Dali::WebEngineBackForwardListItem> ret(new MockWebEngineBackForwardListItem());
    return ret;
  }

  std::unique_ptr<Dali::WebEngineBackForwardListItem> GetNextItem() const override
  {
    std::unique_ptr<Dali::WebEngineBackForwardListItem> ret(new MockWebEngineBackForwardListItem());
    return ret;
  }

  std::unique_ptr<Dali::WebEngineBackForwardListItem> GetItemAtIndex(uint32_t index) const override
  {
    std::unique_ptr<Dali::WebEngineBackForwardListItem> ret(new MockWebEngineBackForwardListItem());
    return ret;
  }

  uint32_t GetItemCount() const override
  {
    return 1;
  }

  std::vector<std::unique_ptr<Dali::WebEngineBackForwardListItem>> GetBackwardItems(int limit) override
  {
    std::vector<std::unique_ptr<Dali::WebEngineBackForwardListItem>> ret;
    std::unique_ptr<Dali::WebEngineBackForwardListItem>              item(new MockWebEngineBackForwardListItem());
    ret.push_back(std::move(item));
    return ret;
  }

  std::vector<std::unique_ptr<Dali::WebEngineBackForwardListItem>> GetForwardItems(int limit) override
  {
    std::vector<std::unique_ptr<Dali::WebEngineBackForwardListItem>> ret;
    std::unique_ptr<Dali::WebEngineBackForwardListItem>              item(new MockWebEngineBackForwardListItem());
    ret.push_back(std::move(item));
    return ret;
  }
};

class MockWebEngineCertificate : public Dali::WebEngineCertificate
{
public:
  explicit MockWebEngineCertificate(Test::WebEngine::CertificateConfirmationState* state = nullptr)
  : mState(state)
  {
  }

  void Allow(bool allowed) override
  {
    if(mState)
    {
      ++mState->decisions;
      mState->allowed = allowed;
    }
  }

  bool IsFromMainFrame() const override
  {
    return mState ? mState->fromMainFrame : true;
  }

  std::string GetPem() const override
  {
    return "abc";
  }

  bool IsContextSecure() const override
  {
    return true;
  }

  int GetPolicyDecisionError() const override
  {
    return mState ? mState->error : 1;
  }

  bool SuspendPolicyDecision() const override
  {
    return true;
  }

private:
  Test::WebEngine::CertificateConfirmationState* mState;
};

class MockWebEngineHttpAuthHandler : public Dali::WebEngineHttpAuthHandler
{
public:
  MockWebEngineHttpAuthHandler()
  {
  }

  std::string GetRealm() const override
  {
    return "test";
  }

  void Suspend() override
  {
  }

  void UseCredential(const std::string& user, const std::string& password) override
  {
  }

  void CancelCredential() override
  {
  }
};

class MockWebEngineFormRepostDecision : public WebEngineFormRepostDecision
{
public:
  MockWebEngineFormRepostDecision()
  {
  }

  void Reply(bool allowed) override
  {
  }
};

class MockWebEngineFrame : public Dali::WebEngineFrame
{
public:
  MockWebEngineFrame()
  {
  }

  bool IsMainFrame() const override
  {
    return true;
  }
};

class MockWebEnginePolicyDecision : public Dali::WebEnginePolicyDecision
{
public:
  explicit MockWebEnginePolicyDecision(Test::WebEngine::ResponsePolicyState* state = nullptr)
  : mState(state)
  {
  }

  std::string GetUrl() const override
  {
    return "http://test.html";
  }

  std::string GetCookie() const override
  {
    return "test:abc";
  }

  Dali::WebEnginePolicyDecision::DecisionType GetDecisionType() const override
  {
    return Dali::WebEnginePolicyDecision::DecisionType::USE;
  }

  std::string GetResponseMime() const override
  {
    return "txt/xml";
  }

  int32_t GetResponseStatusCode() const override
  {
    return mState ? mState->statusCode : 500;
  }

  Dali::WebEnginePolicyDecision::NavigationType GetNavigationType() const override
  {
    return Dali::WebEnginePolicyDecision::NavigationType::LINK_CLICKED;
  }

  Dali::WebEngineFrame& GetFrame() const override
  {
    return *(Dali::WebEngineFrame*)(&mockWebFrame);
  }

  std::string GetScheme() const override
  {
    return "test";
  }

  bool Use() override
  {
    if(mState)
    {
      ++mState->useCalls;
    }
    return true;
  }

  bool Ignore() override
  {
    if(mState)
    {
      ++mState->ignoreCalls;
      return mState->ignoreResult;
    }
    return true;
  }

  bool Suspend() override
  {
    return true;
  }

private:
  MockWebEngineFrame mockWebFrame;
  Test::WebEngine::ResponsePolicyState* mState;
};

class MockWebEngineConsoleMessage : public Dali::WebEngineConsoleMessage
{
public:
  explicit MockWebEngineConsoleMessage(SeverityLevel level = SeverityLevel::EMPTY)
  : mLevel(level)
  {
  }

  std::string GetSource() const override
  {
    return "source";
  }

  uint32_t GetLine() const override
  {
    return 10;
  }

  SeverityLevel GetSeverityLevel() const override
  {
    return mLevel;
  }

  std::string GetText() const override
  {
    return "This is a text.";
  }

private:
  SeverityLevel mLevel;
};

class MockWebEngineLoadError : public Dali::WebEngineLoadError
{
public:
  MockWebEngineLoadError(const std::string& url)
  : mockUrl(url)
  {
  }

  std::string GetUrl() const override
  {
    return mockUrl;
  }

  ErrorCode GetCode() const override
  {
    return ErrorCode::UNKNOWN;
  }

  std::string GetDescription() const override
  {
    return "This is an error.";
  }

  ErrorType GetType() const override
  {
    return ErrorType::NONE;
  }

private:
  std::string mockUrl;
};

class MockWebEngineLoadErrorWithCancellation : public MockWebEngineLoadError, public Dali::WebEngineLoadErrorCancellation
{
public:
  explicit MockWebEngineLoadErrorWithCancellation(bool isCancellation)
  : MockWebEngineLoadError("url"),
    mIsCancellation(isCancellation)
  {
  }

  bool IsCancellation() const override
  {
    return mIsCancellation;
  }

private:
  bool mIsCancellation;
};

class MockWebEngineContextMenuItem : public Dali::WebEngineContextMenuItem
{
public:
  MockWebEngineContextMenuItem()
  {
  }

  ItemTag GetTag() const override
  {
    return ItemTag::NO_ACTION;
  }

  ItemType GetType() const override
  {
    return ItemType::ACTION;
  }

  bool IsEnabled() const override
  {
    return true;
  }

  std::string GetLinkUrl() const override
  {
    return "http://test.html";
  }

  std::string GetImageUrl() const override
  {
    return "http://test.jpg";
  }

  std::string GetTitle() const override
  {
    return "title";
  }

  std::unique_ptr<Dali::WebEngineContextMenu> GetParentMenu() const override
  {
    std::unique_ptr<Dali::WebEngineContextMenu> result;
    return result;
  }
};

class MockWebEngineContextMenu : public Dali::WebEngineContextMenu
{
public:
  MockWebEngineContextMenu()
  {
  }

  uint32_t GetItemCount() const override
  {
    return 1;
  }

  std::unique_ptr<Dali::WebEngineContextMenuItem> GetItemAt(uint32_t index) const override
  {
    std::unique_ptr<Dali::WebEngineContextMenuItem> webitem(new MockWebEngineContextMenuItem());
    return webitem;
  }

  std::vector<std::unique_ptr<WebEngineContextMenuItem>> GetItemList() const override
  {
    std::vector<std::unique_ptr<WebEngineContextMenuItem>> result;
    std::unique_ptr<Dali::WebEngineContextMenuItem>        webitem(new MockWebEngineContextMenuItem());
    result.push_back(std::move(webitem));
    return result;
  }

  bool RemoveItem(WebEngineContextMenuItem& item) override
  {
    return true;
  }

  bool AppendItemAsAction(WebEngineContextMenuItem::ItemTag tag, const std::string& title, bool enabled) override
  {
    return true;
  }

  bool AppendItem(WebEngineContextMenuItem::ItemTag tag, const std::string& title, const std::string& iconFile, bool enabled) override
  {
    return true;
  }

  bool SelectItem(WebEngineContextMenuItem& item) override
  {
    return true;
  }

  bool Hide() override
  {
    return true;
  }
};

class MockWebEngineHitTest : public Dali::WebEngineHitTest
{
public:
  MockWebEngineHitTest()
  {
  }

  ResultContext GetResultContext() const override
  {
    return ResultContext::DOCUMENT;
  }

  std::string GetLinkUri() const override
  {
    return "http://test.html";
  }

  std::string GetLinkTitle() const override
  {
    return "test";
  }

  std::string GetLinkLabel() const override
  {
    return "label";
  }

  std::string GetImageUri() const override
  {
    return "http://test.jpg";
  }

  std::string GetMediaUri() const override
  {
    return "http://test.mp4";
  }

  std::string GetTagName() const override
  {
    return "img";
  }

  std::string GetNodeValue() const override
  {
    return "test";
  }

  Dali::Property::Map GetAttributes() const override
  {
    return mockAttributesMap;
  }

  std::string GetImageFileNameExtension() const override
  {
    return "jpg";
  }

  Dali::PixelData GetImageBuffer() override
  {
    uint8_t* imageData = new uint8_t[16];
    memset(imageData, 0xff, 16);
    return Dali::PixelData::New(imageData, 16, 2, 2, Dali::Pixel::Format::RGBA8888, Dali::PixelData::ReleaseFunction::DELETE_ARRAY);
  }

private:
  mutable Dali::Property::Map mockAttributesMap;
};

class MockWebEngineSecurityOrigin : public Dali::WebEngineSecurityOrigin
{
public:
  MockWebEngineSecurityOrigin()
  : mockUrl("https://test.html"),
    mockProtocol("https")
  {
  }

  std::string GetHost() const
  {
    return mockUrl;
  }

  std::string GetProtocol() const
  {
    return mockProtocol;
  }

private:
  std::string mockUrl;
  std::string mockProtocol;
};

class MockWebEngineSettings : public WebEngineSettings, public Dali::WebEngineBrowserSettings
{
public:
  MockWebEngineSettings()
  : mockDefaultFontSize(16),
    mockJavaScriptEnabled(true),
    mockAutoFittingEnabled(true),
    mockPluginsEnabled(true),
    mockPrivateBrowsingEnabled(true),
    mockLinkMagnifierEnabled(true),
    mockKeypadWithoutUserActionUsed(true),
    mockAutofillPasswordFormEnabled(true),
    mockFormCandidateDataEnabled(true),
    mockTextSelectionEnabled(true),
    mockTextAutosizingEnable(true),
    mockArrowScrollEnable(true),
    mockClipboardEnabled(true),
    mockImePanelEnabled(true),
    mockImageLoadedAutomatically(true),
    mockDefaultTextEncodingName(),
    mockImeStyle(9)
  {
  }

  uint32_t GetDefaultFontSize() const override
  {
    return mockDefaultFontSize;
  }

  void SetDefaultFontSize(uint32_t size) override
  {
    mockDefaultFontSize = size;
  }

  bool IsJavaScriptEnabled() const override
  {
    return mockJavaScriptEnabled;
  }

  void EnableJavaScript(bool enabled) override
  {
    mockJavaScriptEnabled = enabled;
  }

  bool IsAutoFittingEnabled() const override
  {
    return mockAutoFittingEnabled;
  }

  void EnableAutoFitting(bool enabled) override
  {
    mockAutoFittingEnabled = enabled;
  }

  bool ArePluginsEnabled() const override
  {
    return mockPluginsEnabled;
  }

  void EnablePlugins(bool enabled) override
  {
    mockPluginsEnabled = enabled;
  }

  bool IsPrivateBrowsingEnabled() const override
  {
    return mockPrivateBrowsingEnabled;
  }

  void EnablePrivateBrowsing(bool enabled) override
  {
    mockPrivateBrowsingEnabled = enabled;
  }

  bool IsLinkMagnifierEnabled() const override
  {
    return mockLinkMagnifierEnabled;
  }

  void EnableLinkMagnifier(bool enabled) override
  {
    mockLinkMagnifierEnabled = enabled;
  }

  bool IsKeypadWithoutUserActionUsed() const override
  {
    return mockKeypadWithoutUserActionUsed;
  }

  void UseKeypadWithoutUserAction(bool used) override
  {
    mockKeypadWithoutUserActionUsed = used;
  }

  bool IsAutofillPasswordFormEnabled() const override
  {
    return mockAutofillPasswordFormEnabled;
  }

  void EnableAutofillPasswordForm(bool enabled) override
  {
    mockAutofillPasswordFormEnabled = enabled;
  }

  bool IsFormCandidateDataEnabled() const override
  {
    return mockFormCandidateDataEnabled;
  }

  void EnableFormCandidateData(bool enabled) override
  {
    mockFormCandidateDataEnabled = enabled;
  }

  bool IsTextSelectionEnabled() const override
  {
    return mockTextSelectionEnabled;
  }

  void EnableTextSelection(bool enabled) override
  {
    mockTextSelectionEnabled = enabled;
  }

  bool IsTextAutosizingEnabled() const override
  {
    return mockTextAutosizingEnable;
  }

  void EnableTextAutosizing(bool enabled) override
  {
    mockTextAutosizingEnable = enabled;
  }

  bool IsArrowScrollEnabled() const override
  {
    return mockArrowScrollEnable;
  }

  void EnableArrowScroll(bool enabled) override
  {
    mockArrowScrollEnable = enabled;
  }

  bool IsClipboardEnabled() const override
  {
    return mockClipboardEnabled;
  }

  void EnableClipboard(bool enabled) override
  {
    mockClipboardEnabled = enabled;
  }

  bool IsImePanelEnabled() const override
  {
    return mockImePanelEnabled;
  }

  void EnableImePanel(bool enabled) override
  {
    mockImePanelEnabled = enabled;
  }

  bool AreImagesLoadedAutomatically() const override
  {
    return mockImageLoadedAutomatically;
  }

  void AllowImagesLoadAutomatically(bool automatic) override
  {
    mockImageLoadedAutomatically = automatic;
  }

  std::string GetDefaultTextEncodingName() const override
  {
    return mockDefaultTextEncodingName;
  }

  void SetDefaultTextEncodingName(const std::string& defaultTextEncodingName) override
  {
    mockDefaultTextEncodingName = defaultTextEncodingName;
  }

  void AllowMixedContents(bool allowed) override
  {
  }

  void EnableSpatialNavigation(bool enabled) override
  {
  }

  void EnableWebSecurity(bool enabled) override
  {
  }

  void EnableCacheBuilder(bool enabled) override
  {
  }

  void UseScrollbarThumbFocusNotifications(bool used) override
  {
  }

  void EnableDoNotTrack(bool enabled) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.doNotTrackCalls;
    controls.lastSettingValue = enabled;
  }

  void AllowFileAccessFromExternalUrl(bool allowed) override
  {
  }

  void AllowScriptsOpenWindows(bool allowed) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.javaScriptPopupCalls;
    controls.lastSettingValue = allowed;
  }

  bool SetViewportMetaTag(bool enable) override
  {
    return true;
  }

  bool SetForceZoom(bool enable) override
  {
    return true;
  }

  bool IsZoomForced() const override
  {
    return true;
  }

  bool SetTextZoomEnabled(bool enable) override
  {
    return true;
  }

  bool IsTextZoomEnabled() const override
  {
    return true;
  }

  void SetExtraFeature(const std::string& feature, bool enable) override
  {
  }

  bool IsExtraFeatureEnabled(const std::string& feature) const override
  {
    return true;
  }

  void SetImeStyle(int style) override
  {
    mockImeStyle = style;
  }

  int GetImeStyle() const override
  {
    return mockImeStyle;
  }

  void EnableDragAndDrop(bool enable) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.dragDropCalls;
    controls.lastSettingValue = enable;
  }

  void SetSubtitleNotificationsEnabled(bool enabled) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.subtitleCalls;
    controls.lastSettingValue = enabled;
  }

  void SetMediaPlaybackNotificationsEnabled(bool enabled) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.mediaPlaybackNotificationCalls;
    controls.lastSettingValue = enabled;
  }

  void SetDefaultAudioInputDevice(const std::string& deviceId) const override
  {
  }

  bool SetExtraFeatureValue(const std::string& feature, const std::string& value) override
  {
    return false;
  }

  std::string GetExtraFeatureValue(const std::string& feature) const override
  {
    return {};
  }

private:
  int         mockDefaultFontSize;
  bool        mockJavaScriptEnabled;
  bool        mockAutoFittingEnabled;
  bool        mockPluginsEnabled;
  bool        mockPrivateBrowsingEnabled;
  bool        mockLinkMagnifierEnabled;
  bool        mockKeypadWithoutUserActionUsed;
  bool        mockAutofillPasswordFormEnabled;
  bool        mockFormCandidateDataEnabled;
  bool        mockTextSelectionEnabled;
  bool        mockTextAutosizingEnable;
  bool        mockArrowScrollEnable;
  bool        mockClipboardEnabled;
  bool        mockImePanelEnabled;
  bool        mockImageLoadedAutomatically;
  std::string mockDefaultTextEncodingName;
  int         mockImeStyle;
};

class MockWebEnginePlugin : public Dali::WebEnginePlugin, public Dali::WebEngineBrowserView
{
public:
  MockWebEnginePlugin()
  {
  }
  void Create(uint32_t width, uint32_t height, const std::string& locale, const std::string& timezoneId) override
  {
  }
  void Create(uint32_t width, uint32_t height, uint32_t argc, char** argv) override
  {
  }
  bool InitializeNativeImageRendering(uint32_t, uint32_t, const std::string&, const std::string&) override
  {
    return true;
  }
  WebEngineDirectRenderingSessionPtr InitializeDirectRendering(uint32_t, uint32_t, const std::string&, const std::string&) override
  {
    return {};
  }
  void Destroy() override
  {
  }
  WebEngineSettings& GetSettings() const override
  {
    return *((WebEngineSettings*)&settings);
  }
  WebEngineBackForwardList& GetBackForwardList() const override
  {
    return *((WebEngineBackForwardList*)&backForwardList);
  }
  void LoadUrl(const std::string& url) override
  {
  }
  std::string GetTitle() const override
  {
    return std::string();
  }
  Dali::PixelData GetFavicon() const override
  {
    return Dali::PixelData();
  }
  NativeImagePtr GetNativeImage() override
  {
    return nullptr;
  }
  bool IsIncognito() const override
  {
    return false;
  }
  void ChangeOrientation(int orientation) override
  {
  }
  std::string GetUrl() const override
  {
    return std::string();
  }
  void LoadHtmlString(const std::string& htmlString) override
  {
  }
  bool LoadHtmlStringOverrideCurrentEntry(const std::string& html, const std::string& basicUri, const std::string& unreachableUrl) override
  {
    return false;
  }
  bool LoadContents(const int8_t* contents, uint32_t contentSize, const std::string& mimeType, const std::string& encoding, const std::string& baseUri) override
  {
    return false;
  }
  void Reload() override
  {
  }
  bool ReloadWithoutCache() override
  {
    return false;
  }
  void StopLoading() override
  {
  }
  void Suspend() override
  {
  }
  void Resume() override
  {
  }
  void SuspendNetworkLoading() override
  {
  }
  void ResumeNetworkLoading() override
  {
  }
  bool AddCustomHeader(const std::string& name, const std::string& value) override
  {
    return false;
  }
  bool RemoveCustomHeader(const std::string& name) override
  {
    return false;
  }
  uint32_t StartInspectorServer(uint32_t port) override
  {
    return 0;
  }
  bool StopInspectorServer() override
  {
    return false;
  }
  void ScrollBy(int32_t deltaX, int32_t deltaY) override
  {
  }
  bool ScrollEdgeBy(int32_t deltaX, int32_t deltaY) override
  {
    return false;
  }
  void SetScrollPosition(int32_t x, int32_t y) override
  {
  }
  Dali::Vector2 GetScrollPosition() const override
  {
    return Dali::Vector2();
  }
  Dali::Vector2 GetScrollSize() const override
  {
    return Dali::Vector2();
  }
  Dali::Vector2 GetContentSize() const override
  {
    return Dali::Vector2();
  }
  bool CanGoForward() override
  {
    return false;
  }
  void GoForward() override
  {
  }
  bool CanGoBack() override
  {
    return false;
  }
  void GoBack() override
  {
  }
  void EvaluateJavaScript(const std::string& script, JavaScriptMessageHandlerCallback resultHandler) override
  {
  }
  void AddJavaScriptMessageHandler(const std::string& exposedObjectName, JavaScriptMessageHandlerCallback handler) override
  {
  }
  void RemoveJavaScriptMessageHandler(const std::string& exposedObjectName) override
  {
  }
  void AddJavaScriptEntireMessageHandler(const std::string& exposedObjectName, JavaScriptEntireMessageHandlerCallback handler) override
  {
  }
  void RegisterJavaScriptAlertCallback(JavaScriptAlertCallback callback) override
  {
  }
  void JavaScriptAlertReply() override
  {
  }
  void RegisterJavaScriptConfirmCallback(JavaScriptConfirmCallback callback) override
  {
  }
  void JavaScriptConfirmReply(bool confirmed) override
  {
  }
  void RegisterJavaScriptPromptCallback(JavaScriptPromptCallback callback) override
  {
  }
  void JavaScriptPromptReply(const std::string& result) override
  {
  }
  std::unique_ptr<Dali::WebEngineHitTest> CreateHitTest(int32_t x, int32_t y, Dali::WebEngineHitTest::HitTestMode mode) override
  {
    return nullptr;
  }
  bool CreateHitTestAsynchronously(int32_t x, int32_t y, Dali::WebEngineHitTest::HitTestMode mode, WebEngineHitTestCreatedCallback callback) override
  {
    return false;
  }
  void ClearHistory() override
  {
  }
  void ClearAllTilesResources() override
  {
  }
  std::string GetUserAgent() const override
  {
    return std::string();
  }
  void SetUserAgent(const std::string& userAgent) override
  {
  }
  void SetSize(uint32_t width, uint32_t height) override
  {
  }
  void SetDocumentBackgroundColor(Dali::Vector4 color) override
  {
  }
  void ClearTilesWhenHidden(bool cleared) override
  {
  }
  void SetTileCoverAreaMultiplier(float multiplier) override
  {
  }
  void EnableCursorByClient(bool enabled) override
  {
  }
  std::string GetSelectedText() const override
  {
    return std::string();
  }
  bool SendTouchEvent(const Dali::TouchEvent& touch) override
  {
    return false;
  }
  bool SendKeyEvent(const Dali::KeyEvent& event) override
  {
    return false;
  }
  void EnableMouseEvents(bool enabled) override
  {
  }
  void EnableKeyEvents(bool enabled) override
  {
  }
  void SetFocus(bool focused) override
  {
  }
  void SetPageZoomFactor(float zoomFactor) override
  {
    pageZoomFactor = zoomFactor;
  }
  float GetPageZoomFactor() const override
  {
    return pageZoomFactor;
  }
  void SetTextZoomFactor(float zoomFactor) override
  {
    textZoomFactor = zoomFactor;
  }
  float GetTextZoomFactor() const override
  {
    return textZoomFactor;
  }
  float GetLoadProgressPercentage() const override
  {
    return 0.0f;
  }
  void SetScaleFactor(float scaleFactor, Dali::Vector2 point) override
  {
  }
  float GetScaleFactor() const override
  {
    return 0.0f;
  }
  void ActivateAccessibility(bool activated) override
  {
  }
  Dali::Devel::Accessibility::Address GetAccessibilityAddress() override
  {
    return Dali::Devel::Accessibility::Address();
  }
  bool SetVisibility(bool visible) override
  {
    return false;
  }
  bool HighlightText(const std::string& text, FindOption options, uint32_t maxMatchCount) override
  {
    return false;
  }
  void AddDynamicCertificatePath(const std::string& host, const std::string& certPath) override
  {
  }
  Dali::PixelData GetScreenshot(Dali::BoundsInteger viewArea, float scaleFactor) override
  {
    return Dali::PixelData();
  }
  bool GetScreenshotAsynchronously(Dali::BoundsInteger viewArea, float scaleFactor, ScreenshotCapturedCallback callback) override
  {
    return false;
  }
  bool CheckVideoPlayingAsynchronously(VideoPlayingCallback callback) override
  {
    return false;
  }
  void RegisterGeolocationPermissionCallback(GeolocationPermissionCallback callback) override
  {
  }
  void UpdateDisplayArea(Dali::BoundsInteger displayArea) override
  {
  }
  void EnableVideoHole(bool enabled) override
  {
  }
  bool SendHoverEvent(const Dali::HoverEvent& event) override
  {
    return false;
  }
  bool SendWheelEvent(const Dali::WheelEvent& event) override
  {
    return false;
  }
  void ExitFullscreen() override
  {
  }
  void RegisterFrameRenderedCallback(WebEngineFrameRenderedCallback callback) override
  {
  }
  void RegisterPageLoadStartedCallback(WebEnginePageLoadCallback callback) override
  {
  }
  void RegisterPageLoadInProgressCallback(WebEnginePageLoadCallback callback) override
  {
  }
  void RegisterPageLoadFinishedCallback(WebEnginePageLoadCallback callback) override
  {
  }
  void RegisterPageLoadErrorCallback(WebEnginePageLoadErrorCallback callback) override
  {
  }
  void RegisterScrollEdgeReachedCallback(WebEngineScrollEdgeReachedCallback callback) override
  {
  }
  void RegisterOverScrolledCallback(WebEngineOverScrolledCallback callback) override
  {
  }
  void RegisterUrlChangedCallback(WebEngineUrlChangedCallback callback) override
  {
  }
  void RegisterFormRepostDecidedCallback(WebEngineFormRepostDecidedCallback callback) override
  {
  }
  void RegisterConsoleMessageReceivedCallback(WebEngineConsoleMessageReceivedCallback callback) override
  {
  }
  void RegisterResponsePolicyDecidedCallback(WebEngineResponsePolicyDecidedCallback callback) override
  {
  }
  void RegisterNavigationPolicyDecidedCallback(WebEngineNavigationPolicyDecidedCallback callback) override
  {
  }
  void RegisterNewWindowPolicyDecidedCallback(WebEngineNewWindowPolicyDecidedCallback callback) override
  {
  }
  void RegisterNewWindowCreatedCallback(WebEngineNewWindowCreatedCallback callback) override
  {
  }
  void RegisterCertificateConfirmedCallback(WebEngineCertificateCallback callback) override
  {
  }
  void RegisterSslCertificateChangedCallback(WebEngineCertificateCallback callback) override
  {
  }
  void RegisterHttpAuthHandlerCallback(WebEngineHttpAuthHandlerCallback callback) override
  {
  }
  void RegisterContextMenuShownCallback(WebEngineContextMenuShownCallback callback) override
  {
  }
  void RegisterContextMenuHiddenCallback(WebEngineContextMenuHiddenCallback callback) override
  {
  }
  void RegisterFullscreenEnteredCallback(WebEngineFullscreenEnteredCallback callback) override
  {
  }
  void RegisterFullscreenExitedCallback(WebEngineFullscreenExitedCallback callback) override
  {
  }
  void RegisterTextFoundCallback(WebEngineTextFoundCallback callback) override
  {
  }
  void GetPlainTextAsynchronously(PlainTextReceivedCallback callback) override
  {
  }
  void WebAuthenticationCancel() override
  {
  }
  void RegisterWebAuthDisplayQRCallback(WebEngineWebAuthDisplayQRCallback callback) override
  {
  }
  void RegisterWebAuthResponseCallback(WebEngineWebAuthResponseCallback callback) override
  {
  }
  void RegisterFileChooserRequestedCallback(WebEngineFileChooserRequestedCallback callback) override
  {
  }
  void RegisterWebProcessCrashedCallback(WebEngineWebProcessCrashedCallback callback) override
  {
  }
  void RegisterUserMediaPermissionRequestCallback(WebEngineUserMediaPermissionRequestCallback callback) override
  {
  }

  bool SetImePositionAndAlignment(Dali::Vector2 position, int alignment) override
  {
    return true;
  }

  void SetCursorThemeName(const std::string themeName) override
  {
  }

  void RegisterDeviceConnectionChangedCallback(Dali::WebEnginePlugin::WebEngineDeviceConnectionChangedCallback callback) override
  {
  }

  void RegisterDeviceListGetCallback(Dali::WebEnginePlugin::WebEngineDeviceListGetCallback callback) override
  {
  }

  void RegisterPlaybackVideoReadyCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoReadyCallback callback) override
  {
  }

  void RegisterPlaybackVideoStartedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoStartedCallback callback) override
  {
  }

  void RegisterPlaybackVideoFinishedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoFinishedCallback callback) override
  {
  }

  void RegisterPlaybackVideoStoppedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoStoppedCallback callback) override
  {
  }

  void RegisterPlaybackVideoPausedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoPausedCallback callback) override
  {
  }

  void FeedMouseWheel(bool yDirection, int step, int x, int y) override
  {
  }

  void SetVideoHole(bool enabled, bool isWaylandWindow) override
  {
  }

  bool RequestPageVisibility(PageVisibilityState state) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.pageVisibilityCalls;
    controls.lastPageVisibility = static_cast<int>(state);
    return controls.pageVisibilityResult;
  }

  void SetAtkUsageAllowed(bool allowed) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.atkCalls;
    controls.atkAllowed = allowed;
  }

  void SetCloseRequestedCallback(std::function<void()> callback) override
  {
    Test::WebEngine::GetBrowserControlsState().closeRequested = std::move(callback);
  }

  void SetImeOpenedCallback(std::function<void()> callback) override
  {
    Test::WebEngine::GetBrowserControlsState().imeOpened = std::move(callback);
  }

  void SetImeClosedCallback(std::function<void()> callback) override
  {
    Test::WebEngine::GetBrowserControlsState().imeClosed = std::move(callback);
  }

  void SetSoftwareAudioDecodingEnabled(bool enabled) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.softwareAudioCalls;
    controls.lastSettingValue = enabled;
  }

  void SetMousePointerSupportEnabled(bool enabled) override
  {
    auto& controls = Test::WebEngine::GetBrowserControlsState();
    ++controls.mousePointerCalls;
    controls.lastSettingValue = enabled;
  }

private:
  MockWebEngineSettings        settings;
  MockWebEngineBackForwardList backForwardList;
  float pageZoomFactor = 1.0f;
  float textZoomFactor = 1.0f;
};

class MockBrowserMediaWebEnginePlugin : public MockWebEnginePlugin, public Dali::WebEngineBrowserMediaView
{
public:
  void SetMediaPlaybackLoadStartedCallback(std::function<void(Dali::WebEngineMediaPlaybackInfo&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().playbackLoad = std::move(callback);
  }

  void SetMediaPlaybackVideoReadyCallback(std::function<void(Dali::WebEngineMediaPlaybackInfo&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().playbackVideoReady = std::move(callback);
  }

  void SetMediaPlaybackReadyCallback(std::function<void(Dali::WebEngineMediaPlaybackInfo&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().playbackReady = std::move(callback);
  }

  void SetMediaPlaybackStartedCallback(std::function<void(Dali::WebEngineMediaPlaybackInfo&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().playbackStart = std::move(callback);
  }

  void SetMediaPlaybackFinishedCallback(std::function<void(Dali::WebEngineMediaPlaybackInfo&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().playbackFinish = std::move(callback);
  }

  void SetMediaPlaybackStoppedCallback(std::function<void(Dali::WebEngineMediaPlaybackInfo&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().playbackStop = std::move(callback);
  }

  void SetAudioTracksChangedCallback(std::function<void(const Dali::WebEngineAudioTracksInfo&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().audioTracksChanged = std::move(callback);
  }

  void SetDrmInitDataReceivedCallback(std::function<void(const Dali::WebEngineDrmInitData&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().drmInitDataReceived = std::move(callback);
  }

  void SetDrmInitCompletedCallback(std::function<void(Dali::WebEngineDrmInitCompletionInfo&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().drmInitCompleted = std::move(callback);
  }

  void SetDrmErrorCallback(std::function<void(const Dali::WebEngineDrmError&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().drmError = std::move(callback);
  }

  void SetMediaPlayerMessageReceivedCallback(std::function<void(const std::string&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().mediaPlayerMessageReceived = std::move(callback);
  }

  void SetSubtitlePlaybackStartedCallback(std::function<void(const Dali::WebEngineSubtitleTrackInfo&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().subtitlePlaybackStarted = std::move(callback);
  }

  void SetSubtitlePlaybackPausedCallback(std::function<void()> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().subtitlePlaybackPaused = std::move(callback);
  }

  void SetSubtitlePlaybackResumedCallback(std::function<void()> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().subtitlePlaybackResumed = std::move(callback);
  }

  void SetSubtitlePlaybackStoppedCallback(std::function<void()> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().subtitlePlaybackStopped = std::move(callback);
  }

  void SetSubtitleVisibilityChangedCallback(std::function<void(bool)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().subtitleVisibilityChanged = std::move(callback);
  }

  void SetSubtitleSeekStartedCallback(std::function<void(double)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().subtitleSeekStarted = std::move(callback);
  }

  void SetSubtitleSeekCompletedCallback(std::function<void()> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().subtitleSeekCompleted = std::move(callback);
  }

  void SetSubtitleDataReceivedCallback(std::function<void(const Dali::WebEngineSubtitleData&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().subtitleDataReceived = std::move(callback);
  }

  void SetSubtitleLanguages(const std::string& languages) override
  {
    auto& media = Test::WebEngine::GetBrowserMediaState();
    ++media.subtitleLanguagesCalls;
    media.subtitleLanguages = languages;
  }

  void SetDownloadableFontDescriptorReceivedCallback(std::function<void(const Dali::WebEngineDownloadableFontDescriptor&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().downloadableFontDescriptorReceived = std::move(callback);
  }

  void SetParentalRatingCheckRequestedCallback(std::function<void(const Dali::WebEngineParentalRatingInfo&)> callback) override
  {
    Test::WebEngine::GetBrowserMediaState().parentalRatingCheckRequested = std::move(callback);
  }

  void SetParentalRatingCheckResult(const std::string& mediaUrl, bool passed) override
  {
    Test::WebEngine::GetBrowserMediaState().parentalRatingCheckResults.emplace_back(mediaUrl, passed);
  }

  void SetBroadcastDecoder(HardwareDecoder decoder) override
  {
    Test::WebEngine::GetBrowserMediaState().broadcastDecoders.push_back(decoder);
  }

  HardwareDecoderCapability GetHardwareDecoderCapability() override
  {
    return Test::WebEngine::GetBrowserMediaState().hardwareDecoderCapability;
  }

  void ReleaseMediaPlayers() override
  {
    ++Test::WebEngine::GetBrowserMediaState().releaseMediaPlayersCalls;
  }

  void SetNextMediaForMediaSwitch(int32_t mediaId) override
  {
    Test::WebEngine::GetBrowserMediaState().nextMediaIds.push_back(mediaId);
  }

  void PlayMedia(int32_t mediaId) override
  {
    Test::WebEngine::GetBrowserMediaState().playedMediaIds.push_back(mediaId);
  }

  void PauseMedia(int32_t mediaId) override
  {
    Test::WebEngine::GetBrowserMediaState().pausedMediaIds.push_back(mediaId);
  }

  void SetMediaVisibility(int32_t mediaId, bool visible) override
  {
    Test::WebEngine::GetBrowserMediaState().mediaVisibilities.emplace_back(mediaId, visible);
  }

  void SetMediaGeometry(const Dali::Rect<int32_t>& geometry) override
  {
    Test::WebEngine::GetBrowserMediaState().mediaGeometries.push_back(geometry);
  }

  double GetMediaCurrentTime() override
  {
    return Test::WebEngine::GetBrowserMediaState().mediaCurrentTime;
  }

  bool SetActiveDrmSystem(const std::string& drmSystemId) override
  {
    auto& media = Test::WebEngine::GetBrowserMediaState();
    media.activeDrmSystems.push_back(drmSystemId);
    return media.activeDrmSystemResult;
  }

  bool SetMediaTranslatedUrl(const std::string& url) override
  {
    auto& media = Test::WebEngine::GetBrowserMediaState();
    media.mediaTranslatedUrls.push_back(url);
    return media.mediaTranslatedUrlResult;
  }
};

class MockNativeWebEnginePlugin : public MockBrowserMediaWebEnginePlugin, public Dali::Integration::WebEngineNativeHandleProvider
{
public:
  Dali::Any nativeHandle;
  Dali::Any GetNativeHandle() const override
  {
    return nativeHandle;
  }
};

Dali::WebEnginePlugin* GetWebEnginePlugin()
{
  static MockBrowserMediaWebEnginePlugin plugin;
  static MockWebEnginePlugin pluginWithoutBrowserMedia;
  if(Test::WebEngine::GetBrowserMediaState().unsupported)
  {
    return &pluginWithoutBrowserMedia;
  }
  return &plugin;
}

class MockWebEngineRequestInterceptor : public WebEngineRequestInterceptor
{
public:
  MockWebEngineRequestInterceptor()
  {
  }

  Dali::WebEnginePlugin* GetWebEngine() const override
  {
    return GetWebEnginePlugin();
  }

  std::string GetUrl() const override
  {
    return "http://test.html";
  }

  Dali::Property::Map GetHeaders() const override
  {
    return mockHeadersMap;
  }

  std::string GetMethod() const override
  {
    return "GET";
  }

  bool Ignore() override
  {
    return true;
  }

  bool SetResponseStatus(int statusCode, const std::string& customedStatusText) override
  {
    return true;
  }

  bool AddResponseHeader(const std::string& fieldName, const std::string& fieldValue) override
  {
    mockHeadersMap.Add(ToDaliString(fieldName), ToDaliString(fieldValue));
    return true;
  }

  bool AddResponseHeaders(const Dali::Property::Map& headers) override
  {
    mockHeadersMap.Merge(headers);
    return true;
  }

  bool AddResponseBody(const int8_t* body, uint32_t length) override
  {
    return true;
  }

  bool AddResponse(const std::string& headers, const int8_t* body, uint32_t length) override
  {
    return true;
  }

  bool WriteResponseChunk(const int8_t* chunk, uint32_t length) override
  {
    return true;
  }

private:
  Dali::Property::Map mockHeadersMap;
};

class MockUserMediaPermissionRequest : public Dali::WebEngineUserMediaPermissionRequest
{
public:
  MockUserMediaPermissionRequest()
  {
  }
  void Set(bool allowed) const override
  {
  }
  bool Suspend() const override
  {
    return true;
  }
};

class MockFileChooserRequestRequest : public Dali::WebEngineFileChooserRequest
{
public:
  MockFileChooserRequestRequest()
  {
  }
  bool MultipleFilesAllowed() const override
  {
    return false;
  }
  std::vector<std::string> AcceptedMimetypes() const override
  {
    std::vector<std::string> mimetypes;
    mimetypes.push_back(std::string("image/png"));
    mimetypes.push_back(std::string("image/jpeg"));
    return mimetypes;
  }
  bool Cancel() override
  {
    return false;
  }
  bool ChooseFiles(const std::vector<std::string> files) override
  {
    return false;
  }
  bool ChooseFile(const std::string file) override
  {
    return false;
  }
};

class WebEngine : public Dali::BaseObject
{
public:
  mutable MockNativeWebEnginePlugin mNativePlugin;
  Dali::WebEngineProfilePtr mRuntimeProfile;
  bool mIncognito = false;
  WebEngine()
  : mUrl(),
    mCurrentPlusOnePos(0),
    mUserAgent(),
    mEvaluating(false),
    mScrollPosition(0, 0),
    mScrollSize(500, 500),
    mContentSize(500, 500)
  {
    gInstanceCount++;
    if(gInstanceCount == 1) // only first web engine need be saved.
    {
      gInstance = this;
    }

    mockWebEngineSettings        = new MockWebEngineSettings();
    mockWebEngineBackForwardList = new MockWebEngineBackForwardList();
  }

  virtual ~WebEngine()
  {
    gInstanceCount--;
    if(!gInstanceCount)
    {
      gInstance = nullptr;
    }

    delete mockWebEngineSettings;
    delete mockWebEngineBackForwardList;
  }

  Dali::WebEngineSettings& GetSettings() const
  {
    return *mockWebEngineSettings;
  }

  Dali::WebEngineBackForwardList& GetBackForwardList() const
  {
    return *mockWebEngineBackForwardList;
  }

  void LoadUrl(const std::string& url)
  {
    mUrl = url;
    SetAccessibilityAddress();
    ConnectToGlobalSignal(&OnLoadUrl);

    if(gWebAccessible)
    {
      gWebAccessible->OnChildrenChanged();
    }
  }

  std::string GetUrl() const
  {
    return mUrl;
  }

  std::string GetTitle() const
  {
    return std::string("title");
  }

  Dali::PixelData GetFavicon() const
  {
    static int testGetFaviconCount = 0;
    if(testGetFaviconCount == 0)
    {
      testGetFaviconCount++;
      uint8_t* faviconData = new uint8_t[16];
      memset(faviconData, 0xff, 16);
      return Dali::PixelData::New(faviconData, 16, 2, 2, Dali::Pixel::Format::RGBA8888, Dali::PixelData::ReleaseFunction::DELETE_ARRAY);
    }
    else
    {
      return Dali::PixelData();
    }
  }

  bool CanGoForward() const
  {
    return mHistory.size() > mCurrentPlusOnePos;
  }

  void GoForward()
  {
    ConnectToGlobalSignal(&OnGoForward);
  }

  bool CanGoBack() const
  {
    return mCurrentPlusOnePos > 1;
  }

  void GoBack()
  {
    ConnectToGlobalSignal(&OnGoBack);
  }

  void EvaluateJavaScript(const std::string& script, std::function<void(const std::string&)> resultHandler)
  {
    if(resultHandler)
    {
      if(!mEvaluating)
      {
        ConnectToGlobalSignal(&OnEvaluteJavaScript);
      }
      mResultCallbacks.push_back(resultHandler);
    }
  }

  void RegisterJavaScriptAlertCallback(Dali::WebEnginePlugin::JavaScriptAlertCallback callback)
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnJavaScriptAlert);
      mJavaScriptAlertCallback = callback;
    }
  }

  void RegisterJavaScriptConfirmCallback(Dali::WebEnginePlugin::JavaScriptConfirmCallback callback)
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnJavaScriptConfirm);
      mJavaScriptConfirmCallback = callback;
    }
  }

  void RegisterJavaScriptPromptCallback(Dali::WebEnginePlugin::JavaScriptPromptCallback callback)
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnJavaScriptPrompt);
      mJavaScriptPromptCallback = callback;
    }
  }

  std::unique_ptr<Dali::WebEngineHitTest> CreateHitTest(int32_t x, int32_t y, Dali::WebEngineHitTest::HitTestMode mode)
  {
    std::unique_ptr<Dali::WebEngineHitTest> hitTest(new MockWebEngineHitTest());
    return hitTest;
  }

  bool CreateHitTestAsynchronously(int32_t x, int32_t y, Dali::WebEngineHitTest::HitTestMode mode, Dali::WebEnginePlugin::WebEngineHitTestCreatedCallback callback)
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnHitTestCreated);
      mHitTestCreatedCallback = callback;
    }
    return true;
  }

  void ClearHistory()
  {
    ConnectToGlobalSignal(&OnClearHistory);
  }

  std::string GetUserAgent() const
  {
    return mUserAgent;
  }

  void SetUserAgent(const std::string& userAgent)
  {
    mUserAgent = userAgent;
  }

  void ScrollBy(int32_t dx, int32_t dy)
  {
    mScrollPosition += Dali::Vector2(static_cast<float>(dx), static_cast<float>(dy));
    if(mScrollPosition.y + mScrollSize.height > mContentSize.height)
    {
      ConnectToGlobalSignal(&OnScrollEdge);
    }
  }

  bool ScrollEdgeBy(int32_t dx, int32_t dy)
  {
    mScrollPosition += Dali::Vector2(static_cast<float>(dx), static_cast<float>(dy));
    if(mScrollPosition.y + mScrollSize.height > mContentSize.height)
    {
      ConnectToGlobalSignal(&OnScrollEdge);
    }
    return true;
  }

  void SetScrollPosition(int32_t x, int32_t y)
  {
    mScrollPosition.x = static_cast<float>(x);
    mScrollPosition.y = static_cast<float>(y);
  }

  Dali::Vector2 GetScrollPosition() const
  {
    return mScrollPosition;
  }

  Dali::Vector2 GetScrollSize() const
  {
    return mScrollSize;
  }

  Dali::Vector2 GetContentSize() const
  {
    return mContentSize;
  }

  void SetPageZoomFactor(float zoomFactor)
  {
    mPageZoomFactor = zoomFactor;
  }

  float GetPageZoomFactor() const
  {
    return mPageZoomFactor;
  }

  void SetTextZoomFactor(float zoomFactor)
  {
    mTextZoomFactor = zoomFactor;
  }

  float GetTextZoomFactor() const
  {
    return mTextZoomFactor;
  }

  float GetLoadProgressPercentage() const
  {
    return 0.5f;
  }

  void SetScaleFactor(float scaleFactor, Dali::Vector2 point)
  {
    mScaleFactor = scaleFactor;
  }

  float GetScaleFactor() const
  {
    return mScaleFactor;
  }

  bool SetVisibility(bool visible)
  {
    mVisible = visible;
    return true;
  }

  Dali::Devel::Accessibility::Address GetAccessibilityAddress()
  {
    return mAccessibilityAddress;
  }

  void SetAccessibilityAddress()
  {
    mAccessibilityAddress = gWebAccessibleActivatedAddress;
  }

  Dali::PixelData GetScreenshot(Dali::BoundsInteger viewArea, float scaleFactor)
  {
    uint32_t bufferSize = viewArea.width * viewArea.height * 4;
    uint8_t* pixel      = new uint8_t[bufferSize];
    memset(pixel, 0xff, bufferSize);
    return Dali::PixelData::New(pixel, bufferSize, viewArea.width, viewArea.height, Dali::Pixel::Format::RGBA8888, Dali::PixelData::ReleaseFunction::DELETE_ARRAY);
  }

  bool GetScreenshotAsynchronously(Dali::BoundsInteger viewArea, float scaleFactor, Dali::WebEnginePlugin::ScreenshotCapturedCallback callback)
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnScreenshotCaptured);
      mScreenshotCapturedCallback = callback;
    }
    return true;
  }

  bool CheckVideoPlayingAsynchronously(Dali::WebEnginePlugin::VideoPlayingCallback callback)
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnVideoPlaying);
      mVideoPlayingCallback = callback;
    }
    return true;
  }

  void RegisterGeolocationPermissionCallback(Dali::WebEnginePlugin::GeolocationPermissionCallback callback)
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnGeolocationPermission);
      mGeolocationPermissionCallback = callback;
    }
  }

  void RegisterFrameRenderedCallback(Dali::WebEnginePlugin::WebEngineFrameRenderedCallback callback)
  {
    mFrameRenderedCallback = callback;
  }

  void RegisterPageLoadStartedCallback(Dali::WebEnginePlugin::WebEnginePageLoadCallback callback)
  {
    mPageLoadStartedCallback = callback;
  }

  void RegisterPageLoadInProgressCallback(Dali::WebEnginePlugin::WebEnginePageLoadCallback callback)
  {
    mPageLoadInProgressCallback = callback;
  }

  void RegisterPageLoadFinishedCallback(Dali::WebEnginePlugin::WebEnginePageLoadCallback callback)
  {
    mPageLoadFinishedCallback = callback;
  }

  void RegisterPageLoadErrorCallback(Dali::WebEnginePlugin::WebEnginePageLoadErrorCallback callback)
  {
    mPageLoadErrorCallback = callback;
  }

  void RegisterScrollEdgeReachedCallback(Dali::WebEnginePlugin::WebEngineScrollEdgeReachedCallback callback)
  {
    mScrollEdgeReachedCallback = callback;
  }

  void RegisterOverScrolledCallback(Dali::WebEnginePlugin::WebEngineOverScrolledCallback callback)
  {
    mOverScrolledCallback = callback;
  }

  void RegisterUrlChangedCallback(Dali::WebEnginePlugin::WebEngineUrlChangedCallback callback)
  {
    mUrlChangedCallback = callback;
  }

  void RegisterFormRepostDecidedCallback(Dali::WebEnginePlugin::WebEngineFormRepostDecidedCallback callback)
  {
    mFormRepostDecidedCallback = callback;
  }

  void RegisterConsoleMessageReceivedCallback(Dali::WebEnginePlugin::WebEngineConsoleMessageReceivedCallback callback)
  {
    mConsoleMessageCallback = callback;
  }

  void RegisterResponsePolicyDecidedCallback(Dali::WebEnginePlugin::WebEngineResponsePolicyDecidedCallback callback)
  {
    mResponsePolicyDecisionCallback = callback;
  }

  void RegisterNavigationPolicyDecidedCallback(Dali::WebEnginePlugin::WebEngineNavigationPolicyDecidedCallback callback)
  {
    mNavigationPolicyDecisionCallback = callback;
  }

  void RegisterNewWindowCreatedCallback(Dali::WebEnginePlugin::WebEngineNewWindowCreatedCallback callback)
  {
    mNewWindowCreatedCallback = callback;
  }

  void RegisterCertificateConfirmedCallback(Dali::WebEnginePlugin::WebEngineCertificateCallback callback)
  {
    mCertificateConfirmCallback = callback;
  }

  void RegisterSslCertificateChangedCallback(Dali::WebEnginePlugin::WebEngineCertificateCallback callback)
  {
    mSslCertificateChangedCallback = callback;
  }

  void RegisterHttpAuthHandlerCallback(Dali::WebEnginePlugin::WebEngineHttpAuthHandlerCallback callback)
  {
    mHttpAuthHandlerCallback = callback;
  }

  void RegisterContextMenuShownCallback(Dali::WebEnginePlugin::WebEngineContextMenuShownCallback callback)
  {
    mContextMenuShownCallback = callback;
  }

  void RegisterContextMenuHiddenCallback(Dali::WebEnginePlugin::WebEngineContextMenuHiddenCallback callback)
  {
    mContextMenuHiddenCallback = callback;
  }

  void GetPlainTextAsynchronously(Dali::WebEnginePlugin::PlainTextReceivedCallback callback)
  {
    if(callback)
    {
      ConnectToGlobalSignal(&OnPlainTextReceived);
      mPlainTextReceivedCallback = callback;
    }
  }

  void RegisterNewWindowPolicyDecidedCallback(Dali::WebEnginePlugin::WebEngineNewWindowPolicyDecidedCallback callback)
  {
    mNewWindowPolicyDecidedCallback = callback;
  }

  void RegisterFullscreenEnteredCallback(Dali::WebEnginePlugin::WebEngineFullscreenEnteredCallback callback)
  {
    mFullscreenEnteredCallback = callback;
  }

  void RegisterFullscreenExitedCallback(Dali::WebEnginePlugin::WebEngineFullscreenExitedCallback callback)
  {
    mFullscreenExitedCallback = callback;
  }

  void RegisterTextFoundCallback(Dali::WebEnginePlugin::WebEngineTextFoundCallback callback)
  {
    mTextFoundCallback = callback;
  }

  void WebAuthenticationCancel()
  {
    mWebAuthenticationCancel = true;
  }

  void RegisterWebAuthDisplayQRCallback(Dali::WebEnginePlugin::WebEngineWebAuthDisplayQRCallback callback)
  {
    mWebAuthDisplayQRCallback = callback;
  }

  void RegisterWebAuthResponseCallback(Dali::WebEnginePlugin::WebEngineWebAuthResponseCallback callback)
  {
    mWebAuthResponseCallback = callback;
  }

  void RegisterFileChooserRequestedCallback(Dali::WebEnginePlugin::WebEngineFileChooserRequestedCallback callback)
  {
    mFileChooserRequestedCallback = callback;
  }

  void RegisterWebProcessCrashedCallback(Dali::WebEnginePlugin::WebEngineWebProcessCrashedCallback callback)
  {
    mWebProcessCrashedCallback = callback;
  }

  void RegisterUserMediaPermissionRequestCallback(Dali::WebEnginePlugin::WebEngineUserMediaPermissionRequestCallback callback)
  {
    mUserMediaPermissionRequestCallback = callback;
  }

  bool SetImePositionAndAlignment(Dali::Vector2 position, int alignment)
  {
    return true;
  }

  void SetCursorThemeName(const std::string themeName)
  {
  }

  void RegisterDeviceConnectionChangedCallback(Dali::WebEnginePlugin::WebEngineDeviceConnectionChangedCallback callback)
  {
  }

  void RegisterDeviceListGetCallback(Dali::WebEnginePlugin::WebEngineDeviceListGetCallback callback)
  {
  }

  void RegisterPlaybackVideoReadyCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoReadyCallback callback)
  {
    mPlaybackVideoReadyCallback = callback;
  }

  void RegisterPlaybackVideoStartedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoStartedCallback callback)
  {
    mPlaybackVideoStartedCallback = callback;
  }

  void RegisterPlaybackVideoFinishedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoFinishedCallback callback)
  {
    mPlaybackVideoFinishedCallback = callback;
  }

  void RegisterPlaybackVideoStoppedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoStoppedCallback callback)
  {
    mPlaybackVideoStoppedCallback = callback;
  }

  void RegisterPlaybackVideoPausedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoPausedCallback callback)
  {
    mPlaybackVideoPausedCallback = callback;
  }

  void FeedMouseWheel(bool yDirection, int step, int x, int y)
  {
  }

  void SetVideoHole(bool enabled, bool isWaylandWindow)
  {
  }

  Dali::NativeImageInterfacePtr mNativeImageInterface;
  std::string              mUrl;
  std::vector<std::string> mHistory;
  size_t                   mCurrentPlusOnePos;
  std::string              mUserAgent;

  bool  mEvaluating;
  float mPageZoomFactor;
  float mTextZoomFactor;
  float mScaleFactor;
  bool  mVisible;
  int   mFocusSetCallCount{0};
  bool  mFocused{false};

  Dali::Vector2                       mScrollPosition;
  Dali::Vector2                       mScrollSize;
  Dali::Vector2                       mContentSize;
  WebEngineBackForwardList*           mockWebEngineBackForwardList;
  WebEngineSettings*                  mockWebEngineSettings;
  Dali::Devel::Accessibility::Address mAccessibilityAddress{};

  std::vector<Dali::WebEnginePlugin::JavaScriptMessageHandlerCallback> mResultCallbacks;
  std::function<void(const std::string&)> mMessageCallback;
  std::function<void(const std::string&, const std::string&)> mEntireMessageCallback;

  Dali::WebEnginePlugin::WebEnginePageLoadCallback                   mPageLoadStartedCallback;
  Dali::WebEnginePlugin::WebEnginePageLoadCallback                   mPageLoadInProgressCallback;
  Dali::WebEnginePlugin::WebEnginePageLoadCallback                   mPageLoadFinishedCallback;
  Dali::WebEnginePlugin::WebEnginePageLoadErrorCallback              mPageLoadErrorCallback;
  Dali::WebEnginePlugin::WebEngineScrollEdgeReachedCallback          mScrollEdgeReachedCallback;
  Dali::WebEnginePlugin::WebEngineOverScrolledCallback               mOverScrolledCallback;
  Dali::WebEnginePlugin::WebEngineUrlChangedCallback                 mUrlChangedCallback;
  Dali::WebEnginePlugin::WebEngineFormRepostDecidedCallback          mFormRepostDecidedCallback;
  Dali::WebEnginePlugin::WebEngineFrameRenderedCallback              mFrameRenderedCallback;
  Dali::WebEnginePlugin::WebEngineConsoleMessageReceivedCallback     mConsoleMessageCallback;
  Dali::WebEnginePlugin::WebEngineResponsePolicyDecidedCallback      mResponsePolicyDecisionCallback;
  Dali::WebEnginePlugin::WebEngineNavigationPolicyDecidedCallback    mNavigationPolicyDecisionCallback;
  Dali::WebEnginePlugin::WebEngineNewWindowCreatedCallback           mNewWindowCreatedCallback;
  Dali::WebEnginePlugin::WebEngineCertificateCallback                mCertificateConfirmCallback;
  Dali::WebEnginePlugin::WebEngineCertificateCallback                mSslCertificateChangedCallback;
  Dali::WebEnginePlugin::WebEngineHttpAuthHandlerCallback            mHttpAuthHandlerCallback;
  Dali::WebEnginePlugin::WebEngineContextMenuShownCallback           mContextMenuShownCallback;
  Dali::WebEnginePlugin::WebEngineContextMenuHiddenCallback          mContextMenuHiddenCallback;
  Dali::WebEnginePlugin::JavaScriptAlertCallback                     mJavaScriptAlertCallback;
  Dali::WebEnginePlugin::JavaScriptConfirmCallback                   mJavaScriptConfirmCallback;
  Dali::WebEnginePlugin::JavaScriptPromptCallback                    mJavaScriptPromptCallback;
  Dali::WebEnginePlugin::ScreenshotCapturedCallback                  mScreenshotCapturedCallback;
  Dali::WebEnginePlugin::VideoPlayingCallback                        mVideoPlayingCallback;
  Dali::WebEnginePlugin::GeolocationPermissionCallback               mGeolocationPermissionCallback;
  Dali::WebEnginePlugin::WebEngineHitTestCreatedCallback             mHitTestCreatedCallback;
  Dali::WebEnginePlugin::PlainTextReceivedCallback                   mPlainTextReceivedCallback;
  Dali::WebEnginePlugin::WebEngineNewWindowPolicyDecidedCallback     mNewWindowPolicyDecidedCallback;
  Dali::WebEnginePlugin::WebEngineFullscreenEnteredCallback          mFullscreenEnteredCallback;
  Dali::WebEnginePlugin::WebEngineFullscreenExitedCallback           mFullscreenExitedCallback;
  Dali::WebEnginePlugin::WebEngineTextFoundCallback                  mTextFoundCallback;
  bool                                                               mWebAuthenticationCancel;
  Dali::WebEnginePlugin::WebEngineWebAuthDisplayQRCallback           mWebAuthDisplayQRCallback;
  Dali::WebEnginePlugin::WebEngineWebAuthResponseCallback            mWebAuthResponseCallback;
  Dali::WebEnginePlugin::WebEngineFileChooserRequestedCallback       mFileChooserRequestedCallback;
  Dali::WebEnginePlugin::WebEngineWebProcessCrashedCallback          mWebProcessCrashedCallback;
  Dali::WebEnginePlugin::WebEngineUserMediaPermissionRequestCallback mUserMediaPermissionRequestCallback;
  Dali::WebEnginePlugin::WebEnginePlaybackVideoReadyCallback         mPlaybackVideoReadyCallback;
  Dali::WebEnginePlugin::WebEnginePlaybackVideoStartedCallback       mPlaybackVideoStartedCallback;
  Dali::WebEnginePlugin::WebEnginePlaybackVideoFinishedCallback      mPlaybackVideoFinishedCallback;
  Dali::WebEnginePlugin::WebEnginePlaybackVideoStoppedCallback       mPlaybackVideoStoppedCallback;
  Dali::WebEnginePlugin::WebEnginePlaybackVideoPausedCallback        mPlaybackVideoPausedCallback;
};

namespace
{
bool OnGoBack()
{
  DisconnectFromGlobalSignal(&OnGoBack);

  if(gInstance && gInstance->CanGoBack())
  {
    gInstance->mCurrentPlusOnePos--;
  }
  return false;
}

bool OnGoForward()
{
  DisconnectFromGlobalSignal(&OnGoForward);

  if(gInstance && gInstance->CanGoForward())
  {
    gInstance->mCurrentPlusOnePos++;
  }
  return false;
}

bool OnLoadUrl()
{
  DisconnectFromGlobalSignal(&OnLoadUrl);

  if(gInstance)
  {
    if(gInstance->mHistory.size() > gInstance->mCurrentPlusOnePos)
    {
      gInstance->mHistory.erase(gInstance->mHistory.begin() + gInstance->mCurrentPlusOnePos, gInstance->mHistory.end());
    }
    gInstance->mHistory.push_back(gInstance->mUrl);
    gInstance->mCurrentPlusOnePos++;
    if(gInstance->mPageLoadStartedCallback)
    {
      gInstance->mPageLoadStartedCallback(gInstance->mUrl);
    }
    if(gInstance->mPageLoadInProgressCallback)
    {
      gInstance->mPageLoadInProgressCallback(gInstance->mUrl);
    }
    if(gInstance->mPageLoadFinishedCallback)
    {
      gInstance->mPageLoadFinishedCallback(gInstance->mUrl);
    }
    if(gInstance->mPageLoadErrorCallback)
    {
      std::unique_ptr<Dali::WebEngineLoadError> error(new MockWebEngineLoadError(gInstance->mUrl));
      gInstance->mPageLoadErrorCallback(std::move(error));
    }
    if(gInstance->mUrlChangedCallback)
    {
      gInstance->mUrlChangedCallback("http://new-test");
    }
    if(gInstance->mFormRepostDecidedCallback)
    {
      std::unique_ptr<Dali::WebEngineFormRepostDecision> repostDecision(new MockWebEngineFormRepostDecision());
      gInstance->mFormRepostDecidedCallback(std::move(repostDecision));
    }
    if(gInstance->mFrameRenderedCallback)
    {
      gInstance->mFrameRenderedCallback();
    }
    if(gInstance->mConsoleMessageCallback)
    {
      std::unique_ptr<Dali::WebEngineConsoleMessage> message(new MockWebEngineConsoleMessage());
      gInstance->mConsoleMessageCallback(std::move(message));
    }
    if(gInstance->mResponsePolicyDecisionCallback)
    {
      std::unique_ptr<Dali::WebEnginePolicyDecision> policyDecision(new MockWebEnginePolicyDecision());
      gInstance->mResponsePolicyDecisionCallback(std::move(policyDecision));
    }
    if(gInstance->mNavigationPolicyDecisionCallback)
    {
      std::unique_ptr<Dali::WebEnginePolicyDecision> policyDecision(new MockWebEnginePolicyDecision());
      gInstance->mNavigationPolicyDecisionCallback(std::move(policyDecision));
    }
    if(gInstance->mNewWindowCreatedCallback)
    {
      Dali::WebEnginePlugin* plugin = 0;
      gInstance->mNewWindowCreatedCallback(plugin);
    }
    if(gInstance->mCertificateConfirmCallback)
    {
      std::unique_ptr<Dali::WebEngineCertificate> certificate(new MockWebEngineCertificate());
      gInstance->mCertificateConfirmCallback(std::move(certificate));
    }
    if(gInstance->mSslCertificateChangedCallback)
    {
      std::unique_ptr<Dali::WebEngineCertificate> sslCertificate(new MockWebEngineCertificate());
      gInstance->mSslCertificateChangedCallback(std::move(sslCertificate));
    }
    if(gInstance->mHttpAuthHandlerCallback)
    {
      std::unique_ptr<Dali::WebEngineHttpAuthHandler> handler(new MockWebEngineHttpAuthHandler());
      gInstance->mHttpAuthHandlerCallback(std::move(handler));
    }
    if(gInstance->mContextMenuShownCallback)
    {
      std::unique_ptr<Dali::WebEngineContextMenu> menu(new MockWebEngineContextMenu());
      gInstance->mContextMenuShownCallback(std::move(menu));
    }
    if(gInstance->mContextMenuHiddenCallback)
    {
      std::unique_ptr<Dali::WebEngineContextMenu> hiddenMenu(new MockWebEngineContextMenu());
      gInstance->mContextMenuHiddenCallback(std::move(hiddenMenu));
    }
    if(gInstance->mNewWindowPolicyDecidedCallback)
    {
      std::unique_ptr<Dali::WebEnginePolicyDecision> policyDecision(new MockWebEnginePolicyDecision());
      gInstance->mNewWindowPolicyDecidedCallback(std::move(policyDecision));
    }
    if(gInstance->mFullscreenEnteredCallback)
    {
      gInstance->mFullscreenEnteredCallback();
    }
    if(gInstance->mFullscreenExitedCallback)
    {
      gInstance->mFullscreenExitedCallback();
    }
    if(gInstance->mTextFoundCallback)
    {
      gInstance->mTextFoundCallback(1);
    }
    if(gInstance->mWebAuthDisplayQRCallback)
    {
      gInstance->mWebAuthDisplayQRCallback("test-string");
    }
    if(gInstance->mWebAuthResponseCallback)
    {
      gInstance->mWebAuthResponseCallback();
    }
    if(gInstance->mFileChooserRequestedCallback)
    {
      std::unique_ptr<Dali::WebEngineFileChooserRequest> request(new MockFileChooserRequestRequest());
      gInstance->mFileChooserRequestedCallback(std::move(request));
    }
    if(gInstance->mWebProcessCrashedCallback)
    {
      gInstance->mWebProcessCrashedCallback();
    }
    if(gInstance->mUserMediaPermissionRequestCallback)
    {
      std::unique_ptr<Dali::WebEngineUserMediaPermissionRequest> request(new MockUserMediaPermissionRequest());
      gInstance->mUserMediaPermissionRequestCallback(request.get(), "message");
    }
    if(gInstance->mPlaybackVideoReadyCallback)
    {
      gInstance->mPlaybackVideoReadyCallback();
    }
    if(gInstance->mPlaybackVideoStartedCallback)
    {
      gInstance->mPlaybackVideoStartedCallback();
    }
    if(gInstance->mPlaybackVideoFinishedCallback)
    {
      gInstance->mPlaybackVideoFinishedCallback();
    }
    if(gInstance->mPlaybackVideoStoppedCallback)
    {
      gInstance->mPlaybackVideoStoppedCallback();
    }
    if(gInstance->mPlaybackVideoPausedCallback)
    {
      gInstance->mPlaybackVideoPausedCallback();
    }
  }
  return false;
}

bool OnScrollEdge()
{
  DisconnectFromGlobalSignal(&OnScrollEdge);

  if(gInstance && gInstance->mScrollEdgeReachedCallback)
  {
    gInstance->mScrollEdgeReachedCallback(Dali::WebEnginePlugin::ScrollEdge::BOTTOM);
  }

  return false;
}

bool OnEvaluteJavaScript()
{
  DisconnectFromGlobalSignal(&OnEvaluteJavaScript);

  if(gInstance)
  {
    for(auto& func : gInstance->mResultCallbacks)
    {
      func("undefined");
    }
    gInstance->mResultCallbacks.clear();
  }
  return false;
}

bool OnJavaScriptAlert()
{
  DisconnectFromGlobalSignal(&OnJavaScriptAlert);
  if(gInstance)
  {
    gInstance->mJavaScriptAlertCallback("this is an alert popup.");
  }
  return false;
}

bool OnJavaScriptConfirm()
{
  DisconnectFromGlobalSignal(&OnJavaScriptConfirm);
  if(gInstance)
  {
    gInstance->mJavaScriptConfirmCallback("this is a confirm popup.");
  }
  return false;
}

bool OnJavaScriptPrompt()
{
  DisconnectFromGlobalSignal(&OnJavaScriptPrompt);
  if(gInstance)
  {
    gInstance->mJavaScriptPromptCallback("this is a prompt pompt.", "");
  }
  return false;
}

bool OnScreenshotCaptured()
{
  DisconnectFromGlobalSignal(&OnScreenshotCaptured);
  if(gInstance)
  {
    uint8_t* pixel = new uint8_t[2 * 2 * 4];
    memset(pixel, 0xff, 2 * 2 * 4);
    Dali::PixelData data = Dali::PixelData::New(pixel, 2 * 2 * 4, 2, 2, Dali::Pixel::Format::RGBA8888, Dali::PixelData::ReleaseFunction::DELETE_ARRAY);
    gInstance->mScreenshotCapturedCallback(data);
  }
  return false;
}

bool OnVideoPlaying()
{
  DisconnectFromGlobalSignal(&OnVideoPlaying);
  if(gInstance)
  {
    gInstance->mVideoPlayingCallback(true);
  }
  return false;
}

bool OnGeolocationPermission()
{
  DisconnectFromGlobalSignal(&OnGeolocationPermission);
  if(gInstance)
  {
    gInstance->mGeolocationPermissionCallback("", "");
  }
  return false;
}

bool OnHitTestCreated()
{
  DisconnectFromGlobalSignal(&OnHitTestCreated);
  if(gInstance)
  {
    std::unique_ptr<Dali::WebEngineHitTest> test(new MockWebEngineHitTest());
    gInstance->mHitTestCreatedCallback(std::move(test));
  }
  return false;
}

bool OnClearHistory()
{
  DisconnectFromGlobalSignal(&OnClearHistory);

  if(gInstance && gInstance->mCurrentPlusOnePos)
  {
    std::string url = gInstance->mHistory[gInstance->mCurrentPlusOnePos - 1];
    std::vector<std::string>().swap(gInstance->mHistory);
    gInstance->mHistory.push_back(url);
    gInstance->mCurrentPlusOnePos = 1;
  }
  return false;
}

bool OnSecurityOriginAcquired()
{
  DisconnectFromGlobalSignal(&OnSecurityOriginAcquired);
  if(gWebEngineContextInstance)
  {
    std::vector<std::unique_ptr<Dali::WebEngineSecurityOrigin>> securityOriginList;
    std::unique_ptr<Dali::WebEngineSecurityOrigin>              origin(new MockWebEngineSecurityOrigin());
    securityOriginList.push_back(std::move(origin));
    gWebEngineContextInstance->mSecurityOriginAcquiredCallback(securityOriginList);
  }
  return false;
}

bool OnStorageUsageAcquired()
{
  DisconnectFromGlobalSignal(&OnStorageUsageAcquired);
  if(gWebEngineContextInstance)
  {
    gWebEngineContextInstance->mStorageUsageAcquiredCallback(0);
  }
  return false;
}

bool OnFormPasswordAcquired()
{
  DisconnectFromGlobalSignal(&OnFormPasswordAcquired);
  if(gWebEngineContextInstance)
  {
    std::vector<std::unique_ptr<Dali::WebEngineContext::PasswordData>> formPasswordList;
    std::unique_ptr<Dali::WebEngineContext::PasswordData>              data(new Dali::WebEngineContext::PasswordData());
    data->url            = "http://test.html";
    data->useFingerprint = false;
    formPasswordList.push_back(std::move(data));
    gWebEngineContextInstance->mFormPasswordAcquiredCallback(formPasswordList);
  }
  return false;
}

bool OnDownloadStarted()
{
  DisconnectFromGlobalSignal(&OnDownloadStarted);
  if(gWebEngineContextInstance)
  {
    gWebEngineContextInstance->mDownloadStartedCallback("http://test.html");
  }
  return false;
}

bool OnMimeOverridden()
{
  DisconnectFromGlobalSignal(&OnMimeOverridden);
  if(gWebEngineContextInstance)
  {
    std::string newMime;
    gWebEngineContextInstance->mMimeOverriddenCallback("http://test.html", "txt/xml", newMime);
  }
  return false;
}

bool OnRequestIntercepted()
{
  DisconnectFromGlobalSignal(&OnRequestIntercepted);
  if(gWebEngineContextInstance)
  {
    Dali::WebEngineRequestInterceptorPtr interceptor = new MockWebEngineRequestInterceptor();
    gWebEngineContextInstance->mRequestInterceptedCallback(interceptor);
  }
  return false;
}

bool OnChangesWatch()
{
  DisconnectFromGlobalSignal(&OnChangesWatch);
  if(gMockWebEngineCookieManager && gMockWebEngineCookieManager->mChangesWatchCallback)
  {
    gMockWebEngineCookieManager->mChangesWatchCallback();
  }
  return false;
}

bool OnPlainTextReceived()
{
  DisconnectFromGlobalSignal(&OnPlainTextReceived);
  if(gInstance)
  {
    std::string dummyResultText;
    gInstance->mPlainTextReceivedCallback(dummyResultText);
  }
  return false;
}

} // namespace

inline WebEngine& GetImplementation(Dali::WebEngine& webEngine)
{
  DALI_ASSERT_ALWAYS(webEngine && "WebEngine handle is empty.");
  BaseObject& handle = webEngine.GetBaseObject();
  return static_cast<Internal::Adaptor::WebEngine&>(handle);
}

inline const WebEngine& GetImplementation(const Dali::WebEngine& webEngine)
{
  DALI_ASSERT_ALWAYS(webEngine && "WebEngine handle is empty.");
  const BaseObject& handle = webEngine.GetBaseObject();
  return static_cast<const Internal::Adaptor::WebEngine&>(handle);
}

} // namespace Adaptor

} // namespace Internal

// Dali::WebEngine Implementation
WebEngine::WebEngine()
{
}

WebEngine::WebEngine(Internal::Adaptor::WebEngine* internal)
: BaseHandle(internal)
{
}

WebEngine::~WebEngine()
{
}

WebEngine WebEngine::New()
{
  Internal::Adaptor::WebEngine* baseObject = new Internal::Adaptor::WebEngine();

  return WebEngine(baseObject);
}

WebEngine WebEngine::New(int32_t type)
{
  //type is used for actual target
  if(!gCreationEnabled)
  {
    return {};
  }
  Internal::Adaptor::WebEngine* baseObject = new Internal::Adaptor::WebEngine();

  return WebEngine(baseObject);
}

Dali::WebEngineContext* WebEngine::GetContext(bool isIncognito)
{
  return Internal::Adaptor::GetContext(isIncognito);
}

Dali::WebEngineCookieManager* WebEngine::GetCookieManager(bool isIncognito)
{
  return Internal::Adaptor::GetCookieManager(isIncognito);
}

WebEngine::WebEngine(const WebEngine& WebEngine)
: BaseHandle(WebEngine)
{
}

WebEngine& WebEngine::operator=(const WebEngine& webEngine)
{
  BaseHandle::operator=(webEngine);
  return *this;
}

WebEngine WebEngine::DownCast(BaseHandle handle)
{
  return WebEngine(dynamic_cast<Internal::Adaptor::WebEngine*>(handle.GetObjectPtr()));
}

bool WebEngine::InitializeNativeImageRendering(uint32_t width, uint32_t height, const std::string& locale, const std::string& timezoneId)
{
  Create(width, height, locale, timezoneId);
  return gNativeImageInitializationResult;
}

WebEngineDirectRenderingConnection WebEngine::InitializeDirectRendering(uint32_t, uint32_t, const std::string&, const std::string&)
{
  return gDirectRenderingSupported ? WebEngineDirectRenderingConnection(new Internal::Adaptor::WebEngineDirectRenderingConnection()) : WebEngineDirectRenderingConnection{};
}

WebEngineDirectRenderingConnection::WebEngineDirectRenderingConnection() = default;
WebEngineDirectRenderingConnection::~WebEngineDirectRenderingConnection() = default;
WebEngineDirectRenderingConnection::WebEngineDirectRenderingConnection(Internal::Adaptor::WebEngineDirectRenderingConnection* implementation)
: BaseHandle(implementation)
{
}

Renderer WebEngineDirectRenderingConnection::GetRenderer() const
{
  return static_cast<const Internal::Adaptor::WebEngineDirectRenderingConnection&>(GetBaseObject()).renderer;
}

void WebEngineDirectRenderingConnection::SetCallbacks(std::function<void()> request, std::function<void()> submitted)
{
  auto& impl = static_cast<Internal::Adaptor::WebEngineDirectRenderingConnection&>(GetBaseObject());
  impl.request = std::move(request);
  impl.submitted = std::move(submitted);
}

void WebEngineDirectRenderingConnection::Close()
{
  auto& impl = static_cast<Internal::Adaptor::WebEngineDirectRenderingConnection&>(GetBaseObject());
  impl.closed = true;
  impl.request = {};
  impl.submitted = {};
}

void WebEngine::Create(uint32_t width, uint32_t height, const std::string& locale, const std::string& timezoneId)
{
}

void WebEngine::Create(uint32_t width, uint32_t height, uint32_t argc, char** argv)
{
}

void WebEngine::Destroy()
{
  Internal::Adaptor::GetImplementation(*this).mRuntimeProfile.reset();
}

WebEngineSettings& WebEngine::GetSettings() const
{
  return Internal::Adaptor::GetImplementation(*this).GetSettings();
}

WebEngineBackForwardList& WebEngine::GetBackForwardList() const
{
  return Internal::Adaptor::GetImplementation(*this).GetBackForwardList();
}

void WebEngine::LoadUrl(const std::string& url)
{
  return Internal::Adaptor::GetImplementation(*this).LoadUrl(url);
}

std::string WebEngine::GetTitle() const
{
  return Internal::Adaptor::GetImplementation(*this).GetTitle();
}

Dali::PixelData WebEngine::GetFavicon() const
{
  return Internal::Adaptor::GetImplementation(*this).GetFavicon();
}

std::string WebEngine::GetUrl() const
{
  return Internal::Adaptor::GetImplementation(*this).GetUrl();
}

Dali::WebEnginePlugin* WebEngine::GetPlugin() const
{
  if(Test::WebEngine::GetRuntimeState().nativeHandles)
  {
    return &Internal::Adaptor::GetImplementation(*this).mNativePlugin;
  }
  return Internal::Adaptor::GetWebEnginePlugin();
}

NativeImagePtr WebEngine::GetNativeImage()
{
  return nullptr;
}

NativeImageInterfacePtr WebEngine::GetNativeImageInterface()
{
  return Internal::Adaptor::GetImplementation(*this).mNativeImageInterface;
}

bool WebEngine::IsIncognito() const
{
  return Internal::Adaptor::GetImplementation(*this).mIncognito;
}

void WebEngine::ChangeOrientation(int orientation)
{
}

void WebEngine::LoadHtmlString(const std::string& htmlString)
{
}

bool WebEngine::LoadHtmlStringOverrideCurrentEntry(const std::string& html, const std::string& basicUri, const std::string& unreachableUrl)
{
  return true;
}

bool WebEngine::LoadContents(const int8_t* contents, uint32_t contentSize, const std::string& mimeType, const std::string& encoding, const std::string& baseUri)
{
  return true;
}

void WebEngine::Reload()
{
}

bool WebEngine::ReloadWithoutCache()
{
  return true;
}

void WebEngine::StopLoading()
{
}

void WebEngine::Suspend()
{
}

void WebEngine::Resume()
{
}

void WebEngine::SuspendNetworkLoading()
{
}

void WebEngine::ResumeNetworkLoading()
{
}

bool WebEngine::AddCustomHeader(const std::string& name, const std::string& value)
{
  return true;
}

bool WebEngine::RemoveCustomHeader(const std::string& name)
{
  return true;
}

uint32_t WebEngine::StartInspectorServer(uint32_t port)
{
  return port;
}

bool WebEngine::StopInspectorServer()
{
  return true;
}

bool WebEngine::CanGoForward()
{
  return Internal::Adaptor::GetImplementation(*this).CanGoForward();
}

void WebEngine::GoForward()
{
  Internal::Adaptor::GetImplementation(*this).GoForward();
}

bool WebEngine::CanGoBack()
{
  return Internal::Adaptor::GetImplementation(*this).CanGoBack();
}

void WebEngine::GoBack()
{
  Internal::Adaptor::GetImplementation(*this).GoBack();
}

void WebEngine::EvaluateJavaScript(const std::string& script, std::function<void(const std::string&)> resultHandler)
{
  Internal::Adaptor::GetImplementation(*this).EvaluateJavaScript(script, resultHandler);
}

void WebEngine::AddJavaScriptMessageHandler(const std::string& exposedObjectName, std::function<void(const std::string&)> handler)
{
  Internal::Adaptor::GetImplementation(*this).mMessageCallback = std::move(handler);
}
void WebEngine::RemoveJavaScriptMessageHandler(const std::string& exposedObjectName)
{
  Internal::Adaptor::GetWebEnginePlugin()->RemoveJavaScriptMessageHandler(exposedObjectName);
}

void WebEngine::AddJavaScriptEntireMessageHandler(const std::string& exposedObjectName, std::function<void(const std::string&, const std::string&)> handler)
{
  Internal::Adaptor::GetImplementation(*this).mEntireMessageCallback = std::move(handler);
}

void WebEngine::RegisterJavaScriptAlertCallback(Dali::WebEnginePlugin::JavaScriptAlertCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterJavaScriptAlertCallback(callback);
}

void WebEngine::JavaScriptAlertReply()
{
}

void WebEngine::RegisterJavaScriptConfirmCallback(Dali::WebEnginePlugin::JavaScriptConfirmCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterJavaScriptConfirmCallback(callback);
}

void WebEngine::JavaScriptConfirmReply(bool confirmed)
{
}

void WebEngine::RegisterJavaScriptPromptCallback(Dali::WebEnginePlugin::JavaScriptPromptCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterJavaScriptPromptCallback(callback);
}

void WebEngine::JavaScriptPromptReply(const std::string& result)
{
}

std::unique_ptr<Dali::WebEngineHitTest> WebEngine::CreateHitTest(int32_t x, int32_t y, Dali::WebEngineHitTest::HitTestMode mode)
{
  return Internal::Adaptor::GetImplementation(*this).CreateHitTest(x, y, mode);
}

bool WebEngine::CreateHitTestAsynchronously(int32_t x, int32_t y, Dali::WebEngineHitTest::HitTestMode mode, Dali::WebEnginePlugin::WebEngineHitTestCreatedCallback callback)
{
  return Internal::Adaptor::GetImplementation(*this).CreateHitTestAsynchronously(x, y, mode, callback);
}

void WebEngine::ClearAllTilesResources()
{
}

void WebEngine::ClearHistory()
{
  Internal::Adaptor::GetImplementation(*this).ClearHistory();
}

void WebEngine::SetScaleFactor(float scaleFactor, Dali::Vector2 point)
{
  Internal::Adaptor::GetImplementation(*this).SetScaleFactor(scaleFactor, point);
}

float WebEngine::GetScaleFactor() const
{
  return Internal::Adaptor::GetImplementation(*this).GetScaleFactor();
}

bool WebEngine::SetVisibility(bool visible)
{
  return Internal::Adaptor::GetImplementation(*this).SetVisibility(visible);
}

void WebEngine::ActivateAccessibility(bool activated)
{
}

Dali::Devel::Accessibility::Address WebEngine::GetAccessibilityAddress()
{
  return Internal::Adaptor::GetImplementation(*this).GetAccessibilityAddress();
}

bool WebEngine::HighlightText(const std::string& text, Dali::WebEnginePlugin::FindOption options, uint32_t maxMatchCount)
{
  return true;
}

void WebEngine::AddDynamicCertificatePath(const std::string& host, const std::string& certPath)
{
}

Dali::PixelData WebEngine::GetScreenshot(Dali::BoundsInteger viewArea, float scaleFactor)
{
  return Internal::Adaptor::GetImplementation(*this).GetScreenshot(viewArea, scaleFactor);
}

bool WebEngine::GetScreenshotAsynchronously(Dali::BoundsInteger viewArea, float scaleFactor, Dali::WebEnginePlugin::ScreenshotCapturedCallback callback)
{
  return Internal::Adaptor::GetImplementation(*this).GetScreenshotAsynchronously(viewArea, scaleFactor, callback);
}

bool WebEngine::CheckVideoPlayingAsynchronously(Dali::WebEnginePlugin::VideoPlayingCallback callback)
{
  return Internal::Adaptor::GetImplementation(*this).CheckVideoPlayingAsynchronously(callback);
}

void WebEngine::RegisterGeolocationPermissionCallback(Dali::WebEnginePlugin::GeolocationPermissionCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterGeolocationPermissionCallback(callback);
}

std::string WebEngine::GetUserAgent() const
{
  return Internal::Adaptor::GetImplementation(*this).GetUserAgent();
}

void WebEngine::SetUserAgent(const std::string& userAgent)
{
  Internal::Adaptor::GetImplementation(*this).SetUserAgent(userAgent);
}

void WebEngine::ScrollBy(int32_t dx, int32_t dy)
{
  Internal::Adaptor::GetImplementation(*this).ScrollBy(dx, dy);
}

bool WebEngine::ScrollEdgeBy(int32_t dx, int32_t dy)
{
  return Internal::Adaptor::GetImplementation(*this).ScrollEdgeBy(dx, dy);
}

void WebEngine::SetScrollPosition(int32_t x, int32_t y)
{
  Internal::Adaptor::GetImplementation(*this).SetScrollPosition(x, y);
}

Dali::Vector2 WebEngine::GetScrollPosition() const
{
  return Internal::Adaptor::GetImplementation(*this).GetScrollPosition();
}

Dali::Vector2 WebEngine::GetScrollSize() const
{
  return Internal::Adaptor::GetImplementation(*this).GetScrollSize();
}

Dali::Vector2 WebEngine::GetContentSize() const
{
  return Internal::Adaptor::GetImplementation(*this).GetContentSize();
}

void WebEngine::SetSize(uint32_t width, uint32_t height)
{
}

void WebEngine::SetDocumentBackgroundColor(Dali::Vector4 color)
{
}

void WebEngine::ClearTilesWhenHidden(bool cleared)
{
}

void WebEngine::SetTileCoverAreaMultiplier(float multiplier)
{
}

void WebEngine::EnableCursorByClient(bool enabled)
{
}

std::string WebEngine::GetSelectedText() const
{
  return "test";
}

bool WebEngine::SendTouchEvent(const TouchEvent& touch)
{
  return true;
}

bool WebEngine::SendKeyEvent(const KeyEvent& event)
{
  auto& state = Test::WebEngine::GetRuntimeState();
  ++state.keyEventsSent;
  return state.keyEventResult;
}

bool WebEngine::SendHoverEvent(const HoverEvent& event)
{
  return true;
}

bool WebEngine::SendWheelEvent(const WheelEvent& event)
{
  return true;
}

void WebEngine::ExitFullscreen()
{
}

void WebEngine::SetFocus(bool focused)
{
  auto& impl = Internal::Adaptor::GetImplementation(*this);
  ++impl.mFocusSetCallCount;
  impl.mFocused = focused;
}

void WebEngine::SetPageZoomFactor(float zoomFactor)
{
  Internal::Adaptor::GetImplementation(*this).SetPageZoomFactor(zoomFactor);
}

float WebEngine::GetPageZoomFactor() const
{
  return Internal::Adaptor::GetImplementation(*this).GetPageZoomFactor();
}

void WebEngine::SetTextZoomFactor(float zoomFactor)
{
  Internal::Adaptor::GetImplementation(*this).SetTextZoomFactor(zoomFactor);
}

float WebEngine::GetTextZoomFactor() const
{
  return Internal::Adaptor::GetImplementation(*this).GetTextZoomFactor();
}

float WebEngine::GetLoadProgressPercentage() const
{
  return Internal::Adaptor::GetImplementation(*this).GetLoadProgressPercentage();
}

void WebEngine::UpdateDisplayArea(Dali::BoundsInteger displayArea)
{
}

void WebEngine::EnableVideoHole(bool enabled)
{
}

void WebEngine::EnableMouseEvents(bool enabled)
{
}

void WebEngine::EnableKeyEvents(bool enabled)
{
}

void WebEngine::RegisterFrameRenderedCallback(Dali::WebEnginePlugin::WebEngineFrameRenderedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterFrameRenderedCallback(callback);
}

void WebEngine::RegisterPageLoadStartedCallback(Dali::WebEnginePlugin::WebEnginePageLoadCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterPageLoadStartedCallback(callback);
}

void WebEngine::RegisterPageLoadInProgressCallback(Dali::WebEnginePlugin::WebEnginePageLoadCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterPageLoadInProgressCallback(callback);
}

void WebEngine::RegisterPageLoadFinishedCallback(Dali::WebEnginePlugin::WebEnginePageLoadCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterPageLoadFinishedCallback(callback);
}

void WebEngine::RegisterPageLoadErrorCallback(Dali::WebEnginePlugin::WebEnginePageLoadErrorCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterPageLoadErrorCallback(callback);
}

void WebEngine::RegisterScrollEdgeReachedCallback(Dali::WebEnginePlugin::WebEngineScrollEdgeReachedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterScrollEdgeReachedCallback(callback);
}

void WebEngine::RegisterOverScrolledCallback(Dali::WebEnginePlugin::WebEngineOverScrolledCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterOverScrolledCallback(callback);
}

void WebEngine::RegisterUrlChangedCallback(Dali::WebEnginePlugin::WebEngineUrlChangedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterUrlChangedCallback(callback);
}

void WebEngine::RegisterFormRepostDecidedCallback(Dali::WebEnginePlugin::WebEngineFormRepostDecidedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterFormRepostDecidedCallback(callback);
}

void WebEngine::RegisterConsoleMessageReceivedCallback(Dali::WebEnginePlugin::WebEngineConsoleMessageReceivedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterConsoleMessageReceivedCallback(callback);
}

void WebEngine::RegisterResponsePolicyDecidedCallback(Dali::WebEnginePlugin::WebEngineResponsePolicyDecidedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterResponsePolicyDecidedCallback(callback);
}

void WebEngine::RegisterNavigationPolicyDecidedCallback(Dali::WebEnginePlugin::WebEngineNavigationPolicyDecidedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterNavigationPolicyDecidedCallback(callback);
}

void WebEngine::RegisterNewWindowCreatedCallback(Dali::WebEnginePlugin::WebEngineNewWindowCreatedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterNewWindowCreatedCallback(callback);
}

void WebEngine::RegisterCertificateConfirmedCallback(Dali::WebEnginePlugin::WebEngineCertificateCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterCertificateConfirmedCallback(callback);
}

void WebEngine::RegisterSslCertificateChangedCallback(Dali::WebEnginePlugin::WebEngineCertificateCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterSslCertificateChangedCallback(callback);
}

void WebEngine::RegisterHttpAuthHandlerCallback(Dali::WebEnginePlugin::WebEngineHttpAuthHandlerCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterHttpAuthHandlerCallback(callback);
}

void WebEngine::RegisterContextMenuShownCallback(Dali::WebEnginePlugin::WebEngineContextMenuShownCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterContextMenuShownCallback(callback);
}

void WebEngine::RegisterContextMenuHiddenCallback(Dali::WebEnginePlugin::WebEngineContextMenuHiddenCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterContextMenuHiddenCallback(callback);
}

void WebEngine::GetPlainTextAsynchronously(Dali::WebEnginePlugin::PlainTextReceivedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).GetPlainTextAsynchronously(callback);
}

void WebEngine::RegisterNewWindowPolicyDecidedCallback(Dali::WebEnginePlugin::WebEngineNewWindowPolicyDecidedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterNewWindowPolicyDecidedCallback(callback);
}

void WebEngine::RegisterFullscreenEnteredCallback(Dali::WebEnginePlugin::WebEngineFullscreenEnteredCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterFullscreenEnteredCallback(callback);
}

void WebEngine::RegisterFullscreenExitedCallback(Dali::WebEnginePlugin::WebEngineFullscreenExitedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterFullscreenExitedCallback(callback);
}

void WebEngine::RegisterTextFoundCallback(Dali::WebEnginePlugin::WebEngineTextFoundCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterTextFoundCallback(callback);
}

void WebEngine::WebAuthenticationCancel()
{
  Internal::Adaptor::GetImplementation(*this).WebAuthenticationCancel();
}

void WebEngine::RegisterWebAuthDisplayQRCallback(Dali::WebEnginePlugin::WebEngineWebAuthDisplayQRCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterWebAuthDisplayQRCallback(callback);
}

void WebEngine::RegisterWebAuthResponseCallback(Dali::WebEnginePlugin::WebEngineWebAuthResponseCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterWebAuthResponseCallback(callback);
}

void WebEngine::RegisterFileChooserRequestedCallback(Dali::WebEnginePlugin::WebEngineFileChooserRequestedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterFileChooserRequestedCallback(callback);
}

void WebEngine::RegisterWebProcessCrashedCallback(Dali::WebEnginePlugin::WebEngineWebProcessCrashedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterWebProcessCrashedCallback(callback);
}

void WebEngine::RegisterUserMediaPermissionRequestCallback(Dali::WebEnginePlugin::WebEngineUserMediaPermissionRequestCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterUserMediaPermissionRequestCallback(callback);
}

bool WebEngine::SetImePositionAndAlignment(Dali::Vector2 position, int alignment)
{
  return Internal::Adaptor::GetImplementation(*this).SetImePositionAndAlignment(position, alignment);
}

void WebEngine::SetCursorThemeName(const std::string themeName)
{
  Internal::Adaptor::GetImplementation(*this).SetCursorThemeName(themeName);
}

void WebEngine::RegisterDeviceConnectionChangedCallback(Dali::WebEnginePlugin::WebEngineDeviceConnectionChangedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterDeviceConnectionChangedCallback(callback);
}

void WebEngine::RegisterDeviceListGetCallback(Dali::WebEnginePlugin::WebEngineDeviceListGetCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterDeviceListGetCallback(callback);
}

void WebEngine::FeedMouseWheel(bool yDirection, int step, int x, int y)
{
  Internal::Adaptor::GetImplementation(*this).FeedMouseWheel(yDirection, step, x, y);
}

void WebEngine::SetVideoHole(bool enabled, bool isWaylandWindow)
{
  Internal::Adaptor::GetImplementation(*this).SetVideoHole(enabled, isWaylandWindow);
}

void WebEngine::RegisterPlaybackVideoReadyCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoReadyCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterPlaybackVideoReadyCallback(callback);
}

void WebEngine::RegisterPlaybackVideoStartedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoStartedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterPlaybackVideoStartedCallback(callback);
}

void WebEngine::RegisterPlaybackVideoFinishedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoFinishedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterPlaybackVideoFinishedCallback(callback);
}

void WebEngine::RegisterPlaybackVideoStoppedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoStoppedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterPlaybackVideoStoppedCallback(callback);
}

void WebEngine::RegisterPlaybackVideoPausedCallback(Dali::WebEnginePlugin::WebEnginePlaybackVideoPausedCallback callback)
{
  Internal::Adaptor::GetImplementation(*this).RegisterPlaybackVideoPausedCallback(callback);
}

} //namespace DALI_NAMESPACE

namespace Test::WebEngine
{
std::function<void(bool, bool)> CapturePageLoadErrorCallback(Dali::WebEngine engine)
{
  auto callback = Dali::Internal::Adaptor::GetImplementation(engine).mPageLoadErrorCallback;
  return [callback = std::move(callback)](bool supportsCancellation, bool isCancellation)
  {
    if(supportsCancellation)
    {
      callback(std::make_unique<Dali::Internal::Adaptor::MockWebEngineLoadErrorWithCancellation>(isCancellation));
    }
    else
    {
      callback(std::make_unique<Dali::Internal::Adaptor::MockWebEngineLoadError>("url"));
    }
  };
}

std::function<void(ResponsePolicyState&)> CaptureResponsePolicyCallback(Dali::WebEngine engine)
{
  auto callback = Dali::Internal::Adaptor::GetImplementation(engine).mResponsePolicyDecisionCallback;
  return [callback = std::move(callback)](ResponsePolicyState& state)
  {
    callback(std::make_unique<Dali::Internal::Adaptor::MockWebEnginePolicyDecision>(&state));
  };
}

void RequestCertificateConfirmation(Dali::WebEngine engine, CertificateConfirmationState& state)
{
  auto callback = Dali::Internal::Adaptor::GetImplementation(engine).mCertificateConfirmCallback;
  callback(std::make_unique<Dali::Internal::Adaptor::MockWebEngineCertificate>(&state));
}

std::function<void(int)> CaptureConsoleMessageCallback(Dali::WebEngine engine)
{
  auto callback = Dali::Internal::Adaptor::GetImplementation(engine).mConsoleMessageCallback;
  return [callback = std::move(callback)](int level)
  {
    callback(std::make_unique<Dali::Internal::Adaptor::MockWebEngineConsoleMessage>(
      static_cast<Dali::WebEngineConsoleMessage::SeverityLevel>(level)));
  };
}

Dali::WebEnginePlugin::WebEnginePageLoadCallback GetPageLoadStartedCallback(Dali::WebEngine engine)
{
  return Dali::Internal::Adaptor::GetImplementation(engine).mPageLoadStartedCallback;
}

void SetCreationEnabled(bool enabled)
{
  gCreationEnabled = enabled;
}

void SetNativeImageInitializationResult(bool success)
{
  gNativeImageInitializationResult = success;
}

std::function<bool()> CaptureViewCallbacks(Dali::WebEngine engine)
{
  auto& impl = Dali::Internal::Adaptor::GetImplementation(engine);
  // Copy queued notifications without retaining the engine or its owning View.
  std::vector<std::function<void()>> notifications;
  notifications.emplace_back([callback = impl.mFrameRenderedCallback]() { callback(); });
  notifications.emplace_back([callback = impl.mPageLoadStartedCallback]() { callback("url"); });
  notifications.emplace_back([callback = impl.mPageLoadInProgressCallback]() { callback("url"); });
  notifications.emplace_back([callback = impl.mPageLoadFinishedCallback]() { callback("url"); });
  notifications.emplace_back([callback = impl.mPageLoadErrorCallback]() { callback(std::make_unique<Dali::Internal::Adaptor::MockWebEngineLoadError>("url")); });
  notifications.emplace_back([callback = impl.mUrlChangedCallback]() { callback("url"); });
  notifications.emplace_back([callback = impl.mScrollEdgeReachedCallback]() { callback(Dali::WebEnginePlugin::ScrollEdge::BOTTOM); });
  notifications.emplace_back([callback = impl.mOverScrolledCallback]() { callback(Dali::WebEnginePlugin::OverScrolled::BOTTOM); });
  notifications.emplace_back([callback = impl.mFullscreenEnteredCallback]() { callback(); });
  notifications.emplace_back([callback = impl.mFullscreenExitedCallback]() { callback(); });
  notifications.emplace_back([callback = impl.mTextFoundCallback]() { callback(1u); });
  notifications.emplace_back([callback = impl.mWebProcessCrashedCallback]() { callback(); });
  if(impl.mScreenshotCapturedCallback)
  {
    notifications.emplace_back([callback = impl.mScreenshotCapturedCallback]()
    {
      auto* pixels = new uint8_t[4]{255u, 255u, 255u, 255u};
      callback(Dali::PixelData::New(pixels, 4u, 1u, 1u, Dali::Pixel::Format::RGBA8888, Dali::PixelData::ReleaseFunction::DELETE_ARRAY));
    });
  }
  return [notifications = std::move(notifications), permission = impl.mGeolocationPermissionCallback]()
  {
    for(const auto& notification : notifications)
    {
      notification();
    }
    return permission("host", "https");
  };
}

std::function<bool()> CaptureApplicationCallbacks(Dali::WebEngine engine)
{
  auto& impl = Dali::Internal::Adaptor::GetImplementation(engine);
  return [results = impl.mResultCallbacks, message = impl.mMessageCallback,
          entireMessage = impl.mEntireMessageCallback, alert = impl.mJavaScriptAlertCallback,
          confirm = impl.mJavaScriptConfirmCallback, prompt = impl.mJavaScriptPromptCallback,
          plainText = impl.mPlainTextReceivedCallback, video = impl.mVideoPlayingCallback]()
  {
    for(const auto& result : results)
    {
      result("result");
    }
    message("message");
    entireMessage("object", "message");
    plainText("text");
    video(true);
    bool alertResult = alert("alert");
    bool confirmResult = confirm("confirm");
    bool promptResult = prompt("prompt", "default");
    return alertResult || confirmResult || promptResult;
  };
}

void SetDirectRenderingSupported(bool supported)
{
  gDirectRenderingSupported = supported;
}

std::function<void()> GetDirectFrameRequest(Dali::WebEngineDirectRenderingConnection connection)
{
  return static_cast<Dali::Internal::Adaptor::WebEngineDirectRenderingConnection&>(connection.GetBaseObject()).request;
}

std::function<void()> GetDirectFrameSubmitted(Dali::WebEngineDirectRenderingConnection connection)
{
  return static_cast<Dali::Internal::Adaptor::WebEngineDirectRenderingConnection&>(connection.GetBaseObject()).submitted;
}

bool IsDirectConnectionClosed(Dali::WebEngineDirectRenderingConnection connection)
{
  return static_cast<Dali::Internal::Adaptor::WebEngineDirectRenderingConnection&>(connection.GetBaseObject()).closed;
}

void SetNativeImageInterface(Dali::WebEngine engine, Dali::NativeImageInterfacePtr nativeImage)
{
  Dali::Internal::Adaptor::GetImplementation(engine).mNativeImageInterface = nativeImage;
}

void SetWebViewAccessible(Dali::Accessibility::Accessible* webAccessible)
{
  Dali::Internal::Adaptor::SetTestWebViewAccessible(dynamic_cast<Dali::Accessibility::ActorAccessible*>(webAccessible));
}
void SetWebAccessibleActivatedAddress(Dali::Devel::Accessibility::Address address)
{
  Dali::Internal::Adaptor::SetTestWebAccessibleActivatedAddress(address);
}
int GetFocusSetCallCount(const Dali::WebEngine& webEngine)
{
  return Dali::Internal::Adaptor::GetImplementation(webEngine).mFocusSetCallCount;
}
bool GetLastFocus(const Dali::WebEngine& webEngine)
{
  return Dali::Internal::Adaptor::GetImplementation(webEngine).mFocused;
}
} // namespace Test::WebEngine

namespace Test
{
namespace WebEngine
{
RuntimeState& GetRuntimeState()
{
  static RuntimeState state;
  return state;
}

BrowserControlsState& GetBrowserControlsState()
{
  static BrowserControlsState state;
  return state;
}

BrowserMediaState& GetBrowserMediaState()
{
  static BrowserMediaState state;
  return state;
}

CookieState& GetCookieState(Dali::WebEngineCookieManager* manager)
{
  return dynamic_cast<Dali::Internal::Adaptor::MockWebEngineCookieManager&>(*manager).state;
}

std::function<void()> CaptureCookieWatch(Dali::WebEngineCookieManager* manager)
{
  return dynamic_cast<Dali::Internal::Adaptor::MockWebEngineCookieManager&>(*manager).mChangesWatchCallback;
}

AsyncRequestCallbacks& GetAsyncRequestCallbacks(Dali::WebEngineContext* context)
{
  return dynamic_cast<Dali::Internal::Adaptor::MockConfiguredWebEngineContext&>(*context).asyncRequests;
}

ContextConfigurationState& GetContextConfigurationState(Dali::WebEngineContext* context)
{
  return dynamic_cast<Dali::Internal::Adaptor::MockConfiguredWebEngineContext&>(*context).configuration;
}

void SetNativeHandle(Dali::WebEngine engine, Dali::Any handle)
{
  Dali::Internal::Adaptor::GetImplementation(engine).mNativePlugin.nativeHandle = std::move(handle);
}

void SetNativeContextHandle(Dali::WebEngineContext* context, Dali::Any handle)
{
  dynamic_cast<Dali::Internal::Adaptor::MockConfiguredWebEngineContext&>(*context).nativeHandle = std::move(handle);
}

void TerminateRuntime()
{
  GetRuntimeState().available = false;
}
} // namespace WebEngine
} // namespace Test

namespace DALI_NAMESPACE
{
namespace
{
class MockRuntimeProfile : public WebEngineProfile
{
public:
  MockRuntimeProfile(bool privateMode, bool owned)
  : incognito(privateMode), mOwned(owned)
  {
    if(owned)
    {
      ++Test::WebEngine::GetRuntimeState().profileCreates;
    }
  }
  ~MockRuntimeProfile() override
  {
    if(mOwned)
    {
      ++Test::WebEngine::GetRuntimeState().profileReleases;
    }
  }
  WebEngineContext* GetContext() const override
  {
    if(!Test::WebEngine::GetRuntimeState().available)
    {
      return nullptr;
    }
    return Test::WebEngine::GetRuntimeState().legacyContext ? &mLegacyContext : &mContext;
  }
  WebEngineCookieManager* GetCookieManager() const override
  {
    return Test::WebEngine::GetRuntimeState().available ? &mCookies : nullptr;
  }
  bool incognito;
private:
  bool mOwned;
  mutable Internal::Adaptor::MockConfiguredWebEngineContext mContext;
  mutable Internal::Adaptor::MockWebEngineContext mLegacyContext;
  mutable Internal::Adaptor::MockWebEngineCookieManager mCookies;
};

bool InitializeMockRuntime()
{
  auto& state = Test::WebEngine::GetRuntimeState();
  if(state.backendUnavailable)
  {
    return false;
  }
  if(!state.started)
  {
    state.started = true;
    ++state.initializationCalls;
    state.initializedArguments = state.arguments;
    state.available = !state.failInitialization;
  }
  return state.available;
}
}

bool WebEngineRuntime::SelectType(int32_t type)
{
  auto& state = Test::WebEngine::GetRuntimeState();
  if(state.started && state.type != type)
  {
    return false;
  }
  state.type = type;
  return true;
}

bool WebEngineRuntime::HasInitializationStarted()
{
  return Test::WebEngine::GetRuntimeState().started;
}

bool WebEngineRuntime::IsReady()
{
  return Test::WebEngine::GetBrowserControlsState().ready;
}

bool WebEngineRuntime::WaitForReady(uint32_t timeoutMs)
{
  auto& controls = Test::WebEngine::GetBrowserControlsState();
  controls.lastWaitTimeout = timeoutMs;
  return controls.waitResult;
}

void WebEngineRuntime::SetWebSdiEnabled(bool enabled)
{
  auto& controls = Test::WebEngine::GetBrowserControlsState();
  ++controls.webSdiCalls;
  controls.webSdiEnabled = enabled;
}

WebEngineArgumentsResult WebEngineRuntime::SetArguments(uint32_t argc, char** argv)
{
  auto& state = Test::WebEngine::GetRuntimeState();
  if(state.started)
  {
    return WebEngineArgumentsResult::ALREADY_INITIALIZED;
  }
  if(argc > INT_MAX || (argc && !argv))
  {
    return WebEngineArgumentsResult::INVALID_ARGUMENT;
  }
  for(uint32_t i = 0; i < argc; ++i)
  {
    if(!argv[i])
    {
      return WebEngineArgumentsResult::INVALID_ARGUMENT;
    }
  }
  if(state.backendUnavailable)
  {
    return WebEngineArgumentsResult::BACKEND_UNAVAILABLE;
  }
  std::vector<std::string> values;
  for(uint32_t i = 0; i < argc; ++i)
  {
    values.emplace_back(argv[i]);
  }
  state.arguments = std::move(values);
  return WebEngineArgumentsResult::SUCCESS;
}

WebEngineProfilePtr WebEngineRuntime::GetDefaultProfile()
{
  static std::weak_ptr<WebEngineProfile> cached;
  if(!InitializeMockRuntime())
  {
    return {};
  }
  auto profile = cached.lock();
  if(!profile)
  {
    profile = std::make_shared<MockRuntimeProfile>(false, false);
    cached = profile;
  }
  return profile;
}

WebEngineProfilePtr WebEngineRuntime::CreateProfile(bool incognito, const char* bundlePath)
{
  auto& state = Test::WebEngine::GetRuntimeState();
  if(!InitializeMockRuntime() || state.failProfile || state.type == 1)
  {
    return {};
  }
  state.lastIncognito = incognito;
  state.lastBundlePath = bundlePath;
  return std::make_shared<MockRuntimeProfile>(incognito, true);
}

bool WebEngineRuntime::CreateView(WebEngine engine, const WebEngineProfilePtr& profile, uint32_t, uint32_t)
{
  auto& state = Test::WebEngine::GetRuntimeState();
  if(!engine || !profile || !profile->GetContext() || state.failView || !gNativeImageInitializationResult)
  {
    return false;
  }
  auto& impl = Internal::Adaptor::GetImplementation(engine);
  impl.mRuntimeProfile = profile;
  impl.mIncognito = std::static_pointer_cast<MockRuntimeProfile>(profile)->incognito;
  state.lastViewContext = profile->GetContext();
  ++state.viewCreates;
  return true;
}
WebEngineDirectRenderingConnection WebEngineRuntime::CreateDirectRenderingView(WebEngine engine, const WebEngineProfilePtr& profile, uint32_t, uint32_t)
{
  auto& state = Test::WebEngine::GetRuntimeState();
  if(!engine || !profile || !profile->GetContext() || state.failView || !gDirectRenderingSupported)
  {
    return {};
  }
  auto& impl = Internal::Adaptor::GetImplementation(engine);
  impl.mRuntimeProfile = profile;
  impl.mIncognito = std::static_pointer_cast<MockRuntimeProfile>(profile)->incognito;
  state.lastViewContext = profile->GetContext();
  ++state.viewCreates;
  return WebEngineDirectRenderingConnection(new Internal::Adaptor::WebEngineDirectRenderingConnection());
}
} // namespace DALI_NAMESPACE
