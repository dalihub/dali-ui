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
#include <cstdint>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/devel-api/model-components/model-primitive3d.h>
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
namespace Internal
{
class ModelNode3D;
}

/**
 * @brief A 3D scene-graph node that holds zero or more ModelPrimitive3D objects and child View3D nodes.
 *
 * ModelNode3D inherits from View3D and represents an individual node within a 3D model hierarchy.
 */
class DALI_UI_SCENE3D_API ModelNode3D : public View3D
{
public: // Creation & Destruction
  /**
   * @brief Creates an initialized empty ModelNode3D.
   *
   * @return A handle to a newly allocated ModelNode3D
   */
  static ModelNode3D New();

  /**
   * @brief Creates an uninitialized ModelNode3D handle.
   *
   * Calling member functions with an uninitialized handle is not allowed.
   */
  ModelNode3D();

  /**
   * @brief Non-virtual destructor.
   *
   * ModelNode3D is a handle type and must not contain data or virtual methods.
   */
  ~ModelNode3D();

  /**
   * @brief Copy constructor.
   *
   * @param[in] other Handle to copy
   */
  ModelNode3D(const ModelNode3D& other);

  /**
   * @brief Move constructor.
   *
   * @param[in] rhs Handle to move
   */
  ModelNode3D(ModelNode3D&& rhs) noexcept;

public: // Operators
  /**
   * @brief Copy assignment operator.
   *
   * @param[in] other Object to assign this to
   * @return Reference to this
   */
  ModelNode3D& operator=(const ModelNode3D& other);

  /**
   * @brief Move assignment operator.
   *
   * @param[in] rhs Object to assign this to
   * @return Reference to this
   */
  ModelNode3D& operator=(ModelNode3D&& rhs) noexcept;

public: // Static Methods
  /**
   * @brief Downcasts a handle to a ModelNode3D handle.
   *
   * @param[in] handle Handle to an object
   * @return A handle to a ModelNode3D or an uninitialized handle
   */
  static ModelNode3D DownCast(BaseHandle handle);

public: // Primitives
  /**
   * @brief Returns the number of ModelPrimitive3D objects attached to this node.
   *
   * @return The number of attached primitives
   */
  uint32_t GetModelPrimitiveCount() const;

  /**
   * @brief Returns the ModelPrimitive3D at the given @p index.
   *
   * @param[in] index Zero-based index of the primitive to retrieve
   * @return The ModelPrimitive3D at @p index, or an uninitialized handle if out of range
   */
  ModelPrimitive3D GetModelPrimitive(uint32_t index) const;

  /**
   * @brief Attaches a ModelPrimitive3D to this node.
   *
   * Has no effect if @p primitive is uninitialized or already attached to this node.
   *
   * @param[in] primitive The ModelPrimitive3D to attach
   */
  void AddModelPrimitive(ModelPrimitive3D primitive);

  /**
   * @brief Removes a previously attached ModelPrimitive3D from this node.
   *
   * Has no effect if @p primitive is uninitialized or not attached to this node.
   *
   * @param[in] primitive The ModelPrimitive3D to remove
   */
  void RemoveModelPrimitive(ModelPrimitive3D primitive);

public: // Not intended for application developers
  /// @cond internal
  /**
   * @brief Creates a handle using the Internal implementation.
   *
   * @param[in] implementation The ModelNode3D implementation
   */
  explicit DALI_INTERNAL ModelNode3D(Internal::ModelNode3D& implementation);

  /**
   * @brief Allows the creation of this ModelNode3D from an Internal::CustomActor pointer.
   *
   * @param[in] internal A pointer to the internal CustomActor
   */
  explicit DALI_INTERNAL ModelNode3D(Dali::Internal::CustomActor* internal);
  /// @endcond
};
} // namespace DALI_NAMESPACE::Ui::Scene3D
