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

#include <dali-ui-foundation/dali-ui-foundation.h>
#include <dali/devel-api/adaptor-framework/application.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace Dali;
using namespace Dali::Ui;

namespace
{
constexpr std::array<const char*, 10> PRESETS{
  "ko_KR.UTF-8", "ja_JP.UTF-8", "zh_CN.UTF-8", "zh_TW.UTF-8", "zh_HK.UTF-8",
  "ru_RU.UTF-8", "sr_RS.UTF-8", "ar_SA.UTF-8", "hi_IN.UTF-8", "en_US.UTF-8"};
constexpr std::array<const char*, 4> FONT_FAMILIES{
  "SamsungOneUI_400", "SamsungOneUI_500", "SamsungOneUI_600", "SamsungOneUI_700"};
constexpr std::array<const char*, 4>   TITLES{"A / SYSTEM DEFAULT", "B / EXPLICIT", "C / EXPLICIT", "D / EXPLICIT"};
constexpr std::array<std::uint32_t, 4> ACCENTS{0x33766D, 0x3D64B8, 0x966630, 0x91526F};
constexpr std::array<std::uint32_t, 4> BACKGROUNDS{0xEDF5F2, 0xEEF2FA, 0xFAF3E9, 0xF8EEF3};

#if defined(__cpp_char8_t) && (__cpp_char8_t >= 201811L)
inline const char* u8s(const char8_t* text)
{
  return reinterpret_cast<const char*>(text);
}
#else
inline const char* u8s(const char* text)
{
  return text;
}
#endif

StackLayout AddStack(View parent, const char* name, StackOrientation orientation = StackOrientation::VERTICAL, bool card = false)
{
  auto stack = StackLayout::New(orientation);
  stack.SetName(name);
  stack.SetRequestedWidth(MATCH_PARENT);
  stack.SetRequestedHeight(WRAP_CONTENT);
  stack.SetSpacing(4.0f);
  if(card)
  {
    stack.SetPadding(8.0f, 8.0f, 6.0f, 6.0f);
    stack.SetBackgroundColor(UiColor(0xFFFFFF));
  }
  parent.Add(stack);
  return stack;
}

void FillRemaining(View view)
{
  view.SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f));
}
} // namespace

class LanguagePropagationExample : public ConnectionTracker
{
public:
  explicit LanguagePropagationExample(Application& application)
  : mApplication(application)
  {
    mApplication.InitSignal().Connect(this, &LanguagePropagationExample::OnInit);
  }

private:
  struct Panel
  {
    View        root;
    Label       language;
    std::size_t preset{0u};
  };

  Label AddText(View parent, const char* name, const char* text, float fontSize)
  {
    auto label = Label::New(text);
    label.SetName(name);
    label.SetRequestedWidth(MATCH_PARENT);
    label.SetRequestedHeight(WRAP_CONTENT);
    label.SetAsyncRendering(false);
    label.SetFontFamily(FONT_FAMILIES[mFontFamilyIndex]);
    label.SetFontSize(fontSize);
    label.SetTextColor(UiColor(0x203044));
    label.SetVerticalTextAlignment(Text::Alignment::CENTER);
    parent.Add(label);
    mTextLabels.push_back(label);
    return label;
  }

  void AddButton(View parent, const char* name, const char* caption, std::size_t index, int step)
  {
    auto button = InteractiveView::New();
    button.SetName(name);
    button.SetRequestedWidth(36.0f);
    button.SetRequestedHeight(36.0f);
    button.SetBackgroundColor(UiColor(ACCENTS[index]));
    auto label = AddText(button, "ButtonCaption", caption, 20.0f);
    label.SetRequestedHeight(MATCH_PARENT);
    label.SetHorizontalTextAlignment(Text::Alignment::CENTER);
    label.SetTextColor(UiColor(0xFFFFFF));
    button.ConnectClickedSignal(this, [this, index, step](View, InputEvent)
    {
      mSelectedPanel = index;
      ChangeLanguage(index, step);
      return true;
    });
    parent.Add(button);
  }

