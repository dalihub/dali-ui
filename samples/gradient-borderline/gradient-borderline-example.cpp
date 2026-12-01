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

// EXTERNAL INCLUDES
#include <dali/devel-api/adaptor-framework/application.h>

// INTERNAL INCLUDES
#include <dali-ui-foundation/dali-ui-foundation.h>
#include <dali-ui-foundation/extension-api/view.h>

using namespace Dali;
using namespace Dali::Ui;

namespace
{
enum class GradientKind
{
  LINEAR,
  RADIAL,
  CONIC,
};

struct Card
{
  Label          view;
  ColorVisual    dim;
  Gradient::Base gradient;
};

Gradient::Base CreateGradient(GradientKind kind, Gradient::Units units)
{
  const bool     userSpace = units == Gradient::Units::USER_SPACE;
  Gradient::Base gradient;

  switch(kind)
  {
    case GradientKind::LINEAR:
    {
      gradient = Gradient::Linear(userSpace ? Vector2(-110.0f, 0.0f) : Vector2(-0.5f, 0.0f),
                                  userSpace ? Vector2(110.0f, 0.0f) : Vector2(0.5f, 0.0f));
      break;
    }
    case GradientKind::RADIAL:
    {
      gradient = Gradient::Radial(userSpace ? Vector2(30.0f, -20.0f) : Vector2(-0.1f, 0.1f), userSpace ? 110.0f : 0.55f);
      break;
    }
    case GradientKind::CONIC:
    {
      gradient = Gradient::Conic(userSpace ? Vector2(35.0f, -25.0f) : Vector2(-0.15f, 0.1f), Radian(0.0f));
      break;
    }
  }

  gradient.SetUnits(units);
  gradient.SetSpreadMethod(Gradient::SpreadMethod::REFLECT);
  gradient.SetStopNodes({
    {0.0f, UiColor(0x22D3EE)},
    {0.5f, UiColor(0xA855F7)},
    {1.0f, UiColor(0xFB7185)},
  });
  return gradient;
}

Card CreateCard(const char* title, GradientKind kind, Gradient::Units units, uint32_t row, uint32_t column)
{
  Card card;
  card.view = Label::New(title);
  card.view.SetLayoutParams(GridLayoutParams::New().SetRow(row).SetColumn(column));
  card.gradient = CreateGradient(kind, units);
  card.dim      = ColorVisual::New();
  card.dim.SetColor(UiColor(0x081020).WithAlpha(0.8f));
  card.dim.SetOrigin(VisualOrigin::CENTER);
  card.dim.SetPivot(VisualPivot::CENTER);
  card.dim.SetExtraWidth(-40.0f);
  card.dim.SetExtraHeight(-40.0f);
  card.dim.SetCornerRadius(20.0f);
  card.view.AddVisual(card.dim, Visual::DepthLayer::BACKGROUND);
  card.view.SetTextColor(UiColor(0xFFFFFF));
  card.view.SetHorizontalTextAlignment(Text::Alignment::CENTER);
  card.view.SetVerticalTextAlignment(Text::Alignment::CENTER);
  card.view.SetPadding(Insets(26.0f, 26.0f, 26.0f, 26.0f));
  card.view.SetBorderlineWidth(20.0f);
  card.view.SetBorderlineColor(UiColor(0x000000).WithAlpha(0.0f));
  card.view.SetBorderlineOffset(-1.0f);
  card.view.SetCornerRadius(40.0f);

  Extension::View::SetBorderlineGradient(card.view, card.gradient);
  return card;
}

Label CreateButton(const char* title, uint32_t row, uint32_t column, uint32_t columnSpan = 1u)
{
  Label button = Label::New(title);
  button.SetLayoutParams(GridLayoutParams::New().SetRow(row).SetColumn(column).SetColumnSpan(columnSpan));
  button.SetBackgroundColor(UiColor(0x25324B));
  button.SetTextColor(UiColor(0xFFFFFF));
  button.SetHorizontalTextAlignment(Text::Alignment::CENTER);
  button.SetVerticalTextAlignment(Text::Alignment::CENTER);
  return button;
}
} // unnamed namespace

