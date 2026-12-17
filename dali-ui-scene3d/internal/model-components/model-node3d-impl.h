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
#include <dali/public-api/rendering/texture.h>
#include <cstdint>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/devel-api/model-components/model-node3d.h>
#include <dali-ui-scene3d/devel-api/model-components/model-primitive3d.h>
#include <dali-ui-scene3d/internal/graphics/shader-manager.h>
#include <dali-ui-scene3d/internal/model-components/model-primitive-modify-observer.h>
#include <dali-ui-scene3d/internal/views/view3d/view3d-impl.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
/**
 * @brief Internal implementation class for ModelNode3D.
 */
class ModelNode3D : public View3D, public ModelPrimitiveModifyObserver
{
public:
  /**
   * @brief Creates a new initialized ModelNode3D handle.
   *
   * @return A newly allocated ModelNode3D handle
   */
  static Scene3D::ModelNode3D New();

  /**
   * @copydoc Scene3D::ModelNode3D::GetModelPrimitiveCount()
   */
  uint32_t GetModelPrimitiveCount() const;

  /**
   * @copydoc Scene3D::ModelNode3D::GetModelPrimitive()
   */
  Scene3D::ModelPrimitive3D GetModelPrimitive(uint32_t index) const;

  /**
   * @copydoc Scene3D::ModelNode3D::AddModelPrimitive()
   */
  void AddModelPrimitive(Scene3D::ModelPrimitive3D primitive);

  /**
   * @copydoc Scene3D::ModelNode3D::RemoveModelPrimitive()
   */
  void RemoveModelPrimitive(Scene3D::ModelPrimitive3D primitive);

  /**
   * @brief Propagates @p shaderManager to this node's primitives and child ModelNode3D nodes.
   *
   * @param[in] shaderManager Shared ShaderManager instance
   */
  void SetShaderManager(ShaderManagerPtr shaderManager);

  /**
   * @brief Propagates IBL textures, mipmap levels, and intensity to this node's primitives and child ModelNode3D nodes.
   *
   * @param[in] diffuse Diffuse irradiance cubemap texture
   * @param[in] specular Specular pre-filtered cubemap texture
   * @param[in] specularMipmapLevels Specular cubemap mipmap level count
   * @param[in] scaleFactor IBL intensity scale factor
   */
  void SetImageBasedLightSource(Dali::Texture diffuse, Dali::Texture specular, uint32_t specularMipmapLevels, float scaleFactor);

  /**
   * @copydoc Internal::View3D::OnInitialize()
   */
  void OnInitialize() override;

  /**
   * @copydoc Internal::View3D::OnChildAdd()
   */
  void OnChildAdd(Actor& child) override;

  /**
   * @copydoc ModelPrimitiveModifyObserver::OnPrimitiveRendererChanged()
   */
  void OnPrimitiveRendererChanged(Dali::Renderer oldRenderer, Dali::Renderer newRenderer) override;

protected:
  /**
   * @brief Constructs a new ModelNode3D implementation.
   */
  ModelNode3D() = default;

  /**
   * @brief Destructor. A reference-counted object may only be deleted via Unreference().
   */
  ~ModelNode3D() override;

private:
  ModelNode3D(const ModelNode3D&)            = delete;
  ModelNode3D& operator=(const ModelNode3D&) = delete;

  /**
   * @brief Attaches @p renderer to Self() if not already present.
   *
   * @param[in] renderer Renderer to attach
   */
  void AttachRendererIfNeeded(Dali::Renderer renderer);

private:
  std::vector<Scene3D::ModelPrimitive3D> mPrimitives{};
  ShaderManagerPtr                       mShaderManager{};
  Dali::Texture                          mDiffuseIblTexture{};
  Dali::Texture                          mSpecularIblTexture{};
  uint32_t                               mSpecularIblMipmapLevels{1u};
  float                                  mIblScaleFactor{1.0f};
  bool                                   mHasIbl{false};
};

/**
 * @brief Retrieves the internal ModelNode3D implementation from a handle.
 *
 * @param[in] node Handle to a ModelNode3D
 * @return Reference to the internal ModelNode3D implementation
 */
inline ModelNode3D& GetImpl(Scene3D::ModelNode3D& node)
{
  DALI_ASSERT_ALWAYS(node && "ModelNode3D handle is empty");
  return static_cast<ModelNode3D&>(node.GetImplementation());
}

/**
 * @brief Retrieves the const internal ModelNode3D implementation from a handle.
 *
 * @param[in] node Const handle to a ModelNode3D
 * @return Const reference to the internal ModelNode3D implementation
 */
inline const ModelNode3D& GetImpl(const Scene3D::ModelNode3D& node)
{
  DALI_ASSERT_ALWAYS(node && "ModelNode3D handle is empty");
  return static_cast<const ModelNode3D&>(node.GetImplementation());
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
