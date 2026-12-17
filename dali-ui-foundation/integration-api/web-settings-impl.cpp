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

#include <dali-ui-foundation/integration-api/web-profile-impl.h>
#include <dali-ui-foundation/integration-api/web-settings-impl.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-browser-controls.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-settings.h>
#include <utility>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration
{

WebSettingsImplPtr WebSettingsImpl::New(Dali::WebEngine webEngine, WebProfile profile)
{
  return new WebSettingsImpl(std::move(webEngine), profile);
}

WebSettingsImpl::WebSettingsImpl(Dali::WebEngine webEngine, WebProfile profile)
: mWebProfile(profile),
  mWebEngine(webEngine)
{
}

WebSettingsImpl::~WebSettingsImpl() = default;

Dali::WebEngine WebSettingsImpl::GetWebEngine() const
{
  auto profile = mWebProfile.GetHandle();
  return profile && GetImpl(profile).GetEngineProfile()->GetContext() ? mWebEngine.GetHandle() : Dali::WebEngine();
}

bool WebSettingsImpl::SetExtraFeatureValue(const Dali::String& feature, const Dali::String& value)
{
  Dali::WebEngine webEngine = GetWebEngine();
  if(!webEngine || !webEngine.GetPlugin())
  {
    return false;
  }

  return webEngine.GetSettings().SetExtraFeatureValue(feature.CStr(), value.CStr());
}

Dali::String WebSettingsImpl::GetExtraFeatureValue(const Dali::String& feature) const
{
  Dali::WebEngine webEngine = GetWebEngine();
  if(!webEngine || !webEngine.GetPlugin())
  {
    return Dali::String();
  }

  const std::string value = webEngine.GetSettings().GetExtraFeatureValue(feature.CStr());
  return Dali::String(value.c_str());
}

void WebSettingsImpl::SetSpatialNavigationEnabled(bool enabled)
{
  Dali::WebEngine webEngine = GetWebEngine();
  if(webEngine && webEngine.GetPlugin())
  {
    webEngine.GetSettings().EnableSpatialNavigation(enabled);
  }
}

uint32_t WebSettingsImpl::GetDefaultFontSize() const
{
  Dali::WebEngine webEngine = GetWebEngine();
  return (webEngine && webEngine.GetPlugin()) ? webEngine.GetSettings().GetDefaultFontSize() : 0u;
}

void WebSettingsImpl::SetDefaultFontSize(uint32_t defaultFontSize)
{
  Dali::WebEngine webEngine = GetWebEngine();
  if(webEngine && webEngine.GetPlugin())
  {
    webEngine.GetSettings().SetDefaultFontSize(defaultFontSize);
  }
}

void WebSettingsImpl::SetWebSecurityEnabled(bool enabled)
{
  Dali::WebEngine webEngine = GetWebEngine();
  if(webEngine && webEngine.GetPlugin())
  {
    webEngine.GetSettings().EnableWebSecurity(enabled);
  }
}

void WebSettingsImpl::SetExtraFeatureEnabled(const Dali::String& feature, bool enabled)
{
  Dali::WebEngine webEngine = GetWebEngine();
  if(webEngine && webEngine.GetPlugin())
  {
    webEngine.GetSettings().SetExtraFeature(feature.CStr(), enabled);
  }
}

bool WebSettingsImpl::IsExtraFeatureEnabled(const Dali::String& feature) const
{
  Dali::WebEngine webEngine = GetWebEngine();
  return (webEngine && webEngine.GetPlugin()) ? webEngine.GetSettings().IsExtraFeatureEnabled(feature.CStr()) : false;
}

Dali::WebEngineBrowserSettings* WebSettingsImpl::GetBrowserSettings() const
{
  Dali::WebEngine webEngine = GetWebEngine();
  return (webEngine && webEngine.GetPlugin()) ? dynamic_cast<Dali::WebEngineBrowserSettings*>(&webEngine.GetSettings()) : nullptr;
}

void WebSettingsImpl::SetSubtitleNotificationsEnabled(bool enabled)
{
  if(auto* browserSettings = GetBrowserSettings())
  {
    browserSettings->SetSubtitleNotificationsEnabled(enabled);
  }
}

void WebSettingsImpl::SetMediaPlaybackNotificationsEnabled(bool enabled)
{
  if(auto* browserSettings = GetBrowserSettings())
  {
    browserSettings->SetMediaPlaybackNotificationsEnabled(enabled);
  }
}

void WebSettingsImpl::SetSoftwareAudioDecodingEnabled(bool enabled)
{
  auto  engine   = GetWebEngine();
  auto* controls = engine ? dynamic_cast<Dali::WebEngineBrowserView*>(engine.GetPlugin()) : nullptr;
  if(controls)
  {
    controls->SetSoftwareAudioDecodingEnabled(enabled);
  }
}

void WebSettingsImpl::SetMousePointerSupportEnabled(bool enabled)
{
  auto  engine   = GetWebEngine();
  auto* controls = engine ? dynamic_cast<Dali::WebEngineBrowserView*>(engine.GetPlugin()) : nullptr;
  if(controls)
  {
    controls->SetMousePointerSupportEnabled(enabled);
  }
}

void WebSettingsImpl::SetAutomaticJavaScriptPopupsAllowed(bool allowed)
{
  Dali::WebEngine webEngine = GetWebEngine();
  if(webEngine && webEngine.GetPlugin())
  {
    webEngine.GetSettings().AllowScriptsOpenWindows(allowed);
  }
}

void WebSettingsImpl::SetDragDropEnabled(bool enabled)
{
  Dali::WebEngine webEngine = GetWebEngine();
  if(webEngine && webEngine.GetPlugin())
  {
    webEngine.GetSettings().EnableDragAndDrop(enabled);
  }
}

void WebSettingsImpl::SetDoNotTrackEnabled(bool enabled)
{
  Dali::WebEngine webEngine = GetWebEngine();
  if(webEngine && webEngine.GetPlugin())
  {
    webEngine.GetSettings().EnableDoNotTrack(enabled);
  }
}

} // namespace Integration
} // namespace Ui
} //namespace DALI_NAMESPACE
