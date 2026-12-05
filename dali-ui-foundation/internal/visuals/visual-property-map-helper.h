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
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/math/vector4.h>
#include <dali/public-api/object/property-map.h>

// INTERNAL INCLUDES
#include <dali-ui-foundation/public-api/gradient/gradient-base.h>
#include <dali-ui-foundation/public-api/types/ui-color.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{

Property::Map CreateColorVisualPropertyMap(const Vector4& color);
Property::Map CreateColorVisualPropertyMap(const UiColor& color);
Property::Map CreateImageVisualPropertyMap(const Dali::String& url);
Property::Map CreateGradientVisualPropertyMap(const Gradient::Base& gradient);

/**
 * @brief Rebuilds the gradient value from the property map a gradient visual reports.
 *
 * @param[in] map The property map created by a gradient visual
 * @return The gradient value, or a value whose type is Gradient::Type::NONE if the map has no gradient geometry.
 */
Gradient::Base CreateGradientFromVisualPropertyMap(const Property::Map& map);

} // namespace Internal
} // namespace Ui
} //namespace DALI_NAMESPACE
