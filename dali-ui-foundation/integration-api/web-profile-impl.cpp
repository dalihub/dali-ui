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

#include <dali-ui-foundation/integration-api/web-cookie-manager-impl.h>
#include <dali-ui-foundation/integration-api/web-profile-impl.h>
#include <dali-ui-foundation/integration-api/web-view-impl.h>
#include <dali-ui-foundation/internal/web-profile-registry.h>
#include <dali-ui-foundation/internal/web-request-cancellation-info-data.h>
#include <dali-ui-foundation/internal/web-request-data.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-browser-controls.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-context.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration
{

namespace
{
Internal::WebProfileRegistry& Profiles()
{
  static Internal::WebProfileRegistry profiles;
  return profiles;
}
} //namespace

bool WebProfileImpl::SetRequestInterceptedCallback(Extension::WebProfile::RequestInterceptedCallback callback)
{
  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread());
  auto* context = dynamic_cast<Dali::WebEngineAsyncRequestContext*>(mProfile->GetContext());
  if(!context) return false;
  Dali::WebEngineAsyncRequestContext::InterceptedCallback bridge;
  if(callback)
  {
    auto owned = std::make_shared<Extension::WebProfile::RequestInterceptedCallback>(std::move(callback));
    bridge     = [owned](Dali::WebEngineAsyncRequestPtr request)
    {
      Extension::WebRequest value(new Extension::WebRequest::Impl{std::move(request)});
      owned->Invoke(std::move(value));
    };
  }
  return context->SetRequestInterceptedCallback(std::move(bridge));
}

bool WebProfileImpl::SetRequestCancelledCallback(Extension::WebProfile::RequestCancelledCallback callback)
{
  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread());
  auto* context = dynamic_cast<Dali::WebEngineAsyncRequestContext*>(mProfile->GetContext());
  if(!context) return false;
  Dali::WebEngineAsyncRequestContext::CancelledCallback bridge;
  if(callback)
  {
    auto owned = std::make_shared<Extension::WebProfile::RequestCancelledCallback>(std::move(callback));
    bridge     = [owned](uint64_t id, uint32_t viewId, const std::string& url, const std::string& method, const Dali::Property::Map& headers)
    {
      Extension::WebRequestCancellationInfo info(new Extension::WebRequestCancellationInfo::Impl{id, viewId, Dali::String(url.c_str()), Dali::String(method.c_str()), headers});
      owned->Invoke(info);
    };
  }
  return context->SetRequestCancelledCallback(std::move(bridge));
}

void WebProfileImpl::SetApplicationType(Extension::WebProfile::ApplicationType type)
{
  auto* context = mProfile->GetContext();
  if(!context)
  {
    return;
  }

  using EngineType      = Dali::WebEngineContext::ApplicationType;
  EngineType engineType = EngineType::OTHER;
  switch(type)
  {
    case Extension::WebProfile::ApplicationType::WEB_BROWSER:
    {
      engineType = EngineType::WEB_BROWSER;
      break;
    }
    case Extension::WebProfile::ApplicationType::HBB_TV:
    {
      engineType = EngineType::HBB_TV;
      break;
    }
    case Extension::WebProfile::ApplicationType::WEB_RUNTIME:
    {
      engineType = EngineType::WEB_RUNTIME;
      break;
    }
    case Extension::WebProfile::ApplicationType::OTHER:
    {
      engineType = EngineType::OTHER;
      break;
    }
    case Extension::WebProfile::ApplicationType::HBB_TV_UPSTREAM:
    {
      engineType = EngineType::HBB_TV_UPSTREAM;
      break;
    }
  }
  context->SetApplicationType(engineType);
}

uint32_t WebProfileImpl::StartInspectorServer(uint32_t port)
{
  auto* context = dynamic_cast<Dali::WebEngineBrowserContext*>(mProfile->GetContext());
  return context ? context->StartInspectorServer(port) : 0u;
}

bool WebProfileImpl::StopInspectorServer()
{
  auto* context = dynamic_cast<Dali::WebEngineBrowserContext*>(mProfile->GetContext());
  return context && context->StopInspectorServer();
}

void WebProfileImpl::SetMimeOverrideCallback(Extension::WebProfile::MimeOverrideCallback callback)
{
  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread());
  auto* context = mProfile->GetContext();
  if(!context)
  {
    return;
  }

  Dali::WebEngineContext::WebEngineMimeOverriddenCallback bridge;
  if(callback)
  {
    auto                         owned = std::make_shared<Extension::WebProfile::MimeOverrideCallback>(std::move(callback));
    WebProfile                   self(*this);
    Dali::WeakHandle<WebProfile> weakProfile(self);
    bridge = [owned, weakProfile](const std::string& url, const std::string& mime, std::string& replacement)
    {
      auto profile = weakProfile.GetHandle();
      if(!profile)
      {
        return false;
      }

      Dali::String output;
      bool         overridden = owned->Invoke(Dali::String(url.c_str()), Dali::String(mime.c_str()), output);
      if(overridden)
      {
        replacement = output.CStr();
      }
      if(profile.GetBaseObject().ReferenceCount() == 1 && Dali::Adaptor::IsAvailable())
      {
        // Keep the native context alive until the engine returns from the callback.
        auto release = Dali::Callback<void()>::New([retainedProfile = std::move(profile)]() mutable
        {
          retainedProfile.Reset();
        });
        Dali::Adaptor::Get().AddIdle(release.Release(), false);
      }
      return overridden;
    };
  }
  context->RegisterMimeOverriddenCallback(std::move(bridge));
}

