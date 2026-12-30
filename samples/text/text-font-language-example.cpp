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
#include <vector>

using namespace Dali;
using namespace Dali::Ui;

namespace
{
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
} // namespace

class FontLanguageExample : public ConnectionTracker
{
public:
  explicit FontLanguageExample(Application& application)
  : mApplication(application)
  {
    mApplication.InitSignal().Connect(this, &FontLanguageExample::OnInit);
  }

private:
  static constexpr std::array<const char*, 4> FONT_FAMILIES{
    "SamsungOneUI_400", "SamsungOneUI_500", "SamsungOneUI_600", "SamsungOneUI_700"};

  StackLayout AddStack(View parent, StackOrientation orientation = StackOrientation::VERTICAL)
  {
    auto stack = StackLayout::New(orientation);
    stack.SetRequestedWidth(MATCH_PARENT);
    stack.SetRequestedHeight(WRAP_CONTENT);
    stack.SetSpacing(8.0f);
    parent.Add(stack);
    return stack;
  }

  Label AddLabel(View parent, const char* text, float size)
  {
    auto label = Label::New(text);
    label.SetRequestedWidth(MATCH_PARENT);
    label.SetRequestedHeight(WRAP_CONTENT);
    label.SetAsyncRendering(false);
    label.SetFontFamily(FONT_FAMILIES[mFontFamilyIndex]);
    label.SetFontSize(size);
    label.SetTextColor(UiColor(0x172033));
    parent.Add(label);
    mLabels.push_back(label);
    return label;
  }

  void AddRow(View parent, const char* language, const std::array<const char*, 2>& lines)
  {
    auto row = AddStack(parent, StackOrientation::HORIZONTAL);
    row.SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f));
    // This row inherits from the window unless it has an explicit locale.
    if(*language)
    {
      row.SetLanguage(language);
    }
    auto caption = AddLabel(row, *language ? language : "System", 16.0f);
    caption.SetRequestedWidth(128.0f);
    caption.SetLayoutParams(StackLayoutParams::New().SetAlignment(LayoutAlignment::CENTER));
    auto text = AddStack(row);
    text.SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f));
    text.SetSpacing(0.0f);
    for(const char* line : lines)
    {
      AddLabel(text, line, 30.0f);
    }
  }

  void OnInit(Application application)
  {
    auto window = application.GetWindow();
    window.SetPositionSize(PositionSize(0, 0, 1240, 720));
    window.SetBackgroundColor(UiColor(0xFFFFFF));
    window.KeyEventSignal().Connect(this, &FontLanguageExample::OnKeyEvent);

    auto root = StackLayout::New(StackOrientation::VERTICAL);
    root.SetRequestedWidth(MATCH_PARENT);
    root.SetRequestedHeight(MATCH_PARENT);
    root.SetPadding(24.0f, 24.0f, 4.0f, 4.0f);
    root.SetSpacing(2.0f);
    // Keep the comparison columns and their locale captions in the same order.
    root.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
    window.Add(root);

    auto title = AddStack(root, StackOrientation::HORIZONTAL);
    AddLabel(title, "Multi-Language", 28.0f).SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f));
    mFamilyLabel = AddLabel(title, FONT_FAMILIES[mFontFamilyIndex], 20.0f);
    mFamilyLabel.SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f));
    auto headings = AddStack(root, StackOrientation::HORIZONTAL);
    AddLabel(headings, "Font fallback - same CJK text", 20.0f).SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f));
    AddLabel(headings, "Cyrillic shaping by language", 20.0f).SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f));

    // Each pair shares a row so the two language lists stay aligned.
    auto comparisons = AddStack(root);
    comparisons.SetSpacing(0.0f);

    // These code points show differences among the regional SamsungOneUI faces.
    const std::array<const char*, 2> CJK{
      u8s(u8"骨 直 令 返 述 葛 曜 遍"),
      u8s(u8"海 房 羽 祈 食 雪 言 龜")};
    // OpenType 'locl' variants used for Cyrillic shaping:
    // Bulgarian: в, г, д, ж, з, и, й, к, л, п, т, ц, ш, щ, ю
    // Serbian and Macedonian: б, г, д, п, т
    const std::array<const char*, 2> CYRILLIC{
      u8s(u8"б в г д ж з и й"),
      u8s(u8"к л п т ц ш щ ю")};
    constexpr std::array<const char*, 6> CJK_LANGUAGES{
      Actor::INHERIT_LANGUAGE, "ko_KR.UTF-8", "ja_JP.UTF-8", "zh_CN.UTF-8", "zh_HK.UTF-8", "zh_TW.UTF-8"};
    constexpr std::array<const char*, 6> CYRILLIC_LANGUAGES{
      Actor::INHERIT_LANGUAGE, "ru_RU.UTF-8", "uk_UA.UTF-8", "bg_BG.UTF-8", "sr_RS.UTF-8", "mk_MK.UTF-8"};
    for(std::size_t i = 0u; i < CJK_LANGUAGES.size(); ++i)
    {
      auto row = AddStack(comparisons, StackOrientation::HORIZONTAL);
      AddRow(row, CJK_LANGUAGES[i], CJK);
      AddRow(row, CYRILLIC_LANGUAGES[i], CYRILLIC);
    }
    AddLabel(root, u8s(u8"← / →  Change font family"), 14.0f);
  }

  void OnKeyEvent(Window, KeyEvent event)
  {
    if(event.GetState() != KeyEvent::DOWN)
    {
      return;
    }
    if(IsKey(event, DALI_KEY_ESCAPE) || IsKey(event, DALI_KEY_BACK))
    {
      mApplication.Quit();
      return;
    }

    if(IsKey(event, DALI_KEY_CURSOR_LEFT))
    {
      mFontFamilyIndex = (mFontFamilyIndex + FONT_FAMILIES.size() - 1u) % FONT_FAMILIES.size();
    }
    else if(IsKey(event, DALI_KEY_CURSOR_RIGHT))
    {
      mFontFamilyIndex = (mFontFamilyIndex + 1u) % FONT_FAMILIES.size();
    }
    else
    {
      return;
    }

    const char* family = FONT_FAMILIES[mFontFamilyIndex];
    for(auto& label : mLabels)
    {
      label.SetFontFamily(family);
    }
    mFamilyLabel.SetText(family);
  }

  Application&       mApplication;
  std::vector<Label> mLabels;
  Label              mFamilyLabel;
  std::size_t        mFontFamilyIndex{0u};
};

int main(int argc, char** argv)
{
  Application         application = Application::New(&argc, &argv);
  FontLanguageExample example(application);
  application.MainLoop();
  return 0;
}
