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
#include <dali/public-api/animation/animation.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/rendering/texture.h>
#include <cstdint>
#include <string>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/devel-api/model-components/model-node3d.h>
#include <dali-ui-scene3d/internal/common/model-load-observer.h>
#include <dali-ui-scene3d/internal/graphics/shader-manager.h>
#include <dali-ui-scene3d/internal/views/view3d/view3d-impl.h>
#include <dali-ui-scene3d/public-api/views/model3d/model3d.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
/**
 * @brief Internal implementation class for Model3D.
 */
class Model3D : public View3D, public ModelLoadObserver
{
public:
  /**
   * @brief Creates an initialized empty Model3D handle.
   *
   * @return A newly allocated Model3D handle
   */
  static Scene3D::Model3D New();

  /**
   * @brief Creates an initialized Model3D handle and starts asynchronous loading if @p modelUrl is non-empty.
   *
   * @param[in] modelUrl File path to the .glb or .gltf model
   * @param[in] resourceDirectoryUrl Optional resource directory path
   * @return A newly allocated Model3D handle
   */
  static Scene3D::Model3D New(const Dali::String& modelUrl, const Dali::String& resourceDirectoryUrl);

  /**
   * @copydoc Scene3D::Model3D::GetResourceStatus()
   */
  Scene3D::Model3D::ResourceStatus GetResourceStatus() const;

  /**
   * @copydoc Scene3D::Model3D::ResourceReadySignal()
   */
  Scene3D::Model3D::ResourceReadySignalType& ResourceReadySignal();

  /**
   * @copydoc Scene3D::Model3D::GetAnimationCount()
   */
  uint32_t GetAnimationCount() const;

  /**
   * @copydoc Scene3D::Model3D::GetAnimation(uint32_t)
   */
  Dali::Animation GetAnimation(uint32_t index) const;

  /**
   * @copydoc Scene3D::Model3D::GetAnimation(const Dali::String&)
   */
  Dali::Animation GetAnimation(const Dali::String& animationName) const;

  /**
   * @copydoc Scene3D::Model3D::GetAnimationName()
   */
  Dali::String GetAnimationName(uint32_t index) const;

  /**
   * @brief Returns the internal root ModelNode3D holding the instantiated model hierarchy.
   *
   * @return The root ModelNode3D handle, or an uninitialized handle if not loaded
   */
  Scene3D::ModelNode3D GetModelRoot() const;

  /**
   * @brief Sets the Image-Based Lighting (IBL) textures and intensity on this model and forwards them to mModelRoot.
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
   * @copydoc Internal::View3D::OnSceneConnection()
   */
  void OnSceneConnection(int32_t depth) override;

  /**
   * @copydoc CustomActorImpl::OnSizeSet()
   */
  void OnSizeSet(const Vector3& size) override;

  /**
   * @copydoc CustomActorImpl::OnPropertySet()
   */
  void OnPropertySet(Property::Index index, const Property::Value& value) override;

  /**
   * @copydoc ModelLoadObserver::OnModelLoaded()
   */
  void OnModelLoaded(uint32_t loadId, const CachedModel* cachedModel, bool succeeded) override;

protected:
  /**
   * @brief Constructs a new Model3D implementation.
   *
   * @param[in] modelUrl Path to the model file
   * @param[in] resourceDirectoryUrl Optional directory path for external resources
   */
  Model3D(std::string modelUrl, std::string resourceDirectoryUrl);

  /**
   * @brief Destructor. Cancels any pending load and releases cached model resources.
   */
  ~Model3D() override;

private:
  Model3D(const Model3D&)            = delete;
  Model3D& operator=(const Model3D&) = delete;

  /**
   * @brief Instantiates per-instance ModelNode3D, ModelPrimitive3D, and Material3D handles from @p cachedModel.
   *
   * @param[in] cachedModel Cached scene definition and shared GPU resource bundle
   */
  void InstantiateModelTree(const CachedModel& cachedModel);

  /**
   * @brief Applies coordinate-system flip and uniform fit-to-size scaling to mModelRoot.
   *
   * @param[in] targetSize Explicit bounding size set on Self()
   */
  void UpdateModelFitToSize(const Vector3& targetSize);

private:
  struct NamedAnimation
  {
    std::string     name;
    Dali::Animation animation;
  };

  std::string                               mModelUrl{};
  std::string                               mResourceDirectoryUrl{};
  std::string                               mCacheKey{};
  uint32_t                                  mLoadId{0u};
  Scene3D::ModelNode3D                      mModelRoot{};
  std::vector<NamedAnimation>               mAnimations{};
  ShaderManagerPtr                          mShaderManager{};
  Vector3                                   mNaturalSize{Vector3::ZERO};
  Vector3                                   mModelPivot{0.5f, 0.5f, 0.5f};
  Scene3D::Model3D::ResourceStatus          mResourceStatus{Scene3D::Model3D::ResourceStatus::READY};
  Scene3D::Model3D::ResourceReadySignalType mResourceReadySignal{};
  Dali::Texture                             mDiffuseIblTexture{};
  Dali::Texture                             mSpecularIblTexture{};
  uint32_t                                  mSpecularIblMipmapLevels{1u};
  float                                     mIblScaleFactor{1.0f};
  bool                                      mHasIbl{false};
};

/**
 * @brief Retrieves the internal Model3D implementation from a handle.
 *
 * @param[in] model Handle to a Model3D
 * @return Reference to the internal Model3D implementation
 */
inline Model3D& GetImpl(Scene3D::Model3D& model)
{
  DALI_ASSERT_ALWAYS(model && "Model3D handle is empty");
  return static_cast<Model3D&>(model.GetImplementation());
}

/**
 * @brief Retrieves the const internal Model3D implementation from a handle.
 *
 * @param[in] model Const handle to a Model3D
 * @return Const reference to the internal Model3D implementation
 */
inline const Model3D& GetImpl(const Scene3D::Model3D& model)
{
  DALI_ASSERT_ALWAYS(model && "Model3D handle is empty");
  return static_cast<const Model3D&>(model.GetImplementation());
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
