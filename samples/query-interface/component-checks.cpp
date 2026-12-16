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

#include "component-checks.h"

#include <cstdio>
#include <stdexcept>
#include <utility>
#include <dali-ui-foundation/public-api/views/interactive-view.h>
#include <dali-ui-foundation/public-api/views/text-controls/label.h>
#include <dali/public-api/object/weak-handle.h>
#include "cards.h"
#include "interfaces/resettable.h"

namespace QueryInterfaceSample
{
using namespace Dali;
using namespace Dali::Ui;

namespace
{
void Check(bool condition, const char* message)
{
  if(!condition)
  {
    throw std::runtime_error(message);
  }
}

void CheckCard(View card, const char* initial, const char* changed)
{
  // Keep the card off scene so that only the handles in this test own it.
  WeakHandleBase weak(card);
  auto           surface = InteractiveView::DownCast(card.FindChildByName("CardSurface"));
  auto           value   = Label::DownCast(card.FindChildByName("CardValue"));
  Check(surface && value && value.GetText() == initial, "Unexpected initial card content");

  const auto refs       = card.GetBaseObject().ReferenceCount();
  auto       resettable = QueryInterface<IResettable>(card);
  Check(resettable && card.GetBaseObject().ReferenceCount() == refs + 1, "Query must retain one owner");
  Check(resettable.GetOwner() == card, "Query returned a different owner");
  Check(resettable.As<const IResettable>().Get() == resettable.Get(), "Repeated query changed identity");

  surface.ClickedSignal().Emit(surface, InputEvent::Programmatic());
  Check(value.GetText() == changed, "Click did not change the card");

  auto copy  = resettable;
  auto moved = std::move(copy);
  Check(!copy && moved.Get() == resettable.Get(), "Move lost the interface");
  card.Reset();
  resettable.Reset();
  Check(weak.GetBaseHandle() && moved, "The last InterfacePtr must keep the card alive");
  moved->ResetContent();
  Check(value.GetText() == initial, "ResetContent did not restore the card");
  moved.Reset();
  Check(!weak.GetBaseHandle(), "The last InterfacePtr must release the card");
}

void CheckComponents()
{
  Check(!QueryInterface<IResettable>(BaseHandle{}), "Empty handle returned an interface");
  auto       label = Label::New("Plain label");
  const auto refs  = label.GetBaseObject().ReferenceCount();
  Check(!QueryInterface<IResettable>(label), "Unexpected interface on Label");
  Check(label.GetBaseObject().ReferenceCount() == refs, "Failed query retained the Label");
  CheckCard(CounterCard::New(), "0", "1");
  CheckCard(ColorCard::New(), "Blue", "Coral");
}
} // namespace

int RunComponentChecks(Application& application)
{
  ConnectionTracker tracker;
  int               result = 1;
  application.InitSignal().Connect(&tracker, [&](Application)
  {
    try
    {
      CheckComponents();
      std::puts("QueryInterface self-test passed");
      result = 0;
    }
    catch(const std::exception& error)
    {
      std::fprintf(stderr, "QueryInterface self-test failed: %s\n", error.what());
    }
    application.AddIdle(MakeCallback(&application, &Application::Quit));
  });
  application.MainLoop();
  return result;
}
} // namespace QueryInterfaceSample
