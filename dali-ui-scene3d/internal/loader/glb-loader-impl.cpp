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
#include <dali-ui-scene3d/internal/loader/glb-loader-impl.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/adaptor-framework/file-stream.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/common/dali-vector.h>
#include <limits>
#include <locale>
#include <string_view>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/gltf2-util.h>
#include <dali-ui-scene3d/internal/loader/utils.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
namespace
{
constexpr uint32_t GLB_MAGIC         = 0x46546C67u;
constexpr uint32_t GLB_VERSION_2     = 2u;
constexpr uint32_t GLB_JSON_CHUNK_ID = 0x4E4F534Au;
constexpr uint32_t GLB_BIN_CHUNK_ID  = 0x004E4942u;

struct GlbHeader
{
  uint32_t mMagic{0u};
  uint32_t mVersion{0u};
  uint32_t mLength{0u};
};

struct GlbChunkHeader
{
  uint32_t mChunkLength{0u};
  uint32_t mChunkType{0u};
};

/**
 * @brief Reads a single typed GLB chunk from @p stream within @p containerLength.
 *
 * @param[in,out] stream Input binary stream
 * @param[in] containerLength Declared GLB total byte length
 * @param[in] expectedType Expected 4-byte GLB chunk identifier
 * @param[out] outBytes Destination Dali::Vector<uint8_t> receiving chunk payload
 * @return True if chunk header and payload were valid and read completely
 */
bool ReadGlbChunk(std::istream& stream, uint32_t containerLength, uint32_t expectedType, Dali::Vector<uint8_t>& outBytes)
{
  const auto currentPos = stream.tellg();
  if(currentPos < 0 || static_cast<uint64_t>(currentPos) > containerLength ||
     containerLength - static_cast<uint32_t>(currentPos) < sizeof(GlbChunkHeader))
  {
    return false;
  }

  const uint32_t remainingAfterHeader = containerLength - static_cast<uint32_t>(currentPos) - static_cast<uint32_t>(sizeof(GlbChunkHeader));
  GlbChunkHeader header{};
  if(!stream.read(reinterpret_cast<char*>(&header), sizeof(header)) ||
     header.mChunkType != expectedType ||
     header.mChunkLength > remainingAfterHeader ||
     static_cast<uint64_t>(header.mChunkLength) > static_cast<uint64_t>(std::numeric_limits<std::streamsize>::max()))
  {
    return false;
  }

  outBytes.Resize(header.mChunkLength);
  if(header.mChunkLength == 0u)
  {
    return true;
  }
  return static_cast<bool>(stream.read(reinterpret_cast<char*>(outBytes.Data()), static_cast<std::streamsize>(header.mChunkLength)));
}
} // namespace

