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

// CLASS HEADER
#include <dali-ui-scene3d/internal/loader/buffer-definition.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/adaptor-framework/file-stream.h>
#include <dali/integration-api/debug.h>
#include <locale>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/utils.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
struct BufferDefinition::Impl
{
  Dali::Vector<uint8_t>             mBuffer;
  std::unique_ptr<Dali::FileStream> mStream;
  bool                              mLoadAttempted{false};
};

BufferDefinition::BufferDefinition(std::string resourcePath, std::string uri, uint32_t byteLength)
: mImpl(std::make_unique<Impl>()),
  mResourcePath(std::move(resourcePath)),
  mUri(std::move(uri)),
  mByteLength(byteLength),
  mIsEmbedded(false)
{
}

BufferDefinition::BufferDefinition(Dali::Vector<uint8_t>&& embeddedBuffer)
: mImpl(std::make_unique<Impl>()),
  mByteLength(static_cast<uint32_t>(embeddedBuffer.Count())),
  mIsEmbedded(true)
{
  mImpl->mBuffer        = std::move(embeddedBuffer);
  mImpl->mLoadAttempted = true;
  if(!mImpl->mBuffer.Empty())
  {
    mImpl->mStream = std::make_unique<Dali::FileStream>(
      mImpl->mBuffer.Data(),
      mImpl->mBuffer.Count(),
      Dali::FileStream::READ | Dali::FileStream::BINARY);
    mImpl->mStream->GetStream().imbue(std::locale::classic());
  }
}

BufferDefinition::~BufferDefinition() = default;

BufferDefinition::BufferDefinition(BufferDefinition&& other) noexcept            = default;
BufferDefinition& BufferDefinition::operator=(BufferDefinition&& other) noexcept = default;

void BufferDefinition::SetResourcePath(const std::string& resourcePath)
{
  if(!mIsEmbedded && mResourcePath != resourcePath)
  {
    mResourcePath = resourcePath;
    if(mImpl)
    {
      mImpl->mStream.reset();
      mImpl->mLoadAttempted = false;
    }
  }
}

bool BufferDefinition::IsEmbedded() const noexcept
{
  return mIsEmbedded;
}

bool BufferDefinition::IsAvailable()
{
  EnsureLoaded();
  return mImpl && mImpl->mStream != nullptr;
}

std::iostream& BufferDefinition::GetBufferStream()
{
  EnsureLoaded();
  DALI_ASSERT_ALWAYS(mImpl && mImpl->mStream && "BufferDefinition::GetBufferStream called on unavailable buffer");
  auto& stream = mImpl->mStream->GetStream();
  stream.imbue(std::locale::classic());
  return stream;
}

void BufferDefinition::EnsureLoaded()
{
  if(!mImpl || mImpl->mLoadAttempted)
  {
    return;
  }
  mImpl->mLoadAttempted = true;

  if(mUri.empty())
  {
    return;
  }

  const std::string fullPath  = (mUri.front() == '/') ? mUri : (EnsureTrailingSlash(mResourcePath) + mUri);
  auto              candidate = std::make_unique<Dali::FileStream>(fullPath, Dali::FileStream::READ | Dali::FileStream::BINARY);
  auto&             stream    = candidate->GetStream();
  stream.imbue(std::locale::classic());
  if(!stream.rdbuf() || !stream.rdbuf()->in_avail())
  {
    DALI_LOG_ERROR("Failed to open binary buffer '%s'\n", fullPath.c_str());
    return;
  }

  stream.clear();
  stream.seekg(0, std::ios::end);
  const auto actualLength = stream.tellg();
  stream.seekg(0, std::ios::beg);
  if(!stream.good() || actualLength < 0 || (mByteLength > 0u && static_cast<uint64_t>(actualLength) < mByteLength))
  {
    DALI_LOG_ERROR("Binary buffer '%s' is unreadable or shorter than expected (%u bytes)\n", fullPath.c_str(), mByteLength);
    return;
  }

  mImpl->mStream = std::move(candidate);
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
