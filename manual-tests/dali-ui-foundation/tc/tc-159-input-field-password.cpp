/* Copyright (c) 2026 Samsung Electronics Co., Ltd.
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

// INTERNAL INCLUDES
#include <manual-test-case.h>

using namespace Dali;
using namespace Dali::Ui;

namespace
{
const char* GetRoleName(Ui::Accessibility::Role role)
{
  switch(role)
  {
    case Ui::Accessibility::Role::ENTRY:
    {
      return "ENTRY";
    }
    case Ui::Accessibility::Role::PASSWORD_TEXT:
    {
      return "PASSWORD_TEXT";
    }
    default:
    {
      return "OTHER";
    }
  }
}

void AddField(View parent, const char* name, Text::PasswordMode mode, uint32_t duration)
{
  InputField field = InputField::New();
  field.SetAccessibilityName(name);
  field.SetPasswordMaskCharacter('*');
  field.SetPasswordRevealDuration(duration);
  field.SetPasswordMode(mode);
  field.SetRequestedWidth(MATCH_PARENT);
  field.SetRequestedHeight(54.0f);
  field.SetPadding(Insets(12.0f, 12.0f, 0.0f, 0.0f));
  field.SetBackgroundColor(UiColor(0xFFFFFF));
  field.SetBorderlineWidth(1.0f);
  field.SetBorderlineColor(UiColor(0x768399));
  field.SetTextColor(UiColor(0x162338));
  field.SetFontSize(20.0f);
  field.SetVerticalTextAlignment(Text::Alignment::CENTER);

  // Show the role selected by InputField without overriding it or reading the input.
  Dali::String caption(name);
  caption += "   /   ";
  caption += GetRoleName(field.GetAccessibilityRole());
  Label label = Label::New(caption);
  label.SetRequestedWidth(MATCH_PARENT);
  label.SetRequestedHeight(34.0f);
  label.SetMargin(Insets(0.0f, 0.0f, 10.0f, 0.0f));
  label.SetFontSize(15.0f);
  label.SetTextColor(UiColor(0x233954));
  label.SetVerticalTextAlignment(Text::Alignment::CENTER);
  parent.Add(label);
  parent.Add(field);
}
} // namespace

class TcInputFieldPassword : public ManualTest::TestCase
{
public:
  Dali::String GetName() const override
  {
    return "159. InputField Password";
  }

  Dali::String GetDescription() const override
  {
    return "Compare masking, reveal duration and accessibility roles with test input.";
  }

  void OnEnter(View contentArea) override
  {
    StackLayout root = StackLayout::New(StackOrientation::VERTICAL);
    root.SetRequestedWidth(MATCH_PARENT);
    root.SetRequestedHeight(MATCH_PARENT);
    root.SetBackgroundColor(UiColor(0xF1F5FA));
    root.SetPadding(Insets(16.0f, 16.0f, 12.0f, 12.0f));

    Label hint = Label::New("Type abc only. Never enter a real password.");
    hint.SetRequestedWidth(MATCH_PARENT);
    hint.SetRequestedHeight(48.0f);
    hint.SetMultiLine(true);
    hint.SetFontSize(16.0f);
    hint.SetTextColor(UiColor(0x813813));
    root.Add(hint);

    AddField(root, "Plain", Text::PasswordMode::NONE, 0u);
    AddField(root, "Hide all", Text::PasswordMode::HIDE_ALL, 0u);
    AddField(root, "Reveal 1000 ms", Text::PasswordMode::REVEAL_LAST_CHARACTER, 1000u);
    AddField(root, "Reveal 0 ms", Text::PasswordMode::REVEAL_LAST_CHARACTER, 0u);
    contentArea.Add(root);
  }
};

REGISTER_MANUAL_TEST(TcInputFieldPassword)
