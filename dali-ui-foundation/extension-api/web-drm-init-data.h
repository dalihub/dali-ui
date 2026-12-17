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
 * @brief A read-only snapshot of DRM initialization data found in protected media.
 *
 * The player provides the data when it finds DRM initialization data (for example, a CENC PSSH)
 * in media that is played through the platform DRM system. The data includes the bytes.
 * Copy the callback argument to retain its information after the callback returns.
 * @SINCE_3_0.6
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebDrmInitData
{
public:
  /**
   * @brief Creates an empty value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  WebDrmInitData();

  /**
   * @brief Destroys the value.
   * @SINCE_3_0.6
   * @supported TIZEN_CHROMIUM
   */
  ~WebDrmInitData();

  /**
   * @brief Copies the DRM initialization data into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source DRM initialization data
   * @supported TIZEN_CHROMIUM
   */
  WebDrmInitData(const WebDrmInitData& other);

  /**
   * @brief Moves the DRM initialization data, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source DRM initialization data
   * @supported TIZEN_CHROMIUM
   */
  WebDrmInitData(WebDrmInitData&& other) noexcept;

  /**
   * @brief Copies the DRM initialization data into an independent value.
   * @SINCE_3_0.6
   * @param[in] other The source DRM initialization data
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebDrmInitData& operator=(const WebDrmInitData& other);

  /**
   * @brief Moves the DRM initialization data, leaving the source empty.
   * @SINCE_3_0.6
   * @param[in] other The source DRM initialization data
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebDrmInitData& operator=(WebDrmInitData&& other) noexcept;

  /**
   * @brief Returns the format of the data, such as CENC.
   *
   * The value is the platform player's initialization data type and is passed without conversion.
   * @SINCE_3_0.6
   * @return The data type, or 0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  int32_t GetDataType() const;

  /**
   * @brief Returns the DRM initialization data.
   * @SINCE_3_0.6
   * @return A pointer to the data, or nullptr if there is no data
   * @note The pointer refers to a copy owned by this object and is valid while this object is alive and unmodified.
   * @see GetDataSize()
   * @supported TIZEN_CHROMIUM
   */
  const uint8_t* GetData() const;

  /**
   * @brief Returns the size of the DRM initialization data in bytes.
   * @SINCE_3_0.6
   * @return The size of the data in bytes, or 0 if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  uint32_t GetDataSize() const;

private:
  friend class Integration::WebViewImpl;
  struct Impl;
  explicit DALI_INTERNAL WebDrmInitData(Impl* implementation);

  Dali::UniquePtr<Impl> mImpl;
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
