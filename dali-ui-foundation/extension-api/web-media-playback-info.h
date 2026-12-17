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

#include <dali-ui-foundation/extension-api/web-hardware-decoder.h>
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
 * @brief Information about a media player, delivered to the media playback callbacks.
 *
 * The web engine delivers the same information type to all media playback events.
 * The getters describe the player. The setters return results to the web engine,
 * and the web engine reads them after the callback returns. Each setter documents
 * the events in which the current web engine reads its value.
 * The object is valid only during the callback. Using it after the callback returns is undefined behavior.
 * It cannot be copied or moved.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebMediaPlaybackInfo
{
public:
  /**
   * @brief Destroys the information.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  ~WebMediaPlaybackInfo();

  WebMediaPlaybackInfo(const WebMediaPlaybackInfo&)            = delete;
  WebMediaPlaybackInfo(WebMediaPlaybackInfo&&)                 = delete;
  WebMediaPlaybackInfo& operator=(const WebMediaPlaybackInfo&) = delete;
  WebMediaPlaybackInfo& operator=(WebMediaPlaybackInfo&&)      = delete;

  /**
   * @brief Returns the URL of the media resource.
   * @SINCE_3_0.6
   * @return The media URL, or an empty string if the web engine does not provide it
   * @note Depending on the player implementation, the web engine may provide an empty string.
   * The start, finish and stop events currently provide an empty string.
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetUrl() const;

  /**
   * @brief Returns the MIME type of the media resource.
   * @SINCE_3_0.6
   * @return The MIME type, or an empty string if the web engine does not provide it
   * @note Depending on the player implementation, the web engine may provide an empty string.
   * The start, finish and stop events currently provide an empty string.
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetMimeType() const;

  /**
   * @brief Returns the ID given to each media in the page.
   *
   * The ID is not related to the media URL or the id attribute of the element.
   * @SINCE_3_0.6
   * @return The media ID
   * @supported TIZEN_CHROMIUM
   */
  int32_t GetMediaId() const;

  /**
   * @brief Returns the hardware decoder used by the player.
   * @SINCE_3_0.6
   * @return The hardware decoder
   * @supported TIZEN_CHROMIUM
   */
  WebHardwareDecoder GetDecoder() const;

  /**
   * @brief Sets the translated URL that the player uses instead of the original media URL.
   * @SINCE_3_0.6
   * @param[in] url The translated URL
   * @note The current web engine reads this value only in the load callback.
   * The value is ignored without error in the following cases:
   * - It is set in the video ready, ready, start, finish or stop callback.
   * - The player implementation does not accept the value even in the load callback.
   * @supported TIZEN_CHROMIUM
   */
  void SetTranslatedUrl(const Dali::String& url);

  /**
   * @brief Sets the DRM information that the player uses for the media.
   * @SINCE_3_0.6
   * @param[in] drmInfo The DRM information string
   * @note The current web engine reads this value only in the load callback.
   * The value is ignored without error in the following cases:
   * - It is set in the video ready, ready, start, finish or stop callback.
   * - The player implementation does not accept the value even in the load callback.
   * @supported TIZEN_CHROMIUM
   */
  void SetDrmInfo(const Dali::String& drmInfo);

  /**
   * @brief Sets whether the application has acquired the media resources for the player.
   *
   * If this is not set, the value is false and the player does not acquire the media resources.
   * @SINCE_3_0.6
   * @param[in] acquired True if the media resources are acquired for the player
   * @note The current web engine reads this value in the video ready and ready callbacks.
   * To let the player acquire the resources, set true in both callbacks.
   * The value is ignored without error in the following cases:
   * - It is set in the load callback, where the web engine only logs it, or in the start, finish or stop callback.
   * - It is set in a ready event that the web engine sends only as a notification.
   * @supported TIZEN_CHROMIUM
   */
  void SetMediaResourceAcquired(bool acquired);

private:
  friend class Integration::WebViewImpl;
  struct Impl;
  explicit DALI_INTERNAL WebMediaPlaybackInfo(Impl* implementation);

  Dali::UniquePtr<Impl> mImpl;
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
