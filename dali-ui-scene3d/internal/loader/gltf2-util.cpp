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
#include <dali-ui-scene3d/internal/loader/gltf2-util.h>

// EXTERNAL INCLUDES
#include <dali/integration-api/debug.h>
#include <dali/public-api/common/dali-utility.h>
#include <dali/public-api/math/math-utils.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <locale>
#include <optional>
#include <sstream>
#include <stdexcept>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/resource-bundle.h>
#include <dali-ui-scene3d/internal/loader/scene-definition.h>
#include <dali-ui-scene3d/internal/loader/utils.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Gltf2Util
{
namespace
{
constexpr Dali::Geometry::Type GLTF_TO_DALI_PRIMITIVE_MODES[]{
  Dali::Geometry::POINTS,
  Dali::Geometry::LINES,
  Dali::Geometry::LINE_LOOP,
  Dali::Geometry::LINE_STRIP,
  Dali::Geometry::TRIANGLES,
  Dali::Geometry::TRIANGLE_STRIP,
  Dali::Geometry::TRIANGLE_FAN,
};

template<typename T, size_t ExpectedCount>
T ReadFixedFloatVector(const Json::Node& node)
{
  const std::vector<float> values = Json::Read::Array<float, Json::Read::Number<float>>(node);
  if(values.size() != ExpectedCount)
  {
    throw std::runtime_error("Invalid glTF float vector length");
  }
  T result;
  std::copy(values.begin(), values.end(), result.AsFloat());
  return result;
}

Dali::Quaternion ReadQuaternion(const Json::Node& node)
{
  Dali::Quaternion rotation(ReadFixedFloatVector<Dali::Vector4, 4u>(node));
  if(!Dali::EqualsZero(rotation.LengthSquared()))
  {
    rotation.Normalize();
  }
  else
  {
    rotation = Dali::Quaternion::IDENTITY;
  }
  return rotation;
}

Dali::Matrix ReadMatrix4(const Json::Node& node)
{
  const std::vector<float> values = Json::Read::Array<float, Json::Read::Number<float>>(node);
  if(values.size() != 16u)
  {
    throw std::runtime_error("Invalid glTF 4x4 matrix length");
  }
  return Dali::Matrix(values.data());
}

Gltf2::AccessorType ReadAccessorType(const Json::Node& node)
{
  const Gltf2::AccessorType parsed = Gltf2::AccessorTypeFromString(Json::Read::StringView(node));
  if(parsed == Gltf2::AccessorType::INVALID)
  {
    throw std::runtime_error("Invalid glTF accessor type");
  }
  return parsed;
}

MaterialAlphaMode ReadAlphaMode(const Json::Node& node)
{
  MaterialAlphaMode mode = MaterialAlphaMode::OPAQUE;
  if(!Gltf2::AlphaModeFromString(Json::Read::StringView(node), mode))
  {
    throw std::runtime_error("Invalid glTF material alphaMode");
  }
  return mode;
}

Gltf2::Mesh::Primitive::Mode ReadPrimitiveMode(const Json::Node& node)
{
  const uint32_t rawMode = Json::Read::Number<uint32_t>(node);
  return (rawMode < Gltf2::Mesh::Primitive::INVALID)
           ? static_cast<Gltf2::Mesh::Primitive::Mode>(rawMode)
           : Gltf2::Mesh::Primitive::INVALID;
}

std::vector<Gltf2::Mesh::Primitive::AttributeEntry> ReadPrimitiveAttributes(const Json::Node& node)
{
  const auto&                                         obj = Json::Object(node);
  std::vector<Gltf2::Mesh::Primitive::AttributeEntry> attributes;
  attributes.reserve(obj.Size());
  for(auto it = obj.CBegin(); it != obj.CEnd(); ++it)
  {
    auto entry = *it;
    if(!entry.first)
    {
      continue;
    }
    Gltf2::AttributeSemantic semantic = Gltf2::AttributeSemantic::IGNORED;
    uint32_t                 setIndex = 0u;
    Gltf2::ParseAttributeKey(std::string_view(entry.first), semantic, setIndex);
    const auto accessorIdx = Json::Read::Number<Index>(entry.second);
    attributes.push_back(Gltf2::Mesh::Primitive::AttributeEntry{semantic, setIndex, accessorIdx});
  }
  return attributes;
}

Gltf2::Mesh::Primitive::MorphTarget ReadMorphTarget(const Json::Node& node)
{
  const auto&                         obj = Json::Object(node);
  Gltf2::Mesh::Primitive::MorphTarget target;
  for(auto it = obj.CBegin(); it != obj.CEnd(); ++it)
  {
    auto entry = *it;
    if(!entry.first)
    {
      continue;
    }
    const std::string_view key(entry.first);
    if(key == "POSITION")
    {
      target.mPositions = Json::Read::Number<Index>(entry.second);
    }
    else if(key == "NORMAL")
    {
      target.mNormals = Json::Read::Number<Index>(entry.second);
    }
    else if(key == "TANGENT")
    {
      target.mTangents = Json::Read::Number<Index>(entry.second);
    }
  }
  return target;
}

Gltf2::Mesh::Extras ReadMeshExtras(const Json::Node& node)
{
  Gltf2::Mesh::Extras extras;
  if(node.GetType() != Json::Node::OBJECT)
  {
    return extras;
  }
  if(const Json::Node* namesNode = Json::FindObjectChild("targetNames", node))
  {
    if(namesNode->GetType() == Json::Node::ARRAY)
    {
      extras.mTargetNames.reserve(namesNode->Size());
      for(auto it = namesNode->CBegin(); it != namesNode->CEnd(); ++it)
      {
        const Json::Node& elem = (*it).second;
        if(elem.GetType() == Json::Node::STRING)
        {
          extras.mTargetNames.push_back(Json::Read::StringView(elem));
        }
        else
        {
          extras.mTargetNames.push_back(std::string_view{});
        }
      }
    }
  }
  return extras;
}

/**
 * @brief Reads a glTF Buffer object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Buffer ReadBuffer(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Buffer::mByteLength, Json::Read::Number<uint32_t>>("byteLength"),
    Json::MakeProperty<&Gltf2::Buffer::mUri, Json::Read::StringView>("uri"),
  };
  Gltf2::Buffer result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF BufferView object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::BufferView ReadBufferView(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::BufferView::mBuffer, Json::Read::Number<Index>>("buffer"),
    Json::MakeProperty<&Gltf2::BufferView::mByteOffset, Json::Read::Number<uint32_t>>("byteOffset"),
    Json::MakeProperty<&Gltf2::BufferView::mByteLength, Json::Read::Number<uint32_t>>("byteLength"),
    Json::MakeProperty<&Gltf2::BufferView::mByteStride, Json::Read::Number<uint32_t>>("byteStride"),
    Json::MakeProperty<&Gltf2::BufferView::mTarget, Json::Read::Number<uint32_t>>("target"),
  };
  Gltf2::BufferView result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Accessor::Sparse::Indices object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Accessor::Sparse::Indices ReadAccessorSparseIndices(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Accessor::Sparse::Indices::mBufferView, Json::Read::Number<Index>>("bufferView"),
    Json::MakeProperty<&Gltf2::Accessor::Sparse::Indices::mByteOffset, Json::Read::Number<uint32_t>>("byteOffset"),
    Json::MakeProperty<&Gltf2::Accessor::Sparse::Indices::mComponentType, Json::Read::Enum<Gltf2::ComponentType>>("componentType"),
  };
  Gltf2::Accessor::Sparse::Indices result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Accessor::Sparse::Values object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Accessor::Sparse::Values ReadAccessorSparseValues(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Accessor::Sparse::Values::mBufferView, Json::Read::Number<Index>>("bufferView"),
    Json::MakeProperty<&Gltf2::Accessor::Sparse::Values::mByteOffset, Json::Read::Number<uint32_t>>("byteOffset"),
  };
  Gltf2::Accessor::Sparse::Values result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Accessor::Sparse object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Accessor::Sparse ReadAccessorSparse(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Accessor::Sparse::mCount, Json::Read::Number<uint32_t>>("count"),
    Json::MakeProperty<&Gltf2::Accessor::Sparse::mIndices, ReadAccessorSparseIndices>("indices"),
    Json::MakeProperty<&Gltf2::Accessor::Sparse::mValues, ReadAccessorSparseValues>("values"),
  };
  Gltf2::Accessor::Sparse result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Accessor object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Accessor ReadAccessor(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Accessor::mName, Json::Read::StringView>("name"),
    Json::MakeProperty<&Gltf2::Accessor::mBufferView, Json::Read::Number<Index>>("bufferView"),
    Json::MakeProperty<&Gltf2::Accessor::mByteOffset, Json::Read::Number<uint32_t>>("byteOffset"),
    Json::MakeProperty<&Gltf2::Accessor::mComponentType, Json::Read::Enum<Gltf2::ComponentType>>("componentType"),
    Json::MakeProperty<&Gltf2::Accessor::mNormalized, Json::Read::Boolean>("normalized"),
    Json::MakeProperty<&Gltf2::Accessor::mCount, Json::Read::Number<uint32_t>>("count"),
    Json::MakeProperty<&Gltf2::Accessor::mType, ReadAccessorType>("type"),
    Json::MakeProperty<&Gltf2::Accessor::mMin, Json::Read::Array<float, Json::Read::Number<float>>>("min"),
    Json::MakeProperty<&Gltf2::Accessor::mMax, Json::Read::Array<float, Json::Read::Number<float>>>("max"),
    Json::MakeProperty<&Gltf2::Accessor::SetSparse, ReadAccessorSparse>("sparse"),
  };
  Gltf2::Accessor result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Image object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Image ReadImage(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Image::mName, Json::Read::StringView>("name"),
    Json::MakeProperty<&Gltf2::Image::mUri, Json::Read::StringView>("uri"),
    Json::MakeProperty<&Gltf2::Image::mMimeType, Json::Read::StringView>("mimeType"),
    Json::MakeProperty<&Gltf2::Image::mBufferView, Json::Read::Number<Index>>("bufferView"),
  };
  Gltf2::Image result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Sampler object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Sampler ReadSampler(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Sampler::mMinFilter, Json::Read::Enum<Gltf2::FilterType>>("minFilter"),
    Json::MakeProperty<&Gltf2::Sampler::mMagFilter, Json::Read::Enum<Gltf2::FilterType>>("magFilter"),
    Json::MakeProperty<&Gltf2::Sampler::mWrapS, Json::Read::Enum<Gltf2::WrapType>>("wrapS"),
    Json::MakeProperty<&Gltf2::Sampler::mWrapT, Json::Read::Enum<Gltf2::WrapType>>("wrapT"),
  };
  Gltf2::Sampler result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Texture object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Texture ReadTexture(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Texture::mSource, Json::Read::Number<Index>>("source"),
    Json::MakeProperty<&Gltf2::Texture::mSampler, Json::Read::Number<Index>>("sampler"),
  };
  Gltf2::Texture result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF TextureTransform object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::TextureTransform ReadTextureTransform(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::TextureTransform::mUvOffset, ReadFixedFloatVector<Dali::Vector2, 2u>>("offset"),
    Json::MakeProperty<&Gltf2::TextureTransform::mRotation, Json::Read::Number<float>>("rotation"),
    Json::MakeProperty<&Gltf2::TextureTransform::mUvScale, ReadFixedFloatVector<Dali::Vector2, 2u>>("scale"),
    Json::MakeProperty<&Gltf2::TextureTransform::mTexCoord, Json::Read::Number<uint32_t>>("texCoord"),
  };
  Gltf2::TextureTransform result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF TextureExtensions object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::TextureExtensions ReadTextureExtensions(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::TextureExtensions::SetTextureTransform, ReadTextureTransform>("KHR_texture_transform"),
  };
  Gltf2::TextureExtensions result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF TextureInfo object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::TextureInfo ReadTextureInfo(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::TextureInfo::mIndex, Json::Read::Number<Index>>("index"),
    Json::MakeProperty<&Gltf2::TextureInfo::mTexCoord, Json::Read::Number<uint32_t>>("texCoord"),
    Json::MakeProperty<&Gltf2::TextureInfo::mExtensions, ReadTextureExtensions>("extensions"),
  };
  Gltf2::TextureInfo result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF NormalTextureInfo object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::NormalTextureInfo ReadNormalTextureInfo(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::NormalTextureInfo::mIndex, Json::Read::Number<Index>>("index"),
    Json::MakeProperty<&Gltf2::NormalTextureInfo::mTexCoord, Json::Read::Number<uint32_t>>("texCoord"),
    Json::MakeProperty<&Gltf2::NormalTextureInfo::mScale, Json::Read::Number<float>>("scale"),
    Json::MakeProperty<&Gltf2::NormalTextureInfo::mExtensions, ReadTextureExtensions>("extensions"),
  };
  Gltf2::NormalTextureInfo result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF OcclusionTextureInfo object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::OcclusionTextureInfo ReadOcclusionTextureInfo(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::OcclusionTextureInfo::mIndex, Json::Read::Number<Index>>("index"),
    Json::MakeProperty<&Gltf2::OcclusionTextureInfo::mTexCoord, Json::Read::Number<uint32_t>>("texCoord"),
    Json::MakeProperty<&Gltf2::OcclusionTextureInfo::mStrength, Json::Read::Number<float>>("strength"),
    Json::MakeProperty<&Gltf2::OcclusionTextureInfo::mExtensions, ReadTextureExtensions>("extensions"),
  };
  Gltf2::OcclusionTextureInfo result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Material::PbrMetallicRoughness object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Material::PbrMetallicRoughness ReadMaterialPbr(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Material::PbrMetallicRoughness::mBaseColorFactor, ReadFixedFloatVector<Dali::Vector4, 4u>>("baseColorFactor"),
    Json::MakeProperty<&Gltf2::Material::PbrMetallicRoughness::mBaseColorTexture, ReadTextureInfo>("baseColorTexture"),
    Json::MakeProperty<&Gltf2::Material::PbrMetallicRoughness::mMetallicRoughnessTexture, ReadTextureInfo>("metallicRoughnessTexture"),
    Json::MakeProperty<&Gltf2::Material::PbrMetallicRoughness::mMetallicFactor, Json::Read::Number<float>>("metallicFactor"),
    Json::MakeProperty<&Gltf2::Material::PbrMetallicRoughness::mRoughnessFactor, Json::Read::Number<float>>("roughnessFactor"),
  };
  Gltf2::Material::PbrMetallicRoughness result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Material object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Material ReadMaterial(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Material::mName, Json::Read::StringView>("name"),
    Json::MakeProperty<&Gltf2::Material::mPbrMetallicRoughness, ReadMaterialPbr>("pbrMetallicRoughness"),
    Json::MakeProperty<&Gltf2::Material::mNormalTexture, ReadNormalTextureInfo>("normalTexture"),
    Json::MakeProperty<&Gltf2::Material::mOcclusionTexture, ReadOcclusionTextureInfo>("occlusionTexture"),
    Json::MakeProperty<&Gltf2::Material::mEmissiveTexture, ReadTextureInfo>("emissiveTexture"),
    Json::MakeProperty<&Gltf2::Material::mEmissiveFactor, ReadFixedFloatVector<Dali::Vector3, 3u>>("emissiveFactor"),
    Json::MakeProperty<&Gltf2::Material::mAlphaMode, ReadAlphaMode>("alphaMode"),
    Json::MakeProperty<&Gltf2::Material::mAlphaCutoff, Json::Read::Number<float>>("alphaCutoff"),
    Json::MakeProperty<&Gltf2::Material::mDoubleSided, Json::Read::Boolean>("doubleSided"),
  };
  Gltf2::Material result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Mesh::Primitive object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Mesh::Primitive ReadMeshPrimitive(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Mesh::Primitive::mAttributes, ReadPrimitiveAttributes>("attributes"),
    Json::MakeProperty<&Gltf2::Mesh::Primitive::mTargets, Json::Read::Array<Gltf2::Mesh::Primitive::MorphTarget, ReadMorphTarget>>("targets"),
    Json::MakeProperty<&Gltf2::Mesh::Primitive::mIndices, Json::Read::Number<Index>>("indices"),
    Json::MakeProperty<&Gltf2::Mesh::Primitive::mMaterial, Json::Read::Number<Index>>("material"),
    Json::MakeProperty<&Gltf2::Mesh::Primitive::mMode, ReadPrimitiveMode>("mode"),
  };
  Gltf2::Mesh::Primitive result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Mesh object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Mesh ReadMesh(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Mesh::mName, Json::Read::StringView>("name"),
    Json::MakeProperty<&Gltf2::Mesh::mPrimitives, Json::Read::Array<Gltf2::Mesh::Primitive, ReadMeshPrimitive>>("primitives"),
    Json::MakeProperty<&Gltf2::Mesh::mWeights, Json::Read::Array<float, Json::Read::Number<float>>>("weights"),
    Json::MakeProperty<&Gltf2::Mesh::mExtras, ReadMeshExtras>("extras"),
  };
  Gltf2::Mesh result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Skin object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Skin ReadSkin(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Skin::mName, Json::Read::StringView>("name"),
    Json::MakeProperty<&Gltf2::Skin::mInverseBindMatrices, Json::Read::Number<Index>>("inverseBindMatrices"),
    Json::MakeProperty<&Gltf2::Skin::mSkeleton, Json::Read::Number<Index>>("skeleton"),
    Json::MakeProperty<&Gltf2::Skin::mJoints, Json::Read::Array<Index, Json::Read::Number<Index>>>("joints"),
  };
  Gltf2::Skin result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Node object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Node ReadNode(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Node::mName, Json::Read::StringView>("name"),
    Json::MakeProperty<&Gltf2::Node::mTranslation, ReadFixedFloatVector<Dali::Vector3, 3u>>("translation"),
    Json::MakeProperty<&Gltf2::Node::mRotation, ReadQuaternion>("rotation"),
    Json::MakeProperty<&Gltf2::Node::mScale, ReadFixedFloatVector<Dali::Vector3, 3u>>("scale"),
    Json::MakeProperty<&Gltf2::Node::SetMatrix, ReadMatrix4>("matrix"),
    Json::MakeProperty<&Gltf2::Node::mChildren, Json::Read::Array<Index, Json::Read::Number<Index>>>("children"),
    Json::MakeProperty<&Gltf2::Node::mMesh, Json::Read::Number<Index>>("mesh"),
    Json::MakeProperty<&Gltf2::Node::mSkin, Json::Read::Number<Index>>("skin"),
    Json::MakeProperty<&Gltf2::Node::mWeights, Json::Read::Array<float, Json::Read::Number<float>>>("weights"),
  };
  Gltf2::Node result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Animation::Channel::Target object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Animation::Channel::Target ReadAnimationTarget(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Animation::Channel::Target::mNode, Json::Read::Number<Index>>("node"),
    Json::MakeProperty<&Gltf2::Animation::Channel::Target::mPath, Json::Read::StringView>("path"),
  };
  Gltf2::Animation::Channel::Target result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Animation::Channel object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Animation::Channel ReadAnimationChannel(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Animation::Channel::mSampler, Json::Read::Number<Index>>("sampler"),
    Json::MakeProperty<&Gltf2::Animation::Channel::mTarget, ReadAnimationTarget>("target"),
  };
  Gltf2::Animation::Channel result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Animation::Sampler object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Animation::Sampler ReadAnimationSampler(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Animation::Sampler::mInput, Json::Read::Number<Index>>("input"),
    Json::MakeProperty<&Gltf2::Animation::Sampler::mOutput, Json::Read::Number<Index>>("output"),
    Json::MakeProperty<&Gltf2::Animation::Sampler::mInterpolation, Json::Read::StringView>("interpolation"),
  };
  Gltf2::Animation::Sampler result{}; ///< Work around a suspected GCC 14.2 ARMv7 -Wunused-value false positive.
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Animation object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Animation ReadAnimation(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Animation::mName, Json::Read::StringView>("name"),
    Json::MakeProperty<&Gltf2::Animation::mChannels, Json::Read::Array<Gltf2::Animation::Channel, ReadAnimationChannel>>("channels"),
    Json::MakeProperty<&Gltf2::Animation::mSamplers, Json::Read::Array<Gltf2::Animation::Sampler, ReadAnimationSampler>>("samplers"),
  };
  Gltf2::Animation result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Reads a glTF Scene object.
 *
 * @param[in] node JSON object to read
 * @return Decoded glTF object
 */
Gltf2::Scene ReadScene(const Json::Node& node)
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Scene::mName, Json::Read::StringView>("name"),
    Json::MakeProperty<&Gltf2::Scene::mNodes, Json::Read::Array<Index, Json::Read::Number<Index>>>("nodes"),
  };
  Gltf2::Scene result;
  READER.ReadObject(node, result);
  return result;
}

