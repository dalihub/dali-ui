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
#include <dali/public-api/rendering/renderer.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
/**
 * @brief Observer interface notified when a ModelPrimitive3D's underlying Renderer changes.
 */
class ModelPrimitiveModifyObserver
{
public:
  /**
   * @brief Invoked when a ModelPrimitive3D creates, replaces, or clears its Dali::Renderer.
   *
   * @param[in] oldRenderer Previous renderer handle (may be uninitialized)
   * @param[in] newRenderer New renderer handle (may be uninitialized)
   */
  virtual void OnPrimitiveRendererChanged(Dali::Renderer oldRenderer, Dali::Renderer newRenderer) = 0;

protected:
  /**
   * @brief Protected non-virtual destructor.
   */
  ~ModelPrimitiveModifyObserver() = default;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
