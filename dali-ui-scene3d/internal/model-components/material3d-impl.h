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
#include <dali/public-api/common/intrusive-ptr.h>
#include <dali/public-api/math/matrix3.h>
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/math/vector4.h>
#include <dali/public-api/object/base-object.h>
#include <dali/public-api/rendering/renderer.h>
#include <dali/public-api/rendering/sampler.h>
#include <dali/public-api/rendering/texture-set.h>
#include <dali/public-api/rendering/texture.h>
#include <cstdint>
#include <utility>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/devel-api/model-components/material3d.h>
#include <dali-ui-scene3d/internal/graphics/shader-manager.h>
#include <dali-ui-scene3d/internal/model-components/material-modify-observer.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
class Material3D;
using Material3DPtr = Dali::IntrusivePtr<Material3D>;

/**
 * @brief Internal implementation class for Material3D.
 */
class Material3D : public Dali::BaseObject
{
public:
  /**
   * @brief Creates a new reference-counted Material3D implementation.
   *
   * @return An IntrusivePtr owning the newly created Material3D
   */
  static Material3DPtr New();

  /**
   * @brief Creates an unreferenced Material3D solely for immediate BaseHandle construction.
   *
   * @warning Pass the result directly to Material3D's handle constructor so it acquires
   *          the first reference (returned reference count is zero). Use New() for native owners.
   * @return Newly allocated Material3D with reference count zero
   */
  static DALI_INTERNAL Material3D* NewForBaseHandle();

  /**
   * @copydoc Scene3D::Material3D::SetBaseColorFactor()
   */
  void SetBaseColorFactor(const Vector4& factor);

  /**
   * @copydoc Scene3D::Material3D::GetBaseColorFactor()
   */
  Vector4 GetBaseColorFactor() const;

  /**
   * @copydoc Scene3D::Material3D::SetBaseColorTexture()
   */
  void SetBaseColorTexture(Dali::Texture texture);

  /**
   * @copydoc Scene3D::Material3D::GetBaseColorTexture()
   */
  Dali::Texture GetBaseColorTexture() const;

  /**
   * @copydoc Scene3D::Material3D::SetBaseColorSampler()
   */
  void SetBaseColorSampler(Dali::Sampler sampler);

  /**
   * @copydoc Scene3D::Material3D::GetBaseColorSampler()
   */
  Dali::Sampler GetBaseColorSampler() const;

  /**
   * @brief Sets the optional KHR_texture_transform UV matrix for the base color texture.
   *
   * @param[in] transform 3x3 UV transformation matrix
   * @param[in] hasTransform True if a non-identity UV transform should be applied
   */
  void SetBaseColorTextureTransform(const Matrix3& transform, bool hasTransform);

  /**
   * @brief Gets the UV transformation matrix for the base color texture.
   *
   * @return The 3x3 UV transformation matrix
   */
  const Matrix3& GetBaseColorTextureTransform() const;

  /**
   * @brief Queries whether a UV transformation matrix is active on the base color texture.
   *
   * @return True if a UV transform is active
   */
  bool HasBaseColorTextureTransform() const;

  /**
   * @copydoc Scene3D::Material3D::SetMetallicFactor()
   */
  void SetMetallicFactor(float factor);

  /**
   * @copydoc Scene3D::Material3D::GetMetallicFactor()
   */
  float GetMetallicFactor() const;

  /**
   * @copydoc Scene3D::Material3D::SetRoughnessFactor()
   */
  void SetRoughnessFactor(float factor);

  /**
   * @copydoc Scene3D::Material3D::GetRoughnessFactor()
   */
  float GetRoughnessFactor() const;

  /**
   * @copydoc Scene3D::Material3D::SetMetallicRoughnessTexture()
   */
  void SetMetallicRoughnessTexture(Dali::Texture texture);

  /**
   * @copydoc Scene3D::Material3D::GetMetallicRoughnessTexture()
   */
  Dali::Texture GetMetallicRoughnessTexture() const;

  /**
   * @copydoc Scene3D::Material3D::SetMetallicRoughnessSampler()
   */
  void SetMetallicRoughnessSampler(Dali::Sampler sampler);