/**
 * @brief Returns the reader for the glTF root object.
 *
 * @return Immutable document reader
 */
const auto& GetDocumentReader()
{
  static constexpr Json::Reader READER{
    Json::MakeProperty<&Gltf2::Document::mBuffers, Json::Read::Array<Gltf2::Buffer, ReadBuffer>>("buffers"),
    Json::MakeProperty<&Gltf2::Document::mBufferViews, Json::Read::Array<Gltf2::BufferView, ReadBufferView>>("bufferViews"),
    Json::MakeProperty<&Gltf2::Document::mAccessors, Json::Read::Array<Gltf2::Accessor, ReadAccessor>>("accessors"),
    Json::MakeProperty<&Gltf2::Document::mImages, Json::Read::Array<Gltf2::Image, ReadImage>>("images"),
    Json::MakeProperty<&Gltf2::Document::mSamplers, Json::Read::Array<Gltf2::Sampler, ReadSampler>>("samplers"),
    Json::MakeProperty<&Gltf2::Document::mTextures, Json::Read::Array<Gltf2::Texture, ReadTexture>>("textures"),
    Json::MakeProperty<&Gltf2::Document::mMaterials, Json::Read::Array<Gltf2::Material, ReadMaterial>>("materials"),
    Json::MakeProperty<&Gltf2::Document::mMeshes, Json::Read::Array<Gltf2::Mesh, ReadMesh>>("meshes"),
    Json::MakeProperty<&Gltf2::Document::mSkins, Json::Read::Array<Gltf2::Skin, ReadSkin>>("skins"),
    Json::MakeProperty<&Gltf2::Document::mNodes, Json::Read::Array<Gltf2::Node, ReadNode>>("nodes"),
    Json::MakeProperty<&Gltf2::Document::mAnimations, Json::Read::Array<Gltf2::Animation, ReadAnimation>>("animations"),
    Json::MakeProperty<&Gltf2::Document::mScenes, Json::Read::Array<Gltf2::Scene, ReadScene>>("scenes"),
    Json::MakeProperty<&Gltf2::Document::mScene, Json::Read::Number<Index>>("scene"),
    Json::MakeProperty<&Gltf2::Document::mExtensionsUsed, Json::Read::Array<std::string_view, Json::Read::StringView>>("extensionsUsed"),
    Json::MakeProperty<&Gltf2::Document::mExtensionsRequired, Json::Read::Array<std::string_view, Json::Read::StringView>>("extensionsRequired"),
  };
  return READER;
}

