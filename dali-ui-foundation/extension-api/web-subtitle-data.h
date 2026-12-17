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
 * @brief A read-only snapshot of subtitle data delivered by the player.
 *
 * The data includes the bytes.
 * Copy the callback argument to retain its information after the callback returns.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebSubtitleData
{
public:
  /**
   * @brief Creates an empty value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  WebSubtitleData();

  /**
   * @brief Destroys the value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  ~WebSubtitleData();

  /**
   * @brief Copies the subtitle data into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source subtitle data
   * @supported TIZEN_CHROMIUM
   */
  WebSubtitleData(const WebSubtitleData& other);

  /**
   * @brief Moves the subtitle data, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source subtitle data
   * @supported TIZEN_CHROMIUM
   */
  WebSubtitleData(WebSubtitleData&& other) noexcept;

  /**
   * @brief Copies the subtitle data into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source subtitle data
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebSubtitleData& operator=(const WebSubtitleData& other);

  /**
   * @brief Moves the subtitle data, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source subtitle data
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebSubtitleData& operator=(WebSubtitleData&& other) noexcept;

  /**
   * @brief Returns the ID of the text track that the data belongs to.
   *
   * The ID matches WebSubtitleTrackInfo::GetId() of the same track. It is not a player ID.
   * @SINCE_3_0.6
   * @return The text track ID, or 0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  int32_t GetTrackId() const;

  /**
   * @brief Returns the timestamp of the subtitle data.
   *
   * The value is the timestamp provided by the platform player and is passed without conversion.
   * @SINCE_3_0.6
   * @return The timestamp, or 0.0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  double GetTimestamp() const;

  /**
   * @brief Returns the subtitle data.
   * @SINCE_3_0.6
   * @return A pointer to the data, or nullptr if there is no data
   * @note The pointer refers to a copy owned by this object and is valid while this object is alive and unmodified.
   * The data is passed as provided by the web engine and may end with a terminating null byte,
   * which is included in GetDataSize().
   * @see GetDataSize()
   * @supported TIZEN_CHROMIUM
   */
  const uint8_t* GetData() const;

  /**
   * @brief Returns the size of the subtitle data in bytes.
   * @SINCE_3_0.6
   * @return The size of the data in bytes, or 0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  uint32_t GetDataSize() const;

private:
  friend class Integration::WebViewImpl;
  struct Impl;
  explicit DALI_INTERNAL WebSubtitleData(Impl* implementation);

  Dali::UniquePtr<Impl> mImpl;
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
