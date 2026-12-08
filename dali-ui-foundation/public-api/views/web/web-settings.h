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
#include <dali/public-api/object/base-handle.h>
#include <cstdint>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration DALI_INTERNAL
{
class WebSettingsImpl;
} // namespace Integration DALI_INTERNAL

/**
 * @brief Provides settings associated with a WebView.
 *
 * A WebSettings handle remains safe to retain after its WebView is destroyed.
 * Operations then return their documented default result without affecting an
 * engine.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 * @supported TIZEN_LWE
 * @supported WINDOWS_LWE
 */
class DALI_UI_API WebSettings : public BaseHandle
{
public:
  /**
   * @brief Creates an uninitialized WebSettings handle.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  WebSettings();

  /**
   * @brief Destructor.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  ~WebSettings();

  /**
   * @brief Copy constructor.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  WebSettings(const WebSettings& settings);

  /**
   * @brief Move constructor.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  WebSettings(WebSettings&& settings) noexcept;

  /**
   * @brief Copy assignment operator.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  WebSettings& operator=(const WebSettings& settings);

  /**
   * @brief Move assignment operator.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  WebSettings& operator=(WebSettings&& settings) noexcept;

  /**
   * @brief Downcasts a handle to WebSettings.
   *
   * @SINCE_3_0.0
   * @param[in] handle The handle to downcast
   * @return An initialized WebSettings on success, otherwise an empty handle
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  static WebSettings DownCast(BaseHandle handle);

  /**
   * @brief Sets a string value for an extra web engine feature.
   *
   * This generic extension point allows additional settings to be exposed
   * without adding a dedicated API for every feature.
   *
   * Supported features may vary by web engine.
   *
   * @SINCE_3_0.0
   * @param[in] feature The feature name
   * @param[in] value The feature value
   * @return True on success, or false when the feature or engine is unavailable
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  bool SetExtraFeatureValue(const Dali::String& feature, const Dali::String& value);

  /**
   * @brief Gets a string value for an extra web engine feature.
   *
   * Supported features may vary by web engine.
   *
   * @SINCE_3_0.0
   * @param[in] feature The feature name
   * @return The feature value, or an empty string when unavailable
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  Dali::String GetExtraFeatureValue(const Dali::String& feature) const;

  /**
   * @brief Sets whether spatial navigation is enabled.
   *
   * @SINCE_3_0.0
   * @param[in] enabled True to enable spatial navigation
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  void SetSpatialNavigationEnabled(bool enabled);

  /**
   * @brief Gets the default web page font size in pixels.
   *
   * @SINCE_3_0.0
   * @return The default font size, or 0 when the engine is unavailable
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  uint32_t GetDefaultFontSize() const;

  /**
   * @brief Sets the default web page font size in pixels.
   *
   * @SINCE_3_0.0
   * @param[in] defaultFontSize The default font size
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  void SetDefaultFontSize(uint32_t defaultFontSize);

  /**
   * @brief Sets whether same-origin web security checks are enabled.
   *
   * Disabling web security weakens isolation between web origins and should be
   * limited to trusted content and controlled environments.
   *
   * @SINCE_3_0.0
   * @param[in] enabled True to enable web security
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  void SetWebSecurityEnabled(bool enabled);

  /**
   * @brief Enables or disables a boolean web engine extension feature.
   *
   * Unsupported feature names are ignored by the backend.
   *
   * Supported features may vary by web engine.
   *
   * @SINCE_3_0.0
   * @param[in] feature The feature name
   * @param[in] enabled True to enable the feature
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  void SetExtraFeatureEnabled(const Dali::String& feature, bool enabled);

  /**
   * @brief Checks whether a boolean web engine extension feature is enabled.
   *
   * A false result can mean either that the feature is disabled or that the
   * backend does not support the feature name.
   *
   * Supported features may vary by web engine.
   *
   * @SINCE_3_0.0
   * @param[in] feature The feature name
   * @return True when the feature is supported and enabled
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  bool IsExtraFeatureEnabled(const Dali::String& feature) const;

public: // Not intended for application developers
  /// @cond internal
  explicit DALI_INTERNAL WebSettings(Integration::WebSettingsImpl& implementation);
  /// @endcond
};

} // namespace Ui
} //namespace DALI_NAMESPACE
