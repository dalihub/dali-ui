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

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <dali-ui-foundation/dali-ui-foundation.h>
#include <dali/devel-api/adaptor-framework/application.h>
#include <dali/public-api/object/query-interface.h>
#include "cards.h"
#include "component-checks.h"
#include "interfaces/resettable.h"

using namespace Dali;
using namespace Dali::Ui;
using namespace QueryInterfaceSample;

namespace
{
// The caller knows the operation, but has no dependency on either card type.
std::size_t ResetAll(const std::vector<BaseHandle>& components)
{
  std::size_t count = 0;
  for(const auto& component : components)
  {
    if(auto resettable = QueryInterface<IResettable>(component))
    {
      resettable->ResetContent();
      ++count;
    }
  }
  return count;
}

Label MakeLabel(const char* text, float fontSize, uint32_t color, float height)
{
  auto label = Label::New(text);
  label.SetRequestedWidth(MATCH_PARENT);
  label.SetRequestedHeight(height);
  label.SetFontSize(fontSize);
  label.SetTextColor(UiColor(color));
  label.SetHorizontalTextAlignment(Text::Alignment::CENTER);
  label.SetVerticalTextAlignment(Text::Alignment::CENTER);
  return label;
}

class QueryInterfaceExample : public ConnectionTracker
{
public:
  explicit QueryInterfaceExample(Application& application)
  : mApplication(application)
  {
    application.InitSignal().Connect(this, &QueryInterfaceExample::Create);
  }

private:
  void Create(Application application)
  {
    auto window = application.GetWindow();
    window.SetBackgroundColor(UiColor(0xF1F4F9));
    window.KeyEventSignal().Connect(this, &QueryInterfaceExample::OnKey);

    const bool compact = window.GetPositionSize().height < 420;
    auto       root    = StackLayout::New(StackOrientation::VERTICAL);
    root.SetRequestedWidth(MATCH_PARENT);
    root.SetRequestedHeight(MATCH_PARENT);
    root.SetPadding(20.0f, compact ? 8.0f : 20.0f);
    root.SetSpacing(compact ? 6.0f : 12.0f);

    auto title = MakeLabel("QueryInterface", 24.0f, 0x17233A, 44.0f);
    title.SetFontWeight(Text::FontWeight::BOLD);
    root.Add(title);

    auto cards = StackLayout::New(StackOrientation::HORIZONTAL);
    cards.SetSpacing(14.0f);
    cards.SetRequestedWidth(MATCH_PARENT);
    cards.SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f));
    View counter = CounterCard::New();
    View color   = ColorCard::New();
    for(auto card : {counter, color})
    {
      card.SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f).SetAlignment(LayoutAlignment::FILL));
      cards.Add(card);
    }
    root.Add(cards);

    auto label = MakeLabel("Label", 13.0f, 0x465770, 42.0f);
    label.SetBackgroundColor(UiColor(0xFFFFFF));
    label.SetCornerRadius(12.0f);
    if(!QueryInterface<IResettable>(label))
    {
      label.SetText("Label does not implement IResettable");
    }
    root.Add(label);
    mComponents = {counter, color, label};

    auto reset = InteractiveView::New();
    reset.SetRequestedWidth(MATCH_PARENT);
    reset.SetRequestedHeight(52.0f);
    reset.SetBackgroundColor(UiColor(0x17233A));
    reset.SetCornerRadius(16.0f);
    reset.Add(MakeLabel("Reset all", 16.0f, 0xFFFFFF, MATCH_PARENT));
    reset.ConnectClickedSignal(this, [this](View, InputEvent)
    {
      OnReset();
    });
    root.Add(reset);

    mStatus = MakeLabel("Tap either card to change it", 13.0f, 0x465770, 28.0f);
    root.Add(mStatus);
    window.Add(root);
  }

  void OnReset()
  {
    const auto count   = ResetAll(mComponents);
    const auto message = "Reset " + std::to_string(count) + " of " + std::to_string(mComponents.size()) + " views";
    mStatus.SetText(message.c_str());
  }

  void OnKey(Window, KeyEvent event)
  {
    if(event.GetState() != KeyEvent::DOWN)
    {
      return;
    }
    if(IsKey(event, DALI_KEY_ESCAPE) || IsKey(event, DALI_KEY_BACK))
    {
      mApplication.Quit();
    }
    else if(event.GetKeyName() == "r" || event.GetKeyName() == "R")
    {
      OnReset();
    }
  }

  Application&            mApplication;
  std::vector<BaseHandle> mComponents;
  Label                   mStatus;
};
} // namespace

int DALI_EXPORT_API main(int argc, char** argv)
{
  bool selfTest = false;
  int  args     = 1;
  for(int i = 1; i < argc; ++i)
  {
    if(std::strcmp(argv[i], "--self-test") == 0)
    {
      selfTest = true;
    }
    else
    {
      argv[args++] = argv[i];
    }
  }
  argc       = args;
  argv[argc] = nullptr;

  Application application = Application::New(&argc, &argv);
  UiConfig    config      = UiConfig::New();
  config.SetDefaultStateEffectForInteractive(OverlayEffect::Plain());
  config.Apply();
  if(selfTest)
  {
    return RunComponentChecks(application);
  }

  QueryInterfaceExample example(application);
  application.MainLoop();
  return 0;
}