  /**
   * @copydoc Scene3D::Material3D::GetMetallicRoughnessSampler()
   */
  Dali::Sampler GetMetallicRoughnessSampler() const;

  /**
   * @brief Sets the optional KHR_texture_transform UV matrix for the metallic-roughness texture.
   *
   * @param[in] transform 3x3 UV transformation matrix
   * @param[in] hasTransform True if a non-identity UV transform should be applied
   */
  void SetMetallicRoughnessTextureTransform(const Matrix3& transform, bool hasTransform);

  /**
   * @brief Gets the UV transformation matrix for the metallic-roughness texture.
   *
   * @return The 3x3 UV transformation matrix
   */
  const Matrix3& GetMetallicRoughnessTextureTransform() const;

  /**
   * @brief Queries whether a UV transformation matrix is active on the metallic-roughness texture.
   *
   * @return True if a UV transform is active
   */
  bool HasMetallicRoughnessTextureTransform() const;

  /**
   * @copydoc Scene3D::Material3D::SetNormalTexture()
   */
  void SetNormalTexture(Dali::Texture texture);

  /**
   * @copydoc Scene3D::Material3D::GetNormalTexture()
   */
  Dali::Texture GetNormalTexture() const;

  /**
   * @copydoc Scene3D::Material3D::SetNormalSampler()
   */
  void SetNormalSampler(Dali::Sampler sampler);

  /**
   * @copydoc Scene3D::Material3D::GetNormalSampler()
   */
  Dali::Sampler GetNormalSampler() const;

  /**
   * @copydoc Scene3D::Material3D::SetNormalScale()
   */
  void SetNormalScale(float scale);

  /**
   * @copydoc Scene3D::Material3D::GetNormalScale()
   */
  float GetNormalScale() const;

  /**
   * @brief Sets the optional KHR_texture_transform UV matrix for the normal texture.
   *
   * @param[in] transform 3x3 UV transformation matrix
   * @param[in] hasTransform True if a non-identity UV transform should be applied
   */
  void SetNormalTextureTransform(const Matrix3& transform, bool hasTransform);

  /**
   * @brief Gets the UV transformation matrix for the normal texture.
   *
   * @return The 3x3 UV transformation matrix
   */
  const Matrix3& GetNormalTextureTransform() const;

  /**
   * @brief Queries whether a UV transformation matrix is active on the normal texture.
   *
   * @return True if a UV transform is active
   */
  bool HasNormalTextureTransform() const;

  /**
   * @copydoc Scene3D::Material3D::SetOcclusionTexture()
   */
  void SetOcclusionTexture(Dali::Texture texture);

  /**
   * @copydoc Scene3D::Material3D::GetOcclusionTexture()
   */
  Dali::Texture GetOcclusionTexture() const;

  /**
   * @copydoc Scene3D::Material3D::SetOcclusionSampler()
   */
  void SetOcclusionSampler(Dali::Sampler sampler);

  /**
   * @copydoc Scene3D::Material3D::GetOcclusionSampler()
   */
  Dali::Sampler GetOcclusionSampler() const;

  /**
   * @copydoc Scene3D::Material3D::SetOcclusionStrength()
   */
  void SetOcclusionStrength(float strength);

  /**
   * @copydoc Scene3D::Material3D::GetOcclusionStrength()
   */
  float GetOcclusionStrength() const;

  /**
   * @brief Sets the optional KHR_texture_transform UV matrix for the occlusion texture.
   *
   * @param[in] transform 3x3 UV transformation matrix
   * @param[in] hasTransform True if a non-identity UV transform should be applied
   */
  void SetOcclusionTextureTransform(const Matrix3& transform, bool hasTransform);

  /**
   * @brief Gets the UV transformation matrix for the occlusion texture.
   *
   * @return The 3x3 UV transformation matrix
   */
  const Matrix3& GetOcclusionTextureTransform() const;

  /**
   * @brief Queries whether a UV transformation matrix is active on the occlusion texture.
   *
   * @return True if a UV transform is active
   */
  bool HasOcclusionTextureTransform() const;