bool GlbLoaderImpl::LoadModel(const Dali::String& url, LoadResult& result)
{
  const std::string stdUrl = Dali::Integration::ToStdString(url);
  Dali::FileStream  fileStream(stdUrl, Dali::FileStream::READ | Dali::FileStream::BINARY);
  auto&             stream = fileStream.GetStream();
  stream.imbue(std::locale::classic());
  if(!stream.rdbuf() || !stream.rdbuf()->in_avail())
  {
    DALI_LOG_ERROR("Failed to open GLB file '%s'\n", stdUrl.c_str());
    return false;
  }

  stream.clear();
  stream.seekg(0, std::ios::end);
  const auto fileEnd = stream.tellg();
  stream.seekg(0, std::ios::beg);

  GlbHeader glbHeader{};
  if(!stream.good() ||
     fileEnd <= 0 ||
     !stream.read(reinterpret_cast<char*>(&glbHeader), sizeof(glbHeader)) ||
     glbHeader.mMagic != GLB_MAGIC ||
     glbHeader.mVersion != GLB_VERSION_2 ||
     glbHeader.mLength < sizeof(GlbHeader) ||
     static_cast<uint64_t>(glbHeader.mLength) > static_cast<uint64_t>(fileEnd))
  {
    DALI_LOG_ERROR("Invalid GLB header in '%s'\n", stdUrl.c_str());
    return false;
  }

  Dali::Vector<uint8_t> jsonBytes;
  if(!ReadGlbChunk(stream, glbHeader.mLength, GLB_JSON_CHUNK_ID, jsonBytes) || jsonBytes.Empty())
  {
    DALI_LOG_ERROR("Invalid GLB JSON chunk in '%s'\n", stdUrl.c_str());
    return false;
  }

  size_t jsonLength = jsonBytes.Count();
  while(jsonLength > 0u && jsonBytes[jsonLength - 1u] == 0u)
  {
    --jsonLength;
  }

  uint64_t              currentOffset = sizeof(GlbHeader) + sizeof(GlbChunkHeader) + static_cast<uint64_t>(jsonBytes.Count());
  uint32_t              chunkIndex    = 1u;
  bool                  hasBinChunk   = false;
  Dali::Vector<uint8_t> binaryChunkBuffer;

  while(currentOffset < glbHeader.mLength)
  {
    if(glbHeader.mLength - currentOffset < sizeof(GlbChunkHeader))
    {
      DALI_LOG_ERROR("Truncated GLB chunk header in '%s'\n", stdUrl.c_str());
      return false;
    }

    GlbChunkHeader chunkHeader{};
    if(!stream.read(reinterpret_cast<char*>(&chunkHeader), sizeof(chunkHeader)))
    {
      DALI_LOG_ERROR("Failed reading GLB chunk header in '%s'\n", stdUrl.c_str());
      return false;
    }
    currentOffset += sizeof(GlbChunkHeader);

    if(chunkHeader.mChunkLength > glbHeader.mLength - currentOffset ||
       static_cast<uint64_t>(chunkHeader.mChunkLength) > static_cast<uint64_t>(std::numeric_limits<std::streamsize>::max()))
    {
      DALI_LOG_ERROR("GLB chunk length exceeds container in '%s'\n", stdUrl.c_str());
      return false;
    }

    if(chunkHeader.mChunkType == GLB_JSON_CHUNK_ID)
    {
      DALI_LOG_ERROR("Duplicate GLB JSON chunk in '%s'\n", stdUrl.c_str());
      return false;
    }
    else if(chunkHeader.mChunkType == GLB_BIN_CHUNK_ID)
    {
      if(chunkIndex != 1u || hasBinChunk)
      {
        DALI_LOG_ERROR("Misplaced or duplicate GLB BIN chunk in '%s'\n", stdUrl.c_str());
        return false;
      }
      binaryChunkBuffer.Resize(chunkHeader.mChunkLength);
      if(chunkHeader.mChunkLength > 0u &&
         !stream.read(reinterpret_cast<char*>(binaryChunkBuffer.Data()), static_cast<std::streamsize>(chunkHeader.mChunkLength)))
      {
        DALI_LOG_ERROR("Failed reading GLB BIN chunk in '%s'\n", stdUrl.c_str());
        return false;
      }
      hasBinChunk = true;
    }
    else
    {
      if(chunkHeader.mChunkLength > 0u &&
         !stream.seekg(static_cast<std::streamoff>(chunkHeader.mChunkLength), std::ios::cur))
      {
        DALI_LOG_ERROR("Failed skipping unknown GLB chunk in '%s'\n", stdUrl.c_str());
        return false;
      }
    }

    currentOffset += chunkHeader.mChunkLength;
    ++chunkIndex;
  }

  // Keep jsonDoc alive for the entire lifetime of gltfDoc so string_views remain valid.
  Json::JsonDocument jsonDoc;
  if(!jsonDoc.Parse(std::string_view(reinterpret_cast<const char*>(jsonBytes.Data()), jsonLength)))
  {
    DALI_LOG_ERROR("Failed to parse GLB JSON in '%s'\n", stdUrl.c_str());
    return false;
  }

  Gltf2::Document gltfDoc;
  if(!Gltf2Util::ParseDocument(jsonDoc, gltfDoc))
  {
    DALI_LOG_ERROR("Invalid glTF 2.0 document in '%s'\n", stdUrl.c_str());
    return false;
  }

  const std::string resolvedResourceDir = !mResourceDirectoryUrl.empty()
                                            ? mResourceDirectoryUrl
                                            : ExtractParentDirectory(stdUrl);
  return Gltf2Util::ConvertDocumentToLoadResult(
    gltfDoc,
    resolvedResourceDir,
    hasBinChunk ? &binaryChunkBuffer : nullptr,
    result);
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
