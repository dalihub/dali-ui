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

// CLASS HEADER
#include <dali-ui-foundation/internal/controls/text-controls/editable-text-view-accessible.h>

// EXTERNAL INCLUDES
#include <limits>

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/focus-manager/keyinput-focus-manager.h>
#include <dali-ui-foundation/internal/text/text-buffer-wipe.h>

namespace DALI_NAMESPACE::Ui::Internal
{
void EditableTextViewAccessible::InitDefaultFeatures()
{
  TextViewAccessible::InitDefaultFeatures();
  AddFeature<Dali::Accessibility::EditableText>(SharedFromThis());
}

Dali::Integration::Accessibility::States EditableTextViewAccessible::CalculateStates() // LCOV_EXCL_LINE
{
  using Dali::Integration::Accessibility::State; // LCOV_EXCL_LINE

  auto states    = ViewAccessible::CalculateStates();
  auto focusView = Internal::KeyInputFocusManager::Get().GetCurrentFocusView();
  bool editable  = GetTextController()->IsEditable();

  states[State::EDITABLE]  = editable;
  states[State::READ_ONLY] = !editable;
  states[State::FOCUSABLE] = true;
  states[State::FOCUSED]   = (Self() == focusView);
  return states;
}

std::size_t EditableTextViewAccessible::GetCursorOffset() const
{
  return GetTextController()->GetCursorPosition();
}

bool EditableTextViewAccessible::SetCursorOffset(std::size_t offset)
{
  if(offset > GetCharacterCount())
  {
    return false;
  }

  auto controller        = GetTextController();
  auto oldCursorPosition = controller->GetCursorPosition();
  controller->ResetCursorPosition(static_cast<Dali::Ui::Text::CharacterIndex>(offset));
  auto newCursorPosition = controller->GetCursorPosition();
  RequestTextRelayout();
  if(oldCursorPosition != newCursorPosition)
  {
    EmitTextCursorMoved(newCursorPosition);
  }
  return true;
}

bool EditableTextViewAccessible::CopyText(std::size_t startPosition, std::size_t endPosition)
{
  if(IsHiddenInput())
  {
    return false;
  }

  auto        text      = GetWholeText();
  std::size_t utf8Start = 0u;
  std::size_t utf8End   = 0u;
  if(!ConvertToUtf8Range(text, startPosition, endPosition, utf8Start, utf8End))
  {
    return false;
  }

  GetTextController()->CopyStringToClipboard(text.substr(utf8Start, utf8End - utf8Start));
  return true;
}

bool EditableTextViewAccessible::CutText(std::size_t startPosition, std::size_t endPosition)
{
  if(!GetTextController()->IsEditable())
  {
    return false;
  }

  if(!CopyText(startPosition, endPosition))
  {
    return false;
  }
  return DeleteText(startPosition, endPosition);
}

bool EditableTextViewAccessible::DeleteText(std::size_t startPosition, std::size_t endPosition)
{
  auto controller = GetTextController();
  if(!controller->IsEditable() || endPosition <= startPosition ||
     endPosition > std::numeric_limits<Ui::Text::CharacterIndex>::max())
  {
    return false;
  }

  return controller->ReplaceTextRange(static_cast<Ui::Text::CharacterIndex>(startPosition),
                                      static_cast<Ui::Text::CharacterIndex>(endPosition), {});
}

bool EditableTextViewAccessible::InsertText(std::size_t startPosition, std::string text)
{
  auto                     controller = GetTextController();
  Ui::Text::ScopedTextWipe wipeInput(text, controller->RequiresSecureClear());
  if(!controller->IsEditable() || startPosition > std::numeric_limits<Ui::Text::CharacterIndex>::max())
  {
    return false;
  }

  const auto index = static_cast<Ui::Text::CharacterIndex>(startPosition);
  return controller->ReplaceTextRange(index, index, text);
}

bool EditableTextViewAccessible::SetTextContents(std::string newContents)
{
  auto                     controller = GetTextController();
  Ui::Text::ScopedTextWipe wipeInput(newContents, controller->RequiresSecureClear());
  if(!controller->IsEditable())
  {
    return false;
  }

  controller->SetText(newContents);
  return true;
}

bool EditableTextViewAccessible::SupportsSelection() const
{
  return true;
}

} //namespace DALI_NAMESPACE::Ui::Internal