  /**
   * @copydoc Scene3D::Material3D::SetEmissiveFactor()
   */
  void SetEmissiveFactor(const Dali::Vector3& factor);

  /**
   * @copydoc Scene3D::Material3D::GetEmissiveFactor()
   */
  Dali::Vector3 GetEmissiveFactor() const;

  /**
   * @copydoc Scene3D::Material3D::SetEmissiveTexture()
   */
  void SetEmissiveTexture(Dali::Texture texture);

  /**
   * @copydoc Scene3D::Material3D::GetEmissiveTexture()
   */
  Dali::Texture GetEmissiveTexture() const;

  /**
   * @copydoc Scene3D::Material3D::SetEmissiveSampler()
   */
  void SetEmissiveSampler(Dali::Sampler sampler);

  /**
   * @copydoc Scene3D::Material3D::GetEmissiveSampler()
   */
  Dali::Sampler GetEmissiveSampler() const;

  /**
   * @brief Sets the optional KHR_texture_transform UV matrix for the emissive texture.
   *
   * @param[in] transform 3x3 UV transformation matrix
   * @param[in] hasTransform True if a non-identity UV transform should be applied
   */
  void SetEmissiveTextureTransform(const Matrix3& transform, bool hasTransform);

  /**
   * @brief Gets the UV transformation matrix for the emissive texture.
   *
   * @return The 3x3 UV transformation matrix
   */
  const Matrix3& GetEmissiveTextureTransform() const;

  /**
   * @brief Queries whether a UV transformation matrix is active on the emissive texture.
   *
   * @return True if a UV transform is active
   */
  bool HasEmissiveTextureTransform() const;

  /**
   * @copydoc Scene3D::Material3D::SetDoubleSidedEnabled()
   */
  void SetDoubleSidedEnabled(bool enabled);

  /**
   * @copydoc Scene3D::Material3D::IsDoubleSidedEnabled()
   */
  bool IsDoubleSidedEnabled() const;

  /**
   * @copydoc Scene3D::Material3D::SetAlphaMode()
   */
  void SetAlphaMode(Scene3D::Material3D::AlphaMode mode);

  /**
   * @copydoc Scene3D::Material3D::GetAlphaMode()
   */
  Scene3D::Material3D::AlphaMode GetAlphaMode() const;

  /**
   * @copydoc Scene3D::Material3D::SetAlphaCutoff()
   */
  void SetAlphaCutoff(float cutoff);

  /**
   * @copydoc Scene3D::Material3D::GetAlphaCutoff()
   */
  float GetAlphaCutoff() const;

  /**
   * @brief Computes the ShaderKey corresponding to this material's current state.
   *
   * @return The ShaderKey for ShaderManager::ProduceShader()
   */
  ShaderKey GetShaderKey() const;

  /**
   * @brief Populates @p textureSet with this material's active 2D textures and samplers in canonical PBR order.
   *
   * When @p hasTexCoord is false, zero material 2D textures are bound and @p startSlot is returned so subsequent
   * IBL textures start at @p startSlot. Otherwise active textures are bound starting at @p startSlot in order:
   * BaseColor, MetallicRoughness, Normal, Occlusion, Emissive.
   *
   * @param[in,out] textureSet Destination Dali::TextureSet
   * @param[in] hasTexCoord Whether the target geometry provides texture coordinates
   * @param[in] startSlot Starting texture slot index (0 when no vertex textures precede material textures)
   * @return Next free texture slot index (base slot index for subsequent IBL textures)
   */
  uint32_t PopulateTextureSet(Dali::TextureSet& textureSet, bool hasTexCoord = true, uint32_t startSlot = 0u) const;

  /**
   * @brief Creates a Dali::TextureSet configured with this material's textures and samplers.
   *
   * @return A newly created Dali::TextureSet
   */
  Dali::TextureSet CreateTextureSet() const;

  /**
   * @brief Registers or updates material uniform properties on @p renderer.
   *
   * @param[in] renderer The target Dali::Renderer
   */
  void ApplyRendererUniforms(Dali::Renderer& renderer) const;