  void BuildLanguagePanel(View parent, std::size_t index)
  {
    auto& panel = mPanels[index];
    auto  body  = AddStack(parent, TITLES[index]);
    panel.root  = body;
    body.SetRequestedHeight(MATCH_PARENT);
    FillRemaining(body);
    body.SetBackgroundColor(UiColor(BACKGROUNDS[index]));
    body.SetPadding(12.0f, 12.0f, 10.0f, 10.0f);
    body.SetSpacing(8.0f);
    auto header = AddStack(body, "Header", StackOrientation::HORIZONTAL);
    header.SetMinimumHeight(36.0f);
    auto title = AddText(header, "Title", TITLES[index], 16.0f);
    title.SetTextColor(UiColor(ACCENTS[index]));
    title.SetMultiLine(true);
    FillRemaining(title);
    panel.language = AddText(header, "SelectedLanguage", "", 14.0f);
    panel.language.SetRequestedWidth(WRAP_CONTENT);
    panel.language.SetHorizontalTextAlignment(Text::Alignment::CENTER);
    if(index != 0u)
    {
      AddButton(header, "Previous", "<", index, -1);
      AddButton(header, "Next", ">", index, 1);
    }

    // Keep the language controls visible; smaller windows scroll the examples.
    auto scroll = ScrollView::New();
    scroll.SetName("Examples");
    scroll.SetRequestedWidth(MATCH_PARENT);
    FillRemaining(scroll);
    scroll.SetScrollDirection(ScrollDirection::Vertical);
    body.Add(scroll);
    auto comparisons = StackLayout::New(StackOrientation::VERTICAL);
    comparisons.SetName("Comparisons");
    comparisons.SetRequestedWidth(MATCH_PARENT);
    comparisons.SetSpacing(8.0f);
    scroll.SetContent(comparisons);
    auto cjk = AddStack(comparisons, "CjkCard", StackOrientation::VERTICAL, true);
    AddText(cjk, "CjkHeading", "CJK / REGIONAL GLYPHS", 13.0f);
    AddText(cjk, "CjkText", u8s(u8"骨 直 令 返 述 葛 曜 遍"), 32.0f);
    AddText(cjk, "CjkMoreText", u8s(u8"海 房 羽 祈 食 雪 言 龜"), 32.0f);

    auto lower = AddStack(comparisons, "ScriptComparisons", StackOrientation::HORIZONTAL);
    lower.SetSpacing(8.0f);
    auto cyrillic = AddStack(lower, "CyrillicCard", StackOrientation::VERTICAL, true);
    FillRemaining(cyrillic);
    AddText(cyrillic, "CyrillicHeading", "CYRILLIC / locl", 13.0f);
    AddText(cyrillic, "CyrillicText", u8s(u8"Привет, мир!  бгдпт"), 25.0f).SetMultiLine(true);
    AddText(cyrillic, "WrapHeading", "MIXED / WRAPPING", 13.0f);
    auto mixed = AddText(cyrillic, "MixedText", u8s(u8"DALi UI — 한글 日本語 中文 العربية ABC 123"), 19.0f);
    mixed.SetMultiLine(true);
    mixed.SetLineWrapMode(Text::LineWrapMode::WORD);
    mixed.SetTextOverflowMode(Text::OverflowMode::ELLIPSIS);
    mixed.SetVerticalTextAlignment(Text::Alignment::START);
    mixed.SetMaximumLines(2);

    auto shaping = AddStack(lower, "ShapingCard", StackOrientation::VERTICAL, true);
    FillRemaining(shaping);
    AddText(shaping, "ShapingHeading", "SHAPING / ARABIC + INDIC", 13.0f).SetMultiLine(true);
    AddText(shaping, "ArabicText", u8s(u8"مرحبا بالعالم 123 ABC"), 23.0f).SetMultiLine(true);
    AddText(shaping, "IndicText", u8s(u8"नमस्ते दुनिया"), 24.0f);

    auto footer = AddStack(comparisons, "DirectionComparisons", StackOrientation::HORIZONTAL);
    footer.SetSpacing(8.0f);
    for(unsigned i = 0u; i < 2u; ++i)
    {
      auto column = AddStack(footer, i ? "InheritColumn" : "LocaleColumn");
      FillRemaining(column);
      AddText(column, "DirectionHeading", i ? "INHERIT / ACTOR DIRECTION" : "LOCALE / TEXT LANGUAGE", 13.0f).SetMultiLine(true);
      auto text = AddText(column, i ? "InheritText" : "LocaleText", u8s(u8"العربية ABC 123"), 20.0f);
      text.SetLayoutDirectionMode(i ? Text::LayoutDirectionMode::INHERIT : Text::LayoutDirectionMode::LOCALE);
      text.SetMultiLine(true);
      text.SetHorizontalTextAlignment(Text::Alignment::START);
      text.SetPadding(7.0f, 21.0f, 2.0f, 2.0f);
      text.SetBackgroundColor(UiColor(0xDCE5EE));
    }
  }

