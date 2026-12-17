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

#include <dali-ui-foundation/internal/web-browser-media-data.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Extension
{
WebDrmError::WebDrmError() = default;

WebDrmError::~WebDrmError() = default;

WebDrmError::WebDrmError(const WebDrmError& other)
: mImpl(other.mImpl ? new Impl(*other.mImpl) : nullptr)
{
}

WebDrmError::WebDrmError(WebDrmError&& other) noexcept = default;

WebDrmError& WebDrmError::operator=(const WebDrmError& other)
{
  if(this != &other)
  {
    mImpl.Reset(other.mImpl ? new Impl(*other.mImpl) : nullptr);
  }
  return *this;
}

WebDrmError& WebDrmError::operator=(WebDrmError&& other) noexcept = default;

WebDrmError::WebDrmError(Impl* implementation)
: mImpl(implementation)
{
}

int32_t WebDrmError::GetCode() const
{
  return mImpl ? mImpl->data.code : 0;
}

Dali::String WebDrmError::GetDescription() const
{
  return mImpl ? Dali::String(mImpl->data.description.c_str()) : Dali::String();
}
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