class GradientBorderlineController : public ConnectionTracker
{
public:
  explicit GradientBorderlineController(Application& application)
  : mApplication(application)
  {
    mApplication.InitSignal().Connect(this, &GradientBorderlineController::OnInit);
  }

private:
  void OnInit(Application application)
  {
    Window window = application.GetWindow();
    window.SetBackgroundColor(UiColor(0x0B1020));

    GridLayout backdrop = GridLayout::New();
    backdrop.SetRequestedWidth(MATCH_PARENT);
    backdrop.SetRequestedHeight(MATCH_PARENT);
    for(uint32_t row = 0u; row < 6u; ++row)
    {
      backdrop.AddRowDefinition(GridLength::Star(1.0f));
    }
    for(uint32_t column = 0u; column < 8u; ++column)
    {
      backdrop.AddColumnDefinition(GridLength::Star(1.0f));
    }
    for(uint32_t row = 0u; row < 6u; ++row)
    {
      for(uint32_t column = 0u; column < 8u; ++column)
      {
        View square = View::New();
        square.SetLayoutParams(GridLayoutParams::New().SetRow(row).SetColumn(column));
        square.SetBackgroundColor(UiColor((row + column) % 2u == 0u ? 0xE5E7EB : 0x334155));
        backdrop.Add(square);
      }
    }

    GridLayout root = GridLayout::New();
    root.SetRequestedWidth(MATCH_PARENT);
    root.SetRequestedHeight(MATCH_PARENT);
    root.SetPadding(Insets(24.0f, 24.0f, 24.0f, 24.0f));
    root.SetRowSpacing(16.0f);
    root.SetColumnSpacing(16.0f);
    root.AddColumnDefinition(GridLength::Star(1.0f));
    root.AddColumnDefinition(GridLength::Star(1.0f));
    root.AddRowDefinition(GridLength::Star(1.0f));
    root.AddRowDefinition(GridLength::Star(1.0f));
    root.AddRowDefinition(GridLength::Star(1.0f));
    root.AddRowDefinition(GridLength::Absolute(54.0f));
    root.AddRowDefinition(GridLength::Absolute(54.0f));

    mCards[0] = CreateCard("Linear / object bounding box", GradientKind::LINEAR, Gradient::Units::OBJECT_BOUNDING_BOX, 0u, 0u);
    mCards[1] = CreateCard("Linear / user space", GradientKind::LINEAR, Gradient::Units::USER_SPACE, 0u, 1u);
    mCards[2] = CreateCard("Radial / object bounding box", GradientKind::RADIAL, Gradient::Units::OBJECT_BOUNDING_BOX, 1u, 0u);
    mCards[3] = CreateCard("Radial / user space", GradientKind::RADIAL, Gradient::Units::USER_SPACE, 1u, 1u);
    mCards[4] = CreateCard("Conic / object bounding box", GradientKind::CONIC, Gradient::Units::OBJECT_BOUNDING_BOX, 2u, 0u);
    mCards[5] = CreateCard("Conic / user space", GradientKind::CONIC, Gradient::Units::USER_SPACE, 2u, 1u);
    for(Card& card : mCards)
    {
      root.Add(card.view);
    }

    mAnimationButton = CreateButton("Pause animation (Space / P)", 3u, 0u, 2u);
    mAnimationButton.AsInteractive().ClickedSignal().Connect(this, [this](View, InputEvent)
    {
      ToggleAnimation();
    });
    root.Add(mAnimationButton);

    mColorMultiplierButton = CreateButton("Apply color multiplier (M)", 4u, 0u);
    mColorMultiplierButton.AsInteractive().ClickedSignal().Connect(this, [this](View, InputEvent)
    {
      ToggleColorMultiplier();
    });
    root.Add(mColorMultiplierButton);

    mDecorationButton = CreateButton("Show background gradient (D)", 4u, 1u);
    mDecorationButton.AsInteractive().ClickedSignal().Connect(this, [this](View, InputEvent)
    {
      ToggleDecorations();
    });
    root.Add(mDecorationButton);

    window.Add(backdrop);
    window.Add(root);
    window.KeyEventSignal().Connect(this, &GradientBorderlineController::OnKeyEvent);
    StartAnimation();
  }

