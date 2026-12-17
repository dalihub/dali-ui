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
WebDownloadableFontDescriptor::WebDownloadableFontDescriptor() = default;

WebDownloadableFontDescriptor::~WebDownloadableFontDescriptor() = default;

WebDownloadableFontDescriptor::WebDownloadableFontDescriptor(const WebDownloadableFontDescriptor& other)
: mImpl(other.mImpl ? new Impl(*other.mImpl) : nullptr)
{
}

WebDownloadableFontDescriptor::WebDownloadableFontDescriptor(WebDownloadableFontDescriptor&& other) noexcept = default;

WebDownloadableFontDescriptor& WebDownloadableFontDescriptor::operator=(const WebDownloadableFontDescriptor& other)
{
  if(this != &other)
  {
    mImpl.Reset(other.mImpl ? new Impl(*other.mImpl) : nullptr);
  }
  return *this;
}

WebDownloadableFontDescriptor& WebDownloadableFontDescriptor::operator=(WebDownloadableFontDescriptor&& other) noexcept = default;

WebDownloadableFontDescriptor::WebDownloadableFontDescriptor(Impl* implementation)
: mImpl(implementation)
{
}

Dali::String WebDownloadableFontDescriptor::GetSchemeIdUri() const
{
  return mImpl ? Dali::String(mImpl->data.schemeIdUri.c_str()) : Dali::String();
}

Dali::String WebDownloadableFontDescriptor::GetValue() const
{
  return mImpl ? Dali::String(mImpl->data.value.c_str()) : Dali::String();
}

Dali::String WebDownloadableFontDescriptor::GetData() const
{
  return mImpl ? Dali::String(mImpl->data.data.c_str()) : Dali::String();
}

int32_t WebDownloadableFontDescriptor::GetPropertyType() const
{
  return mImpl ? mImpl->data.propertyType : 0;
}
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