bool ValidateDocumentStructure(const Gltf2::Document& doc)
{
  if(doc.mAsset.mVersion.empty() || doc.mAsset.mVersion[0] != '2')
  {
    DALI_LOG_ERROR("Unsupported or missing glTF asset version\n");
    return false;
  }

  for(std::string_view ext : doc.mExtensionsRequired)
  {
    if(ext != "KHR_texture_transform" && ext != "KHR_mesh_quantization")
    {
      DALI_LOG_ERROR("Unsupported required glTF extension: %.*s\n", static_cast<int>(ext.size()), ext.data());
      return false;
    }
  }

  for(const auto& buf : doc.mBuffers)
  {
    if(buf.mByteLength == 0u)
    {
      return false;
    }
  }

  for(const auto& view : doc.mBufferViews)
  {
    if(view.mBuffer >= doc.mBuffers.size() || view.mByteLength == 0u)
    {
      return false;
    }
    const auto& buffer = doc.mBuffers[view.mBuffer];
    if(static_cast<uint64_t>(view.mByteOffset) + view.mByteLength > buffer.mByteLength)
    {
      return false;
    }
  }

  for(const auto& acc : doc.mAccessors)
  {
    const uint32_t compSize  = Gltf2::GetComponentByteSize(acc.mComponentType);
    const uint32_t elemCount = Gltf2::GetAccessorElementCount(acc.mType);
    if(acc.mCount == 0u || compSize == 0u || elemCount == 0u)
    {
      return false;
    }

    const uint32_t elemSize = compSize * elemCount;
    if(acc.mBufferView != INVALID_INDEX)
    {
      if(acc.mBufferView >= doc.mBufferViews.size())
      {
        return false;
      }
      const auto&    view   = doc.mBufferViews[acc.mBufferView];
      const uint32_t stride = (view.mByteStride == 0u) ? elemSize : view.mByteStride;
      if(stride < elemSize)
      {
        return false;
      }
      const uint64_t requiredBytes = static_cast<uint64_t>(acc.mByteOffset) +
                                     static_cast<uint64_t>(acc.mCount - 1u) * stride + elemSize;
      if(requiredBytes > view.mByteLength)
      {
        return false;
      }
    }
    else if(!acc.mHasSparse)
    {
      return false;
    }

    if(acc.mHasSparse)
    {
      if(acc.mSparse.mCount == 0u || acc.mSparse.mCount > acc.mCount)
      {
        return false;
      }
      const auto&    idxDesc = acc.mSparse.mIndices;
      const uint32_t idxSize = Gltf2::GetComponentByteSize(idxDesc.mComponentType);
      if((idxDesc.mComponentType != Gltf2::ComponentType::UNSIGNED_BYTE &&
          idxDesc.mComponentType != Gltf2::ComponentType::UNSIGNED_SHORT &&
          idxDesc.mComponentType != Gltf2::ComponentType::UNSIGNED_INT) ||
         idxDesc.mBufferView >= doc.mBufferViews.size())
      {
        return false;
      }
      const auto&    idxView   = doc.mBufferViews[idxDesc.mBufferView];
      const uint32_t idxStride = (idxView.mByteStride == 0u) ? idxSize : idxView.mByteStride;
      if(idxStride < idxSize ||
         static_cast<uint64_t>(idxDesc.mByteOffset) + static_cast<uint64_t>(acc.mSparse.mCount - 1u) * idxStride + idxSize > idxView.mByteLength)
      {
        return false;
      }

      const auto& valDesc = acc.mSparse.mValues;
      if(valDesc.mBufferView >= doc.mBufferViews.size())
      {
        return false;
      }
      const auto&    valView   = doc.mBufferViews[valDesc.mBufferView];
      const uint32_t valStride = (valView.mByteStride == 0u) ? elemSize : valView.mByteStride;
      if(valStride < elemSize ||
         static_cast<uint64_t>(valDesc.mByteOffset) + static_cast<uint64_t>(acc.mSparse.mCount - 1u) * valStride + elemSize > valView.mByteLength)
      {
        return false;
      }
    }
  }

  for(const auto& img : doc.mImages)
  {
    if(img.mUri.empty() && img.mBufferView >= doc.mBufferViews.size())
    {
      return false;
    }
  }

  for(const auto& tex : doc.mTextures)
  {
    if(tex.mSource >= doc.mImages.size() ||
       (tex.mSampler != INVALID_INDEX && tex.mSampler >= doc.mSamplers.size()))
    {
      return false;
    }
  }

  for(const auto& mat : doc.mMaterials)
  {
    const Index texIndices[]{
      mat.mPbrMetallicRoughness.mBaseColorTexture.mIndex,
      mat.mPbrMetallicRoughness.mMetallicRoughnessTexture.mIndex,
      mat.mNormalTexture.mIndex,
      mat.mOcclusionTexture.mIndex,
      mat.mEmissiveTexture.mIndex,
    };
    for(const Index texIdx : texIndices)
    {
      if(texIdx != INVALID_INDEX && texIdx >= doc.mTextures.size())
      {
        return false;
      }
    }
  }

  for(const auto& mesh : doc.mMeshes)
  {
    for(const auto& prim : mesh.mPrimitives)
    {
      if(prim.mMode >= Gltf2::Mesh::Primitive::INVALID ||
         (prim.mMaterial != INVALID_INDEX && prim.mMaterial >= doc.mMaterials.size()))
      {
        return false;
      }
      if(prim.mIndices != INVALID_INDEX)
      {
        if(prim.mIndices >= doc.mAccessors.size())
        {
          return false;
        }
        const auto& idxAcc = doc.mAccessors[prim.mIndices];
        if(idxAcc.mType != Gltf2::AccessorType::SCALAR ||
           (idxAcc.mComponentType != Gltf2::ComponentType::UNSIGNED_BYTE &&
            idxAcc.mComponentType != Gltf2::ComponentType::UNSIGNED_SHORT &&
            idxAcc.mComponentType != Gltf2::ComponentType::UNSIGNED_INT))
        {
          return false;
        }
      }

      bool     hasPositions = false;
      uint32_t vertexCount  = 0u;
      for(const auto& attr : prim.mAttributes)
      {
        if(attr.mAccessor >= doc.mAccessors.size())
        {
          return false;
        }
        const auto& attrAcc = doc.mAccessors[attr.mAccessor];
        if(attr.mSemantic == Gltf2::AttributeSemantic::POSITION)
        {
          if(attrAcc.mType != Gltf2::AccessorType::VEC3)
          {
            return false;
          }
          hasPositions = true;
          vertexCount  = attrAcc.mCount;
        }
        else if(attr.mSemantic == Gltf2::AttributeSemantic::JOINTS && attr.mSetIndex < Skinning::MAX_JOINT_SETS)
        {
          if(attrAcc.mType != Gltf2::AccessorType::VEC4 ||
             (attrAcc.mComponentType != Gltf2::ComponentType::UNSIGNED_BYTE &&
              attrAcc.mComponentType != Gltf2::ComponentType::UNSIGNED_SHORT &&
              attrAcc.mComponentType != Gltf2::ComponentType::FLOAT))
          {
            return false;
          }
        }
        else if(attr.mSemantic == Gltf2::AttributeSemantic::WEIGHTS && attr.mSetIndex < Skinning::MAX_JOINT_SETS)
        {
          if(attrAcc.mType != Gltf2::AccessorType::VEC4 ||
             (attrAcc.mComponentType != Gltf2::ComponentType::FLOAT &&
              attrAcc.mComponentType != Gltf2::ComponentType::UNSIGNED_BYTE &&
              attrAcc.mComponentType != Gltf2::ComponentType::UNSIGNED_SHORT) ||
             (attrAcc.mComponentType != Gltf2::ComponentType::FLOAT && !attrAcc.mNormalized))
          {
            return false;
          }
        }
      }
      if(!hasPositions)
      {
        return false;
      }

      if(!prim.mTargets.empty())
      {
        if(!mesh.mWeights.empty() && mesh.mWeights.size() < prim.mTargets.size())
        {
          return false;
        }
        for(const auto& target : prim.mTargets)
        {
          const Index targetAccIds[3] = {target.mPositions, target.mNormals, target.mTangents};
          for(Index tAccIdx : targetAccIds)
          {
            if(tAccIdx == INVALID_INDEX)
            {
              continue;
            }
            if(tAccIdx >= doc.mAccessors.size())
            {
              return false;
            }
            const auto& tAcc = doc.mAccessors[tAccIdx];
            if(tAcc.mType != Gltf2::AccessorType::VEC3 ||
               tAcc.mCount != vertexCount ||
               (tAcc.mComponentType != Gltf2::ComponentType::FLOAT &&
                tAcc.mComponentType != Gltf2::ComponentType::BYTE &&
                tAcc.mComponentType != Gltf2::ComponentType::SHORT))
            {
              return false;
            }
          }
        }
      }
    }
  }

  for(const auto& skin : doc.mSkins)
  {
    if(skin.mJoints.empty() ||
       (skin.mSkeleton != INVALID_INDEX && skin.mSkeleton >= doc.mNodes.size()))
    {
      return false;
    }
    for(Index jointIdx : skin.mJoints)
    {
      if(jointIdx >= doc.mNodes.size())
      {
        return false;
      }
    }
    if(skin.mInverseBindMatrices != INVALID_INDEX)
    {
      if(skin.mInverseBindMatrices >= doc.mAccessors.size())
      {
        return false;
      }
      const auto& ibmAcc = doc.mAccessors[skin.mInverseBindMatrices];
      if(ibmAcc.mType != Gltf2::AccessorType::MAT4 ||
         ibmAcc.mComponentType != Gltf2::ComponentType::FLOAT ||
         ibmAcc.mCount < skin.mJoints.size())
      {
        return false;
      }
    }
  }

  for(const auto& node : doc.mNodes)
  {
    if(node.mMesh != INVALID_INDEX && node.mMesh >= doc.mMeshes.size())
    {
      return false;
    }
    if(node.mSkin != INVALID_INDEX && node.mSkin >= doc.mSkins.size())
    {
      return false;
    }
    if(!node.mWeights.empty() && node.mMesh != INVALID_INDEX)
    {
      for(const auto& prim : doc.mMeshes[node.mMesh].mPrimitives)
      {
        if(!prim.mTargets.empty() && node.mWeights.size() < prim.mTargets.size())
        {
          return false;
        }
      }
    }
    for(Index childIdx : node.mChildren)
    {
      if(childIdx >= doc.mNodes.size())
      {
        return false;
      }
    }
  }

  if(doc.mScene != INVALID_INDEX && doc.mScene >= doc.mScenes.size())
  {
    return false;
  }
  for(const auto& scene : doc.mScenes)
  {
    for(Index rootNodeIdx : scene.mNodes)
    {
      if(rootNodeIdx >= doc.mNodes.size())
      {
        return false;
      }
    }
  }

  return true;
}