  void OnKeyEvent(Window, KeyEvent event)
  {
    if(event.GetState() != KeyEvent::UP)
    {
      return;
    }

    if(IsKey(event, Dali::DALI_KEY_ESCAPE) || IsKey(event, Dali::DALI_KEY_BACK))
    {
      mApplication.Quit();
      return;
    }

    const Dali::String& keyName = event.GetKeyName();
    if(keyName == "space" || keyName == "Space" || keyName == "p" || keyName == "P")
    {
      ToggleAnimation();
    }
    else if(keyName == "m" || keyName == "M")
    {
      ToggleColorMultiplier();
    }
    else if(keyName == "d" || keyName == "D")
    {
      ToggleDecorations();
    }
  }

  void StartAnimation()
  {
    constexpr float duration = 4.0f;
    mAnimation               = Animation::New(duration);
    for(Card& card : mCards)
    {
      if(mDecorationsVisible)
      {
        ViewAnimationSpec spec = View::NewAnimationSpec();
        Extension::View::BorderlineGradientStartOffset(spec, 1.0f, Duration(duration), AlphaFunction::LINEAR);
        spec.ApplyTo(mAnimation, card.view);
      }
      else
      {
        card.view.Animate(mAnimation).BackgroundGradientStartOffset(1.0f, Duration(duration), AlphaFunction::LINEAR);
      }
    }
    mAnimation.SetLoopCount(Animation::INFINITE_LOOP);
    mAnimation.SetLoopingMode(Animation::AUTO_REVERSE);
    mAnimation.SetEndAction(Animation::DISCARD);
    mAnimation.Play();
    mAnimationPlaying = true;
  }

  void ToggleAnimation()
  {
    if(mAnimationPlaying)
    {
      mAnimation.Pause();
      mAnimationButton.SetText("Resume animation (Space / P)");
    }
    else
    {
      mAnimation.Play();
      mAnimationButton.SetText("Pause animation (Space / P)");
    }
    mAnimationPlaying = !mAnimationPlaying;
  }

  void ToggleColorMultiplier()
  {
    mColorMultiplierEnabled  = !mColorMultiplierEnabled;
    const UiColor multiplier = mColorMultiplierEnabled ? UiColor(0xFFFFFF).WithAlpha(0.45f) : UiColor(0xFFFFFF);
    for(Card& card : mCards)
    {
      card.view.SetColorMultiplier(multiplier);
    }
    mColorMultiplierButton.SetText(mColorMultiplierEnabled ? "Remove color multiplier (M)" : "Apply color multiplier (M)");
  }

  void ToggleDecorations()
  {
    const bool resumeAnimation = mAnimationPlaying;
    mAnimation.Stop();
    mAnimation.Clear();

    mDecorationsVisible = !mDecorationsVisible;
    for(Card& card : mCards)
    {
      if(mDecorationsVisible)
      {
        card.view.ClearBackground();
        card.view.AddVisual(card.dim, Visual::DepthLayer::BACKGROUND);
        Extension::View::SetBorderlineGradient(card.view, card.gradient);
      }
      else
      {
        card.view.RemoveVisual(card.dim);
        Extension::View::SetBorderlineGradient(card.view, Gradient::Base());
        card.view.SetBackgroundGradient(card.gradient);
      }
    }
    mDecorationButton.SetText(mDecorationsVisible ? "Show background gradient (D)" : "Show border + dim (D)");

    StartAnimation();
    if(!resumeAnimation)
    {
      mAnimation.Pause();
      mAnimationPlaying = false;
    }
  }

  Application& mApplication;
  Animation    mAnimation;
  Label        mAnimationButton;
  Label        mColorMultiplierButton;
  Label        mDecorationButton;
  Card         mCards[6];
  bool         mAnimationPlaying{false};
  bool         mColorMultiplierEnabled{false};
  bool         mDecorationsVisible{true};
};

int DALI_EXPORT_API main(int argc, char** argv)
{
  Application application = Application::New(&argc, &argv);
  UiConfig    config      = UiConfig::New();
  config.SetDefaultStateEffectForInteractive(OverlayEffect::Plain());
  config.Apply();

  GradientBorderlineController controller(application);
  application.MainLoop();

  return 0;
}
