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

#include <dali-ui-foundation/internal/video/underlay-cutout.h>

#include <dali-ui-foundation/integration-api/visual-factory/visual-factory.h>
#include <dali-ui-foundation/integration-api/visuals/visual-properties-integ.h>
#include <dali-ui-foundation/internal/views/view/view-data-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-base-impl.h>
#include <dali-ui-foundation/public-api/visuals/visual-types.h>
#include <dali/integration-api/debug.h>
#include <dali/public-api/object/property-map.h>
#include <dali/public-api/rendering/renderer.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{
Ui::Integration::Visual::Base CreateUnderlayCutout()
{
  Property::Map properties;
  properties.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::COLOR);
  properties.Insert(Ui::Integration::Visual::Property::MIX_COLOR, Color::BLACK);
  auto visual = Ui::Integration::VisualFactory::Get().CreateVisual(properties);
  if(!visual)
  {
    DALI_LOG_ERROR("Failed to create underlay visual\n");
  }
  return visual;
}

void RegisterUnderlayCutout(ViewDataImpl& view, Property::Index index, int depthIndex, Ui::Integration::Visual::Base visual)
{
  if(!visual)
  {
    return;
  }
  view.RegisterVisual(index, visual, depthIndex);
  // A resource-ready callback may already have removed or replaced this visual.
  if(view.GetVisual(index) != visual)
  {
    return;
  }
  Ui::GetImplementation(visual).CornerRadiusIgnoredAtOffscreenRendering(true);
  view.EnableCornerPropertiesOverridden(visual, true);
  // Apply the blend after registration, when the renderer and its corner properties are set up.
  auto renderer = visual.GetRenderer();
  if(renderer)
  {
    renderer.SetProperty(Dali::Renderer::Property::BLEND_MODE, Dali::BlendMode::ON);
    renderer.SetProperty(Dali::Renderer::Property::BLEND_FACTOR_SRC_RGB, Dali::BlendFactor::ZERO);
    renderer.SetProperty(Dali::Renderer::Property::BLEND_FACTOR_DEST_RGB, Dali::BlendFactor::ONE_MINUS_SRC_ALPHA);
    renderer.SetProperty(Dali::Renderer::Property::BLEND_FACTOR_SRC_ALPHA, Dali::BlendFactor::ONE);
    renderer.SetProperty(Dali::Renderer::Property::BLEND_FACTOR_DEST_ALPHA, Dali::BlendFactor::ONE);
    renderer.SetProperty(Dali::Renderer::Property::BLEND_EQUATION_RGB, Dali::BlendEquation::ADD);
    renderer.SetProperty(Dali::Renderer::Property::BLEND_EQUATION_ALPHA, Dali::BlendEquation::REVERSE_SUBTRACT);
  }
}
} // namespace Internal
} // namespace Ui
} // namespace DALI_NAMESPACE
