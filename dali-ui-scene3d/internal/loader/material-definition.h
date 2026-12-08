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
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/images/pixel-buffer.h>
#include <dali/public-api/math/matrix3.h>
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/math/vector4.h>
#include <dali/public-api/rendering/sampler.h>
#include <dali/public-api/rendering/sampling.h>
#include <dali/public-api/rendering/texture.h>
#include <cstdint>
#include <string>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/utils.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Alpha rendering mode parsed from a glTF 2.0 material.
 */
enum class MaterialAlphaMode : uint32_t
{
  OPAQUE = 0u, ///< Fully opaque surface; alpha channel ignored
  MASK,        ///< Alpha testing against mAlphaCutoff
  BLEND        ///< Alpha blending enabled
};

/**
 * @brief Compact bitfield encoding for glTF 2.0 texture sampler filter and wrap modes.
 */
struct SamplerFlags
{
  using Type = uint8_t;

  /**
   * @brief Bit layout constants for encoded sampler flags.
   */
  enum Values : Type
  {
    FILTER_NEAREST        = 0u,
    FILTER_LINEAR         = static_cast<Type>(NthBit(0)),
    FILTER_MIPMAP_NEAREST = static_cast<Type>(NthBit(1)),
    FILTER_MIPMAP_LINEAR  = static_cast<Type>(NthBit(2)),

    WRAP_REPEAT = 0u,
    WRAP_CLAMP  = static_cast<Type>(NthBit(0)),
    WRAP_MIRROR = static_cast<Type>(NthBit(1)),

    FILTER_MIN_BITS = 3u,
    FILTER_MIN_MASK = static_cast<Type>(NthBit(FILTER_MIN_BITS) - 1u),

    FILTER_MAG_BITS  = 1u,
    FILTER_MAG_SHIFT = FILTER_MIN_BITS,
    FILTER_MAG_MASK  = static_cast<Type>(NthBit(FILTER_MAG_BITS) - 1u),

    WRAP_S_BITS  = 2u,
    WRAP_S_SHIFT = FILTER_MAG_SHIFT + FILTER_MAG_BITS,
    WRAP_S_MASK  = static_cast<Type>(NthBit(WRAP_S_BITS) - 1u),

    WRAP_T_BITS  = 2u,
    WRAP_T_SHIFT = WRAP_S_SHIFT + WRAP_S_BITS,
    WRAP_T_MASK  = static_cast<Type>(NthBit(WRAP_T_BITS) - 1u),

    MIPMAP_MASK = FILTER_MIPMAP_LINEAR | FILTER_MIPMAP_NEAREST,

    DEFAULT = static_cast<Type>(FILTER_LINEAR | (FILTER_LINEAR << FILTER_MAG_SHIFT) | (WRAP_REPEAT << WRAP_S_SHIFT) | (WRAP_REPEAT << WRAP_T_SHIFT))
  };

  /**
   * @brief Encodes DALi filter and wrap modes into a compact SamplerFlags::Type value.
   *
   * @param[in] minFilter Minification filter mode
   * @param[in] magFilter Magnification filter mode
   * @param[in] wrapS Horizontal (S/U) wrap mode
   * @param[in] wrapT Vertical (T/V) wrap mode
   * @return Encoded sampler bitfield
   */
  static Type Encode(Dali::FilterMode::Type minFilter,
                     Dali::FilterMode::Type magFilter,
                     Dali::WrapMode::Type   wrapS,
                     Dali::WrapMode::Type   wrapT) noexcept;

  /**
   * @brief Decodes the minification FilterMode from @p flags.
   *
   * @param[in] flags Encoded sampler flags
   * @return Corresponding Dali::FilterMode::Type
   */
  static Dali::FilterMode::Type GetMinFilter(Type flags) noexcept;

  /**
   * @brief Decodes the magnification FilterMode from @p flags.
   *
   * @param[in] flags Encoded sampler flags
   * @return Corresponding Dali::FilterMode::Type
   */
  static Dali::FilterMode::Type GetMagFilter(Type flags) noexcept;

  /**
   * @brief Decodes the horizontal (S/U) WrapMode from @p flags.
   *
   * @param[in] flags Encoded sampler flags
   * @return Corresponding Dali::WrapMode::Type
   */
  static Dali::WrapMode::Type GetWrapS(Type flags) noexcept;

