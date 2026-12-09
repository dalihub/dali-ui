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
#include <dali/public-api/math/vector4.h>
#include <dali/public-api/object/base-handle.h>
#include <dali/public-api/rendering/sampler.h>
#include <dali/public-api/rendering/texture.h>
#include <cstdint>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/public-api/dali-ui-scene3d-common.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
namespace Internal
{
class Material3D;
}

/**
 * @brief Material3D encapsulates surface appearance properties for a ModelPrimitive3D.
 *
 * Supports BaseColor factor, BaseColor texture and sampler, double-sided culling
 * configuration, and glTF 2.0 alpha rendering modes (OPAQUE, MASK, BLEND).
 */
class DALI_UI_SCENE3D_API Material3D : public Dali::BaseHandle
{
public:
  /**
   * @brief Enumeration for glTF 2.0 alpha rendering modes.
   */
  enum class AlphaMode : uint32_t
  {
    OPAQUE = 0u, ///< Alpha value is ignored and rendered output is fully opaque
    MASK,        ///< Fragments with alpha below AlphaCutoff are discarded
    BLEND        ///< Alpha value is used for standard alpha blending
  };

public: // Creation & Destruction
  /**
   * @brief Creates an initialized Material3D with default glTF 2.0 material properties.
   *
   * @return A handle to a newly allocated Material3D
   */
  static Material3D New();

  /**
   * @brief Creates an uninitialized Material3D handle.
   *
   * Calling member functions with an uninitialized handle is not allowed.
   */
  Material3D();

  /**
   * @brief Non-virtual destructor.
   *
   * Material3D is a handle type and must not contain data or virtual methods.
   */
  ~Material3D();

  /**
   * @brief Copy constructor.
   *
   * @param[in] other Handle to copy
   */
  Material3D(const Material3D& other);

  /**
   * @brief Move constructor.
   *
   * @param[in] rhs Handle to move
   */
  Material3D(Material3D&& rhs) noexcept;

public: // Operators
  /**
   * @brief Copy assignment operator.
   *
   * @param[in] other Object to assign this to
   * @return Reference to this
   */
  Material3D& operator=(const Material3D& other);

  /**
   * @brief Move assignment operator.
   *
   * @param[in] rhs Object to assign this to
   * @return Reference to this
   */
  Material3D& operator=(Material3D&& rhs) noexcept;

public: // Static Methods
  /**
   * @brief Downcasts a handle to a Material3D handle.
   *
   * @param[in] handle Handle to an object
   * @return A handle to a Material3D or an uninitialized handle
   */
  static Material3D DownCast(BaseHandle handle);

public: // Properties
  /**
   * @brief Sets the linear RGBA base color factor multiplied with the base color texture.
   *
   * @param[in] factor The RGBA base color factor (default is Vector4::ONE)
   */
  void SetBaseColorFactor(const Vector4& factor);

  /**
   * @brief Gets the RGBA base color factor.
   *
   * @return The current RGBA base color factor
   */
  Vector4 GetBaseColorFactor() const;

  /**
   * @brief Sets the 2D base color texture.
   *
   * @param[in] texture The base color texture handle, or an uninitialized handle to clear
   */
  void SetBaseColorTexture(Dali::Texture texture);

  /**
   * @brief Gets the 2D base color texture.
   *
   * @return The current base color texture handle, or an uninitialized handle if unset
   */
  Dali::Texture GetBaseColorTexture() const;

  /**
   * @brief Sets the sampler used when sampling the base color texture.
   *
   * @param[in] sampler The sampler handle, or an uninitialized handle to use default sampling
   */
  void SetBaseColorSampler(Dali::Sampler sampler);

  /**
   * @brief Gets the sampler used for the base color texture.
   *
   * @return The current base color sampler handle, or an uninitialized handle if unset
   */
  Dali::Sampler GetBaseColorSampler() const;

  /**
   * @brief Sets the metallic factor multiplied with the metallic-roughness texture's blue channel.
   *
   * @param[in] factor The metallic factor (default is 1.0f)
   */
  void SetMetallicFactor(float factor);

  /**
   * @brief Gets the metallic factor.
   *
   * @return The current metallic factor
   */
  float GetMetallicFactor() const;

  /**
   * @brief Sets the roughness factor multiplied with the metallic-roughness texture's green channel.
   *
   * @param[in] factor The roughness factor (default is 1.0f)
   */
  void SetRoughnessFactor(float factor);

  /**
   * @brief Gets the roughness factor.
   *
   * @return The current roughness factor
   */
  float GetRoughnessFactor() const;

  /**
   * @brief Sets the 2D metallic-roughness texture (G = roughness, B = metallic).
   *
   * @param[in] texture The metallic-roughness texture handle, or an uninitialized handle to clear
   */
  void SetMetallicRoughnessTexture(Dali::Texture texture);

  /**
   * @brief Gets the 2D metallic-roughness texture.
   *
   * @return The current metallic-roughness texture handle, or an uninitialized handle if unset
   */
  Dali::Texture GetMetallicRoughnessTexture() const;

  /**
   * @brief Sets the sampler used when sampling the metallic-roughness texture.
   *
   * @param[in] sampler The sampler handle, or an uninitialized handle to use default sampling
   */
  void SetMetallicRoughnessSampler(Dali::Sampler sampler);

