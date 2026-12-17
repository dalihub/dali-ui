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
WebSubtitleTrackInfo::WebSubtitleTrackInfo() = default;

WebSubtitleTrackInfo::~WebSubtitleTrackInfo() = default;

WebSubtitleTrackInfo::WebSubtitleTrackInfo(const WebSubtitleTrackInfo& other)
: mImpl(other.mImpl ? new Impl(*other.mImpl) : nullptr)
{
}

WebSubtitleTrackInfo::WebSubtitleTrackInfo(WebSubtitleTrackInfo&& other) noexcept = default;

WebSubtitleTrackInfo& WebSubtitleTrackInfo::operator=(const WebSubtitleTrackInfo& other)
{
  if(this != &other)
  {
    mImpl.Reset(other.mImpl ? new Impl(*other.mImpl) : nullptr);
  }
  return *this;
}

WebSubtitleTrackInfo& WebSubtitleTrackInfo::operator=(WebSubtitleTrackInfo&& other) noexcept = default;

WebSubtitleTrackInfo::WebSubtitleTrackInfo(Impl* implementation)
: mImpl(implementation)
{
}

int32_t WebSubtitleTrackInfo::GetId() const
{
  return mImpl ? mImpl->data.id : 0;
}

Dali::String WebSubtitleTrackInfo::GetUrl() const
{
  return mImpl ? Dali::String(mImpl->data.url.c_str()) : Dali::String();
}

Dali::String WebSubtitleTrackInfo::GetLanguage() const
{
  return mImpl ? Dali::String(mImpl->data.language.c_str()) : Dali::String();
}
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