Dali::WrapMode::Type ToDaliWrapMode(Gltf2::WrapType wrap) noexcept
{
  switch(wrap)
  {
    case Gltf2::WrapType::CLAMP_TO_EDGE:
      return Dali::WrapMode::CLAMP_TO_EDGE;
    case Gltf2::WrapType::MIRRORED_REPEAT:
      return Dali::WrapMode::MIRRORED_REPEAT;
    case Gltf2::WrapType::REPEAT:
    default:
      return Dali::WrapMode::REPEAT;
  }
}

Dali::FilterMode::Type ToDaliMinFilterMode(Gltf2::FilterType filter) noexcept
{
  switch(filter)
  {
    case Gltf2::FilterType::NEAREST:
      return Dali::FilterMode::NEAREST;
    case Gltf2::FilterType::NEAREST_MIPMAP_NEAREST:
      return Dali::FilterMode::NEAREST_MIPMAP_NEAREST;
    case Gltf2::FilterType::LINEAR_MIPMAP_NEAREST:
      return Dali::FilterMode::LINEAR_MIPMAP_NEAREST;
    case Gltf2::FilterType::NEAREST_MIPMAP_LINEAR:
      return Dali::FilterMode::NEAREST_MIPMAP_LINEAR;
    case Gltf2::FilterType::LINEAR_MIPMAP_LINEAR:
      return Dali::FilterMode::LINEAR_MIPMAP_LINEAR;
    case Gltf2::FilterType::LINEAR:
    default:
      return Dali::FilterMode::LINEAR;
  }
}

SamplerFlags::Type ConvertSamplerFlags(const Gltf2::Document& doc, Index samplerIdx) noexcept
{
  if(samplerIdx == INVALID_INDEX || samplerIdx >= doc.mSamplers.size())
  {
    return SamplerFlags::DEFAULT;
  }
  const auto&                  s         = doc.mSamplers[samplerIdx];
  const Dali::FilterMode::Type minFilter = ToDaliMinFilterMode(s.mMinFilter);
  const Dali::FilterMode::Type magFilter = (s.mMagFilter == Gltf2::FilterType::NEAREST)
                                             ? Dali::FilterMode::NEAREST
                                             : Dali::FilterMode::LINEAR;
  return SamplerFlags::Encode(minFilter, magFilter, ToDaliWrapMode(s.mWrapS), ToDaliWrapMode(s.mWrapT));
}

bool MapComponentStorage(Gltf2::ComponentType gltfType, MeshDefinition::ComponentStorage& outStorage) noexcept
{
  switch(gltfType)
  {
    case Gltf2::ComponentType::FLOAT:
      outStorage = MeshDefinition::ComponentStorage::FLOAT;
      return true;
    case Gltf2::ComponentType::BYTE:
      outStorage = MeshDefinition::ComponentStorage::S8;
      return true;
    case Gltf2::ComponentType::UNSIGNED_BYTE:
      outStorage = MeshDefinition::ComponentStorage::U8;
      return true;
    case Gltf2::ComponentType::SHORT:
      outStorage = MeshDefinition::ComponentStorage::S16;
      return true;
    case Gltf2::ComponentType::UNSIGNED_SHORT:
      outStorage = MeshDefinition::ComponentStorage::U16;
      return true;
    case Gltf2::ComponentType::UNSIGNED_INT:
      outStorage = MeshDefinition::ComponentStorage::U32;
      return true;
    case Gltf2::ComponentType::INVALID:
      return false;
  }
  return false;
}

