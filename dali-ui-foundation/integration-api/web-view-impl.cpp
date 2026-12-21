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

// CLASS HEADER
#include "web-view-impl.h"

#include <dali-ui-foundation/integration-api/view-accessibility.h>
#include <dali-ui-foundation/integration-api/view-accessible.h>
#include <dali-ui-foundation/internal/web-browser-media-data.h>
#include <dali/devel-api/adaptor-framework/proxy-accessible.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-async-request.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-browser-controls.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-certificate.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-context.h>
#include <dali/integration-api/adaptor-framework/accessibility/accessibility-bridge.h>
#include <dali/integration-api/adaptor-framework/accessibility/accessibility-integ.h>
#include <dali/integration-api/adaptor-framework/web-engine-native-handle-provider.h>
#include <dali/integration-api/scene.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-console-message.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-policy-decision.h>
#include <dali/devel-api/object/property-map-devel.h>
#include <dali/devel-api/object/property-value-devel.h>
#include <dali/devel-api/object/type-registry-helper.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/debug.h>
#include <dali/public-api/adaptor-framework/native-image.h>
#include <dali/public-api/object/property-conditions.h>
#include <algorithm>
#include <functional>
#include <memory>
#include <mutex>

// INTERNAL INCLUDES
#include <dali-ui-foundation/extension-api/focus-manager.h>
#include <dali-ui-foundation/extension-api/view.h>
#include <dali-ui-foundation/integration-api/view-depth-index-ranges.h>
#include <dali-ui-foundation/integration-api/visual-factory/visual-factory.h>
#include <dali-ui-foundation/integration-api/visuals/color-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/image-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-actions-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/web-back-forward-list-impl.h>
#include <dali-ui-foundation/integration-api/web-profile-impl.h>
#include <dali-ui-foundation/integration-api/web-settings-impl.h>
#include <dali-ui-foundation/internal/views/view/view-data-impl.h>
#include <dali-ui-foundation/public-api/configuration/ui-config.h>
#include <dali-ui-foundation/public-api/image-loader/image-url-utils.h>
#include <dali-ui-foundation/public-api/image-loader/image-url.h>
#include <dali-ui-foundation/public-api/visuals/visual-types.h>

#if defined(_MSC_VER)
#include <dali/integration-api/scene.h>
#include <dali/public-api/events/point-state.h>

#include <dali-ui-foundation/internal/focus-manager/keyinput-focus-manager.h>
#include <dali-ui-foundation/public-api/views/view.h>
#endif

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration
{

namespace
{

class WebViewAccessible : public ViewAccessible
{
public:
  explicit WebViewAccessible(Dali::Actor self)
  : ViewAccessible(self)
  {
    mRemoteChild.SetParent(this);
    Dali::Integration::Accessibility::Bridge::EnabledSignal().Connect(this, &WebViewAccessible::RefreshChildren);
    Dali::Integration::Accessibility::Bridge::DisabledSignal().Connect(this, &WebViewAccessible::RefreshChildren);
  }

  void RefreshChildren()
  {
    mRemoteChild.SetAddress({});
    ViewAccessible::OnChildrenChanged();
  }

protected:
  void DoGetChildren(std::vector<Dali::Accessibility::Accessible*>& children) override
  {
    ViewAccessible::DoGetChildren(children);
    if(!Dali::Integration::Accessibility::IsUp())
    {
      return;
    }

    if(!mRemoteChild.GetAddress())
    {
      auto view = Ui::WebView::DownCast(Self());
      if(view)
      {
        auto address = static_cast<WebViewImpl&>(view.GetImplementation()).GetWebAccessibilityAddress();
        if(auto bridge = Dali::Integration::Accessibility::Bridge::GetCurrentBridge(); bridge && address)
        {
          bridge->EmbedSocket(GetAddress(), address);
          mRemoteChild.SetAddress(std::move(address));
        }
      }
    }
    if(mRemoteChild.GetAddress())
    {
      children.push_back(&mRemoteChild);
    }
  }

  Dali::Devel::Accessibility::Attributes GetAttributes() const override
  {
    auto attributes = ViewAccessible::GetAttributes();
    if(mRemoteChild.GetAddress())
    {
      attributes.insert_or_assign("child_bus", mRemoteChild.GetAddress().GetBus());
    }
    return attributes;
  }

private:
  Dali::Accessibility::ProxyAccessible mRemoteChild;
};

WebConsoleMessageLevel ToUiConsoleMessageLevel(Dali::WebEngineConsoleMessage::SeverityLevel level)
{
  using EngineLevel = Dali::WebEngineConsoleMessage::SeverityLevel;
  switch(level)
  {
    case EngineLevel::LOG:
      return WebConsoleMessageLevel::LOG;
    case EngineLevel::WARNING:
      return WebConsoleMessageLevel::WARNING;
    case EngineLevel::ERROR:
      return WebConsoleMessageLevel::ERROR;
    case EngineLevel::DEBUG:
      return WebConsoleMessageLevel::DEBUG;
    case EngineLevel::INFO:
      return WebConsoleMessageLevel::INFO;
    case EngineLevel::EMPTY:
      return WebConsoleMessageLevel::UNKNOWN;
  }
  return WebConsoleMessageLevel::UNKNOWN;
}

Ui::Extension::WebCertificateError ToCertificateError(int error)
{
  // Native certificate policy decision errors run from COMMON_NAME_INVALID (0) to VALIDITY_TOO_LONG (12).
  constexpr int lastKnownError = static_cast<int>(Ui::Extension::WebCertificateError::VALIDITY_TOO_LONG) - 1;
  if(error < 0 || error > lastKnownError)
  {
    return Ui::Extension::WebCertificateError::UNKNOWN;
  }
  return static_cast<Ui::Extension::WebCertificateError>(error + 1);
}

#if defined(DEBUG_ENABLED)
Debug::Filter* gWebViewLogFilter = Debug::Filter::New(Debug::Verbose, false, "LOG_WEB_VIEW");
#endif

std::mutex    gWebEngineTypeMutex;
WebEngineType gWebEngineType      = WebEngineType::CHROMIUM;
bool          gWebEngineTypeFixed = false;

// ---------------------------------------------------------------------------
// Type registration factory function
// ---------------------------------------------------------------------------

BaseHandle CreateWebView()
{
  return Ui::WebView::New();
}

// clang-format off
DALI_TYPE_REGISTRATION_BEGIN_FULL(Ui::WebView, Ui::Integration::WebViewImpl, Ui::View, CreateWebView)

DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "url",                     STRING,  URL                       )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "userAgent",               STRING,  USER_AGENT                )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "scrollPosition",          VECTOR2, SCROLL_POSITION           )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "scrollSize",              VECTOR2, SCROLL_SIZE               )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "contentSize",             VECTOR2, CONTENT_SIZE              )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "title",                   STRING,  TITLE                     )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "videoHoleEnabled",        BOOLEAN, VIDEO_HOLE_ENABLED        )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "mouseEventsEnabled",      BOOLEAN, MOUSE_EVENTS_ENABLED      )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "keyEventsEnabled",        BOOLEAN, KEY_EVENTS_ENABLED        )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "documentBackgroundColor", VECTOR4, DOCUMENT_BACKGROUND_COLOR )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "cursorEnabledByClient",   BOOLEAN, CURSOR_ENABLED_BY_CLIENT  )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "selectedText",            STRING,  SELECTED_TEXT             )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "pageZoomFactor",          FLOAT,   PAGE_ZOOM_FACTOR          )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "textZoomFactor",          FLOAT,   TEXT_ZOOM_FACTOR          )
DALI_PROPERTY_REGISTRATION(Ui::Integration, WebViewImpl, "loadProgressPercentage",  FLOAT,   LOAD_PROGRESS_PERCENTAGE  )

DALI_TYPE_REGISTRATION_END()
// clang-format on

// ---------------------------------------------------------------------------
// Visual property defaults
// ---------------------------------------------------------------------------

Dali::Property::Map CreateTransparentColorVisualProperties()
{
  Dali::Property::Map map;
  map.Insert(Dali::Ui::Integration::Visual::Property::TYPE, Dali::Ui::Integration::InternalVisualType::COLOR);
  map.Insert(Dali::Ui::Integration::Visual::Property::MIX_COLOR, Color::TRANSPARENT);
  return map;
}

const Dali::Property::Map TRANSPARENT_COLOR_VISUAL_PROPERTIES = CreateTransparentColorVisualProperties();

constexpr Vector4 FULL_TEXTURE_RECT(0.0f, 0.0f, 1.0f, 1.0f);

// ---------------------------------------------------------------------------
// Helper: calculate the exact texture ratio for partial-update pixel area
// ---------------------------------------------------------------------------
Vector2 CalculateTextureRatio(const Size& viewSize, uint32_t textureWidth, uint32_t textureHeight)
{
  float widthRatio  = (textureWidth == 0u) ? 1.0f : viewSize.width / static_cast<float>(textureWidth);
  float heightRatio = (textureHeight == 0u) ? 1.0f : viewSize.height / static_cast<float>(textureHeight);
  return Vector2(widthRatio, heightRatio);
}

// ---------------------------------------------------------------------------
// Helper: calculate screen display area from actor properties
// ---------------------------------------------------------------------------
BoundsInteger CalculateDisplayArea(Dali::Actor self)
{
  bool    positionUsesAnchorPoint = self.GetProperty<bool>(Actor::Property::POSITION_USES_PIVOT);
  Vector3 actorSize               = self.GetCurrentProperty<Vector3>(Actor::Property::SIZE) * self.GetCurrentProperty<Vector3>(Actor::Property::SCALE);
  Vector3 anchorOff               = actorSize * (positionUsesAnchorPoint ? self.GetCurrentProperty<Vector3>(Actor::Property::PIVOT) : Pivot::TOP_LEFT);
  Vector2 screenPos               = self.GetProperty<Vector2>(Actor::Property::SCREEN_POSITION);

  Dali::BoundsInteger area;
  area.x      = static_cast<int32_t>(screenPos.x - anchorOff.x);
  area.y      = static_cast<int32_t>(screenPos.y - anchorOff.y);
  area.width  = static_cast<int32_t>(actorSize.x);
  area.height = static_cast<int32_t>(actorSize.y);
  return area;
}

} // namespace

// ===========================================================================
// Construction & Destruction
// ===========================================================================

WebViewImpl::WebViewImpl()
: ViewImpl(),
  mVisual(),
  mWebViewSize(Vector2(1.0f, 1.0f)),
  mWebViewArea(0, 0, static_cast<int32_t>(mWebViewSize.width), static_cast<int32_t>(mWebViewSize.height)),
  mLastRenderedNativeImageWidth(0u),
  mLastRenderedNativeImageHeight(0u),
  mVisualChangeRequired(false),
  mVideoHoleEnabled(false),
  mMouseEventsEnabled(true),
  mKeyEventsEnabled(true)
{
  SetArrangePolicy(ArrangePolicy::ALWAYS);
  // The factory creates output using the selected engine and retained profile.
}

