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
#include <dali/public-api/signals/dali-signal.h>
#include <cstdint>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
namespace Internal
{
class Model3D;
}

/**
 * @brief A 3D view that asynchronously loads and renders glTF 2.0 / GLB models.
 *
 * Model3D inherits from View3D and must be added to a SceneView hierarchy to be
 * displayed. When an explicit Size is set on Model3D, the loaded model is
 * uniformly scaled and centered to fit within that bounding size.
 * After loading, Model3D automatically changes its PIVOT so the model's (0, 0, 0)
 * point is the pivot. This happens before ResourceReadySignal callbacks are invoked.
 * @SINCE_3_0.4
 */
class DALI_UI_SCENE3D_API Model3D : public View3D
{
public:
  /**
   * @brief Enumeration for the resource loading status of a Model3D.
   * @SINCE_3_0.4
   */
  enum class ResourceStatus
  {
    PREPARING, ///< Resource loading is in progress or preparing.
    READY,     ///< All resources are loaded and ready.
    FAILED     ///< Resource loading has failed.
  };

  /**
   * @brief Signal type emitted when asynchronous resource loading of this Model3D finishes (READY or FAILED).
   * @SINCE_3_0.4
   */
  using ResourceReadySignalType = Signal<void(Model3D, ResourceStatus)>;

public: // Creation & Destruction
  /**
   * @brief Creates an initialized empty Model3D.
   *
   * @SINCE_3_0.4
   * @return A handle to a newly allocated Model3D
   */
  static Model3D New();

  /**
   * @brief Creates an initialized Model3D and starts loading the model asynchronously.
   *
   * @SINCE_3_0.4
   * @param[in] modelUrl File path to the model file (.glb or .gltf)
   * @param[in] resourceDirectoryUrl Optional directory path for external buffers and textures; defaults to the parent directory of @p modelUrl when empty
   * @return A handle to a newly allocated Model3D
   */
  static Model3D New(const Dali::String& modelUrl, const Dali::String& resourceDirectoryUrl = Dali::String());

  /**
   * @brief Creates an uninitialized Model3D handle.
   *
   * Calling member functions with an uninitialized handle is not allowed.
   * @SINCE_3_0.4
   */
  Model3D();

  /**
   * @brief Non-virtual destructor.
   *
   * Model3D is a handle type and must not contain data or virtual methods.
   * @SINCE_3_0.4
   */
  ~Model3D();

  /**
   * @brief Copy constructor.
   *
   * Creates another handle that points to the same real object.
   *
   * @SINCE_3_0.4
   * @param[in] other Handle to copy
   */
  Model3D(const Model3D& other);

  /**
   * @brief Move constructor.
   *
   * @SINCE_3_0.4
   * @param[in] rhs Handle to move
   */
  Model3D(Model3D&& rhs) noexcept;

public: // Operators
  /**
   * @brief Copy assignment operator.
   *
   * Changes this handle to point to another real object.
   *
   * @SINCE_3_0.4
   * @param[in] other Object to assign this to
   * @return Reference to this
   */
  Model3D& operator=(const Model3D& other);

  /**
   * @brief Move assignment operator.
   *
   * @SINCE_3_0.4
   * @param[in] rhs Object to assign this to
   * @return Reference to this
   */
  Model3D& operator=(Model3D&& rhs) noexcept;

public: // Static Methods
  /**
   * @brief Downcasts a handle to a Model3D handle.
   *
   * If @p handle points to a Model3D, the downcast produces a valid handle.
   * If not, the returned handle is left uninitialized.
   *
   * @SINCE_3_0.4
   * @param[in] handle Handle to an object
   * @return A handle to a Model3D or an uninitialized handle
   */
  static Model3D DownCast(BaseHandle handle);

public: // Resources
  /**
   * @brief Gets the current resource loading status of this Model3D.
   *
   * @SINCE_3_0.4
   * @return The current ResourceStatus (PREPARING, READY, or FAILED)
   */
  ResourceStatus GetResourceStatus() const;

  /**
   * @brief Returns the signal emitted when asynchronous resource loading finishes.
   *
   * The connected callback receives this Model3D handle and the terminal ResourceStatus
   * (ResourceStatus::READY on success, or ResourceStatus::FAILED on failure).
   * On success, the model's PIVOT is updated before the callback.
   * An empty Model3D created via Model3D::New() or with an empty URL starts in
   * ResourceStatus::READY synchronously and does not emit this signal.
   *
   * @SINCE_3_0.4
   * @return A reference to the ResourceReady signal
   */
  ResourceReadySignalType& ResourceReadySignal();

public: // Animation
  /**
   * @brief Retrieves the number of animations loaded in this Model3D.
   *
   * @SINCE_3_0.4
   * @return The number of animations (0 if none or not yet loaded)
   */
  uint32_t GetAnimationCount() const;

  /**
   * @brief Retrieves the animation at the given index.
   *
   * @SINCE_3_0.4
   * @param[in] index Index of the animation (0 to GetAnimationCount() - 1)
   * @return The Dali::Animation handle, or an uninitialized handle if @p index is out of range
   */
  Dali::Animation GetAnimation(uint32_t index) const;

  /**
   * @brief Retrieves the first animation matching @p animationName.
   *
   * @SINCE_3_0.4
   * @param[in] animationName Name of the animation
   * @return The Dali::Animation handle, or an uninitialized handle if no animation matches
   */
  Dali::Animation GetAnimation(const Dali::String& animationName) const;

  /**
   * @brief Retrieves the name of the animation at the given index.
   *
   * @SINCE_3_0.4
   * @param[in] index Index of the animation (0 to GetAnimationCount() - 1)
   * @return The animation name, or an empty string if @p index is out of range or unnamed
   */
  Dali::String GetAnimationName(uint32_t index) const;

public: // Not intended for application developers
  /// @cond internal
  /**
   * @brief Creates a handle using the Internal implementation.
   *
   * @param[in] implementation The Model3D implementation
   */
  explicit DALI_INTERNAL Model3D(Internal::Model3D& implementation);

  /**
   * @brief Allows the creation of this Model3D from an Internal::CustomActor pointer.
   *
   * @param[in] internal A pointer to the internal CustomActor
   */
  explicit DALI_INTERNAL Model3D(Dali::Internal::CustomActor* internal);
  /// @endcond
};
} // namespace DALI_NAMESPACE::Ui::Scene3D
