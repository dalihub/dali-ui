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
#include <dali-ui-foundation/internal/visuals/visual-property-map-helper.h>

// EXTERNAL INCLUDES
#include <dali/public-api/object/property-array.h>

// INTERNAL INCLUDES
#include <dali-ui-foundation/integration-api/visuals/gradient-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/image-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-properties-integ.h>
#include <dali-ui-foundation/public-api/gradient/conic-gradient.h>
#include <dali-ui-foundation/public-api/gradient/linear-gradient.h>
#include <dali-ui-foundation/public-api/gradient/radial-gradient.h>
#include <dali-ui-foundation/public-api/visuals/visual-types.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{

Property::Map CreateColorVisualPropertyMap(const Vector4& color)
{
  Property::Map map;
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::COLOR);
  map.Insert(Ui::Integration::Visual::Property::MIX_COLOR, color);
  return map;
}

Property::Map CreateColorVisualPropertyMap(const UiColor& color)
{
  return CreateColorVisualPropertyMap(color.GetRgba());
}

Property::Map CreateImageVisualPropertyMap(const Dali::String& url)
{
  Property::Map map;
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::IMAGE);
  map.Insert(Ui::Integration::ImageVisual::Property::URL, url);
  return map;
}

Property::Map CreateGradientVisualPropertyMap(const Gradient::Base& gradient)
{
  Property::Map map;
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::GRADIENT);
  map.Insert(Ui::Integration::GradientVisual::Property::START_OFFSET, gradient.GetStartOffset());
  map.Insert(Ui::Integration::GradientVisual::Property::UNITS, gradient.GetUnits());
  map.Insert(Ui::Integration::GradientVisual::Property::SPREAD_METHOD, gradient.GetSpreadMethod());

  const Vector<Gradient::StopNode> stopNodes = gradient.GetStopNodes();

  Property::Array offsets;
  Property::Array colors;
  offsets.Reserve(static_cast<Dali::Property::Array::SizeType>(stopNodes.Count()));
  colors.Reserve(static_cast<Dali::Property::Array::SizeType>(stopNodes.Count()));

  for(auto i = 0u; i < stopNodes.Count(); ++i)
  {
    offsets.PushBack(stopNodes[i].GetOffset());
    colors.PushBack(stopNodes[i].GetColor().GetRgba());
  }

  map.Insert(Ui::Integration::GradientVisual::Property::STOP_OFFSET, offsets);
  map.Insert(Ui::Integration::GradientVisual::Property::STOP_COLOR, colors);

  switch(gradient.GetType())
  {
    case Gradient::Type::LINEAR:
    {
      Gradient::Linear linear = Gradient::Linear::DownCast(gradient);
      map.Insert(Ui::Integration::GradientVisual::Property::START_POSITION, linear.GetStartPosition());
      map.Insert(Ui::Integration::GradientVisual::Property::END_POSITION, linear.GetEndPosition());
      break;
    }

    case Gradient::Type::RADIAL:
    {
      Gradient::Radial radial = Gradient::Radial::DownCast(gradient);
      map.Insert(Ui::Integration::GradientVisual::Property::CENTER, radial.GetCenter());
      map.Insert(Ui::Integration::GradientVisual::Property::RADIUS, radial.GetRadius());
      break;
    }

    case Gradient::Type::CONIC:
    {
      Gradient::Conic conic = Gradient::Conic::DownCast(gradient);
      map.Insert(Ui::Integration::GradientVisual::Property::CENTER, conic.GetCenter());
      map.Insert(Ui::Integration::GradientVisual::Property::START_ANGLE, conic.GetStartAngle().radian);
      break;
    }

    case Gradient::Type::NONE:
    default:
    {
      break;
    }
  }

  return map;
}

Gradient::Base CreateGradientFromVisualPropertyMap(const Property::Map& map)
{
  namespace GradientProperty = Ui::Integration::GradientVisual::Property;

  // Keep the same precedence as the gradient visual, which prefers RADIUS over
  // START_ANGLE over START/END_POSITION.
  Gradient::Base gradient;
  if(const Property::Value* radius = map.Find(GradientProperty::RADIUS))
  {
    gradient = Gradient::Radial(map[GradientProperty::CENTER].Get<Vector2>(), radius->Get<float>());
  }
  else if(const Property::Value* startAngle = map.Find(GradientProperty::START_ANGLE))
  {
    gradient = Gradient::Conic(map[GradientProperty::CENTER].Get<Vector2>(), Dali::Radian(startAngle->Get<float>()));
  }
  else if(const Property::Value* startPosition = map.Find(GradientProperty::START_POSITION))
  {
    gradient = Gradient::Linear(startPosition->Get<Vector2>(), map[GradientProperty::END_POSITION].Get<Vector2>());
  }
  else
  {
    return gradient;
  }

  const Property::Array offsets = map[GradientProperty::STOP_OFFSET].Get<Property::Array>();
  Property::Array       colors  = map[GradientProperty::STOP_COLOR].Get<Property::Array>();

  // The gradient visual reports one color per offset. Array element access is not bounds checked,
  // so the color array is resized to the offset count rather than trusted.
  const Property::Array::SizeType stopCount = offsets.Count();
  colors.Resize(stopCount);

  Dali::Vector<Gradient::StopNode> stopNodes;
  stopNodes.Reserve(stopCount);
  for(Property::Array::SizeType i = 0u; i < stopCount; ++i)
  {
    stopNodes.PushBack(Gradient::StopNode(offsets[i].Get<float>(), colors[i].Get<Vector4>()));
  }

  gradient.SetStopNodes(stopNodes);
  gradient.SetUnits(map[GradientProperty::UNITS].Get<Gradient::Units>());
  gradient.SetSpreadMethod(map[GradientProperty::SPREAD_METHOD].Get<Gradient::SpreadMethod>());
  gradient.SetStartOffset(map[GradientProperty::START_OFFSET].Get<float>());

  return gradient;
}

} // namespace Internal
} // namespace Ui
} //namespace DALI_NAMESPACE