WebViewImpl::~WebViewImpl()
{
  mCallbackLifetime.reset();
  if(mDirectConnection)
  {
    mDirectConnection.Close();
  }
  else if(mWebEngine)
  {
    mWebEngine.Destroy();
  }
}

// ===========================================================================
// Factory methods
// ===========================================================================

WebViewImplPtr WebViewImpl::New()
{
  return New(Ui::WebView::RenderingMode::NATIVE_IMAGE);
}

WebViewImplPtr WebViewImpl::New(Ui::WebView::RenderingMode renderingMode)
{
  auto profile = WebProfileImpl::GetDefaultProfile();
  return profile ? New(profile, renderingMode) : WebViewImplPtr();
}

WebViewImplPtr WebViewImpl::New(const WebProfile& profile)
{
  return New(profile, Ui::WebView::RenderingMode::NATIVE_IMAGE);
}

WebViewImplPtr WebViewImpl::New(const WebProfile& profile, Ui::WebView::RenderingMode renderingMode)
{
  DALI_ASSERT_ALWAYS((renderingMode == Ui::WebView::RenderingMode::NATIVE_IMAGE || renderingMode == Ui::WebView::RenderingMode::DIRECT_RENDERING) && "Invalid web engine rendering mode");
  DALI_ASSERT_ALWAYS(profile && "WebView requires an initialized profile");
  if(!EnsureEngineType())
  {
    return {};
  }
  WebViewImplPtr impl(new WebViewImpl());
  impl->mWebProfile         = profile;
  impl->mWebEngine          = Dali::WebEngine::New(static_cast<int32_t>(gWebEngineType));
  const auto& engineProfile = GetImpl(profile).GetEngineProfile();
  const auto  width         = static_cast<uint32_t>(impl->mWebViewSize.width);
  const auto  height        = static_cast<uint32_t>(impl->mWebViewSize.height);
  if(renderingMode == Ui::WebView::RenderingMode::DIRECT_RENDERING)
  {
    impl->mDirectConnection = Dali::WebEngineRuntime::CreateDirectRenderingView(impl->mWebEngine, engineProfile, width, height);
    if(!impl->mDirectConnection)
    {
      DALI_LOG_ERROR("WebView: direct rendering is unsupported or initialization failed\n");
      return {};
    }
  }
  else if(!Dali::WebEngineRuntime::CreateView(impl->mWebEngine, engineProfile, width, height))
  {
    DALI_LOG_ERROR("WebView: native-image rendering initialization failed\n");
    return {};
  }
  return impl;
}

void WebViewImpl::SetWebEngineType(WebEngineType type)
{
  std::lock_guard<std::mutex> lock(gWebEngineTypeMutex);
  DALI_ASSERT_ALWAYS((!gWebEngineTypeFixed || type == gWebEngineType) && "Cannot change engine type after first web engine API use");
  DALI_ASSERT_ALWAYS(Dali::WebEngineRuntime::SelectType(static_cast<int32_t>(type)) && "Cannot change engine type after initialization or transfer arguments to the requested backend");
  gWebEngineType = type;
}

bool WebViewImpl::EnsureEngineType()
{
  DALI_ASSERT_ALWAYS(UiConfig::HasCurrent() && "UiConfig::Apply() must be called before using the web engine");
  std::lock_guard<std::mutex> lock(gWebEngineTypeMutex);
  // Type selection is fixed on first use, independently of native startup.
  // A failed backend operation must not reopen type selection either.
  gWebEngineTypeFixed = true;
  return Dali::WebEngineRuntime::SelectType(static_cast<int32_t>(gWebEngineType));
}

// ===========================================================================
// Property system
// ===========================================================================

void WebViewImpl::SetProperty(Dali::BaseObject* object, Dali::Property::Index index, const Dali::Property::Value& value)
{
  Ui::View view = Ui::View::DownCast(Dali::BaseHandle(object));
  if(!view)
  {
    return;
  }
  WebViewImpl& impl = static_cast<WebViewImpl&>(GetImpl(view));

  switch(index)
  {
    case Property::URL:
    {
      Dali::String url;
      if(value.Get(url))
      {
        impl.LoadUrl(url);
      }
      break;
    }
    case Property::USER_AGENT:
    {
      Dali::String agent;
      if(value.Get(agent))
      {
        impl.SetUserAgent(agent);
      }
      break;
    }
    case Property::SCROLL_POSITION:
    {
      Vector2 pos;
      if(value.Get(pos))
      {
        impl.SetScrollPosition(pos);
      }
      break;
    }
    case Property::VIDEO_HOLE_ENABLED:
    {
      bool enabled;
      if(value.Get(enabled))
      {
        impl.SetVideoHoleEnabled(enabled);
      }
      break;
    }
    case Property::MOUSE_EVENTS_ENABLED:
    {
      bool enabled;
      if(value.Get(enabled))
      {
        impl.SetMouseEventsEnabled(enabled);
      }
      break;
    }
    case Property::KEY_EVENTS_ENABLED:
    {
      bool enabled;
      if(value.Get(enabled))
      {
        impl.SetKeyEventsEnabled(enabled);
      }
      break;
    }
    case Property::DOCUMENT_BACKGROUND_COLOR:
    {
      Vector4 color;
      if(value.Get(color))
      {
        impl.SetDocumentBackgroundColor(color);
      }
      break;
    }
    case Property::CURSOR_ENABLED_BY_CLIENT:
    {
      bool enabled;
      if(value.Get(enabled))
      {
        impl.SetCursorEnabledByClient(enabled);
      }
      break;
    }
    case Property::PAGE_ZOOM_FACTOR:
    {
      float zoom;
      if(value.Get(zoom))
      {
        impl.SetPageZoomFactor(zoom);
      }
      break;
    }
    case Property::TEXT_ZOOM_FACTOR:
    {
      float zoom;
      if(value.Get(zoom))
      {
        impl.SetTextZoomFactor(zoom);
      }
      break;
    }
    default:
      break;
  }
}

Dali::Property::Value WebViewImpl::GetProperty(Dali::BaseObject* object, Dali::Property::Index index)
{
  Dali::Property::Value value;
  Ui::View              view = Ui::View::DownCast(Dali::BaseHandle(object));
  if(!view)
  {
    return value;
  }
  WebViewImpl& impl = static_cast<WebViewImpl&>(GetImpl(view));

  switch(index)
  {
    case Property::URL:
      value = impl.GetUrl();
      break;
    case Property::USER_AGENT:
      value = impl.GetUserAgent();
      break;
    case Property::SCROLL_POSITION:
      value = impl.GetScrollPosition();
      break;
    case Property::SCROLL_SIZE:
      value = impl.GetScrollSize();
      break;
    case Property::CONTENT_SIZE:
      value = impl.GetContentSize();
      break;
    case Property::TITLE:
      value = impl.GetTitle();
      break;
    case Property::VIDEO_HOLE_ENABLED:
      value = impl.mVideoHoleEnabled;
      break;
    case Property::MOUSE_EVENTS_ENABLED:
      value = impl.mMouseEventsEnabled;
      break;
    case Property::KEY_EVENTS_ENABLED:
      value = impl.mKeyEventsEnabled;
      break;
    case Property::SELECTED_TEXT:
      value = impl.GetSelectedText();
      break;
    case Property::PAGE_ZOOM_FACTOR:
      value = impl.GetPageZoomFactor();
      break;
    case Property::TEXT_ZOOM_FACTOR:
      value = impl.GetTextZoomFactor();
      break;
    case Property::LOAD_PROGRESS_PERCENTAGE:
      value = impl.GetLoadProgressPercentage();
      break;
    default:
      break;
  }
  return value;
}

// ===========================================================================
// ViewImpl overrides
// ===========================================================================

