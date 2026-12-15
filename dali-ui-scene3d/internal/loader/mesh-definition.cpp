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
#include <dali-ui-scene3d/internal/loader/mesh-definition.h>

// EXTERNAL INCLUDES
#include <dali/integration-api/debug.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/common/dali-utility.h>
#include <dali/public-api/object/property-map.h>
#include <dali/public-api/rendering/vertex-buffer.h>
#include <algorithm>
#include <cstring>
#include <limits>
#include <locale>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
namespace
{
/**
 * @brief Returns the byte size of a single scalar component for @p storage.
 *
 * @param[in] storage Scalar storage enum
 * @return Component size in bytes
 */
uint32_t GetComponentByteSize(MeshDefinition::ComponentStorage storage) noexcept
{
  switch(storage)
  {
    case MeshDefinition::ComponentStorage::S8:
    case MeshDefinition::ComponentStorage::U8:
      return 1u;
    case MeshDefinition::ComponentStorage::S16:
    case MeshDefinition::ComponentStorage::U16:
      return 2u;
    case MeshDefinition::ComponentStorage::U32:
    case MeshDefinition::ComponentStorage::FLOAT:
      return 4u;
  }
  return 0u;
}

/**
 * @brief Reads @p count elements of @p elementSize bytes from @p stream with optional @p byteStride.
 *
 * @param[in,out] stream Binary input stream
 * @param[in] byteOffset Starting byte offset in stream
 * @param[in] count Number of elements to read
 * @param[in] elementSize Byte size of one element
 * @param[in] byteStride Byte stride between elements (0 means tightly packed)
 * @param[out] outBytes Destination byte vector resized to count * elementSize
 * @return True if all elements were read successfully
 */
bool ReadStridedElements(std::iostream&        stream,
                         uint32_t              byteOffset,
                         uint32_t              count,
                         uint32_t              elementSize,
                         uint32_t              byteStride,
                         std::vector<uint8_t>& outBytes)
{
  if(count == 0u || elementSize == 0u)
  {
    return false;
  }
  const uint32_t effectiveStride = (byteStride == 0u) ? elementSize : byteStride;
  if(effectiveStride < elementSize)
  {
    return false;
  }

  const uint64_t totalPackedBytes = static_cast<uint64_t>(count) * elementSize;
  if(totalPackedBytes > static_cast<uint64_t>(std::numeric_limits<std::streamsize>::max()))
  {
    return false;
  }

  outBytes.resize(static_cast<size_t>(totalPackedBytes));
  stream.imbue(std::locale::classic());
  stream.clear();
  if(!stream.seekg(static_cast<std::streamoff>(byteOffset), std::ios::beg))
  {
    return false;
  }

  if(effectiveStride == elementSize)
  {
    return static_cast<bool>(stream.read(reinterpret_cast<char*>(outBytes.data()), static_cast<std::streamsize>(totalPackedBytes)));
  }

  const std::streamoff skipBytes = static_cast<std::streamoff>(effectiveStride - elementSize);
  uint8_t*             writePtr  = outBytes.data();
  for(uint32_t i = 0u; i < count; ++i)
  {
    if(!stream.read(reinterpret_cast<char*>(writePtr), static_cast<std::streamsize>(elementSize)))
    {
      return false;
    }
    writePtr += elementSize;
    if(i + 1u < count && !stream.seekg(skipBytes, std::ios::cur))
    {
      return false;
    }
  }
  return true;
}

/**
 * @brief Converts integer components of type T into float values via std::memcpy (normalized or direct cast).
 *
 * @tparam T Integer component type (int8_t, uint8_t, int16_t, uint16_t)
 * @param[in] rawBytes Tightly packed integer bytes
 * @param[in] totalScalars Total number of scalar components
 * @param[in] normalized Whether glTF integer normalization applies
 * @param[out] outFloatBytes Output byte vector containing float values
 * @return Normalization scale factor applied (1.0f if unnormalized)
 */
template<typename T>
float ConvertIntegersToFloatBytes(const std::vector<uint8_t>& rawBytes,
                                  size_t                      totalScalars,
                                  bool                        normalized,
                                  std::vector<uint8_t>&       outFloatBytes)
{
  outFloatBytes.resize(totalScalars * sizeof(float));
  const float scale = normalized ? (1.0f / static_cast<float>(std::numeric_limits<T>::max())) : 1.0f;

  for(size_t i = 0u; i < totalScalars; ++i)
  {
    T val = 0;
    std::memcpy(&val, rawBytes.data() + i * sizeof(T), sizeof(T));
    const float decoded = normalized ? Dali::Max(static_cast<float>(val) * scale, -1.0f) : static_cast<float>(val);
    std::memcpy(outFloatBytes.data() + i * sizeof(float), &decoded, sizeof(float));
  }
  return scale;
}

/**
 * @brief Applies optional glTF accessor min/max bounds to decoded float bytes via std::memcpy.
 *
 * @param[in] accessor Source accessor containing optional mMin / mMax
 * @param[in] normScale Scale factor used if accessor was normalized
 * @param[in,out] floatBytes Decoded float byte buffer
 */
void ClampToAccessorBounds(const MeshDefinition::Accessor& accessor, float normScale, std::vector<uint8_t>& floatBytes)
{
  const uint32_t compCount = accessor.mComponentCount;
  const bool     hasMin    = (accessor.mMin.size() == compCount);
  const bool     hasMax    = (accessor.mMax.size() == compCount);
  if(!hasMin && !hasMax)
  {
    return;
  }

  std::vector<float> scaledMin(compCount, 0.0f);
  std::vector<float> scaledMax(compCount, 0.0f);
  for(uint32_t c = 0u; c < compCount; ++c)
  {
    if(hasMin)
    {
      scaledMin[c] = (normScale == 1.0f) ? accessor.mMin[c] : Dali::Max(accessor.mMin[c] * normScale, -1.0f);
    }
    if(hasMax)
    {
      scaledMax[c] = (normScale == 1.0f) ? accessor.mMax[c] : Dali::Min(accessor.mMax[c] * normScale, 1.0f);
    }
  }

  for(uint32_t i = 0u; i < accessor.mCount; ++i)
  {
    const size_t elemByteBase = static_cast<size_t>(i) * compCount * sizeof(float);
    for(uint32_t c = 0u; c < compCount; ++c)
    {
      const size_t compByteOffset = elemByteBase + static_cast<size_t>(c) * sizeof(float);
      float        val            = 0.0f;
      std::memcpy(&val, floatBytes.data() + compByteOffset, sizeof(float));
      if(hasMin)
      {
        val = Dali::Max(val, scaledMin[c]);
      }
      if(hasMax)
      {
        val = Dali::Min(val, scaledMax[c]);
      }
      std::memcpy(floatBytes.data() + compByteOffset, &val, sizeof(float));
    }
  }
}

/**
 * @brief Decodes a float/quantized attribute accessor into tightly packed float bytes.
 *
 * @param[in] accessor Attribute accessor description
 * @param[in,out] buffers Available scene buffers
 * @param[out] outFloatBytes Output float byte buffer
 * @return True on success
 */
bool DecodeFloatAttribute(const MeshDefinition::Accessor& accessor,
                          std::vector<BufferDefinition>&  buffers,
                          std::vector<uint8_t>&           outFloatBytes)
{
  if(!accessor.IsDefined() ||
     accessor.mCount > (std::numeric_limits<size_t>::max() / sizeof(float)) / accessor.mComponentCount ||
     accessor.mBufferIdx >= buffers.size() ||
     !buffers[accessor.mBufferIdx].IsAvailable())
  {
    return false;
  }

  const uint32_t       compBytes   = GetComponentByteSize(accessor.mComponentStorage);
  const uint32_t       elementSize = compBytes * accessor.mComponentCount;
  std::vector<uint8_t> rawBytes;
  if(!ReadStridedElements(buffers[accessor.mBufferIdx].GetBufferStream(),
                          accessor.mByteOffset,
                          accessor.mCount,
                          elementSize,
                          accessor.mByteStride,
                          rawBytes))
  {
    return false;
  }

  const size_t totalScalars = static_cast<size_t>(accessor.mCount) * accessor.mComponentCount;
  float        normScale    = 1.0f;
  switch(accessor.mComponentStorage)
  {
    case MeshDefinition::ComponentStorage::FLOAT:
      outFloatBytes = std::move(rawBytes);
      break;
    case MeshDefinition::ComponentStorage::S8:
      normScale = ConvertIntegersToFloatBytes<int8_t>(rawBytes, totalScalars, accessor.mNormalized, outFloatBytes);
      break;
    case MeshDefinition::ComponentStorage::U8:
      normScale = ConvertIntegersToFloatBytes<uint8_t>(rawBytes, totalScalars, accessor.mNormalized, outFloatBytes);
      break;
    case MeshDefinition::ComponentStorage::S16:
      normScale = ConvertIntegersToFloatBytes<int16_t>(rawBytes, totalScalars, accessor.mNormalized, outFloatBytes);
      break;
    case MeshDefinition::ComponentStorage::U16:
      normScale = ConvertIntegersToFloatBytes<uint16_t>(rawBytes, totalScalars, accessor.mNormalized, outFloatBytes);
      break;
    case MeshDefinition::ComponentStorage::U32:
      return false;
  }

  ClampToAccessorBounds(accessor, normScale, outFloatBytes);
  return true;
}

/**
 * @brief Decodes an index accessor (U8 widened to U16, U16, or U32) into @p outRaw.
 *
 * @param[in] accessor Index accessor description
 * @param[in,out] buffers Available scene buffers
 * @param[out] outRaw Destination RawData
 * @return True on success
 */
bool DecodeIndexBuffer(const MeshDefinition::Accessor& accessor,
                       std::vector<BufferDefinition>&  buffers,
                       MeshDefinition::RawData&        outRaw)
{
  if(accessor.mBufferIdx >= buffers.size() || accessor.mComponentCount != 1u || !buffers[accessor.mBufferIdx].IsAvailable())
  {
    return false;
  }

  const uint32_t       compBytes = GetComponentByteSize(accessor.mComponentStorage);
  std::vector<uint8_t> rawBytes;
  if(!ReadStridedElements(buffers[accessor.mBufferIdx].GetBufferStream(),
                          accessor.mByteOffset,
                          accessor.mCount,
                          compBytes,
                          accessor.mByteStride,
                          rawBytes))
  {
    return false;
  }

  switch(accessor.mComponentStorage)
  {
    case MeshDefinition::ComponentStorage::U8:
    {
      outRaw.mIndices16.resize(accessor.mCount);
      for(uint32_t i = 0u; i < accessor.mCount; ++i)
      {
        outRaw.mIndices16[i] = static_cast<uint16_t>(rawBytes[i]);
      }
      return true;
    }
    case MeshDefinition::ComponentStorage::U16:
    {
      outRaw.mIndices16.resize(accessor.mCount);
      std::memcpy(outRaw.mIndices16.data(), rawBytes.data(), rawBytes.size());
      return true;
    }
    case MeshDefinition::ComponentStorage::U32:
    {
      outRaw.mIndices32.resize(accessor.mCount);
      std::memcpy(outRaw.mIndices32.data(), rawBytes.data(), rawBytes.size());
      return true;
    }
    default:
      return false;
  }
}
} // namespace

