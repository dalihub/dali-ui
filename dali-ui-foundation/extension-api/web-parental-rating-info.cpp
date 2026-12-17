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
WebParentalRatingInfo::WebParentalRatingInfo() = default;

WebParentalRatingInfo::~WebParentalRatingInfo() = default;

WebParentalRatingInfo::WebParentalRatingInfo(const WebParentalRatingInfo& other)
: mImpl(other.mImpl ? new Impl(*other.mImpl) : nullptr)
{
}

WebParentalRatingInfo::WebParentalRatingInfo(WebParentalRatingInfo&& other) noexcept = default;

WebParentalRatingInfo& WebParentalRatingInfo::operator=(const WebParentalRatingInfo& other)
{
  if(this != &other)
  {
    mImpl.Reset(other.mImpl ? new Impl(*other.mImpl) : nullptr);
  }
  return *this;
}

WebParentalRatingInfo& WebParentalRatingInfo::operator=(WebParentalRatingInfo&& other) noexcept = default;

WebParentalRatingInfo::WebParentalRatingInfo(Impl* implementation)
: mImpl(implementation)
{
}

Dali::String WebParentalRatingInfo::GetRating() const
{
  return mImpl ? Dali::String(mImpl->data.rating.c_str()) : Dali::String();
}

Dali::String WebParentalRatingInfo::GetMediaUrl() const
{
  return mImpl ? Dali::String(mImpl->data.mediaUrl.c_str()) : Dali::String();
}
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
