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

#include <dali-ui-foundation/public-api/views/web/web-profile.h>
#include <dali-ui-foundation/public-api/views/web/web-view.h>
#include <dali/public-api/object/any.h>

namespace Dali
{
namespace Ui
{
namespace Integration
{
/**
 * @brief Returns a borrowed native web view pointer.
 * @SINCE_3_0.3
 * @param[in] view The web view to query.
 * @return An Any containing wv_view_h (WV) or Evas_Object* (EWK), or an empty
 * Any if view is empty, the engine has terminated, or the backend does not support access.
 * @pre Call on the adaptor event thread.
 * @note For testing purposes only. This function does not extend or otherwise
 * affect the lifetime of the DALi WebView or its native object.
 * Keep view alive while using the pointer. Engine termination invalidates it.
 * This function does not create a web view or transfer ownership.
 * Do not destroy the native object, change its context, or replace callbacks managed by DALi.
 * Native API calls must follow the backend's thread requirements.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API Dali::Any GetNativeHandle(const Dali::Ui::WebView& view);

/**
 * @brief Returns a borrowed native context pointer for the specified profile.
 * @SINCE_3_0.3
 * @param[in] profile The web profile to query. A web view need not have been created.
 * @return An Any containing wv_context_h (WV) or Ewk_Context* (EWK), or an empty
 * Any if profile is empty, the engine has terminated, or the backend does not support access.
 * @pre Call on the adaptor event thread.
 * @note For testing purposes only. This function does not extend or otherwise
 * affect the lifetime of the DALi WebProfile or its native context.
 * Keep profile alive while using the pointer. Engine termination invalidates it.
 * This function does not create a profile or transfer ownership.
 * Do not release or shut down the native context, or replace callbacks managed by DALi,
 * including request interception and cancellation callbacks.
 * Native API calls must follow the backend's thread requirements.
 * @supported TIZEN_CHROMIUM
 */
DALI_UI_API Dali::Any GetNativeHandle(const Dali::Ui::WebProfile& profile);
} // namespace Integration
} // namespace Ui
} // namespace Dali
