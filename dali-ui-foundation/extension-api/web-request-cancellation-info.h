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

#include <dali-ui-foundation/public-api/dali-ui-common.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/common/unique-ptr.h>
#include <dali/public-api/object/property-map.h>
#include <cstddef>
#include <cstdint>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration
{
class WebProfileImpl;
}
namespace Extension
{
/**
 * @brief An immutable snapshot of an interrupted request.
 *
 * Copy the callback argument to retain its information after the callback returns.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebRequestCancellationInfo
{
public:
  /**
   * @brief Creates an empty value.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  WebRequestCancellationInfo();

  /**
   * @brief Destroys the value.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  ~WebRequestCancellationInfo();

  /**
   * @brief Copies the request information into an independent value.
   * @SINCE_3_0.3
   * @param[in] other The source cancellation information
   * @supported TIZEN_CHROMIUM
   */
  WebRequestCancellationInfo(const WebRequestCancellationInfo& other);

  /**
   * @brief Moves the request information, leaving the source empty.
   * @SINCE_3_0.3
   * @param[in] other The source cancellation information
   * @supported TIZEN_CHROMIUM
   */
  WebRequestCancellationInfo(WebRequestCancellationInfo&& other) noexcept;

  /**
   * @brief Copies the request information into an independent value.
   * @SINCE_3_0.3
   * @param[in] other The source cancellation information
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebRequestCancellationInfo& operator=(const WebRequestCancellationInfo& other);

  /**
   * @brief Moves the request information, leaving the source empty.
   * @SINCE_3_0.3
   * @param[in] other The source cancellation information
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebRequestCancellationInfo& operator=(WebRequestCancellationInfo&& other) noexcept;

  /**
   * @brief Returns the interrupted request's identity, independent of its URL.
   * @SINCE_3_0.3
   * @return The request ID, or 0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  uint64_t GetRequestId() const;

  /**
   * @brief Returns the originating WebView's Actor ID.
   *
   * The ID does not indicate whether the view is still alive.
   * @SINCE_3_0.3
   * @return The originating Actor ID, or 0 if unavailable
   * @supported TIZEN_CHROMIUM
   */
  uint32_t GetWebViewId() const;

  /**
   * @brief Returns the interrupted request's URL.
   * @SINCE_3_0.3
   * @return The request URL, or an empty string if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetUrl() const;

  /**
   * @brief Returns the interrupted request's HTTP method.
   * @SINCE_3_0.3
   * @return The request method, or an empty string if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetMethod() const;

  /**
   * @brief Returns a copy of the request headers.
   * @SINCE_3_0.3
   * @return A copy of the request headers, or an empty map if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::Property::Map GetHeaders() const;

private:
  friend class Integration::WebProfileImpl;
  struct Impl;
  explicit DALI_INTERNAL WebRequestCancellationInfo(Impl* implementation);
  Dali::UniquePtr<Impl>  mImpl;
};
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