  /**
   * @brief Applies depth, blend, and face-culling state properties on @p renderer.
   *
   * @param[in] renderer The target Dali::Renderer
   */
  void ApplyRendererState(Dali::Renderer& renderer) const;

  /**
   * @brief Registers an observer to be notified when this material changes.
   *
   * @param[in] observer Observer pointer to add
   */
  void AddObserver(MaterialModifyObserver* observer);

  /**
   * @brief Unregisters a previously registered observer.
   *
   * @param[in] observer Observer pointer to remove
   */
  void RemoveObserver(MaterialModifyObserver* observer);

protected:
  /**
   * @brief Constructs a new Material3D with glTF 2.0 default values.
   */
  Material3D() = default;

  /**
   * @brief Destructor. A reference-counted object may only be deleted via Unreference().
   */
  ~Material3D() override = default;

private:
  Material3D(const Material3D&)            = delete;
  Material3D& operator=(const Material3D&) = delete;

  /**
   * @brief Notifies registered observers of the given @p flags.
   *
   * @param[in] flags Modified material flags
   */
  void NotifyObservers(MaterialModifyFlag flags);

private:
  using ObserverList = std::vector<std::pair<MaterialModifyObserver*, bool>>;

  Vector4                        mBaseColorFactor{Vector4::ONE};
  Dali::Texture                  mBaseColorTexture{};
  Dali::Sampler                  mBaseColorSampler{};
  Matrix3                        mBaseColorTexCoordTransform{Matrix3::IDENTITY};
  float                          mMetallicFactor{1.0f};
  float                          mRoughnessFactor{1.0f};
  Dali::Texture                  mMetallicRoughnessTexture{};
  Dali::Sampler                  mMetallicRoughnessSampler{};
  Matrix3                        mMetallicRoughnessTexCoordTransform{Matrix3::IDENTITY};
  Dali::Texture                  mNormalTexture{};
  Dali::Sampler                  mNormalSampler{};
  Matrix3                        mNormalTexCoordTransform{Matrix3::IDENTITY};
  float                          mNormalScale{1.0f};
  Dali::Texture                  mOcclusionTexture{};
  Dali::Sampler                  mOcclusionSampler{};
  Matrix3                        mOcclusionTexCoordTransform{Matrix3::IDENTITY};
  float                          mOcclusionStrength{1.0f};
  Dali::Vector3                  mEmissiveFactor{Dali::Vector3::ZERO};
  Dali::Texture                  mEmissiveTexture{};
  Dali::Sampler                  mEmissiveSampler{};
  Matrix3                        mEmissiveTexCoordTransform{Matrix3::IDENTITY};
  float                          mAlphaCutoff{0.5f};
  Scene3D::Material3D::AlphaMode mAlphaMode{Scene3D::Material3D::AlphaMode::OPAQUE};
  bool                           mDoubleSidedEnabled{false};
  bool                           mHasBaseColorTextureTransform{false};
  bool                           mHasMetallicRoughnessTextureTransform{false};
  bool                           mHasNormalTextureTransform{false};
  bool                           mHasOcclusionTextureTransform{false};
  bool                           mHasEmissiveTextureTransform{false};
  bool                           mObserverNotifying{false};
  ObserverList                   mObservers{};
};

/**
 * @brief Retrieves the internal Material3D implementation from a handle.
 *
 * @param[in] material Handle to a Material3D
 * @return Reference to the internal Material3D implementation
 */
inline Material3D& GetImpl(Scene3D::Material3D& material)
{
  DALI_ASSERT_ALWAYS(material && "Material3D handle is empty");
  return static_cast<Material3D&>(material.GetBaseObject());
}

/**
 * @brief Retrieves the const internal Material3D implementation from a handle.
 *
 * @param[in] material Const handle to a Material3D
 * @return Const reference to the internal Material3D implementation
 */
inline const Material3D& GetImpl(const Scene3D::Material3D& material)
{
  DALI_ASSERT_ALWAYS(material && "Material3D handle is empty");
  return static_cast<const Material3D&>(material.GetBaseObject());
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
