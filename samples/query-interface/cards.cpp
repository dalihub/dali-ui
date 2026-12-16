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
 */

#include "cards.h"

#include <array>
#include <cstdint>
#include <string>
#include <dali-ui-foundation/dali-ui-foundation.h>
#include "cards-impl.h"

namespace QueryInterfaceSample
{
using namespace Dali;
using namespace Dali::Ui;

namespace
{
struct Swatch
{
  const char* name;
  uint32_t    color;
};

constexpr std::array<Swatch, 4> PALETTE{{
  {"Blue", 0x2655C5},
  {"Coral", 0xB83B37},
  {"Teal", 0x007567},
  {"Violet", 0x7240B8},
}};

Label CardText(const char* text, float fontSize, float height)
{
  auto label = Label::New(text);
  label.SetRequestedWidth(MATCH_PARENT);
  label.SetRequestedHeight(height);
  label.SetHorizontalTextAlignment(Text::Alignment::CENTER);
  label.SetVerticalTextAlignment(Text::Alignment::CENTER);
  label.SetTextColor(UiColor(0xFFFFFF));
  label.SetFontSize(fontSize);
  return label;
}

InteractiveView MakeSurface(const char* title, const char* action, Label& value)
{
  auto surface = InteractiveView::New();
  surface.SetName("CardSurface");
  surface.SetRequestedWidth(MATCH_PARENT);
  surface.SetRequestedHeight(MATCH_PARENT);
  surface.SetCornerRadius(20.0f);

  auto content = StackLayout::New(StackOrientation::VERTICAL);
  content.SetRequestedWidth(MATCH_PARENT);
  content.SetRequestedHeight(MATCH_PARENT);
  content.SetPadding(12.0f, 16.0f);
  content.Add(CardText(title, 14.0f, 28.0f));

  value = CardText("", 30.0f, WRAP_CONTENT);
  value.SetName("CardValue");
  value.SetFontWeight(Text::FontWeight::BOLD);
  value.SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f));
  content.Add(value);

  auto prompt = CardText(action, 13.0f, 38.0f);
  prompt.SetBackgroundColor(UiColor(1.0f, 1.0f, 1.0f, 0.18f));
  prompt.SetCornerRadius(12.0f);
  content.Add(prompt);
  surface.Add(content);
  return surface;
}
} // namespace

CounterCard CounterCard::New()
{
  auto        impl = CounterCardImpl::New();
  CounterCard card(*impl);
  impl->Initialize();
  return card;
}

void CounterCardImpl::OnInitialize()
{
  ViewImpl::OnInitialize();
  auto surface = MakeSurface("Counter", "Add 1", mValue);
  surface.SetBackgroundColor(UiColor(0x25324A));
  surface.ConnectClickedSignal(this, [this](View, InputEvent)
  {
    ++mCount;
    mValue.SetText(std::to_string(mCount).c_str());
  });
  Self().Add(surface);
  ResetContent();
}

void CounterCardImpl::ResetContent()
{
  mCount = 0;
  mValue.SetText("0");
}

ColorCard ColorCard::New()
{
  auto      impl = ColorCardImpl::New();
  ColorCard card(*impl);
  impl->Initialize();
  return card;
}

void ColorCardImpl::OnInitialize()
{
  ViewImpl::OnInitialize();
  mSurface = MakeSurface("Color", "Change color", mValue);
  mSurface.ConnectClickedSignal(this, [this](View, InputEvent)
  {
    mIndex = (mIndex + 1u) % PALETTE.size();
    ShowColor();
  });
  Self().Add(mSurface);
  ResetContent();
}

void ColorCardImpl::ResetContent()
{
  mIndex = 0;
  ShowColor();
}

void ColorCardImpl::ShowColor()
{
  const auto& swatch = PALETTE[mIndex];
  mValue.SetText(swatch.name);
  mSurface.SetBackgroundColor(UiColor(swatch.color));
}
} // namespace QueryInterfaceSample
