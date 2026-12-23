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
#include <dali/public-api/object/property-map.h>
#include <cstdint>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Integration
{
class WebProfileImpl;
}
namespace Extension
{
/**
 * @brief A web resource request that can be retained for a later response.
 *
 * Copies refer to the same request and share its response progress.
 * Request information remains readable after cancellation or engine shutdown.
 * Further response writes are rejected once a full response is submitted,
 * a chunked response is finished, or the request ends.
 * If the request is neither answered nor retained, normal loading continues
 * when the interception callback returns. Releasing the last retained copy
 * without responding sends an empty HTTP 503 response, or finishes an active
 * chunked response.
 * A value can be used, copied, and released on any thread, except Ignore().
 * @SINCE_3_0.3
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebRequest
{
public:
  /**
   * @brief Creates an empty value.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  WebRequest();

  /**
   * @brief Destroys the value.
   * @SINCE_3_0.3
   * @supported TIZEN_CHROMIUM
   */
  ~WebRequest();

  /**
   * @brief Copies the value, referring to the same request.
   * @SINCE_3_0.3
   * @param[in] other The source request value
   * @supported TIZEN_CHROMIUM
   */
  WebRequest(const WebRequest& other);

  /**
   * @brief Moves the value, leaving the source empty.
   * @SINCE_3_0.3
   * @param[in] other The source request value
   * @supported TIZEN_CHROMIUM
   */
  WebRequest(WebRequest&& other) noexcept;

  /**
   * @brief Copies the value, referring to the same request.
   * @SINCE_3_0.3
   * @param[in] other The source request value
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebRequest& operator=(const WebRequest& other);

  /**
   * @brief Moves the value, leaving the source empty.
   * @SINCE_3_0.3
   * @param[in] other The source request value
   * @return A reference to this value
   * @supported TIZEN_CHROMIUM
   */
  WebRequest& operator=(WebRequest&& other) noexcept;

  /**
   * @brief Returns the request identity, independent of its URL.
   * @SINCE_3_0.3
   * @return The request ID, or 0 if this object is empty, including after a move
   * @supported TIZEN_CHROMIUM
   */
  uint64_t GetRequestId() const;

  /**
   * @brief Returns the originating WebView's Actor ID.
   *
   * The ID does not indicate whether the view is still alive.
   * @SINCE_3_0.3
   * @return The originating Actor ID, or 0 if unavailable
   * @supported TIZEN_CHROMIUM
   */
  uint32_t GetWebViewId() const;

  /**
   * @brief Returns the request URL.
   * @SINCE_3_0.3
   * @return The request URL, or an empty string if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetUrl() const;

  /**
   * @brief Returns the HTTP request method.
   * @SINCE_3_0.3
   * @return The request method, or an empty string if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::String GetMethod() const;

  /**
   * @brief Returns a copy of the request headers.
   * @SINCE_3_0.3
   * @return A copy of the request headers, or an empty map if this object is empty
   * @supported TIZEN_CHROMIUM
   */
  Dali::Property::Map GetHeaders() const;

  /**
   * @brief Allows normal loading to proceed without a custom response.
   *
   * Call only from the interception callback, on its calling thread.
   * Once called, this request can no longer be answered by the application.
   * @SINCE_3_0.3
   * @return True if accepted, false if normal loading cannot be requested
   * @supported TIZEN_CHROMIUM
   */
  bool Ignore();

  /**
   * @brief Sets the status before response submission or streaming.
   * @SINCE_3_0.3
   * @param[in] code HTTP status code (100 to 599)
   * @param[in] text HTTP reason phrase
   * @return True if accepted, false if rejected or the request is unavailable
   * @supported TIZEN_CHROMIUM
   */
  bool SetResponseStatus(int32_t code, const Dali::String& text);

  /**
   * @brief Adds a response header before submitting the body or starting a chunked response.
   * @SINCE_3_0.3
   * @param[in] name Header name
   * @param[in] value Header value
   * @return True if accepted, false if rejected or the request is unavailable
   * @supported TIZEN_CHROMIUM
   */
  bool AddResponseHeader(const Dali::String& name, const Dali::String& value);

