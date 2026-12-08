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

// CLASS HEADER
#include <dali-ui-scene3d/internal/loader/node-definition.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
Dali::Matrix NodeDefinition::GetLocalSpace() const
{
  Dali::Matrix localSpace{false};
  localSpace.SetTransformComponents(mScale, mOrientation, mPosition);
  return localSpace;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
