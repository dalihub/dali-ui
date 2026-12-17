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
WebMediaPlaybackInfo::~WebMediaPlaybackInfo() = default;

WebMediaPlaybackInfo::WebMediaPlaybackInfo(Impl* implementation)
: mImpl(implementation)
{
}

Dali::String WebMediaPlaybackInfo::GetUrl() const
{
  return Dali::String(mImpl->info.GetUrl().c_str());
}

Dali::String WebMediaPlaybackInfo::GetMimeType() const
{
  return Dali::String(mImpl->info.GetMimeType().c_str());
}

int32_t WebMediaPlaybackInfo::GetMediaId() const
{
  return mImpl->info.GetMediaId();
}

WebHardwareDecoder WebMediaPlaybackInfo::GetDecoder() const
{
  switch(mImpl->info.GetDecoder())
  {
    case Dali::WebEngineBrowserMediaView::HardwareDecoder::MAIN:
    {
      return WebHardwareDecoder::MAIN;
    }
    case Dali::WebEngineBrowserMediaView::HardwareDecoder::SUB:
    {
      return WebHardwareDecoder::SUB;
    }
    case Dali::WebEngineBrowserMediaView::HardwareDecoder::BOTH:
    {
      return WebHardwareDecoder::BOTH;
    }
    case Dali::WebEngineBrowserMediaView::HardwareDecoder::NONE:
    default:
    {
      return WebHardwareDecoder::NONE;
    }
  }
}

void WebMediaPlaybackInfo::SetTranslatedUrl(const Dali::String& url)
{
  mImpl->info.SetTranslatedUrl(std::string(url.CStr()));
}

void WebMediaPlaybackInfo::SetDrmInfo(const Dali::String& drmInfo)
{
  mImpl->info.SetDrmInfo(std::string(drmInfo.CStr()));
}

void WebMediaPlaybackInfo::SetMediaResourceAcquired(bool acquired)
{
  mImpl->info.SetMediaResourceAcquired(acquired);
}
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
