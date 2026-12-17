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
 * @brief A read-only snapshot of the subtitle text track whose playback started.
 *
 * Copy the callback argument to retain its information after the callback returns.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebSubtitleTrackInfo
{
public:
  /**
   * @brief Creates an empty value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  WebSubtitleTrackInfo();

  /**
   * @brief Destroys the value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  ~WebSubtitleTrackInfo();

  /**
   * @brief Copies the subtitle track information into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source subtitle track information
   * @supported TIZEN_CHROMIUM
   */
  WebSubtitleTrackInfo(const WebSubtitleTrackInfo& other);

  /**
   * @brief Moves the subtitle track information, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source subtitle track information
   * @supported TIZEN_CHROMIUM
   */
  WebSubtitleTrackInfo(WebSubtitleTrackInfo&& other) noexcept;

  /**
   * @brief Copies the subtitle track information into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source subtitle track information
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebSubtitleTrackInfo& operator=(const WebSubtitleTrackInfo& other);

  /**
   * @brief Moves the subtitle track information, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source subtitle track information
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebSubtitleTrackInfo& operator=(WebSubtitleTrackInfo&& other) noexcept;

  /**
   * @brief Returns the ID of the active text track.
   *
   * The ID matches WebSubtitleData::GetTrackId() of the track's data. It is not a player ID.
   * @SINCE_3_0.6
   * @return The text track ID, or 0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  int32_t GetId() const;

  /**
   * @brief Returns the URL of the subtitle file of an out-of-band text track, such as an HTML track element.
   * @SINCE_3_0.6
   * @return The subtitle file URL, or an empty string for an in-band text track or if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetUrl() const;

  /**
   * @brief Returns the language of the text track.
   * @SINCE_3_0.6
   * @return The track language, or an empty string for an in-band text track or if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetLanguage() const;

private:
  friend class Integration::WebViewImpl;
  struct Impl;
  explicit DALI_INTERNAL WebSubtitleTrackInfo(Impl* implementation);

  Dali::UniquePtr<Impl> mImpl;
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
