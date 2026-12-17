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
WebAudioTracksInfo::WebAudioTracksInfo() = default;

WebAudioTracksInfo::~WebAudioTracksInfo() = default;

WebAudioTracksInfo::WebAudioTracksInfo(const WebAudioTracksInfo& other)
: mImpl(other.mImpl ? new Impl(*other.mImpl) : nullptr)
{
}

WebAudioTracksInfo::WebAudioTracksInfo(WebAudioTracksInfo&& other) noexcept = default;

WebAudioTracksInfo& WebAudioTracksInfo::operator=(const WebAudioTracksInfo& other)
{
  if(this != &other)
  {
    mImpl.Reset(other.mImpl ? new Impl(*other.mImpl) : nullptr);
  }
  return *this;
}

WebAudioTracksInfo& WebAudioTracksInfo::operator=(WebAudioTracksInfo&& other) noexcept = default;

WebAudioTracksInfo::WebAudioTracksInfo(Impl* implementation)
: mImpl(implementation)
{
}

int32_t WebAudioTracksInfo::GetMediaId() const
{
  return mImpl ? mImpl->data.mediaId : 0;
}

uint32_t WebAudioTracksInfo::GetTrackCount() const
{
  return mImpl ? mImpl->data.trackCount : 0u;
}
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