bool ConvertMeshAccessor(const Gltf2::Document& doc, Index accessorIdx, MeshDefinition::Accessor& outAccessor)
{
  const auto& src = doc.mAccessors[accessorIdx];

  MeshDefinition::ComponentStorage storage = MeshDefinition::ComponentStorage::FLOAT;
  if(!MapComponentStorage(src.mComponentType, storage))
  {
    return false;
  }

  outAccessor                   = MeshDefinition::Accessor{};
  outAccessor.mCount            = src.mCount;
  outAccessor.mComponentStorage = storage;
  outAccessor.mComponentCount   = Gltf2::GetAccessorElementCount(src.mType);
  outAccessor.mNormalized       = src.mNormalized;
  outAccessor.mMin              = src.mMin;
  outAccessor.mMax              = src.mMax;

  if(src.mBufferView != INVALID_INDEX)
  {
    const auto& view        = doc.mBufferViews[src.mBufferView];
    outAccessor.mBufferIdx  = view.mBuffer;
    outAccessor.mByteOffset = view.mByteOffset + src.mByteOffset;
    outAccessor.mByteStride = view.mByteStride;
  }

  if(src.mHasSparse)
  {
    MeshDefinition::ComponentStorage idxStorage = MeshDefinition::ComponentStorage::U16;
    if(!MapComponentStorage(src.mSparse.mIndices.mComponentType, idxStorage))
    {
      return false;
    }
    const auto& idxView = doc.mBufferViews[src.mSparse.mIndices.mBufferView];
    const auto& valView = doc.mBufferViews[src.mSparse.mValues.mBufferView];

    outAccessor.mHasSparse                 = true;
    outAccessor.mSparse.mCount             = src.mSparse.mCount;
    outAccessor.mSparse.mIndicesBufferIdx  = idxView.mBuffer;
    outAccessor.mSparse.mIndicesByteOffset = idxView.mByteOffset + src.mSparse.mIndices.mByteOffset;
    outAccessor.mSparse.mIndicesByteStride = idxView.mByteStride;
    outAccessor.mSparse.mIndicesStorage    = idxStorage;
    outAccessor.mSparse.mValuesBufferIdx   = valView.mBuffer;
    outAccessor.mSparse.mValuesByteOffset  = valView.mByteOffset + src.mSparse.mValues.mByteOffset;
    outAccessor.mSparse.mValuesByteStride  = valView.mByteStride;
  }

  return outAccessor.IsDefined();
}

bool ExtractTextureDefinition(const Gltf2::Document&         document,
                              std::vector<BufferDefinition>& outBuffers,
                              const Gltf2::TextureInfo&      texInfo,
                              bool&                          outHasTexture,
                              TextureDefinition&             outTextureDef)
{
  outHasTexture = false;
  if(texInfo.mIndex == INVALID_INDEX)
  {
    return true;
  }

  const auto&       srcTex = document.mTextures[texInfo.mIndex];
  const auto&       srcImg = document.mImages[srcTex.mSource];
  TextureDefinition texDef;
  texDef.mSamplerFlags = ConvertSamplerFlags(document, srcTex.mSampler);

  if(texInfo.mExtensions.mHasTextureTransform)
  {
    texDef.mTransform    = texInfo.mExtensions.mTextureTransform.GetTransform();
    texDef.mHasTransform = (texDef.mTransform != Dali::Matrix3::IDENTITY);
  }

  if(!srcImg.mUri.empty())
  {
    texDef.mImageUri = std::string(srcImg.mUri);
  }
  else if(srcImg.mBufferView != INVALID_INDEX)
  {
    const auto& view = document.mBufferViews[srcImg.mBufferView];
    if(view.mBuffer >= outBuffers.size() || !outBuffers[view.mBuffer].IsAvailable())
    {
      DALI_LOG_ERROR("Unavailable image bufferView buffer %u\n", view.mBuffer);
      return false;
    }
    auto& stream = outBuffers[view.mBuffer].GetBufferStream();
    stream.imbue(std::locale::classic());
    stream.clear();
    texDef.mTextureBuffer.Resize(view.mByteLength);
    if(view.mByteLength > 0u &&
       (!stream.seekg(static_cast<std::streamoff>(view.mByteOffset), std::ios::beg) ||
        !stream.read(reinterpret_cast<char*>(texDef.mTextureBuffer.Data()), static_cast<std::streamsize>(view.mByteLength))))
    {
      DALI_LOG_ERROR("Failed reading embedded image bytes from bufferView\n");
      return false;
    }
  }

  outHasTexture = true;
  outTextureDef = std::move(texDef);
  return true;
}

struct MeshPrimitiveRange
{
  Index    mFirstMeshEntry{0u};
  uint32_t mPrimitiveCount{0u};
};

void ConvertGltfNodeRecursive(const Gltf2::Document&                 doc,
                              const std::vector<MeshPrimitiveRange>& meshRanges,
                              Index                                  gltfNodeIdx,
                              Index                                  parentRuntimeIdx,
                              std::vector<bool>&                     visitedGltfNodes,
                              std::vector<Index>&                    gltfToRuntimeNode,
                              Index&                                 defaultMaterialIdx,
                              LoadResult&                            outResult)
{
  if(gltfNodeIdx >= doc.mNodes.size() || visitedGltfNodes[gltfNodeIdx])
  {
    return;
  }
  visitedGltfNodes[gltfNodeIdx] = true;

  const auto&    gltfNode = doc.mNodes[gltfNodeIdx];
  NodeDefinition nodeDef;
  nodeDef.mParentIdx    = parentRuntimeIdx;
  nodeDef.mPosition     = gltfNode.mTranslation;
  nodeDef.mOrientation  = gltfNode.mRotation;
  nodeDef.mScale        = gltfNode.mScale;
  nodeDef.mSkinIdx      = gltfNode.mSkin;
  nodeDef.mMorphWeights = gltfNode.mWeights;

  if(!gltfNode.mName.empty())
  {
    nodeDef.mName = std::string(gltfNode.mName);
  }
  else
  {
    std::ostringstream nameStream;
    nameStream.imbue(std::locale::classic());
    nameStream << "node_" << outResult.mScene.GetNodeCount();
    nodeDef.mName = nameStream.str();
  }

  if(gltfNode.mMesh != INVALID_INDEX && gltfNode.mMesh < meshRanges.size())
  {
    const auto& gltfMesh = doc.mMeshes[gltfNode.mMesh];
    const auto& range    = meshRanges[gltfNode.mMesh];
    nodeDef.mRenderables.reserve(range.mPrimitiveCount);

    for(uint32_t p = 0u; p < range.mPrimitiveCount; ++p)
    {
      Index matIdx = gltfMesh.mPrimitives[p].mMaterial;
      if(matIdx == INVALID_INDEX)
      {
        if(defaultMaterialIdx == INVALID_INDEX)
        {
          defaultMaterialIdx = static_cast<Index>(outResult.mResources.mMaterials.size());
          outResult.mResources.mMaterials.push_back(ResourceBundle::MaterialEntry{});
        }
        matIdx = defaultMaterialIdx;
      }
      nodeDef.mRenderables.push_back(Renderable{range.mFirstMeshEntry + p, matIdx});
    }
  }

  const Index runtimeIdx         = outResult.mScene.AddNode(std::move(nodeDef));
  gltfToRuntimeNode[gltfNodeIdx] = runtimeIdx;
  for(Index childGltfIdx : gltfNode.mChildren)
  {
    ConvertGltfNodeRecursive(doc, meshRanges, childGltfIdx, runtimeIdx, visitedGltfNodes, gltfToRuntimeNode, defaultMaterialIdx, outResult);
  }
}

