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
#include <dali/public-api/math/matrix.h>
#include <dali/public-api/math/matrix3.h>
#include <dali/public-api/math/quaternion.h>
#include <dali/public-api/math/vector2.h>
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/math/vector4.h>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/index.h>
#include <dali-ui-scene3d/internal/loader/material-definition.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Gltf2
{
/**
 * @brief glTF 2.0 asset header metadata.
 */
struct Asset
{
  std::string_view mVersion;
  std::string_view mGenerator;
};

/**
 * @brief glTF 2.0 accessor component data types (GL numeric constants).
 */
enum class ComponentType : uint32_t
{
  INVALID        = 0u,
  BYTE           = 5120u,
  UNSIGNED_BYTE  = 5121u,
  SHORT          = 5122u,
  UNSIGNED_SHORT = 5123u,
  UNSIGNED_INT   = 5125u,
  FLOAT          = 5126u
};

/**
 * @brief Returns the byte size of one scalar component of @p type, or 0 if invalid.
 *
 * @param[in] type glTF ComponentType value
 * @return Byte size (1, 2, or 4), or 0 if invalid
 */
uint32_t GetComponentByteSize(ComponentType type) noexcept;

/**
 * @brief glTF 2.0 accessor element structure types.
 */
enum class AccessorType : uint32_t
{
  SCALAR = 0u,
  VEC2,
  VEC3,
  VEC4,
  MAT2,
  MAT3,
  MAT4,
  INVALID
};

/**
 * @brief Returns the number of scalar components per element for @p type, or 0 if invalid.
 *
 * @param[in] type glTF AccessorType value
 * @return Element scalar count
 */
uint32_t GetAccessorElementCount(AccessorType type) noexcept;

/**
 * @brief Parses a glTF accessor type string ("SCALAR", "VEC2", "VEC3", etc.).
 *
 * @param[in] value Accessor type string
 * @return Parsed AccessorType or AccessorType::INVALID
 */
AccessorType AccessorTypeFromString(std::string_view value) noexcept;

/**
 * @brief Parses a glTF material alphaMode string ("OPAQUE", "MASK", "BLEND").
 *
 * @param[in] value Alpha mode string
 * @param[out] outMode Parsed MaterialAlphaMode
 * @return True if valid, false otherwise
 */
bool AlphaModeFromString(std::string_view value, MaterialAlphaMode& outMode) noexcept;

/**
 * @brief Supported static mesh vertex attribute semantics.
 */
enum class AttributeSemantic : uint32_t
{
  POSITION = 0u,
  NORMAL,
  TANGENT,
  TEXCOORD_0,
  JOINTS,
  WEIGHTS,
  IGNORED
};

/**
 * @brief Maps a glTF primitive attribute key to AttributeSemantic.
 *
 * @param[in] key Attribute key string (e.g. "POSITION", "NORMAL", "TEXCOORD_0", "TANGENT", "JOINTS_0", "WEIGHTS_0")
 * @return Corresponding AttributeSemantic (or IGNORED for unsupported extra attributes)
 */
AttributeSemantic AttributeFromString(std::string_view key) noexcept;

/**
 * @brief Maps a glTF primitive attribute key to AttributeSemantic and set index (for JOINTS_n / WEIGHTS_n).
 *
 * @param[in] key Attribute key string
 * @param[out] outSemantic Parsed AttributeSemantic
 * @param[out] outSetIndex Set index for indexed semantics (0 for non-indexed)
 */
void ParseAttributeKey(std::string_view key, AttributeSemantic& outSemantic, uint32_t& outSetIndex) noexcept;

/**
 * @brief glTF 2.0 buffer descriptor.
 */
struct Buffer
{
  uint32_t         mByteLength{0u};
  std::string_view mUri;
};

/**
 * @brief glTF 2.0 bufferView descriptor.
 */
struct BufferView
{
  Index    mBuffer{INVALID_INDEX};
  uint32_t mByteOffset{0u};
  uint32_t mByteLength{0u};
  uint32_t mByteStride{0u};
  uint32_t mTarget{0u};
};

/**
 * @brief glTF 2.0 accessor descriptor.
 */
struct Accessor
{
  /**
   * @brief glTF 2.0 sparse accessor replacement block.
   */
  struct Sparse
  {
    struct Indices
    {
      Index         mBufferView{INVALID_INDEX};
      uint32_t      mByteOffset{0u};
      ComponentType mComponentType{ComponentType::INVALID};
    };

    struct Values
    {
      Index    mBufferView{INVALID_INDEX};
      uint32_t mByteOffset{0u};
    };

    uint32_t mCount{0u};
    Indices  mIndices;
    Values   mValues;
  };

  std::string_view   mName;
  Index              mBufferView{INVALID_INDEX};
  uint32_t           mByteOffset{0u};
  ComponentType      mComponentType{ComponentType::INVALID};
  bool               mNormalized{false};
  uint32_t           mCount{0u};
  AccessorType       mType{AccessorType::INVALID};
  std::vector<float> mMin;
  std::vector<float> mMax;
  bool               mHasSparse{false};
  Sparse             mSparse;

  void SetSparse(const Sparse& sparse)
  {
    mSparse    = sparse;
    mHasSparse = true;
  }
};

/**
 * @brief glTF 2.0 image descriptor (external URI or embedded bufferView).
 */
struct Image
{
  std::string_view mName;
  std::string_view mUri;
  std::string_view mMimeType;
  Index            mBufferView{INVALID_INDEX};
};

/**
 * @brief glTF 2.0 sampler filter constants (OpenGL constants).
 */
enum class FilterType : uint32_t
{
  NEAREST                = 9728u,
  LINEAR                 = 9729u,
  NEAREST_MIPMAP_NEAREST = 9984u,
  LINEAR_MIPMAP_NEAREST  = 9985u,
  NEAREST_MIPMAP_LINEAR  = 9986u,
  LINEAR_MIPMAP_LINEAR   = 9987u
};

/**
 * @brief glTF 2.0 sampler wrap constants (OpenGL constants).
 */
enum class WrapType : uint32_t
{
  REPEAT          = 10497u,
  CLAMP_TO_EDGE   = 33071u,
  MIRRORED_REPEAT = 33648u
};

/**
 * @brief glTF 2.0 texture sampler descriptor.
 */
struct Sampler
{
  FilterType mMinFilter{FilterType::LINEAR};
  FilterType mMagFilter{FilterType::LINEAR};
  WrapType   mWrapS{WrapType::REPEAT};
  WrapType   mWrapT{WrapType::REPEAT};
};

/**
 * @brief glTF 2.0 texture descriptor referencing an Image and optional Sampler.
 */
struct Texture
{
  Index mSource{INVALID_INDEX};
  Index mSampler{INVALID_INDEX};
};

/**
 * @brief KHR_texture_transform extension payload on a glTF textureInfo object.
 */
struct TextureTransform
{
  Dali::Vector2 mUvOffset{Dali::Vector2::ZERO};
  float         mRotation{0.0f};
  Dali::Vector2 mUvScale{Dali::Vector2::ONE};
  uint32_t      mTexCoord{0u};

  /**
   * @brief Computes the 3x3 affine UV transformation matrix per KHR_texture_transform specification.
   *
   * @return 3x3 UV transform matrix
   */
  Dali::Matrix3 GetTransform() const;
};

/**
 * @brief Extensions container for glTF textureInfo.
 */
struct TextureExtensions
{
  bool             mHasTextureTransform{false};
  TextureTransform mTextureTransform;

  /**
   * @brief Assigns KHR_texture_transform data and marks it present.
   *
   * @param[in] transform Parsed TextureTransform
   */
  void SetTextureTransform(const TextureTransform& transform)
  {
    mTextureTransform    = transform;
    mHasTextureTransform = true;
  }
};

/**
 * @brief glTF 2.0 textureInfo reference inside a material property.
 */
struct TextureInfo
{
  Index             mIndex{INVALID_INDEX};
  uint32_t          mTexCoord{0u};
  TextureExtensions mExtensions;
};

/**
 * @brief glTF 2.0 normalTextureInfo reference with normal scale factor.
 */
struct NormalTextureInfo : public TextureInfo
{
  float mScale{1.0f};
};

/**
 * @brief glTF 2.0 occlusionTextureInfo reference with occlusion strength factor.
 */
struct OcclusionTextureInfo : public TextureInfo
{
  float mStrength{1.0f};
};

/**
 * @brief glTF 2.0 material descriptor (PBR metallic-roughness + alpha settings).
 */
struct Material
{
  /**
   * @brief glTF 2.0 pbrMetallicRoughness block.
   */
  struct PbrMetallicRoughness
  {
    Dali::Vector4 mBaseColorFactor{Dali::Vector4::ONE};
    TextureInfo   mBaseColorTexture;
    TextureInfo   mMetallicRoughnessTexture;
    float         mMetallicFactor{1.0f};
    float         mRoughnessFactor{1.0f};
  };

  std::string_view     mName;
  PbrMetallicRoughness mPbrMetallicRoughness;
  NormalTextureInfo    mNormalTexture;
  OcclusionTextureInfo mOcclusionTexture;
  TextureInfo          mEmissiveTexture;
  Dali::Vector3        mEmissiveFactor{Dali::Vector3::ZERO};
  MaterialAlphaMode    mAlphaMode{MaterialAlphaMode::OPAQUE};
  float                mAlphaCutoff{0.5f};
  bool                 mDoubleSided{false};
};

/**
 * @brief glTF 2.0 mesh descriptor containing one or more geometry primitives.
 */
struct Mesh
{
  /**
   * @brief glTF 2.0 mesh primitive descriptor.
   */
  struct Primitive
  {
    /**
     * @brief glTF 2.0 topology mode values.
     */
    enum Mode : uint32_t
    {
      POINTS         = 0u,
      LINES          = 1u,
      LINE_LOOP      = 2u,
      LINE_STRIP     = 3u,
      TRIANGLES      = 4u,
      TRIANGLE_STRIP = 5u,
      TRIANGLE_FAN   = 6u,
      INVALID        = 7u
    };

    struct AttributeEntry
    {
      AttributeSemantic mSemantic{AttributeSemantic::IGNORED};
      uint32_t          mSetIndex{0u};
      Index             mAccessor{INVALID_INDEX};
    };

    struct MorphTarget
    {
      Index mPositions{INVALID_INDEX};
      Index mNormals{INVALID_INDEX};
      Index mTangents{INVALID_INDEX};
    };

    std::vector<AttributeEntry> mAttributes;
    std::vector<MorphTarget>    mTargets;
    Index                       mIndices{INVALID_INDEX};
    Index                       mMaterial{INVALID_INDEX};
    Mode                        mMode{TRIANGLES};
  };

  struct Extras
  {
    std::vector<std::string_view> mTargetNames;
  };

  std::string_view       mName;
  std::vector<Primitive> mPrimitives;
  std::vector<float>     mWeights;
  Extras                 mExtras;
};

/**
 * @brief glTF 2.0 skeletal skin descriptor.
 */
struct Skin
{
  std::string_view   mName;
  Index              mInverseBindMatrices{INVALID_INDEX};
  Index              mSkeleton{INVALID_INDEX};
  std::vector<Index> mJoints;
};

/**
 * @brief glTF 2.0 scene graph node descriptor.
 */
struct Node
{
  std::string_view   mName;
  Dali::Vector3      mTranslation{Dali::Vector3::ZERO};
  Dali::Quaternion   mRotation{Dali::Quaternion::IDENTITY};
  Dali::Vector3      mScale{Dali::Vector3::ONE};
  std::vector<Index> mChildren;
  Index              mMesh{INVALID_INDEX};
  Index              mSkin{INVALID_INDEX};
  std::vector<float> mWeights;

  /**
   * @brief Decomposes a column-major 4x4 node matrix into mTranslation, mRotation, and mScale.
   *
   * @param[in] matrix Column-major 4x4 local transform matrix
   */
  void SetMatrix(const Dali::Matrix& matrix);
};

/**
 * @brief glTF 2.0 keyframe animation descriptor.
 */
struct Animation
{
  /**
   * @brief Connects an animation sampler to a target node's transform property.
   */
  struct Channel
  {
    /**
     * @brief Identifies the target node and animated property path.
     */
    struct Target
    {
      Index            mNode{INVALID_INDEX};
      std::string_view mPath;
    };

    Index  mSampler{INVALID_INDEX};
    Target mTarget;
  };

  /**
   * @brief Connects input timestamp accessor, output value accessor, and interpolation mode.
   */
  struct Sampler
  {
    Index            mInput{INVALID_INDEX};
    Index            mOutput{INVALID_INDEX};
    std::string_view mInterpolation{"LINEAR"};
  };

  std::string_view     mName;
  std::vector<Channel> mChannels;
  std::vector<Sampler> mSamplers;
};

/**
 * @brief glTF 2.0 scene root list descriptor.
 */
struct Scene
{
  std::string_view   mName;
  std::vector<Index> mNodes;
};

/**
 * @brief Top-level parsed glTF 2.0 static asset document.
 */
struct Document
{
  Asset                         mAsset;
  std::vector<Buffer>           mBuffers;
  std::vector<BufferView>       mBufferViews;
  std::vector<Accessor>         mAccessors;
  std::vector<Image>            mImages;
  std::vector<Sampler>          mSamplers;
  std::vector<Texture>          mTextures;
  std::vector<Material>         mMaterials;
  std::vector<Mesh>             mMeshes;
  std::vector<Skin>             mSkins;
  std::vector<Node>             mNodes;
  std::vector<Animation>        mAnimations;
  std::vector<Scene>            mScenes;
  Index                         mScene{INVALID_INDEX};
  std::vector<std::string_view> mExtensionsUsed;
  std::vector<std::string_view> mExtensionsRequired;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Gltf2