void WebViewImpl::OnInitialize()
{
  DALI_LOG_INFO(gWebViewLogFilter, Debug::Concise, "[WebViewImpl] OnInitialize()\n");

  ViewImpl::OnInitialize();
  ViewAccessibility::SetAccessibleObjectCreator(*this, [](Ui::View view) -> Ui::ViewAccessible*
  {
    return new WebViewAccessible(view);
  });

  Actor self = Self();
  if(auto* requests = dynamic_cast<Dali::WebEngineAsyncRequestContext*>(GetImpl(mWebProfile).GetEngineProfile()->GetContext()))
  {
    requests->SetRequestOrigin(mWebEngine.GetPlugin(), self.GetId());
  }

  // Make the view keyboard-focusable so it can receive key events.
  self.SetProperty(Actor::Property::FOCUSABLE, true);
  self.SetProperty(Actor::Property::FOCUS_ON_TOUCH, true);

  // --- Property notifications for display-area tracking ---
  // Fire when world position, size, or scale change by at least 1 unit / 0.1 scale step.
  mPositionUpdateNotification = self.AddPropertyNotification(Actor::Property::WORLD_POSITION, StepCondition(1.0f, 1.0f));
  mSizeUpdateNotification     = self.AddPropertyNotification(Actor::Property::SIZE, StepCondition(1.0f, 1.0f));
  mScaleUpdateNotification    = self.AddPropertyNotification(Actor::Property::WORLD_SCALE, StepCondition(0.1f, 1.0f));

  mPositionUpdateNotification.NotifySignal().Connect(this, &WebViewImpl::OnDisplayAreaUpdated);
  mSizeUpdateNotification.NotifySignal().Connect(this, &WebViewImpl::OnDisplayAreaUpdated);
  mScaleUpdateNotification.NotifySignal().Connect(this, &WebViewImpl::OnDisplayAreaUpdated);

  // --- Initial placeholder visual (transparent color) ---
  // This ensures the actor is renderable even before the first frame arrives.
  auto& viewData = Internal::ViewDataImpl::Get(*this);
  if(!mDirectConnection)
  {
    Ui::Integration::Visual::Base placeholderVisual = Ui::Integration::VisualFactory::Get().CreateVisual(TRANSPARENT_COLOR_VISUAL_PROPERTIES);
    if(placeholderVisual)
    {
      viewData.RegisterVisual(WebViewImpl::Property::URL, placeholderVisual);
    }
  }

  if(mDirectConnection)
  {
    auto renderer = mDirectConnection.GetRenderer();
    renderer.SetProperty(Renderer::Property::DEPTH_INDEX, Integration::DepthIndex::CONTENT);
    self.AddRenderer(renderer);
    mDirectConnection.SetCallbacks(GuardCallback([this]()
    {
      auto scene = Dali::Integration::Scene::Get(Self());
      if(scene)
      {
        scene.KeepRendering(0.0f);
      }
    }),
                                   GuardCallback([this]()
    {
      EmitFrameRendered();
    }));
  }

  // --- Bridge web-engine callbacks to public signals ---
  // The dali-adaptor WebEngine is callback-based (it exposes no signals of its own), so each
  // engine event is forwarded here to the matching WebView signal through an Emit* helper.
  if(IsWebEngineAvailable())
  {
    if(!mDirectConnection)
    {
      mWebEngine.RegisterFrameRenderedCallback(GuardCallback([this]()
      {
        OnFrameRendered();
      }));
    }

    mWebEngine.RegisterPageLoadStartedCallback(GuardCallback([this](const std::string& url)
    {
      EmitPageLoadStarted(ToDaliString(url));
    }));
    mWebEngine.RegisterPageLoadInProgressCallback(GuardCallback([this](const std::string& url)
    {
      EmitPageLoadInProgress(ToDaliString(url));
    }));
    mWebEngine.RegisterPageLoadFinishedCallback(GuardCallback([this](const std::string& url)
    {
      if(Dali::Integration::Accessibility::IsUp())
      {
        auto accessible = Dali::DynamicPointerCast<WebViewAccessible>(Dali::Accessibility::Accessible::GetOwningPtr(Self()));
        if(accessible)
        {
          accessible->RefreshChildren();
        }
      }
      EmitPageLoadFinished(ToDaliString(url));
    }));
    mWebEngine.RegisterPageLoadErrorCallback(GuardCallback([this](std::unique_ptr<Dali::WebEngineLoadError> error)
    {
      if(!error)
      {
        return;
      }
      const auto*          cancellation = dynamic_cast<const Dali::WebEngineLoadErrorCancellation*>(error.get());
      WebViewPageLoadError uiError(ToDaliString(error->GetUrl()),
                                   ToUiPageLoadErrorCode(error->GetCode()),
                                   ToDaliString(error->GetDescription()),
                                   ToUiPageLoadErrorType(error->GetType()),
                                   cancellation && cancellation->IsCancellation());
      EmitPageLoadError(uiError);
    }));
    if(auto* controls = dynamic_cast<Dali::WebEngineBrowserView*>(mWebEngine.GetPlugin()))
    {
      controls->SetCloseRequestedCallback(GuardCallbackDeferRelease([this]
      {
        mCloseRequestedSignal.Emit(Ui::WebView::DownCast(Self()));
      }));
      controls->SetImeOpenedCallback(GuardCallbackDeferRelease([this]
      {
        mImeOpenedSignal.Emit(Ui::WebView::DownCast(Self()));
      }));
      controls->SetImeClosedCallback(GuardCallbackDeferRelease([this]
      {
        mImeClosedSignal.Emit(Ui::WebView::DownCast(Self()));
      }));
    }
    if(auto* media = dynamic_cast<Dali::WebEngineBrowserMediaView*>(mWebEngine.GetPlugin()))
    {
      ConnectBrowserMediaCallbacks(*media);
    }

    mWebEngine.RegisterCertificateConfirmedCallback(GuardCallbackDeferRelease([this](std::unique_ptr<Dali::WebEngineCertificate> certificate)
    {
      auto callback = mCertificateConfirmationCallback;
      if(!callback || !certificate)
      {
        return;
      }

      Ui::Extension::WebCertificatePolicyDecision decision(
        certificate->IsFromMainFrame(),
        ToCertificateError(certificate->GetPolicyDecisionError()),
        Callback<void(bool)>::New([&certificate](bool allowed)
      { certificate->Allow(allowed); }));
      callback->Invoke(Ui::WebView::DownCast(Self()), decision);
    }));

    mWebEngine.RegisterResponsePolicyDecidedCallback(GuardCallbackDeferRelease([this](std::unique_ptr<Dali::WebEnginePolicyDecision> policy)
    {
      auto callback = mResponsePolicyCallback;
      if(!callback || !policy)
      {
        return;
      }
      const auto                statusCode = policy->GetResponseStatusCode();
      WebResponsePolicyDecision decision(
        ToDaliString(policy->GetUrl()),
        statusCode > 0 ? statusCode : -1,
        Callback<bool()>::New([&policy]
      { return policy->Use(); }),
        Callback<bool()>::New([&policy]
      { return policy->Ignore(); }));
      callback->Invoke(Ui::WebView::DownCast(Self()), decision);
    }));
    mWebEngine.RegisterConsoleMessageReceivedCallback(GuardCallbackDeferRelease([this](std::unique_ptr<Dali::WebEngineConsoleMessage> message)
    {
      if(!message || mConsoleMessageReceivedSignal.Empty())
      {
        return;
      }
      WebConsoleMessage snapshot(ToDaliString(message->GetText()),
                                 ToDaliString(message->GetSource()),
                                 message->GetLine(),
                                 ToUiConsoleMessageLevel(message->GetSeverityLevel()));
      mConsoleMessageReceivedSignal.Emit(Ui::WebView::DownCast(Self()), snapshot);
    }));
    mWebEngine.RegisterUrlChangedCallback(GuardCallback([this](const std::string& url)
    {
      EmitUrlChanged(ToDaliString(url));
    }));
    mWebEngine.RegisterScrollEdgeReachedCallback(GuardCallback([this](Dali::WebEnginePlugin::ScrollEdge edge)
    {
      EmitScrollEdgeReached(ToUiScrollEdge(edge));
    }));
    mWebEngine.RegisterOverScrolledCallback(GuardCallback([this](Dali::WebEnginePlugin::OverScrolled overScrolled)
    {
      EmitOverScrolled(ToUiOverScrolled(overScrolled));
    }));
    mWebEngine.RegisterFullscreenEnteredCallback(GuardCallback([this]()
    {
      EmitFullscreenEntered();
    }));
    mWebEngine.RegisterFullscreenExitedCallback(GuardCallback([this]()
    {
      EmitFullscreenExited();
    }));
    mWebEngine.RegisterTextFoundCallback(GuardCallback([this](uint32_t count)
    {
      EmitTextFound(count);
    }));
    mWebEngine.RegisterGeolocationPermissionCallback(GuardCallback([this](const std::string& host, const std::string& protocol) -> bool
    {
      return EmitGeolocationPermission(ToDaliString(host), ToDaliString(protocol));
    }));
    mWebEngine.RegisterWebProcessCrashedCallback(GuardCallback([this]()
    {
      EmitWebProcessCrashed();
    }));
  }
}

MeasuredSize WebViewImpl::OnMeasure(float widthConstraint, float heightConstraint)
{
  // widthConstraint/heightConstraint are visual sizes.
  // WebView fills whatever size the parent provides.
  // If constraints are unconstrained (INFINITY), fall back to mWebViewSize which is always in
  // visual units: initialized to stage size (visual at scale 1.0) and updated to the actor's
  // visual SIZE via SetDisplayArea after each OnArrange. No further scaling is needed.
  float w = std::isinf(widthConstraint) ? mWebViewSize.width : widthConstraint;
  float h = std::isinf(heightConstraint) ? mWebViewSize.height : heightConstraint;

  DALI_LOG_INFO(gWebViewLogFilter, Debug::Verbose, "[WebViewImpl] OnMeasure: constraint=(%.0f,%.0f) -> (%.0f,%.0f)\n",
                widthConstraint, heightConstraint, w, h);
  return MeasuredSize(w, h);
}

// ArrangePolicy::ALWAYS is required here and is set in the constructor. CalculateDisplayArea() reads
// Actor::Property::SCREEN_POSITION, a function of the whole ancestor chain, and
// SetDisplayArea() pushes it to a surface outside the actor tree
// (mWebEngine.UpdateDisplayArea). Neither input is in the arrange cache key, and an
// ancestor move invalidates nothing here, so serving this view a cached arrange would
// strand the web engine's surface at a stale offset. The WORLD_POSITION
// StepCondition(1.0f, 1.0f) notification is a coarse backstop, not an equivalent: it
// cannot see sub-pixel-per-frame drift.
// Pinned by UtcDaliArrangeCacheHitAlwaysFirstPartyLeavesNeverCacheP.
LayoutRect WebViewImpl::OnArrange(const LayoutRect& bounds)
{
  DALI_LOG_INFO(gWebViewLogFilter, Debug::Verbose, "[WebViewImpl] OnArrange: bounds=(x=%.0f,y=%.0f,w=%.0f,h=%.0f)\n",
                bounds.x, bounds.y, bounds.width, bounds.height);

  LayoutRect result = ViewImpl::OnArrange(bounds);

  // Recalculate and apply the new display area.
  auto displayArea = CalculateDisplayArea(Self());
  SetDisplayArea(displayArea);

  return result;
}

// ===========================================================================
// Internal rendering helpers
// ===========================================================================

