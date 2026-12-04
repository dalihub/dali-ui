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
#include <dali/public-api/signals/callback.h>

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
 * @brief Certificate error that triggered a certificate policy decision.
 *
 * New values may be added in later versions. Treat unrecognized values like UNKNOWN.
 * @SINCE_3_0.5
 * @supported TIZEN_CHROMIUM
 */
enum class WebCertificateError
{
  UNKNOWN,                    ///< The error is unknown or unavailable.
  COMMON_NAME_INVALID,        ///< The certificate's common name does not match the host name.
  DATE_INVALID,               ///< The certificate is expired or not yet valid.
  AUTHORITY_INVALID,          ///< The certificate is signed by an untrusted authority.
  NO_REVOCATION_MECHANISM,    ///< The certificate has no revocation mechanism.
  UNABLE_TO_CHECK_REVOCATION, ///< The certificate's revocation status could not be checked.
  REVOKED,                    ///< The certificate has been revoked.
  INVALID,                    ///< The certificate is invalid.
  WEAK_ALGORITHM,             ///< The certificate is signed with a weak algorithm.
  NON_UNIQUE_NAME,            ///< The host name is not unique.
  WEAK_KEY,                   ///< The certificate contains a weak key.
  PINNED_KEY_NOT_IN_CHAIN,    ///< The certificate chain does not contain a pinned key.
  NAME_VIOLATION,             ///< The certificate violates name constraints.
  VALIDITY_TOO_LONG           ///< The certificate's validity period is too long.
};

/**
 * @brief Inspects a certificate error and decides whether the request may continue.
 *
 * The object is valid only during the synchronous certificate confirmation callback.
 * If the application makes no decision, the engine applies its default policy.
 * @SINCE_3_0.5
 * @supported TIZEN_CHROMIUM
 */
class DALI_UI_API WebCertificatePolicyDecision
{
public:
  /**
   * @brief Destroys the decision.
   * @SINCE_3_0.5
   * @supported TIZEN_CHROMIUM
   */
  ~WebCertificatePolicyDecision();

  WebCertificatePolicyDecision(const WebCertificatePolicyDecision&)            = delete;
  WebCertificatePolicyDecision(WebCertificatePolicyDecision&&)                 = delete;
  WebCertificatePolicyDecision& operator=(const WebCertificatePolicyDecision&) = delete;
  WebCertificatePolicyDecision& operator=(WebCertificatePolicyDecision&&)      = delete;

  /**
   * @brief Returns whether the request belongs to the main frame.
   * @SINCE_3_0.5
   * @return True for a main frame request, false for a sub-resource request
   * @supported TIZEN_CHROMIUM
   */
  bool IsFromMainFrame() const;

  /**
   * @brief Returns the certificate error.
   * @SINCE_3_0.5
   * @return The certificate error, or WebCertificateError::UNKNOWN if unavailable
   * @supported TIZEN_CHROMIUM
   */
  WebCertificateError GetError() const;

  /**
   * @brief Allows the request to continue despite the certificate error.
   * @SINCE_3_0.5
   * @supported TIZEN_CHROMIUM
   */
  void Allow();

  /**
   * @brief Denies the request because of the certificate error.
   * @SINCE_3_0.5
   * @supported TIZEN_CHROMIUM
   */
  void Deny();

private:
  friend class Integration::WebViewImpl;
  struct Impl;
  DALI_INTERNAL WebCertificatePolicyDecision(bool isFromMainFrame, WebCertificateError error, Dali::Callback<void(bool)> decide);

  Dali::UniquePtr<Impl> mImpl;
};

} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
