#pragma once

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

// EXTERNAL INCLUDES
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/object/property.h>
#include <dali/public-api/rendering/geometry.h>
#include <cstdint>
#include <string>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/buffer-definition.h>
#include <dali-ui-scene3d/internal/loader/index.h>
#include <dali-ui-scene3d/internal/loader/mesh-geometry.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Describes a static glTF 2.0 mesh primitive and provides CPU decoding and GPU Geometry creation.
 */
struct MeshDefinition
{
  /**
   * @brief Underlying scalar component storage type of a buffer accessor.
   */
  enum class ComponentStorage : uint32_t
  {
    FLOAT = 0u, ///< 32-bit IEEE-754 float
    S8,         ///< 8-bit signed integer
    U8,         ///< 8-bit unsigned integer
    S16,        ///< 16-bit signed integer
    U16,        ///< 16-bit unsigned integer
    U32         ///< 32-bit unsigned integer (indices)
  };

  /**
   * @brief Describes a typed slice of a binary buffer (interleaved or tightly packed).
   */
  struct Accessor
  {
    Index              mBufferIdx{INVALID_INDEX};
    uint32_t           mByteOffset{0u};
    uint32_t           mCount{0u};
    uint32_t           mByteStride{0u};
    ComponentStorage   mComponentStorage{ComponentStorage::FLOAT};
    uint32_t           mComponentCount{0u};
    bool               mNormalized{false};
    std::vector<float> mMin;
    std::vector<float> mMax;

    /**
     * @brief Queries whether this accessor references a valid non-empty buffer slice.
     *
     * @return True if defined
     */
    bool IsDefined() const noexcept
    {
      return mBufferIdx != INVALID_INDEX && mCount > 0u && mComponentCount > 0u;
    }
  };

  /**
   * @brief Holds CPU-decoded vertex attributes, index arrays, and computed local AABB.
   */
  struct RawData
  {
    /**
     * @brief Decoded tightly-packed float attribute buffer ready for Dali::VertexBuffer upload.
     */
    struct AttributeBuffer
    {
      std::string          mName;
      Dali::Property::Type mType{Dali::Property::NONE};
      uint32_t             mNumElements{0u};
      std::vector<uint8_t> mData;
    };

    std::vector<uint16_t>        mIndices16;
    std::vector<uint32_t>        mIndices32;
    std::vector<AttributeBuffer> mAttribs;
    Dali::Vector3                aabbMin{Dali::Vector3::ZERO};
    Dali::Vector3                aabbMax{Dali::Vector3::ZERO};
    bool                         hasTexCoords{false};
    bool                         hasNormals{false};
    bool                         hasTangents{false};
    bool                         hasPositions{false};
  };

  /// @brief Default constructor.
  MeshDefinition() = default;

  /// @brief Destructor.
  ~MeshDefinition() = default;

  /// @brief Deleted copy constructor.
  MeshDefinition(const MeshDefinition&) = delete;

  /// @brief Deleted copy assignment operator.
  MeshDefinition& operator=(const MeshDefinition&) = delete;

  /// @brief Default move constructor.
  MeshDefinition(MeshDefinition&&) noexcept = default;

  /// @brief Default move assignment operator.
  MeshDefinition& operator=(MeshDefinition&&) noexcept = default;

  /**
   * @brief Decodes raw vertex attributes and indices from @p buffers on a worker thread.
   *
   * @param[in,out] buffers Scene binary buffer definitions
   * @param[out] outRaw Destination CPU raw mesh data including computed AABB
   * @return True if decoding succeeded, false on invalid or unreadable buffer data
   */
  bool LoadRaw(std::vector<BufferDefinition>& buffers, RawData& outRaw) const;

  /**
   * @brief Creates DALi VertexBuffers and Geometry on the main thread from @p raw.
   *
   * @param[in] raw Decoded CPU mesh data
   * @return Populated MeshGeometry containing the GPU Geometry and AABB
   */
  MeshGeometry LoadGpu(const RawData& raw) const;

  Dali::Geometry::Type mPrimitiveType{Dali::Geometry::TRIANGLES};
  Accessor             mIndices;
  Accessor             mPositions;
  Accessor             mNormals;
  Accessor             mTexCoords;
  Accessor             mTangents;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