  /**
   * @brief Gets the sampler used for the metallic-roughness texture.
   *
   * @return The current metallic-roughness sampler handle, or an uninitialized handle if unset
   */
  Dali::Sampler GetMetallicRoughnessSampler() const;

  /**
   * @brief Sets the 2D tangent-space normal map texture.
   *
   * @param[in] texture The normal texture handle, or an uninitialized handle to clear
   */
  void SetNormalTexture(Dali::Texture texture);

  /**
   * @brief Gets the 2D tangent-space normal map texture.
   *
   * @return The current normal texture handle, or an uninitialized handle if unset
   */
  Dali::Texture GetNormalTexture() const;

  /**
   * @brief Sets the sampler used when sampling the normal texture.
   *
   * @param[in] sampler The sampler handle, or an uninitialized handle to use default sampling
   */
  void SetNormalSampler(Dali::Sampler sampler);

  /**
   * @brief Gets the sampler used for the normal texture.
   *
   * @return The current normal sampler handle, or an uninitialized handle if unset
   */
  Dali::Sampler GetNormalSampler() const;

  /**
   * @brief Sets the scalar multiplier applied to the XY components of the sampled normal.
   *
   * @param[in] scale The normal scale factor (default is 1.0f)
   */
  void SetNormalScale(float scale);

  /**
   * @brief Gets the normal scale factor.
   *
   * @return The current normal scale factor
   */
  float GetNormalScale() const;

  /**
   * @brief Sets the 2D ambient occlusion texture (R channel).
   *
   * @param[in] texture The occlusion texture handle, or an uninitialized handle to clear
   */
  void SetOcclusionTexture(Dali::Texture texture);

  /**
   * @brief Gets the 2D ambient occlusion texture.
   *
   * @return The current occlusion texture handle, or an uninitialized handle if unset
   */
  Dali::Texture GetOcclusionTexture() const;

  /**
   * @brief Sets the sampler used when sampling the occlusion texture.
   *
   * @param[in] sampler The sampler handle, or an uninitialized handle to use default sampling
   */
  void SetOcclusionSampler(Dali::Sampler sampler);

  /**
   * @brief Gets the sampler used for the occlusion texture.
   *
   * @return The current occlusion sampler handle, or an uninitialized handle if unset
   */
  Dali::Sampler GetOcclusionSampler() const;

  /**
   * @brief Sets the ambient occlusion strength factor in [0, 1].
   *
   * @param[in] strength The occlusion strength factor (default is 1.0f)
   */
  void SetOcclusionStrength(float strength);

  /**
   * @brief Gets the ambient occlusion strength factor.
   *
   * @return The current occlusion strength factor
   */
  float GetOcclusionStrength() const;

  /**
   * @brief Sets the linear RGB emissive factor.
   *
   * @param[in] factor The RGB emissive factor (default is Dali::Vector3::ZERO)
   */
  void SetEmissiveFactor(const Dali::Vector3& factor);

  /**
   * @brief Gets the linear RGB emissive factor.
   *
   * @return The current RGB emissive factor
   */
  Dali::Vector3 GetEmissiveFactor() const;

  /**
   * @brief Sets the 2D emissive texture.
   *
   * @param[in] texture The emissive texture handle, or an uninitialized handle to clear
   */
  void SetEmissiveTexture(Dali::Texture texture);

  /**
   * @brief Gets the 2D emissive texture.
   *
   * @return The current emissive texture handle, or an uninitialized handle if unset
   */
  Dali::Texture GetEmissiveTexture() const;

  /**
   * @brief Sets the sampler used when sampling the emissive texture.
   *
   * @param[in] sampler The sampler handle, or an uninitialized handle to use default sampling
   */
  void SetEmissiveSampler(Dali::Sampler sampler);

  /**
   * @brief Gets the sampler used for the emissive texture.
   *
   * @return The current emissive sampler handle, or an uninitialized handle if unset
   */
  Dali::Sampler GetEmissiveSampler() const;

  /**
   * @brief Sets whether back-face culling is disabled so both sides of triangles are rendered.
   *
   * @param[in] enabled True to render both sides, false to cull back faces
   */
  void SetDoubleSidedEnabled(bool enabled);

  /**
   * @brief Queries whether double-sided rendering is enabled.
   *
   * @return True if double-sided rendering is enabled, false otherwise
   */
  bool IsDoubleSidedEnabled() const;

  /**
   * @brief Sets the alpha rendering mode.
   *
   * @param[in] mode The alpha mode (OPAQUE, MASK, or BLEND)
   */
  void SetAlphaMode(AlphaMode mode);

  /**
   * @brief Gets the alpha rendering mode.
   *
   * @return The current alpha mode
   */
  AlphaMode GetAlphaMode() const;

  /**
   * @brief Sets the alpha cutoff threshold used when AlphaMode is MASK.
   *
   * @param[in] cutoff The cutoff threshold (default is 0.5f)
   */
  void SetAlphaCutoff(float cutoff);

  /**
   * @brief Gets the alpha cutoff threshold.
   *
   * @return The current alpha cutoff value
   */
  float GetAlphaCutoff() const;

public: // Not intended for application developers
  /// @cond internal
  /**
   * @brief Creates a handle from an internal Material3D implementation pointer.
   *
   * @param[in] internal Pointer to the internal Material3D implementation
   */
  explicit DALI_INTERNAL Material3D(Internal::Material3D* internal);
  /// @endcond
};
} // namespace DALI_NAMESPACE::Ui::Scene3D