bool MeshDefinition::LoadRaw(std::vector<BufferDefinition>& buffers, RawData& outRaw) const
{
  outRaw = RawData{};

  if(!mPositions.IsDefined() || mPositions.mComponentCount != 3u)
  {
    DALI_LOG_ERROR("MeshDefinition missing valid VEC3 POSITION attribute\n");
    return false;
  }

  if(mIndices.IsDefined() && !DecodeIndexBuffer(mIndices, buffers, outRaw))
  {
    DALI_LOG_ERROR("MeshDefinition failed to decode index buffer\n");
    return false;
  }

  std::vector<uint8_t> positionBytes;
  if(!DecodeFloatAttribute(mPositions, buffers, positionBytes))
  {
    DALI_LOG_ERROR("MeshDefinition failed to decode POSITION attribute\n");
    return false;
  }

  const uint32_t vertexCount   = mPositions.mCount;
  constexpr auto kVec3ByteSize = sizeof(float) * 3u;
  Dali::Vector3  firstPos      = Dali::Vector3::ZERO;
  std::memcpy(firstPos.AsFloat(), positionBytes.data(), kVec3ByteSize);
  outRaw.aabbMin = firstPos;
  outRaw.aabbMax = firstPos;
  for(uint32_t i = 1u; i < vertexCount; ++i)
  {
    Dali::Vector3 pos = Dali::Vector3::ZERO;
    std::memcpy(pos.AsFloat(), positionBytes.data() + static_cast<size_t>(i) * kVec3ByteSize, kVec3ByteSize);
    outRaw.aabbMin.x = Dali::Min(outRaw.aabbMin.x, pos.x);
    outRaw.aabbMin.y = Dali::Min(outRaw.aabbMin.y, pos.y);
    outRaw.aabbMin.z = Dali::Min(outRaw.aabbMin.z, pos.z);
    outRaw.aabbMax.x = Dali::Max(outRaw.aabbMax.x, pos.x);
    outRaw.aabbMax.y = Dali::Max(outRaw.aabbMax.y, pos.y);
    outRaw.aabbMax.z = Dali::Max(outRaw.aabbMax.z, pos.z);
  }
  outRaw.hasPositions = true;
  outRaw.mAttribs.push_back(RawData::AttributeBuffer{"aPosition", Dali::Property::VECTOR3, vertexCount, std::move(positionBytes)});

  if(mNormals.IsDefined())
  {
    std::vector<uint8_t> normalBytes;
    if(mNormals.mComponentCount != 3u || mNormals.mCount != vertexCount || !DecodeFloatAttribute(mNormals, buffers, normalBytes))
    {
      DALI_LOG_ERROR("MeshDefinition failed to decode NORMAL attribute\n");
      return false;
    }
    outRaw.hasNormals = true;
    outRaw.mAttribs.push_back(RawData::AttributeBuffer{"aNormal", Dali::Property::VECTOR3, vertexCount, std::move(normalBytes)});
  }

  if(mTexCoords.IsDefined())
  {
    std::vector<uint8_t> texCoordBytes;
    if(mTexCoords.mComponentCount != 2u || mTexCoords.mCount != vertexCount || !DecodeFloatAttribute(mTexCoords, buffers, texCoordBytes))
    {
      DALI_LOG_ERROR("MeshDefinition failed to decode TEXCOORD_0 attribute\n");
      return false;
    }
    outRaw.hasTexCoords = true;
    outRaw.mAttribs.push_back(RawData::AttributeBuffer{"aTexCoord", Dali::Property::VECTOR2, vertexCount, std::move(texCoordBytes)});
  }

  if(mTangents.IsDefined())
  {
    std::vector<uint8_t> tangentBytes;
    if((mTangents.mComponentCount != 4u && mTangents.mComponentCount != 3u) ||
       mTangents.mCount != vertexCount ||
       !DecodeFloatAttribute(mTangents, buffers, tangentBytes))
    {
      DALI_LOG_ERROR("MeshDefinition failed to decode TANGENT attribute\n");
      return false;
    }
    if(mTangents.mComponentCount == 3u)
    {
      constexpr size_t     kVec3Bytes = sizeof(float) * 3u;
      constexpr size_t     kVec4Bytes = sizeof(float) * 4u;
      constexpr float      kDefaultW  = 1.0f;
      std::vector<uint8_t> widenedBytes(static_cast<size_t>(vertexCount) * kVec4Bytes);
      for(uint32_t i = 0u; i < vertexCount; ++i)
      {
        uint8_t* dst = widenedBytes.data() + static_cast<size_t>(i) * kVec4Bytes;
        std::memcpy(dst, tangentBytes.data() + static_cast<size_t>(i) * kVec3Bytes, kVec3Bytes);
        std::memcpy(dst + kVec3Bytes, &kDefaultW, sizeof(float));
      }
      tangentBytes = std::move(widenedBytes);
    }
    outRaw.hasTangents = true;
    outRaw.mAttribs.push_back(RawData::AttributeBuffer{"aTangent", Dali::Property::VECTOR4, vertexCount, std::move(tangentBytes)});
  }

  return true;
}

