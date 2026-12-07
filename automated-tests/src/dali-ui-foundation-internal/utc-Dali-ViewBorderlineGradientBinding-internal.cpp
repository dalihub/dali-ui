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
#include <dali-ui-test-suite-utils.h>
#include <dali.h>

// INTERNAL INCLUDES
#include <dali-ui-foundation/integration-api/view-integ.h>
#include <dali-ui-foundation/integration-api/visual-factory/visual-base.h>
#include <dali-ui-foundation/integration-api/visuals/gradient-visual-properties-integ.h>
#include <dali-ui-foundation/internal/views/view/view-data-impl.h>
#include <dali-ui-foundation/internal/views/view/view-gradient-color-binding.h>
#include <dali-ui-foundation/internal/visuals/visual-base-impl.h>
#include <dali-ui-foundation/public-api/configuration/ui-color-manager.h>
#include <dali-ui-foundation/public-api/gradient/linear-gradient.h>
#include <dali-ui-foundation/public-api/views/view-impl.h>

using namespace Dali;
using namespace Dali::Ui;
namespace UiIntegration = Dali::Ui::Integration;
namespace UiInternal    = Dali::Ui::Internal;

namespace
{
constexpr char START_TOKEN[] = "UtcBorderlineGradientStart";
constexpr char END_TOKEN[]   = "UtcBorderlineGradientEnd";

bool gUseAlternateColors = false;

bool OverrideBorderlineColors(StringView colorId, Vector4& outColor)
{
  if(colorId == START_TOKEN)
  {
    outColor = gUseAlternateColors ? Color::GREEN : Color::RED;
    return true;
  }
  if(colorId == END_TOKEN)
  {
    outColor = gUseAlternateColors ? Color::YELLOW : Color::BLUE;
    return true;
  }
  return false;
}

Gradient::Linear CreateTokenGradient()
{
  Gradient::Linear gradient(Vector2(-0.4f, 0.1f), Vector2(0.4f, -0.1f));
  gradient.SetStopNodes({{0.0f, UiColor(START_TOKEN)}, {1.0f, UiColor(END_TOKEN)}});
  return gradient;
}

Vector4 GetBorderlineStopColor(UiInternal::ViewDataImpl& data, uint32_t index)
{
  UiIntegration::Visual::Base visual = data.GetVisual(UiIntegration::View::Property::BORDERLINE);
  DALI_TEST_CHECK(visual);

  Property::Map map;
  visual.CreatePropertyMap(map);
  const Property::Array* colors = map[UiIntegration::GradientVisual::Property::STOP_COLOR].GetArray();
  DALI_TEST_CHECK(colors && index < colors->Count());
  return colors->GetElementAt(index).Get<Vector4>();
}
} // namespace

