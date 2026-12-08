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

// EXTERNAL INCLUDES
#include <dali/public-api/common/dali-namespace.h>
#include <cstdint>

namespace DALI_NAMESPACE
{
namespace Ui
{

/**
 * @brief Enumeration for the scroll edge.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 */
enum class WebViewScrollEdge
{
  /**
   * @brief Left edge reached.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  LEFT,
  /**
   * @brief Right edge reached.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  RIGHT,
  /**
   * @brief Top edge reached.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  TOP,
  /**
   * @brief Bottom edge reached.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  BOTTOM,
};

/**
 * @brief Enumeration for the over-scroll direction.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 */
enum class WebViewOverScrolled
{
  /**
   * @brief Left over-scrolled.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  LEFT,
  /**
   * @brief Right over-scrolled.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  RIGHT,
  /**
   * @brief Top over-scrolled.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  TOP,
  /**
   * @brief Bottom over-scrolled.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  BOTTOM,
};

/**
 * @brief Enumeration for the find-text options (can be combined with bitwise OR).
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 */
enum class WebViewFindOption : uint32_t
{
  /**
   * @supported TIZEN_CHROMIUM
   */
  NONE = 0,
  /**
   * @supported TIZEN_CHROMIUM
   */
  CASE_INSENSITIVE = 1 << 0,
  /**
   * @supported TIZEN_CHROMIUM
   */
  AT_WORD_STARTS = 1 << 1,
  /**
   * @supported TIZEN_CHROMIUM
   */
  TREAT_MEDIAL_CAPITAL_AS_WORD_START = 1 << 2,
  /**
   * @supported TIZEN_CHROMIUM
   */
  BACKWARDS = 1 << 3,
  /**
   * @supported TIZEN_CHROMIUM
   */
  WRAP_AROUND = 1 << 4,
  /**
   * @supported TIZEN_CHROMIUM
   */
  SHOW_OVERLAY = 1 << 5,
  /**
   * @supported TIZEN_CHROMIUM
   */
  SHOW_FIND_INDICATOR = 1 << 6,
  /**
   * @supported TIZEN_CHROMIUM
   */
  SHOW_HIGHLIGHT = 1 << 7,
};

/**
 * @brief Bitwise OR operator for WebViewFindOption.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 */
inline WebViewFindOption operator|(WebViewFindOption lhs, WebViewFindOption rhs)
{
  return static_cast<WebViewFindOption>(static_cast<uint32_t>(lhs) | static_cast<uint32_t>(rhs));
}

/**
 * @brief Bitwise OR assignment operator for WebViewFindOption.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 */
inline WebViewFindOption& operator|=(WebViewFindOption& lhs, WebViewFindOption rhs)
{
  lhs = lhs | rhs;
  return lhs;
}

/**
 * @brief Bitwise AND operator for WebViewFindOption.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 */
inline WebViewFindOption operator&(WebViewFindOption lhs, WebViewFindOption rhs)
{
  return static_cast<WebViewFindOption>(static_cast<uint32_t>(lhs) & static_cast<uint32_t>(rhs));
}

/**
 * @brief Bitwise NOT operator for WebViewFindOption.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 */
inline WebViewFindOption operator~(WebViewFindOption option)
{
  return static_cast<WebViewFindOption>(~static_cast<uint32_t>(option));
}

/**
 * @brief Enumeration for the error code of a page load failure.
 *
 * The values mirror the underlying web engine's load-error codes.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 * @supported TIZEN_LWE
 * @supported WINDOWS_LWE
 */
enum class WebViewPageLoadErrorCode
{
  /**
   * @brief Unknown error.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  UNKNOWN = 0,
  /**
   * @brief User canceled.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  CANCELED,
  /**
   * @brief Can't show the page for this MIME type.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  CANT_SUPPORT_MIMETYPE,
  /**
   * @brief File IO error.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  FAILED_FILE_IO,
  /**
   * @brief Cannot connect to the network.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  CANT_CONNECT,
  /**
   * @brief Failed to look up the host from the DNS.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  CANT_LOOKUP_HOST,
  /**
   * @brief Failed the SSL/TLS handshake.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  FAILED_TLS_HANDSHAKE,
  /**
   * @brief The received certificate is invalid.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  INVALID_CERTIFICATE,
  /**
   * @brief Connection timeout.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  REQUEST_TIMEOUT,
  /**
   * @brief Too many redirects.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  TOO_MANY_REDIRECTS,
  /**
   * @brief Too many requests during this load.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  TOO_MANY_REQUESTS,
  /**
   * @brief Malformed URL.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  BAD_URL,
  /**
   * @brief Unsupported scheme.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  UNSUPPORTED_SCHEME,
  /**
   * @brief User authentication failed on the server.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  AUTHENTICATION,
  /**
   * @brief The web server reported an internal error.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  INTERNAL_SERVER,
  /**
   * @brief Other error.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  OTHER,
};

/**
 * @brief Enumeration for the type of a page load failure.
 * @SINCE_3_0.0
 * @supported TIZEN_CHROMIUM
 * @supported TIZEN_LWE
 * @supported WINDOWS_LWE
 */
enum class WebViewPageLoadErrorType
{
  /**
   * @brief No error type.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  NONE,
  /**
   * @brief Internal error.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  INTERNAL,
  /**
   * @brief Network error.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   * @supported TIZEN_LWE
   * @supported WINDOWS_LWE
   */
  NETWORK,
  /**
   * @brief Policy error.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  POLICY,
  /**
   * @brief Plugin error.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  PLUGIN,
  /**
   * @brief Download error.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  DOWNLOAD,
  /**
   * @brief Print error.
   * @SINCE_3_0.0
   * @supported TIZEN_CHROMIUM
   */
  PRINT,
};

/**
 * @brief The severity of a web console message.
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
enum class WebConsoleMessageLevel : uint32_t
{
  /**
   * @brief Severity unavailable or unrecognized.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  UNKNOWN,

  /**
   * @brief General log.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  LOG,

  /**
   * @brief Warning.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  WARNING,

  /**
   * @brief Error.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  ERROR,

  /**
   * @brief Debug message.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  DEBUG,

  /**
   * @brief Informational message.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  INFO,
};

} // namespace Ui

} //namespace DALI_NAMESPACE
