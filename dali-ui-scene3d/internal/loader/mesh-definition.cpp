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
#include <dali/public-api/images/pixel.h>
#include <dali/public-api/math/math-utils.h>
#include <dali/public-api/object/property-map.h>
#include <dali/public-api/rendering/texture.h>
#include <dali/public-api/rendering/vertex-buffer.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <locale>
#include <memory>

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

bool DecodeRawToFloatBytes(MeshDefinition::ComponentStorage storage,
                           const std::vector<uint8_t>&      rawBytes,
                           size_t                           totalScalars,
                           bool                             normalized,
                           std::vector<uint8_t>&            outFloatBytes,
                           float&                           outNormScale)
{
  outNormScale = 1.0f;
  switch(storage)
  {
    case MeshDefinition::ComponentStorage::FLOAT:
      outFloatBytes = rawBytes;
      return true;
    case MeshDefinition::ComponentStorage::S8:
      outNormScale = ConvertIntegersToFloatBytes<int8_t>(rawBytes, totalScalars, normalized, outFloatBytes);
      return true;
    case MeshDefinition::ComponentStorage::U8:
      outNormScale = ConvertIntegersToFloatBytes<uint8_t>(rawBytes, totalScalars, normalized, outFloatBytes);
      return true;
    case MeshDefinition::ComponentStorage::S16:
      outNormScale = ConvertIntegersToFloatBytes<int16_t>(rawBytes, totalScalars, normalized, outFloatBytes);
      return true;
    case MeshDefinition::ComponentStorage::U16:
      outNormScale = ConvertIntegersToFloatBytes<uint16_t>(rawBytes, totalScalars, normalized, outFloatBytes);
      return true;
    case MeshDefinition::ComponentStorage::U32:
      return false;
  }
  return false;
}

bool DecodeSparseIndices(const MeshDefinition::SparseAccessor& sparse,
                         std::vector<BufferDefinition>&        buffers,
                         std::vector<uint32_t>&                outIndices)
{
  if(sparse.mIndicesBufferIdx >= buffers.size() || !buffers[sparse.mIndicesBufferIdx].IsAvailable())
  {
    return false;
  }
  const uint32_t       idxBytes = GetComponentByteSize(sparse.mIndicesStorage);
  std::vector<uint8_t> rawIdxBytes;
  if(!ReadStridedElements(buffers[sparse.mIndicesBufferIdx].GetBufferStream(),
                          sparse.mIndicesByteOffset,
                          sparse.mCount,
                          idxBytes,
                          sparse.mIndicesByteStride,
                          rawIdxBytes))
  {
    return false;
  }

  outIndices.resize(sparse.mCount);
  switch(sparse.mIndicesStorage)
  {
    case MeshDefinition::ComponentStorage::U8:
    {
      for(uint32_t i = 0u; i < sparse.mCount; ++i)
      {
        outIndices[i] = static_cast<uint32_t>(rawIdxBytes[i]);
      }
      return true;
    }
    case MeshDefinition::ComponentStorage::U16:
    {
      for(uint32_t i = 0u; i < sparse.mCount; ++i)
      {
        uint16_t v = 0u;
        std::memcpy(&v, rawIdxBytes.data() + static_cast<size_t>(i) * sizeof(uint16_t), sizeof(uint16_t));
        outIndices[i] = static_cast<uint32_t>(v);
      }
      return true;
    }
    case MeshDefinition::ComponentStorage::U32:
    {
      std::memcpy(outIndices.data(), rawIdxBytes.data(), rawIdxBytes.size());
      return true;
    }
    default:
      return false;
  }
}

