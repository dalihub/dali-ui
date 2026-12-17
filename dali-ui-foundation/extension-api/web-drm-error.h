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
#include <cstdint>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration DALI_INTERNAL
{
class WebViewImpl;
} //namespace Integration DALI_INTERNAL

namespace Extension
{
/**
 * @brief A read-only snapshot of an error reported by the platform DRM system.
 *
 * Copy the callback argument to retain its information after the callback returns.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebDrmError
{
public:
  /**
   * @brief Creates an empty value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  WebDrmError();

  /**
   * @brief Destroys the value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  ~WebDrmError();

  /**
   * @brief Copies the DRM error into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source DRM error
   * @supported TIZEN_CHROMIUM
   */
  WebDrmError(const WebDrmError& other);

  /**
   * @brief Moves the DRM error, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source DRM error
   * @supported TIZEN_CHROMIUM
   */
  WebDrmError(WebDrmError&& other) noexcept;

  /**
   * @brief Copies the DRM error into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source DRM error
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebDrmError& operator=(const WebDrmError& other);

  /**
   * @brief Moves the DRM error, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source DRM error
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebDrmError& operator=(WebDrmError&& other) noexcept;

  /**
   * @brief Returns the error code.
   *
   * The value is the platform player's DRM error code and is passed without conversion.
   * @SINCE_3_0.6
   * @return The error code, or 0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  int32_t GetCode() const;

  /**
   * @brief Returns the error description.
   * @SINCE_3_0.6
   * @return The error description, or an empty string if this object is empty
   * @note The description may be empty depending on the web engine.
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetDescription() const;

private:
  friend class Integration::WebViewImpl;
  struct Impl;
  explicit DALI_INTERNAL WebDrmError(Impl* implementation);

  Dali::UniquePtr<Impl> mImpl;
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