  /**
   * @brief Decodes the vertical (T/V) WrapMode from @p flags.
   *
   * @param[in] flags Encoded sampler flags
   * @return Corresponding Dali::WrapMode::Type
   */
  static Dali::WrapMode::Type GetWrapT(Type flags) noexcept;

  /**
   * @brief Checks whether @p flags requests mipmap minification filtering.
   *
   * @param[in] flags Encoded sampler flags
   * @return True if mipmaps are required
   */
  static bool UsesMipmaps(Type flags) noexcept;

  /**
   * @brief Creates a configured Dali::Sampler on the main thread from @p flags.
   *
   * @param[in] flags Encoded sampler flags
   * @return Newly created Dali::Sampler handle
   */
  static Dali::Sampler MakeSampler(Type flags);
};

/**
 * @brief Describes a 2D texture image source, sampler settings, and UV transform.
 */
struct TextureDefinition
{
  std::string           mImageUri;
  SamplerFlags::Type    mSamplerFlags{SamplerFlags::DEFAULT};
  Dali::Matrix3         mTransform{Dali::Matrix3::IDENTITY};
  bool                  mHasTransform{false};
  Dali::Vector<uint8_t> mTextureBuffer;
};

/**
 * @brief Holds decoded CPU PixelBuffers and main-thread GPU Texture/Sampler handles for a material.
 */
struct MaterialResource
{
  Dali::PixelBuffer mBaseColorPixelBuffer;
  Dali::Texture     mBaseColorTexture;
  Dali::Sampler     mBaseColorSampler;

  Dali::PixelBuffer mMetallicRoughnessPixelBuffer;
  Dali::Texture     mMetallicRoughnessTexture;
  Dali::Sampler     mMetallicRoughnessSampler;

  Dali::PixelBuffer mNormalPixelBuffer;
  Dali::Texture     mNormalTexture;
  Dali::Sampler     mNormalSampler;

  Dali::PixelBuffer mOcclusionPixelBuffer;
  Dali::Texture     mOcclusionTexture;
  Dali::Sampler     mOcclusionSampler;

  Dali::PixelBuffer mEmissivePixelBuffer;
  Dali::Texture     mEmissiveTexture;
  Dali::Sampler     mEmissiveSampler;
};

/**
 * @brief Describes a glTF 2.0 material's PBR metallic-roughness, normal, occlusion, emissive, and alpha properties.
 */
struct MaterialDefinition
{
  Dali::Vector4     mBaseColorFactor{Dali::Vector4::ONE};
  float             mMetallicFactor{1.0f};
  float             mRoughnessFactor{1.0f};
  float             mNormalScale{1.0f};
  float             mOcclusionStrength{1.0f};
  Dali::Vector3     mEmissiveFactor{Dali::Vector3::ZERO};
  float             mAlphaCutoff{0.5f};
  MaterialAlphaMode mAlphaMode{MaterialAlphaMode::OPAQUE};
  bool              mDoubleSided{false};

  bool              mHasBaseColorTexture{false};
  TextureDefinition mBaseColorTexture;

  bool              mHasMetallicRoughnessTexture{false};
  TextureDefinition mMetallicRoughnessTexture;

  bool              mHasNormalTexture{false};
  TextureDefinition mNormalTexture;

  bool              mHasOcclusionTexture{false};
  TextureDefinition mOcclusionTexture;

  bool              mHasEmissiveTexture{false};
  TextureDefinition mEmissiveTexture;

  /**
   * @brief Decodes the material's texture images into @p outResource PixelBuffers on a worker thread.
   *
   * @param[in] resourceDirectoryUrl Directory path for resolving external image URIs
   * @param[out] outResource Destination MaterialResource receiving decoded PixelBuffers
   * @return True on success, false if image decoding failed
   */
  bool LoadRaw(const std::string& resourceDirectoryUrl, MaterialResource& outResource) const;

  /**
   * @brief Uploads decoded PixelBuffers to Dali::Texture handles and creates Dali::Sampler handles on the main thread.
   *
   * @param[in,out] inOutResource MaterialResource whose PixelBuffers are converted and uploaded to GPU handles
   */
  void LoadGpu(MaterialResource& inOutResource) const;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