/**
 * @brief Decodes a float/quantized/sparse attribute accessor into tightly packed float bytes.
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
     accessor.mCount > (std::numeric_limits<size_t>::max() / sizeof(float)) / accessor.mComponentCount)
  {
    return false;
  }

  const uint32_t compBytes    = GetComponentByteSize(accessor.mComponentStorage);
  const uint32_t elementSize  = compBytes * accessor.mComponentCount;
  const size_t   totalScalars = static_cast<size_t>(accessor.mCount) * accessor.mComponentCount;
  float          normScale    = 1.0f;

  if(accessor.mBufferIdx != INVALID_INDEX)
  {
    if(accessor.mBufferIdx >= buffers.size() || !buffers[accessor.mBufferIdx].IsAvailable())
    {
      return false;
    }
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
    if(!DecodeRawToFloatBytes(accessor.mComponentStorage, rawBytes, totalScalars, accessor.mNormalized, outFloatBytes, normScale))
    {
      return false;
    }
  }
  else
  {
    if(accessor.mComponentStorage == MeshDefinition::ComponentStorage::U32)
    {
      return false;
    }
    outFloatBytes.assign(totalScalars * sizeof(float), 0u);
    switch(accessor.mComponentStorage)
    {
      case MeshDefinition::ComponentStorage::S8:
        normScale = accessor.mNormalized ? (1.0f / static_cast<float>(std::numeric_limits<int8_t>::max())) : 1.0f;
        break;
      case MeshDefinition::ComponentStorage::U8:
        normScale = accessor.mNormalized ? (1.0f / static_cast<float>(std::numeric_limits<uint8_t>::max())) : 1.0f;
        break;
      case MeshDefinition::ComponentStorage::S16:
        normScale = accessor.mNormalized ? (1.0f / static_cast<float>(std::numeric_limits<int16_t>::max())) : 1.0f;
        break;
      case MeshDefinition::ComponentStorage::U16:
        normScale = accessor.mNormalized ? (1.0f / static_cast<float>(std::numeric_limits<uint16_t>::max())) : 1.0f;
        break;
      default:
        normScale = 1.0f;
        break;
    }
  }

  if(accessor.mHasSparse && accessor.mSparse.mCount > 0u)
  {
    if(accessor.mSparse.mValuesBufferIdx >= buffers.size() || !buffers[accessor.mSparse.mValuesBufferIdx].IsAvailable())
    {
      return false;
    }
    std::vector<uint32_t> sparseIndices;
    if(!DecodeSparseIndices(accessor.mSparse, buffers, sparseIndices))
    {
      return false;
    }

    std::vector<uint8_t> sparseRawValues;
    if(!ReadStridedElements(buffers[accessor.mSparse.mValuesBufferIdx].GetBufferStream(),
                            accessor.mSparse.mValuesByteOffset,
                            accessor.mSparse.mCount,
                            elementSize,
                            accessor.mSparse.mValuesByteStride,
                            sparseRawValues))
    {
      return false;
    }

    std::vector<uint8_t> sparseFloatValues;
    float                sparseNormScale = 1.0f;
    const size_t         sparseScalars   = static_cast<size_t>(accessor.mSparse.mCount) * accessor.mComponentCount;
    if(!DecodeRawToFloatBytes(accessor.mComponentStorage, sparseRawValues, sparseScalars, accessor.mNormalized, sparseFloatValues, sparseNormScale))
    {
      return false;
    }

    const size_t floatElemBytes = static_cast<size_t>(accessor.mComponentCount) * sizeof(float);
    for(uint32_t i = 0u; i < accessor.mSparse.mCount; ++i)
    {
      const uint32_t targetIndex = sparseIndices[i];
      if(targetIndex >= accessor.mCount)
      {
        return false;
      }
      std::memcpy(outFloatBytes.data() + static_cast<size_t>(targetIndex) * floatElemBytes,
                  sparseFloatValues.data() + static_cast<size_t>(i) * floatElemBytes,
                  floatElemBytes);
    }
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

void CalculateBlendShapeTextureSize(uint32_t totalTexels, uint32_t& outWidth, uint32_t& outHeight) noexcept
{
  if(totalTexels == 0u)
  {
    outWidth  = 0u;
    outHeight = 0u;
    return;
  }

  const uint32_t pow2      = (totalTexels <= 1u) ? 0u : static_cast<uint32_t>(std::ceil(std::log2(static_cast<double>(totalTexels))));
  const uint32_t powWidth  = pow2 >> 1u;
  const uint32_t powHeight = pow2 - powWidth;

  outWidth  = 1u << powWidth;
  outHeight = 1u << powHeight;
}

bool DecodeBlendShapes(const std::vector<MeshDefinition::BlendShapeTarget>& blendShapes,
                       BlendShapeVersion                                    version,
                       uint32_t                                             vertexCount,
                       std::vector<BufferDefinition>&                       buffers,
                       MeshDefinition::RawData&                             outRaw)
{
  if(blendShapes.empty() || vertexCount == 0u)
  {
    return true;
  }

  const uint32_t numTargets = std::min<uint32_t>(static_cast<uint32_t>(blendShapes.size()), BlendShapes::MAX_BLEND_SHAPE_NUMBER);

  bool morphPositions = false;
  bool morphNormals   = false;
  bool morphTangents  = false;
  for(uint32_t t = 0u; t < numTargets; ++t)
  {
    if(blendShapes[t].mDeltas.IsDefined())
    {
      morphPositions = true;
    }
    if(outRaw.hasNormals && blendShapes[t].mNormals.IsDefined())
    {
      morphNormals = true;
    }
    if(outRaw.hasTangents && blendShapes[t].mTangents.IsDefined())
    {
      morphTangents = true;
    }
  }

  const uint32_t activeComponentCount = (morphPositions ? 1u : 0u) + (morphNormals ? 1u : 0u) + (morphTangents ? 1u : 0u);
  if(activeComponentCount == 0u)
  {
    return true;
  }

  const uint64_t totalTexels64 = static_cast<uint64_t>(activeComponentCount) * static_cast<uint64_t>(numTargets) * static_cast<uint64_t>(vertexCount);
  if(totalTexels64 > (1ull << 26u))
  {
    DALI_LOG_ERROR("BlendShape texel count exceeds maximum 2D texture limits\n");
    return false;
  }

  uint32_t texWidth  = 0u;
  uint32_t texHeight = 0u;
  CalculateBlendShapeTextureSize(static_cast<uint32_t>(totalTexels64), texWidth, texHeight);
  if(texWidth == 0u || texHeight == 0u || texWidth > 8192u || texHeight > 8192u)
  {
    DALI_LOG_ERROR("Invalid BlendShape texture size %ux%u\n", texWidth, texHeight);
    return false;
  }

  const size_t             texelCapacity = static_cast<size_t>(texWidth) * static_cast<size_t>(texHeight);
  const size_t             totalFloats   = texelCapacity * 3u;
  std::unique_ptr<float[]> texFloats(new float[totalFloats]);
  std::fill_n(texFloats.get(), totalFloats, 0.5f);

  float               maxDistanceSquared = 0.0f;
  std::vector<size_t> positionSlotStarts;
  positionSlotStarts.reserve(numTargets);

  size_t texelCursor = 0u;
  for(uint32_t t = 0u; t < numTargets; ++t)
  {
    const auto& target = blendShapes[t];

    if(morphPositions)
    {
      if(target.mDeltas.IsDefined())
      {
        std::vector<uint8_t> deltaBytes;
        if(target.mDeltas.mComponentCount != 3u || target.mDeltas.mCount != vertexCount || !DecodeFloatAttribute(target.mDeltas, buffers, deltaBytes))
        {
          DALI_LOG_ERROR("MeshDefinition failed to decode morph target POSITION deltas\n");
          return false;
        }

        positionSlotStarts.push_back(texelCursor);
        float* dst = texFloats.get() + texelCursor * 3u;
        std::memcpy(dst, deltaBytes.data(), static_cast<size_t>(vertexCount) * 3u * sizeof(float));

        for(uint32_t v = 0u; v < vertexCount; ++v)
        {
          const float dx     = dst[static_cast<size_t>(v) * 3u + 0u];
          const float dy     = dst[static_cast<size_t>(v) * 3u + 1u];
          const float dz     = dst[static_cast<size_t>(v) * 3u + 2u];
          maxDistanceSquared = Dali::Max(maxDistanceSquared, dx * dx + dy * dy + dz * dz);
        }
      }
      texelCursor += vertexCount;
    }

    if(morphNormals)
    {
      if(target.mNormals.IsDefined())
      {
        std::vector<uint8_t> normalDeltaBytes;
        if(target.mNormals.mComponentCount != 3u || target.mNormals.mCount != vertexCount || !DecodeFloatAttribute(target.mNormals, buffers, normalDeltaBytes))
        {
          DALI_LOG_ERROR("MeshDefinition failed to decode morph target NORMAL deltas\n");
          return false;
        }

        float* dst = texFloats.get() + texelCursor * 3u;
        for(size_t s = 0u; s < static_cast<size_t>(vertexCount) * 3u; ++s)
        {
          float val = 0.0f;
          std::memcpy(&val, normalDeltaBytes.data() + s * sizeof(float), sizeof(float));
          dst[s] = Dali::Max(0.0f, val * 0.5f + 0.5f);
        }
      }
      texelCursor += vertexCount;
    }

    if(morphTangents)
    {
      if(target.mTangents.IsDefined())
      {
        std::vector<uint8_t> tangentDeltaBytes;
        if(target.mTangents.mComponentCount != 3u || target.mTangents.mCount != vertexCount || !DecodeFloatAttribute(target.mTangents, buffers, tangentDeltaBytes))
        {
          DALI_LOG_ERROR("MeshDefinition failed to decode morph target TANGENT deltas\n");
          return false;
        }

        float* dst = texFloats.get() + texelCursor * 3u;
        for(size_t s = 0u; s < static_cast<size_t>(vertexCount) * 3u; ++s)
        {
          float val = 0.0f;
          std::memcpy(&val, tangentDeltaBytes.data() + s * sizeof(float), sizeof(float));
          dst[s] = Dali::Max(0.0f, val * 0.5f + 0.5f);
        }
      }
      texelCursor += vertexCount;
    }
  }

  const float maxDistance     = std::sqrt(maxDistanceSquared);
  const float normalizeFactor = (maxDistanceSquared < Dali::Math::MACHINE_EPSILON_100) ? 1.0f : (0.5f / maxDistance);

  for(size_t slotStart : positionSlotStarts)
  {
    float* dst = texFloats.get() + slotStart * 3u;
    for(size_t s = 0u; s < static_cast<size_t>(vertexCount) * 3u; ++s)
    {
      dst[s] = Dali::Clamp((dst[s] * normalizeFactor) + 0.5f, 0.0f, 1.0f);
    }
  }

  outRaw.hasMorphPositions      = morphPositions;
  outRaw.hasMorphNormals        = morphNormals;
  outRaw.hasMorphTangents       = morphTangents;
  outRaw.blendShapeVersion      = (version != BlendShapeVersion::INVALID) ? version : BlendShapeVersion::VERSION_2_0;
  outRaw.blendShapeBufferOffset = vertexCount;
  outRaw.blendShapeComponents   = (morphPositions ? BlendShapes::Component::POSITIONS : 0) |
                                (morphNormals ? BlendShapes::Component::NORMALS : 0) |
                                (morphTangents ? BlendShapes::Component::TANGENTS : 0);
  outRaw.blendShapeUnnormalizeFactors.assign(1u, maxDistance * 2.0f);

  outRaw.blendShapeWeights.resize(numTargets);
  outRaw.blendShapeNames.resize(numTargets);
  for(uint32_t t = 0u; t < numTargets; ++t)
  {
    outRaw.blendShapeWeights[t] = blendShapes[t].mWeight;
    outRaw.blendShapeNames[t]   = blendShapes[t].mName;
  }

  const uint32_t pixelByteSize = static_cast<uint32_t>(totalFloats * sizeof(float));
  outRaw.mBlendShapePixelData  = Dali::PixelData::New(reinterpret_cast<uint8_t*>(texFloats.release()),
                                                      pixelByteSize,
                                                      texWidth,
                                                      texHeight,
                                                      Dali::Pixel::RGB32F,
                                                      Dali::PixelData::DELETE_ARRAY);
  return true;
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

  const uint32_t jointSetCount = std::min({static_cast<uint32_t>(mJoints.size()),
                                           static_cast<uint32_t>(mWeights.size()),
                                           Skinning::MAX_JOINT_SETS});
  for(uint32_t setIdx = 0u; setIdx < jointSetCount; ++setIdx)
  {
    const Accessor& jointAcc  = mJoints[setIdx];
    const Accessor& weightAcc = mWeights[setIdx];

    std::vector<uint8_t> jointBytes;
    std::vector<uint8_t> weightBytes;
    if(jointAcc.mComponentCount != 4u || jointAcc.mCount != vertexCount || !DecodeFloatAttribute(jointAcc, buffers, jointBytes))
    {
      DALI_LOG_ERROR("MeshDefinition failed to decode JOINTS_%u attribute\n", setIdx);
      return false;
    }
    if(weightAcc.mComponentCount != 4u || weightAcc.mCount != vertexCount || !DecodeFloatAttribute(weightAcc, buffers, weightBytes))
    {
      DALI_LOG_ERROR("MeshDefinition failed to decode WEIGHTS_%u attribute\n", setIdx);
      return false;
    }

    const size_t totalJointScalars = static_cast<size_t>(vertexCount) * 4u;
    const float  maxJointIndex     = static_cast<float>(Skinning::MAX_JOINTS - 1u);
    for(size_t i = 0u; i < totalJointScalars; ++i)
    {
      float jVal = 0.0f;
      std::memcpy(&jVal, jointBytes.data() + i * sizeof(float), sizeof(float));
      jVal = Dali::Clamp(jVal, 0.0f, maxJointIndex);
      std::memcpy(jointBytes.data() + i * sizeof(float), &jVal, sizeof(float));
    }

    outRaw.mAttribs.push_back(RawData::AttributeBuffer{"aJoints" + std::to_string(setIdx), Dali::Property::VECTOR4, vertexCount, std::move(jointBytes)});
    outRaw.mAttribs.push_back(RawData::AttributeBuffer{"aWeights" + std::to_string(setIdx), Dali::Property::VECTOR4, vertexCount, std::move(weightBytes)});
  }
  outRaw.jointSetCount = jointSetCount;

  if(!DecodeBlendShapes(mBlendShapes, mBlendShapeVersion, vertexCount, buffers, outRaw))
  {
    return false;
  }

  return true;
}

MeshGeometry MeshDefinition::LoadGpu(const RawData& raw) const
{
  MeshGeometry meshGeometry;
  meshGeometry.aabbMin                      = raw.aabbMin;
  meshGeometry.aabbMax                      = raw.aabbMax;
  meshGeometry.hasNormals                   = raw.hasNormals;
  meshGeometry.hasTexCoords                 = raw.hasTexCoords;
  meshGeometry.hasTangents                  = raw.hasTangents;
  meshGeometry.jointSetCount                = raw.jointSetCount;
  meshGeometry.hasMorphPositions            = raw.hasMorphPositions;
  meshGeometry.hasMorphNormals              = raw.hasMorphNormals;
  meshGeometry.hasMorphTangents             = raw.hasMorphTangents;
  meshGeometry.blendShapeVersion            = raw.blendShapeVersion;
  meshGeometry.blendShapeBufferOffset       = raw.blendShapeBufferOffset;
  meshGeometry.blendShapeComponents         = raw.blendShapeComponents;
  meshGeometry.blendShapeUnnormalizeFactors = raw.blendShapeUnnormalizeFactors;
  meshGeometry.blendShapeWeights            = raw.blendShapeWeights;
  meshGeometry.blendShapeNames              = raw.blendShapeNames;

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

  if(raw.mBlendShapePixelData)
  {
    meshGeometry.blendShapeGeometry = Dali::Texture::New(Dali::TextureType::TEXTURE_2D,
                                                         raw.mBlendShapePixelData.GetPixelFormat(),
                                                         raw.mBlendShapePixelData.GetWidth(),
                                                         raw.mBlendShapePixelData.GetHeight());
    meshGeometry.blendShapeGeometry.Upload(raw.mBlendShapePixelData);
  }

  return meshGeometry;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
