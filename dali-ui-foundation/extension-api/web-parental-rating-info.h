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
 * @brief A read-only snapshot of a parental rating check request for a media.
 *
 * Copy the callback argument to retain its information after the callback returns.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebParentalRatingInfo
{
public:
  /**
   * @brief Creates an empty value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  WebParentalRatingInfo();

  /**
   * @brief Destroys the value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  ~WebParentalRatingInfo();

  /**
   * @brief Copies the parental rating information into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source parental rating information
   * @supported TIZEN_CHROMIUM
   */
  WebParentalRatingInfo(const WebParentalRatingInfo& other);

  /**
   * @brief Moves the parental rating information, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source parental rating information
   * @supported TIZEN_CHROMIUM
   */
  WebParentalRatingInfo(WebParentalRatingInfo&& other) noexcept;

  /**
   * @brief Copies the parental rating information into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source parental rating information
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebParentalRatingInfo& operator=(const WebParentalRatingInfo& other);

  /**
   * @brief Moves the parental rating information, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source parental rating information
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebParentalRatingInfo& operator=(WebParentalRatingInfo&& other) noexcept;

  /**
   * @brief Returns the href value of the MPEG-7 ParentalRating in the MPD.
   *
   * The value is the URN of a rating classification entry, for example "urn:dvb:iptv:rating:2014:15".
   * DALi does not interpret it.
   * @SINCE_3_0.6
   * @return The rating, or an empty string if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetRating() const;

  /**
   * @brief Returns the source URL of the media that requests the parental rating check.
   *
   * Pass this value to Extension::WebView::SetParentalRatingCheckResult() to specify the media
   * to which the result applies.
   * @SINCE_3_0.6
   * @return The media URL, or an empty string if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetMediaUrl() const;

private:
  friend class Integration::WebViewImpl;
  struct Impl;
  explicit DALI_INTERNAL WebParentalRatingInfo(Impl* implementation);

  Dali::UniquePtr<Impl> mImpl;
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
