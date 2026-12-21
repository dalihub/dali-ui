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
WebDrmInitCompletionInfo::~WebDrmInitCompletionInfo() = default;

WebDrmInitCompletionInfo::WebDrmInitCompletionInfo(Impl* implementation)
: mImpl(implementation)
{
}

const uint8_t* WebDrmInitCompletionInfo::GetPsshData() const
{
  return mImpl->info.GetPsshData();
}

uint32_t WebDrmInitCompletionInfo::GetPsshDataSize() const
{
  return mImpl->info.GetPsshDataSize();
}

void WebDrmInitCompletionInfo::SetDecryptor(uint64_t decryptor)
{
  mImpl->info.SetDecryptor(decryptor);
}
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
