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

#include <dali-ui-foundation/integration-api/web-integ.h>
#include <dali-ui-foundation/integration-api/web-profile-impl.h>
#include <dali-ui-foundation/integration-api/web-view-impl.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-context.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/adaptor-framework/web-engine-native-handle-provider.h>

namespace Dali
{
namespace Ui
{
namespace Integration
{
Dali::Any GetNativeHandle(const Dali::Ui::WebView& view)
{
  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread() && "Native web handles require the event thread");
  return view ? static_cast<const WebViewImpl&>(view.GetImplementation()).GetNativeHandle() : Dali::Any{};
}

Dali::Any GetNativeHandle(const Dali::Ui::WebProfile& profile)
{
  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread() && "Native web handles require the event thread");
  if(profile)
  {
    const auto& engineProfile = GetImpl(profile).GetEngineProfile();
    auto*       provider      = engineProfile ? dynamic_cast<Dali::Integration::WebEngineNativeHandleProvider*>(engineProfile->GetContext()) : nullptr;
    if(provider)
    {
      return provider->GetNativeHandle();
    }
  }
  return {};
}
} // namespace Integration
} // namespace Ui
} // namespace Dali
