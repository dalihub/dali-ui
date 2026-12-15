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
#include <dali/devel-api/common/bitwise-enum.h>
#include <cstdint>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/devel-api/model-components/material3d.h>

namespace DALI_NAMESPACE
{
namespace Ui::Scene3D::Internal
{
/**
 * @brief Bitmask flags describing which aspects of a Material3D changed.
 */
enum class MaterialModifyFlag : uint32_t
{
  NONE    = 0u,      ///< No changes
  SHADER  = 1u << 0, ///< Shader variant changed
  TEXTURE = 1u << 1, ///< Texture or sampler changed
  UNIFORM = 1u << 2, ///< Shader uniform values changed
  STATE   = 1u << 3, ///< Renderer blend/cull/depth state changed
};

/**
 * @brief Observer interface notified when a Material3D's properties change.
 */
class MaterialModifyObserver
{
public:
  /**
   * @brief Invoked when @p material has been modified.
   *
   * @param[in] material Handle to the modified Material3D
   * @param[in] flags Bitmask of modified material aspects
   */
  virtual void OnMaterialModified(Scene3D::Material3D material, MaterialModifyFlag flags) = 0;

protected:
  /**
   * @brief Protected non-virtual destructor.
   */
  ~MaterialModifyObserver() = default;
};
} // namespace Ui::Scene3D::Internal

template<>
struct EnableBitMaskOperators<Ui::Scene3D::Internal::MaterialModifyFlag>
{
  static const bool ENABLE = true;
};
} // namespace DALI_NAMESPACE
