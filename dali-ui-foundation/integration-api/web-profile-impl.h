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

#include <dali-ui-foundation/extension-api/web-profile.h>
#include <dali-ui-foundation/public-api/views/web/web-cookie-manager.h>
#include <dali-ui-foundation/public-api/views/web/web-profile.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-profile.h>
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/common/intrusive-ptr.h>
#include <dali/public-api/object/base-object.h>

namespace DALI_NAMESPACE
{
class WebEngineContext;
class WebEngineCookieManager;

namespace Ui
{
namespace Integration
{

class WebProfileImpl;
using WebProfileImplPtr = IntrusivePtr<WebProfileImpl>;

/**
 * @brief Internal implementation of WebProfile.
 */
class DALI_UI_API WebProfileImpl : public BaseObject
{
public:
  static WebProfile                New(const Dali::String& name, bool incognito, const Dali::String& bundlePath);
  static WebProfile                GetProfile(const Dali::String& name);
  static WebProfile                GetDefaultProfile();
  Dali::String                     GetName() const;
  bool                             IsIncognito() const;
  const Dali::WebEngineProfilePtr& GetEngineProfile() const;

  void             ClearCache();
  WebCookieManager GetCookieManager() const;
  bool             IsEqual(const WebProfileImpl& rhs) const;

  bool SetCacheEnabled(bool enabled);
  bool SetCertificateFilePath(const Dali::String& path);
  void SetAppId(const Dali::String& appId);
  bool SetAppVersion(const Dali::String& version);
  void SetTimeOffset(double offset);
  void SetTimeZoneOffset(double zoneOffset, double daylightSavingTime);
  bool DeleteAllWebStorage();
  bool DeleteAllWebIndexedDatabase();
  void SetMaxRefreshRate(int32_t rate);
  void RegisterUrlSchemesAsCorsEnabled(const Dali::Vector<Dali::String>& schemes);

  bool     SetRequestInterceptedCallback(Extension::WebProfile::RequestInterceptedCallback callback);
  bool     SetRequestCancelledCallback(Extension::WebProfile::RequestCancelledCallback callback);
  void     SetApplicationType(Extension::WebProfile::ApplicationType type);
  uint32_t StartInspectorServer(uint32_t port);
  bool     StopInspectorServer();
  bool     SetMimeOverrideCallback(Extension::WebProfile::MimeOverrideCallback callback);

protected:
  WebProfileImpl(const Dali::String& name, bool incognito, Dali::WebEngineProfilePtr profile);
  ~WebProfileImpl() override;

private:
  Dali::String              mName;
  bool                      mIncognito;
  Dali::WebEngineProfilePtr mProfile;
  mutable WebCookieManager  mWebCookieManager;
};

inline WebProfileImpl& GetImpl(WebProfile& profile)
{
  DALI_ASSERT_ALWAYS(profile);
  return static_cast<WebProfileImpl&>(profile.GetBaseObject());
}

inline const WebProfileImpl& GetImpl(const WebProfile& profile)
{
  DALI_ASSERT_ALWAYS(profile);
  return static_cast<const WebProfileImpl&>(profile.GetBaseObject());
}

} // namespace Integration
} // namespace Ui
} //namespace DALI_NAMESPACE
