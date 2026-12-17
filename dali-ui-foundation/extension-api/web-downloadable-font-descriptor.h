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
 * @brief A read-only snapshot of a DVB font download descriptor found in a DASH MPD.
 *
 * The values are passed as delivered by the platform media player, without interpretation.
 * Copy the callback argument to retain its information after the callback returns.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebDownloadableFontDescriptor
{
public:
  /**
   * @brief Creates an empty value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  WebDownloadableFontDescriptor();

  /**
   * @brief Destroys the value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  ~WebDownloadableFontDescriptor();

  /**
   * @brief Copies the font download descriptor into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source font download descriptor
   * @supported TIZEN_CHROMIUM
   */
  WebDownloadableFontDescriptor(const WebDownloadableFontDescriptor& other);

  /**
   * @brief Moves the font download descriptor, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source font download descriptor
   * @supported TIZEN_CHROMIUM
   */
  WebDownloadableFontDescriptor(WebDownloadableFontDescriptor&& other) noexcept;

  /**
   * @brief Copies the font download descriptor into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source font download descriptor
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebDownloadableFontDescriptor& operator=(const WebDownloadableFontDescriptor& other);

  /**
   * @brief Moves the font download descriptor, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source font download descriptor
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebDownloadableFontDescriptor& operator=(WebDownloadableFontDescriptor&& other) noexcept;

  /**
   * @brief Returns the \@schemeIdUri attribute of the descriptor.
   *
   * For example, "urn:dvb:dash:fontdownload:2014".
   * @SINCE_3_0.6
   * @return The scheme ID URI, or an empty string if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetSchemeIdUri() const;

  /**
   * @brief Returns the \@value attribute of the descriptor.
   *
   * The meaning of the value is defined by the scheme.
   * @SINCE_3_0.6
   * @return The descriptor value, or an empty string if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetValue() const;

  /**
   * @brief Returns the descriptor data delivered by the platform media player.
   *
   * The data contains the font information, such as the font URL and family. Its format is
   * defined by the platform media player, and DALi does not interpret it.
   * @SINCE_3_0.6
   * @return The descriptor data, or an empty string if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetData() const;

  /**
   * @brief Returns the value of the platform media player that indicates whether the descriptor
   * is a SupplementalProperty or an EssentialProperty of the MPD.
   *
   * The values are defined by the platform, and DALi does not interpret them.
   * @SINCE_3_0.6
   * @return The property type value, or 0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  int32_t GetPropertyType() const;

private:
  friend class Integration::WebViewImpl;
  struct Impl;
  explicit DALI_INTERNAL WebDownloadableFontDescriptor(Impl* implementation);

  Dali::UniquePtr<Impl> mImpl;
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