WebProfile WebProfileImpl::New(const Dali::String& name, bool incognito, const Dali::String& bundlePath)
{
  DALI_ASSERT_ALWAYS(!name.Empty() && name != "Default" && "Profile name must be nonempty and not Default");
  DALI_ASSERT_ALWAYS(!GetProfile(name) && "A live profile already uses this name");
  if(!WebViewImpl::EnsureEngineType())
  {
    return {};
  }
  auto nativeProfile = Dali::WebEngineRuntime::CreateProfile(incognito, bundlePath.CStr());
  if(!nativeProfile)
  {
    return {};
  }
  WebProfile profile(*new WebProfileImpl(name, incognito, std::move(nativeProfile)));
  Internal::RegisterWebProfile(Profiles(), profile);
  return profile;
}

WebProfile WebProfileImpl::GetProfile(const Dali::String& name)
{
  auto& profiles = Profiles();
  auto  found    = profiles.find(name.CStr());
  if(found == profiles.end())
  {
    return {};
  }
  auto profile = found->second.GetHandle();
  if(!profile)
  {
    profiles.erase(found);
  }
  return profile;
}

WebProfile WebProfileImpl::GetDefaultProfile()
{
  auto profile = GetProfile("Default");
  if(profile)
  {
    return profile;
  }
  if(!WebViewImpl::EnsureEngineType())
  {
    return {};
  }
  auto nativeProfile = Dali::WebEngineRuntime::GetDefaultProfile();
  if(!nativeProfile)
  {
    return {};
  }
  profile = WebProfile(*new WebProfileImpl("Default", false, std::move(nativeProfile)));
  Internal::RegisterWebProfile(Profiles(), profile);
  return profile;
}

WebProfileImpl::WebProfileImpl(const Dali::String& name, bool incognito, Dali::WebEngineProfilePtr profile)
: mName(name),
  mIncognito(incognito),
  mProfile(std::move(profile))
{
}

WebProfileImpl::~WebProfileImpl()
{
  if(mWebCookieManager)
  {
    GetImpl(mWebCookieManager).DetachFromProfile(mProfile->GetCookieManager());
  }
}

void WebProfileImpl::ClearCache()
{
  if(auto* context = mProfile->GetContext())
  {
    context->ClearCache();
  }
}

void WebProfileImpl::SetMaxRefreshRate(int32_t rate)
{
  if(rate < 1 || rate > 60)
  {
    return;
  }
  if(auto* context = dynamic_cast<Dali::WebEngineContextConfiguration*>(mProfile->GetContext()))
  {
    context->SetMaxRefreshRate(rate);
  }
}

void WebProfileImpl::RegisterUrlSchemesAsCorsEnabled(const Dali::Vector<Dali::String>& schemes)
{
  if(auto* context = mProfile->GetContext())
  {
    std::vector<std::string> nativeSchemes;
    nativeSchemes.reserve(schemes.Count());
    for(const auto& scheme : schemes)
    {
      nativeSchemes.emplace_back(scheme.CStr());
    }
    context->RegisterUrlSchemesAsCorsEnabled(nativeSchemes);
  }
}

bool WebProfileImpl::SetCacheEnabled(bool enabled)
{
  if(auto* context = dynamic_cast<Dali::WebEngineContextConfiguration*>(mProfile->GetContext()))
  {
    return context->SetCacheEnabled(enabled);
  }
  return false;
}

bool WebProfileImpl::SetCertificateFilePath(const Dali::String& path)
{
  if(auto* context = dynamic_cast<Dali::WebEngineContextConfiguration*>(mProfile->GetContext()))
  {
    return context->SetCertificatePath(path.CStr());
  }
  return false;
}

void WebProfileImpl::SetAppId(const Dali::String& appId)
{
  if(auto* context = mProfile->GetContext())
  {
    context->SetAppId(appId.CStr());
  }
}

bool WebProfileImpl::SetAppVersion(const Dali::String& version)
{
  if(auto* context = mProfile->GetContext())
  {
    return context->SetAppVersion(version.CStr());
  }
  return false;
}

void WebProfileImpl::SetTimeOffset(double offset)
{
  if(auto* context = dynamic_cast<Dali::WebEngineContextConfiguration*>(mProfile->GetContext()))
  {
    context->SetTimeOffset(offset);
  }
}

void WebProfileImpl::SetTimeZoneOffset(double zoneOffset, double daylightSavingTime)
{
  if(auto* context = dynamic_cast<Dali::WebEngineContextConfiguration*>(mProfile->GetContext()))
  {
    context->SetTimeZoneOffset(zoneOffset, daylightSavingTime);
  }
}

bool WebProfileImpl::DeleteAllWebStorage()
{
  if(auto* context = dynamic_cast<Dali::WebEngineContextConfiguration*>(mProfile->GetContext()))
  {
    return context->RequestDeleteAllWebStorage();
  }
  return false;
}

bool WebProfileImpl::DeleteAllWebIndexedDatabase()
{
  if(auto* context = mProfile->GetContext())
  {
    return context->DeleteAllWebIndexedDatabase();
  }
  return false;
}

WebCookieManager WebProfileImpl::GetCookieManager() const
{
  if(!mWebCookieManager)
  {
    WebProfile profile(*const_cast<WebProfileImpl*>(this));
    auto       impl   = WebCookieManagerImpl::New(profile);
    mWebCookieManager = WebCookieManager(*impl);
  }
  return mWebCookieManager;
}

bool WebProfileImpl::IsEqual(const WebProfileImpl& rhs) const
{
  return mProfile == rhs.mProfile;
}

Dali::String WebProfileImpl::GetName() const
{
  return mName;
}
bool WebProfileImpl::IsIncognito() const
{
  return mIncognito;
}
const Dali::WebEngineProfilePtr& WebProfileImpl::GetEngineProfile() const
{
  return mProfile;
}

} // namespace Integration
} // namespace Ui
} // namespace DALI_NAMESPACE