int UtcDaliViewBorderlineGradientTokenBindingInternal(void)
{
  UiTestApplication application;
  UiColorManager    manager = UiColorManager::Get();
  View              view    = View::New();
  view.SetBorderlineWidth(12.0f);
  auto& data = UiInternal::ViewDataImpl::Get(Ui::GetImpl(view));

  gUseAlternateColors = false;
  manager.SetColorOverride(OverrideBorderlineColors);
  data.SetBorderlineGradient(CreateTokenGradient());
  application.GetWindow().Add(view);
  application.SendNotification();
  application.Render();

  DALI_TEST_EQUALS(GetBorderlineStopColor(data, 0u), Color::RED, TEST_LOCATION);
  DALI_TEST_EQUALS(GetBorderlineStopColor(data, 1u), Color::BLUE, TEST_LOCATION);
  Gradient::Base returned = data.GetBorderlineGradient();
  DALI_TEST_EQUALS(returned.GetType(), Gradient::Type::LINEAR, TEST_LOCATION);
  DALI_TEST_EQUALS(Gradient::Linear::DownCast(returned).GetStartPosition(), Vector2(-0.4f, 0.1f), TEST_LOCATION);
  DALI_TEST_EQUALS(returned.GetStopNodes()[0u].GetColor().GetColorId(), START_TOKEN, TEST_LOCATION);
  DALI_TEST_EQUALS(returned.GetStopNodes()[1u].GetColor().GetColorId(), END_TOKEN, TEST_LOCATION);

  gUseAlternateColors = true;
  manager.SetColorOverride(OverrideBorderlineColors);
  DALI_TEST_EQUALS(GetBorderlineStopColor(data, 0u), Color::GREEN, TEST_LOCATION);
  DALI_TEST_EQUALS(GetBorderlineStopColor(data, 1u), Color::YELLOW, TEST_LOCATION);
  DALI_TEST_EQUALS(data.GetBorderlineGradient().GetStopNodes()[0u].GetColor().GetColorId(), START_TOKEN, TEST_LOCATION);

  Animation      animation = Animation::New(1.0f);
  Dali::Property offset    = UiIntegration::View::GetVisualProperty(view, UiIntegration::View::Property::BORDERLINE, UiIntegration::GradientVisual::Property::START_OFFSET);
  DALI_TEST_CHECK(offset.propertyIndex != Property::INVALID_INDEX);
  animation.AnimateTo(offset, 0.75f);
  animation.Play();
  application.SendNotification();
  application.Render(1100u);
  application.SendNotification();
  DALI_TEST_EQUALS(data.GetBorderlineGradient().GetStartOffset(), 0.75f, 0.0001f, TEST_LOCATION);
  DALI_TEST_EQUALS(data.GetBorderlineGradient().GetStopNodes()[0u].GetColor().GetColorId(), START_TOKEN, TEST_LOCATION);

  Gradient::Linear plain(Vector2::ZERO, Vector2::ONE);
  plain.SetStopNodes({{0.0f, UiColor(Color::CYAN)}, {1.0f, UiColor(Color::MAGENTA)}});
  data.SetBorderlineGradient(plain);
  DALI_TEST_EQUALS(GetBorderlineStopColor(data, 0u), Color::CYAN, TEST_LOCATION);
  DALI_TEST_CHECK(!data.GetBorderlineGradient().GetStopNodes()[0u].GetColor().HasColorId());

  gUseAlternateColors = false;
  manager.SetColorOverride(OverrideBorderlineColors);
  DALI_TEST_EQUALS(GetBorderlineStopColor(data, 0u), Color::CYAN, TEST_LOCATION);

  data.SetBorderlineGradient(Gradient::Base());
  DALI_TEST_EQUALS(data.GetBorderlineGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);

  data.SetBorderlineGradient(CreateTokenGradient());
  DALI_TEST_CHECK(UiInternal::ViewGradientColorBinding::Find(Ui::GetImpl(view), "BorderlineGradient"));
  data.SetBorderlineGradient(Gradient::Base());
  DALI_TEST_CHECK(!UiInternal::ViewGradientColorBinding::Find(Ui::GetImpl(view), "BorderlineGradient"));

  data.SetBorderlineGradient(CreateTokenGradient());
  view.SetProperty(UiIntegration::View::Property::BORDERLINE, Property::Map());
  DALI_TEST_CHECK(!UiInternal::ViewGradientColorBinding::Find(Ui::GetImpl(view), "BorderlineGradient"));
  DALI_TEST_EQUALS(data.GetBorderlineGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);

  manager.ClearColorOverride();
  gUseAlternateColors = false;
  END_TEST;
}

int UtcDaliViewBorderlineGradientToColorBindingInternal(void)
{
  UiTestApplication application;
  UiColorManager    manager = UiColorManager::Get();
  View              view    = View::New();
  view.SetBorderlineWidth(12.0f);
  auto& data = UiInternal::ViewDataImpl::Get(Ui::GetImpl(view));

  gUseAlternateColors = false;
  manager.SetColorOverride(OverrideBorderlineColors);
  data.SetBorderlineGradient(CreateTokenGradient());
  application.GetWindow().Add(view);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(UiInternal::ViewGradientColorBinding::Find(Ui::GetImpl(view), "BorderlineGradient"));
  DALI_TEST_EQUALS(data.GetBorderlineGradient().GetType(), Gradient::Type::LINEAR, TEST_LOCATION);

  view.SetBorderlineColor(UiColor(Color::CYAN));
  DALI_TEST_CHECK(!UiInternal::ViewGradientColorBinding::Find(Ui::GetImpl(view), "BorderlineGradient"));
  DALI_TEST_EQUALS(data.GetBorderlineGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  DALI_TEST_EQUALS(Ui::GetImplementation(data.GetVisual(UiIntegration::View::Property::BORDERLINE)).GetType(), UiIntegration::InternalVisualType::COLOR, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetBorderlineColor().GetRgba(), Color::CYAN, TEST_LOCATION);

  gUseAlternateColors = true;
  manager.SetColorOverride(OverrideBorderlineColors);
  DALI_TEST_EQUALS(data.GetBorderlineGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  DALI_TEST_EQUALS(Ui::GetImplementation(data.GetVisual(UiIntegration::View::Property::BORDERLINE)).GetType(), UiIntegration::InternalVisualType::COLOR, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetBorderlineColor().GetRgba(), Color::CYAN, TEST_LOCATION);

  manager.ClearColorOverride();
  gUseAlternateColors = false;
  END_TEST;
}