  /**
   * @brief Adds response headers from a string-name/string-value map.
   *
   * Invalid key or value types are rejected before any headers are added.
   * If adding a header fails, earlier additions may remain in the response.
   * @SINCE_3_0.3
   * @param[in] headers String-name/string-value map
   * @return True if every header was added, false otherwise
   * @supported TIZEN_CHROMIUM
   */
  bool AddResponseHeaders(const Dali::Property::Map& headers);

  /**
   * @brief Submits a complete response.
   *
   * The header and body buffers may be released or reused after this call returns.
   *
   * A null body with nonzero length is rejected without ending response
   * handling. Corrected arguments may be retried while the request still
   * accepts a complete response.
   * HTTP header syntax is not validated.
   *
   * Once submission is attempted, the response cannot be modified or
   * resubmitted, even if submission fails. Cannot be used with chunked responses.
   * @SINCE_3_0.3
   * @param[in] headers Serialized HTTP headers with CRLF lines and final empty line
   * @param[in] body Binary body, or null for an empty body
   * @param[in] length Body length in bytes
   * @return True if submitted; false for invalid arguments, an unavailable
   * request, or submission failure. True does not guarantee delivery.
   * @supported TIZEN_CHROMIUM
   */
  bool SetResponse(const Dali::String& headers, const uint8_t* body, uint32_t length);

  /**
   * @brief Responds with the complete body using the previously configured status and headers.
   *
   * The body buffer may be released or reused after this call returns.
   *
   * A null body with nonzero length is rejected without ending response
   * handling. Corrected arguments may be retried while the request still
   * accepts a complete response.
   *
   * Once submission is attempted, the response cannot be modified or
   * resubmitted, even if submission fails. Cannot be used with chunked responses.
   * @SINCE_3_0.3
   * @param[in] body Binary body, or null for an empty body
   * @param[in] length Body length in bytes
   * @return True if submitted; false for invalid arguments, an unavailable
   * request, or submission failure. True does not guarantee delivery.
   * @supported TIZEN_CHROMIUM
   */
  bool SetResponseBody(const uint8_t* body, uint32_t length);

  /**
   * @brief Writes a response body chunk after the interception callback has returned.
   *
   * The buffer may be released or reused after this call returns. Status and headers cannot be changed after the
   * first nonempty chunk.
   * Invalid body/length combinations are rejected without ending response
   * handling. A failure while writing stops further
   * writes. Finishing with a null body and length 0 also returns false.
   * @SINCE_3_0.3
   * @param[in] body Chunk data; pass null with length 0 to finish
   * @param[in] length Chunk length in bytes
   * @return True if the chunk was accepted; false if rejected, writing stopped,
   * or the response finished. True does not guarantee delivery.
   * @supported TIZEN_CHROMIUM
   */
  bool WriteResponseChunk(const uint8_t* body, uint32_t length);

  /**
   * @brief Returns the request body.
   *
   * Call only from the interception callback, on its calling thread.
   * @SINCE_3_0.6
   * @return A pointer to the body, or nullptr if there is no body or this is not called from the interception callback
   * @note The data is owned by the web engine and is valid only until the interception callback returns.
   * Copy the data to use it after the callback returns.
   * @note This is not implemented on the WV-based Chromium engine yet. nullptr is returned there.
   * @see GetBodySize()
   * @supported TIZEN_CHROMIUM
   */
  const uint8_t* GetBody() const;

  /**
   * @brief Returns the size of the request body in bytes.
   *
   * Call only from the interception callback, on its calling thread.
   * @SINCE_3_0.6
   * @return The size of the body in bytes, or 0 if this object is empty or this is not called from the interception callback
   * @note This is not implemented on the WV-based Chromium engine yet. 0 is returned there.
   * @supported TIZEN_CHROMIUM
   */
  uint32_t GetBodySize() const;

private:
  friend class Integration::WebProfileImpl;
  struct Impl;
  explicit DALI_INTERNAL WebRequest(Impl* implementation);
  Dali::UniquePtr<Impl>  mImpl;
};
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
