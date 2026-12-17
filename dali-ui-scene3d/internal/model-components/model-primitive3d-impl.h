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
#include <dali/public-api/object/base-object.h>
#include <dali/public-api/rendering/geometry.h>
#include <dali/public-api/rendering/renderer.h>
#include <dali/public-api/rendering/shader.h>
#include <dali/public-api/rendering/texture-set.h>
#include <dali/public-api/rendering/texture.h>
#include <cstdint>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/devel-api/model-components/material3d.h>
#include <dali-ui-scene3d/devel-api/model-components/model-primitive3d.h>
#include <dali-ui-scene3d/internal/graphics/shader-manager.h>
#include <dali-ui-scene3d/internal/model-components/material-modify-observer.h>
#include <dali-ui-scene3d/internal/model-components/model-primitive-modify-observer.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
class ModelPrimitive3D;
using ModelPrimitive3DPtr = Dali::IntrusivePtr<ModelPrimitive3D>;

/**
 * @brief Internal implementation class for ModelPrimitive3D.
 */
class ModelPrimitive3D : public Dali::BaseObject, public MaterialModifyObserver
{
public:
  /**
   * @brief Creates a new reference-counted ModelPrimitive3D implementation.
   *
   * @return An IntrusivePtr owning the newly created ModelPrimitive3D
   */
  static ModelPrimitive3DPtr New();

  /**
   * @brief Creates an unreferenced ModelPrimitive3D solely for immediate BaseHandle construction.
   *
   * @warning Pass the result directly to ModelPrimitive3D's handle constructor so it acquires
   *          the first reference (returned reference count is zero). Use New() for native owners.
   * @return Newly allocated ModelPrimitive3D with reference count zero
   */
  static DALI_INTERNAL ModelPrimitive3D* NewForBaseHandle();

  /**
   * @copydoc Scene3D::ModelPrimitive3D::SetGeometry()
   */
  void SetGeometry(Dali::Geometry geometry);

  /**
   * @copydoc Scene3D::ModelPrimitive3D::GetGeometry()
   */
  Dali::Geometry GetGeometry() const;

  /**
   * @copydoc Scene3D::ModelPrimitive3D::SetMaterial()
   */
  void SetMaterial(Scene3D::Material3D material);

  /**
   * @copydoc Scene3D::ModelPrimitive3D::GetMaterial()
   */
  Scene3D::Material3D GetMaterial() const;

  /**
   * @brief Returns the Dali::Renderer managed by this primitive, if both Geometry and Material3D are set.
   *
   * @return The managed Dali::Renderer, or an uninitialized handle if incomplete
   */
  Dali::Renderer GetRenderer() const;

  /**
   * @brief Assigns a shared ShaderManager to produce shaders for this primitive.
   *
   * @param[in] shaderManager Shared ShaderManager instance (may be null to detach)
   */
  void SetShaderManager(ShaderManagerPtr shaderManager);

  /**
   * @brief Records which vertex attributes are present on the primitive's geometry.
   *
   * @param[in] hasNormals True if the geometry provides aNormal
   * @param[in] hasTexCoords True if the geometry provides aTexCoord
   * @param[in] hasTangents True if the geometry provides aTangent
   */
  void SetMeshAttributes(bool hasNormals, bool hasTexCoords, bool hasTangents);

  /**
   * @brief Updates the IBL cubemap textures and intensity on this primitive's renderer without recompiling shaders.
   *
   * @param[in] diffuse Diffuse irradiance cubemap texture
   * @param[in] specular Specular pre-filtered cubemap texture
   * @param[in] specularMipmapLevels Specular cubemap mipmap level count
   * @param[in] scaleFactor IBL intensity scale factor
   */
  void SetImageBasedLightSource(Dali::Texture diffuse, Dali::Texture specular, uint32_t specularMipmapLevels, float scaleFactor);

  /**
   * @brief Registers an observer to be notified when this primitive's Renderer changes.
   *
   * @param[in] observer Observer pointer to add
   */
  void AddPrimitiveObserver(ModelPrimitiveModifyObserver* observer);

  /**
   * @brief Unregisters a previously registered observer.
   *
   * @param[in] observer Observer pointer to remove
   */
  void RemovePrimitiveObserver(ModelPrimitiveModifyObserver* observer);

  /**
   * @copydoc MaterialModifyObserver::OnMaterialModified()
   */
  void OnMaterialModified(Scene3D::Material3D material, MaterialModifyFlag flags) override;

protected:
  /**
   * @brief Constructs a new ModelPrimitive3D.
   */
  ModelPrimitive3D() = default;

  /**
   * @brief Destructor. A reference-counted object may only be deleted via Unreference().
   */
  ~ModelPrimitive3D() override;

private:
  ModelPrimitive3D(const ModelPrimitive3D&)            = delete;
  ModelPrimitive3D& operator=(const ModelPrimitive3D&) = delete;

  /**
   * @brief Creates or updates mRenderer from mGeometry and mMaterial.
   *
   * @param[in] flags Material modification flags when updating an existing renderer
   * @param[in] fullRebuild True when geometry or material handle itself changed
   */
  void UpdateRenderer(MaterialModifyFlag flags, bool fullRebuild);

  /**
   * @brief Notifies registered observers that the underlying Renderer changed.
   *
   * @param[in] oldRenderer Previous renderer handle
   * @param[in] newRenderer New renderer handle
   */
  void NotifyRendererChanged(Dali::Renderer oldRenderer, Dali::Renderer newRenderer);

private:
  Dali::Geometry                             mGeometry{};
  Scene3D::Material3D                        mMaterial{};
  Dali::Renderer                             mRenderer{};
  Dali::Shader                               mShader{};
  Dali::TextureSet                           mTextureSet{};
  ShaderManagerPtr                           mShaderManager{};
  std::vector<ModelPrimitiveModifyObserver*> mObservers{};
  bool                                       mHasNormals{true};
  bool                                       mHasTexCoords{true};
  bool                                       mHasTangents{false};
  Dali::Texture                              mDiffuseIblTexture{};
  Dali::Texture                              mSpecularIblTexture{};
  uint32_t                                   mSpecularIblMipmapLevels{1u};
  float                                      mIblScaleFactor{1.0f};
  uint32_t                                   mIblBaseSlot{0u};
};

/**
 * @brief Retrieves the internal ModelPrimitive3D implementation from a handle.
 *
 * @param[in] primitive Handle to a ModelPrimitive3D
 * @return Reference to the internal ModelPrimitive3D implementation
 */
inline ModelPrimitive3D& GetImpl(Scene3D::ModelPrimitive3D& primitive)
{
  DALI_ASSERT_ALWAYS(primitive && "ModelPrimitive3D handle is empty");
  return static_cast<ModelPrimitive3D&>(primitive.GetBaseObject());
}

/**
 * @brief Retrieves the const internal ModelPrimitive3D implementation from a handle.
 *
 * @param[in] primitive Const handle to a ModelPrimitive3D
 * @return Const reference to the internal ModelPrimitive3D implementation
 */
inline const ModelPrimitive3D& GetImpl(const Scene3D::ModelPrimitive3D& primitive)
{
  DALI_ASSERT_ALWAYS(primitive && "ModelPrimitive3D handle is empty");
  return static_cast<const ModelPrimitive3D&>(primitive.GetBaseObject());
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
