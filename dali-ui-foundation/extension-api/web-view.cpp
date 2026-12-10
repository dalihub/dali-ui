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

#include <dali-ui-foundation/extension-api/web-view.h>
#include <dali-ui-foundation/integration-api/web-view-impl.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-profile.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Extension
{
namespace WebView
{
namespace
{
Integration::WebViewImpl& GetImpl(Ui::WebView& view)
{
  DALI_ASSERT_ALWAYS(view);
  return static_cast<Integration::WebViewImpl&>(view.GetImplementation());
}
} // namespace

void SetCertificateConfirmationCallback(Ui::WebView view, CertificateConfirmationCallback callback)
{
  GetImpl(view).SetCertificateConfirmationCallback(std::move(callback));
}

CloseRequestedSignalType& CloseRequestedSignal(Ui::WebView view)
{
  return GetImpl(view).CloseRequestedSignal();
}

ImeOpenedSignalType& ImeOpenedSignal(Ui::WebView view)
{
  return GetImpl(view).ImeOpenedSignal();
}

ImeClosedSignalType& ImeClosedSignal(Ui::WebView view)
{
  return GetImpl(view).ImeClosedSignal();
}

bool RequestPageVisibility(Ui::WebView view, PageVisibilityState state)
{
  return GetImpl(view).RequestPageVisibility(state);
}

void SetAtkUsageAllowed(Ui::WebView view, bool allowed)
{
  GetImpl(view).SetAtkUsageAllowed(allowed);
}

bool IsWebEngineReady()
{
  return Dali::WebEngineRuntime::IsReady(static_cast<int32_t>(Integration::WebViewImpl::GetWebEngineType()));
}

bool WaitForWebEngineReady(uint32_t timeoutMs)
{
  return Dali::WebEngineRuntime::WaitForReady(static_cast<int32_t>(Integration::WebViewImpl::GetWebEngineType()), timeoutMs);
}

void SetWebSdiEnabled(bool enabled)
{
  Dali::WebEngineRuntime::SetWebSdiEnabled(enabled);
}
} // namespace WebView
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