void WebViewImpl::OnFrameRendered()
{
  // Notify listeners that the web engine produced a new frame.
  EmitFrameRendered();

  DALI_LOG_INFO(gWebViewLogFilter, Debug::Verbose, "[WebViewImpl] OnFrameRendered visualChangeReq=%d hasVisual=%d\n",
                static_cast<int>(mVisualChangeRequired), static_cast<int>(static_cast<bool>(mVisual)));

#if defined(_MSC_VER)
  // The web engine delivers frames asynchronously (via EventThreadCallback) rather than in
  // response to a scene change, so the DALi scene is not marked dirty and, under on-demand
  // rendering, no update/render cycle is scheduled - the freshly uploaded native-image texture
  // is never drawn until some unrelated event (e.g. a mouse click) wakes the pipeline. Request
  // a render for each incoming frame so web content appears (and keeps updating) on its own.
  Dali::Integration::Scene scene = Dali::Integration::Scene::Get(Self());
  if(scene)
  {
    scene.KeepRendering(0.0f);
  }
#endif

  // Only rebuild the visual when it hasn't been created yet or a size change occurred.
  if(!mVisualChangeRequired && mVisual)
  {
    return;
  }
  mVisualChangeRequired = false;

  if(!IsWebEngineAvailable())
  {
    return;
  }

  // A plugin rendering through a native image queue hands the queue over here,
  // so the visual acquires and releases its buffers on the render thread.
  auto nativeImagePtr = mWebEngine.GetNativeImageInterface();
  if(!nativeImagePtr)
  {
    DALI_LOG_ERROR("[WebViewImpl] GetNativeImageInterface() returned null\n");
    return;
  }

  mLastRenderedNativeImageWidth  = nativeImagePtr->GetWidth();
  mLastRenderedNativeImageHeight = nativeImagePtr->GetHeight();

  // Convert the native image into a URL understood by the ImageVisual.
  Dali::Texture nativeTexture = Dali::Texture::New(*nativeImagePtr);
  mNativeImageUrl             = Dali::Ui::ImageUrl::New(nativeTexture);

  Dali::Property::Map imageVisualMap;
  imageVisualMap.Insert(Dali::Ui::Integration::Visual::Property::TYPE, Dali::Ui::Integration::InternalVisualType::IMAGE);
  imageVisualMap.Insert(Dali::Ui::Integration::ImageVisual::Property::URL, mNativeImageUrl.GetUrl());
  imageVisualMap.Insert(Dali::Ui::Integration::ImageVisual::Property::PIXEL_AREA, FULL_TEXTURE_RECT);
  imageVisualMap.Insert(Dali::Ui::Integration::ImageVisual::Property::WRAP_MODE_U, static_cast<int>(WrapMode::CLAMP_TO_EDGE));
  imageVisualMap.Insert(Dali::Ui::Integration::ImageVisual::Property::WRAP_MODE_V, static_cast<int>(WrapMode::CLAMP_TO_EDGE));

  mVisual = Ui::Integration::VisualFactory::Get().CreateVisual(imageVisualMap);
#if defined(DEBUG_ENABLED)
  if(gWebViewLogFilter && gWebViewLogFilter->IsEnabledFor(Debug::General))
  {
    const Vector3 selfSize = Self().GetCurrentProperty<Vector3>(Dali::Actor::Property::SIZE);
    DALI_LOG_INFO(gWebViewLogFilter, Debug::General, "[WebViewImpl] created visual=%d nativeImage=%ux%u selfSize=%.0fx%.0f\n",
                  static_cast<int>(static_cast<bool>(mVisual)), mLastRenderedNativeImageWidth, mLastRenderedNativeImageHeight,
                  selfSize.width, selfSize.height);
  }
#endif
  if(mVisual)
  {
    auto& viewData = Internal::ViewDataImpl::Get(*this);
    // External textures do not necessarily request automatic fitting. Engine
    // frames arrive asynchronously, so initialize their control size explicitly.
    mVisual.SetTransformAndSize({}, mWebViewSize, Ui::Extension::View::GetEffectiveLayoutScale(*this));
    viewData.RegisterVisual(WebViewImpl::Property::URL, mVisual, Dali::Ui::Integration::DepthIndex::CONTENT);
    EnableBlendMode(!mVideoHoleEnabled);
  }
  else
  {
    DALI_LOG_ERROR("[WebViewImpl] OnFrameRendered: failed to create image visual\n");
  }
}

void WebViewImpl::OnDisplayAreaUpdated(Dali::PropertyNotification /*source*/)
{
  if(!IsWebEngineAvailable())
  {
    return;
  }
  auto displayArea = CalculateDisplayArea(Self());
  SetDisplayArea(displayArea);
}

void WebViewImpl::SetDisplayArea(const Dali::BoundsInteger& displayArea)
{
  Size displaySize(static_cast<float>(displayArea.width), static_cast<float>(displayArea.height));

  if(mWebViewSize != displaySize)
  {
    mWebViewSize = displaySize;
  }

  if(mWebViewArea != displayArea)
  {
    // A size/position change requires the visual to be re-created on the next frame.
    mVisualChangeRequired = true;

    DALI_LOG_INFO(gWebViewLogFilter, Debug::General, "[WebViewImpl] SetDisplayArea: (%d,%d)%dx%d -> (%d,%d)%dx%d\n",
                  mWebViewArea.x, mWebViewArea.y, mWebViewArea.width, mWebViewArea.height,
                  displayArea.x, displayArea.y, displayArea.width, displayArea.height);

    // Until the new frame arrives, adjust the existing visual's pixel area to avoid
    // showing the wrong portion of the old texture.
    if(mVisual && mLastRenderedNativeImageWidth > 0u && mLastRenderedNativeImageHeight > 0u)
    {
      const Vector2 textureRatio = CalculateTextureRatio(mWebViewSize,
                                                         mLastRenderedNativeImageWidth,
                                                         mLastRenderedNativeImageHeight);
      const Vector4 pixelArea(0.0f, 0.0f,
                              std::min(1.0f, textureRatio.x),
                              std::min(1.0f, textureRatio.y));
      const Vector2 transformSize(
        Dali::EqualsZero(textureRatio.x) ? 1.0f : std::min(1.0f, 1.0f / textureRatio.x),
        Dali::EqualsZero(textureRatio.y) ? 1.0f : std::min(1.0f, 1.0f / textureRatio.y));

      Dali::Property::Map updateMap;
      updateMap.Insert(Dali::Ui::Integration::ImageVisual::Property::PIXEL_AREA, pixelArea);
      updateMap.Insert(Dali::Ui::Integration::Visual::Property::TRANSFORM,
                       Dali::CreatePropertyMap({{Dali::Ui::Integration::Visual::Transform::Property::SIZE, transformSize}}));

      auto& viewData = Internal::ViewDataImpl::Get(*this);
      viewData.DoAction(WebViewImpl::Property::URL, Dali::Ui::Integration::Visual::Action::UPDATE_PROPERTY, updateMap);
    }

    mWebViewArea = displayArea;

    if(IsWebEngineAvailable())
    {
      mWebEngine.UpdateDisplayArea(mWebViewArea);
    }
  }
}

void WebViewImpl::EnableBlendMode(bool blend)
{
  Actor self = Self();
  if(self)
  {
    Renderer renderer = mDirectConnection ? mDirectConnection.GetRenderer() : (mVisual ? mVisual.GetRenderer() : Renderer{});
    if(renderer)
    {
      renderer.SetProperty(Renderer::Property::BLEND_MODE,
                           blend ? BlendMode::ON_WITHOUT_CULL : BlendMode::OFF);
    }
  }
}

Dali::Ui::ImageView WebViewImpl::CreateImageViewFromPixelData(Dali::PixelData pixelData)
{
  if(!pixelData)
  {
    return {};
  }
  Dali::Ui::ImageUrl imageUrl = Dali::Ui::ImageUrlUtils::GenerateUrl(pixelData);
  return Dali::Ui::ImageView::New(imageUrl.GetUrl());
}

// ===========================================================================
// Conversion helpers
// ===========================================================================

std::string WebViewImpl::ToStdString(const Dali::String& str)
{
  return std::string(str.CStr());
}

Dali::String WebViewImpl::ToDaliString(const std::string& str)
{
  return Dali::String(str.c_str());
}

WebViewScrollEdge WebViewImpl::ToUiScrollEdge(Dali::WebEnginePlugin::ScrollEdge edge)
{
  switch(edge)
  {
    case Dali::WebEnginePlugin::ScrollEdge::LEFT:
      return WebViewScrollEdge::LEFT;
    case Dali::WebEnginePlugin::ScrollEdge::RIGHT:
      return WebViewScrollEdge::RIGHT;
    case Dali::WebEnginePlugin::ScrollEdge::TOP:
      return WebViewScrollEdge::TOP;
    case Dali::WebEnginePlugin::ScrollEdge::BOTTOM:
      return WebViewScrollEdge::BOTTOM;
    default:
      return WebViewScrollEdge::BOTTOM;
  }
}

WebViewOverScrolled WebViewImpl::ToUiOverScrolled(Dali::WebEnginePlugin::OverScrolled overScrolled)
{
  switch(overScrolled)
  {
    case Dali::WebEnginePlugin::OverScrolled::LEFT:
      return WebViewOverScrolled::LEFT;
    case Dali::WebEnginePlugin::OverScrolled::RIGHT:
      return WebViewOverScrolled::RIGHT;
    case Dali::WebEnginePlugin::OverScrolled::TOP:
      return WebViewOverScrolled::TOP;
    case Dali::WebEnginePlugin::OverScrolled::BOTTOM:
      return WebViewOverScrolled::BOTTOM;
    default:
      return WebViewOverScrolled::BOTTOM;
  }
}

Dali::WebEnginePlugin::FindOption WebViewImpl::ToEngineFindOption(WebViewFindOption options)
{
  // Both enums have identical bit layout — cast directly.
  return static_cast<Dali::WebEnginePlugin::FindOption>(static_cast<uint32_t>(options));
}

WebViewPageLoadErrorCode WebViewImpl::ToUiPageLoadErrorCode(Dali::WebEngineLoadError::ErrorCode code)
{
  // WebViewPageLoadErrorCode mirrors WebEngineLoadError::ErrorCode value-for-value.
  return static_cast<WebViewPageLoadErrorCode>(static_cast<int>(code));
}

WebViewPageLoadErrorType WebViewImpl::ToUiPageLoadErrorType(Dali::WebEngineLoadError::ErrorType type)
{
  // WebViewPageLoadErrorType mirrors WebEngineLoadError::ErrorType value-for-value.
  return static_cast<WebViewPageLoadErrorType>(static_cast<int>(type));
}

// ===========================================================================
// URL & User Agent
// ===========================================================================

Dali::String WebViewImpl::GetUrl() const
{
  return IsWebEngineAvailable() ? ToDaliString(mWebEngine.GetUrl()) : Dali::String();
}

void WebViewImpl::SetUserAgent(const Dali::String& userAgent)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.SetUserAgent(ToStdString(userAgent));
  }
}

Dali::String WebViewImpl::GetUserAgent() const
{
  return IsWebEngineAvailable() ? ToDaliString(mWebEngine.GetUserAgent()) : Dali::String();
}

// ===========================================================================
// Page Loading
// ===========================================================================

void WebViewImpl::LoadUrl(const Dali::String& url)
{
  if(IsWebEngineAvailable())
  {
    DALI_LOG_INFO(gWebViewLogFilter, Debug::General, "[WebViewImpl] LoadUrl: %s\n", url.CStr());
    mWebEngine.LoadUrl(ToStdString(url));
  }
}

void WebViewImpl::LoadHtmlString(const Dali::String& htmlString)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.LoadHtmlString(ToStdString(htmlString));
  }
}

bool WebViewImpl::LoadHtmlStringOverrideCurrentEntry(const Dali::String& html, const Dali::String& basicUri, const Dali::String& unreachableUrl)
{
  return IsWebEngineAvailable() ? mWebEngine.LoadHtmlStringOverrideCurrentEntry(ToStdString(html), ToStdString(basicUri), ToStdString(unreachableUrl)) : false;
}

bool WebViewImpl::LoadContents(const int8_t* contents, uint32_t contentSize, const Dali::String& mimeType, const Dali::String& encoding, const Dali::String& baseUri)
{
  return IsWebEngineAvailable() ? mWebEngine.LoadContents(contents, contentSize, ToStdString(mimeType), ToStdString(encoding), ToStdString(baseUri)) : false;
}

void WebViewImpl::Reload()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.Reload();
  }
}

bool WebViewImpl::ReloadWithoutCache()
{
  return IsWebEngineAvailable() ? mWebEngine.ReloadWithoutCache() : false;
}