bool ReadAccessorAsFloats(const Gltf2::Document&         doc,
                          std::vector<BufferDefinition>& buffers,
                          Index                          accessorIdx,
                          uint32_t                       expectedComponents,
                          std::vector<float>&            outValues)
{
  if(accessorIdx >= doc.mAccessors.size())
  {
    return false;
  }

  const auto&    acc      = doc.mAccessors[accessorIdx];
  const uint32_t elemCnt  = Gltf2::GetAccessorElementCount(acc.mType);
  const uint32_t compSize = Gltf2::GetComponentByteSize(acc.mComponentType);
  if(elemCnt != expectedComponents || compSize == 0u || acc.mCount == 0u)
  {
    return false;
  }

  auto decodeScalar = [](Gltf2::ComponentType compType, bool normalized, const uint8_t* src, float& outVal) -> bool
  {
    switch(compType)
    {
      case Gltf2::ComponentType::FLOAT:
      {
        std::memcpy(&outVal, src, sizeof(float));
        return true;
      }
      case Gltf2::ComponentType::BYTE:
      {
        int8_t value = 0;
        std::memcpy(&value, src, sizeof(int8_t));
        outVal = normalized ? Dali::Max(static_cast<float>(value) / 127.0f, -1.0f) : static_cast<float>(value);
        return true;
      }
      case Gltf2::ComponentType::UNSIGNED_BYTE:
      {
        uint8_t value = 0u;
        std::memcpy(&value, src, sizeof(uint8_t));
        outVal = normalized ? (static_cast<float>(value) / 255.0f) : static_cast<float>(value);
        return true;
      }
      case Gltf2::ComponentType::SHORT:
      {
        int16_t value = 0;
        std::memcpy(&value, src, sizeof(int16_t));
        outVal = normalized ? Dali::Max(static_cast<float>(value) / 32767.0f, -1.0f) : static_cast<float>(value);
        return true;
      }
      case Gltf2::ComponentType::UNSIGNED_SHORT:
      {
        uint16_t value = 0u;
        std::memcpy(&value, src, sizeof(uint16_t));
        outVal = normalized ? (static_cast<float>(value) / 65535.0f) : static_cast<float>(value);
        return true;
      }
      default:
        return false;
    }
  };

  const uint32_t elemBytes = compSize * elemCnt;
  outValues.assign(static_cast<size_t>(acc.mCount) * elemCnt, 0.0f);

  if(acc.mBufferView != INVALID_INDEX)
  {
    if(acc.mBufferView >= doc.mBufferViews.size())
    {
      return false;
    }
    const auto& view = doc.mBufferViews[acc.mBufferView];
    if(view.mBuffer >= buffers.size() || !buffers[view.mBuffer].IsAvailable())
    {
      return false;
    }

    const uint32_t stride      = (view.mByteStride == 0u) ? elemBytes : view.mByteStride;
    const uint64_t totalOffset = static_cast<uint64_t>(view.mByteOffset) + acc.mByteOffset;
    const uint64_t requiredEnd = static_cast<uint64_t>(acc.mByteOffset) + static_cast<uint64_t>(acc.mCount - 1u) * stride + elemBytes;
    if(stride < elemBytes || requiredEnd > view.mByteLength)
    {
      return false;
    }

    const uint64_t       readSpan = static_cast<uint64_t>(acc.mCount - 1u) * stride + elemBytes;
    std::vector<uint8_t> rawBytes(static_cast<size_t>(readSpan));
    std::iostream&       stream = buffers[view.mBuffer].GetBufferStream();
    stream.clear();
    stream.seekg(static_cast<std::streamoff>(totalOffset), std::ios::beg);
    stream.read(reinterpret_cast<char*>(rawBytes.data()), static_cast<std::streamsize>(readSpan));
    if(!stream || static_cast<uint64_t>(stream.gcount()) != readSpan)
    {
      return false;
    }

    for(uint32_t i = 0u; i < acc.mCount; ++i)
    {
      const uint8_t* elemPtr = rawBytes.data() + static_cast<size_t>(i) * stride;
      float*         dst     = outValues.data() + static_cast<size_t>(i) * elemCnt;
      for(uint32_t c = 0u; c < elemCnt; ++c)
      {
        if(!decodeScalar(acc.mComponentType, acc.mNormalized, elemPtr + static_cast<size_t>(c) * compSize, dst[c]))
        {
          return false;
        }
      }
    }
  }
  else if(!acc.mHasSparse)
  {
    return false;
  }

  if(acc.mHasSparse && acc.mSparse.mCount > 0u)
  {
    const auto&    idxDesc = acc.mSparse.mIndices;
    const auto&    valDesc = acc.mSparse.mValues;
    const uint32_t idxSize = Gltf2::GetComponentByteSize(idxDesc.mComponentType);
    if(idxDesc.mBufferView >= doc.mBufferViews.size() || valDesc.mBufferView >= doc.mBufferViews.size() || idxSize == 0u)
    {
      return false;
    }
    const auto& idxView = doc.mBufferViews[idxDesc.mBufferView];
    const auto& valView = doc.mBufferViews[valDesc.mBufferView];
    if(idxView.mBuffer >= buffers.size() || !buffers[idxView.mBuffer].IsAvailable() ||
       valView.mBuffer >= buffers.size() || !buffers[valView.mBuffer].IsAvailable())
    {
      return false;
    }

    const uint32_t       idxStride   = (idxView.mByteStride == 0u) ? idxSize : idxView.mByteStride;
    const uint64_t       idxReadSpan = static_cast<uint64_t>(acc.mSparse.mCount - 1u) * idxStride + idxSize;
    std::vector<uint8_t> rawIdxBytes(static_cast<size_t>(idxReadSpan));
    {
      std::iostream& idxStream = buffers[idxView.mBuffer].GetBufferStream();
      idxStream.clear();
      idxStream.seekg(static_cast<std::streamoff>(static_cast<uint64_t>(idxView.mByteOffset) + idxDesc.mByteOffset), std::ios::beg);
      idxStream.read(reinterpret_cast<char*>(rawIdxBytes.data()), static_cast<std::streamsize>(idxReadSpan));
      if(!idxStream || static_cast<uint64_t>(idxStream.gcount()) != idxReadSpan)
      {
        return false;
      }
    }

    const uint32_t       valStride   = (valView.mByteStride == 0u) ? elemBytes : valView.mByteStride;
    const uint64_t       valReadSpan = static_cast<uint64_t>(acc.mSparse.mCount - 1u) * valStride + elemBytes;
    std::vector<uint8_t> rawValBytes(static_cast<size_t>(valReadSpan));
    {
      std::iostream& valStream = buffers[valView.mBuffer].GetBufferStream();
      valStream.clear();
      valStream.seekg(static_cast<std::streamoff>(static_cast<uint64_t>(valView.mByteOffset) + valDesc.mByteOffset), std::ios::beg);
      valStream.read(reinterpret_cast<char*>(rawValBytes.data()), static_cast<std::streamsize>(valReadSpan));
      if(!valStream || static_cast<uint64_t>(valStream.gcount()) != valReadSpan)
      {
        return false;
      }
    }

    for(uint32_t i = 0u; i < acc.mSparse.mCount; ++i)
    {
      const uint8_t* idxPtr      = rawIdxBytes.data() + static_cast<size_t>(i) * idxStride;
      uint32_t       targetIndex = 0u;
      if(idxDesc.mComponentType == Gltf2::ComponentType::UNSIGNED_BYTE)
      {
        targetIndex = static_cast<uint32_t>(*idxPtr);
      }
      else if(idxDesc.mComponentType == Gltf2::ComponentType::UNSIGNED_SHORT)
      {
        uint16_t v = 0u;
        std::memcpy(&v, idxPtr, sizeof(uint16_t));
        targetIndex = static_cast<uint32_t>(v);
      }
      else if(idxDesc.mComponentType == Gltf2::ComponentType::UNSIGNED_INT)
      {
        std::memcpy(&targetIndex, idxPtr, sizeof(uint32_t));
      }
      else
      {
        return false;
      }

      if(targetIndex >= acc.mCount)
      {
        return false;
      }

      const uint8_t* valPtr = rawValBytes.data() + static_cast<size_t>(i) * valStride;
      float*         dst    = outValues.data() + static_cast<size_t>(targetIndex) * elemCnt;
      for(uint32_t c = 0u; c < elemCnt; ++c)
      {
        if(!decodeScalar(acc.mComponentType, acc.mNormalized, valPtr + static_cast<size_t>(c) * compSize, dst[c]))
        {
          return false;
        }
      }
    }
  }

  return true;
}

uint32_t FindNodeMorphTargetCount(const Gltf2::Document& document, Index gltfNodeIdx) noexcept
{
  if(gltfNodeIdx >= document.mNodes.size())
  {
    return 0u;
  }
  const Index meshIdx = document.mNodes[gltfNodeIdx].mMesh;
  if(meshIdx == INVALID_INDEX || meshIdx >= document.mMeshes.size())
  {
    return 0u;
  }
  for(const auto& prim : document.mMeshes[meshIdx].mPrimitives)
  {
    if(!prim.mTargets.empty())
    {
      return std::min<uint32_t>(static_cast<uint32_t>(prim.mTargets.size()), BlendShapes::MAX_BLEND_SHAPE_NUMBER);
    }
  }
  return 0u;
}

void ConvertGltfAnimations(const Gltf2::Document&         document,
                           std::vector<BufferDefinition>& buffers,
                           const std::vector<Index>&      gltfToRuntimeNode,
                           LoadResult&                    outResult)
{
  for(const auto& srcAnim : document.mAnimations)
  {
    AnimationDefinition animDef;
    animDef.mName = std::string(srcAnim.mName);

    float maxTime = 0.0f;
    for(const auto& srcChannel : srcAnim.mChannels)
    {
      if(srcChannel.mTarget.mNode >= gltfToRuntimeNode.size() ||
         gltfToRuntimeNode[srcChannel.mTarget.mNode] == INVALID_INDEX ||
         srcChannel.mSampler >= srcAnim.mSamplers.size())
      {
        continue;
      }

      AnimationChannel::TargetPath targetPath         = AnimationChannel::TargetPath::TRANSLATION;
      uint32_t                     expectedComponents = 3u;
      uint32_t                     morphTargetCount   = 0u;
      if(srcChannel.mTarget.mPath == "translation")
      {
        targetPath         = AnimationChannel::TargetPath::TRANSLATION;
        expectedComponents = 3u;
      }
      else if(srcChannel.mTarget.mPath == "rotation")
      {
        targetPath         = AnimationChannel::TargetPath::ROTATION;
        expectedComponents = 4u;
      }
      else if(srcChannel.mTarget.mPath == "scale")
      {
        targetPath         = AnimationChannel::TargetPath::SCALE;
        expectedComponents = 3u;
      }
      else if(srcChannel.mTarget.mPath == "weights")
      {
        morphTargetCount = FindNodeMorphTargetCount(document, srcChannel.mTarget.mNode);
        if(morphTargetCount == 0u)
        {
          continue;
        }
        targetPath         = AnimationChannel::TargetPath::WEIGHTS;
        expectedComponents = 1u;
      }
      else
      {
        continue;
      }

      const auto& srcSampler = srcAnim.mSamplers[srcChannel.mSampler];

      AnimationChannel::Interpolation interpolation = AnimationChannel::Interpolation::LINEAR;
      if(srcSampler.mInterpolation == "STEP")
      {
        interpolation = AnimationChannel::Interpolation::STEP;
      }
      else if(srcSampler.mInterpolation == "CUBICSPLINE")
      {
        interpolation = AnimationChannel::Interpolation::CUBICSPLINE;
      }

      std::vector<float> timeStamps;
      if(!ReadAccessorAsFloats(document, buffers, srcSampler.mInput, 1u, timeStamps) || timeStamps.empty())
      {
        continue;
      }

      std::vector<float> rawOutputs;
      if(!ReadAccessorAsFloats(document, buffers, srcSampler.mOutput, expectedComponents, rawOutputs))
      {
        continue;
      }

      const size_t keyCount       = timeStamps.size();
      const bool   isCubicSpline  = (interpolation == AnimationChannel::Interpolation::CUBICSPLINE);
      const size_t expectedTuples = isCubicSpline ? (keyCount * 3u) : keyCount;
      const size_t valuesPerTuple = (targetPath == AnimationChannel::TargetPath::WEIGHTS)
                                      ? static_cast<size_t>(morphTargetCount)
                                      : static_cast<size_t>(expectedComponents);
      if(rawOutputs.size() < expectedTuples * valuesPerTuple)
      {
        continue;
      }

      for(float t : timeStamps)
      {
        if(t > maxTime)
        {
          maxTime = t;
        }
      }

      if(targetPath == AnimationChannel::TargetPath::WEIGHTS)
      {
        const Index runtimeNodeIdx = gltfToRuntimeNode[srcChannel.mTarget.mNode];
        for(uint32_t w = 0u; w < morphTargetCount; ++w)
        {
          AnimationChannel weightChannel;
          weightChannel.mTargetNodeIdx = runtimeNodeIdx;
          weightChannel.mTargetPath    = AnimationChannel::TargetPath::WEIGHTS;
          weightChannel.mInterpolation = interpolation;
          weightChannel.mWeightIndex   = w;
          weightChannel.mTimeStamps    = timeStamps;
          weightChannel.mFloatValues.reserve(keyCount);

          for(size_t k = 0u; k < keyCount; ++k)
          {
            const size_t tupleIdx = isCubicSpline ? (k * 3u + 1u) : k;
            weightChannel.mFloatValues.push_back(rawOutputs[tupleIdx * morphTargetCount + w]);
          }
          animDef.mChannels.push_back(std::move(weightChannel));
        }
        continue;
      }

      AnimationChannel channel;
      channel.mTargetNodeIdx = gltfToRuntimeNode[srcChannel.mTarget.mNode];
      channel.mTargetPath    = targetPath;
      channel.mInterpolation = interpolation;
      channel.mTimeStamps    = std::move(timeStamps);

      if(targetPath == AnimationChannel::TargetPath::ROTATION)
      {
        channel.mQuatValues.reserve(keyCount);
        for(size_t k = 0u; k < keyCount; ++k)
        {
          const size_t     tupleIdx = isCubicSpline ? (k * 3u + 1u) : k;
          const float*     v        = rawOutputs.data() + tupleIdx * 4u;
          Dali::Quaternion q(Dali::Vector4(v[0], v[1], v[2], v[3]));
          if(!Dali::EqualsZero(q.LengthSquared()))
          {
            q.Normalize();
          }
          else
          {
            q = Dali::Quaternion::IDENTITY;
          }
          channel.mQuatValues.push_back(q);
        }
      }
      else
      {
        channel.mVec3Values.reserve(keyCount);
        for(size_t k = 0u; k < keyCount; ++k)
        {
          const size_t tupleIdx = isCubicSpline ? (k * 3u + 1u) : k;
          const float* v        = rawOutputs.data() + tupleIdx * 3u;
          channel.mVec3Values.emplace_back(v[0], v[1], v[2]);
        }
      }

      animDef.mChannels.push_back(std::move(channel));
    }

    animDef.mDuration = maxTime;
    outResult.mScene.AddAnimation(std::move(animDef));
  }
}
} // namespace

