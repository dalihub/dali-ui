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
#include <dali/public-api/object/base-handle.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration DALI_INTERNAL
{
class WebCookieManagerImpl;
} // namespace Integration DALI_INTERNAL

/**
 * @brief Cookie acceptance policy for the represented profile.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
enum class WebCookieAcceptPolicy
{
  /**
   * @brief Accept cookies from any page.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  ALWAYS,
  /**
   * @brief Reject all cookies.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  NEVER,
  /**
   * @brief Block third-party cookies.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  BLOCK_THIRD_PARTY,
};

/**
 * @brief Manages cookies belonging to a WebProfile.
 *
 * The profile owns the cookie manager. An initialized manager handle
 * can outlive the profile. Cookie operations then log an error and have
 * no effect.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 * @supported TIZEN_LWE
 * @supported WINDOWS_LWE
 */
class DALI_UI_API WebCookieManager : public BaseHandle
{
public:
  /**
   * @brief Creates an uninitialized WebCookieManager handle.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  WebCookieManager();

  /**
   * @brief Destructor.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  ~WebCookieManager();

  /**
   * @brief Copy constructor.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  WebCookieManager(const WebCookieManager& manager);

  /**
   * @brief Move constructor.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  WebCookieManager(WebCookieManager&& manager) noexcept;

  /**
   * @brief Copy assignment operator.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  WebCookieManager& operator=(const WebCookieManager& manager);

  /**
   * @brief Move assignment operator.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  WebCookieManager& operator=(WebCookieManager&& manager) noexcept;

  /**
   * @brief Compares the underlying cookie store identity.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  bool operator==(const WebCookieManager& rhs) const;

  /**
   * @brief Compares the underlying cookie store identity.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  bool operator!=(const WebCookieManager& rhs) const;

  /**
   * @brief Downcasts a handle to WebCookieManager.
   *
   * @SINCE_3_0.0
   * @param[in] handle The handle to downcast
   * @return An initialized WebCookieManager on success, otherwise an empty handle
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  static WebCookieManager DownCast(BaseHandle handle);

  /**
   * @brief Clears all cookies in this manager's cookie store.
   *
   * Call on the DALi event thread. Logs an error and does nothing when the
   * profile has been destroyed or the cookie store is unavailable.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported WINDOWS_LWE
   */
  void ClearAllCookies();

  /**
   * @brief Sets the cookie acceptance policy for this profile.
   *
   * Call on the DALi event thread. Logs an error and does nothing when the
   * profile has been destroyed or the cookie store is unavailable.
   * @SINCE_3_0.3
   * @param[in] policy The policy applied to all views sharing this profile
   * @pre policy is a valid WebCookieAcceptPolicy enumerator
   * @supported TIZEN_CHROMIUM
   */
  void SetCookieAcceptPolicy(WebCookieAcceptPolicy policy);

public: // Not intended for application developers
  /// @cond internal
  explicit DALI_INTERNAL WebCookieManager(Integration::WebCookieManagerImpl& implementation);
  /// @endcond
};

} // namespace Ui
} //namespace DALI_NAMESPACE