void WebViewImpl::StopLoading()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.StopLoading();
  }
}

void WebViewImpl::Suspend()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.Suspend();
  }
}

void WebViewImpl::Resume()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.Resume();
  }
}

void WebViewImpl::SuspendNetworkLoading()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.SuspendNetworkLoading();
  }
}

void WebViewImpl::ResumeNetworkLoading()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.ResumeNetworkLoading();
  }
}

float WebViewImpl::GetLoadProgressPercentage() const
{
  // The web engine reports progress as a 0.0-1.0 ratio; the public API contract is a
  // 0.0-100.0 percentage, so scale it here.
  return (IsWebEngineAvailable() && mWebEngine.GetPlugin()) ? mWebEngine.GetPlugin()->GetLoadProgressPercentage() * 100.0f : 0.0f;
}

// ===========================================================================
// Custom Headers
// ===========================================================================

bool WebViewImpl::AddCustomHeader(const Dali::String& name, const Dali::String& value)
{
  return IsWebEngineAvailable() ? mWebEngine.AddCustomHeader(ToStdString(name), ToStdString(value)) : false;
}

bool WebViewImpl::RemoveCustomHeader(const Dali::String& name)
{
  return IsWebEngineAvailable() ? mWebEngine.RemoveCustomHeader(ToStdString(name)) : false;
}

// ===========================================================================
// Scroll
// ===========================================================================

void WebViewImpl::SetScrollPosition(const Dali::Vector2& position)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.SetScrollPosition(static_cast<int32_t>(position.x), static_cast<int32_t>(position.y));
  }
}

Dali::Vector2 WebViewImpl::GetScrollPosition() const
{
  if(!IsWebEngineAvailable())
  {
    return Vector2::ZERO;
  }
  return mWebEngine.GetScrollPosition();
}

Dali::Vector2 WebViewImpl::GetScrollSize() const
{
  if(!IsWebEngineAvailable())
  {
    return Vector2::ZERO;
  }
  return mWebEngine.GetScrollSize();
}

Dali::Vector2 WebViewImpl::GetContentSize() const
{
  if(!IsWebEngineAvailable())
  {
    return Vector2::ZERO;
  }
  return mWebEngine.GetContentSize();
}

void WebViewImpl::ScrollBy(int32_t deltaX, int32_t deltaY)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.ScrollBy(deltaX, deltaY);
  }
}

bool WebViewImpl::ScrollEdgeBy(int32_t deltaX, int32_t deltaY)
{
  return IsWebEngineAvailable() ? mWebEngine.ScrollEdgeBy(deltaX, deltaY) : false;
}

// ===========================================================================
// Navigation
// ===========================================================================

bool WebViewImpl::CanGoForward() const
{
  // WebEngine::CanGoForward() is not declared const in dali-adaptor, but the query does not
  // modify observable state, so the const_cast keeps this public query const-correct.
  return IsWebEngineAvailable() && const_cast<Dali::WebEngine&>(mWebEngine).CanGoForward();
}

void WebViewImpl::GoForward()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.GoForward();
  }
}

bool WebViewImpl::CanGoBack() const
{
  // WebEngine::CanGoBack() is not declared const in dali-adaptor, but the query does not
  // modify observable state, so the const_cast keeps this public query const-correct.
  return IsWebEngineAvailable() && const_cast<Dali::WebEngine&>(mWebEngine).CanGoBack();
}

void WebViewImpl::GoBack()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.GoBack();
  }
}

void WebViewImpl::ClearHistory()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.ClearHistory();
  }
}

void WebViewImpl::ClearAllTilesResources()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.ClearAllTilesResources();
  }
}

void WebViewImpl::ClearCache()
{
  GetProfile().ClearCache();
}

void WebViewImpl::ClearCookies()
{
  GetProfile().GetCookieManager().ClearAllCookies();
}

void WebViewImpl::ExitFullscreen()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.ExitFullscreen();
  }
}

// ===========================================================================
// JavaScript
// ===========================================================================

void WebViewImpl::EvaluateJavaScript(const Dali::String& script)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.EvaluateJavaScript(ToStdString(script), nullptr);
  }
}

void WebViewImpl::EvaluateJavaScript(const Dali::String& script, Ui::WebView::JavaScriptCallback callback)
{
  if(!IsWebEngineAvailable())
  {
    return;
  }
  auto sharedCb = std::shared_ptr<CallbackBase>(callback.Release());
  mWebEngine.EvaluateJavaScript(ToStdString(script),
                                GuardCallback([sharedCb](const std::string& result)
  {
    Dali::String daliResult(result.c_str());
    CallbackBase::Execute<Dali::String>(*sharedCb, daliResult);
  }));
}

void WebViewImpl::AddJavaScriptMessageHandler(const Dali::String& exposedObjectName, Callback<void(const Dali::String& message)> callback)
{
  if(!IsWebEngineAvailable())
  {
    return;
  }
  auto sharedCb = std::shared_ptr<CallbackBase>(callback.Release());
  mWebEngine.AddJavaScriptMessageHandler(ToStdString(exposedObjectName),
                                         GuardCallback([sharedCb](const std::string& message)
  {
    Dali::String daliMsg(message.c_str());
    CallbackBase::Execute<Dali::String>(*sharedCb, daliMsg);
  }));
}

void WebViewImpl::AddJavaScriptMessageHandler(const Dali::String& exposedObjectName, Callback<void(const Dali::String& exposedObjectName, const Dali::String& message)> callback)
{
  if(!IsWebEngineAvailable())
  {
    return;
  }
  auto sharedCb = std::shared_ptr<CallbackBase>(callback.Release());
  mWebEngine.AddJavaScriptEntireMessageHandler(ToStdString(exposedObjectName),
                                               GuardCallback([sharedCb](const std::string& objectName, const std::string& message)
  {
    Dali::String daliObjectName(objectName.c_str());
    Dali::String daliMessage(message.c_str());
    CallbackBase::Execute<Dali::String, Dali::String>(*sharedCb, daliObjectName, daliMessage);
  }));
}

void WebViewImpl::RemoveJavaScriptMessageHandler(const Dali::String& exposedObjectName)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.RemoveJavaScriptMessageHandler(ToStdString(exposedObjectName));
  }
}

void WebViewImpl::RegisterJavaScriptAlertCallback(Ui::WebView::JavaScriptAlertCallback callback)
{
  if(!IsWebEngineAvailable())
  {
    return;
  }
  auto sharedCb            = std::shared_ptr<CallbackBase>(callback.Release());
  mJavaScriptAlertCallback = GuardCallback([sharedCb](const std::string& msg) -> bool
  {
    Dali::String daliMsg(msg.c_str());
    return CallbackBase::ExecuteReturn<bool, Dali::String>(*sharedCb, daliMsg);
  });
  mWebEngine.RegisterJavaScriptAlertCallback(mJavaScriptAlertCallback);
}

void WebViewImpl::JavaScriptAlertReply()
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.JavaScriptAlertReply();
  }
}

void WebViewImpl::RegisterJavaScriptConfirmCallback(Ui::WebView::JavaScriptConfirmCallback callback)
{
  if(!IsWebEngineAvailable())
  {
    return;
  }
  auto sharedCb              = std::shared_ptr<CallbackBase>(callback.Release());
  mJavaScriptConfirmCallback = GuardCallback([sharedCb](const std::string& msg) -> bool
  {
    Dali::String daliMsg(msg.c_str());
    return CallbackBase::ExecuteReturn<bool, Dali::String>(*sharedCb, daliMsg);
  });
  mWebEngine.RegisterJavaScriptConfirmCallback(mJavaScriptConfirmCallback);
}

void WebViewImpl::JavaScriptConfirmReply(bool confirmed)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.JavaScriptConfirmReply(confirmed);
  }
}

void WebViewImpl::RegisterJavaScriptPromptCallback(Ui::WebView::JavaScriptPromptCallback callback)
{
  if(!IsWebEngineAvailable())
  {
    return;
  }
  auto sharedCb             = std::shared_ptr<CallbackBase>(callback.Release());
  mJavaScriptPromptCallback = GuardCallback([sharedCb](const std::string& msg, const std::string& defVal) -> bool
  {
    Dali::String daliMsg(msg.c_str());
    Dali::String daliDef(defVal.c_str());
    return CallbackBase::ExecuteReturn<bool, Dali::String, Dali::String>(*sharedCb, daliMsg, daliDef);
  });
  mWebEngine.RegisterJavaScriptPromptCallback(mJavaScriptPromptCallback);
}

void WebViewImpl::JavaScriptPromptReply(const Dali::String& result)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.JavaScriptPromptReply(ToStdString(result));
  }
}

// ===========================================================================
// Scale & Zoom
// ===========================================================================

void WebViewImpl::SetScaleFactor(float scaleFactor, Dali::Vector2 point)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.SetScaleFactor(scaleFactor, point);
  }
}

float WebViewImpl::GetScaleFactor() const
{
  return IsWebEngineAvailable() ? mWebEngine.GetScaleFactor() : 1.0f;
}

bool WebViewImpl::IsWebEngineAvailable() const
{
  return mWebEngine && mWebProfile && GetImpl(mWebProfile).GetEngineProfile()->GetContext();
}

Dali::Any WebViewImpl::GetNativeHandle() const
{
  auto* provider = IsWebEngineAvailable() ? dynamic_cast<Dali::Integration::WebEngineNativeHandleProvider*>(mWebEngine.GetPlugin()) : nullptr;
  return provider ? provider->GetNativeHandle() : Dali::Any{};
}

WebProfile WebViewImpl::GetProfile() const
{
  return mWebProfile;
}

WebSettings WebViewImpl::GetSettings() const
{
  if(!mWebSettings)
  {
    WebSettingsImplPtr impl = WebSettingsImpl::New(mWebEngine, mWebProfile);
    mWebSettings            = WebSettings(*impl);
  }
  return mWebSettings;
}

WebBackForwardList WebViewImpl::GetBackForwardList() const
{
  if(!mWebBackForwardList)
  {
    WebBackForwardListImplPtr impl = WebBackForwardListImpl::New(mWebEngine, mWebProfile);
    mWebBackForwardList            = WebBackForwardList(*impl);
  }
  return mWebBackForwardList;
}

float WebViewImpl::GetPageZoomFactor() const
{
  return (IsWebEngineAvailable() && mWebEngine.GetPlugin()) ? mWebEngine.GetPlugin()->GetPageZoomFactor() : 1.0f;
}

void WebViewImpl::SetPageZoomFactor(float zoomFactor)
{
  if(IsWebEngineAvailable() && mWebEngine.GetPlugin())
  {
    mWebEngine.GetPlugin()->SetPageZoomFactor(zoomFactor);
  }
}

