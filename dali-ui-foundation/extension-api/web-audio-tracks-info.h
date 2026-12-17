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
 * @brief A read-only snapshot of the number of audio tracks of a player.
 *
 * The count is the number of audio tracks and does not enumerate the tracks.
 * Copy the callback argument to retain its information after the callback returns.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebAudioTracksInfo
{
public:
  /**
   * @brief Creates an empty value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  WebAudioTracksInfo();

  /**
   * @brief Destroys the value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  ~WebAudioTracksInfo();

  /**
   * @brief Copies the audio track information into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source audio track information
   * @supported TIZEN_CHROMIUM
   */
  WebAudioTracksInfo(const WebAudioTracksInfo& other);

  /**
   * @brief Moves the audio track information, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source audio track information
   * @supported TIZEN_CHROMIUM
   */
  WebAudioTracksInfo(WebAudioTracksInfo&& other) noexcept;

  /**
   * @brief Copies the audio track information into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source audio track information
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebAudioTracksInfo& operator=(const WebAudioTracksInfo& other);

  /**
   * @brief Moves the audio track information, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source audio track information
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebAudioTracksInfo& operator=(WebAudioTracksInfo&& other) noexcept;

  /**
   * @brief Returns the ID of the media whose audio track count changed.
   *
   * The ID is the same value as WebMediaPlaybackInfo::GetMediaId() for the same media.
   * @SINCE_3_0.6
   * @return The media ID, or 0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  int32_t GetMediaId() const;

  /**
   * @brief Returns the number of audio tracks of the player.
   * @SINCE_3_0.6
   * @return The number of audio tracks, or 0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  uint32_t GetTrackCount() const;

private:
  friend class Integration::WebViewImpl;
  struct Impl;
  explicit DALI_INTERNAL WebAudioTracksInfo(Impl* implementation);

  Dali::UniquePtr<Impl> mImpl;
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
