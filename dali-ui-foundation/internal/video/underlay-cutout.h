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

#pragma once

#include <dali-ui-foundation/integration-api/visual-factory/visual-base.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{
class ViewDataImpl;

/**
 * @brief Creates the color visual used to expose a window underlay.
 *
 * Creation is separate from RegisterUnderlayCutout() so that a caller can hold the
 * visual before registration, where synchronous resource-ready callbacks may run.
 * @return The visual, or an empty handle if creation failed
 */
Ui::Integration::Visual::Base CreateUnderlayCutout();

/**
 * @brief Registers the cutout and applies the view's corner properties and underlay blending.
 * @param[in] view The owning view
 * @param[in] index The visual slot
 * @param[in] depthIndex The visual's drawing depth
 * @param[in] visual The cutout held across synchronous resource-ready callbacks
 */
void RegisterUnderlayCutout(ViewDataImpl& view, Property::Index index, int depthIndex, Ui::Integration::Visual::Base visual);

} // namespace Internal
} // namespace Ui
} // namespace DALI_NAMESPACE