float WebViewImpl::GetTextZoomFactor() const
{
  return (IsWebEngineAvailable() && mWebEngine.GetPlugin()) ? mWebEngine.GetPlugin()->GetTextZoomFactor() : 1.0f;
}

void WebViewImpl::SetTextZoomFactor(float zoomFactor)
{
  if(IsWebEngineAvailable() && mWebEngine.GetPlugin())
  {
    mWebEngine.GetPlugin()->SetTextZoomFactor(zoomFactor);
  }
}

// ===========================================================================
// Screenshot
// ===========================================================================

Dali::Ui::ImageView WebViewImpl::GetScreenshot(Dali::BoundsInteger viewArea, float scaleFactor)
{
  if(!IsWebEngineAvailable())
  {
    return {};
  }
  Dali::PixelData pixelData = mWebEngine.GetScreenshot(viewArea, scaleFactor);
  return CreateImageViewFromPixelData(pixelData);
}

bool WebViewImpl::GetScreenshotAsynchronously(Dali::BoundsInteger viewArea, float scaleFactor, Ui::WebView::ScreenshotCapturedCallback callback)
{
  if(!IsWebEngineAvailable())
  {
    return false;
  }
  auto sharedCb              = std::shared_ptr<CallbackBase>(callback.Release());
  mPendingScreenshotCallback = GuardCallback([sharedCb](Dali::Ui::ImageView imageView)
  {
    CallbackBase::Execute<Dali::Ui::ImageView>(*sharedCb, imageView);
  });
  return mWebEngine.GetScreenshotAsynchronously(viewArea, scaleFactor,
                                                GuardCallback([this](Dali::PixelData pixelData)
  {
    if(mPendingScreenshotCallback)
    {
      auto pendingCallback       = std::move(mPendingScreenshotCallback);
      mPendingScreenshotCallback = nullptr;
      pendingCallback(CreateImageViewFromPixelData(pixelData));
    }
  }));
}

// ===========================================================================
// Page Info
// ===========================================================================

Dali::String WebViewImpl::GetTitle() const
{
  return IsWebEngineAvailable() ? ToDaliString(mWebEngine.GetTitle()) : Dali::String();
}

Dali::Ui::ImageView WebViewImpl::GetFavicon() const
{
  if(!IsWebEngineAvailable())
  {
    return {};
  }
  return CreateImageViewFromPixelData(mWebEngine.GetFavicon());
}

Dali::String WebViewImpl::GetSelectedText() const
{
  return (IsWebEngineAvailable() && mWebEngine.GetPlugin()) ? ToDaliString(mWebEngine.GetPlugin()->GetSelectedText()) : Dali::String();
}

void WebViewImpl::GetPlainTextAsynchronously(Ui::WebView::PlainTextCallback callback)
{
  if(!IsWebEngineAvailable())
  {
    return;
  }
  auto sharedCb = std::shared_ptr<CallbackBase>(callback.Release());
  mWebEngine.GetPlainTextAsynchronously(
    GuardCallback([sharedCb](const std::string& text)
  {
    Dali::String daliText(text.c_str());
    CallbackBase::Execute<Dali::String>(*sharedCb, daliText);
  }));
}

bool WebViewImpl::FindText(const Dali::String& text, WebViewFindOption options, uint32_t maxMatchCount)
{
  // dali-adaptor exposes find-and-highlight as HighlightText(); the match count arrives via the
  // text-found callback wired in OnInitialize(), which emits TextFoundSignal.
  return IsWebEngineAvailable() && mWebEngine.HighlightText(ToStdString(text), ToEngineFindOption(options), maxMatchCount);
}

// ===========================================================================
// Document Appearance
// ===========================================================================

void WebViewImpl::SetDocumentBackgroundColor(const Dali::Vector4& color)
{
  if(IsWebEngineAvailable() && mWebEngine.GetPlugin())
  {
    mWebEngine.GetPlugin()->SetDocumentBackgroundColor(color);
  }
}

void WebViewImpl::SetCursorEnabledByClient(bool enabled)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.EnableCursorByClient(enabled);
  }
}

// ===========================================================================
// Input & Video
// ===========================================================================

void WebViewImpl::SetMouseEventsEnabled(bool enabled)
{
  mMouseEventsEnabled = enabled;
  if(IsWebEngineAvailable())
  {
    mWebEngine.EnableMouseEvents(enabled);
  }
}

bool WebViewImpl::IsMouseEventsEnabled() const
{
  return mMouseEventsEnabled;
}

void WebViewImpl::SetKeyEventsEnabled(bool enabled)
{
  mKeyEventsEnabled = enabled;
  if(IsWebEngineAvailable())
  {
    mWebEngine.EnableKeyEvents(enabled);
  }
}

bool WebViewImpl::IsKeyEventsEnabled() const
{
  return mKeyEventsEnabled;
}

void WebViewImpl::FeedMouseWheel(bool yDirection, int step, int x, int y)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.FeedMouseWheel(yDirection, step, x, y);
  }
}

bool WebViewImpl::FeedKeyEvent(const KeyEvent& keyEvent)
{
  if(IsWebEngineAvailable())
  {
    return mWebEngine.SendKeyEvent(keyEvent);
  }
  return false;
}

bool WebViewImpl::FeedTouchEvent(const TouchEvent& touchEvent)
{
  if(IsWebEngineAvailable())
  {
    return mWebEngine.SendTouchEvent(touchEvent);
  }
  return false;
}

bool WebViewImpl::OnKeyEvent(const Dali::KeyEvent& event)
{
  if(mKeyEventsEnabled && IsWebEngineAvailable())
  {
    mWebEngine.SendKeyEvent(event);
  }
  // Preserve DALi key propagation. A native delivery result can be true
  // even when it does not report that the page consumed the event.
  return false;
}

void WebViewImpl::OnFocusChanged(bool focused)
{
  if(IsWebEngineAvailable())
  {
    mWebEngine.SetFocus(focused);
  }

  ViewImpl::OnFocusChanged(focused);
}

bool WebViewImpl::HasIntrinsicTouchHandling() const
{
  return true;
}

bool WebViewImpl::OnTouchEvent(const Dali::TouchEvent& touch)
{
  if(mMouseEventsEnabled && IsWebEngineAvailable())
  {
#if defined(DEBUG_ENABLED)
    if(gWebViewLogFilter && gWebViewLogFilter->IsEnabledFor(Debug::Verbose))
    {
      const Vector3 actorSize      = Self().GetCurrentProperty<Vector3>(Dali::Actor::Property::SIZE);
      const bool    hasPoint       = touch.GetPointCount() > 0;
      const Vector2 localPosition  = hasPoint ? touch.GetLocalPosition(0) : Vector2::ZERO;
      const Vector2 screenPosition = hasPoint ? touch.GetScreenPosition(0) : Vector2::ZERO;
      DALI_LOG_INFO(gWebViewLogFilter, Debug::Verbose, "[WebViewImpl] touch actorSize=%.0fx%.0f local=(%.0f,%.0f) screen=(%.0f,%.0f) lastImage=%ux%u\n",
                    actorSize.width, actorSize.height, localPosition.x, localPosition.y, screenPosition.x, screenPosition.y,
                    mLastRenderedNativeImageWidth, mLastRenderedNativeImageHeight);
    }
#endif
#if defined(_MSC_VER)
    // Clicking the page must also give it keyboard focus (like a real browser), otherwise
    // OnKeyEvent() never fires for this control and key events never reach the web engine.
    // Route key input focus here on press, mirroring InputEditorImpl's tap-to-focus.
    if(touch.GetPointCount() > 0 && touch.GetState(0) == Dali::PointState::DOWN)
    {
      Ui::View self = Ui::View::DownCast(Self());
      if(self && self.IsConnectedToScene())
      {
        Internal::KeyInputFocusManager::Get().SetFocus(self);
      }
      mWebEngine.SetFocus(true);
    }
#endif
    return mWebEngine.SendTouchEvent(touch);
  }
  return false;
}

void WebViewImpl::SetVideoHole(bool enabled, bool isWaylandWindow)
{
  mVideoHoleEnabled = enabled;
  EnableBlendMode(!mVideoHoleEnabled);
  if(IsWebEngineAvailable())
  {
    mWebEngine.SetVideoHole(mVideoHoleEnabled, isWaylandWindow);
  }
}

void WebViewImpl::SetVideoHoleEnabled(bool enabled)
{
  SetVideoHole(enabled, /*isWaylandWindow=*/true);
}

bool WebViewImpl::IsVideoHoleEnabled() const
{
  return mVideoHoleEnabled;
}

bool WebViewImpl::CheckVideoPlayingAsynchronously(Ui::WebView::VideoPlayingCallback callback)
{
  if(!IsWebEngineAvailable())
  {
    return false;
  }
  auto sharedCb = std::shared_ptr<CallbackBase>(callback.Release());
  return mWebEngine.CheckVideoPlayingAsynchronously(
    GuardCallback([sharedCb](bool isPlaying)
  {
    CallbackBase::Execute<bool>(*sharedCb, isPlaying);
  }));
}

// ===========================================================================
// Signal emission helpers
//
// Each helper bridges a web-engine callback to the matching public WebView signal.
// The signal's first argument is the emitting WebView handle, obtained from Self().
// Empty() is checked first so no handle is constructed when nothing is connected.
// ===========================================================================

void WebViewImpl::EmitPageLoadStarted(const Dali::String& url)
{
  if(mPageLoadStartedSignal.Empty()) return;
  mPageLoadStartedSignal.Emit(Ui::WebView::DownCast(Self()), url);
}

void WebViewImpl::EmitPageLoadInProgress(const Dali::String& url)
{
  if(mPageLoadInProgressSignal.Empty()) return;
  mPageLoadInProgressSignal.Emit(Ui::WebView::DownCast(Self()), url);
}

void WebViewImpl::EmitPageLoadFinished(const Dali::String& url)
{
  if(mPageLoadFinishedSignal.Empty()) return;
  mPageLoadFinishedSignal.Emit(Ui::WebView::DownCast(Self()), url);
}

void WebViewImpl::DeferViewReleaseIfLast(Dali::CustomActor view)
{
  if(view.GetBaseObject().ReferenceCount() == 1 && Dali::Adaptor::IsAvailable())
  {
    // Finish native event dispatch before destroying the engine's view.
    auto release = Dali::Callback<void()>::New([retainedView = std::move(view)]() mutable
    {
      retainedView.Reset();
    });
    Dali::Adaptor::Get().AddIdle(release.Release(), false);
  }
}

void WebViewImpl::SetCertificateConfirmationCallback(Ui::Extension::WebView::CertificateConfirmationCallback callback)
{
  mCertificateConfirmationCallback = callback ? std::make_shared<Ui::Extension::WebView::CertificateConfirmationCallback>(std::move(callback)) : nullptr;
}