MeshGeometry MeshDefinition::LoadGpu(const RawData& raw) const
{
  MeshGeometry meshGeometry;
  meshGeometry.aabbMin      = raw.aabbMin;
  meshGeometry.aabbMax      = raw.aabbMax;
  meshGeometry.hasNormals   = raw.hasNormals;
  meshGeometry.hasTexCoords = raw.hasTexCoords;
  meshGeometry.hasTangents  = raw.hasTangents;

  if(raw.mAttribs.empty())
  {
    return meshGeometry;
  }

  meshGeometry.geometry = Dali::Geometry::New();
  meshGeometry.geometry.SetType(mPrimitiveType);

  if(!raw.mIndices32.empty())
  {
    meshGeometry.geometry.SetIndexBuffer(raw.mIndices32.data(), static_cast<uint32_t>(raw.mIndices32.size()));
  }
  else if(!raw.mIndices16.empty())
  {
    meshGeometry.geometry.SetIndexBuffer(raw.mIndices16.data(), static_cast<uint32_t>(raw.mIndices16.size()));
  }

  for(const auto& attrib : raw.mAttribs)
  {
    Dali::Property::Map format;
    format[Dali::Integration::ToDaliString(attrib.mName)] = attrib.mType;
    Dali::VertexBuffer vertexBuffer                       = Dali::VertexBuffer::New(format);
    vertexBuffer.SetData(attrib.mData.data(), attrib.mNumElements);
    meshGeometry.geometry.AddVertexBuffer(vertexBuffer);
  }

  return meshGeometry;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