bool ParseDocument(const Json::JsonDocument& jsonDoc, Gltf2::Document& outDocument)
{
  const Json::Node* rootNode = jsonDoc.GetRoot();
  if(!rootNode || rootNode->GetType() != Json::Node::OBJECT)
  {
    return false;
  }

  try
  {
    const Json::Node* assetNode = Json::FindObjectChild("asset", *rootNode);
    if(!assetNode || assetNode->GetType() != Json::Node::OBJECT)
    {
      return false;
    }
    if(const Json::Node* versionNode = Json::FindObjectChild("version", *assetNode))
    {
      outDocument.mAsset.mVersion = Json::Read::StringView(*versionNode);
    }
    if(const Json::Node* generatorNode = Json::FindObjectChild("generator", *assetNode))
    {
      outDocument.mAsset.mGenerator = Json::Read::StringView(*generatorNode);
    }

    GetDocumentReader().ReadObject(*rootNode, outDocument);
  }
  catch(const std::exception& e)
  {
    DALI_LOG_ERROR("glTF JSON deserialization error: %s\n", e.what());
    return false;
  }

  return ValidateDocumentStructure(outDocument);
}

bool ConvertDocumentToLoadResult(const Gltf2::Document& document,
                                 const std::string&     resourceDirectoryUrl,
                                 Dali::Vector<uint8_t>* embeddedBinChunk,
                                 LoadResult&            outResult)
{
  auto& outBuffers = outResult.mResources.mBuffers;
  outBuffers.reserve(document.mBuffers.size());
  for(size_t i = 0u; i < document.mBuffers.size(); ++i)
  {
    const auto& srcBuf = document.mBuffers[i];
    if(i == 0u && srcBuf.mUri.empty() && embeddedBinChunk != nullptr)
    {
      if(embeddedBinChunk->Count() < srcBuf.mByteLength)
      {
        DALI_LOG_ERROR("GLB BIN chunk shorter than declared buffer[0].byteLength\n");
        return false;
      }
      outBuffers.emplace_back(std::move(*embeddedBinChunk));
    }
    else if(!srcBuf.mUri.empty())
    {
      outBuffers.emplace_back(resourceDirectoryUrl, std::string(srcBuf.mUri), srcBuf.mByteLength);
    }
    else
    {
      DALI_LOG_ERROR("glTF buffer[%zu] missing URI and embedded BIN chunk\n", i);
      return false;
    }
  }

  auto& outMaterials = outResult.mResources.mMaterials;
  outMaterials.reserve(document.mMaterials.size());
  for(const auto& srcMat : document.mMaterials)
  {
    MaterialDefinition matDef;
    matDef.mBaseColorFactor   = srcMat.mPbrMetallicRoughness.mBaseColorFactor;
    matDef.mMetallicFactor    = srcMat.mPbrMetallicRoughness.mMetallicFactor;
    matDef.mRoughnessFactor   = srcMat.mPbrMetallicRoughness.mRoughnessFactor;
    matDef.mNormalScale       = srcMat.mNormalTexture.mScale;
    matDef.mOcclusionStrength = Dali::Clamp(srcMat.mOcclusionTexture.mStrength, 0.0f, 1.0f);
    matDef.mEmissiveFactor    = srcMat.mEmissiveFactor;
    matDef.mAlphaMode         = srcMat.mAlphaMode;
    matDef.mAlphaCutoff       = Dali::Clamp(srcMat.mAlphaCutoff, 0.0f, 1.0f);
    matDef.mDoubleSided       = srcMat.mDoubleSided;

    if(!ExtractTextureDefinition(document, outBuffers, srcMat.mPbrMetallicRoughness.mBaseColorTexture, matDef.mHasBaseColorTexture, matDef.mBaseColorTexture) ||
       !ExtractTextureDefinition(document, outBuffers, srcMat.mPbrMetallicRoughness.mMetallicRoughnessTexture, matDef.mHasMetallicRoughnessTexture, matDef.mMetallicRoughnessTexture) ||
       !ExtractTextureDefinition(document, outBuffers, srcMat.mNormalTexture, matDef.mHasNormalTexture, matDef.mNormalTexture) ||
       !ExtractTextureDefinition(document, outBuffers, srcMat.mOcclusionTexture, matDef.mHasOcclusionTexture, matDef.mOcclusionTexture) ||
       !ExtractTextureDefinition(document, outBuffers, srcMat.mEmissiveTexture, matDef.mHasEmissiveTexture, matDef.mEmissiveTexture))
    {
      return false;
    }

    outMaterials.push_back(ResourceBundle::MaterialEntry{std::move(matDef), MaterialResource{}});
  }

  auto&                           outMeshes = outResult.mResources.mMeshes;
  std::vector<MeshPrimitiveRange> meshRanges;
  meshRanges.reserve(document.mMeshes.size());

  uint32_t totalPrimitives = 0u;
  for(const auto& srcMesh : document.mMeshes)
  {
    totalPrimitives += static_cast<uint32_t>(srcMesh.mPrimitives.size());
  }
  outMeshes.reserve(totalPrimitives);

  for(const auto& srcMesh : document.mMeshes)
  {
    const Index firstEntry = static_cast<Index>(outMeshes.size());
    for(const auto& srcPrim : srcMesh.mPrimitives)
    {
      MeshDefinition meshDef;
      meshDef.mPrimitiveType = GLTF_TO_DALI_PRIMITIVE_MODES[srcPrim.mMode];

      if(srcPrim.mIndices != INVALID_INDEX && !ConvertMeshAccessor(document, srcPrim.mIndices, meshDef.mIndices))
      {
        return false;
      }

      std::array<std::optional<MeshDefinition::Accessor>, Skinning::MAX_JOINT_SETS> jointSets;
      std::array<std::optional<MeshDefinition::Accessor>, Skinning::MAX_JOINT_SETS> weightSets;

      for(const auto& attr : srcPrim.mAttributes)
      {
        switch(attr.mSemantic)
        {
          case Gltf2::AttributeSemantic::POSITION:
            if(!ConvertMeshAccessor(document, attr.mAccessor, meshDef.mPositions))
            {
              return false;
            }
            break;
          case Gltf2::AttributeSemantic::NORMAL:
            if(!ConvertMeshAccessor(document, attr.mAccessor, meshDef.mNormals))
            {
              return false;
            }
            break;
          case Gltf2::AttributeSemantic::TEXCOORD_0:
            if(!ConvertMeshAccessor(document, attr.mAccessor, meshDef.mTexCoords))
            {
              return false;
            }
            break;
          case Gltf2::AttributeSemantic::TANGENT:
            if(!ConvertMeshAccessor(document, attr.mAccessor, meshDef.mTangents))
            {
              return false;
            }
            break;
          case Gltf2::AttributeSemantic::JOINTS:
            if(attr.mSetIndex < Skinning::MAX_JOINT_SETS)
            {
              MeshDefinition::Accessor jAcc;
              if(!ConvertMeshAccessor(document, attr.mAccessor, jAcc))
              {
                return false;
              }
              jAcc.mNormalized          = false;
              jointSets[attr.mSetIndex] = std::move(jAcc);
            }
            break;
          case Gltf2::AttributeSemantic::WEIGHTS:
            if(attr.mSetIndex < Skinning::MAX_JOINT_SETS)
            {
              MeshDefinition::Accessor wAcc;
              if(!ConvertMeshAccessor(document, attr.mAccessor, wAcc))
              {
                return false;
              }
              wAcc.mNormalized           = (document.mAccessors[attr.mAccessor].mComponentType != Gltf2::ComponentType::FLOAT);
              weightSets[attr.mSetIndex] = std::move(wAcc);
            }
            break;
          case Gltf2::AttributeSemantic::IGNORED:
            break;
        }
      }

      for(uint32_t setIdx = 0u; setIdx < Skinning::MAX_JOINT_SETS; ++setIdx)
      {
        if(!jointSets[setIdx].has_value() || !weightSets[setIdx].has_value())
        {
          break;
        }
        meshDef.mJoints.push_back(std::move(*jointSets[setIdx]));
        meshDef.mWeights.push_back(std::move(*weightSets[setIdx]));
      }

      if(!srcPrim.mTargets.empty())
      {
        meshDef.mBlendShapeVersion = BlendShapeVersion::VERSION_2_0;
        const uint32_t targetCount = std::min<uint32_t>(static_cast<uint32_t>(srcPrim.mTargets.size()), BlendShapes::MAX_BLEND_SHAPE_NUMBER);
        meshDef.mBlendShapes.reserve(targetCount);

        for(uint32_t t = 0u; t < targetCount; ++t)
        {
          const auto&                      srcTarget = srcPrim.mTargets[t];
          MeshDefinition::BlendShapeTarget dstTarget;

          if(srcTarget.mPositions != INVALID_INDEX && !ConvertMeshAccessor(document, srcTarget.mPositions, dstTarget.mDeltas))
          {
            return false;
          }
          if(srcTarget.mNormals != INVALID_INDEX && !ConvertMeshAccessor(document, srcTarget.mNormals, dstTarget.mNormals))
          {
            return false;
          }
          if(srcTarget.mTangents != INVALID_INDEX && !ConvertMeshAccessor(document, srcTarget.mTangents, dstTarget.mTangents))
          {
            return false;
          }

          if(t < srcMesh.mWeights.size())
          {
            dstTarget.mWeight = srcMesh.mWeights[t];
          }
          if(t < srcMesh.mExtras.mTargetNames.size() && !srcMesh.mExtras.mTargetNames[t].empty())
          {
            dstTarget.mName = std::string(srcMesh.mExtras.mTargetNames[t]);
          }

          meshDef.mBlendShapes.push_back(std::move(dstTarget));
        }
      }

      outMeshes.push_back(ResourceBundle::MeshEntry{std::move(meshDef), MeshDefinition::RawData{}, MeshGeometry{}});
    }
    meshRanges.push_back(MeshPrimitiveRange{firstEntry, static_cast<uint32_t>(srcMesh.mPrimitives.size())});
  }

  Index              defaultMaterialIdx = INVALID_INDEX;
  std::vector<bool>  visitedGltfNodes(document.mNodes.size(), false);
  std::vector<Index> gltfToRuntimeNode(document.mNodes.size(), INVALID_INDEX);

  if(!document.mScenes.empty())
  {
    const Index activeSceneIdx = (document.mScene != INVALID_INDEX) ? document.mScene : 0u;
    const auto& activeScene    = document.mScenes[activeSceneIdx];
    if(activeScene.mNodes.size() == 1u)
    {
      const Index rootRuntimeIdx = outResult.mScene.GetNodeCount();
      ConvertGltfNodeRecursive(document, meshRanges, activeScene.mNodes[0], INVALID_INDEX, visitedGltfNodes, gltfToRuntimeNode, defaultMaterialIdx, outResult);
      if(outResult.mScene.GetNodeCount() > rootRuntimeIdx)
      {
        outResult.mScene.AddRootNode(rootRuntimeIdx);
      }
    }
    else if(activeScene.mNodes.size() > 1u)
    {
      NodeDefinition sceneRoot;
      sceneRoot.mName            = "GLTF_SCENE_ROOT";
      const Index rootRuntimeIdx = outResult.mScene.AddNode(std::move(sceneRoot));
      outResult.mScene.AddRootNode(rootRuntimeIdx);
      for(Index rootGltfIdx : activeScene.mNodes)
      {
        ConvertGltfNodeRecursive(document, meshRanges, rootGltfIdx, rootRuntimeIdx, visitedGltfNodes, gltfToRuntimeNode, defaultMaterialIdx, outResult);
      }
    }
  }
  else if(!document.mNodes.empty())
  {
    std::vector<bool> isChild(document.mNodes.size(), false);
    for(const auto& n : document.mNodes)
    {
      for(Index c : n.mChildren)
      {
        isChild[c] = true;
      }
    }
    NodeDefinition sceneRoot;
    sceneRoot.mName            = "GLTF_SCENE_ROOT";
    const Index rootRuntimeIdx = outResult.mScene.AddNode(std::move(sceneRoot));
    outResult.mScene.AddRootNode(rootRuntimeIdx);
    for(Index i = 0u; i < static_cast<Index>(document.mNodes.size()); ++i)
    {
      if(!isChild[i])
      {
        ConvertGltfNodeRecursive(document, meshRanges, i, rootRuntimeIdx, visitedGltfNodes, gltfToRuntimeNode, defaultMaterialIdx, outResult);
      }
    }
  }

  // Ensure any skeleton joint hierarchies not listed directly under activeScene.mNodes are also converted.
  if(!document.mSkins.empty())
  {
    std::vector<Index> parentOf(document.mNodes.size(), INVALID_INDEX);
    for(Index i = 0u; i < static_cast<Index>(document.mNodes.size()); ++i)
    {
      for(Index c : document.mNodes[i].mChildren)
      {
        if(c < parentOf.size())
        {
          parentOf[c] = i;
        }
      }
    }

    auto ensureGltfSubtreeConverted = [&](Index targetGltfIdx)
    {
      if(targetGltfIdx >= document.mNodes.size() || visitedGltfNodes[targetGltfIdx])
      {
        return;
      }
      Index ancestor = targetGltfIdx;
      while(parentOf[ancestor] != INVALID_INDEX && !visitedGltfNodes[parentOf[ancestor]])
      {
        ancestor = parentOf[ancestor];
      }
      const Index parentRuntime = (parentOf[ancestor] != INVALID_INDEX)
                                    ? gltfToRuntimeNode[parentOf[ancestor]]
                                    : (!outResult.mScene.GetRoots().empty() ? outResult.mScene.GetRoots().front() : INVALID_INDEX);
      ConvertGltfNodeRecursive(document, meshRanges, ancestor, parentRuntime, visitedGltfNodes, gltfToRuntimeNode, defaultMaterialIdx, outResult);
      if(parentRuntime == INVALID_INDEX && gltfToRuntimeNode[ancestor] != INVALID_INDEX)
      {
        outResult.mScene.AddRootNode(gltfToRuntimeNode[ancestor]);
      }
    };

    for(const auto& skin : document.mSkins)
    {
      if(skin.mSkeleton != INVALID_INDEX)
      {
        ensureGltfSubtreeConverted(skin.mSkeleton);
      }
      for(Index jointIdx : skin.mJoints)
      {
        ensureGltfSubtreeConverted(jointIdx);
      }
    }
  }

  auto& outSkeletons = outResult.mResources.mSkeletons;
  outSkeletons.reserve(document.mSkins.size());
  for(const auto& skin : document.mSkins)
  {
    SkeletonDefinition skeleton;
    if(skin.mSkeleton != INVALID_INDEX && skin.mSkeleton < gltfToRuntimeNode.size())
    {
      skeleton.mRootNodeIdx = gltfToRuntimeNode[skin.mSkeleton];
    }

    std::vector<float> ibmFloats;
    if(skin.mInverseBindMatrices != INVALID_INDEX)
    {
      if(!ReadAccessorAsFloats(document, outBuffers, skin.mInverseBindMatrices, 16u, ibmFloats))
      {
        return false;
      }
    }

    if(skin.mJoints.size() > Skinning::MAX_JOINTS)
    {
      DALI_LOG_WARNING("glTF skin has %zu joints; clamping to MAX_JOINTS (%u)\n", skin.mJoints.size(), Skinning::MAX_JOINTS);
    }
    const uint32_t jointCount = std::min<uint32_t>(static_cast<uint32_t>(skin.mJoints.size()), Skinning::MAX_JOINTS);
    skeleton.mJoints.resize(jointCount);

    for(uint32_t j = 0u; j < jointCount; ++j)
    {
      const Index jointGltfIdx     = skin.mJoints[j];
      skeleton.mJoints[j].mNodeIdx = (jointGltfIdx < gltfToRuntimeNode.size()) ? gltfToRuntimeNode[jointGltfIdx] : INVALID_INDEX;
      if(!ibmFloats.empty() && (static_cast<size_t>(j) + 1u) * 16u <= ibmFloats.size())
      {
        skeleton.mJoints[j].mInverseBindMatrix = Dali::Matrix(&ibmFloats[static_cast<size_t>(j) * 16u]);
      }
      else
      {
        skeleton.mJoints[j].mInverseBindMatrix = Dali::Matrix::IDENTITY;
      }
    }

    outSkeletons.push_back(std::move(skeleton));
  }

  ConvertGltfAnimations(document, outBuffers, gltfToRuntimeNode, outResult);

  return true;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Gltf2Util