Ui::Extension::WebView::CloseRequestedSignalType& WebViewImpl::CloseRequestedSignal()
{
  return mCloseRequestedSignal;
}

Ui::Extension::WebView::ImeOpenedSignalType& WebViewImpl::ImeOpenedSignal()
{
  return mImeOpenedSignal;
}

Ui::Extension::WebView::ImeClosedSignalType& WebViewImpl::ImeClosedSignal()
{
  return mImeClosedSignal;
}

bool WebViewImpl::RequestPageVisibility(Ui::Extension::WebView::PageVisibilityState state)
{
  auto* controls = IsWebEngineAvailable() ? dynamic_cast<Dali::WebEngineBrowserView*>(mWebEngine.GetPlugin()) : nullptr;
  if(!controls || !controls->RequestPageVisibility(static_cast<Dali::WebEngineBrowserView::PageVisibilityState>(state)))
  {
    return false;
  }

  // The engine drops its own focus while the page is hidden, and the key-input target
  // does not change, so OnFocusChanged() does not restore it.
  if(state == Ui::Extension::WebView::PageVisibilityState::VISIBLE && Ui::Extension::FocusManager::IsKeyInputTarget(Ui::View::DownCast(Self())))
  {
    mWebEngine.SetFocus(true);
  }
  return true;
}

void WebViewImpl::SetAtkUsageAllowed(bool allowed)
{
  if(auto* controls = IsWebEngineAvailable() ? dynamic_cast<Dali::WebEngineBrowserView*>(mWebEngine.GetPlugin()) : nullptr)
  {
    controls->SetAtkUsageAllowed(allowed);
  }
}

Dali::Devel::Accessibility::Address WebViewImpl::GetWebAccessibilityAddress()
{
  return IsWebEngineAvailable() ? mWebEngine.GetAccessibilityAddress() : Dali::Devel::Accessibility::Address{};
}

void WebViewImpl::ConnectBrowserMediaCallbacks(Dali::WebEngineBrowserMediaView& media)
{
  media.SetMediaPlaybackLoadStartedCallback(GuardCallbackDeferRelease([this](Dali::WebEngineMediaPlaybackInfo& info)
  {
    InvokeMediaPlaybackCallback(mMediaPlaybackLoadStartedCallback, info);
  }));
  media.SetMediaPlaybackVideoReadyCallback(GuardCallbackDeferRelease([this](Dali::WebEngineMediaPlaybackInfo& info)
  {
    InvokeMediaPlaybackCallback(mMediaPlaybackVideoReadyCallback, info);
  }));
  media.SetMediaPlaybackReadyCallback(GuardCallbackDeferRelease([this](Dali::WebEngineMediaPlaybackInfo& info)
  {
    InvokeMediaPlaybackCallback(mMediaPlaybackReadyCallback, info);
  }));
  media.SetMediaPlaybackStartedCallback(GuardCallbackDeferRelease([this](Dali::WebEngineMediaPlaybackInfo& info)
  {
    InvokeMediaPlaybackCallback(mMediaPlaybackStartedCallback, info);
  }));
  media.SetMediaPlaybackFinishedCallback(GuardCallbackDeferRelease([this](Dali::WebEngineMediaPlaybackInfo& info)
  {
    InvokeMediaPlaybackCallback(mMediaPlaybackFinishedCallback, info);
  }));
  media.SetMediaPlaybackStoppedCallback(GuardCallbackDeferRelease([this](Dali::WebEngineMediaPlaybackInfo& info)
  {
    InvokeMediaPlaybackCallback(mMediaPlaybackStoppedCallback, info);
  }));
  media.SetAudioTracksChangedCallback(GuardCallbackDeferRelease([this](const Dali::WebEngineAudioTracksInfo& info)
  {
    Ui::Extension::WebAudioTracksInfo tracksInfo(new Ui::Extension::WebAudioTracksInfo::Impl{info});
    mAudioTracksChangedSignal.Emit(Ui::WebView::DownCast(Self()), tracksInfo);
  }));
  media.SetDrmInitDataReceivedCallback(GuardCallbackDeferRelease([this](const Dali::WebEngineDrmInitData& data)
  {
    Ui::Extension::WebDrmInitData initData(new Ui::Extension::WebDrmInitData::Impl{data});
    mDrmInitDataReceivedSignal.Emit(Ui::WebView::DownCast(Self()), initData);
  }));
  media.SetDrmInitCompletedCallback(GuardCallbackDeferRelease([this](Dali::WebEngineDrmInitCompletionInfo& info)
  {
    auto callback = mDrmInitCompletedCallback;
    if(!callback)
    {
      return;
    }
    Ui::Extension::WebDrmInitCompletionInfo completeInfo(new Ui::Extension::WebDrmInitCompletionInfo::Impl{info});
    callback->Invoke(Ui::WebView::DownCast(Self()), completeInfo);
  }));
  media.SetDrmErrorCallback(GuardCallbackDeferRelease([this](const Dali::WebEngineDrmError& error)
  {
    Ui::Extension::WebDrmError drmError(new Ui::Extension::WebDrmError::Impl{error});
    mDrmErrorSignal.Emit(Ui::WebView::DownCast(Self()), drmError);
  }));
  media.SetMediaPlayerMessageReceivedCallback(GuardCallbackDeferRelease([this](const std::string& message)
  {
    mMediaPlayerMessageReceivedSignal.Emit(Ui::WebView::DownCast(Self()), ToDaliString(message));
  }));
  media.SetSubtitlePlaybackStartedCallback(GuardCallbackDeferRelease([this](const Dali::WebEngineSubtitleTrackInfo& info)
  {
    Ui::Extension::WebSubtitleTrackInfo trackInfo(new Ui::Extension::WebSubtitleTrackInfo::Impl{info});
    mSubtitlePlaybackStartedSignal.Emit(Ui::WebView::DownCast(Self()), trackInfo);
  }));
  media.SetSubtitlePlaybackPausedCallback(GuardCallbackDeferRelease([this]
  {
    mSubtitlePlaybackPausedSignal.Emit(Ui::WebView::DownCast(Self()));
  }));
  media.SetSubtitlePlaybackResumedCallback(GuardCallbackDeferRelease([this]
  {
    mSubtitlePlaybackResumedSignal.Emit(Ui::WebView::DownCast(Self()));
  }));
  media.SetSubtitlePlaybackStoppedCallback(GuardCallbackDeferRelease([this]
  {
    mSubtitlePlaybackStoppedSignal.Emit(Ui::WebView::DownCast(Self()));
  }));
  media.SetSubtitleVisibilityChangedCallback(GuardCallbackDeferRelease([this](bool visible)
  {
    mSubtitleVisibilityChangedSignal.Emit(Ui::WebView::DownCast(Self()), visible);
  }));
  media.SetSubtitleSeekStartedCallback(GuardCallbackDeferRelease([this](double seconds)
  {
    mSubtitleSeekStartedSignal.Emit(Ui::WebView::DownCast(Self()), seconds);
  }));
  media.SetSubtitleSeekCompletedCallback(GuardCallbackDeferRelease([this]
  {
    mSubtitleSeekCompletedSignal.Emit(Ui::WebView::DownCast(Self()));
  }));
  media.SetSubtitleDataReceivedCallback(GuardCallbackDeferRelease([this](const Dali::WebEngineSubtitleData& data)
  {
    Ui::Extension::WebSubtitleData subtitleData(new Ui::Extension::WebSubtitleData::Impl{data});
    mSubtitleDataReceivedSignal.Emit(Ui::WebView::DownCast(Self()), subtitleData);
  }));
  media.SetDownloadableFontDescriptorReceivedCallback(GuardCallbackDeferRelease([this](const Dali::WebEngineDownloadableFontDescriptor& data)
  {
    Ui::Extension::WebDownloadableFontDescriptor descriptor(new Ui::Extension::WebDownloadableFontDescriptor::Impl{data});
    mDownloadableFontDescriptorReceivedSignal.Emit(Ui::WebView::DownCast(Self()), descriptor);
  }));
  media.SetParentalRatingCheckRequestedCallback(GuardCallbackDeferRelease([this](const Dali::WebEngineParentalRatingInfo& data)
  {
    Ui::Extension::WebParentalRatingInfo ratingInfo(new Ui::Extension::WebParentalRatingInfo::Impl{data});
    mParentalRatingCheckRequestedSignal.Emit(Ui::WebView::DownCast(Self()), ratingInfo);
  }));
}

void WebViewImpl::InvokeMediaPlaybackCallback(std::shared_ptr<Ui::Extension::WebView::MediaPlaybackCallback> callback, Dali::WebEngineMediaPlaybackInfo& info)
{
  if(!callback)
  {
    return;
  }
  Ui::Extension::WebMediaPlaybackInfo playbackInfo(new Ui::Extension::WebMediaPlaybackInfo::Impl{info});
  callback->Invoke(Ui::WebView::DownCast(Self()), playbackInfo);
}

void WebViewImpl::SetMediaPlaybackLoadStartedCallback(Ui::Extension::WebView::MediaPlaybackCallback callback)
{
  mMediaPlaybackLoadStartedCallback = callback ? std::make_shared<Ui::Extension::WebView::MediaPlaybackCallback>(std::move(callback)) : nullptr;
}

void WebViewImpl::SetMediaPlaybackVideoReadyCallback(Ui::Extension::WebView::MediaPlaybackCallback callback)
{
  mMediaPlaybackVideoReadyCallback = callback ? std::make_shared<Ui::Extension::WebView::MediaPlaybackCallback>(std::move(callback)) : nullptr;
}

void WebViewImpl::SetMediaPlaybackReadyCallback(Ui::Extension::WebView::MediaPlaybackCallback callback)
{
  mMediaPlaybackReadyCallback = callback ? std::make_shared<Ui::Extension::WebView::MediaPlaybackCallback>(std::move(callback)) : nullptr;
}

void WebViewImpl::SetMediaPlaybackStartedCallback(Ui::Extension::WebView::MediaPlaybackCallback callback)
{
  mMediaPlaybackStartedCallback = callback ? std::make_shared<Ui::Extension::WebView::MediaPlaybackCallback>(std::move(callback)) : nullptr;
}

void WebViewImpl::SetMediaPlaybackFinishedCallback(Ui::Extension::WebView::MediaPlaybackCallback callback)
{
  mMediaPlaybackFinishedCallback = callback ? std::make_shared<Ui::Extension::WebView::MediaPlaybackCallback>(std::move(callback)) : nullptr;
}

