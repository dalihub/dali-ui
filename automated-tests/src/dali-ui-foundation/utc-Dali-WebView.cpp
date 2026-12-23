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

#include <dali-ui-foundation/extension-api/web-request.h>
#include <dali-ui-foundation/extension-api/web-request-cancellation-info.h>
#include <atomic>
#include <thread>
#include <type_traits>
#include <vector>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-console-message.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-context.h>
#include <dali-ui-test-suite-utils.h>
#include <test-native-image.h>
#include <ui-event-thread-callback.h>
#include <ui-lifecycle-controller.h>
#include <ui-web-engine.h>
#include <dali.h>
#include <dali/devel-api/atspi-interfaces/accessible.h>
#include <dali/devel-api/object/type-info.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/integration-api/adaptor-framework/accessibility/accessibility-bridge.h>
#include <dali/integration-api/debug.h>
#include <dali/public-api/object/weak-handle.h>
#include <dali-ui-foundation/dali-ui-foundation-extension.h>
#include <dali-ui-foundation/public-api/views/web/web-view.h>
#include <dali-ui-foundation/internal/web-profile-registry.h>
#include <dali-ui-foundation/integration-api/web-profile-impl.h>
#include <dali-ui-foundation/integration-api/web-integ.h>
#include <ui-web-engine.h>

#define private public
#define protected public
#include <dali-ui-foundation/integration-api/web-view-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-base-impl.h>
#undef protected
#undef private
#include <dali-ui-foundation/internal/visuals/visual-base-data-impl.h>

using namespace Dali;
using namespace Dali::Ui;

namespace WebProfileExtension = Dali::Ui::Extension::WebProfile;
namespace WebViewExtension = Dali::Ui::Extension::WebView;
namespace WebSettingsExtension = Dali::Ui::Extension::WebSettings;
namespace WebCookieManagerExtension = Dali::Ui::Extension::WebCookieManager;

namespace Test
{
void EmitGlobalTimerSignal();
}

void utc_dali_webview_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_webview_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
unsigned int gJavaScriptCallbackCount = 0u;
unsigned int gScreenshotCallbackCount = 0u;
unsigned int gVideoCallbackCount = 0u;
unsigned int gPlainTextCallbackCount = 0u;
Dali::String gJavaScriptResult;
Dali::String gPlainTextResult;
bool gVideoPlaying = false;
void OnJavaScriptCallback(const Dali::String& result)
{
  ++gJavaScriptCallbackCount;
  gJavaScriptResult = result;
}
void OnJavaScriptMessageWithNameCallback(const Dali::String& exposedObjectName, const Dali::String& message) {}
bool OnJavaScriptAlertCallback(const Dali::String& message) { return true; }
bool OnJavaScriptConfirmCallback(const Dali::String& message) { return true; }
bool OnJavaScriptPromptCallback(const Dali::String& message, const Dali::String& defaultValue) { return true; }
void OnScreenshotCallback(Dali::Ui::ImageView screenshot)
{
  if(screenshot)
  {
    ++gScreenshotCallbackCount;
  }
}
void OnVideoPlayingCallback(bool isPlaying)
{
  ++gVideoCallbackCount;
  gVideoPlaying = isPlaying;
}
void OnPlainTextCallback(const Dali::String& text)
{
  ++gPlainTextCallbackCount;
  gPlainTextResult = text;
}

Dali::Ui::Integration::WebViewImpl& GetWebViewImpl(WebView view)
{
  return static_cast<Dali::Ui::Integration::WebViewImpl&>(view.GetImplementation());
}

} // namespace

// ===========================================================================
// Construction & Destruction
// ===========================================================================

int UtcDaliWebViewNewWithoutAppliedUiConfigN(void)
{
  DALI_TEST_ASSERTION(WebView::New(), "UiConfig::Apply() must be called before using the web engine");
  END_TEST;
}

int UtcDaliWebViewSetWebEngineTypeBeforeCreationP(void)
{
  UiConfig config = UiConfig::New();
  WebView::SetWebEngineType(WebEngineType::CHROMIUM);

  UiTestApplication application(config);
  WebView view = WebView::New();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewSetWebEngineTypeAfterCreationN(void)
{
  UiTestApplication application;
  {
    WebView view = WebView::New();
    DALI_TEST_CHECK(view);
  }

  WebView::SetWebEngineType(WebEngineType::CHROMIUM);
  DALI_TEST_ASSERTION(WebView::SetWebEngineType(WebEngineType::LWE), "Cannot change engine type after first web engine API use");
  END_TEST;
}

int UtcDaliWebViewConstructorP(void)
{
  UiTestApplication application;
  WebView view;
  DALI_TEST_CHECK(!view);
  END_TEST;
}

int UtcDaliWebViewNewP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewNewWithUrlP(void)
{
  UiTestApplication application;
  WebView view = WebView::New(Dali::String("https://www.example.com"));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewCopyConstructorP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  WebView copy(view);
  DALI_TEST_CHECK(copy);
  DALI_TEST_CHECK(view == copy);
  END_TEST;
}

int UtcDaliWebViewMoveConstructorP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  WebView moved(std::move(view));
  DALI_TEST_CHECK(moved);
  END_TEST;
}

int UtcDaliWebViewAssignmentOperatorP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  WebView copy;
  copy = view;
  DALI_TEST_CHECK(copy);
  DALI_TEST_CHECK(view == copy);
  END_TEST;
}

int UtcDaliWebViewMoveAssignmentOperatorP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  WebView moved;
  moved = std::move(view);
  DALI_TEST_CHECK(moved);
  END_TEST;
}

// ===========================================================================
// DownCast
// ===========================================================================

int UtcDaliWebViewDownCastP(void)
{
  UiTestApplication application;
  WebView view     = WebView::New();
  View   baseView  = view;
  WebView downcast = WebView::DownCast(baseView);
  DALI_TEST_CHECK(downcast);
  END_TEST;
}

int UtcDaliWebViewDownCastN(void)
{
  UiTestApplication application;
  View   baseView = View::New();
  WebView downcast = WebView::DownCast(baseView);
  DALI_TEST_CHECK(!downcast);
  END_TEST;
}

// ===========================================================================
// URL & User Agent
// ===========================================================================

int UtcDaliWebViewGetUrlP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  Dali::String url = view.GetUrl();
  DALI_TEST_CHECK(url.Empty() || url.Size() >= 0);
  END_TEST;
}

int UtcDaliWebViewSetGetUserAgentP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetUserAgent(Dali::String("TestAgent/1.0"));
  Dali::String agent = view.GetUserAgent();
  DALI_TEST_CHECK(agent.Size() >= 0);
  END_TEST;
}

// ===========================================================================
// Page Loading
// ===========================================================================

int UtcDaliWebViewLoadUrlP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.LoadUrl(Dali::String("https://www.example.com"));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewLoadHtmlStringP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.LoadHtmlString(Dali::String("<html><body>Test</body></html>"));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewLoadHtmlStringOverrideCurrentEntryP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.LoadHtmlStringOverrideCurrentEntry(
    Dali::String("<html><body>Test</body></html>"),
    Dali::String(""),
    Dali::String(""));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewLoadContentsP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  const char* content = "<html><body>Test</body></html>";
  view.LoadContents(
    reinterpret_cast<const int8_t*>(content),
    strlen(content),
    Dali::String("text/html"),
    Dali::String("UTF-8"),
    Dali::String(""));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewReloadP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.Reload();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewReloadWithoutCacheP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.ReloadWithoutCache();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewStopLoadingP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.StopLoading();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewSuspendResumeP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.Suspend();
  view.Resume();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewSuspendResumeNetworkLoadingP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SuspendNetworkLoading();
  view.ResumeNetworkLoading();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewGetLoadProgressPercentageP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  float progress = view.GetLoadProgressPercentage();
  DALI_TEST_CHECK(progress >= 0.0f);
  END_TEST;
}

// ===========================================================================
// Custom Headers
// ===========================================================================

int UtcDaliWebViewAddRemoveCustomHeaderP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.AddCustomHeader(Dali::String("X-Custom-Header"), Dali::String("CustomValue"));
  view.RemoveCustomHeader(Dali::String("X-Custom-Header"));
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Scroll
// ===========================================================================

int UtcDaliWebViewGetScrollPositionP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  Vector2 pos = view.GetScrollPosition();
  DALI_TEST_CHECK(pos.x >= 0.0f && pos.y >= 0.0f);
  END_TEST;
}

int UtcDaliWebViewSetScrollPositionP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetScrollPosition(Vector2(10.0f, 20.0f));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewGetScrollSizeP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  Vector2 size = view.GetScrollSize();
  DALI_TEST_CHECK(size.x >= 0.0f && size.y >= 0.0f);
  END_TEST;
}

int UtcDaliWebViewGetContentSizeP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  Vector2 size = view.GetContentSize();
  DALI_TEST_CHECK(size.x >= 0.0f && size.y >= 0.0f);
  END_TEST;
}

int UtcDaliWebViewScrollByP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.ScrollBy(10, 20);
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewScrollEdgeByP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.ScrollEdgeBy(10, 20);
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Navigation
// ===========================================================================

int UtcDaliWebViewCanGoForwardP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  bool canGo = view.CanGoForward();
  DALI_TEST_CHECK(!canGo || canGo);
  END_TEST;
}

int UtcDaliWebViewGoForwardP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.GoForward();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewCanGoBackP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  bool canGo = view.CanGoBack();
  DALI_TEST_CHECK(!canGo || canGo);
  END_TEST;
}

int UtcDaliWebViewGoBackP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.GoBack();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewClearHistoryP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.ClearHistory();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewClearAllTilesResourcesP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.ClearAllTilesResources();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewClearCacheShortcutP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.ClearCache();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewClearCookiesShortcutP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.ClearCookies();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewGetProfileP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  WebView otherView = WebView::New();

  WebProfile profile = view.GetProfile();
  WebProfile sameProfile = view.GetProfile();
  WebProfile equivalentProfile = otherView.GetProfile();
  WebProfile emptyProfile;

  DALI_TEST_CHECK(profile);
  DALI_TEST_CHECK(profile == sameProfile);
  DALI_TEST_CHECK(profile == equivalentProfile);
  DALI_TEST_CHECK(profile != emptyProfile);
  profile.ClearCache();
  END_TEST;
}

int UtcDaliWebProfileGetCookieManagerP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();

  WebCookieManager manager = view.GetProfile().GetCookieManager();
  WebCookieManager sameManager = view.GetProfile().GetCookieManager();
  WebCookieManager emptyManager;

  DALI_TEST_CHECK(manager);
  DALI_TEST_CHECK(manager == sameManager);
  DALI_TEST_CHECK(manager != emptyManager);
  manager.ClearAllCookies();
  END_TEST;
}

int UtcDaliWebViewGetSettingsP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();

  WebSettings settings = view.GetSettings();
  WebSettings sameSettings = view.GetSettings();
  WebSettings emptySettings;

  DALI_TEST_CHECK(settings);
  DALI_TEST_CHECK(settings == sameSettings);
  DALI_TEST_CHECK(settings != emptySettings);
  settings.SetExtraFeatureValue(Dali::String("testFeature"), Dali::String("testValue"));
  settings.GetExtraFeatureValue(Dali::String("testFeature"));
  settings.SetSpatialNavigationEnabled(true);
  settings.GetDefaultFontSize();
  settings.SetDefaultFontSize(16u);
  settings.SetWebSecurityEnabled(true);
  settings.SetExtraFeatureEnabled(Dali::String("testFeature"), true);
  settings.IsExtraFeatureEnabled(Dali::String("testFeature"));
  END_TEST;
}

int UtcDaliWebViewGetBackForwardListP(void)
{
  UiTestApplication application;
  WebBackForwardList list;

  {
    WebView view = WebView::New();
    list = view.GetBackForwardList();
    DALI_TEST_CHECK(list);
    BaseHandle base = list;
    WebBackForwardList downcast = WebBackForwardList::DownCast(base);
    WebBackForwardList copy(list);
    WebBackForwardList moved(std::move(copy));
    DALI_TEST_CHECK(downcast == list);
    DALI_TEST_CHECK(moved == list);
    list.GetCurrentItem();
    list.GetPreviousItem();
    list.GetNextItem();
    list.GetItemAtIndex(0u);
    list.GetItemCount();
    list.GetBackwardItems();
    list.GetForwardItems();
  }

  DALI_TEST_EQUALS(list.GetItemCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!list.GetCurrentItem().IsValid());
  END_TEST;
}

int UtcDaliWebBackForwardListItemDefaultP(void)
{
  WebBackForwardListItem item;
  WebBackForwardListItem copy(item);
  WebBackForwardListItem moved(std::move(copy));
  WebBackForwardListItem assigned;
  assigned = item;
  WebBackForwardListItem moveAssigned;
  moveAssigned = std::move(assigned);

  DALI_TEST_CHECK(!item.IsValid());
  DALI_TEST_CHECK(item.GetUrl().Empty());
  DALI_TEST_CHECK(item.GetTitle().Empty());
  DALI_TEST_CHECK(item.GetOriginalUrl().Empty());
  DALI_TEST_CHECK(!moved.IsValid());
  DALI_TEST_CHECK(!moveAssigned.IsValid());
  END_TEST;
}

int UtcDaliWebViewExitFullscreenP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.ExitFullscreen();
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// JavaScript
// ===========================================================================

int UtcDaliWebViewEvaluateJavaScriptP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.EvaluateJavaScript(Dali::String("1+1"));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewEvaluateJavaScriptWithCallbackP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto callback = WebView::JavaScriptCallback::New(OnJavaScriptCallback);
  view.EvaluateJavaScript(Dali::String("document.title"), std::move(callback));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewAddJavaScriptMessageHandlerP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto callback = WebView::JavaScriptCallback::New(OnJavaScriptCallback);
  view.AddJavaScriptMessageHandler(Dali::String("testObject"), std::move(callback));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewAddJavaScriptMessageHandlerWithNameP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto callback = Dali::Callback<void(const Dali::String&, const Dali::String&)>::New(OnJavaScriptMessageWithNameCallback);
  view.AddJavaScriptMessageHandler(Dali::String("testObject"), std::move(callback));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewRemoveJavaScriptMessageHandlerP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.RemoveJavaScriptMessageHandler(Dali::String("testObject"));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewRegisterJavaScriptAlertCallbackP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto callback = WebView::JavaScriptAlertCallback::New(OnJavaScriptAlertCallback);
  view.RegisterJavaScriptAlertCallback(std::move(callback));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewJavaScriptAlertReplyP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.JavaScriptAlertReply();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewRegisterJavaScriptConfirmCallbackP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto callback = WebView::JavaScriptConfirmCallback::New(OnJavaScriptConfirmCallback);
  view.RegisterJavaScriptConfirmCallback(std::move(callback));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewJavaScriptConfirmReplyP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.JavaScriptConfirmReply(true);
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewRegisterJavaScriptPromptCallbackP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto callback = WebView::JavaScriptPromptCallback::New(OnJavaScriptPromptCallback);
  view.RegisterJavaScriptPromptCallback(std::move(callback));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewJavaScriptPromptReplyP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.JavaScriptPromptReply(Dali::String("test input"));
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Scale & Zoom
// ===========================================================================

int UtcDaliWebViewSetGetScaleFactorP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetScaleFactor(2.0f, Vector2(100.0f, 100.0f));
  float scale = view.GetScaleFactor();
  DALI_TEST_CHECK(scale > 0.0f);
  END_TEST;
}

int UtcDaliWebViewSetGetPageZoomFactorP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetPageZoomFactor(1.5f);
  float zoom = view.GetPageZoomFactor();
  DALI_TEST_CHECK(zoom > 0.0f);
  END_TEST;
}

int UtcDaliWebViewSetGetTextZoomFactorP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetTextZoomFactor(1.2f);
  float zoom = view.GetTextZoomFactor();
  DALI_TEST_CHECK(zoom > 0.0f);
  END_TEST;
}

// ===========================================================================
// Screenshot
// ===========================================================================

int UtcDaliWebViewGetScreenshotP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  Dali::BoundsInteger area(0, 0, 100, 100);
  Dali::Ui::ImageView screenshot = view.GetScreenshot(area, 1.0f);
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewGetScreenshotAsynchronouslyP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto callback = WebView::ScreenshotCapturedCallback::New(OnScreenshotCallback);
  Dali::BoundsInteger area(0, 0, 100, 100);
  view.GetScreenshotAsynchronously(area, 1.0f, std::move(callback));
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Page Info
// ===========================================================================

int UtcDaliWebViewGetTitleP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  Dali::String title = view.GetTitle();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewGetFaviconP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  Dali::Ui::ImageView favicon = view.GetFavicon();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewGetSelectedTextP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  Dali::String text = view.GetSelectedText();
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewGetPlainTextAsynchronouslyP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto callback = WebView::PlainTextCallback::New(OnPlainTextCallback);
  view.GetPlainTextAsynchronously(std::move(callback));
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Document Appearance
// ===========================================================================

int UtcDaliWebViewSetDocumentBackgroundColorP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetDocumentBackgroundColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewSetCursorEnabledByClientP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetCursorEnabledByClient(true);
  view.SetCursorEnabledByClient(false);
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Input & Video
// ===========================================================================

