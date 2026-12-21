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
 * @brief Request for a decryptor handle, delivered when the player is about to decrypt protected media.
 *
 * The player asks for the decryptor handle after DRM initialization data was received and
 * the application prepared the platform DRM system. Set the decryptor before the callback returns.
 * The object is valid only during the callback. Using it after the callback returns is undefined behavior.
 * It cannot be copied or moved.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebDrmInitCompletionInfo
{
public:
  /**
   * @brief Destroys the information.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  ~WebDrmInitCompletionInfo();

  WebDrmInitCompletionInfo(const WebDrmInitCompletionInfo&)            = delete;
  WebDrmInitCompletionInfo(WebDrmInitCompletionInfo&&)                 = delete;
  WebDrmInitCompletionInfo& operator=(const WebDrmInitCompletionInfo&) = delete;
  WebDrmInitCompletionInfo& operator=(WebDrmInitCompletionInfo&&)      = delete;

  /**
   * @brief Returns the PSSH (Protection System Specific Header) data.
   * @SINCE_3_0.6
   * @return A pointer to the PSSH data, or nullptr if there is no data
   * @note The data is owned by the web engine and is valid only during the callback.
   * Copy the data to use it after the callback returns.
   * @see GetPsshDataSize()
   * @supported TIZEN_CHROMIUM
   */
  const uint8_t* GetPsshData() const;

  /**
   * @brief Returns the size of the PSSH data in bytes.
   * @SINCE_3_0.6
   * @return The size of the PSSH data in bytes
   * @supported TIZEN_CHROMIUM
   */
  uint32_t GetPsshDataSize() const;

  /**
   * @brief Sets the decryptor handle that the player uses to decrypt the media.
   *
   * The value is passed to the web engine.
   * @SINCE_3_0.6
   * @param[in] decryptor The decryptor handle of the platform DRM system
   * @note The web engine reads this value after the callback returns.
   * @note If the platform cannot represent the value, the value is not passed to the web engine.
   * @supported TIZEN_CHROMIUM
   */
  void SetDecryptor(uint64_t decryptor);

private:
  friend class Integration::WebViewImpl;
  struct Impl;
  explicit DALI_INTERNAL WebDrmInitCompletionInfo(Impl* implementation);

  Dali::UniquePtr<Impl> mImpl;
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
