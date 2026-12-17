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
#include <dali-ui-scene3d/internal/loader/gltf2-asset.h>

// EXTERNAL INCLUDES
#include <dali/public-api/math/math-utils.h>
#include <cmath>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Gltf2
{
uint32_t GetComponentByteSize(ComponentType type) noexcept
{
  switch(type)
  {
    case ComponentType::BYTE:
    case ComponentType::UNSIGNED_BYTE:
      return 1u;
    case ComponentType::SHORT:
    case ComponentType::UNSIGNED_SHORT:
      return 2u;
    case ComponentType::UNSIGNED_INT:
    case ComponentType::FLOAT:
      return 4u;
    case ComponentType::INVALID:
      return 0u;
  }
  return 0u;
}

uint32_t GetAccessorElementCount(AccessorType type) noexcept
{
  switch(type)
  {
    case AccessorType::SCALAR:
      return 1u;
    case AccessorType::VEC2:
      return 2u;
    case AccessorType::VEC3:
      return 3u;
    case AccessorType::VEC4:
    case AccessorType::MAT2:
      return 4u;
    case AccessorType::MAT3:
      return 9u;
    case AccessorType::MAT4:
      return 16u;
    case AccessorType::INVALID:
      return 0u;
  }
  return 0u;
}

AccessorType AccessorTypeFromString(std::string_view value) noexcept
{
  if(value == "SCALAR")
  {
    return AccessorType::SCALAR;
  }
  if(value == "VEC2")
  {
    return AccessorType::VEC2;
  }
  if(value == "VEC3")
  {
    return AccessorType::VEC3;
  }
  if(value == "VEC4")
  {
    return AccessorType::VEC4;
  }
  if(value == "MAT2")
  {
    return AccessorType::MAT2;
  }
  if(value == "MAT3")
  {
    return AccessorType::MAT3;
  }
  if(value == "MAT4")
  {
    return AccessorType::MAT4;
  }
  return AccessorType::INVALID;
}

bool AlphaModeFromString(std::string_view value, MaterialAlphaMode& outMode) noexcept
{
  if(value == "OPAQUE")
  {
    outMode = MaterialAlphaMode::OPAQUE;
    return true;
  }
  if(value == "MASK")
  {
    outMode = MaterialAlphaMode::MASK;
    return true;
  }
  if(value == "BLEND")
  {
    outMode = MaterialAlphaMode::BLEND;
    return true;
  }
  return false;
}

namespace
{
bool ParseTrailingUint(std::string_view suffix, uint32_t& outValue) noexcept
{
  if(suffix.empty() || (suffix.size() > 1u && suffix[0] == '0'))
  {
    return false;
  }
  uint64_t accum = 0u;
  for(char ch : suffix)
  {
    if(ch < '0' || ch > '9')
    {
      return false;
    }
    accum = accum * 10u + static_cast<uint64_t>(ch - '0');
    if(accum > 0xFFFFFFFFull)
    {
      return false;
    }
  }
  outValue = static_cast<uint32_t>(accum);
  return true;
}
} // namespace

void ParseAttributeKey(std::string_view key, AttributeSemantic& outSemantic, uint32_t& outSetIndex) noexcept
{
  outSetIndex = 0u;
  if(key == "POSITION")
  {
    outSemantic = AttributeSemantic::POSITION;
    return;
  }
  if(key == "NORMAL")
  {
    outSemantic = AttributeSemantic::NORMAL;
    return;
  }
  if(key == "TANGENT")
  {
    outSemantic = AttributeSemantic::TANGENT;
    return;
  }
  if(key == "TEXCOORD_0")
  {
    outSemantic = AttributeSemantic::TEXCOORD_0;
    return;
  }
  if(key.size() > 7u && key.substr(0u, 7u) == "JOINTS_" && ParseTrailingUint(key.substr(7u), outSetIndex))
  {
    outSemantic = AttributeSemantic::JOINTS;
    return;
  }
  if(key.size() > 8u && key.substr(0u, 8u) == "WEIGHTS_" && ParseTrailingUint(key.substr(8u), outSetIndex))
  {
    outSemantic = AttributeSemantic::WEIGHTS;
    return;
  }
  outSemantic = AttributeSemantic::IGNORED;
}

AttributeSemantic AttributeFromString(std::string_view key) noexcept
{
  AttributeSemantic semantic = AttributeSemantic::IGNORED;
  uint32_t          setIndex = 0u;
  ParseAttributeKey(key, semantic, setIndex);
  return semantic;
}

Dali::Matrix3 TextureTransform::GetTransform() const
{
  const float   cosAngle = std::cos(-mRotation);
  const float   sinAngle = std::sin(-mRotation);
  Dali::Matrix3 translation(1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, mUvOffset.x, mUvOffset.y, 1.0f);
  Dali::Matrix3 rotation(cosAngle, sinAngle, 0.0f, -sinAngle, cosAngle, 0.0f, 0.0f, 0.0f, 1.0f);
  Dali::Matrix3 scale(mUvScale.x, 0.0f, 0.0f, 0.0f, mUvScale.y, 0.0f, 0.0f, 0.0f, 1.0f);
  return translation * rotation * scale;
}

void Node::SetMatrix(const Dali::Matrix& matrix)
{
  mTranslation = matrix.GetTranslation3();

  Dali::Vector3 col0 = matrix.GetXAxis();
  Dali::Vector3 col1 = matrix.GetYAxis();
  Dali::Vector3 col2 = matrix.GetZAxis();

  const float absSx = col0.Length();
  float       sx    = absSx;
  const float sy    = col1.Length();
  const float sz    = col2.Length();

  if(col0.Cross(col1).Dot(col2) < 0.0f)
  {
    sx   = -absSx;
    col0 = -col0;
  }

  mScale = Dali::Vector3(sx, sy, sz);

  if(!Dali::EqualsZero(absSx) && !Dali::EqualsZero(sy) && !Dali::EqualsZero(sz))
  {
    const Dali::Vector3 unitX = col0 / absSx;
    const Dali::Vector3 unitY = col1 / sy;
    const Dali::Vector3 unitZ = col2 / sz;
    mRotation                 = Dali::Quaternion(unitX, unitY, unitZ);
    mRotation.Normalize();
  }
  else
  {
    mRotation = Dali::Quaternion::IDENTITY;
  }
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Gltf2