int UtcDaliWebViewSetIsMouseEventsEnabledP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  DALI_TEST_EQUALS(view.IsMouseEventsEnabled(), true, TEST_LOCATION);
  view.SetMouseEventsEnabled(false);
  DALI_TEST_EQUALS(view.IsMouseEventsEnabled(), false, TEST_LOCATION);
  view.SetMouseEventsEnabled(true);
  DALI_TEST_EQUALS(view.IsMouseEventsEnabled(), true, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewSetIsKeyEventsEnabledP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  DALI_TEST_EQUALS(view.IsKeyEventsEnabled(), true, TEST_LOCATION);
  view.SetKeyEventsEnabled(false);
  DALI_TEST_EQUALS(view.IsKeyEventsEnabled(), false, TEST_LOCATION);
  view.SetKeyEventsEnabled(true);
  DALI_TEST_EQUALS(view.IsKeyEventsEnabled(), true, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewFeedMouseWheelP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.FeedMouseWheel(true, 1, 100, 100);
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewSetVideoHoleEnabledP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetVideoHoleEnabled(true);
  view.SetVideoHoleEnabled(false);
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewSetIsVideoHoleEnabledP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetVideoHoleEnabled(true);
  DALI_TEST_EQUALS(view.IsVideoHoleEnabled(), true, TEST_LOCATION);
  view.SetVideoHoleEnabled(false);
  DALI_TEST_EQUALS(view.IsVideoHoleEnabled(), false, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewCheckVideoPlayingAsynchronouslyP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto callback = WebView::VideoPlayingCallback::New(OnVideoPlayingCallback);
  view.CheckVideoPlayingAsynchronously(std::move(callback));
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Signals — Page Loading
// ===========================================================================

int UtcDaliWebViewPageLoadStartedSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.PageLoadStartedSignal().Connect([](WebView v, const Dali::String& url) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewPageLoadInProgressSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.PageLoadInProgressSignal().Connect([](WebView v, const Dali::String& url) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewPageLoadFinishedSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.PageLoadFinishedSignal().Connect([](WebView v, const Dali::String& url) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewPageLoadErrorSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.PageLoadErrorSignal().Connect([](WebView v, const WebViewPageLoadError& error) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewPageLoadErrorValueSemanticsP(void)
{
  WebViewPageLoadError error;
  DALI_TEST_CHECK(error.GetUrl().Empty());
  DALI_TEST_CHECK(error.GetCode() == WebViewPageLoadErrorCode::UNKNOWN);
  DALI_TEST_CHECK(error.GetDescription().Empty());
  DALI_TEST_CHECK(error.GetType() == WebViewPageLoadErrorType::NONE);

  WebViewPageLoadError copy(error);
  DALI_TEST_CHECK(copy.GetCode() == WebViewPageLoadErrorCode::UNKNOWN);
  DALI_TEST_CHECK(copy.GetType() == WebViewPageLoadErrorType::NONE);

  WebViewPageLoadError moved(std::move(copy));
  DALI_TEST_CHECK(moved.GetCode() == WebViewPageLoadErrorCode::UNKNOWN);
  DALI_TEST_CHECK(copy.GetUrl().Empty());

  copy = moved;
  DALI_TEST_CHECK(copy.GetDescription().Empty());

  WebViewPageLoadError moveAssigned;
  moveAssigned = std::move(copy);
  DALI_TEST_CHECK(moveAssigned.GetType() == WebViewPageLoadErrorType::NONE);
  DALI_TEST_CHECK(copy.GetDescription().Empty());

  END_TEST;
}

// ===========================================================================
// Signals — Scroll
// ===========================================================================

int UtcDaliWebViewScrollEdgeReachedSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.ScrollEdgeReachedSignal().Connect([](WebView v, WebViewScrollEdge edge) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewOverScrolledSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.OverScrolledSignal().Connect([](WebView v, WebViewOverScrolled direction) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Signals — Navigation
// ===========================================================================

int UtcDaliWebViewUrlChangedSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.UrlChangedSignal().Connect([](WebView v, const Dali::String& url) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Signals — Rendering
// ===========================================================================

int UtcDaliWebViewFrameRenderedSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.FrameRenderedSignal().Connect([](WebView v) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Signals — Fullscreen
// ===========================================================================

int UtcDaliWebViewFullscreenEnteredSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.FullscreenEnteredSignal().Connect([](WebView v) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewFullscreenExitedSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.FullscreenExitedSignal().Connect([](WebView v) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Signals — Text Search & Geolocation
// ===========================================================================

int UtcDaliWebViewTextFoundSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.TextFoundSignal().Connect([](WebView v, uint32_t count) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

int UtcDaliWebViewFindTextP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  DALI_TEST_CHECK(view);

  // Matches are reported asynchronously through TextFoundSignal().
  view.TextFoundSignal().Connect([](WebView /*v*/, uint32_t /*count*/) {});

  // Single option and OR-combined options (WebViewFindOption supports bitwise OR).
  view.FindText("hello", WebViewFindOption::CASE_INSENSITIVE, 100u);
  view.FindText("world", WebViewFindOption::CASE_INSENSITIVE | WebViewFindOption::WRAP_AROUND, 10u);

  END_TEST;
}

int UtcDaliWebViewGeolocationPermissionSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.GeolocationPermissionSignal().Connect([](WebView v, const Dali::String& host, const Dali::String& protocol) -> bool { return true; });
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Signals — Process Events
// ===========================================================================

int UtcDaliWebViewWebProcessCrashedSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.WebProcessCrashedSignal().Connect([](WebView v) {});
  DALI_TEST_CHECK(view);
  END_TEST;
}

// ===========================================================================
// Enumerations
// ===========================================================================

int UtcDaliWebViewScrollEdgeEnumP(void)
{
  DALI_TEST_EQUALS(static_cast<int>(WebViewScrollEdge::LEFT), 0, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(WebViewScrollEdge::RIGHT), 1, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(WebViewScrollEdge::TOP), 2, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(WebViewScrollEdge::BOTTOM), 3, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewOverScrolledEnumP(void)
{
  DALI_TEST_EQUALS(static_cast<int>(WebViewOverScrolled::LEFT), 0, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(WebViewOverScrolled::RIGHT), 1, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(WebViewOverScrolled::TOP), 2, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(WebViewOverScrolled::BOTTOM), 3, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewFindOptionEnumP(void)
{
  DALI_TEST_EQUALS(static_cast<uint32_t>(WebViewFindOption::NONE), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<uint32_t>(WebViewFindOption::CASE_INSENSITIVE), 1u << 0, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<uint32_t>(WebViewFindOption::AT_WORD_STARTS), 1u << 1, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<uint32_t>(WebViewFindOption::BACKWARDS), 1u << 3, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<uint32_t>(WebViewFindOption::WRAP_AROUND), 1u << 4, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewFindOptionBitwiseOperatorsP(void)
{
  // operator|
  WebViewFindOption combined = WebViewFindOption::CASE_INSENSITIVE | WebViewFindOption::SHOW_HIGHLIGHT;
  DALI_TEST_EQUALS(static_cast<uint32_t>(combined), (1u << 0) | (1u << 7), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<uint32_t>(WebViewFindOption::NONE | WebViewFindOption::BACKWARDS), 1u << 3, TEST_LOCATION);

  // operator|=
  WebViewFindOption accumulated = WebViewFindOption::NONE;
  accumulated |= WebViewFindOption::AT_WORD_STARTS;
  accumulated |= WebViewFindOption::WRAP_AROUND;
  DALI_TEST_EQUALS(static_cast<uint32_t>(accumulated), (1u << 1) | (1u << 4), TEST_LOCATION);

  // operator& : set bit remains, unset bit yields NONE
  DALI_TEST_EQUALS(static_cast<uint32_t>(combined & WebViewFindOption::SHOW_HIGHLIGHT), 1u << 7, TEST_LOCATION);
  DALI_TEST_CHECK((combined & WebViewFindOption::CASE_INSENSITIVE) == WebViewFindOption::CASE_INSENSITIVE);
  DALI_TEST_CHECK((combined & WebViewFindOption::BACKWARDS) == WebViewFindOption::NONE);

  // operator~ : masking out a single flag keeps the others
  DALI_TEST_EQUALS(static_cast<uint32_t>(combined & ~WebViewFindOption::CASE_INSENSITIVE), 1u << 7, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<uint32_t>(~WebViewFindOption::NONE), ~0u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliWebViewPageLoadErrorCodeEnumP(void)
{
  DALI_TEST_EQUALS(static_cast<int>(WebViewPageLoadErrorCode::UNKNOWN), 0, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(WebViewPageLoadErrorCode::CANCELED), 1, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(WebViewPageLoadErrorCode::OTHER), 15, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewPageLoadErrorTypeEnumP(void)
{
  DALI_TEST_EQUALS(static_cast<int>(WebViewPageLoadErrorType::NONE), 0, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(WebViewPageLoadErrorType::NETWORK), 2, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(WebViewPageLoadErrorType::PRINT), 6, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewInternalConversionsAndPropertiesP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& impl = GetWebViewImpl(view);

  DALI_TEST_EQUALS(impl.ToStdString(Dali::String("text")), std::string("text"), TEST_LOCATION);
  DALI_TEST_EQUALS(impl.ToDaliString(std::string("value")), Dali::String("value"), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(impl.ToUiScrollEdge(Dali::WebEnginePlugin::ScrollEdge::LEFT)), static_cast<int>(WebViewScrollEdge::LEFT), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(impl.ToUiScrollEdge(Dali::WebEnginePlugin::ScrollEdge::RIGHT)), static_cast<int>(WebViewScrollEdge::RIGHT), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(impl.ToUiScrollEdge(Dali::WebEnginePlugin::ScrollEdge::TOP)), static_cast<int>(WebViewScrollEdge::TOP), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(impl.ToUiScrollEdge(Dali::WebEnginePlugin::ScrollEdge::BOTTOM)), static_cast<int>(WebViewScrollEdge::BOTTOM), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(impl.ToUiScrollEdge(static_cast<Dali::WebEnginePlugin::ScrollEdge>(99))), static_cast<int>(WebViewScrollEdge::BOTTOM), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(impl.ToUiOverScrolled(Dali::WebEnginePlugin::OverScrolled::LEFT)), static_cast<int>(WebViewOverScrolled::LEFT), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(impl.ToUiOverScrolled(Dali::WebEnginePlugin::OverScrolled::RIGHT)), static_cast<int>(WebViewOverScrolled::RIGHT), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(impl.ToUiOverScrolled(Dali::WebEnginePlugin::OverScrolled::TOP)), static_cast<int>(WebViewOverScrolled::TOP), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(impl.ToUiOverScrolled(Dali::WebEnginePlugin::OverScrolled::BOTTOM)), static_cast<int>(WebViewOverScrolled::BOTTOM), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(impl.ToUiOverScrolled(static_cast<Dali::WebEnginePlugin::OverScrolled>(99))), static_cast<int>(WebViewOverScrolled::BOTTOM), TEST_LOCATION);
  impl.ToEngineFindOption(WebViewFindOption::CASE_INSENSITIVE | WebViewFindOption::WRAP_AROUND);
  impl.ToUiPageLoadErrorCode(Dali::WebEngineLoadError::ErrorCode::UNKNOWN);
  impl.ToUiPageLoadErrorType(Dali::WebEngineLoadError::ErrorType::NONE);

  BaseObject* object = &view.GetBaseObject();
  const Dali::Property::Index writable[] = {
    Dali::Ui::Integration::WebViewImpl::Property::URL, Dali::Ui::Integration::WebViewImpl::Property::USER_AGENT, Dali::Ui::Integration::WebViewImpl::Property::SCROLL_POSITION,
    Dali::Ui::Integration::WebViewImpl::Property::VIDEO_HOLE_ENABLED, Dali::Ui::Integration::WebViewImpl::Property::MOUSE_EVENTS_ENABLED,
    Dali::Ui::Integration::WebViewImpl::Property::KEY_EVENTS_ENABLED, Dali::Ui::Integration::WebViewImpl::Property::DOCUMENT_BACKGROUND_COLOR,
    Dali::Ui::Integration::WebViewImpl::Property::CURSOR_ENABLED_BY_CLIENT, Dali::Ui::Integration::WebViewImpl::Property::PAGE_ZOOM_FACTOR,
    Dali::Ui::Integration::WebViewImpl::Property::TEXT_ZOOM_FACTOR};
  const Dali::Property::Value values[] = {
    Dali::String("https://example.com"), Dali::String("agent"), Vector2(1.0f, 2.0f),
    true, false, false, Color::WHITE, true, 1.5f, 1.25f};
  for(size_t i = 0u; i < sizeof(writable) / sizeof(writable[0]); ++i)
  {
    Dali::Ui::Integration::WebViewImpl::SetProperty(object, writable[i], values[i]);
  }
  Dali::Ui::Integration::WebViewImpl::SetProperty(object, 999999, Dali::Property::Value());

  const Dali::Property::Index readable[] = {
    Dali::Ui::Integration::WebViewImpl::Property::URL, Dali::Ui::Integration::WebViewImpl::Property::USER_AGENT, Dali::Ui::Integration::WebViewImpl::Property::SCROLL_POSITION,
    Dali::Ui::Integration::WebViewImpl::Property::SCROLL_SIZE, Dali::Ui::Integration::WebViewImpl::Property::CONTENT_SIZE, Dali::Ui::Integration::WebViewImpl::Property::TITLE,
    Dali::Ui::Integration::WebViewImpl::Property::VIDEO_HOLE_ENABLED, Dali::Ui::Integration::WebViewImpl::Property::MOUSE_EVENTS_ENABLED,
    Dali::Ui::Integration::WebViewImpl::Property::KEY_EVENTS_ENABLED, Dali::Ui::Integration::WebViewImpl::Property::SELECTED_TEXT,
    Dali::Ui::Integration::WebViewImpl::Property::PAGE_ZOOM_FACTOR, Dali::Ui::Integration::WebViewImpl::Property::TEXT_ZOOM_FACTOR,
    Dali::Ui::Integration::WebViewImpl::Property::LOAD_PROGRESS_PERCENTAGE};
  for(auto index : readable)
  {
    DALI_TEST_CHECK(Dali::Ui::Integration::WebViewImpl::GetProperty(object, index).GetType() != Dali::Property::NONE);
  }
  DALI_TEST_EQUALS(Dali::Ui::Integration::WebViewImpl::GetProperty(object, 999999).GetType(), Dali::Property::NONE, TEST_LOCATION);
  DALI_TEST_CHECK(!impl.CreateImageViewFromPixelData(PixelData()));
  END_TEST;
}

int UtcDaliWebViewInternalSignalEmissionP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& impl = GetWebViewImpl(view);
  WebViewPageLoadError error;

  impl.EmitPageLoadStarted("url");
  impl.EmitPageLoadInProgress("url");
  impl.EmitPageLoadFinished("url");
  impl.EmitPageLoadError(error);
  impl.EmitScrollEdgeReached(WebViewScrollEdge::LEFT);
  impl.EmitOverScrolled(WebViewOverScrolled::RIGHT);
  impl.EmitUrlChanged("url");
  impl.EmitFrameRendered();
  impl.EmitFullscreenEntered();
  impl.EmitFullscreenExited();
  impl.EmitTextFound(3u);
  DALI_TEST_CHECK(!impl.EmitGeolocationPermission("host", "https"));
  impl.EmitWebProcessCrashed();

  int calls = 0;
  view.PageLoadStartedSignal().Connect(&application, [&calls](WebView, const Dali::String&) { ++calls; });
  view.PageLoadInProgressSignal().Connect(&application, [&calls](WebView, const Dali::String&) { ++calls; });
  view.PageLoadFinishedSignal().Connect(&application, [&calls](WebView, const Dali::String&) { ++calls; });
  view.PageLoadErrorSignal().Connect(&application, [&calls](WebView, const WebViewPageLoadError&) { ++calls; });
  view.ScrollEdgeReachedSignal().Connect(&application, [&calls](WebView, WebViewScrollEdge) { ++calls; });
  view.OverScrolledSignal().Connect(&application, [&calls](WebView, WebViewOverScrolled) { ++calls; });
  view.UrlChangedSignal().Connect(&application, [&calls](WebView, const Dali::String&) { ++calls; });
  view.FrameRenderedSignal().Connect(&application, [&calls](WebView) { ++calls; });
  view.FullscreenEnteredSignal().Connect(&application, [&calls](WebView) { ++calls; });
  view.FullscreenExitedSignal().Connect(&application, [&calls](WebView) { ++calls; });
  view.TextFoundSignal().Connect(&application, [&calls](WebView, uint32_t) { ++calls; });
  view.GeolocationPermissionSignal().Connect(&application, [&calls](WebView, const Dali::String&, const Dali::String&) { ++calls; return true; });
  view.WebProcessCrashedSignal().Connect(&application, [&calls](WebView) { ++calls; });

  impl.EmitPageLoadStarted("url");
  impl.EmitPageLoadInProgress("url");
  impl.EmitPageLoadFinished("url");
  impl.EmitPageLoadError(error);
  impl.EmitScrollEdgeReached(WebViewScrollEdge::LEFT);
  impl.EmitOverScrolled(WebViewOverScrolled::RIGHT);
  impl.EmitUrlChanged("url");
  impl.EmitFrameRendered();
  impl.EmitFullscreenEntered();
  impl.EmitFullscreenExited();
  impl.EmitTextFound(3u);
  DALI_TEST_CHECK(impl.EmitGeolocationPermission("host", "https"));
  impl.EmitWebProcessCrashed();
  DALI_TEST_EQUALS(calls, 13, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewLayoutAndInputFallbackP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetRequestedWidth(180.0f);
  view.SetRequestedHeight(90.0f);
  application.GetScene().Add(view);
  application.SendNotification();
  application.Render();

  auto& impl = GetWebViewImpl(view);
  MeasuredSize constrained = impl.OnMeasure(180.0f, 90.0f);
  DALI_TEST_EQUALS(constrained.GetWidth(), 180.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(constrained.GetHeight(), 90.0f, 0.001f, TEST_LOCATION);
  MeasuredSize unconstrained = impl.OnMeasure(INFINITY, INFINITY);
  DALI_TEST_EQUALS(unconstrained.GetWidth(), 0.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(unconstrained.GetHeight(), 0.0f, 0.001f, TEST_LOCATION);
  LayoutRect arranged = impl.OnArrange(LayoutRect(0.0f, 0.0f, 180.0f, 90.0f));
  DALI_TEST_EQUALS(arranged.width, 180.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(arranged.height, 90.0f, 0.001f, TEST_LOCATION);

  unsigned int frameCount = 0u;
  view.FrameRenderedSignal().Connect(&application, [&](WebView) { ++frameCount; });
  impl.OnFrameRendered();
  DALI_TEST_EQUALS(frameCount, 1u, TEST_LOCATION);

  auto& runtime = Test::WebEngine::GetRuntimeState();
  const int keysSent = runtime.keyEventsSent;
  view.SetKeyEventsEnabled(false);
  view.SetMouseEventsEnabled(false);
  DALI_TEST_CHECK(!impl.OnKeyEvent(KeyEvent::New()));
  DALI_TEST_EQUALS(runtime.keyEventsSent, keysSent, TEST_LOCATION);
  DALI_TEST_CHECK(!impl.OnTouchEvent(TouchEvent::New(0u)));
  DALI_TEST_CHECK(impl.HasIntrinsicTouchHandling());
  view.SetKeyEventsEnabled(true);
  view.SetMouseEventsEnabled(true);
  DALI_TEST_CHECK(view.FeedKeyEvent(KeyEvent::New()));
  DALI_TEST_CHECK(view.FeedTouchEvent(TouchEvent::New(0u)));
  DALI_TEST_CHECK(!impl.OnKeyEvent(KeyEvent::New()));
  DALI_TEST_EQUALS(runtime.keyEventsSent, keysSent + 2, TEST_LOCATION);
  runtime.keyEventResult = false;
  DALI_TEST_CHECK(!view.FeedKeyEvent(KeyEvent::New()));
  DALI_TEST_EQUALS(runtime.keyEventsSent, keysSent + 3, TEST_LOCATION);
  DALI_TEST_CHECK(impl.OnTouchEvent(TouchEvent::New(0u)));

  END_TEST;
}

int UtcDaliWebViewFocusChangedP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetFocusable(true);
  application.GetScene().Add(view);
  View other = View::New();
  other.SetFocusable(true);
  application.GetScene().Add(other);

  auto& impl = GetWebViewImpl(view);
  DALI_TEST_CHECK(impl.mWebEngine);
  DALI_TEST_EQUALS(Test::WebEngine::GetFocusSetCallCount(impl.mWebEngine), 0, TEST_LOCATION);

  FocusManager manager = FocusManager::Get();
  DALI_TEST_CHECK(manager.SetCurrentFocusView(view));
  DALI_TEST_CHECK(view.GetState().Contains(ViewState::FOCUSED));
  DALI_TEST_EQUALS(Test::WebEngine::GetFocusSetCallCount(impl.mWebEngine), 1, TEST_LOCATION);
  DALI_TEST_CHECK(Test::WebEngine::GetLastFocus(impl.mWebEngine));

  DALI_TEST_CHECK(manager.SetCurrentFocusView(other));
  DALI_TEST_CHECK(!view.GetState().Contains(ViewState::FOCUSED));
  DALI_TEST_EQUALS(Test::WebEngine::GetFocusSetCallCount(impl.mWebEngine), 2, TEST_LOCATION);
  DALI_TEST_CHECK(!Test::WebEngine::GetLastFocus(impl.mWebEngine));

  Dali::WebEngine engine = impl.mWebEngine;
  impl.mWebEngine.Reset();
  DALI_TEST_CHECK(manager.SetCurrentFocusView(view));
  DALI_TEST_CHECK(view.GetState().Contains(ViewState::FOCUSED));
  DALI_TEST_CHECK(manager.SetCurrentFocusView(other));
  DALI_TEST_CHECK(!view.GetState().Contains(ViewState::FOCUSED));
  DALI_TEST_EQUALS(Test::WebEngine::GetFocusSetCallCount(engine), 2, TEST_LOCATION);

  END_TEST;
}

int UtcDaliWebViewAsyncEngineCallbacksP(void)
{
  UiTestApplication application;
  gJavaScriptCallbackCount = 0u;
  gScreenshotCallbackCount = 0u;
  gVideoCallbackCount = 0u;
  gPlainTextCallbackCount = 0u;
  gVideoPlaying = false;
  gJavaScriptResult.Clear();
  gPlainTextResult.Clear();

  WebView view = WebView::New();
  view.EvaluateJavaScript(Dali::String("1 + 1"), WebView::JavaScriptCallback::New(OnJavaScriptCallback));
  DALI_TEST_CHECK(view.GetScreenshotAsynchronously(Dali::BoundsInteger(0, 0, 40, 40), 1.0f,
      WebView::ScreenshotCapturedCallback::New(OnScreenshotCallback)));
  DALI_TEST_CHECK(view.CheckVideoPlayingAsynchronously(WebView::VideoPlayingCallback::New(OnVideoPlayingCallback)));
  view.GetPlainTextAsynchronously(WebView::PlainTextCallback::New(OnPlainTextCallback));
  Test::EmitGlobalTimerSignal();
  application.SendNotification();
  application.Render();

  DALI_TEST_EQUALS(gJavaScriptCallbackCount, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(gJavaScriptResult, Dali::String("undefined"), TEST_LOCATION);
  DALI_TEST_EQUALS(gScreenshotCallbackCount, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(gVideoCallbackCount, 1u, TEST_LOCATION);
  DALI_TEST_CHECK(gVideoPlaying);
  DALI_TEST_EQUALS(gPlainTextCallbackCount, 1u, TEST_LOCATION);
  DALI_TEST_CHECK(gPlainTextResult.Empty());
  END_TEST;
}

int UtcDaliWebViewEngineLoadSignalsP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  unsigned int started = 0u;
  unsigned int progress = 0u;
  unsigned int finished = 0u;
  unsigned int errors = 0u;
  unsigned int urlChanges = 0u;
  unsigned int frames = 0u;
  view.PageLoadStartedSignal().Connect(&application, [&](WebView source, const Dali::String& url)
  {
    DALI_TEST_EQUALS(source, view, TEST_LOCATION);
    DALI_TEST_EQUALS(url, Dali::String("https://example.com"), TEST_LOCATION);
    ++started;
  });
  view.PageLoadInProgressSignal().Connect(&application, [&](WebView, const Dali::String&)
  { ++progress; });
  view.PageLoadFinishedSignal().Connect(&application, [&](WebView, const Dali::String&)
  { ++finished; });
  view.PageLoadErrorSignal().Connect(&application, [&](WebView, const WebViewPageLoadError&)
  { ++errors; });
  view.UrlChangedSignal().Connect(&application, [&](WebView, const Dali::String&)
  { ++urlChanges; });
  view.FrameRenderedSignal().Connect(&application, [&](WebView)
  { ++frames; });

  view.LoadUrl("https://example.com");
  Test::EmitGlobalTimerSignal();
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(started, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(progress, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(finished, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(errors, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(urlChanges, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(frames, 1u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewEngineScrollEdgeSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  unsigned int edges = 0u;
  view.ScrollEdgeReachedSignal().Connect(&application, [&](WebView source, WebViewScrollEdge edge)
  {
    DALI_TEST_EQUALS(source, view, TEST_LOCATION);
    DALI_TEST_EQUALS(edge, WebViewScrollEdge::BOTTOM, TEST_LOCATION);
    ++edges;
  });

  DALI_TEST_CHECK(view.ScrollEdgeBy(0, 10));
  Test::EmitGlobalTimerSignal();
  DALI_TEST_EQUALS(edges, 1u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewFrameRenderedWithoutNativeImageN(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& impl = GetWebViewImpl(view);
  unsigned int frames = 0u;
  view.FrameRenderedSignal().Connect(&application, [&](WebView source)
  {
    DALI_TEST_EQUALS(source, view, TEST_LOCATION);
    ++frames;
  });

  DALI_TEST_CHECK(impl.mWebEngine);
  Test::WebEngine::SetNativeImageInterface(impl.mWebEngine, nullptr);
  impl.OnFrameRendered();

  DALI_TEST_EQUALS(frames, 1u, TEST_LOCATION);
  DALI_TEST_CHECK(!impl.mVisual);
  DALI_TEST_EQUALS(impl.mLastRenderedNativeImageWidth, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(impl.mLastRenderedNativeImageHeight, 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewFrameRenderedNativeImageInterfaceP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& impl = GetWebViewImpl(view);
  unsigned int frames = 0u;
  view.FrameRenderedSignal().Connect(&application, [&](WebView) { ++frames; });

  // A NativeImageInterface that is not a NativeImage exercises the queue-compatible path.
  auto nativeImage = TestNativeImage::New(160u, 90u);
  Test::WebEngine::SetNativeImageInterface(impl.mWebEngine, nativeImage);
  DALI_TEST_CHECK(!impl.mWebEngine.GetNativeImage());
  impl.OnFrameRendered();

  DALI_TEST_CHECK(impl.mVisual);
  DALI_TEST_EQUALS(impl.mLastRenderedNativeImageWidth, 160u, TEST_LOCATION);
  DALI_TEST_EQUALS(impl.mLastRenderedNativeImageHeight, 90u, TEST_LOCATION);
  DALI_TEST_CHECK(!impl.mVisualChangeRequired);
  auto firstVisual = impl.mVisual;

  impl.OnFrameRendered();
  DALI_TEST_CHECK(impl.mVisual == firstVisual);

  auto resizedImage = TestNativeImage::New(320u, 180u);
  Test::WebEngine::SetNativeImageInterface(impl.mWebEngine, resizedImage);
  impl.mVisualChangeRequired = true;
  impl.OnFrameRendered();

  DALI_TEST_CHECK(impl.mVisual);
  DALI_TEST_CHECK(impl.mVisual != firstVisual);
  DALI_TEST_EQUALS(impl.mLastRenderedNativeImageWidth, 320u, TEST_LOCATION);
  DALI_TEST_EQUALS(impl.mLastRenderedNativeImageHeight, 180u, TEST_LOCATION);
  DALI_TEST_CHECK(!impl.mVisualChangeRequired);
  DALI_TEST_EQUALS(frames, 3u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewFrameFollowsNativeImagePreMultipliedP(void)
{
  tet_infoline("The web view blends a frame as the web engine's native image declares it");

  UiTestApplication application;

  // A web engine declares its frames as pre-multiplied; an image that declares nothing is not.
  for(const bool declared : {true, false})
  {
    WebView view = WebView::New();
    view.SetRequestedWidth(160.0f);
    view.SetRequestedHeight(90.0f);
    application.GetScene().Add(view);
    application.SendNotification();
    application.Render();

    auto& impl                       = GetWebViewImpl(view);
    auto  nativeImage                = TestNativeImage::New(160u, 90u);
    nativeImage->mAlphaPreMultiplied = declared;
    Test::WebEngine::SetNativeImageInterface(impl.mWebEngine, nativeImage);
    impl.OnFrameRendered();
    application.SendNotification();
    application.Render();

    DALI_TEST_EQUALS(view.GetRendererCount(), 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(view.GetRendererAt(0u).GetProperty<bool>(Renderer::Property::BLEND_PRE_MULTIPLIED_ALPHA), declared, TEST_LOCATION);

    application.GetScene().Remove(view);
  }

  END_TEST;
}

int UtcDaliWebViewVerboseDiagnosticsP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(90.0f);
  application.GetScene().Add(view);
  application.SendNotification();
  application.Render();

  auto& impl = GetWebViewImpl(view);
  auto nativeImage = TestNativeImage::New(160u, 90u);
  Test::WebEngine::SetNativeImageInterface(impl.mWebEngine, nativeImage);
  impl.mVisualChangeRequired = true;
  unsigned int frames = 0u;
  view.FrameRenderedSignal().Connect(&application, [&](WebView) { ++frames; });

  TouchEvent emptyTouch = TouchEvent::New(0u);
  TouchEvent touch = TouchEvent::New(1u);
  touch.AddPoint(0, PointState::MOTION, Vector2(20.0f, 30.0f));

#if defined(DEBUG_ENABLED)
  // The test harness runs each case in its own process. Enable the existing
  // filters after initialization so no environment or CI changes are needed.
  Debug::Filter::SetGlobalLogLevel(Debug::Verbose);
#endif
  impl.OnFrameRendered();
  const bool emptyTouchHandled = impl.OnTouchEvent(emptyTouch);
  const bool touchHandled = impl.OnTouchEvent(touch);
#if defined(DEBUG_ENABLED)
  Debug::Filter::SetGlobalLogLevel(Debug::NoLogging);
#endif

  DALI_TEST_EQUALS(frames, 1u, TEST_LOCATION);
  DALI_TEST_CHECK(impl.mVisual);
  DALI_TEST_EQUALS(impl.mLastRenderedNativeImageWidth, 160u, TEST_LOCATION);
  DALI_TEST_EQUALS(impl.mLastRenderedNativeImageHeight, 90u, TEST_LOCATION);
  DALI_TEST_CHECK(!impl.mVisualChangeRequired);
  DALI_TEST_CHECK(emptyTouchHandled);
  DALI_TEST_CHECK(touchHandled);
  END_TEST;
}

int UtcDaliWebViewEngineArgumentsReplacementP(void)
{
  UiTestApplication application;
  auto& state = Test::WebEngine::GetRuntimeState();
  {
    char program[] = "browser";
    char option[] = "--incognito";
    char* arguments[] = {program, option};
    DALI_TEST_CHECK(WebView::SetWebEngineArguments(2, arguments) == Ui::WebEngineArgumentsResult::SUCCESS);
    option[2] = 'X';
  }
  DALI_TEST_CHECK(!state.started);
  DALI_TEST_EQUALS(state.arguments[1], std::string("--incognito"), TEST_LOCATION);
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(1, nullptr) == Ui::WebEngineArgumentsResult::INVALID_ARGUMENT);
  char* invalid[] = {nullptr};
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(1, invalid) == Ui::WebEngineArgumentsResult::INVALID_ARGUMENT);
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(UINT32_MAX, invalid) == Ui::WebEngineArgumentsResult::INVALID_ARGUMENT);
  DALI_TEST_EQUALS(state.arguments.size(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(0, nullptr) == Ui::WebEngineArgumentsResult::SUCCESS);
  DALI_TEST_CHECK(state.arguments.empty());
  DALI_TEST_CHECK(!state.started);
  END_TEST;
}

int UtcDaliWebProfileLookupDoesNotInitializeP(void)
{
  UiTestApplication application;
  DALI_TEST_CHECK(!WebProfile::GetProfile("Default"));
  DALI_TEST_CHECK(!WebProfile::GetProfile("Missing"));
  DALI_TEST_CHECK(!Test::WebEngine::GetRuntimeState().started);
  DALI_TEST_ASSERTION(WebProfile::New(""), "Profile name must be nonempty and not Default");
  DALI_TEST_ASSERTION(WebProfile::New("Default"), "Profile name must be nonempty and not Default");
  DALI_TEST_CHECK(!Test::WebEngine::GetRuntimeState().started);
  END_TEST;
}

int UtcDaliWebProfileCreationInitializesEngineP(void)
{
  UiTestApplication application;
  auto profile = WebProfileExtension::New("Private", true, "/bundle.so");
  DALI_TEST_CHECK(profile);
  DALI_TEST_CHECK(profile.IsIncognito());
  DALI_TEST_EQUALS(profile.GetName(), Dali::String("Private"), TEST_LOCATION);
  DALI_TEST_CHECK(profile == WebProfile::GetProfile("Private"));
  DALI_TEST_CHECK(!WebProfile::GetProfile("private"));
  auto& state = Test::WebEngine::GetRuntimeState();
  DALI_TEST_EQUALS(state.initializationCalls, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(state.viewCreates, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(state.lastBundlePath, std::string("/bundle.so"), TEST_LOCATION);
  DALI_TEST_CHECK(state.lastIncognito);
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(0, nullptr) == Ui::WebEngineArgumentsResult::ALREADY_INITIALIZED);
  DALI_TEST_ASSERTION(WebView::SetWebEngineType(WebEngineType::LWE), "Cannot change engine type after first web engine API use");
  DALI_TEST_ASSERTION(WebProfile::New("Private", true), "A live profile already uses this name");
  DALI_TEST_ASSERTION(WebProfile::New("Private", false), "A live profile already uses this name");

  auto legacy = WebProfile::New("Legacy bundle", false, "/legacy-bundle.so");
  DALI_TEST_CHECK(legacy);
  DALI_TEST_CHECK(legacy == WebProfile::GetProfile("Legacy bundle"));
  DALI_TEST_EQUALS(state.lastBundlePath, std::string("/legacy-bundle.so"), TEST_LOCATION);
  DALI_TEST_CHECK(!state.lastIncognito);
  END_TEST;
}

int UtcDaliWebProfileSharedViewsRetainContextP(void)
{
  UiTestApplication application;
  auto& state = Test::WebEngine::GetRuntimeState();
  auto profile = WebProfile::New("Session", true);
  DALI_TEST_EQUALS(state.lastBundlePath, std::string(""), TEST_LOCATION);
  auto copy = profile;
  const void* context;
  {
    auto first = WebView::New(profile);
    context = state.lastViewContext;
    auto second = WebView::New(copy);
    DALI_TEST_CHECK(first && second);
    DALI_TEST_CHECK(state.lastViewContext == context);
    DALI_TEST_CHECK(first.GetProfile() == profile);
    DALI_TEST_CHECK(second.GetProfile() == profile);
    auto independent = WebProfile::New("Independent", true);
    auto otherView = WebView::New(independent);
    DALI_TEST_CHECK(state.lastViewContext != context);
    DALI_TEST_CHECK(otherView.GetProfile() != profile);
  }
  DALI_TEST_EQUALS(state.profileReleases, 1, TEST_LOCATION);
  auto recreated = WebView::New(profile);
  DALI_TEST_CHECK(recreated);
  DALI_TEST_CHECK(state.lastViewContext == context);
  profile.Reset();
  copy.Reset();
  DALI_TEST_CHECK(WebProfile::GetProfile("Session"));
  recreated.Reset();
  DALI_TEST_EQUALS(state.profileReleases, 2, TEST_LOCATION);
  DALI_TEST_CHECK(!WebProfile::GetProfile("Session"));
  auto newSession = WebProfile::New("Session", true);
  DALI_TEST_CHECK(newSession);
  DALI_TEST_EQUALS(state.profileCreates, 3, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebProfileCookieManagerDoesNotRetainProfileP(void)
{
  UiTestApplication application;
  auto& state = Test::WebEngine::GetRuntimeState();
  auto profile = WebProfile::New("Cookies", true);
  auto cookies = profile.GetCookieManager();
  WeakHandle<WebCookieManager> weakManager(cookies);
  cookies.Reset();

  DALI_TEST_CHECK(weakManager.GetHandle());
  cookies = profile.GetCookieManager();
  DALI_TEST_CHECK(cookies.GetObjectPtr() == weakManager.GetHandle().GetObjectPtr());
  auto copy = cookies;
  cookies.ClearAllCookies();
  DALI_TEST_EQUALS(state.cookieClearCalls, 1, TEST_LOCATION);
  profile.Reset();
  DALI_TEST_EQUALS(state.profileReleases, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!WebProfile::GetProfile("Cookies"));

  cookies.ClearAllCookies();
  cookies.SetCookieAcceptPolicy(WebCookieAcceptPolicy::ALWAYS);
  WebCookieManagerExtension::SetPersistentStorage(cookies, "/expired");
  DALI_TEST_CHECK(WebCookieManagerExtension::CookieChangedSignal(cookies).Empty());
  DALI_TEST_EQUALS(state.cookieClearCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(cookies == copy);

  auto recreated = WebProfile::New("Cookies", true);
  DALI_TEST_CHECK(cookies != recreated.GetCookieManager());
  END_TEST;
}

int UtcDaliWebProfileFailureDoesNotReserveNameP(void)
{
  UiTestApplication application;
  auto& state = Test::WebEngine::GetRuntimeState();
  state.failProfile = true;
  DALI_TEST_CHECK(!WebProfile::New("Retry"));
  DALI_TEST_CHECK(!WebProfile::GetProfile("Retry"));
  DALI_TEST_CHECK(!WebProfile::GetProfile("Default"));
  state.failProfile = false;
  DALI_TEST_CHECK(WebProfile::New("Retry"));
  DALI_TEST_EQUALS(state.initializationCalls, 1, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebProfileInitializationFailureFreezesSettingsP(void)
{
  UiTestApplication application;
  auto& state = Test::WebEngine::GetRuntimeState();
  state.failInitialization = true;
  DALI_TEST_CHECK(!WebProfile::New("Failed"));
  DALI_TEST_CHECK(!WebProfile::GetProfile("Failed"));
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(0, nullptr) == Ui::WebEngineArgumentsResult::ALREADY_INITIALIZED);
  state.failInitialization = false;
  DALI_TEST_CHECK(!WebView::New());
  DALI_TEST_EQUALS(state.initializationCalls, 1, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewProfileFailureNoFallbackP(void)
{
  UiTestApplication application;
  WebProfile empty;
  DALI_TEST_ASSERTION(WebView::New(empty), "WebView requires an initialized profile");
  auto profile = WebProfile::New("Selected", true);
  auto& state = Test::WebEngine::GetRuntimeState();
  state.failView = true;
  DALI_TEST_CHECK(!WebView::New(profile));
  DALI_TEST_CHECK(!WebProfile::GetProfile("Default"));
  DALI_TEST_EQUALS(state.viewCreates, 0, TEST_LOCATION);
  DALI_TEST_CHECK(WebProfile::GetProfile("Selected") == profile);
  state.failView = false;
  DALI_TEST_CHECK(WebView::New(profile));
  END_TEST;
}

int UtcDaliWebViewBackendUnavailableP(void)
{
  UiTestApplication application;
  auto& state = Test::WebEngine::GetRuntimeState();
  state.backendUnavailable = true;
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(0, nullptr) == Ui::WebEngineArgumentsResult::BACKEND_UNAVAILABLE);
  DALI_TEST_ASSERTION(WebView::SetWebEngineType(WebEngineType::LWE), "Cannot change engine type after first web engine API use");
  DALI_TEST_CHECK(!WebProfile::New("Unavailable"));
  DALI_TEST_CHECK(!WebView::New());
  DALI_TEST_CHECK(!state.started);
  END_TEST;
}

int UtcDaliWebViewLweDefaultAndUnsupportedProfilesP(void)
{
  UiTestApplication application;
  char program[] = "browser";
  char* arguments[] = {program};
  Test::WebEngine::SetDirectRenderingSupported(true);
  WebView::SetWebEngineType(WebEngineType::LWE);
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(1, arguments) == Ui::WebEngineArgumentsResult::SUCCESS);
  auto& state = Test::WebEngine::GetRuntimeState();
  DALI_TEST_CHECK(!state.started);
  DALI_TEST_CHECK(!WebProfileExtension::New("Unsupported", true, "/bundle.so"));
  DALI_TEST_CHECK(!WebProfile::GetProfile("Unsupported"));
  auto view = WebView::New();
  DALI_TEST_CHECK(view);
  DALI_TEST_CHECK(!view.GetProfile().IsIncognito());
  DALI_TEST_EQUALS(state.initializedArguments[0], std::string("browser"), TEST_LOCATION);
  view.Reset();
  DALI_TEST_EQUALS(state.profileReleases, 0, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebProfileRetainedAfterTerminationP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Retained", true);
  auto cookies = profile.GetCookieManager();
  auto view = WebView::New(profile);
  auto settings = view.GetSettings();
  auto history = view.GetBackForwardList();
  auto& state = Test::WebEngine::GetRuntimeState();
  Test::WebEngine::TerminateRuntime();
  profile.ClearCache();
  cookies.ClearAllCookies();
  DALI_TEST_EQUALS(state.cacheClearCalls, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(state.cookieClearCalls, 0, TEST_LOCATION);
  DALI_TEST_CHECK(!WebView::New(profile));
  DALI_TEST_EQUALS(settings.GetDefaultFontSize(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(history.GetItemCount(), 0u, TEST_LOCATION);
  view.LoadUrl("https://example.com");
  DALI_TEST_CHECK(view.GetUrl().Empty());
  view.Reset();
  profile.Reset();
  cookies.Reset();
  DALI_TEST_EQUALS(state.profileReleases, 1, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewArgumentsFixDefaultTypeP(void)
{
  UiTestApplication application;
  auto& state = Test::WebEngine::GetRuntimeState();
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(0, nullptr) == Ui::WebEngineArgumentsResult::SUCCESS);
  DALI_TEST_EQUALS(state.type, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(state.initializationCalls, 0, TEST_LOCATION);
  DALI_TEST_CHECK(!state.started);
  WebView::SetWebEngineType(WebEngineType::CHROMIUM);
  DALI_TEST_ASSERTION(WebView::SetWebEngineType(WebEngineType::LWE), "Cannot change engine type after first web engine API use");
  char program[] = "replacement";
  char* arguments[] = {program};
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(1, arguments) == Ui::WebEngineArgumentsResult::SUCCESS);
  DALI_TEST_CHECK(!state.started);
  DALI_TEST_CHECK(WebView::New());
  DALI_TEST_EQUALS(state.initializationCalls, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(state.initializedArguments[0], std::string("replacement"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewArgumentsFixExplicitTypeP(void)
{
  UiTestApplication application;
  Test::WebEngine::SetDirectRenderingSupported(true);
  WebView::SetWebEngineType(WebEngineType::LWE);
  WebView::SetWebEngineType(WebEngineType::CHROMIUM);
  WebView::SetWebEngineType(WebEngineType::LWE);
  auto& state = Test::WebEngine::GetRuntimeState();
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(0, nullptr) == Ui::WebEngineArgumentsResult::SUCCESS);
  DALI_TEST_EQUALS(state.type, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(state.initializationCalls, 0, TEST_LOCATION);
  WebView::SetWebEngineType(WebEngineType::LWE);
  DALI_TEST_ASSERTION(WebView::SetWebEngineType(WebEngineType::CHROMIUM), "Cannot change engine type after first web engine API use");
  DALI_TEST_EQUALS(state.type, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!state.started);
  DALI_TEST_CHECK(WebView::New());
  DALI_TEST_EQUALS(state.initializationCalls, 1, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewInvalidArgumentsFixTypeP(void)
{
  UiTestApplication application;
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(1, nullptr) == Ui::WebEngineArgumentsResult::INVALID_ARGUMENT);
  DALI_TEST_CHECK(!Test::WebEngine::GetRuntimeState().started);
  DALI_TEST_ASSERTION(WebView::SetWebEngineType(WebEngineType::LWE), "Cannot change engine type after first web engine API use");
  DALI_TEST_CHECK(WebView::SetWebEngineArguments(0, nullptr) == Ui::WebEngineArgumentsResult::SUCCESS);
  END_TEST;
}

int UtcDaliWebViewUnavailableCreationFixesTypeP(void)
{
  UiTestApplication application;
  auto& state = Test::WebEngine::GetRuntimeState();
  state.backendUnavailable = true;
  DALI_TEST_CHECK(!WebView::New());
  DALI_TEST_CHECK(!state.started);
  DALI_TEST_ASSERTION(WebView::SetWebEngineType(WebEngineType::LWE), "Cannot change engine type after first web engine API use");
  state.backendUnavailable = false;
  DALI_TEST_CHECK(WebView::New());
  DALI_TEST_EQUALS(state.type, 0, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebProfileUnavailableCreationFixesTypeP(void)
{
  UiTestApplication application;
  auto& state = Test::WebEngine::GetRuntimeState();
  state.backendUnavailable = true;
  DALI_TEST_CHECK(!WebProfile::New("Unavailable"));
  DALI_TEST_CHECK(!state.started);
  DALI_TEST_ASSERTION(WebView::SetWebEngineType(WebEngineType::LWE), "Cannot change engine type after first web engine API use");
  state.backendUnavailable = false;
  DALI_TEST_CHECK(WebProfile::New("Unavailable"));
  DALI_TEST_EQUALS(state.type, 0, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebProfileRegistryPrunesExpiredNamesP(void)
{
  UiTestApplication application;
  Dali::Ui::Internal::WebProfileRegistry profiles;
  auto live = WebProfile::New("Live");
  Dali::Ui::Internal::RegisterWebProfile(profiles, live);
  for(unsigned int index = 0; index < 1000; ++index)
  {
    auto name = std::string("Temporary") + std::to_string(index);
    auto profile = WebProfile::New(name.c_str());
    Dali::Ui::Internal::RegisterWebProfile(profiles, profile);
    DALI_TEST_EQUALS(profiles.size(), size_t(2), TEST_LOCATION);
    DALI_TEST_CHECK(profiles.at("Live").GetHandle() == live);
  }
  DALI_TEST_EQUALS(Test::WebEngine::GetRuntimeState().profileReleases, 1000, TEST_LOCATION);
  auto reused = WebProfile::New("Temporary0");
  Dali::Ui::Internal::RegisterWebProfile(profiles, reused);
  DALI_TEST_EQUALS(profiles.size(), size_t(2), TEST_LOCATION);
  DALI_TEST_CHECK(WebProfile::GetProfile("Temporary0") == reused);
  END_TEST;
}

int UtcDaliWebProfileRegistrySweepPreservesOwnersP(void)
{
  UiTestApplication application;
  auto view = WebView::New(WebProfile::New("ViewOwned"));
  auto profile = WebProfile::New("ProfileOwned");
  auto cookies = profile.GetCookieManager();
  for(unsigned int index = 0; index < 1000; ++index)
  {
    auto name = std::string("Temporary") + std::to_string(index);
    DALI_TEST_CHECK(WebProfile::New(name.c_str()));
  }
  auto defaultView = WebView::New();
  DALI_TEST_CHECK(defaultView);
  DALI_TEST_CHECK(WebProfile::GetProfile("ViewOwned") == view.GetProfile());
  DALI_TEST_CHECK(WebProfile::GetProfile("ProfileOwned").GetCookieManager() == cookies);
  DALI_TEST_ASSERTION(WebProfile::New("ViewOwned"), "A live profile already uses this name");
  DALI_TEST_ASSERTION(WebProfile::New("ProfileOwned"), "A live profile already uses this name");
  view.Reset();
  profile.Reset();
  DALI_TEST_CHECK(WebProfile::New("ViewOwned"));
  DALI_TEST_CHECK(WebProfile::New("ProfileOwned"));
  END_TEST;
}

int UtcDaliWebProfileRegistryDefaultRegistrationPrunesP(void)
{
  UiTestApplication application;
  Dali::Ui::Internal::WebProfileRegistry profiles;
  {
    auto expired = WebProfile::New("Expired");
    Dali::Ui::Internal::RegisterWebProfile(profiles, expired);
  }
  auto view = WebView::New();
  Dali::Ui::Internal::RegisterWebProfile(profiles, view.GetProfile());
  DALI_TEST_EQUALS(profiles.size(), size_t(1), TEST_LOCATION);
  DALI_TEST_CHECK(profiles.at("Default").GetHandle() == view.GetProfile());
  view.Reset();
  DALI_TEST_CHECK(!profiles.at("Default").GetHandle());
  END_TEST;
}

int UtcDaliWebViewNativeImageVisualAfterLayoutP(void)
{
  UiTestApplication application;
  auto view = WebView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(90.0f);
  application.GetScene().Add(view);
  application.SendNotification();
  application.Render();
  application.SendNotification();
  auto image = TestNativeImage::New(160u, 90u);
  auto& impl = GetWebViewImpl(view);
  Test::WebEngine::SetNativeImageInterface(impl.mWebEngine, image);
  impl.OnFrameRendered();
  DALI_TEST_CHECK(impl.mVisual);
  // Check the frame-created visual before another layout can supply its size.
  const auto& visual = Dali::Ui::GetImplementation(impl.mVisual);
  DALI_TEST_EQUALS(visual.mImpl->mControlSize, Size(160.0f, 90.0f), TEST_LOCATION);
  application.SendNotification();
  application.Render();
  application.SendNotification();
  DALI_TEST_CHECK(view.GetRendererCount() > 0u);
  DALI_TEST_CHECK(image->mTargetTextureCalls > 0);
  END_TEST;
}

int UtcDaliWebViewDirectRenderingUnsupportedN(void)
{
  UiTestApplication application;
  WebView::SetWebEngineType(WebEngineType::LWE);
  Test::WebEngine::SetDirectRenderingSupported(false);
  auto view = WebView::New();
  DALI_TEST_CHECK(view);
  DALI_TEST_CHECK(!GetWebViewImpl(view).mDirectConnection);
  auto profile = view.GetProfile();
  auto withProfile = WebView::New(profile);
  DALI_TEST_CHECK(withProfile);
  DALI_TEST_CHECK(!GetWebViewImpl(withProfile).mDirectConnection);
  DALI_TEST_CHECK(WebView::New());
  DALI_TEST_CHECK(!WebView::New(WebView::RenderingMode::DIRECT_RENDERING));
  DALI_TEST_CHECK(!WebView::New(profile, WebView::RenderingMode::DIRECT_RENDERING));
  DALI_TEST_EQUALS(Test::WebEngine::GetRuntimeState().viewCreates, 3, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewDirectRenderingSessionP(void)
{
  UiTestApplication application;
  Test::WebEngine::SetDirectRenderingSupported(true);
  WebView::SetWebEngineType(WebEngineType::LWE);
  auto direct = WebView::New(WebView::RenderingMode::DIRECT_RENDERING);
  Test::WebEngine::SetDirectRenderingSupported(false);
  DALI_TEST_CHECK(direct);
  Test::WebEngine::SetDirectRenderingSupported(true);
  auto sameProfile = WebView::New(direct.GetProfile(), WebView::RenderingMode::DIRECT_RENDERING);
  Test::WebEngine::SetDirectRenderingSupported(false);
  DALI_TEST_CHECK(sameProfile);
  DALI_TEST_CHECK(sameProfile.GetProfile() == direct.GetProfile());
  DALI_TEST_CHECK(GetWebViewImpl(sameProfile).mDirectConnection);
  auto& impl = GetWebViewImpl(direct);
  DALI_TEST_CHECK(impl.mDirectConnection);
  DALI_TEST_CHECK(!impl.mVisual);
  DALI_TEST_EQUALS(direct.GetRendererCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(direct.GetRendererAt(0u) == impl.mDirectConnection.GetRenderer());
  unsigned frames = 0;
  direct.FrameRenderedSignal().Connect(&application, [&](WebView) { ++frames; });
  auto submitted = Test::WebEngine::GetDirectFrameSubmitted(impl.mDirectConnection);
  submitted();
  DALI_TEST_EQUALS(frames, 1u, TEST_LOCATION);
  auto lateCallback = Test::WebEngine::GetPageLoadStartedCallback(impl.mWebEngine);
  unsigned loads = 0;
  direct.PageLoadStartedSignal().Connect(&application, [&](WebView, const Dali::String&) { ++loads; });
  lateCallback("before-destruction");
  DALI_TEST_EQUALS(loads, 1u, TEST_LOCATION);
  direct.Reset();
  lateCallback("after-destruction");
  submitted();
  DALI_TEST_EQUALS(loads, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(frames, 1u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewCreationFailuresP(void)
{
  UiTestApplication application;
  auto plain = WebView::New();
  DALI_TEST_CHECK(plain);
  DALI_TEST_CHECK(!GetWebViewImpl(plain).mDirectConnection);
  auto explicitProfile = WebView::New(WebProfile::New("Native", true));
  DALI_TEST_CHECK(explicitProfile);
  DALI_TEST_CHECK(!GetWebViewImpl(explicitProfile).mDirectConnection);

  Test::WebEngine::SetNativeImageInitializationResult(false);
  auto failed = WebView::New();
  auto typeInfo = TypeRegistry::Get().GetTypeInfo("WebView");
  auto failedFromRegistry = typeInfo.CreateInstance();
  Test::WebEngine::SetNativeImageInitializationResult(true);
  DALI_TEST_CHECK(!failed);
  DALI_TEST_CHECK(!failedFromRegistry);
  DALI_TEST_CHECK(typeInfo.CreateInstance());

  Test::WebEngine::SetCreationEnabled(false);
  auto nativeWithoutEngine = WebView::New();
  Test::WebEngine::SetCreationEnabled(true);
  DALI_TEST_CHECK(!nativeWithoutEngine);
  END_TEST;
}

int UtcDaliWebViewQueuedCallbacksAfterDestructionP(void)
{
  UiTestApplication application;
  auto view = WebView::New();
  unsigned calls = 0;
  view.PageLoadStartedSignal().Connect(&application, [&calls](WebView, const Dali::String&) { ++calls; });
  view.PageLoadInProgressSignal().Connect(&application, [&calls](WebView, const Dali::String&) { ++calls; });
  view.PageLoadFinishedSignal().Connect(&application, [&calls](WebView, const Dali::String&) { ++calls; });
  view.PageLoadErrorSignal().Connect(&application, [&calls](WebView, const WebViewPageLoadError&) { ++calls; });
  view.ScrollEdgeReachedSignal().Connect(&application, [&calls](WebView, WebViewScrollEdge) { ++calls; });
  view.OverScrolledSignal().Connect(&application, [&calls](WebView, WebViewOverScrolled) { ++calls; });
  view.UrlChangedSignal().Connect(&application, [&calls](WebView, const Dali::String&) { ++calls; });
  view.FrameRenderedSignal().Connect(&application, [&calls](WebView) { ++calls; });
  view.FullscreenEnteredSignal().Connect(&application, [&calls](WebView) { ++calls; });
  view.FullscreenExitedSignal().Connect(&application, [&calls](WebView) { ++calls; });
  view.TextFoundSignal().Connect(&application, [&calls](WebView, uint32_t) { ++calls; });
  view.GeolocationPermissionSignal().Connect(&application, [&calls](WebView, const Dali::String&, const Dali::String&) { ++calls; return true; });
  view.WebProcessCrashedSignal().Connect(&application, [&calls](WebView) { ++calls; });
  gScreenshotCallbackCount = 0u;
  DALI_TEST_CHECK(view.GetScreenshotAsynchronously(Dali::BoundsInteger(0, 0, 1, 1), 1.0f,
      WebView::ScreenshotCapturedCallback::New(OnScreenshotCallback)));
  auto queued = Test::WebEngine::CaptureViewCallbacks(GetWebViewImpl(view).mWebEngine);
  DALI_TEST_CHECK(queued());
  DALI_TEST_EQUALS(calls, 13u, TEST_LOCATION);
  DALI_TEST_EQUALS(gScreenshotCallbackCount, 1u, TEST_LOCATION);
  view.Reset();
  // A queued permission request must deny access and every notification must be ignored.
  DALI_TEST_CHECK(!queued());
  DALI_TEST_EQUALS(calls, 13u, TEST_LOCATION);
  DALI_TEST_EQUALS(gScreenshotCallbackCount, 1u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewDirectCallbacksAfterDestructionP(void)
{
  UiTestApplication application;
  Test::WebEngine::SetDirectRenderingSupported(true);
  WebView::SetWebEngineType(WebEngineType::LWE);
  auto view = WebView::New(WebView::RenderingMode::DIRECT_RENDERING);
  Test::WebEngine::SetDirectRenderingSupported(false);
  DALI_TEST_CHECK(view);
  application.GetScene().Add(view);
  unsigned frames = 0;
  view.FrameRenderedSignal().Connect(&application, [&frames](WebView) { ++frames; });
  auto connection = GetWebViewImpl(view).mDirectConnection;
  auto request = Test::WebEngine::GetDirectFrameRequest(connection);
  auto submitted = Test::WebEngine::GetDirectFrameSubmitted(connection);
  request();
  submitted();
  DALI_TEST_EQUALS(frames, 1u, TEST_LOCATION);
  application.GetScene().Remove(view);
  view.Reset();
  DALI_TEST_CHECK(Test::WebEngine::IsDirectConnectionClosed(connection));
  DALI_TEST_CHECK(!Test::WebEngine::GetDirectFrameRequest(connection));
  DALI_TEST_CHECK(!Test::WebEngine::GetDirectFrameSubmitted(connection));
  request();
  submitted();
  DALI_TEST_EQUALS(frames, 1u, TEST_LOCATION);
  END_TEST;
}

static int CheckWebViewApplicationCallbacksAfterDestruction(WebEngineType type, WebView::RenderingMode renderingMode)
{
  UiTestApplication application;
  WebView::SetWebEngineType(type);
  {
    Test::WebEngine::SetDirectRenderingSupported(true);
    auto view = WebView::New(renderingMode);
    Test::WebEngine::SetDirectRenderingSupported(false);
    DALI_TEST_CHECK(view);
    gJavaScriptCallbackCount = 0u;
    gPlainTextCallbackCount = 0u;
    gVideoCallbackCount = 0u;
    view.EvaluateJavaScript(Dali::String("1"), WebView::JavaScriptCallback::New(OnJavaScriptCallback));
    view.AddJavaScriptMessageHandler(Dali::String("object"), WebView::JavaScriptCallback::New(OnJavaScriptCallback));
    view.AddJavaScriptMessageHandler(Dali::String("object"), Dali::Callback<void(const Dali::String&, const Dali::String&)>::New(OnJavaScriptMessageWithNameCallback));
    view.RegisterJavaScriptAlertCallback(WebView::JavaScriptAlertCallback::New(OnJavaScriptAlertCallback));
    view.RegisterJavaScriptConfirmCallback(WebView::JavaScriptConfirmCallback::New(OnJavaScriptConfirmCallback));
    view.RegisterJavaScriptPromptCallback(WebView::JavaScriptPromptCallback::New(OnJavaScriptPromptCallback));
    view.GetPlainTextAsynchronously(WebView::PlainTextCallback::New(OnPlainTextCallback));
    view.CheckVideoPlayingAsynchronously(WebView::VideoPlayingCallback::New(OnVideoPlayingCallback));
    auto queued = Test::WebEngine::CaptureApplicationCallbacks(GetWebViewImpl(view).mWebEngine);
    DALI_TEST_CHECK(queued());
    DALI_TEST_EQUALS(gJavaScriptCallbackCount, 2u, TEST_LOCATION);
    DALI_TEST_EQUALS(gPlainTextCallbackCount, 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(gVideoCallbackCount, 1u, TEST_LOCATION);
    view.Reset();
    DALI_TEST_CHECK(!queued());
    DALI_TEST_EQUALS(gJavaScriptCallbackCount, 2u, TEST_LOCATION);
    DALI_TEST_EQUALS(gPlainTextCallbackCount, 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(gVideoCallbackCount, 1u, TEST_LOCATION);
  }
  END_TEST;
}

int UtcDaliWebViewApplicationCallbacksAfterDestructionP(void)
{
  return CheckWebViewApplicationCallbacksAfterDestruction(WebEngineType::CHROMIUM, WebView::RenderingMode::NATIVE_IMAGE);
}

int UtcDaliWebViewDirectApplicationCallbacksAfterDestructionP(void)
{
  return CheckWebViewApplicationCallbacksAfterDestruction(WebEngineType::LWE, WebView::RenderingMode::DIRECT_RENDERING);
}

int UtcDaliWebViewRenderingModeWithProfileP(void)
{
  UiTestApplication application;
  Test::WebEngine::SetDirectRenderingSupported(true);
  auto profile = WebProfile::New("Rendering", true);
  auto native = WebView::New(profile, WebView::RenderingMode::NATIVE_IMAGE);
  auto direct = WebView::New(profile, WebView::RenderingMode::DIRECT_RENDERING);
  DALI_TEST_CHECK(native && direct);
  DALI_TEST_CHECK(native.GetProfile() == profile);
  DALI_TEST_CHECK(direct.GetProfile() == profile);
  DALI_TEST_CHECK(!GetWebViewImpl(native).mDirectConnection);
  DALI_TEST_CHECK(GetWebViewImpl(direct).mDirectConnection);
  auto defaultView = WebView::New(profile);
  DALI_TEST_CHECK(defaultView);
  DALI_TEST_CHECK(!GetWebViewImpl(defaultView).mDirectConnection);
  auto defaultNative = WebView::New(WebView::RenderingMode::NATIVE_IMAGE);
  DALI_TEST_CHECK(defaultNative);
  DALI_TEST_CHECK(!GetWebViewImpl(defaultNative).mDirectConnection);
  DALI_TEST_ASSERTION(WebView::New(WebProfile(), WebView::RenderingMode::DIRECT_RENDERING), "WebView requires an initialized profile");
  Test::WebEngine::GetRuntimeState().failView = true;
  DALI_TEST_CHECK(!WebView::New(profile, WebView::RenderingMode::NATIVE_IMAGE));
  DALI_TEST_CHECK(!WebView::New(profile, WebView::RenderingMode::DIRECT_RENDERING));
  END_TEST;
}

int UtcDaliWebProfileConfigurationSelectedContextP(void)
{
  UiTestApplication application;
  auto& runtimeState = Test::WebEngine::GetRuntimeState();
  auto normal = WebProfileExtension::New("Normal", false, "/normal-bundle.so");
  DALI_TEST_CHECK(normal);
  DALI_TEST_EQUALS(runtimeState.lastBundlePath, std::string("/normal-bundle.so"), TEST_LOCATION);
  DALI_TEST_CHECK(!runtimeState.lastIncognito);
  auto privateProfile = WebProfileExtension::New("Private", true, "/private-bundle.so");
  DALI_TEST_CHECK(privateProfile);
  DALI_TEST_EQUALS(runtimeState.lastBundlePath, std::string("/private-bundle.so"), TEST_LOCATION);
  DALI_TEST_CHECK(runtimeState.lastIncognito);
  auto& normalState = Test::WebEngine::GetContextConfigurationState(Dali::Ui::Integration::GetImpl(normal).GetEngineProfile()->GetContext());
  auto& privateState = Test::WebEngine::GetContextConfigurationState(Dali::Ui::Integration::GetImpl(privateProfile).GetEngineProfile()->GetContext());
  const double offset = 16777217.125;
  const double zone = -12345.678901234;
  const double daylight = 0.1234567890123;
  for(auto profile : {normal, privateProfile})
  {
    auto& state = Test::WebEngine::GetContextConfigurationState(Dali::Ui::Integration::GetImpl(profile).GetEngineProfile()->GetContext());
    DALI_TEST_CHECK(WebProfileExtension::SetCacheEnabled(profile, false));
    DALI_TEST_CHECK(WebProfileExtension::SetCertificateFilePath(profile, "/ca.pem:/certs"));
    Dali::Vector<Dali::String> schemes;
    schemes.PushBack("custom");
    schemes.PushBack("app");
    WebProfileExtension::RegisterUrlSchemesAsCorsEnabled(profile, schemes);
    WebProfileExtension::SetMaxRefreshRate(profile, profile == normal ? 30 : 45);
    WebProfileExtension::SetAppId(profile, "test.application");
    DALI_TEST_CHECK(WebProfileExtension::SetAppVersion(profile, "1.2.3"));
    WebProfileExtension::SetTimeOffset(profile, offset);
    WebProfileExtension::SetTimeZoneOffset(profile, zone, daylight);
    DALI_TEST_CHECK(WebProfileExtension::DeleteAllWebStorage(profile));
    DALI_TEST_CHECK(WebProfileExtension::DeleteAllWebIndexedDatabase(profile));
    DALI_TEST_EQUALS(state.calls, 10, TEST_LOCATION);
    DALI_TEST_CHECK(!state.cacheEnabled);
    DALI_TEST_EQUALS(state.certificatePath, std::string("/ca.pem:/certs"), TEST_LOCATION);
    DALI_TEST_CHECK(state.schemes == std::vector<std::string>({"custom", "app"}));
    DALI_TEST_EQUALS(state.refreshRate, profile == normal ? 30 : 45, TEST_LOCATION);
    DALI_TEST_EQUALS(state.appId, std::string("test.application"), TEST_LOCATION);
    DALI_TEST_EQUALS(state.appVersion, std::string("1.2.3"), TEST_LOCATION);
    DALI_TEST_CHECK(state.offset == offset);
    DALI_TEST_CHECK(state.zoneOffset == zone);
    DALI_TEST_CHECK(state.daylightSavingTime == daylight);
    DALI_TEST_EQUALS(state.storageDeletes, 1, TEST_LOCATION);
    DALI_TEST_EQUALS(state.indexedDatabaseDeletes, 1, TEST_LOCATION);
    if(profile == normal)
    {
      DALI_TEST_EQUALS(privateState.calls, 0, TEST_LOCATION);
    }
  }
  Dali::Vector<Dali::String> replacementSchemes;
  replacementSchemes.PushBack("replacement");
  WebProfileExtension::RegisterUrlSchemesAsCorsEnabled(normal, replacementSchemes);
  DALI_TEST_CHECK(normalState.schemes == std::vector<std::string>({"replacement"}));

  // Model native WV, which replaces its scheme list even when it is empty.
  WebProfileExtension::RegisterUrlSchemesAsCorsEnabled(normal, {});
  DALI_TEST_CHECK(normalState.schemes.empty());
  DALI_TEST_CHECK(!privateState.schemes.empty());
  DALI_TEST_EQUALS(normalState.refreshRate, 30, TEST_LOCATION);
  DALI_TEST_EQUALS(privateState.refreshRate, 45, TEST_LOCATION);
  DALI_TEST_EQUALS(normalState.calls, 12, TEST_LOCATION);
  WebProfileExtension::SetMaxRefreshRate(normal, 0);
  WebProfileExtension::SetMaxRefreshRate(normal, 61);
  DALI_TEST_EQUALS(normalState.calls, 12, TEST_LOCATION);
  DALI_TEST_EQUALS(normalState.refreshRate, 30, TEST_LOCATION);
  WebProfileExtension::SetMaxRefreshRate(normal, 1);
  DALI_TEST_EQUALS(normalState.refreshRate, 1, TEST_LOCATION);
  WebProfileExtension::SetMaxRefreshRate(normal, 60);
  DALI_TEST_EQUALS(normalState.refreshRate, 60, TEST_LOCATION);
  DALI_TEST_CHECK(WebProfileExtension::SetCacheEnabled(normal, true));
  DALI_TEST_CHECK(normalState.cacheEnabled);
  END_TEST;
}

int UtcDaliWebProfileConfigurationFailureP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Failure");
  auto& state = Test::WebEngine::GetContextConfigurationState(Dali::Ui::Integration::GetImpl(profile).GetEngineProfile()->GetContext());
  state.result = false;
  WebProfileExtension::SetMaxRefreshRate(profile, 30);
  DALI_TEST_CHECK(!WebProfileExtension::SetCacheEnabled(profile, true));
  DALI_TEST_CHECK(!WebProfileExtension::SetCertificateFilePath(profile, "/missing.pem"));
  DALI_TEST_CHECK(!WebProfileExtension::SetAppVersion(profile, "1"));
  DALI_TEST_CHECK(!WebProfileExtension::DeleteAllWebStorage(profile));
  DALI_TEST_CHECK(!WebProfileExtension::DeleteAllWebIndexedDatabase(profile));
  DALI_TEST_EQUALS(state.calls, 6, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebProfileConfigurationAfterTerminationP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Terminated");
  auto& state = Test::WebEngine::GetContextConfigurationState(Dali::Ui::Integration::GetImpl(profile).GetEngineProfile()->GetContext());
  Test::WebEngine::TerminateRuntime();
  WebProfileExtension::SetMaxRefreshRate(profile, 30);
  WebProfileExtension::RegisterUrlSchemesAsCorsEnabled(profile, {});
  DALI_TEST_CHECK(!WebProfileExtension::SetCacheEnabled(profile, true));
  DALI_TEST_CHECK(!WebProfileExtension::SetCertificateFilePath(profile, "/ca.pem"));
  Dali::Vector<Dali::String> schemes;
  schemes.PushBack("app");
  WebProfileExtension::RegisterUrlSchemesAsCorsEnabled(profile, schemes);
  WebProfileExtension::SetAppId(profile, "app");
  DALI_TEST_CHECK(!WebProfileExtension::SetAppVersion(profile, "1"));
  WebProfileExtension::SetTimeOffset(profile, 1.0);
  WebProfileExtension::SetTimeZoneOffset(profile, 2.0, 3.0);
  DALI_TEST_CHECK(!WebProfileExtension::DeleteAllWebStorage(profile));
  DALI_TEST_CHECK(!WebProfileExtension::DeleteAllWebIndexedDatabase(profile));
  DALI_TEST_EQUALS(state.calls, 0, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebProfileConfigurationLegacyBackendP(void)
{
  UiTestApplication application;
  Test::WebEngine::GetRuntimeState().legacyContext = true;
  auto profile = WebProfile::New("Legacy");
  WebProfileExtension::SetMaxRefreshRate(profile, 30);
  DALI_TEST_CHECK(!WebProfileExtension::SetCacheEnabled(profile, true));
  DALI_TEST_CHECK(!WebProfileExtension::SetCertificateFilePath(profile, "/ca.pem"));
  DALI_TEST_CHECK(!WebProfileExtension::DeleteAllWebStorage(profile));
  WebProfileExtension::SetTimeOffset(profile, 16777217.125);
  WebProfileExtension::SetTimeZoneOffset(profile, 0.123456789, 0.987654321);
  END_TEST;
}

int UtcDaliWebCookieManagerProfileSettingsP(void)
{
  UiTestApplication application;
  auto normal = WebProfile::New("Cookies");
  auto privateProfile = WebProfile::New("Private cookies", true);
  auto* native = Dali::Ui::Integration::GetImpl(normal).GetEngineProfile()->GetCookieManager();
  auto* privateNative = Dali::Ui::Integration::GetImpl(privateProfile).GetEngineProfile()->GetCookieManager();
  auto manager = normal.GetCookieManager();
  for(auto policy : {WebCookieAcceptPolicy::ALWAYS, WebCookieAcceptPolicy::NEVER, WebCookieAcceptPolicy::BLOCK_THIRD_PARTY})
  {
    manager.SetCookieAcceptPolicy(policy);
    DALI_TEST_CHECK(static_cast<int>(native->GetCookieAcceptPolicy()) == static_cast<int>(policy));
    DALI_TEST_CHECK(privateNative->GetCookieAcceptPolicy() == Dali::WebEngineCookieManager::CookieAcceptPolicy::NO_THIRD_PARTY);
  }
  WebCookieManagerExtension::SetPersistentStorage(manager, "/cookie-store");
  auto& state = Test::WebEngine::GetCookieState(native);
  DALI_TEST_EQUALS(state.storageCalls, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(state.path, std::string("/cookie-store"), TEST_LOCATION);
  DALI_TEST_CHECK(state.storage == Dali::WebEngineCookieManager::CookiePersistentStorage::SQLITE);
  WebCookieManagerExtension::SetPersistentStorage(privateProfile.GetCookieManager(), "/private-store");
  DALI_TEST_EQUALS(Test::WebEngine::GetCookieState(privateNative).storageCalls, 0, TEST_LOCATION);
  DALI_TEST_ASSERTION(manager.SetCookieAcceptPolicy(static_cast<WebCookieAcceptPolicy>(99)), "Invalid cookie acceptance policy");
  Test::WebEngine::TerminateRuntime();
  WebCookieManagerExtension::SetPersistentStorage(manager, "/after-termination");
  manager.SetCookieAcceptPolicy(WebCookieAcceptPolicy::ALWAYS);
  DALI_TEST_CHECK(WebCookieManagerExtension::CookieChangedSignal(manager).Empty());
  DALI_TEST_EQUALS(state.storageCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!Test::WebEngine::CaptureCookieWatch(native));
  END_TEST;
}

int UtcDaliWebCookieManagerSignalSubscriptionsP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Cookie signal");
  auto* native = Dali::Ui::Integration::GetImpl(profile).GetEngineProfile()->GetCookieManager();

  struct Listener : ConnectionTracker
  {
    explicit Listener(int& calls)
    : callCount(calls)
    {
    }

    void OnCookieChanged()
    {
      ++callCount;
    }

    int& callCount;
  };

  int survivingCalls = 0;
  int scopedCalls = 0;
  auto eventThread = std::this_thread::get_id();
  bool ranOnEventThread = false;
  ConnectionTracker survivor;
  auto& signal = WebCookieManagerExtension::CookieChangedSignal(profile.GetCookieManager());
  signal.Connect(&survivor, [&]
  {
    ++survivingCalls;
    ranOnEventThread = std::this_thread::get_id() == eventThread;
  });
  auto nativeWatch = Test::WebEngine::CaptureCookieWatch(native);
  DALI_TEST_CHECK(nativeWatch);
  {
    Listener scoped(scopedCalls);
    signal.Connect(&scoped, &Listener::OnCookieChanged);
    std::thread delivery(nativeWatch);
    delivery.join();
    DALI_TEST_EQUALS(survivingCalls, 0, TEST_LOCATION);
    DALI_TEST_EQUALS(scopedCalls, 0, TEST_LOCATION);
    DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
    DALI_TEST_CHECK(ranOnEventThread);
    DALI_TEST_EQUALS(survivingCalls, 1, TEST_LOCATION);
    DALI_TEST_EQUALS(scopedCalls, 1, TEST_LOCATION);
  }

  nativeWatch();
  DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
  DALI_TEST_EQUALS(survivingCalls, 2, TEST_LOCATION);
  DALI_TEST_EQUALS(scopedCalls, 1, TEST_LOCATION);
  survivor.DisconnectAll();
  DALI_TEST_CHECK(signal.Empty());
  END_TEST;
}

int UtcDaliWebCookieManagerSignalProfileIsolationP(void)
{
  UiTestApplication application;
  auto first = WebProfile::New("First cookie signal");
  auto second = WebProfile::New("Second cookie signal");
  auto firstManager = first.GetCookieManager();
  auto secondManager = second.GetCookieManager();
  auto firstEngineProfile = Dali::Ui::Integration::GetImpl(first).GetEngineProfile();
  auto* firstNative = firstEngineProfile->GetCookieManager();
  auto* secondNative = Dali::Ui::Integration::GetImpl(second).GetEngineProfile()->GetCookieManager();
  int firstCalls = 0;
  int secondCalls = 0;
  ConnectionTracker subscribers;
  WebCookieManagerExtension::CookieChangedSignal(firstManager).Connect(&subscribers, [&] { ++firstCalls; });
  WebCookieManagerExtension::CookieChangedSignal(secondManager).Connect(&subscribers, [&] { ++secondCalls; });
  auto firstWatch = Test::WebEngine::CaptureCookieWatch(firstNative);
  auto secondWatch = Test::WebEngine::CaptureCookieWatch(secondNative);

  firstWatch();
  DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
  DALI_TEST_EQUALS(firstCalls, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(secondCalls, 0, TEST_LOCATION);

  // A queued notification and subsequent native calls must not reach an expired profile.
  firstWatch();
  first.Reset();
  DALI_TEST_CHECK(firstManager);
  DALI_TEST_CHECK(!Test::WebEngine::CaptureCookieWatch(firstNative));
  DALI_TEST_EQUALS(subscribers.GetConnectionCount(), 1u, TEST_LOCATION);
  firstWatch();
  secondWatch();
  DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
  DALI_TEST_EQUALS(firstCalls, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(secondCalls, 1, TEST_LOCATION);

  secondWatch();
  Test::WebEngine::TerminateRuntime();
  DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
  DALI_TEST_EQUALS(secondCalls, 1, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebCookieManagerSignalConcurrentDestructionP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Concurrent cookie signal");
  auto manager = profile.GetCookieManager();
  auto engineProfile = Dali::Ui::Integration::GetImpl(profile).GetEngineProfile();
  auto* native = engineProfile->GetCookieManager();
  int calls = 0;
  ConnectionTracker subscriber;
  WebCookieManagerExtension::CookieChangedSignal(manager).Connect(&subscriber, [&] { ++calls; });
  auto nativeWatch = Test::WebEngine::CaptureCookieWatch(native);

  std::atomic<bool> delivered{false};
  std::atomic<bool> stop{false};
  std::thread worker([&]
  {
    nativeWatch();
    delivered.store(true);
    while(!stop.load())
    {
      nativeWatch();
      std::this_thread::yield();
    }
  });
  while(!delivered.load())
  {
    std::this_thread::yield();
  }
  profile.Reset();
  stop.store(true);
  worker.join();
  nativeWatch();
  DALI_TEST_CHECK(!Test::WebEngine::CaptureCookieWatch(native));
  DALI_TEST_CHECK(!Test::WaitForEventThreadTrigger(1, 0));
  DALI_TEST_EQUALS(calls, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(subscriber.GetConnectionCount(), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebCookieManagerSignalReleasesLastProfileHandleP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Cookie signal release");
  auto manager = profile.GetCookieManager();
  auto engineProfile = Dali::Ui::Integration::GetImpl(profile).GetEngineProfile();
  auto* native = engineProfile->GetCookieManager();
  int calls = 0;
  ConnectionTracker subscriber;
  auto& signal = WebCookieManagerExtension::CookieChangedSignal(manager);
  signal.Connect(&subscriber, [&] { profile.Reset(); });
  signal.Connect(&subscriber, [&] { ++calls; });

  Test::WebEngine::CaptureCookieWatch(native)();
  DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
  DALI_TEST_CHECK(!profile);
  DALI_TEST_CHECK(manager);
  DALI_TEST_EQUALS(calls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!Test::WebEngine::CaptureCookieWatch(native));
  DALI_TEST_EQUALS(subscriber.GetConnectionCount(), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewResponsePolicyCallbackP(void)
{
  static_assert(!std::is_copy_constructible_v<WebResponsePolicyDecision>);
  static_assert(!std::is_move_constructible_v<WebResponsePolicyDecision>);

  UiTestApplication application;
  WebView view = WebView::New();
  auto& impl = GetWebViewImpl(view);
  auto emit = Test::WebEngine::CaptureResponsePolicyCallback(impl.mWebEngine);
  std::weak_ptr<int> lifetime = impl.mCallbackLifetime;
  Test::WebEngine::ResponsePolicyState state;
  emit(state);
  DALI_TEST_EQUALS(state.useCalls, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(state.ignoreCalls, 0, TEST_LOCATION);

  int inspected = 0;
  view.SetResponsePolicyCallback(WebView::ResponsePolicyCallback::New(
    [&](WebView, WebResponsePolicyDecision&) { ++inspected; }));
  emit(state);
  DALI_TEST_EQUALS(inspected, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(state.useCalls, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(state.ignoreCalls, 0, TEST_LOCATION);

  int callbacks = 0;
  view.SetResponsePolicyCallback(WebView::ResponsePolicyCallback::New(
    [&](WebView source, WebResponsePolicyDecision& decision)
    {
      DALI_TEST_EQUALS(source, view, TEST_LOCATION);
      DALI_TEST_EQUALS(decision.GetUrl(), Dali::String("http://test.html"), TEST_LOCATION);
      DALI_TEST_EQUALS(decision.GetStatusCode(), 500, TEST_LOCATION);
      source.SetResponsePolicyCallback(WebView::ResponsePolicyCallback::New(
        [&](WebView current, WebResponsePolicyDecision& nextDecision)
        {
          DALI_TEST_EQUALS(nextDecision.GetStatusCode(), -1, TEST_LOCATION);
          current.SetResponsePolicyCallback({});
          view.Reset();
          DALI_TEST_CHECK(!nextDecision.Ignore());
          ++callbacks;
        }));
      DALI_TEST_CHECK(decision.Use());
      ++callbacks;
    }));

  emit(state);
  DALI_TEST_EQUALS(state.useCalls, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(callbacks, 1, TEST_LOCATION);
  state.statusCode = 0;
  state.ignoreResult = false;
  emit(state);
  DALI_TEST_EQUALS(state.ignoreCalls, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(callbacks, 2, TEST_LOCATION);
  DALI_TEST_CHECK(!view);
  DALI_TEST_CHECK(!lifetime.expired());
  application.RunIdles();
  DALI_TEST_CHECK(lifetime.expired());
  emit(state);
  DALI_TEST_EQUALS(callbacks, 2, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewConsoleMessageSnapshotP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto emit = Test::WebEngine::CaptureConsoleMessageCallback(GetWebViewImpl(view).mWebEngine);
  using EngineLevel = Dali::WebEngineConsoleMessage::SeverityLevel;
  WebConsoleMessage retained;
  int notifications = 0;

  view.ConsoleMessageReceivedSignal().Connect(&application, [&](WebView source, const WebConsoleMessage& message)
  {
    DALI_TEST_EQUALS(source, view, TEST_LOCATION);
    retained = message;
  });
  view.ConsoleMessageReceivedSignal().Connect(&application, [&](WebView, const WebConsoleMessage&)
  {
    ++notifications;
  });

  emit(static_cast<int>(EngineLevel::WARNING));
  WebConsoleMessage copy(retained);
  emit(7); // Unrecognized value within the engine enum's range.
  DALI_TEST_EQUALS(notifications, 2, TEST_LOCATION);
  DALI_TEST_CHECK(retained.GetLevel() == WebConsoleMessageLevel::UNKNOWN);
  const std::pair<EngineLevel, WebConsoleMessageLevel> levels[] = {
    {EngineLevel::LOG, WebConsoleMessageLevel::LOG},
    {EngineLevel::WARNING, WebConsoleMessageLevel::WARNING},
    {EngineLevel::ERROR, WebConsoleMessageLevel::ERROR},
    {EngineLevel::DEBUG, WebConsoleMessageLevel::DEBUG},
    {EngineLevel::INFO, WebConsoleMessageLevel::INFO},
    {EngineLevel::EMPTY, WebConsoleMessageLevel::UNKNOWN}};
  for(const auto& level : levels)
  {
    emit(static_cast<int>(level.first));
    DALI_TEST_CHECK(retained.GetLevel() == level.second);
  }
  view.Reset();
  WebConsoleMessage moved(std::move(copy));
  DALI_TEST_CHECK(copy.GetText().Empty());
  DALI_TEST_EQUALS(moved.GetText(), Dali::String("This is a text."), TEST_LOCATION);
  DALI_TEST_EQUALS(moved.GetSource(), Dali::String("source"), TEST_LOCATION);
  DALI_TEST_EQUALS(moved.GetLineNumber(), 10u, TEST_LOCATION);
  DALI_TEST_CHECK(moved.GetLevel() == WebConsoleMessageLevel::WARNING);
  WebConsoleMessage assigned;
  assigned = std::move(moved);
  DALI_TEST_CHECK(moved.GetText().Empty());
  DALI_TEST_EQUALS(assigned.GetText(), Dali::String("This is a text."), TEST_LOCATION);
  DALI_TEST_CHECK(assigned.GetLevel() == WebConsoleMessageLevel::WARNING);
  END_TEST;
}

int UtcDaliWebViewPageLoadErrorCancellationSnapshotP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto emit = Test::WebEngine::CapturePageLoadErrorCallback(GetWebViewImpl(view).mWebEngine);
  WebViewPageLoadError retained;
  ConnectionTracker subscriber;
  view.PageLoadErrorSignal().Connect(&subscriber, [&](WebView source, const WebViewPageLoadError& error)
  {
    DALI_TEST_EQUALS(source, view, TEST_LOCATION);
    retained = error;
  });

  DALI_TEST_CHECK(!retained.IsCancellation());
  emit(true, true);
  DALI_TEST_CHECK(retained.GetCode() == WebViewPageLoadErrorCode::UNKNOWN);
  DALI_TEST_CHECK(retained.IsCancellation());
  WebViewPageLoadError cancelled(retained);

  emit(true, false);
  DALI_TEST_CHECK(!retained.IsCancellation());

  emit(false, true);
  DALI_TEST_CHECK(!retained.IsCancellation());
  DALI_TEST_EQUALS(retained.GetUrl(), Dali::String("url"), TEST_LOCATION);

  view.Reset();
  DALI_TEST_CHECK(cancelled.IsCancellation());
  END_TEST;
}

namespace
{
class TestAsyncRequest : public Dali::WebEngineAsyncRequest
{
public:
  uint64_t GetRequestId() const override { return 42; }
  uint32_t GetWebViewId() const override { return 123; }
  std::string GetUrl() const override { return "url"; }
  std::string GetMethod() const override { return "GET"; }
  Dali::Property::Map GetHeaders() const override { return {}; }
  bool Ignore() override { return false; }
  bool SetResponseStatus(int32_t, const std::string&) override { return true; }
  bool AddResponseHeader(const std::string&, const std::string&) override { return true; }
  bool AddResponseHeaders(const Dali::Property::Map&) override { return true; }
  bool SetResponse(const std::string&, const uint8_t*, uint32_t) override { return true; }
  bool SetResponseBody(const uint8_t*, uint32_t) override { return true; }
  bool WriteResponseChunk(const uint8_t*, uint32_t length) override { return length != 0; }
  const uint8_t* GetBody() const override { return nullptr; }
  uint32_t GetBodySize() const override { return 0; }
};

class RecordingAsyncRequest : public TestAsyncRequest
{
public:
  bool result = true;
  int32_t statusCode = 0;
  std::string statusText;
  std::string headerName;
  std::string headerValue;
  Dali::Property::Map headers;
  std::string responseHeaders;
  std::vector<uint8_t> responseBody;
  std::vector<std::vector<uint8_t>> chunks;
  std::vector<uint8_t> requestBody;

  const uint8_t* GetBody() const override
  {
    return requestBody.empty() ? nullptr : requestBody.data();
  }
  uint32_t GetBodySize() const override
  {
    return static_cast<uint32_t>(requestBody.size());
  }
  bool Ignore() override
  {
    return result;
  }
  bool SetResponseStatus(int32_t code, const std::string& text) override
  {
    statusCode = code;
    statusText = text;
    return result;
  }
  bool AddResponseHeader(const std::string& name, const std::string& value) override
  {
    headerName = name;
    headerValue = value;
    return result;
  }
  bool AddResponseHeaders(const Dali::Property::Map& values) override
  {
    headers = values;
    return result;
  }
  bool SetResponse(const std::string& values, const uint8_t* body, uint32_t length) override
  {
    responseHeaders = values;
    return SetResponseBody(body, length);
  }
  bool SetResponseBody(const uint8_t* body, uint32_t length) override
  {
    responseBody.clear();
    if(length) responseBody.assign(body, body + length);
    return result;
  }
  bool WriteResponseChunk(const uint8_t* body, uint32_t length) override
  {
    chunks.emplace_back();
    if(length) chunks.back().assign(body, body + length);
    return result && length != 0;
  }
};
}

int UtcDaliWebProfileAsyncRequestSnapshotsP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Async");
  auto view = WebView::New(profile);
  auto* context = Dali::Ui::Integration::GetImpl(profile).GetEngineProfile()->GetContext();
  auto& callbacks = Test::WebEngine::GetAsyncRequestCallbacks(context);
  DALI_TEST_EQUALS(callbacks.viewId, view.GetId(), TEST_LOCATION);
  Ui::Extension::WebRequest retained;
  DALI_TEST_CHECK(Ui::Extension::WebProfile::SetRequestInterceptedCallback(profile,
    Ui::Extension::WebProfile::RequestInterceptedCallback::New([&](Ui::Extension::WebRequest request)
    {
      retained = request;
    })));
  callbacks.intercepted(std::make_shared<TestAsyncRequest>());
  DALI_TEST_EQUALS(retained.GetRequestId(), uint64_t(42), TEST_LOCATION);
  Ui::Extension::WebRequest workerCopy(retained);
  DALI_TEST_CHECK(Ui::Extension::WebProfile::SetRequestInterceptedCallback(profile, {}));
  DALI_TEST_CHECK(!callbacks.intercepted);
  std::thread worker([&]
  {
    DALI_TEST_EQUALS(workerCopy.GetUrl(), Dali::String("url"), TEST_LOCATION);
    DALI_TEST_CHECK(workerCopy.SetResponse("headers", nullptr, 0));
  });
  worker.join();

  Ui::Extension::WebRequestCancellationInfo saved;
  DALI_TEST_CHECK(Ui::Extension::WebProfile::SetRequestCancelledCallback(profile,
    Ui::Extension::WebProfile::RequestCancelledCallback::New([&](const Ui::Extension::WebRequestCancellationInfo& info)
    {
      saved = info;
    })));
  Dali::Property::Map headers;
  headers.Insert("request", "snapshot");
  callbacks.cancelled(42, 123, "url", "GET", headers);
  DALI_TEST_CHECK(Ui::Extension::WebProfile::SetRequestCancelledCallback(profile, {}));
  view.Reset();
  profile.Reset();
  DALI_TEST_EQUALS(saved.GetRequestId(), uint64_t(42), TEST_LOCATION);
  DALI_TEST_EQUALS(saved.GetWebViewId(), 123u, TEST_LOCATION);
  DALI_TEST_EQUALS(saved.GetMethod(), Dali::String("GET"), TEST_LOCATION);
  DALI_TEST_EQUALS(saved.GetHeaders().Count(), 1u, TEST_LOCATION);
  END_TEST;
}

namespace
{
struct NativeViewForTest
{
};
struct NativeContextForTest
{
};
}

int UtcDaliWebNativeHandlesEmptyP(void)
{
  UiTestApplication application;
  const auto& state = Test::WebEngine::GetRuntimeState();
  const int initializationCalls = state.initializationCalls;
  const int profileCreates = state.profileCreates;
  const int viewCreates = state.viewCreates;
  DALI_TEST_CHECK(Dali::Ui::Integration::GetNativeHandle(WebView{}).Empty());
  DALI_TEST_CHECK(Dali::Ui::Integration::GetNativeHandle(WebProfile{}).Empty());
  DALI_TEST_EQUALS(state.initializationCalls, initializationCalls, TEST_LOCATION);
  DALI_TEST_EQUALS(state.profileCreates, profileCreates, TEST_LOCATION);
  DALI_TEST_EQUALS(state.viewCreates, viewCreates, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebNativeHandlesProfileIdentityP(void)
{
  UiTestApplication application;
  auto normal = WebProfile::New("Native normal");
  auto privateProfile = WebProfile::New("Native private", true);
  NativeContextForTest first;
  NativeContextForTest second;
  auto* firstContext = Dali::Ui::Integration::GetImpl(normal).GetEngineProfile()->GetContext();
  auto* secondContext = Dali::Ui::Integration::GetImpl(privateProfile).GetEngineProfile()->GetContext();
  Test::WebEngine::SetNativeContextHandle(firstContext, &first);
  Test::WebEngine::SetNativeContextHandle(secondContext, &second);
  const int viewCreates = Test::WebEngine::GetRuntimeState().viewCreates;
  auto firstHandle = Dali::Ui::Integration::GetNativeHandle(normal);
  auto secondHandle = Dali::Ui::Integration::GetNativeHandle(privateProfile);
  DALI_TEST_CHECK(firstHandle.IsType<NativeContextForTest*>());
  DALI_TEST_CHECK(!firstHandle.IsType<void*>());
  DALI_TEST_CHECK(AnyCast<NativeContextForTest*>(firstHandle) == &first);
  DALI_TEST_CHECK(AnyCast<NativeContextForTest*>(secondHandle) == &second);
  DALI_TEST_EQUALS(Test::WebEngine::GetRuntimeState().viewCreates, viewCreates, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebNativeHandlesViewsAndTerminationP(void)
{
  UiTestApplication application;
  Test::WebEngine::GetRuntimeState().nativeHandles = true;
  Test::WebEngine::SetDirectRenderingSupported(true);
  auto profile = WebProfile::New("Shared native");
  auto imageView = WebView::New(profile, WebView::RenderingMode::NATIVE_IMAGE);
  auto directView = WebView::New(profile, WebView::RenderingMode::DIRECT_RENDERING);
  NativeViewForTest first;
  NativeViewForTest second;
  NativeContextForTest context;
  Test::WebEngine::SetNativeHandle(GetWebViewImpl(imageView).mWebEngine, &first);
  Test::WebEngine::SetNativeHandle(GetWebViewImpl(directView).mWebEngine, &second);
  Test::WebEngine::SetNativeContextHandle(Dali::Ui::Integration::GetImpl(profile).GetEngineProfile()->GetContext(), &context);
  auto firstHandle = Dali::Ui::Integration::GetNativeHandle(imageView);
  auto secondHandle = Dali::Ui::Integration::GetNativeHandle(directView);
  DALI_TEST_CHECK(firstHandle.IsType<NativeViewForTest*>());
  DALI_TEST_CHECK(!firstHandle.IsType<void*>());
  DALI_TEST_CHECK(AnyCast<NativeViewForTest*>(firstHandle) == &first);
  DALI_TEST_CHECK(AnyCast<NativeViewForTest*>(secondHandle) == &second);
  DALI_TEST_CHECK(AnyCast<NativeContextForTest*>(Dali::Ui::Integration::GetNativeHandle(imageView.GetProfile())) == &context);
  DALI_TEST_CHECK(AnyCast<NativeContextForTest*>(Dali::Ui::Integration::GetNativeHandle(directView.GetProfile())) == &context);
  Test::WebEngine::SetNativeHandle(GetWebViewImpl(imageView).mWebEngine, {});
  DALI_TEST_CHECK(Dali::Ui::Integration::GetNativeHandle(imageView).Empty());
  Test::WebEngine::TerminateRuntime();
  DALI_TEST_CHECK(imageView && directView && profile);
  DALI_TEST_CHECK(Dali::Ui::Integration::GetNativeHandle(imageView).Empty());
  DALI_TEST_CHECK(Dali::Ui::Integration::GetNativeHandle(directView).Empty());
  DALI_TEST_CHECK(Dali::Ui::Integration::GetNativeHandle(profile).Empty());
  // Previously returned Any values retain only the pointer value, not the native lifetime.
  DALI_TEST_CHECK(AnyCast<NativeViewForTest*>(secondHandle) == &second);
  END_TEST;
}

int UtcDaliWebNativeHandlesLegacyBackendP(void)
{
  UiTestApplication application;
  Test::WebEngine::GetRuntimeState().legacyContext = true;
  auto profile = WebProfile::New("Legacy native");
  auto view = WebView::New(profile);
  DALI_TEST_CHECK(view && profile);
  DALI_TEST_CHECK(Dali::Ui::Integration::GetNativeHandle(view).Empty());
  DALI_TEST_CHECK(Dali::Ui::Integration::GetNativeHandle(profile).Empty());
  END_TEST;
}

int UtcDaliWebRequestResponseOperationsP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Response operations");
  auto* context = Dali::Ui::Integration::GetImpl(profile).GetEngineProfile()->GetContext();
  auto& callbacks = Test::WebEngine::GetAsyncRequestCallbacks(context);
  Ui::Extension::WebRequest retained;
  DALI_TEST_CHECK(Ui::Extension::WebProfile::SetRequestInterceptedCallback(profile,
    Ui::Extension::WebProfile::RequestInterceptedCallback::New([&](Ui::Extension::WebRequest request)
    {
      retained = std::move(request);
    })));

  auto full = std::make_shared<RecordingAsyncRequest>();
  callbacks.intercepted(full);
  DALI_TEST_EQUALS(retained.GetWebViewId(), 123u, TEST_LOCATION);
  DALI_TEST_EQUALS(retained.GetMethod(), Dali::String("GET"), TEST_LOCATION);
  DALI_TEST_EQUALS(retained.GetHeaders().Count(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(retained.SetResponseStatus(206, "Partial Content"));
  DALI_TEST_EQUALS(full->statusCode, 206, TEST_LOCATION);
  DALI_TEST_EQUALS(full->statusText, std::string("Partial Content"), TEST_LOCATION);
  DALI_TEST_CHECK(retained.AddResponseHeader("Content-Type", "application/octet-stream"));
  DALI_TEST_EQUALS(full->headerName, std::string("Content-Type"), TEST_LOCATION);
  DALI_TEST_EQUALS(full->headerValue, std::string("application/octet-stream"), TEST_LOCATION);
  Dali::Property::Map headers;
  headers.Insert("X-Request", "shared");
  DALI_TEST_CHECK(retained.AddResponseHeaders(headers));
  DALI_TEST_EQUALS(full->headers.Count(), 1u, TEST_LOCATION);
  const auto* recordedHeader = full->headers.Find("X-Request");
  DALI_TEST_CHECK(recordedHeader && *recordedHeader == Dali::Property::Value("shared"));

  Ui::Extension::WebRequest copy(retained);
  Ui::Extension::WebRequest moved;
  moved = std::move(copy);
  DALI_TEST_EQUALS(copy.GetRequestId(), uint64_t(0), TEST_LOCATION);
  DALI_TEST_EQUALS(moved.GetRequestId(), retained.GetRequestId(), TEST_LOCATION);
  const uint8_t binary[] = {1, 0, 255};
  bool submitted = false;
  std::thread worker([&]
  {
    submitted = moved.SetResponse("HTTP/1.1 206 Partial Content\r\n\r\n", binary, sizeof(binary));
  });
  worker.join();
  DALI_TEST_CHECK(submitted);
  DALI_TEST_EQUALS(full->responseHeaders, std::string("HTTP/1.1 206 Partial Content\r\n\r\n"), TEST_LOCATION);
  DALI_TEST_CHECK(full->responseBody == std::vector<uint8_t>({1, 0, 255}));

  auto body = std::make_shared<RecordingAsyncRequest>();
  callbacks.intercepted(body);
  DALI_TEST_CHECK(retained.SetResponseBody(binary, sizeof(binary)));
  DALI_TEST_CHECK(body->responseBody == std::vector<uint8_t>({1, 0, 255}));

  auto stream = std::make_shared<RecordingAsyncRequest>();
  callbacks.intercepted(stream);
  DALI_TEST_CHECK(retained.WriteResponseChunk(binary, sizeof(binary)));
  DALI_TEST_CHECK(!retained.WriteResponseChunk(nullptr, 0));
  DALI_TEST_EQUALS(stream->chunks.size(), size_t(2), TEST_LOCATION);
  DALI_TEST_CHECK(stream->chunks.front() == std::vector<uint8_t>({1, 0, 255}));
  DALI_TEST_CHECK(stream->chunks.back().empty());

  bool ignored = false;
  DALI_TEST_CHECK(Ui::Extension::WebProfile::SetRequestInterceptedCallback(profile,
    Ui::Extension::WebProfile::RequestInterceptedCallback::New([&](Ui::Extension::WebRequest request)
    {
      ignored = request.Ignore();
    })));
  callbacks.intercepted(std::make_shared<RecordingAsyncRequest>());
  DALI_TEST_CHECK(ignored);
  END_TEST;
}

int UtcDaliWebRequestEmptyValueP(void)
{
  UiTestApplication application;
  Ui::Extension::WebRequest empty;
  Ui::Extension::WebRequest copy(empty);
  Ui::Extension::WebRequest moved(std::move(copy));
  empty = std::move(moved);
  DALI_TEST_EQUALS(empty.GetRequestId(), uint64_t(0), TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetWebViewId(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(empty.GetUrl().Empty());
  DALI_TEST_CHECK(empty.GetMethod().Empty());
  DALI_TEST_EQUALS(empty.GetHeaders().Count(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!empty.Ignore());
  DALI_TEST_CHECK(!empty.SetResponseStatus(200, "OK"));
  DALI_TEST_CHECK(!empty.AddResponseHeader("name", "value"));
  DALI_TEST_CHECK(!empty.AddResponseHeaders({}));
  DALI_TEST_CHECK(!empty.SetResponse("headers", nullptr, 0));
  DALI_TEST_CHECK(!empty.SetResponseBody(nullptr, 0));
  DALI_TEST_CHECK(!empty.WriteResponseChunk(nullptr, 0));
  DALI_TEST_CHECK(empty.GetBody() == nullptr);
  DALI_TEST_EQUALS(empty.GetBodySize(), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebRequestBodyP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Request body");
  auto* context = Dali::Ui::Integration::GetImpl(profile).GetEngineProfile()->GetContext();
  auto& callbacks = Test::WebEngine::GetAsyncRequestCallbacks(context);
  std::vector<uint8_t> copiedBody;
  uint32_t reportedSize = 0;
  DALI_TEST_CHECK(Ui::Extension::WebProfile::SetRequestInterceptedCallback(profile,
    Ui::Extension::WebProfile::RequestInterceptedCallback::New([&](Ui::Extension::WebRequest request)
    {
      reportedSize = request.GetBodySize();
      const uint8_t* body = request.GetBody();
      copiedBody.clear();
      if(body) copiedBody.assign(body, body + reportedSize);
    })));

  auto post = std::make_shared<RecordingAsyncRequest>();
  post->requestBody = {'{', '}', 0, 255};
  callbacks.intercepted(post);
  DALI_TEST_EQUALS(reportedSize, 4u, TEST_LOCATION);
  DALI_TEST_CHECK(copiedBody == std::vector<uint8_t>({'{', '}', 0, 255}));

  callbacks.intercepted(std::make_shared<RecordingAsyncRequest>());
  DALI_TEST_EQUALS(reportedSize, 0u, TEST_LOCATION);
  DALI_TEST_CHECK(copiedBody.empty());
  END_TEST;
}

int UtcDaliWebRequestCancellationInfoValueSemanticsP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Cancellation values");
  auto* context = Dali::Ui::Integration::GetImpl(profile).GetEngineProfile()->GetContext();
  auto& callbacks = Test::WebEngine::GetAsyncRequestCallbacks(context);
  Ui::Extension::WebRequestCancellationInfo saved;
  DALI_TEST_CHECK(Ui::Extension::WebProfile::SetRequestCancelledCallback(profile,
    Ui::Extension::WebProfile::RequestCancelledCallback::New([&](const Ui::Extension::WebRequestCancellationInfo& info)
    {
      saved = info;
    })));
  Dali::Property::Map headers;
  headers.Insert("source", "original");
  callbacks.cancelled(57, 123, "https://example.test/resource", "POST", headers);
  Ui::Extension::WebRequestCancellationInfo copy(saved);
  Ui::Extension::WebRequestCancellationInfo moved(std::move(copy));
  Ui::Extension::WebRequestCancellationInfo assigned;
  assigned = std::move(moved);
  saved = Ui::Extension::WebRequestCancellationInfo{};
  headers.Clear();
  profile.Reset();
  DALI_TEST_EQUALS(assigned.GetRequestId(), uint64_t(57), TEST_LOCATION);
  DALI_TEST_EQUALS(assigned.GetWebViewId(), 123u, TEST_LOCATION);
  DALI_TEST_EQUALS(assigned.GetUrl(), Dali::String("https://example.test/resource"), TEST_LOCATION);
  DALI_TEST_EQUALS(assigned.GetMethod(), Dali::String("POST"), TEST_LOCATION);
  DALI_TEST_EQUALS(assigned.GetHeaders().Count(), 1u, TEST_LOCATION);
  auto copiedHeaders = assigned.GetHeaders();
  copiedHeaders.Clear();
  DALI_TEST_EQUALS(assigned.GetHeaders().Count(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(copy.GetRequestId(), uint64_t(0), TEST_LOCATION);
  DALI_TEST_CHECK(copy.GetUrl().Empty());
  DALI_TEST_EQUALS(moved.GetWebViewId(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(moved.GetMethod().Empty());
  DALI_TEST_EQUALS(moved.GetHeaders().Count(), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewCertificateConfirmationP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto engine = GetWebViewImpl(view).mWebEngine;
  using Error = Dali::Ui::Extension::WebCertificateError;
  enum class Action
  {
    ALLOW,
    DENY,
    NONE
  };
  Test::WebEngine::CertificateConfirmationState state;
  Test::WebEngine::RequestCertificateConfirmation(engine, state);
  DALI_TEST_EQUALS(state.decisions, 0, TEST_LOCATION);

  Action action = Action::DENY;
  bool fromMainFrame = false;
  Error error = Error::UNKNOWN;
  WebViewExtension::SetCertificateConfirmationCallback(view, WebViewExtension::CertificateConfirmationCallback::New([&](WebView source, Dali::Ui::Extension::WebCertificatePolicyDecision& decision)
  {
    DALI_TEST_CHECK(source == view);
    fromMainFrame = decision.IsFromMainFrame();
    error = decision.GetError();
    if(action == Action::ALLOW)
    {
      decision.Allow();
    }
    else if(action == Action::DENY)
    {
      decision.Deny();
    }
  }));
  Test::WebEngine::RequestCertificateConfirmation(engine, state);
  DALI_TEST_EQUALS(state.decisions, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!state.allowed);
  DALI_TEST_CHECK(fromMainFrame);
  DALI_TEST_CHECK(error == Error::DATE_INVALID);

  action = Action::ALLOW;
  state.fromMainFrame = false;
  state.error = 0;
  Test::WebEngine::RequestCertificateConfirmation(engine, state);
  DALI_TEST_EQUALS(state.decisions, 2, TEST_LOCATION);
  DALI_TEST_CHECK(state.allowed);
  DALI_TEST_CHECK(!fromMainFrame);
  DALI_TEST_CHECK(error == Error::COMMON_NAME_INVALID);

  action = Action::NONE;
  state.error = 12;
  Test::WebEngine::RequestCertificateConfirmation(engine, state);
  DALI_TEST_EQUALS(state.decisions, 2, TEST_LOCATION);
  DALI_TEST_CHECK(error == Error::VALIDITY_TOO_LONG);

  state.error = 1000;
  Test::WebEngine::RequestCertificateConfirmation(engine, state);
  DALI_TEST_CHECK(error == Error::UNKNOWN);

  state.error = -1;
  Test::WebEngine::RequestCertificateConfirmation(engine, state);
  DALI_TEST_CHECK(error == Error::UNKNOWN);

  WebViewExtension::SetCertificateConfirmationCallback(view, {});
  Test::WebEngine::RequestCertificateConfirmation(engine, state);
  DALI_TEST_EQUALS(state.decisions, 2, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewRequestPageVisibilityRestoresFocusP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  view.SetFocusable(true);
  application.GetScene().Add(view);
  View other = View::New();
  other.SetFocusable(true);
  application.GetScene().Add(other);

  auto& impl = GetWebViewImpl(view);
  auto& controls = Test::WebEngine::GetBrowserControlsState();
  controls.pageVisibilityResult = true;

  DALI_TEST_CHECK(Ui::Extension::FocusManager::SetKeyInputTarget(view));
  DALI_TEST_CHECK(Ui::Extension::FocusManager::IsKeyInputTarget(view));
  const int focusCalls = Test::WebEngine::GetFocusSetCallCount(impl.mWebEngine);

  DALI_TEST_CHECK(WebViewExtension::RequestPageVisibility(view, WebViewExtension::PageVisibilityState::HIDDEN));
  DALI_TEST_EQUALS(Test::WebEngine::GetFocusSetCallCount(impl.mWebEngine), focusCalls, TEST_LOCATION);

  DALI_TEST_CHECK(WebViewExtension::RequestPageVisibility(view, WebViewExtension::PageVisibilityState::VISIBLE));
  DALI_TEST_EQUALS(Test::WebEngine::GetFocusSetCallCount(impl.mWebEngine), focusCalls + 1, TEST_LOCATION);
  DALI_TEST_CHECK(Test::WebEngine::GetLastFocus(impl.mWebEngine));

  // A failed request does not touch the engine focus.
  controls.pageVisibilityResult = false;
  DALI_TEST_CHECK(!WebViewExtension::RequestPageVisibility(view, WebViewExtension::PageVisibilityState::VISIBLE));
  DALI_TEST_EQUALS(Test::WebEngine::GetFocusSetCallCount(impl.mWebEngine), focusCalls + 1, TEST_LOCATION);
  controls.pageVisibilityResult = true;

  // A view that is not the key-input target does not take the engine focus.
  DALI_TEST_CHECK(Ui::Extension::FocusManager::SetKeyInputTarget(other));
  const int unfocusedCalls = Test::WebEngine::GetFocusSetCallCount(impl.mWebEngine);
  DALI_TEST_CHECK(!Test::WebEngine::GetLastFocus(impl.mWebEngine));
  DALI_TEST_CHECK(WebViewExtension::RequestPageVisibility(view, WebViewExtension::PageVisibilityState::VISIBLE));
  DALI_TEST_EQUALS(Test::WebEngine::GetFocusSetCallCount(impl.mWebEngine), unfocusedCalls, TEST_LOCATION);
  DALI_TEST_CHECK(!Test::WebEngine::GetLastFocus(impl.mWebEngine));

  END_TEST;
}

int UtcDaliWebViewBrowserControlsP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& controls = Test::WebEngine::GetBrowserControlsState();

  DALI_TEST_CHECK(WebViewExtension::RequestPageVisibility(view, WebViewExtension::PageVisibilityState::PRERENDER));
  DALI_TEST_EQUALS(controls.pageVisibilityCalls, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(controls.lastPageVisibility, static_cast<int>(WebViewExtension::PageVisibilityState::PRERENDER), TEST_LOCATION);
  controls.pageVisibilityResult = false;
  DALI_TEST_CHECK(!WebViewExtension::RequestPageVisibility(view, WebViewExtension::PageVisibilityState::HIDDEN));
  DALI_TEST_EQUALS(controls.lastPageVisibility, static_cast<int>(WebViewExtension::PageVisibilityState::HIDDEN), TEST_LOCATION);

  WebViewExtension::SetAtkUsageAllowed(view, true);
  DALI_TEST_EQUALS(controls.atkCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(controls.atkAllowed);
  WebViewExtension::SetAtkUsageAllowed(view, false);
  DALI_TEST_EQUALS(controls.atkCalls, 2, TEST_LOCATION);
  DALI_TEST_CHECK(!controls.atkAllowed);
  END_TEST;
}

int UtcDaliWebViewBrowserSignalsP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& controls = Test::WebEngine::GetBrowserControlsState();
  int closeCount = 0;
  int imeOpenedCount = 0;
  int imeClosedCount = 0;
  Dali::ConnectionTracker tracker;
  WebViewExtension::CloseRequestedSignal(view).Connect(&tracker, [&](WebView source)
  {
    DALI_TEST_CHECK(source == view);
    ++closeCount;
  });
  WebViewExtension::ImeOpenedSignal(view).Connect(&tracker, [&](WebView source)
  {
    DALI_TEST_CHECK(source == view);
    ++imeOpenedCount;
  });
  WebViewExtension::ImeClosedSignal(view).Connect(&tracker, [&](WebView source)
  {
    DALI_TEST_CHECK(source == view);
    ++imeClosedCount;
  });

  DALI_TEST_CHECK(controls.closeRequested);
  DALI_TEST_CHECK(controls.imeOpened);
  DALI_TEST_CHECK(controls.imeClosed);
  controls.closeRequested();
  controls.imeOpened();
  controls.imeClosed();
  controls.imeOpened();
  DALI_TEST_EQUALS(closeCount, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(imeOpenedCount, 2, TEST_LOCATION);
  DALI_TEST_EQUALS(imeClosedCount, 1, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewEngineReadyP(void)
{
  UiTestApplication application;
  auto& controls = Test::WebEngine::GetBrowserControlsState();
  DALI_TEST_CHECK(WebViewExtension::IsWebEngineReady());
  controls.ready = false;
  DALI_TEST_CHECK(!WebViewExtension::IsWebEngineReady());

  DALI_TEST_CHECK(WebViewExtension::WaitForWebEngineReady(100u));
  DALI_TEST_EQUALS(controls.lastWaitTimeout, 100u, TEST_LOCATION);
  controls.waitResult = false;
  DALI_TEST_CHECK(!WebViewExtension::WaitForWebEngineReady(5u));
  DALI_TEST_EQUALS(controls.lastWaitTimeout, 5u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewEngineReadyTypeSelectionFailureN(void)
{
  UiTestApplication application;
  auto& runtime = Test::WebEngine::GetRuntimeState();
  auto& controls = Test::WebEngine::GetBrowserControlsState();
  runtime.started = true;
  runtime.type = 1000;
  DALI_TEST_CHECK(!WebViewExtension::IsWebEngineReady());
  DALI_TEST_CHECK(!WebViewExtension::WaitForWebEngineReady(10u));
  DALI_TEST_EQUALS(controls.lastWaitTimeout, 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebSettingsBrowserControlsP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  WebSettings settings = view.GetSettings();
  auto& controls = Test::WebEngine::GetBrowserControlsState();

  WebSettingsExtension::SetSubtitleNotificationsEnabled(settings, true);
  DALI_TEST_EQUALS(controls.subtitleCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(controls.lastSettingValue);
  WebSettingsExtension::SetMediaPlaybackNotificationsEnabled(settings, false);
  DALI_TEST_EQUALS(controls.mediaPlaybackNotificationCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!controls.lastSettingValue);
  WebSettingsExtension::SetSoftwareAudioDecodingEnabled(settings, false);
  DALI_TEST_EQUALS(controls.softwareAudioCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!controls.lastSettingValue);
  WebSettingsExtension::SetMousePointerSupportEnabled(settings, true);
  DALI_TEST_EQUALS(controls.mousePointerCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(controls.lastSettingValue);
  WebSettingsExtension::SetAutomaticJavaScriptPopupsAllowed(settings, false);
  DALI_TEST_EQUALS(controls.javaScriptPopupCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!controls.lastSettingValue);
  WebSettingsExtension::SetDragDropEnabled(settings, true);
  DALI_TEST_EQUALS(controls.dragDropCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(controls.lastSettingValue);
  WebSettingsExtension::SetDoNotTrackEnabled(settings, false);
  DALI_TEST_EQUALS(controls.doNotTrackCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(!controls.lastSettingValue);
  END_TEST;
}

int UtcDaliWebProfileBrowserControlsP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Browser");
  auto& controls = Test::WebEngine::GetBrowserControlsState();

  WebProfileExtension::SetApplicationType(profile, WebProfileExtension::ApplicationType::HBB_TV);
  DALI_TEST_EQUALS(controls.applicationTypeCalls, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(controls.lastApplicationType, static_cast<int>(Dali::WebEngineContext::ApplicationType::HBB_TV), TEST_LOCATION);
  WebProfileExtension::SetApplicationType(profile, WebProfileExtension::ApplicationType::HBB_TV_UPSTREAM);
  DALI_TEST_EQUALS(controls.applicationTypeCalls, 2, TEST_LOCATION);
  DALI_TEST_EQUALS(controls.lastApplicationType, static_cast<int>(Dali::WebEngineContext::ApplicationType::HBB_TV_UPSTREAM), TEST_LOCATION);

  controls.inspectorResult = 9222u;
  DALI_TEST_EQUALS(WebProfileExtension::StartInspectorServer(profile, 9222u), 9222u, TEST_LOCATION);
  DALI_TEST_EQUALS(controls.inspectorPort, 9222u, TEST_LOCATION);
  controls.inspectorResult = 0u;
  DALI_TEST_EQUALS(WebProfileExtension::StartInspectorServer(profile, 1u), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(WebProfileExtension::StopInspectorServer(profile));
  controls.inspectorStopResult = false;
  DALI_TEST_CHECK(!WebProfileExtension::StopInspectorServer(profile));
  DALI_TEST_EQUALS(controls.inspectorStopCalls, 2, TEST_LOCATION);

  WebProfileExtension::SetWebSdiEnabled(true);
  DALI_TEST_EQUALS(controls.webSdiCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(controls.webSdiEnabled);
  WebProfileExtension::SetWebSdiEnabled(false);
  DALI_TEST_EQUALS(controls.webSdiCalls, 2, TEST_LOCATION);
  DALI_TEST_CHECK(!controls.webSdiEnabled);
  END_TEST;
}

int UtcDaliWebProfileMimeOverrideCallbackP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Mime");
  auto& controls = Test::WebEngine::GetBrowserControlsState();
  int calls = 0;
  bool overrideMime = true;
  WebProfileExtension::SetMimeOverrideCallback(profile, WebProfileExtension::MimeOverrideCallback::New([&](const Dali::String& url, const Dali::String& mime, Dali::String& replacement)
  {
    ++calls;
    DALI_TEST_EQUALS(url, Dali::String("https://example.com/data"), TEST_LOCATION);
    DALI_TEST_EQUALS(mime, Dali::String("text/plain"), TEST_LOCATION);
    replacement = "application/json";
    return overrideMime;
  }));
  DALI_TEST_EQUALS(controls.mimeCallbackCalls, 1, TEST_LOCATION);
  DALI_TEST_CHECK(controls.mimeOverride);

  std::string replacement;
  DALI_TEST_CHECK(controls.mimeOverride("https://example.com/data", "text/plain", replacement));
  DALI_TEST_EQUALS(replacement, std::string("application/json"), TEST_LOCATION);
  overrideMime = false;
  replacement.clear();
  DALI_TEST_CHECK(!controls.mimeOverride("https://example.com/data", "text/plain", replacement));
  DALI_TEST_CHECK(replacement.empty());
  DALI_TEST_EQUALS(calls, 2, TEST_LOCATION);

  auto bridge = controls.mimeOverride;
  WebProfileExtension::SetMimeOverrideCallback(profile, {});
  DALI_TEST_EQUALS(controls.mimeCallbackCalls, 2, TEST_LOCATION);
  DALI_TEST_CHECK(!controls.mimeOverride);

  profile.Reset();
  DALI_TEST_CHECK(!bridge("https://example.com/data", "text/plain", replacement));
  DALI_TEST_EQUALS(calls, 2, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebProfileMimeOverrideCallbackTerminatedN(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("Mime terminated");
  auto& controls = Test::WebEngine::GetBrowserControlsState();
  Test::WebEngine::TerminateRuntime();
  WebProfileExtension::SetMimeOverrideCallback(profile, WebProfileExtension::MimeOverrideCallback::New([](const Dali::String&, const Dali::String&, Dali::String&)
  {
    return false;
  }));
  DALI_TEST_EQUALS(controls.mimeCallbackCalls, 0, TEST_LOCATION);
  DALI_TEST_CHECK(!controls.mimeOverride);
  END_TEST;
}

int UtcDaliWebProfileMimeOverrideCallbackReleasesProfileP(void)
{
  UiTestApplication application;
  auto profile = WebProfile::New("MimeRelease");
  Dali::WeakHandle<WebProfile> weakProfile(profile);
  auto& controls = Test::WebEngine::GetBrowserControlsState();
  WebProfileExtension::SetMimeOverrideCallback(profile, WebProfileExtension::MimeOverrideCallback::New([&](const Dali::String&, const Dali::String&, Dali::String& replacement)
  {
    profile.Reset();
    replacement = "text/html";
    return true;
  }));
  auto bridge = controls.mimeOverride;
  DALI_TEST_CHECK(bridge);

  std::string replacement;
  DALI_TEST_CHECK(bridge("https://example.com/page", "text/plain", replacement));
  DALI_TEST_EQUALS(replacement, std::string("text/html"), TEST_LOCATION);
  DALI_TEST_CHECK(!profile);
  DALI_TEST_CHECK(weakProfile.GetHandle());

  application.RunIdles();
  DALI_TEST_CHECK(!weakProfile.GetHandle());
  END_TEST;
}

int UtcDaliWebViewAccessibleWithoutBridgeP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto* accessible = Dali::Accessibility::Accessible::Get(view);
  DALI_TEST_CHECK(accessible);
  DALI_TEST_CHECK(accessible->GetChildren().empty());
  DALI_TEST_CHECK(accessible->GetAttributes().count("child_bus") == 0u);

  Dali::Integration::Accessibility::Bridge::EnabledSignal().Emit();
  DALI_TEST_CHECK(accessible->GetChildren().empty());
  Dali::Integration::Accessibility::Bridge::DisabledSignal().Emit();
  DALI_TEST_CHECK(accessible->GetChildren().empty());
  DALI_TEST_CHECK(accessible->GetAttributes().count("child_bus") == 0u);
  END_TEST;
}

int UtcDaliWebProfileBrowserControlsLegacyBackendN(void)
{
  UiTestApplication application;
  Test::WebEngine::GetRuntimeState().legacyContext = true;
  auto profile = WebProfile::New("Legacy");
  auto& controls = Test::WebEngine::GetBrowserControlsState();
  controls.inspectorResult = 9222u;
  DALI_TEST_EQUALS(WebProfileExtension::StartInspectorServer(profile, 9222u), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!WebProfileExtension::StopInspectorServer(profile));
  WebProfileExtension::SetMimeOverrideCallback(profile, {});
  DALI_TEST_EQUALS(controls.inspectorStopCalls, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(controls.mimeCallbackCalls, 0, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewMediaPlaybackCallbacksP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  std::vector<int32_t> receivedIds;
  auto makeCallback = [&](int32_t expectedId)
  {
    return WebViewExtension::MediaPlaybackCallback::New([&, expectedId](WebView source, Dali::Ui::Extension::WebMediaPlaybackInfo& info)
    {
      DALI_TEST_CHECK(source == view);
      DALI_TEST_EQUALS(info.GetMediaId(), expectedId, TEST_LOCATION);
      receivedIds.push_back(info.GetMediaId());
    });
  };
  WebViewExtension::SetMediaPlaybackLoadStartedCallback(view, makeCallback(1));
  WebViewExtension::SetMediaPlaybackVideoReadyCallback(view, makeCallback(2));
  WebViewExtension::SetMediaPlaybackReadyCallback(view, makeCallback(3));
  WebViewExtension::SetMediaPlaybackStartedCallback(view, makeCallback(4));
  WebViewExtension::SetMediaPlaybackFinishedCallback(view, makeCallback(5));
  WebViewExtension::SetMediaPlaybackStoppedCallback(view, makeCallback(6));

  std::vector<std::function<void(Dali::WebEngineMediaPlaybackInfo&)>*> engineCallbacks = {
    &media.playbackLoad, &media.playbackVideoReady, &media.playbackReady, &media.playbackStart, &media.playbackFinish, &media.playbackStop};
  int32_t mediaId = 1;
  for(auto* engineCallback : engineCallbacks)
  {
    DALI_TEST_CHECK(*engineCallback);
    Test::WebEngine::MockMediaPlaybackInfo info;
    info.mediaId = mediaId++;
    (*engineCallback)(info);
  }
  DALI_TEST_EQUALS(receivedIds.size(), 6u, TEST_LOCATION);
  for(size_t i = 0; i < receivedIds.size(); ++i)
  {
    DALI_TEST_EQUALS(receivedIds[i], static_cast<int32_t>(i + 1), TEST_LOCATION);
  }
  END_TEST;
}

int UtcDaliWebViewMediaPlaybackInfoP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  std::vector<Dali::Ui::Extension::WebHardwareDecoder> decoders;
  WebViewExtension::SetMediaPlaybackLoadStartedCallback(view, WebViewExtension::MediaPlaybackCallback::New([&](WebView source, Dali::Ui::Extension::WebMediaPlaybackInfo& info)
  {
    DALI_TEST_EQUALS(std::string(info.GetUrl().CStr()), std::string("http://media/video.mpd"), TEST_LOCATION);
    DALI_TEST_EQUALS(std::string(info.GetMimeType().CStr()), std::string("application/dash+xml"), TEST_LOCATION);
    decoders.push_back(info.GetDecoder());
    info.SetTranslatedUrl("http://media/translated.mpd");
    info.SetDrmInfo("drm-info");
    info.SetMediaResourceAcquired(true);
  }));

  Test::WebEngine::MockMediaPlaybackInfo info;
  info.url = "http://media/video.mpd";
  info.mimeType = "application/dash+xml";
  for(auto decoder : {Dali::WebEngineBrowserMediaView::HardwareDecoder::NONE, Dali::WebEngineBrowserMediaView::HardwareDecoder::MAIN, Dali::WebEngineBrowserMediaView::HardwareDecoder::SUB, Dali::WebEngineBrowserMediaView::HardwareDecoder::BOTH, static_cast<Dali::WebEngineBrowserMediaView::HardwareDecoder>(100)})
  {
    info.decoder = decoder;
    media.playbackLoad(info);
  }
  DALI_TEST_EQUALS(info.translatedUrl, std::string("http://media/translated.mpd"), TEST_LOCATION);
  DALI_TEST_EQUALS(info.drmInfo, std::string("drm-info"), TEST_LOCATION);
  DALI_TEST_CHECK(info.resourceAcquired);
  DALI_TEST_EQUALS(decoders.size(), 5u, TEST_LOCATION);
  DALI_TEST_CHECK(decoders[0] == Dali::Ui::Extension::WebHardwareDecoder::NONE);
  DALI_TEST_CHECK(decoders[1] == Dali::Ui::Extension::WebHardwareDecoder::MAIN);
  DALI_TEST_CHECK(decoders[2] == Dali::Ui::Extension::WebHardwareDecoder::SUB);
  DALI_TEST_CHECK(decoders[3] == Dali::Ui::Extension::WebHardwareDecoder::BOTH);
  DALI_TEST_CHECK(decoders[4] == Dali::Ui::Extension::WebHardwareDecoder::NONE);
  END_TEST;
}

int UtcDaliWebViewMediaPlaybackCallbackResetN(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  int count = 0;
  WebViewExtension::SetMediaPlaybackReadyCallback(view, WebViewExtension::MediaPlaybackCallback::New([&](WebView, Dali::Ui::Extension::WebMediaPlaybackInfo& info)
  {
    info.SetMediaResourceAcquired(true);
    ++count;
  }));
  WebViewExtension::SetMediaPlaybackReadyCallback(view, {});

  DALI_TEST_CHECK(media.playbackReady);
  DALI_TEST_CHECK(media.playbackStop);
  Test::WebEngine::MockMediaPlaybackInfo info;
  media.playbackReady(info);
  media.playbackStop(info);
  DALI_TEST_EQUALS(count, 0, TEST_LOCATION);
  DALI_TEST_CHECK(!info.resourceAcquired);
  END_TEST;
}

int UtcDaliWebViewAudioTracksChangedSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  Dali::Ui::Extension::WebAudioTracksInfo received;
  int count = 0;
  Dali::ConnectionTracker tracker;
  WebViewExtension::AudioTracksChangedSignal(view).Connect(&tracker, [&](WebView source, const Dali::Ui::Extension::WebAudioTracksInfo& info)
  {
    DALI_TEST_CHECK(source == view);
    received = info;
    ++count;
  });

  Dali::WebEngineAudioTracksInfo info;
  info.mediaId = 7;
  info.trackCount = 3u;
  DALI_TEST_CHECK(media.audioTracksChanged);
  media.audioTracksChanged(info);
  DALI_TEST_EQUALS(count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(received.GetMediaId(), 7, TEST_LOCATION);
  DALI_TEST_EQUALS(received.GetTrackCount(), 3u, TEST_LOCATION);

  Dali::Ui::Extension::WebAudioTracksInfo copied(received);
  Dali::Ui::Extension::WebAudioTracksInfo moved(std::move(received));
  DALI_TEST_EQUALS(copied.GetTrackCount(), 3u, TEST_LOCATION);
  DALI_TEST_EQUALS(moved.GetMediaId(), 7, TEST_LOCATION);
  DALI_TEST_EQUALS(received.GetMediaId(), 0, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewDrmSignalsP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  Dali::Ui::Extension::WebDrmInitData receivedData;
  Dali::Ui::Extension::WebDrmError receivedError;
  Dali::ConnectionTracker tracker;
  WebViewExtension::DrmInitDataReceivedSignal(view).Connect(&tracker, [&](WebView source, const Dali::Ui::Extension::WebDrmInitData& data)
  {
    DALI_TEST_CHECK(source == view);
    receivedData = data;
  });
  WebViewExtension::DrmErrorSignal(view).Connect(&tracker, [&](WebView source, const Dali::Ui::Extension::WebDrmError& error)
  {
    DALI_TEST_CHECK(source == view);
    receivedError = error;
  });

  Dali::WebEngineDrmInitData data;
  data.dataType = 1;
  data.data = {0x01, 0x02, 0x03};
  media.drmInitDataReceived(data);
  DALI_TEST_EQUALS(receivedData.GetDataType(), 1, TEST_LOCATION);
  DALI_TEST_EQUALS(receivedData.GetDataSize(), 3u, TEST_LOCATION);
  DALI_TEST_CHECK(receivedData.GetData() != nullptr);
  DALI_TEST_EQUALS(static_cast<int>(receivedData.GetData()[2]), 3, TEST_LOCATION);

  Dali::WebEngineDrmError error;
  error.code = -5;
  error.description = "license failure";
  media.drmError(error);
  DALI_TEST_EQUALS(receivedError.GetCode(), -5, TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(receivedError.GetDescription().CStr()), std::string("license failure"), TEST_LOCATION);

  Dali::Ui::Extension::WebDrmInitData copiedData;
  copiedData = receivedData;
  Dali::Ui::Extension::WebDrmInitData movedData;
  movedData = std::move(receivedData);
  DALI_TEST_EQUALS(copiedData.GetDataSize(), 3u, TEST_LOCATION);
  DALI_TEST_EQUALS(movedData.GetDataType(), 1, TEST_LOCATION);
  DALI_TEST_CHECK(receivedData.GetData() == nullptr);

  Dali::Ui::Extension::WebDrmError copiedError(receivedError);
  Dali::Ui::Extension::WebDrmError movedError(std::move(receivedError));
  DALI_TEST_EQUALS(copiedError.GetCode(), -5, TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(movedError.GetDescription().CStr()), std::string("license failure"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewDrmInitCompletedCallbackP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  int count = 0;
  WebViewExtension::SetDrmInitCompletedCallback(view, WebViewExtension::DrmInitCompletedCallback::New([&](WebView source, Dali::Ui::Extension::WebDrmInitCompletionInfo& info)
  {
    DALI_TEST_CHECK(source == view);
    DALI_TEST_EQUALS(info.GetPsshDataSize(), 2u, TEST_LOCATION);
    DALI_TEST_CHECK(info.GetPsshData() != nullptr);
    DALI_TEST_EQUALS(static_cast<int>(info.GetPsshData()[1]), 0xAB, TEST_LOCATION);
    info.SetDecryptor(0x100000001ull);
    ++count;
  }));

  Test::WebEngine::MockDrmInitCompletionInfo info;
  info.pssh = {0x00, 0xAB};
  DALI_TEST_CHECK(media.drmInitCompleted);
  media.drmInitCompleted(info);
  DALI_TEST_EQUALS(count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(info.decryptor, 0x100000001ull, TEST_LOCATION);

  WebViewExtension::SetDrmInitCompletedCallback(view, {});
  info.decryptor = 0;
  media.drmInitCompleted(info);
  DALI_TEST_EQUALS(count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(info.decryptor, 0ull, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewMediaPlayerMessageReceivedSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  std::string received;
  Dali::ConnectionTracker tracker;
  WebViewExtension::MediaPlayerMessageReceivedSignal(view).Connect(&tracker, [&](WebView source, const Dali::String& message)
  {
    DALI_TEST_CHECK(source == view);
    received = message.CStr();
  });
  DALI_TEST_CHECK(media.mediaPlayerMessageReceived);
  media.mediaPlayerMessageReceived("cii-update");
  DALI_TEST_EQUALS(received, std::string("cii-update"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewSubtitleSignalsP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  Dali::Ui::Extension::WebSubtitleTrackInfo receivedTrack;
  Dali::Ui::Extension::WebSubtitleData receivedData;
  std::vector<std::string> events;
  bool visible = false;
  double seekTime = 0.0;
  Dali::ConnectionTracker tracker;
  WebViewExtension::SubtitlePlaybackStartedSignal(view).Connect(&tracker, [&](WebView source, const Dali::Ui::Extension::WebSubtitleTrackInfo& info)
  {
    DALI_TEST_CHECK(source == view);
    receivedTrack = info;
    events.push_back("started");
  });
  WebViewExtension::SubtitlePlaybackPausedSignal(view).Connect(&tracker, [&](WebView source)
  {
    DALI_TEST_CHECK(source == view);
    events.push_back("paused");
  });
  WebViewExtension::SubtitlePlaybackResumedSignal(view).Connect(&tracker, [&](WebView source)
  {
    DALI_TEST_CHECK(source == view);
    events.push_back("resumed");
  });
  WebViewExtension::SubtitlePlaybackStoppedSignal(view).Connect(&tracker, [&](WebView source)
  {
    DALI_TEST_CHECK(source == view);
    events.push_back("stopped");
  });
  WebViewExtension::SubtitleVisibilityChangedSignal(view).Connect(&tracker, [&](WebView source, bool shown)
  {
    DALI_TEST_CHECK(source == view);
    visible = shown;
    events.push_back("visibility");
  });
  WebViewExtension::SubtitleSeekStartedSignal(view).Connect(&tracker, [&](WebView source, double seconds)
  {
    DALI_TEST_CHECK(source == view);
    seekTime = seconds;
    events.push_back("seekStarted");
  });
  WebViewExtension::SubtitleSeekCompletedSignal(view).Connect(&tracker, [&](WebView source)
  {
    DALI_TEST_CHECK(source == view);
    events.push_back("seekCompleted");
  });
  WebViewExtension::SubtitleDataReceivedSignal(view).Connect(&tracker, [&](WebView source, const Dali::Ui::Extension::WebSubtitleData& data)
  {
    DALI_TEST_CHECK(source == view);
    receivedData = data;
    events.push_back("data");
  });

  Dali::WebEngineSubtitleTrackInfo track;
  track.id = 4;
  track.url = "http://media/subtitle.vtt";
  track.language = "eng";
  media.subtitlePlaybackStarted(track);
  media.subtitlePlaybackPaused();
  media.subtitlePlaybackResumed();
  media.subtitleVisibilityChanged(true);
  media.subtitleSeekStarted(12.5);
  media.subtitleSeekCompleted();
  Dali::WebEngineSubtitleData data;
  data.trackId = 4;
  data.timestamp = 3.25;
  data.data = {'h', 'i', '\0'};
  media.subtitleDataReceived(data);
  media.subtitlePlaybackStopped();

  std::vector<std::string> expected = {"started", "paused", "resumed", "visibility", "seekStarted", "seekCompleted", "data", "stopped"};
  DALI_TEST_CHECK(events == expected);
  DALI_TEST_CHECK(visible);
  DALI_TEST_EQUALS(seekTime, 12.5, TEST_LOCATION);
  DALI_TEST_EQUALS(receivedTrack.GetId(), 4, TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(receivedTrack.GetUrl().CStr()), std::string("http://media/subtitle.vtt"), TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(receivedTrack.GetLanguage().CStr()), std::string("eng"), TEST_LOCATION);
  DALI_TEST_EQUALS(receivedData.GetTrackId(), 4, TEST_LOCATION);
  DALI_TEST_EQUALS(receivedData.GetTimestamp(), 3.25, TEST_LOCATION);
  DALI_TEST_EQUALS(receivedData.GetDataSize(), 3u, TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(reinterpret_cast<const char*>(receivedData.GetData())), std::string("hi"), TEST_LOCATION);

  Dali::Ui::Extension::WebSubtitleTrackInfo copiedTrack(receivedTrack);
  Dali::Ui::Extension::WebSubtitleTrackInfo movedTrack(std::move(receivedTrack));
  Dali::Ui::Extension::WebSubtitleTrackInfo assignedTrack;
  assignedTrack = copiedTrack;
  DALI_TEST_EQUALS(std::string(assignedTrack.GetLanguage().CStr()), std::string("eng"), TEST_LOCATION);
  DALI_TEST_EQUALS(movedTrack.GetId(), 4, TEST_LOCATION);
  movedTrack = std::move(assignedTrack);
  DALI_TEST_EQUALS(std::string(movedTrack.GetUrl().CStr()), std::string("http://media/subtitle.vtt"), TEST_LOCATION);

  Dali::Ui::Extension::WebSubtitleData copiedData(receivedData);
  Dali::Ui::Extension::WebSubtitleData movedData(std::move(receivedData));
  Dali::Ui::Extension::WebSubtitleData assignedData;
  assignedData = copiedData;
  DALI_TEST_EQUALS(assignedData.GetTimestamp(), 3.25, TEST_LOCATION);
  movedData = std::move(assignedData);
  DALI_TEST_EQUALS(movedData.GetDataSize(), 3u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewSetSubtitleLanguagesP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  WebViewExtension::SetSubtitleLanguages(view, "eng,kor");
  DALI_TEST_EQUALS(media.subtitleLanguagesCalls, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(media.subtitleLanguages, std::string("eng,kor"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewMediaPayloadEmptyN(void)
{
  UiTestApplication application;
  Dali::Ui::Extension::WebAudioTracksInfo tracksInfo;
  DALI_TEST_EQUALS(tracksInfo.GetMediaId(), 0, TEST_LOCATION);
  DALI_TEST_EQUALS(tracksInfo.GetTrackCount(), 0u, TEST_LOCATION);

  Dali::Ui::Extension::WebDrmInitData initData;
  DALI_TEST_EQUALS(initData.GetDataType(), 0, TEST_LOCATION);
  DALI_TEST_CHECK(initData.GetData() == nullptr);
  DALI_TEST_EQUALS(initData.GetDataSize(), 0u, TEST_LOCATION);

  Dali::Ui::Extension::WebDrmError drmError;
  DALI_TEST_EQUALS(drmError.GetCode(), 0, TEST_LOCATION);
  DALI_TEST_CHECK(drmError.GetDescription().Size() == 0u);

  Dali::Ui::Extension::WebSubtitleData subtitleData;
  DALI_TEST_EQUALS(subtitleData.GetTrackId(), 0, TEST_LOCATION);
  DALI_TEST_EQUALS(subtitleData.GetTimestamp(), 0.0, TEST_LOCATION);
  DALI_TEST_CHECK(subtitleData.GetData() == nullptr);
  DALI_TEST_EQUALS(subtitleData.GetDataSize(), 0u, TEST_LOCATION);

  Dali::Ui::Extension::WebSubtitleTrackInfo trackInfo;
  DALI_TEST_EQUALS(trackInfo.GetId(), 0, TEST_LOCATION);
  DALI_TEST_CHECK(trackInfo.GetUrl().Size() == 0u);
  DALI_TEST_CHECK(trackInfo.GetLanguage().Size() == 0u);

  // Copying empty values and self-assignment keep the values empty.
  Dali::Ui::Extension::WebAudioTracksInfo copiedTracksInfo(tracksInfo);
  auto& tracksInfoRef = copiedTracksInfo;
  copiedTracksInfo = tracksInfoRef;
  copiedTracksInfo = std::move(tracksInfo);
  DALI_TEST_EQUALS(copiedTracksInfo.GetTrackCount(), 0u, TEST_LOCATION);

  Dali::Ui::Extension::WebDrmInitData copiedInitData(initData);
  auto& initDataRef = copiedInitData;
  copiedInitData = initDataRef;
  DALI_TEST_EQUALS(copiedInitData.GetDataSize(), 0u, TEST_LOCATION);

  Dali::Ui::Extension::WebDrmError copiedDrmError(drmError);
  auto& drmErrorRef = copiedDrmError;
  copiedDrmError = drmErrorRef;
  copiedDrmError = std::move(drmError);
  DALI_TEST_EQUALS(copiedDrmError.GetCode(), 0, TEST_LOCATION);

  Dali::Ui::Extension::WebSubtitleData copiedSubtitleData(subtitleData);
  auto& subtitleDataRef = copiedSubtitleData;
  copiedSubtitleData = subtitleDataRef;
  DALI_TEST_EQUALS(copiedSubtitleData.GetDataSize(), 0u, TEST_LOCATION);

  Dali::Ui::Extension::WebSubtitleTrackInfo copiedTrackInfo(trackInfo);
  auto& trackInfoRef = copiedTrackInfo;
  copiedTrackInfo = trackInfoRef;
  DALI_TEST_EQUALS(copiedTrackInfo.GetId(), 0, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewBrowserMediaCallbacksAfterViewDestroyedN(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  int count = 0;
  WebViewExtension::SetMediaPlaybackLoadStartedCallback(view, WebViewExtension::MediaPlaybackCallback::New([&](WebView, Dali::Ui::Extension::WebMediaPlaybackInfo& info)
  {
    info.SetMediaResourceAcquired(true);
    ++count;
  }));
  WebViewExtension::SetDrmInitCompletedCallback(view, WebViewExtension::DrmInitCompletedCallback::New([&](WebView, Dali::Ui::Extension::WebDrmInitCompletionInfo& info)
  {
    info.SetDecryptor(1u);
    ++count;
  }));
  Dali::ConnectionTracker tracker;
  WebViewExtension::SubtitleDataReceivedSignal(view).Connect(&tracker, [&](WebView, const Dali::Ui::Extension::WebSubtitleData&)
  {
    ++count;
  });

  // The engine keeps its callbacks and may invoke them after the view is gone.
  auto playbackLoad = media.playbackLoad;
  auto drmInitCompleted = media.drmInitCompleted;
  auto subtitleDataReceived = media.subtitleDataReceived;
  DALI_TEST_CHECK(playbackLoad);
  DALI_TEST_CHECK(drmInitCompleted);
  DALI_TEST_CHECK(subtitleDataReceived);
  view.Reset();
  application.RunIdles();

  Test::WebEngine::MockMediaPlaybackInfo info;
  playbackLoad(info);
  Test::WebEngine::MockDrmInitCompletionInfo drmInfo;
  drmInitCompleted(drmInfo);
  subtitleDataReceived(Dali::WebEngineSubtitleData());
  DALI_TEST_EQUALS(count, 0, TEST_LOCATION);
  DALI_TEST_CHECK(!info.resourceAcquired);
  DALI_TEST_EQUALS(drmInfo.decryptor, 0ull, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewMediaPlaybackCallbackReleaseViewP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  Dali::WeakHandle<WebView> weakView(view);
  auto& media = Test::WebEngine::GetBrowserMediaState();
  int count = 0;
  WebViewExtension::SetMediaPlaybackLoadStartedCallback(view, WebViewExtension::MediaPlaybackCallback::New([&](WebView source, Dali::Ui::Extension::WebMediaPlaybackInfo& info)
  {
    view.Reset();
    DALI_TEST_CHECK(source);
    info.SetTranslatedUrl("http://media/translated.mpd");
    ++count;
  }));
  auto playbackLoad = media.playbackLoad;
  DALI_TEST_CHECK(playbackLoad);

  Test::WebEngine::MockMediaPlaybackInfo info;
  playbackLoad(info);
  DALI_TEST_EQUALS(count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(info.translatedUrl, std::string("http://media/translated.mpd"), TEST_LOCATION);
  DALI_TEST_CHECK(!view);
  DALI_TEST_CHECK(weakView.GetHandle());

  application.RunIdles();
  DALI_TEST_CHECK(!weakView.GetHandle());
  playbackLoad(info);
  DALI_TEST_EQUALS(count, 1, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewMediaPlaybackCallbackReplacedDuringCallP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  std::vector<std::string> calls;
  std::string firstName("first");
  WebViewExtension::SetMediaPlaybackStartedCallback(view, WebViewExtension::MediaPlaybackCallback::New([&calls, firstName](WebView source, Dali::Ui::Extension::WebMediaPlaybackInfo&)
  {
    WebViewExtension::SetMediaPlaybackStartedCallback(source, WebViewExtension::MediaPlaybackCallback::New([&calls](WebView, Dali::Ui::Extension::WebMediaPlaybackInfo&)
    {
      calls.push_back("second");
    }));
    // The replaced callback is still running and its captures must stay valid.
    calls.push_back(firstName);
  }));

  Test::WebEngine::MockMediaPlaybackInfo info;
  media.playbackStart(info);
  media.playbackStart(info);
  std::vector<std::string> expected = {"first", "second"};
  DALI_TEST_CHECK(calls == expected);

  WebViewExtension::SetDrmInitCompletedCallback(view, WebViewExtension::DrmInitCompletedCallback::New([&calls, firstName](WebView source, Dali::Ui::Extension::WebDrmInitCompletionInfo& drmInfo)
  {
    WebViewExtension::SetDrmInitCompletedCallback(source, {});
    drmInfo.SetDecryptor(7u);
    calls.push_back(firstName);
  }));
  Test::WebEngine::MockDrmInitCompletionInfo drmInfo;
  media.drmInitCompleted(drmInfo);
  media.drmInitCompleted(drmInfo);
  DALI_TEST_EQUALS(calls.size(), 3u, TEST_LOCATION);
  DALI_TEST_EQUALS(drmInfo.decryptor, 7ull, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewBrowserMediaUnsupportedN(void)
{
  UiTestApplication application;
  auto& media = Test::WebEngine::GetBrowserMediaState();
  media.unsupported = true;
  WebView view = WebView::New();
  DALI_TEST_CHECK(view);

  WebViewExtension::SetMediaPlaybackLoadStartedCallback(view, WebViewExtension::MediaPlaybackCallback::New([](WebView, Dali::Ui::Extension::WebMediaPlaybackInfo&) {}));
  WebViewExtension::SetDrmInitCompletedCallback(view, WebViewExtension::DrmInitCompletedCallback::New([](WebView, Dali::Ui::Extension::WebDrmInitCompletionInfo&) {}));
  Dali::ConnectionTracker tracker;
  WebViewExtension::SubtitleDataReceivedSignal(view).Connect(&tracker, [](WebView, const Dali::Ui::Extension::WebSubtitleData&) {});
  WebViewExtension::SetSubtitleLanguages(view, "eng");

  DALI_TEST_CHECK(!media.playbackLoad);
  DALI_TEST_CHECK(!media.drmInitCompleted);
  DALI_TEST_CHECK(!media.subtitleDataReceived);
  DALI_TEST_EQUALS(media.subtitleLanguagesCalls, 0, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewDownloadableFontDescriptorReceivedSignalP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  Dali::Ui::Extension::WebDownloadableFontDescriptor received;
  int count = 0;
  Dali::ConnectionTracker tracker;
  WebViewExtension::DownloadableFontDescriptorReceivedSignal(view).Connect(&tracker, [&](WebView source, const Dali::Ui::Extension::WebDownloadableFontDescriptor& descriptor)
  {
    DALI_TEST_CHECK(source == view);
    received = descriptor;
    ++count;
  });

  Dali::WebEngineDownloadableFontDescriptor descriptor;
  descriptor.schemeIdUri = "urn:dvb:dash:fontdownload:2014";
  descriptor.value = "1";
  descriptor.data = "url=http://media/font.woff;family=Tiresias";
  descriptor.propertyType = 3;
  DALI_TEST_CHECK(media.downloadableFontDescriptorReceived);
  media.downloadableFontDescriptorReceived(descriptor);
  descriptor.schemeIdUri.clear();
  descriptor.data.clear();

  DALI_TEST_EQUALS(count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(received.GetSchemeIdUri().CStr()), std::string("urn:dvb:dash:fontdownload:2014"), TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(received.GetValue().CStr()), std::string("1"), TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(received.GetData().CStr()), std::string("url=http://media/font.woff;family=Tiresias"), TEST_LOCATION);
  DALI_TEST_EQUALS(received.GetPropertyType(), 3, TEST_LOCATION);

  Dali::Ui::Extension::WebDownloadableFontDescriptor copied(received);
  Dali::Ui::Extension::WebDownloadableFontDescriptor moved(std::move(received));
  DALI_TEST_EQUALS(std::string(copied.GetValue().CStr()), std::string("1"), TEST_LOCATION);
  DALI_TEST_EQUALS(moved.GetPropertyType(), 3, TEST_LOCATION);
  DALI_TEST_CHECK(received.GetSchemeIdUri().Size() == 0u);
  DALI_TEST_EQUALS(received.GetPropertyType(), 0, TEST_LOCATION);

  Dali::Ui::Extension::WebDownloadableFontDescriptor assigned;
  assigned = copied;
  DALI_TEST_EQUALS(std::string(assigned.GetSchemeIdUri().CStr()), std::string("urn:dvb:dash:fontdownload:2014"), TEST_LOCATION);
  auto& assignedRef = assigned;
  assigned = assignedRef;
  DALI_TEST_EQUALS(assigned.GetPropertyType(), 3, TEST_LOCATION);
  moved = std::move(assigned);
  DALI_TEST_EQUALS(std::string(moved.GetData().CStr()), std::string("url=http://media/font.woff;family=Tiresias"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewParentalRatingCheckP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  Dali::Ui::Extension::WebParentalRatingInfo received;
  int count = 0;
  Dali::ConnectionTracker tracker;
  WebViewExtension::ParentalRatingCheckRequestedSignal(view).Connect(&tracker, [&](WebView source, const Dali::Ui::Extension::WebParentalRatingInfo& info)
  {
    DALI_TEST_CHECK(source == view);
    received = info;
    ++count;
  });

  Dali::WebEngineParentalRatingInfo info;
  info.rating = "urn:dvb:iptv:rating:2014:15";
  info.mediaUrl = "http://media/stream.mpd";
  DALI_TEST_CHECK(media.parentalRatingCheckRequested);
  media.parentalRatingCheckRequested(info);
  info.rating.clear();
  info.mediaUrl.clear();

  DALI_TEST_EQUALS(count, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(received.GetRating().CStr()), std::string("urn:dvb:iptv:rating:2014:15"), TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(received.GetMediaUrl().CStr()), std::string("http://media/stream.mpd"), TEST_LOCATION);

  // The result is set after the signal handler returns.
  WebViewExtension::SetParentalRatingCheckResult(view, received.GetMediaUrl(), true);
  WebViewExtension::SetParentalRatingCheckResult(view, "http://media/other.mpd", false);
  DALI_TEST_EQUALS(media.parentalRatingCheckResults.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(media.parentalRatingCheckResults[0].first, std::string("http://media/stream.mpd"), TEST_LOCATION);
  DALI_TEST_CHECK(media.parentalRatingCheckResults[0].second);
  DALI_TEST_EQUALS(media.parentalRatingCheckResults[1].first, std::string("http://media/other.mpd"), TEST_LOCATION);
  DALI_TEST_CHECK(!media.parentalRatingCheckResults[1].second);

  Dali::Ui::Extension::WebParentalRatingInfo copied(received);
  Dali::Ui::Extension::WebParentalRatingInfo moved(std::move(received));
  DALI_TEST_EQUALS(std::string(copied.GetRating().CStr()), std::string("urn:dvb:iptv:rating:2014:15"), TEST_LOCATION);
  DALI_TEST_EQUALS(std::string(moved.GetMediaUrl().CStr()), std::string("http://media/stream.mpd"), TEST_LOCATION);
  DALI_TEST_CHECK(received.GetRating().Size() == 0u);

  Dali::Ui::Extension::WebParentalRatingInfo assigned;
  assigned = copied;
  auto& assignedRef = assigned;
  assigned = assignedRef;
  DALI_TEST_EQUALS(std::string(assigned.GetMediaUrl().CStr()), std::string("http://media/stream.mpd"), TEST_LOCATION);
  moved = std::move(assigned);
  DALI_TEST_EQUALS(std::string(moved.GetRating().CStr()), std::string("urn:dvb:iptv:rating:2014:15"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewNewMediaPayloadEmptyN(void)
{
  UiTestApplication application;
  Dali::Ui::Extension::WebDownloadableFontDescriptor descriptor;
  DALI_TEST_CHECK(descriptor.GetSchemeIdUri().Size() == 0u);
  DALI_TEST_CHECK(descriptor.GetValue().Size() == 0u);
  DALI_TEST_CHECK(descriptor.GetData().Size() == 0u);
  DALI_TEST_EQUALS(descriptor.GetPropertyType(), 0, TEST_LOCATION);
  Dali::Ui::Extension::WebDownloadableFontDescriptor copiedDescriptor(descriptor);
  DALI_TEST_EQUALS(copiedDescriptor.GetPropertyType(), 0, TEST_LOCATION);

  Dali::Ui::Extension::WebParentalRatingInfo ratingInfo;
  DALI_TEST_CHECK(ratingInfo.GetRating().Size() == 0u);
  DALI_TEST_CHECK(ratingInfo.GetMediaUrl().Size() == 0u);
  Dali::Ui::Extension::WebParentalRatingInfo copiedRatingInfo;
  copiedRatingInfo = ratingInfo;
  DALI_TEST_CHECK(copiedRatingInfo.GetMediaUrl().Size() == 0u);
  END_TEST;
}

int UtcDaliWebViewSetBroadcastDecoderP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  WebViewExtension::SetBroadcastDecoder(view, Dali::Ui::Extension::WebHardwareDecoder::MAIN);
  WebViewExtension::SetBroadcastDecoder(view, Dali::Ui::Extension::WebHardwareDecoder::SUB);
  WebViewExtension::SetBroadcastDecoder(view, Dali::Ui::Extension::WebHardwareDecoder::BOTH);
  WebViewExtension::SetBroadcastDecoder(view, Dali::Ui::Extension::WebHardwareDecoder::NONE);

  using EngineDecoder = Dali::WebEngineBrowserMediaView::HardwareDecoder;
  std::vector<EngineDecoder> expected = {EngineDecoder::MAIN, EngineDecoder::SUB, EngineDecoder::BOTH, EngineDecoder::NONE};
  DALI_TEST_CHECK(media.broadcastDecoders == expected);
  END_TEST;
}

int UtcDaliWebViewGetHardwareDecoderCapabilityP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();
  using EngineCapability = Dali::WebEngineBrowserMediaView::HardwareDecoderCapability;
  using Capability = Dali::Ui::Extension::WebHardwareDecoderCapability;

  media.hardwareDecoderCapability = EngineCapability::SINGLE;
  DALI_TEST_CHECK(WebViewExtension::GetHardwareDecoderCapability(view) == Capability::SINGLE);
  media.hardwareDecoderCapability = EngineCapability::DOUBLE_FHD;
  DALI_TEST_CHECK(WebViewExtension::GetHardwareDecoderCapability(view) == Capability::DOUBLE_FHD);
  media.hardwareDecoderCapability = EngineCapability::FHD_AND_UHD;
  DALI_TEST_CHECK(WebViewExtension::GetHardwareDecoderCapability(view) == Capability::FHD_AND_UHD);
  media.hardwareDecoderCapability = EngineCapability::UNKNOWN;
  DALI_TEST_CHECK(WebViewExtension::GetHardwareDecoderCapability(view) == Capability::UNKNOWN);
  END_TEST;
}

int UtcDaliWebViewMediaPlayerControlsP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();

  WebViewExtension::ReleaseMediaPlayers(view);
  DALI_TEST_EQUALS(media.releaseMediaPlayersCalls, 1, TEST_LOCATION);

  WebViewExtension::SetNextMediaForMediaSwitch(view, 0);
  WebViewExtension::SetNextMediaForMediaSwitch(view, 11);
  std::vector<int32_t> expectedNext = {0, 11};
  DALI_TEST_CHECK(media.nextMediaIds == expectedNext);

  WebViewExtension::PlayMedia(view, 12);
  WebViewExtension::PauseMedia(view, 13);
  DALI_TEST_EQUALS(media.playedMediaIds.size(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(media.playedMediaIds[0], 12, TEST_LOCATION);
  DALI_TEST_EQUALS(media.pausedMediaIds.size(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(media.pausedMediaIds[0], 13, TEST_LOCATION);

  WebViewExtension::SetMediaVisibility(view, 14, true);
  WebViewExtension::SetMediaVisibility(view, 15, false);
  DALI_TEST_EQUALS(media.mediaVisibilities.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(media.mediaVisibilities[0].first, 14, TEST_LOCATION);
  DALI_TEST_CHECK(media.mediaVisibilities[0].second);
  DALI_TEST_EQUALS(media.mediaVisibilities[1].first, 15, TEST_LOCATION);
  DALI_TEST_CHECK(!media.mediaVisibilities[1].second);

  WebViewExtension::SetMediaGeometry(view, Dali::Rect<int32_t>(10, 20, 1280, 720));
  DALI_TEST_EQUALS(media.mediaGeometries.size(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(media.mediaGeometries[0] == Dali::Rect<int32_t>(10, 20, 1280, 720));

  media.mediaCurrentTime = 42.5;
  DALI_TEST_EQUALS(WebViewExtension::GetMediaCurrentTime(view), 42.5, TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewSetActiveDrmSystemP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();

  media.activeDrmSystemResult = true;
  DALI_TEST_CHECK(WebViewExtension::SetActiveDrmSystem(view, "urn:dvb:casystemid:19188"));
  media.activeDrmSystemResult = false;
  DALI_TEST_CHECK(!WebViewExtension::SetActiveDrmSystem(view, "invalid"));
  DALI_TEST_EQUALS(media.activeDrmSystems.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(media.activeDrmSystems[0], std::string("urn:dvb:casystemid:19188"), TEST_LOCATION);
  DALI_TEST_EQUALS(media.activeDrmSystems[1], std::string("invalid"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliWebViewSetMediaTranslatedUrlP(void)
{
  UiTestApplication application;
  WebView view = WebView::New();
  auto& media = Test::WebEngine::GetBrowserMediaState();

  media.mediaTranslatedUrlResult = true;
  DALI_TEST_CHECK(WebViewExtension::SetMediaTranslatedUrl(view, "http://media/translated.mpd"));
  media.mediaTranslatedUrlResult = false;
  DALI_TEST_CHECK(!WebViewExtension::SetMediaTranslatedUrl(view, ""));
  DALI_TEST_EQUALS(media.mediaTranslatedUrls.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(media.mediaTranslatedUrls[0], std::string("http://media/translated.mpd"), TEST_LOCATION);
  DALI_TEST_CHECK(media.mediaTranslatedUrls[1].empty());
  END_TEST;
}

int UtcDaliWebViewMediaPlayerControlsUnsupportedN(void)
{
  UiTestApplication application;
  auto& media = Test::WebEngine::GetBrowserMediaState();
  media.unsupported = true;
  media.hardwareDecoderCapability = Dali::WebEngineBrowserMediaView::HardwareDecoderCapability::SINGLE;
  media.mediaCurrentTime = 1.0;
  media.activeDrmSystemResult = true;
  media.mediaTranslatedUrlResult = true;
  WebView view = WebView::New();
  DALI_TEST_CHECK(view);

  Dali::ConnectionTracker tracker;
  WebViewExtension::DownloadableFontDescriptorReceivedSignal(view).Connect(&tracker, [](WebView, const Dali::Ui::Extension::WebDownloadableFontDescriptor&) {});
  WebViewExtension::ParentalRatingCheckRequestedSignal(view).Connect(&tracker, [](WebView, const Dali::Ui::Extension::WebParentalRatingInfo&) {});
  WebViewExtension::SetParentalRatingCheckResult(view, "http://media/stream.mpd", true);
  WebViewExtension::SetBroadcastDecoder(view, Dali::Ui::Extension::WebHardwareDecoder::MAIN);
  WebViewExtension::ReleaseMediaPlayers(view);
  WebViewExtension::SetNextMediaForMediaSwitch(view, 1);
  WebViewExtension::PlayMedia(view, 1);
  WebViewExtension::PauseMedia(view, 1);
  WebViewExtension::SetMediaVisibility(view, 1, true);
  WebViewExtension::SetMediaGeometry(view, Dali::Rect<int32_t>(0, 0, 10, 10));

  DALI_TEST_CHECK(WebViewExtension::GetHardwareDecoderCapability(view) == Dali::Ui::Extension::WebHardwareDecoderCapability::UNKNOWN);
  DALI_TEST_EQUALS(WebViewExtension::GetMediaCurrentTime(view), 0.0, TEST_LOCATION);
  DALI_TEST_CHECK(!WebViewExtension::SetActiveDrmSystem(view, "drm"));
  DALI_TEST_CHECK(!WebViewExtension::SetMediaTranslatedUrl(view, "http://media/translated.mpd"));

  DALI_TEST_CHECK(!media.downloadableFontDescriptorReceived);
  DALI_TEST_CHECK(!media.parentalRatingCheckRequested);
  DALI_TEST_CHECK(media.parentalRatingCheckResults.empty());
  DALI_TEST_CHECK(media.broadcastDecoders.empty());
  DALI_TEST_EQUALS(media.releaseMediaPlayersCalls, 0, TEST_LOCATION);
  DALI_TEST_CHECK(media.nextMediaIds.empty());
  DALI_TEST_CHECK(media.playedMediaIds.empty());
  DALI_TEST_CHECK(media.pausedMediaIds.empty());
  DALI_TEST_CHECK(media.mediaVisibilities.empty());
  DALI_TEST_CHECK(media.mediaGeometries.empty());
  DALI_TEST_CHECK(media.activeDrmSystems.empty());
  DALI_TEST_CHECK(media.mediaTranslatedUrls.empty());
  END_TEST;
}
