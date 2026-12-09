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
#include <dali/public-api/object/base-handle.h>
#include <dali/public-api/rendering/geometry.h>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/devel-api/model-components/material3d.h>
#include <dali-ui-scene3d/public-api/dali-ui-scene3d-common.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
namespace Internal
{
class ModelPrimitive3D;
}

/**
 * @brief ModelPrimitive3D binds a mesh Geometry and a Material3D into a renderable 3D primitive.
 *
 * One or more ModelPrimitive3D instances can be attached to a ModelNode3D to render
 * multi-material meshes.
 */
class DALI_UI_SCENE3D_API ModelPrimitive3D : public Dali::BaseHandle
{
public: // Creation & Destruction
  /**
   * @brief Creates an initialized empty ModelPrimitive3D.
   *
   * @return A handle to a newly allocated ModelPrimitive3D
   */
  static ModelPrimitive3D New();

  /**
   * @brief Creates an uninitialized ModelPrimitive3D handle.
   *
   * Calling member functions with an uninitialized handle is not allowed.
   */
  ModelPrimitive3D();

  /**
   * @brief Non-virtual destructor.
   *
   * ModelPrimitive3D is a handle type and must not contain data or virtual methods.
   */
  ~ModelPrimitive3D();

  /**
   * @brief Copy constructor.
   *
   * @param[in] other Handle to copy
   */
  ModelPrimitive3D(const ModelPrimitive3D& other);

  /**
   * @brief Move constructor.
   *
   * @param[in] rhs Handle to move
   */
  ModelPrimitive3D(ModelPrimitive3D&& rhs) noexcept;

public: // Operators
  /**
   * @brief Copy assignment operator.
   *
   * @param[in] other Object to assign this to
   * @return Reference to this
   */
  ModelPrimitive3D& operator=(const ModelPrimitive3D& other);

  /**
   * @brief Move assignment operator.
   *
   * @param[in] rhs Object to assign this to
   * @return Reference to this
   */
  ModelPrimitive3D& operator=(ModelPrimitive3D&& rhs) noexcept;

public: // Static Methods
  /**
   * @brief Downcasts a handle to a ModelPrimitive3D handle.
   *
   * @param[in] handle Handle to an object
   * @return A handle to a ModelPrimitive3D or an uninitialized handle
   */
  static ModelPrimitive3D DownCast(BaseHandle handle);

public: // Geometry & Material
  /**
   * @brief Sets the Geometry to render for this primitive.
   *
   * @param[in] geometry The mesh Geometry handle
   */
  void SetGeometry(Dali::Geometry geometry);

  /**
   * @brief Gets the Geometry assigned to this primitive.
   *
   * @return The current Geometry handle, or an uninitialized handle if unset
   */
  Dali::Geometry GetGeometry() const;

  /**
   * @brief Sets the Material3D used to shade this primitive.
   *
   * @param[in] material The Material3D handle
   */
  void SetMaterial(Material3D material);

  /**
   * @brief Gets the Material3D assigned to this primitive.
   *
   * @return The current Material3D handle, or an uninitialized handle if unset
   */
  Material3D GetMaterial() const;

public: // Not intended for application developers
  /// @cond internal
  /**
   * @brief Creates a handle from an internal ModelPrimitive3D implementation pointer.
   *
   * @param[in] internal Pointer to the internal ModelPrimitive3D implementation
   */
  explicit DALI_INTERNAL ModelPrimitive3D(Internal::ModelPrimitive3D* internal);
  /// @endcond
};
} // namespace DALI_NAMESPACE::Ui::Scene3D