void WebViewImpl::SetMediaPlaybackStoppedCallback(Ui::Extension::WebView::MediaPlaybackCallback callback)
{
  mMediaPlaybackStoppedCallback = callback ? std::make_shared<Ui::Extension::WebView::MediaPlaybackCallback>(std::move(callback)) : nullptr;
}

Ui::Extension::WebView::AudioTracksChangedSignalType& WebViewImpl::AudioTracksChangedSignal()
{
  return mAudioTracksChangedSignal;
}

Ui::Extension::WebView::DrmInitDataReceivedSignalType& WebViewImpl::DrmInitDataReceivedSignal()
{
  return mDrmInitDataReceivedSignal;
}

void WebViewImpl::SetDrmInitCompletedCallback(Ui::Extension::WebView::DrmInitCompletedCallback callback)
{
  mDrmInitCompletedCallback = callback ? std::make_shared<Ui::Extension::WebView::DrmInitCompletedCallback>(std::move(callback)) : nullptr;
}

Ui::Extension::WebView::DrmErrorSignalType& WebViewImpl::DrmErrorSignal()
{
  return mDrmErrorSignal;
}

Ui::Extension::WebView::MediaPlayerMessageReceivedSignalType& WebViewImpl::MediaPlayerMessageReceivedSignal()
{
  return mMediaPlayerMessageReceivedSignal;
}

Ui::Extension::WebView::SubtitlePlaybackStartedSignalType& WebViewImpl::SubtitlePlaybackStartedSignal()
{
  return mSubtitlePlaybackStartedSignal;
}

Ui::Extension::WebView::SubtitlePlaybackPausedSignalType& WebViewImpl::SubtitlePlaybackPausedSignal()
{
  return mSubtitlePlaybackPausedSignal;
}

Ui::Extension::WebView::SubtitlePlaybackResumedSignalType& WebViewImpl::SubtitlePlaybackResumedSignal()
{
  return mSubtitlePlaybackResumedSignal;
}

Ui::Extension::WebView::SubtitlePlaybackStoppedSignalType& WebViewImpl::SubtitlePlaybackStoppedSignal()
{
  return mSubtitlePlaybackStoppedSignal;
}

Ui::Extension::WebView::SubtitleVisibilityChangedSignalType& WebViewImpl::SubtitleVisibilityChangedSignal()
{
  return mSubtitleVisibilityChangedSignal;
}

Ui::Extension::WebView::SubtitleSeekStartedSignalType& WebViewImpl::SubtitleSeekStartedSignal()
{
  return mSubtitleSeekStartedSignal;
}

Ui::Extension::WebView::SubtitleSeekCompletedSignalType& WebViewImpl::SubtitleSeekCompletedSignal()
{
  return mSubtitleSeekCompletedSignal;
}

Ui::Extension::WebView::SubtitleDataReceivedSignalType& WebViewImpl::SubtitleDataReceivedSignal()
{
  return mSubtitleDataReceivedSignal;
}

void WebViewImpl::SetSubtitleLanguages(const Dali::String& languages)
{
  if(auto* media = GetBrowserMediaView())
  {
    media->SetSubtitleLanguages(ToStdString(languages));
  }
}

Ui::Extension::WebView::DownloadableFontDescriptorReceivedSignalType& WebViewImpl::DownloadableFontDescriptorReceivedSignal()
{
  return mDownloadableFontDescriptorReceivedSignal;
}

Ui::Extension::WebView::ParentalRatingCheckRequestedSignalType& WebViewImpl::ParentalRatingCheckRequestedSignal()
{
  return mParentalRatingCheckRequestedSignal;
}

void WebViewImpl::SetParentalRatingCheckResult(const Dali::String& mediaUrl, bool passed)
{
  if(auto* media = GetBrowserMediaView())
  {
    media->SetParentalRatingCheckResult(ToStdString(mediaUrl), passed);
  }
}

void WebViewImpl::SetBroadcastDecoder(Ui::Extension::WebHardwareDecoder decoder)
{
  auto* media = GetBrowserMediaView();
  if(!media)
  {
    return;
  }

  Dali::WebEngineBrowserMediaView::HardwareDecoder engineDecoder = Dali::WebEngineBrowserMediaView::HardwareDecoder::NONE;
  switch(decoder)
  {
    case Ui::Extension::WebHardwareDecoder::MAIN:
    {
      engineDecoder = Dali::WebEngineBrowserMediaView::HardwareDecoder::MAIN;
      break;
    }
    case Ui::Extension::WebHardwareDecoder::SUB:
    {
      engineDecoder = Dali::WebEngineBrowserMediaView::HardwareDecoder::SUB;
      break;
    }
    case Ui::Extension::WebHardwareDecoder::BOTH:
    {
      engineDecoder = Dali::WebEngineBrowserMediaView::HardwareDecoder::BOTH;
      break;
    }
    case Ui::Extension::WebHardwareDecoder::NONE:
    {
      break;
    }
  }
  media->SetBroadcastDecoder(engineDecoder);
}

Ui::Extension::WebHardwareDecoderCapability WebViewImpl::GetHardwareDecoderCapability()
{
  auto* media = GetBrowserMediaView();
  if(!media)
  {
    return Ui::Extension::WebHardwareDecoderCapability::UNKNOWN;
  }

  switch(media->GetHardwareDecoderCapability())
  {
    case Dali::WebEngineBrowserMediaView::HardwareDecoderCapability::UNKNOWN:
    {
      break;
    }
    case Dali::WebEngineBrowserMediaView::HardwareDecoderCapability::SINGLE:
    {
      return Ui::Extension::WebHardwareDecoderCapability::SINGLE;
    }
    case Dali::WebEngineBrowserMediaView::HardwareDecoderCapability::DOUBLE_FHD:
    {
      return Ui::Extension::WebHardwareDecoderCapability::DOUBLE_FHD;
    }
    case Dali::WebEngineBrowserMediaView::HardwareDecoderCapability::FHD_AND_UHD:
    {
      return Ui::Extension::WebHardwareDecoderCapability::FHD_AND_UHD;
    }
  }
  return Ui::Extension::WebHardwareDecoderCapability::UNKNOWN;
}

void WebViewImpl::ReleaseMediaPlayers()
{
  if(auto* media = GetBrowserMediaView())
  {
    media->ReleaseMediaPlayers();
  }
}

void WebViewImpl::SetNextMediaForMediaSwitch(int32_t mediaId)
{
  if(auto* media = GetBrowserMediaView())
  {
    media->SetNextMediaForMediaSwitch(mediaId);
  }
}

void WebViewImpl::PlayMedia(int32_t mediaId)
{
  if(auto* media = GetBrowserMediaView())
  {
    media->PlayMedia(mediaId);
  }
}

void WebViewImpl::PauseMedia(int32_t mediaId)
{
  if(auto* media = GetBrowserMediaView())
  {
    media->PauseMedia(mediaId);
  }
}

void WebViewImpl::SetMediaVisibility(int32_t mediaId, bool visible)
{
  if(auto* media = GetBrowserMediaView())
  {
    media->SetMediaVisibility(mediaId, visible);
  }
}

void WebViewImpl::SetMediaGeometry(const Dali::Rect<int32_t>& geometry)
{
  if(auto* media = GetBrowserMediaView())
  {
    media->SetMediaGeometry(geometry);
  }
}

double WebViewImpl::GetMediaCurrentTime()
{
  auto* media = GetBrowserMediaView();
  return media ? media->GetMediaCurrentTime() : 0.0;
}

bool WebViewImpl::SetActiveDrmSystem(const Dali::String& drmSystemId)
{
  auto* media = GetBrowserMediaView();
  return media && media->SetActiveDrmSystem(ToStdString(drmSystemId));
}

bool WebViewImpl::SetMediaTranslatedUrl(const Dali::String& url)
{
  auto* media = GetBrowserMediaView();
  return media && media->SetMediaTranslatedUrl(ToStdString(url));
}

Dali::WebEngineBrowserMediaView* WebViewImpl::GetBrowserMediaView()
{
  return IsWebEngineAvailable() ? dynamic_cast<Dali::WebEngineBrowserMediaView*>(mWebEngine.GetPlugin()) : nullptr;
}

void WebViewImpl::SetResponsePolicyCallback(Ui::WebView::ResponsePolicyCallback callback)
{
  mResponsePolicyCallback = callback ? std::make_shared<Ui::WebView::ResponsePolicyCallback>(std::move(callback)) : nullptr;
}

void WebViewImpl::EmitPageLoadError(const WebViewPageLoadError& error)
{
  if(mPageLoadErrorSignal.Empty()) return;
  mPageLoadErrorSignal.Emit(Ui::WebView::DownCast(Self()), error);
}

void WebViewImpl::EmitScrollEdgeReached(WebViewScrollEdge edge)
{
  if(mScrollEdgeReachedSignal.Empty()) return;
  mScrollEdgeReachedSignal.Emit(Ui::WebView::DownCast(Self()), edge);
}

void WebViewImpl::EmitOverScrolled(WebViewOverScrolled overScrolled)
{
  if(mOverScrolledSignal.Empty()) return;
  mOverScrolledSignal.Emit(Ui::WebView::DownCast(Self()), overScrolled);
}

void WebViewImpl::EmitUrlChanged(const Dali::String& url)
{
  if(mUrlChangedSignal.Empty()) return;
  mUrlChangedSignal.Emit(Ui::WebView::DownCast(Self()), url);
}

void WebViewImpl::EmitFrameRendered()
{
  if(mFrameRenderedSignal.Empty()) return;
  mFrameRenderedSignal.Emit(Ui::WebView::DownCast(Self()));
}

void WebViewImpl::EmitFullscreenEntered()
{
  if(mFullscreenEnteredSignal.Empty()) return;
  mFullscreenEnteredSignal.Emit(Ui::WebView::DownCast(Self()));
}

void WebViewImpl::EmitFullscreenExited()
{
  if(mFullscreenExitedSignal.Empty()) return;
  mFullscreenExitedSignal.Emit(Ui::WebView::DownCast(Self()));
}

void WebViewImpl::EmitTextFound(uint32_t count)
{
  if(mTextFoundSignal.Empty()) return;
  mTextFoundSignal.Emit(Ui::WebView::DownCast(Self()), count);
}

bool WebViewImpl::EmitGeolocationPermission(const Dali::String& host, const Dali::String& protocol)
{
  if(mGeolocationPermissionSignal.Empty()) return false;
  return mGeolocationPermissionSignal.Emit(Ui::WebView::DownCast(Self()), host, protocol);
}

void WebViewImpl::EmitWebProcessCrashed()
{
  if(mWebProcessCrashedSignal.Empty()) return;
  mWebProcessCrashedSignal.Emit(Ui::WebView::DownCast(Self()));
}

} // namespace Integration
} // namespace Ui
} //namespace DALI_NAMESPACE