  void OnInit(Application application)
  {
    auto window = application.GetWindow();
    window.SetPositionSize(PositionSize(0, 0, 1920, 1080));
    window.SetBackgroundColor(UiColor(0xD5DFE9));
    auto root = StackLayout::New(StackOrientation::VERTICAL);
    root.SetName("RootLayout");
    root.SetRequestedWidth(MATCH_PARENT);
    root.SetRequestedHeight(MATCH_PARENT);
    window.Add(root);
    auto toolbar = AddStack(root, "Toolbar");
    toolbar.SetBackgroundColor(UiColor(0xFFFFFF));
    toolbar.SetPadding(12.0f, 12.0f, 8.0f, 8.0f);
    mStatus = AddText(toolbar, "CurrentSelection", "", 19.0f);
    mStatus.SetMultiLine(true);
    AddText(toolbar, "KeyboardShortcuts", u8s(u8"1/2/3/4: font 400/500/600/700  |  B/C/D: select root  |  Left/Right: language  |  Scroll: examples  |  Esc: exit"), 16.0f).SetMultiLine(true);
    auto panels = AddStack(root, "PanelArea");
    FillRemaining(panels);
    for(std::size_t row = 0u; row < 2u; ++row)
    {
      auto pair = AddStack(panels, row ? "BottomRow" : "TopRow", StackOrientation::HORIZONTAL);
      FillRemaining(pair);
      BuildLanguagePanel(pair, row * 2u);
      BuildLanguagePanel(pair, row * 2u + 1u);
    }
    const std::array<std::size_t, 4> initial{0u, 1u, 0u, 7u};
    for(std::size_t i = 1u; i < mPanels.size(); ++i)
    {
      mPanels[i].preset = initial[i];
      ApplyLanguage(i);
    }
    window.KeyEventSignal().Connect(this, &LanguagePropagationExample::OnKeyEvent);
    mPanels[0].root.LanguageChangedSignal().Connect(this, [this](Actor actor, StringView)
    {
      mPanels[0].language.SetText(actor.GetEffectiveLanguage().CStr());
    });
    mPanels[0].language.SetText(mPanels[0].root.GetEffectiveLanguage().CStr());
  }

  void ApplyLanguage(std::size_t index)
  {
    if(index == 0u)
    {
      return;
    }
    auto& panel = mPanels[index];
    panel.root.SetLanguage(PRESETS[panel.preset]);
    panel.language.SetText(PRESETS[panel.preset]);
    UpdateStatus();
  }

  void ChangeLanguage(std::size_t index, int step)
  {
    if(index == 0u)
    {
      return;
    }
    auto& panel  = mPanels[index];
    panel.preset = (panel.preset + PRESETS.size() + step) % PRESETS.size();
    ApplyLanguage(index);
  }

  void UpdateStatus()
  {
    const std::string status = std::string("Font: ") + FONT_FAMILIES[mFontFamilyIndex] + "  |  Language target: " + TITLES[mSelectedPanel] + " (" + PRESETS[mPanels[mSelectedPanel].preset] + ")";
    mStatus.SetText(status.c_str());
  }

  void ChangeFont(std::size_t index)
  {
    if(mFontFamilyIndex == index)
    {
      return;
    }
    mFontFamilyIndex = index;
    for(auto& text : mTextLabels)
    {
      text.SetFontFamily(FONT_FAMILIES[index]);
    }
    UpdateStatus();
  }

  void OnKeyEvent(Window, KeyEvent event)
  {
    if(event.GetState() != KeyEvent::DOWN)
    {
      return;
    }
    const auto key = event.GetKeyName();
    if(IsKey(event, DALI_KEY_ESCAPE) || IsKey(event, DALI_KEY_BACK))
    {
      mApplication.Quit();
    }
    else if(key == "1" || key == "2" || key == "3" || key == "4")
    {
      ChangeFont(key == "1" ? 0u : key == "2" ? 1u
                                 : key == "3" ? 2u
                                              : 3u);
    }
    else if(key == "b" || key == "B" || key == "c" || key == "C" || key == "d" || key == "D")
    {
      mSelectedPanel = (key == "b" || key == "B") ? 1u : (key == "c" || key == "C") ? 2u
                                                                                    : 3u;
      UpdateStatus();
    }
    else if(IsKey(event, DALI_KEY_CURSOR_LEFT) || key == "Prior" || key == "Page_Up")
    {
      ChangeLanguage(mSelectedPanel, -1);
    }
    else if(IsKey(event, DALI_KEY_CURSOR_RIGHT) || key == "Next" || key == "Page_Down")
    {
      ChangeLanguage(mSelectedPanel, 1);
    }
  }

  Application&         mApplication;
  Label                mStatus;
  std::array<Panel, 4> mPanels;
  std::vector<Label>   mTextLabels;
  std::size_t          mSelectedPanel{1u};
  std::size_t          mFontFamilyIndex{0u};
};

int main(int argc, char** argv)
{
  Application application = Application::New(&argc, &argv);
  UiConfig::New().Apply();
  LanguagePropagationExample example(application);
  application.MainLoop();
  return 0;
}
