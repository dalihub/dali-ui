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
WebSubtitleData::WebSubtitleData() = default;

WebSubtitleData::~WebSubtitleData() = default;

WebSubtitleData::WebSubtitleData(const WebSubtitleData& other)
: mImpl(other.mImpl ? new Impl(*other.mImpl) : nullptr)
{
}

WebSubtitleData::WebSubtitleData(WebSubtitleData&& other) noexcept = default;

WebSubtitleData& WebSubtitleData::operator=(const WebSubtitleData& other)
{
  if(this != &other)
  {
    mImpl.Reset(other.mImpl ? new Impl(*other.mImpl) : nullptr);
  }
  return *this;
}

WebSubtitleData& WebSubtitleData::operator=(WebSubtitleData&& other) noexcept = default;

WebSubtitleData::WebSubtitleData(Impl* implementation)
: mImpl(implementation)
{
}

int32_t WebSubtitleData::GetTrackId() const
{
  return mImpl ? mImpl->data.trackId : 0;
}

double WebSubtitleData::GetTimestamp() const
{
  return mImpl ? mImpl->data.timestamp : 0.0;
}

const uint8_t* WebSubtitleData::GetData() const
{
  return (mImpl && !mImpl->data.data.empty()) ? mImpl->data.data.data() : nullptr;
}

uint32_t WebSubtitleData::GetDataSize() const
{
  return mImpl ? static_cast<uint32_t>(mImpl->data.data.size()) : 0u;
}
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
