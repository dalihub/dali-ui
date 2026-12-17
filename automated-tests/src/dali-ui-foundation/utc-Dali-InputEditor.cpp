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
#include <dali.h>
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/integration-api/adaptor-framework/input-method-context-integ.h>
#include <dali/integration-api/events/key-event-integ.h>
#include <stdlib.h>
#include <iostream>
#include <limits>

// INTERNAL INCLUDES
#include <dali-ui-foundation/dali-ui-foundation.h>
#include <dali-ui-foundation/extension-api/layout-scale-manager.h>
#include <dali-ui-foundation/extension-api/view.h>
#include <dali-ui-foundation/integration-api/text/input-style.h>
#include <dali-ui-foundation/integration-api/text/text-selectable-control-interface.h>
#include <dali-ui-foundation/integration-api/input-editor-impl.h>
#include <dali-ui-foundation/internal/text/replacement/editable-inline-replacement-data.h>
#include <dali-ui-foundation/internal/views/view/view-data-impl.h>
#include <dali-ui-test-suite-utils.h>
#include <test-gesture-generator.h>

using namespace Dali;
using namespace Dali::Ui;

using Dali::Integration::ToStdString;
using Dali::Ui::Extension::LayoutScaleManager;

namespace
{
const char* const PROPERTY_NAME_TEXT                                 = "text";
const char* const PROPERTY_NAME_FONT_FAMILY                          = "fontFamily";
const char* const PROPERTY_NAME_FONT_SIZE                            = "fontSize";
const char* const PROPERTY_NAME_TEXT_COLOR                           = "textColor";
const char* const PROPERTY_NAME_LINE_WRAP_MODE                       = "lineWrapMode";
const char* const PROPERTY_NAME_HORIZONTAL_ALIGNMENT                 = "horizontalAlignment";
const char* const PROPERTY_NAME_VERTICAL_ALIGNMENT                   = "verticalAlignment";
const char* const PROPERTY_NAME_OVERFLOW_MODE                        = "overflowMode";
const char* const PROPERTY_NAME_LINE_HEIGHT                          = "lineHeight";
const char* const PROPERTY_NAME_LINE_HEIGHT_MODE                     = "lineHeightMode";
const char* const PROPERTY_NAME_PLACEHOLDER                          = "placeholder";
const char* const PROPERTY_NAME_PLACEHOLDER_COLOR                    = "placeholderColor";
const char* const PROPERTY_NAME_SHOW_PLACEHOLDER_ON_FOCUS            = "showPlaceholderOnFocus";
const char* const PROPERTY_NAME_CURSOR_WIDTH                         = "cursorWidth";
const char* const PROPERTY_NAME_CURSOR_COLOR                         = "cursorColor";
const char* const PROPERTY_NAME_CURSOR_BLINK_ENABLED                 = "cursorBlinkEnabled";
const char* const PROPERTY_NAME_CURSOR_BLINK_INTERVAL                = "cursorBlinkInterval";
const char* const PROPERTY_NAME_CURSOR_POSITION                      = "cursorPosition";
const char* const PROPERTY_NAME_SELECTION_ENABLED                    = "selectionEnabled";
const char* const PROPERTY_NAME_SELECTION_COLOR                      = "selectionColor";
const char* const PROPERTY_NAME_SELECTED_TEXT                        = "selectedText";
const char* const PROPERTY_NAME_SELECTED_TEXT_START                  = "selectedTextStart";
const char* const PROPERTY_NAME_SELECTED_TEXT_END                    = "selectedTextEnd";
const char* const PROPERTY_NAME_TEXT_HANDLE_ENABLED                  = "textHandleEnabled";
const char* const PROPERTY_NAME_TEXT_HANDLE_COLOR                    = "textHandleColor";
const char* const PROPERTY_NAME_CURSOR_HANDLE_IMAGE                  = "cursorHandleImage";
const char* const PROPERTY_NAME_CURSOR_HANDLE_PRESSED_IMAGE          = "cursorHandlePressedImage";
const char* const PROPERTY_NAME_SELECTION_HANDLE_IMAGE_LEFT          = "selectionHandleImageLeft";
const char* const PROPERTY_NAME_SELECTION_HANDLE_IMAGE_RIGHT         = "selectionHandleImageRight";
const char* const PROPERTY_NAME_SELECTION_HANDLE_PRESSED_IMAGE_LEFT  = "selectionHandlePressedImageLeft";
const char* const PROPERTY_NAME_SELECTION_HANDLE_PRESSED_IMAGE_RIGHT = "selectionHandlePressedImageRight";
const char* const PROPERTY_NAME_MAXIMUM_LENGTH                       = "maximumLength";
const char* const PROPERTY_NAME_EDITABLE                             = "editable";
const char* const PROPERTY_NAME_LAYOUT_DIRECTION_MODE                = "layoutDirectionMode";
const char* const PROPERTY_NAME_FONT_WEIGHT                          = "fontWeight";
const char* const PROPERTY_NAME_FONT_WIDTH                           = "fontWidth";
const char* const PROPERTY_NAME_FONT_SLANT                           = "fontSlant";
const char* const PROPERTY_NAME_TEXT_BACKGROUND_COLOR                = "textBackgroundColor";
const char* const PROPERTY_NAME_MINIMUM_FONT_SIZE_SCALE              = "minimumFontSizeScale";
const char* const PROPERTY_NAME_MAXIMUM_FONT_SIZE_SCALE              = "maximumFontSizeScale";
const char* const PROPERTY_NAME_SYSTEM_FONT_SIZE_SCALE_ENABLED       = "systemFontSizeScaleEnabled";
const char* const PROPERTY_NAME_AUTO_GROW_ENABLED                    = "autoGrowEnabled";
const char* const PROPERTY_NAME_TYPING_TEXT_COLOR                    = "typingTextColor";
const char* const PROPERTY_NAME_TYPING_FONT_FAMILY                   = "typingFontFamily";
const char* const PROPERTY_NAME_TYPING_FONT_SIZE                     = "typingFontSize";
const char* const PROPERTY_NAME_TYPING_FONT_WEIGHT                   = "typingFontWeight";
const char* const PROPERTY_NAME_TYPING_FONT_WIDTH                    = "typingFontWidth";
const char* const PROPERTY_NAME_TYPING_FONT_SLANT                    = "typingFontSlant";

constexpr const char* TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME             = "uTextGradientStartOffset";
constexpr const char* PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME = "uPlaceholderTextGradientStartOffset";
constexpr float       EPSILON                                              = Math::MACHINE_EPSILON_1000;

Gradient::Linear MakeInputEditorGradient(const Vector4& first, const Vector4& second)
{
  Gradient::Linear gradient(Vector2(-0.5f, 0.0f), Vector2(0.5f, 0.0f));
  gradient.SetStopNodes({Gradient::StopNode(0.0f, UiColor(first)), Gradient::StopNode(1.0f, UiColor(second))});
  return gradient;
}

Gradient::Radial MakeInputEditorRadialGradient()
{
  Gradient::Radial gradient(Vector2(16.0f, 20.0f), 28.0f);
  gradient.SetUnits(Gradient::Units::USER_SPACE);
  gradient.SetSpreadMethod(Gradient::SpreadMethod::REPEAT);
  gradient.SetStartOffset(0.125f);
  gradient.SetStopNodes({Gradient::StopNode(0.0f, UiColor(Vector4(1.0f, 0.0f, 0.0f, 0.0f))),
                         Gradient::StopNode(0.5f, UiColor(Color::GREEN)),
                         Gradient::StopNode(1.0f, UiColor(Color::BLUE))});
  return gradient;
}

Gradient::Conic MakeInputEditorConicGradient()
{
  Gradient::Conic gradient(Vector2(0.25f, 0.75f), Radian(0.75f));
  gradient.SetUnits(Gradient::Units::OBJECT_BOUNDING_BOX);
  gradient.SetSpreadMethod(Gradient::SpreadMethod::REFLECT);
  gradient.SetStartOffset(-0.25f);
  gradient.SetStopNodes({Gradient::StopNode(0.0f, UiColor(Color::CYAN)),
                         Gradient::StopNode(1.0f, UiColor(Vector4(1.0f, 1.0f, 0.0f, 0.35f)))});
  return gradient;
}

void ExpectInputEditorGradient(const Gradient::Base& gradient, const Vector4& first, const Vector4& second)
{
  DALI_TEST_EQUALS(gradient.GetType(), Gradient::Type::LINEAR, TEST_LOCATION);
  const auto linear = Gradient::Linear::DownCast(gradient);
  DALI_TEST_CHECK(linear.GetType() == Gradient::Type::LINEAR);
  DALI_TEST_EQUALS(linear.GetStartPosition(), Vector2(-0.5f, 0.0f), TEST_LOCATION);
  DALI_TEST_EQUALS(linear.GetEndPosition(), Vector2(0.5f, 0.0f), TEST_LOCATION);
  const auto stops = linear.GetStopNodes();
  DALI_TEST_EQUALS(stops.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(stops[0u].GetColor().GetRgba(), first, TEST_LOCATION);
  DALI_TEST_EQUALS(stops[1u].GetColor().GetRgba(), second, TEST_LOCATION);
}

void ExpectInputEditorRadialGradient(const Gradient::Base& gradient)
{
  DALI_TEST_EQUALS(gradient.GetType(), Gradient::Type::RADIAL, TEST_LOCATION);
  const auto radial = Gradient::Radial::DownCast(gradient);
  DALI_TEST_EQUALS(radial.GetUnits(), Gradient::Units::USER_SPACE, TEST_LOCATION);
  DALI_TEST_EQUALS(radial.GetSpreadMethod(), Gradient::SpreadMethod::REPEAT, TEST_LOCATION);
  DALI_TEST_EQUALS(radial.GetStartOffset(), 0.125f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  DALI_TEST_EQUALS(radial.GetCenter(), Vector2(16.0f, 20.0f), TEST_LOCATION);
  DALI_TEST_EQUALS(radial.GetRadius(), 28.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  const auto stops = radial.GetStopNodes();
  DALI_TEST_EQUALS(stops.Count(), 3u, TEST_LOCATION);
  DALI_TEST_EQUALS(stops[0u].GetColor().GetRgba(), Vector4(1.0f, 0.0f, 0.0f, 0.0f), TEST_LOCATION);
}

void ExpectInputEditorConicGradient(const Gradient::Base& gradient)
{
  DALI_TEST_EQUALS(gradient.GetType(), Gradient::Type::CONIC, TEST_LOCATION);
  const auto conic = Gradient::Conic::DownCast(gradient);
  DALI_TEST_EQUALS(conic.GetUnits(), Gradient::Units::OBJECT_BOUNDING_BOX, TEST_LOCATION);
  DALI_TEST_EQUALS(conic.GetSpreadMethod(), Gradient::SpreadMethod::REFLECT, TEST_LOCATION);
  DALI_TEST_EQUALS(conic.GetStartOffset(), -0.25f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  DALI_TEST_EQUALS(conic.GetCenter(), Vector2(0.25f, 0.75f), TEST_LOCATION);
  DALI_TEST_EQUALS(conic.GetStartAngle(), Radian(0.75f), TEST_LOCATION);
  const auto stops = conic.GetStopNodes();
  DALI_TEST_EQUALS(stops.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(stops[1u].GetColor().GetRgba(), Vector4(1.0f, 1.0f, 0.0f, 0.35f), TEST_LOCATION);
}

Actor FindInputEditorTextActor(Actor parent)
{
  for(uint32_t index = 0u; index < parent.GetChildCount(); ++index)
  {
    Actor child = parent.GetChildAt(index);
    if(child.GetRendererCount() > 0u)
    {
      const auto textures = child.GetRendererAt(0u).GetTextures();
      if(textures && textures.GetTextureCount() > 0u && textures.GetTexture(0u))
      {
        // The glyph atlas mesh's parent carries the text scroll offset.
        return parent;
      }
    }
    if(Actor textActor = FindInputEditorTextActor(child))
    {
      return textActor;
    }
  }
  return {};
}

} // namespace

void utc_dali_input_editor_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_input_editor_cleanup(void)
{
  test_return_value = TET_PASS;
}

int UtcDaliInputEditorLanguageLocaleContractP(void)
{
  UiTestApplication application;
  auto              editor = InputEditor::New();
  auto&             impl   = static_cast<Dali::Ui::Integration::InputEditorImpl&>(editor.GetImplementation());
  DevelActor::SetLanguage(editor, "JA_jp.UTF-8");
  DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String("ja-jp"), TEST_LOCATION);
  editor.SetRequestedWidth(300.f);
  editor.SetRequestedHeight(140.f);
  editor.SetText("one\ntwo");
  application.GetScene().Add(editor);
  auto settle = [&]()
  { application.SendNotification(); application.Render(); };
  settle();
  settle();
  unsigned int      layouts = 0u;
  ConnectionTracker tracker;
  editor.LayoutFinishedSignal().Connect(&tracker, [&](View, LayoutRect)
  { ++layouts; });
  DevelActor::SetLanguage(editor, "ja-JP");
  DevelActor::SetLanguage(editor, "ja--JP");
  settle();
  DALI_TEST_EQUALS(layouts, 0u, TEST_LOCATION);
  DevelActor::SetLanguage(editor, "");
  settle();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("one\ntwo"), TEST_LOCATION);
  DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String(""), TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorLanguageLocalePreeditP(void)
{
  UiTestApplication application;
  auto              editor = InputEditor::New();
  editor.SetFocusable(true);
  editor.SetRequestedWidth(300.f);
  editor.SetRequestedHeight(140.f);
  editor.SetText("one\ntwo");
  application.GetScene().Add(editor);
  auto settle = [&]()
  { application.SendNotification(); application.Render(); };
  settle();
  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(editor));
  editor.SetCursorPosition(7u);
  namespace InputMethod = Dali::Integration::InputMethodContext;
  auto context          = editor.GetInputMethodContext();
  auto preedit          = InputMethod::EventData(InputMethod::PRE_EDIT, Dali::String("한"), 0, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, preedit);
  settle();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("one\ntwo한"), TEST_LOCATION);
  unsigned int      textChanges = 0u;
  ConnectionTracker tracker;
  editor.TextChangedSignal().Connect(&tracker, [&](View)
  { ++textChanges; });
  const auto cursor = editor.GetCursorPosition();
  DevelActor::SetLanguage(editor, "ko-KR");
  settle();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("one\ntwo한"), TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetCursorPosition(), cursor, TEST_LOCATION);
  DALI_TEST_EQUALS(textChanges, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(FocusManager::Get().GetCurrentFocusView(), editor, TEST_LOCATION);
  preedit = InputMethod::EventData(InputMethod::PRE_EDIT, Dali::String("한국"), 0, 2);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, preedit);
  settle();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("one\ntwo한국"), TEST_LOCATION);
  auto commit = InputMethod::EventData(InputMethod::COMMIT, Dali::String("한국"), 0, 2);
  textChanges = 0u;
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, commit);
  settle();
  DALI_TEST_EQUALS(textChanges, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("one\ntwo한국"), TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetCursorPosition(), 9u, TEST_LOCATION);
  // Commit notifications are preserved even when there is no text to insert.
  commit      = InputMethod::EventData(InputMethod::COMMIT, Dali::String(), 0, 0);
  textChanges = 0u;
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, commit);
  settle();
  DALI_TEST_EQUALS(textChanges, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("one\ntwo한국"), TEST_LOCATION);
  preedit = InputMethod::EventData(InputMethod::PRE_EDIT, Dali::String("어"), 0, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, preedit);
  settle();
  textChanges = 0u;
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, commit);
  settle();
  DALI_TEST_EQUALS(textChanges, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("one\ntwo한국"), TEST_LOCATION);
  auto surrounding = InputMethod::EventData(InputMethod::GET_SURROUNDING, Dali::String(), 0, 0);
  auto result      = InputMethod::KeyboardEventReceivedSignal(context).Emit(context, surrounding);
  DALI_TEST_EQUALS(result.currentText, Dali::String("one\ntwo한국"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorConstructorP(void)
{
  UiTestApplication application;
  InputEditor inputEditor;
  DALI_TEST_CHECK(!inputEditor);
  END_TEST;
}

int UtcDaliInputEditorNewP(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);
  END_TEST;
}

int UtcDaliInputEditorGetNaturalSizeP(void)
{
  UiTestApplication application;
  InputEditor       inputEditor = InputEditor::New();
  inputEditor.SetText("Natural size");
  const InputEditor constInputEditor(inputEditor);

  const Vector3 naturalSize = constInputEditor.GetNaturalSize();
  DALI_TEST_CHECK(naturalSize.width > 0.0f);
  DALI_TEST_CHECK(naturalSize.height > 0.0f);
  DALI_TEST_EQUALS(naturalSize.depth, 0.0f, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorGetHeightForWidthP(void)
{
  UiTestApplication application;
  InputEditor       inputEditor = InputEditor::New();
  inputEditor.SetText("Height for width");

  DALI_TEST_CHECK(inputEditor.GetHeightForWidth(100.0f) > 0.0f);
  END_TEST;
}

int UtcDaliInputEditorCopyConstructorP(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  InputEditor copy(inputEditor);
  DALI_TEST_CHECK(copy);
  DALI_TEST_CHECK(inputEditor == copy);
  END_TEST;
}

int UtcDaliInputEditorMoveConstructor(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_EQUALS(1, inputEditor.GetBaseObject().ReferenceCount(), TEST_LOCATION);

  InputEditor moved = std::move(inputEditor);
  DALI_TEST_CHECK(moved);
  DALI_TEST_EQUALS(1, moved.GetBaseObject().ReferenceCount(), TEST_LOCATION);
  DALI_TEST_CHECK(!inputEditor);
  END_TEST;
}

int UtcDaliInputEditorAssignmentOperatorP(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  InputEditor copy;
  copy = inputEditor;
  DALI_TEST_CHECK(copy);
  DALI_TEST_CHECK(inputEditor == copy);
  END_TEST;
}

int UtcDaliInputEditorMoveAssignment(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_EQUALS(1, inputEditor.GetBaseObject().ReferenceCount(), TEST_LOCATION);

  InputEditor moved;
  moved = std::move(inputEditor);
  DALI_TEST_CHECK(moved);
  DALI_TEST_EQUALS(1, moved.GetBaseObject().ReferenceCount(), TEST_LOCATION);
  DALI_TEST_CHECK(!inputEditor);
  END_TEST;
}

int UtcDaliInputEditorDownCastP(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  BaseHandle object(inputEditor);
  InputEditor inputEditor2 = InputEditor::DownCast(object);
  InputEditor inputEditor3 = DownCast<InputEditor>(object);
  DALI_TEST_CHECK(inputEditor2);
  DALI_TEST_CHECK(inputEditor3);
  END_TEST;
}

int UtcDaliInputEditorDownCastN(void)
{
  UiTestApplication application;
  BaseHandle unInitializedObject;
  InputEditor inputEditor1 = InputEditor::DownCast(unInitializedObject);
  InputEditor inputEditor2 = DownCast<InputEditor>(unInitializedObject);
  DALI_TEST_CHECK(!inputEditor1);
  DALI_TEST_CHECK(!inputEditor2);
  END_TEST;
}

// Setter, Getter

int UtcDaliInputEditorText(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetText("Hello world");
  DALI_TEST_EQUALS(inputEditor.GetText(), std::string("Hello world"), TEST_LOCATION);

  inputEditor.SetText("Updated text");
  DALI_TEST_EQUALS(inputEditor.GetText(), std::string("Updated text"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorFontFamily(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetFontFamily("Arial");
  DALI_TEST_EQUALS(inputEditor.GetFontFamily(), std::string("Arial"), TEST_LOCATION);

  inputEditor.SetFontFamily("Roboto");
  DALI_TEST_EQUALS(inputEditor.GetFontFamily(), std::string("Roboto"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorFontSize(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetFontSize(20.0f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputEditor.GetFontSize(), 20.0f, TEST_LOCATION);

  inputEditor.SetFontSize(32.5f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputEditor.GetFontSize(), 32.5f, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorTextColor(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  UiColor color(Color::BLUE);
  inputEditor.SetTextColor(color);
  DALI_TEST_EQUALS(inputEditor.GetTextColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  UiColor color2(Color::RED);
  inputEditor.SetTextColor(color2);
  DALI_TEST_EQUALS(inputEditor.GetTextColor().GetRgba(), Color::RED, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorTextStyleNoneP(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  DALI_TEST_CHECK(inputEditor.GetTextUnderline() == Text::Underline::None());
  Text::Underline underline;
  inputEditor.SetTextUnderline(underline);
  DALI_TEST_CHECK(inputEditor.GetTextUnderline() != Text::Underline::None());
  inputEditor.SetTextUnderline(Text::Underline::None());
  DALI_TEST_CHECK(inputEditor.GetTextUnderline() == Text::Underline::None());

  DALI_TEST_CHECK(inputEditor.GetTextShadow() == Text::Shadow::None());
  Text::Shadow zeroOffsetShadow;
  zeroOffsetShadow.SetOffset(Vector2::ZERO);
  inputEditor.SetTextShadow(zeroOffsetShadow);
  DALI_TEST_CHECK(inputEditor.GetTextShadow() != Text::Shadow::None());
  inputEditor.SetTextShadow(Text::Shadow::None());
  DALI_TEST_CHECK(inputEditor.GetTextShadow() == Text::Shadow::None());

  DALI_TEST_CHECK(inputEditor.GetTextOutline() == Text::Outline::None());
  Text::Outline zeroWidthOutline;
  zeroWidthOutline.SetWidth(0.0f);
  inputEditor.SetTextOutline(zeroWidthOutline);
  DALI_TEST_CHECK(inputEditor.GetTextOutline() != Text::Outline::None());
  inputEditor.SetTextOutline(Text::Outline::None());
  DALI_TEST_CHECK(inputEditor.GetTextOutline() == Text::Outline::None());

  DALI_TEST_CHECK(inputEditor.GetTextLineThrough() == Text::LineThrough::None());
  Text::LineThrough lineThrough;
  inputEditor.SetTextLineThrough(lineThrough);
  DALI_TEST_CHECK(inputEditor.GetTextLineThrough() != Text::LineThrough::None());
  inputEditor.SetTextLineThrough(Text::LineThrough::None());
  DALI_TEST_CHECK(inputEditor.GetTextLineThrough() == Text::LineThrough::None());

  END_TEST;
}

int UtcDaliInputEditorLineWrapMode(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetLineWrapMode(Text::LineWrapMode::WORD);
  DALI_TEST_EQUALS(inputEditor.GetLineWrapMode(), Text::LineWrapMode::WORD, TEST_LOCATION);

  inputEditor.SetLineWrapMode(Text::LineWrapMode::CHARACTER);
  DALI_TEST_EQUALS(inputEditor.GetLineWrapMode(), Text::LineWrapMode::CHARACTER, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorHorizontalTextAlignment(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetHorizontalTextAlignment(Text::Alignment::CENTER);
  DALI_TEST_EQUALS(inputEditor.GetHorizontalTextAlignment(), Text::Alignment::CENTER, TEST_LOCATION);

  inputEditor.SetHorizontalTextAlignment(Text::Alignment::END);
  DALI_TEST_EQUALS(inputEditor.GetHorizontalTextAlignment(), Text::Alignment::END, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorVerticalTextAlignment(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetVerticalTextAlignment(Text::Alignment::CENTER);
  DALI_TEST_EQUALS(inputEditor.GetVerticalTextAlignment(), Text::Alignment::CENTER, TEST_LOCATION);

  inputEditor.SetVerticalTextAlignment(Text::Alignment::END);
  DALI_TEST_EQUALS(inputEditor.GetVerticalTextAlignment(), Text::Alignment::END, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorOverflowMode(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetTextOverflowMode(Text::OverflowMode::ELLIPSIS);
  DALI_TEST_EQUALS(inputEditor.GetTextOverflowMode(), Text::OverflowMode::ELLIPSIS, TEST_LOCATION);

  inputEditor.SetTextOverflowMode(Text::OverflowMode::CLIP);
  DALI_TEST_EQUALS(inputEditor.GetTextOverflowMode(), Text::OverflowMode::CLIP, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorLineHeight(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetLineHeight(1.5f);
  DALI_TEST_EQUALS(inputEditor.GetLineHeight(), 1.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  inputEditor.SetLineHeight(24.0f);
  DALI_TEST_EQUALS(inputEditor.GetLineHeight(), 24.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorLineHeightMode(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetLineHeightMode(Text::LineHeightMode::RELATIVE);
  DALI_TEST_EQUALS(inputEditor.GetLineHeightMode(), Text::LineHeightMode::RELATIVE, TEST_LOCATION);

  inputEditor.SetLineHeightMode(Text::LineHeightMode::ABSOLUTE);
  DALI_TEST_EQUALS(inputEditor.GetLineHeightMode(), Text::LineHeightMode::ABSOLUTE, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorPlaceholder(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetPlaceholder("Enter text");
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), std::string("Enter text"), TEST_LOCATION);

  inputEditor.SetPlaceholder("Type here");
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), std::string("Type here"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorPlaceholderColor(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  UiColor color(Color::GRAY);
  inputEditor.SetPlaceholderColor(color);
  DALI_TEST_EQUALS(inputEditor.GetPlaceholderColor().GetRgba(), Color::GRAY, TEST_LOCATION);

  UiColor color2(Color::BLUE);
  inputEditor.SetPlaceholderColor(color2);
  DALI_TEST_EQUALS(inputEditor.GetPlaceholderColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorShowPlaceholderOnFocus(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetShowPlaceholderOnFocus(true);
  DALI_TEST_EQUALS(inputEditor.IsPlaceholderShownOnFocus(), true, TEST_LOCATION);

  inputEditor.SetShowPlaceholderOnFocus(false);
  DALI_TEST_EQUALS(inputEditor.IsPlaceholderShownOnFocus(), false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorCursorWidth(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetCursorWidth(2);
  DALI_TEST_EQUALS(inputEditor.GetCursorWidth(), 2, TEST_LOCATION);

  inputEditor.SetCursorWidth(4);
  DALI_TEST_EQUALS(inputEditor.GetCursorWidth(), 4, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorCursorColor(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  UiColor color(Color::BLUE);
  inputEditor.SetCursorColor(color);
  DALI_TEST_EQUALS(inputEditor.GetCursorColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  UiColor color2(Color::RED);
  inputEditor.SetCursorColor(color2);
  DALI_TEST_EQUALS(inputEditor.GetCursorColor().GetRgba(), Color::RED, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorCursorBlinkEnabled(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetCursorBlinkEnabled(true);
  DALI_TEST_EQUALS(inputEditor.IsCursorBlinkEnabled(), true, TEST_LOCATION);

  inputEditor.SetCursorBlinkEnabled(false);
  DALI_TEST_EQUALS(inputEditor.IsCursorBlinkEnabled(), false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorCursorBlinkInterval(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetCursorBlinkInterval(0.5f);
  DALI_TEST_EQUALS(inputEditor.GetCursorBlinkInterval(), 0.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  inputEditor.SetCursorBlinkInterval(1.0f);
  DALI_TEST_EQUALS(inputEditor.GetCursorBlinkInterval(), 1.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorCursorPosition(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Empty text: cursor position should be clamped to 0.
  inputEditor.SetCursorPosition(5u);
  DALI_TEST_EQUALS(inputEditor.GetCursorPosition(), 0u, TEST_LOCATION);

  Dali::String text = "Hello world";
  inputEditor.SetText(text);

  // Clamp to the end when the requested position exceeds text length.
  inputEditor.SetCursorPosition(50u);
  DALI_TEST_EQUALS(inputEditor.GetCursorPosition(), text.Size(), TEST_LOCATION);

  inputEditor.SetCursorPosition(text.Size());
  DALI_TEST_EQUALS(inputEditor.GetCursorPosition(), text.Size(), TEST_LOCATION);

  inputEditor.SetCursorPosition(5u);
  DALI_TEST_EQUALS(inputEditor.GetCursorPosition(), 5u, TEST_LOCATION);

  inputEditor.SetCursorPosition(0u);
  DALI_TEST_EQUALS(inputEditor.GetCursorPosition(), 0u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorSelectionEnabled(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Default should be true
  DALI_TEST_EQUALS(inputEditor.IsSelectionEnabled(), true, TEST_LOCATION);

  inputEditor.SetSelectionEnabled(false);
  DALI_TEST_EQUALS(inputEditor.IsSelectionEnabled(), false, TEST_LOCATION);

  inputEditor.SetSelectionEnabled(true);
  DALI_TEST_EQUALS(inputEditor.IsSelectionEnabled(), true, TEST_LOCATION);

  // Test setter
  inputEditor.SetSelectionEnabled(false);

  END_TEST;
}

int UtcDaliInputEditorSelectionColor(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  UiColor color(Color::CYAN);
  inputEditor.SetSelectionColor(color);
  DALI_TEST_EQUALS(inputEditor.GetSelectionColor().GetRgba(), Color::CYAN, TEST_LOCATION);

  UiColor color2(Color::MAGENTA);
  inputEditor.SetSelectionColor(color2);
  DALI_TEST_EQUALS(inputEditor.GetSelectionColor().GetRgba(), Color::MAGENTA, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorTextHandle(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Test SetTextHandleEnabled
  inputEditor.SetTextHandleEnabled(true);
  DALI_TEST_EQUALS(inputEditor.IsTextHandleEnabled(), true, TEST_LOCATION);

  inputEditor.SetTextHandleEnabled(false);
  DALI_TEST_EQUALS(inputEditor.IsTextHandleEnabled(), false, TEST_LOCATION);

  // Test setter for SetTextHandleEnabled
  inputEditor.SetTextHandleEnabled(true);

  // Test SetTextHandleColor
  UiColor handleColor(Color::BLUE);
  inputEditor.SetTextHandleColor(handleColor);
  DALI_TEST_EQUALS(inputEditor.GetTextHandleColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  UiColor handleColor2(Color::RED);
  inputEditor.SetTextHandleColor(handleColor2);
  DALI_TEST_EQUALS(inputEditor.GetTextHandleColor().GetRgba(), Color::RED, TEST_LOCATION);

  // Test setter for SetTextHandleColor
  inputEditor.SetTextHandleColor(Color::GREEN);

  END_TEST;
}

int UtcDaliInputEditorHandleImages(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Test cursor handle image
  inputEditor.SetCursorHandleImage("cursor-handle.png");
  DALI_TEST_EQUALS(inputEditor.GetCursorHandleImage(), std::string("cursor-handle.png"), TEST_LOCATION);

  inputEditor.SetCursorHandleImage("cursor-handle-2.png");
  DALI_TEST_EQUALS(inputEditor.GetCursorHandleImage(), std::string("cursor-handle-2.png"), TEST_LOCATION);

  // Test cursor handle pressed image
  inputEditor.SetCursorHandlePressedImage("cursor-handle-pressed.png");
  DALI_TEST_EQUALS(inputEditor.GetCursorHandlePressedImage(), std::string("cursor-handle-pressed.png"), TEST_LOCATION);

  // Test selection handle images
  inputEditor.SetSelectionHandleImageLeft("selection-left.png");
  DALI_TEST_EQUALS(inputEditor.GetSelectionHandleImageLeft(), std::string("selection-left.png"), TEST_LOCATION);

  inputEditor.SetSelectionHandleImageRight("selection-right.png");
  DALI_TEST_EQUALS(inputEditor.GetSelectionHandleImageRight(), std::string("selection-right.png"), TEST_LOCATION);

  inputEditor.SetSelectionHandlePressedImageLeft("selection-left-pressed.png");
  DALI_TEST_EQUALS(inputEditor.GetSelectionHandlePressedImageLeft(), std::string("selection-left-pressed.png"), TEST_LOCATION);

  inputEditor.SetSelectionHandlePressedImageRight("selection-right-pressed.png");
  DALI_TEST_EQUALS(inputEditor.GetSelectionHandlePressedImageRight(), std::string("selection-right-pressed.png"), TEST_LOCATION);

  // Test setter for a couple of setters
  inputEditor.SetCursorHandleImage("new-cursor.png");

  inputEditor.SetSelectionHandleImageLeft("new-left.png");

  END_TEST;
}

int UtcDaliInputEditorMaximumLength(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetMaximumLength(10);
  DALI_TEST_EQUALS(inputEditor.GetMaximumLength(), 10, TEST_LOCATION);

  inputEditor.SetMaximumLength(100);
  DALI_TEST_EQUALS(inputEditor.GetMaximumLength(), 100, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorInputFilter(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  DALI_TEST_CHECK(inputEditor.GetInputFilter() == Text::InputFilter::None());

  Text::InputFilter inputFilter;
  inputFilter.SetAllowPattern("[\\d]");
  inputFilter.SetDenyPattern("[0-5]");
  inputEditor.SetInputFilter(inputFilter);

  Text::InputFilter currentInputFilter = inputEditor.GetInputFilter();
  DALI_TEST_EQUALS(currentInputFilter.GetAllowPattern(), Dali::String("[\\d]"), TEST_LOCATION);
  DALI_TEST_EQUALS(currentInputFilter.GetDenyPattern(), Dali::String("[0-5]"), TEST_LOCATION);
  DALI_TEST_CHECK(currentInputFilter == inputFilter);
  DALI_TEST_CHECK(currentInputFilter != Text::InputFilter::None());

  inputEditor.SetInputFilter(Text::InputFilter::None());
  DALI_TEST_CHECK(inputEditor.GetInputFilter() == Text::InputFilter::None());

  END_TEST;
}

int UtcDaliInputEditorEditable(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Default should be true
  DALI_TEST_CHECK(inputEditor.IsEditable());

  inputEditor.SetEditable(false);
  DALI_TEST_EQUALS(inputEditor.IsEditable(), false, TEST_LOCATION);

  inputEditor.SetEditable(true);
  DALI_TEST_EQUALS(inputEditor.IsEditable(), true, TEST_LOCATION);

  // Test setter
  inputEditor.SetEditable(false);

  END_TEST;
}

int UtcDaliInputEditorLayoutDirectionMode(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
  DALI_TEST_EQUALS(inputEditor.GetLayoutDirectionMode(), Text::LayoutDirectionMode::LOCALE, TEST_LOCATION);

  inputEditor.SetLayoutDirectionMode(Text::LayoutDirectionMode::CONTENTS);
  DALI_TEST_EQUALS(inputEditor.GetLayoutDirectionMode(), Text::LayoutDirectionMode::CONTENTS, TEST_LOCATION);

  END_TEST;
}


int UtcDaliInputEditorSetStyledText(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetStyledText(Text::StyledText::FromMarkup("<color value='red'>Hello</color>"));
  DALI_TEST_EQUALS(inputEditor.GetText(), "Hello", TEST_LOCATION);

  inputEditor.SetStyledText(Text::StyledText::FromMarkup("<annotation style='muted'>Muted</annotation>"));
  DALI_TEST_EQUALS(inputEditor.GetText(), "Muted", TEST_LOCATION);

  Text::StyledTextBuilder builder = Text::StyledTextBuilder::FromMarkup("<annotation style='muted'>Hello</annotation>");
  const uint32_t annotationCount = builder.GetAnnotationCount();
  for(uint32_t annotationIndex = 0u; annotationIndex < annotationCount; ++annotationIndex)
  {
    const Text::AnnotationSpan annotation = builder.GetAnnotationAt(annotationIndex);
    if(annotation.GetKey() == "style" && annotation.GetValue() == "muted")
    {
      builder.SetSpan(Text::ForegroundColorSpan::New(UiColor(0x808080)), builder.GetAnnotationStartIndexAt(annotationIndex), builder.GetAnnotationEndIndexAt(annotationIndex));
    }
  }
  inputEditor.SetStyledText(builder.Build());
  DALI_TEST_EQUALS(inputEditor.GetText(), "Hello", TEST_LOCATION);

  Gradient::Linear editorGradient(Vector2(-0.5f, 0.0f), Vector2(0.5f, 0.0f));
  editorGradient.SetUnits(Gradient::Units::OBJECT_BOUNDING_BOX);
  editorGradient.SetStopNodes({Gradient::StopNode(0.0f, Color::BLUE), Gradient::StopNode(1.0f, Color::MAGENTA)});
  Text::StyledTextBuilder gradientBuilder = Text::StyledTextBuilder::New("Build beautiful interfaces\nwith responsive text effects");
  DALI_TEST_CHECK(gradientBuilder.SetSpan(
    Text::GradientSpan::New(editorGradient, Text::GradientSpan::BoundsMode::SPAN_BOUND), 6u, 15u));
  DALI_TEST_CHECK(gradientBuilder.SetSpan(
    Text::GradientSpan::New(editorGradient, Text::GradientSpan::BoundsMode::SPAN_BOUND), 32u, 42u));
  inputEditor.SetStyledText(gradientBuilder.Build());
  DALI_TEST_EQUALS(inputEditor.GetText(), "Build beautiful interfaces\nwith responsive text effects", TEST_LOCATION);

  Gradient::Linear userSpaceGradient(Vector2(10.0f, 8.0f), Vector2(90.0f, 8.0f));
  userSpaceGradient.SetUnits(Gradient::Units::USER_SPACE);
  userSpaceGradient.SetSpreadMethod(Gradient::SpreadMethod::REPEAT);
  userSpaceGradient.SetStartOffset(-0.125f);
  userSpaceGradient.SetStopNodes({Gradient::StopNode(0.0f, Color::CYAN),
                                  Gradient::StopNode(1.0f, Color::MAGENTA)});
  Text::StyledTextBuilder userSpaceBuilder = Text::StyledTextBuilder::New("USER space editor\nsecond line");
  DALI_TEST_CHECK(userSpaceBuilder.SetSpan(
    Text::GradientSpan::New(userSpaceGradient, Text::GradientSpan::BoundsMode::VIEW_BOUND), 0u, 17u));
  inputEditor.SetStyledText(userSpaceBuilder.Build());
  DALI_TEST_EQUALS(inputEditor.GetText(), "USER space editor\nsecond line", TEST_LOCATION);

  Text::StyledTextBuilder replacementBuilder = Text::StyledTextBuilder::New("AiconB\nsecond line");
  DALI_TEST_CHECK(replacementBuilder.SetSpan(
    Text::GradientSpan::New(userSpaceGradient, Text::GradientSpan::BoundsMode::VIEW_BOUND), 0u, 6u));
  DALI_TEST_CHECK(replacementBuilder.SetSpan(
    Text::ImageSpan::New(Text::ImageAttributes("unused.png", Vector2(32.0f, 24.0f))), 1u, 5u));
  inputEditor.SetStyledText(replacementBuilder.Build());

  inputEditor.SetCursorPosition(3u);
  DALI_TEST_EQUALS(inputEditor.GetCursorPosition(), 1u, TEST_LOCATION);
  inputEditor.SetCursorPosition(5u);
  DALI_TEST_EQUALS(inputEditor.GetCursorPosition(), 5u, TEST_LOCATION);

  uint32_t selectionStart  = 3u;
  uint32_t selectionEnd    = 7u;
  auto&    inputEditorImpl = static_cast<Dali::Ui::Integration::InputEditorImpl&>(inputEditor.GetImplementation());
  inputEditorImpl.SetTextSelectionRange(&selectionStart, &selectionEnd);
  DALI_TEST_EQUALS(inputEditor.GetSelectedTextStart(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(inputEditor.GetSelectedTextEnd(), 7u, TEST_LOCATION);
  DALI_TEST_EQUALS(inputEditor.GetSelectedText(), "iconB\n", TEST_LOCATION);

  inputEditor.SetText("<color value='red'>Hello</color>");
  DALI_TEST_EQUALS(inputEditor.GetText(), "<color value='red'>Hello</color>", TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorFontWeight(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetFontWeight(Text::FontWeight::BOLD);
  DALI_TEST_EQUALS(inputEditor.GetFontWeight(), Text::FontWeight::BOLD, TEST_LOCATION);

  inputEditor.SetFontWeight(Text::FontWeight::LIGHT);
  DALI_TEST_EQUALS(inputEditor.GetFontWeight(), Text::FontWeight::LIGHT, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorFontWidth(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetFontWidth(Text::FontWidth::EXPANDED);
  DALI_TEST_EQUALS(inputEditor.GetFontWidth(), Text::FontWidth::EXPANDED, TEST_LOCATION);

  inputEditor.SetFontWidth(Text::FontWidth::CONDENSED);
  DALI_TEST_EQUALS(inputEditor.GetFontWidth(), Text::FontWidth::CONDENSED, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorFontSlant(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetFontSlant(Text::FontSlant::ITALIC);
  DALI_TEST_EQUALS(inputEditor.GetFontSlant(), Text::FontSlant::ITALIC, TEST_LOCATION);

  inputEditor.SetFontSlant(Text::FontSlant::OBLIQUE);
  DALI_TEST_EQUALS(inputEditor.GetFontSlant(), Text::FontSlant::OBLIQUE, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorTextBackgroundColor(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  UiColor color(Color::YELLOW);
  inputEditor.SetTextBackgroundColor(color);
  DALI_TEST_EQUALS(inputEditor.GetTextBackgroundColor().GetRgba(), Color::YELLOW, TEST_LOCATION);

  UiColor color2(Color::GREEN);
  inputEditor.SetTextBackgroundColor(color2);
  DALI_TEST_EQUALS(inputEditor.GetTextBackgroundColor().GetRgba(), Color::GREEN, TEST_LOCATION);

  // Clear text background color
  inputEditor.ClearTextBackgroundColor();
  DALI_TEST_EQUALS(inputEditor.GetTextBackgroundColor().GetRgba(), Color::TRANSPARENT, TEST_LOCATION);

  // Set again after clear
  inputEditor.SetTextBackgroundColor(Color::BLUE);
  DALI_TEST_EQUALS(inputEditor.GetTextBackgroundColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorMinimumFontSizeScale(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetMinimumFontSizeScale(0.5f);
  DALI_TEST_EQUALS(inputEditor.GetMinimumFontSizeScale(), 0.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  inputEditor.SetMinimumFontSizeScale(0.8f);
  DALI_TEST_EQUALS(inputEditor.GetMinimumFontSizeScale(), 0.8f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorMaximumFontSizeScale(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetMaximumFontSizeScale(2.0f);
  DALI_TEST_EQUALS(inputEditor.GetMaximumFontSizeScale(), 2.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  inputEditor.SetMaximumFontSizeScale(1.5f);
  DALI_TEST_EQUALS(inputEditor.GetMaximumFontSizeScale(), 1.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorSystemFontSizeScaleEnabled(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetSystemFontSizeScaleEnabled(true);
  DALI_TEST_EQUALS(inputEditor.IsSystemFontSizeScaleEnabled(), true, TEST_LOCATION);

  inputEditor.SetSystemFontSizeScaleEnabled(false);
  DALI_TEST_EQUALS(inputEditor.IsSystemFontSizeScaleEnabled(), false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorSetGetAutoGrowEnabled(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Default value should be false
  DALI_TEST_EQUALS(inputEditor.IsAutoGrowEnabled(), false, TEST_LOCATION);

  // Test SetAutoGrowEnabled with true
  inputEditor.SetAutoGrowEnabled(true);
  DALI_TEST_EQUALS(inputEditor.IsAutoGrowEnabled(), true, TEST_LOCATION);

  // Test SetAutoGrowEnabled with false
  inputEditor.SetAutoGrowEnabled(false);
  DALI_TEST_EQUALS(inputEditor.IsAutoGrowEnabled(), false, TEST_LOCATION);

  // Test setter
  inputEditor.SetAutoGrowEnabled(true);

  END_TEST;
}

int UtcDaliInputEditorAutoGrowEnabledProperty(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Default value should be false
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::AUTO_GROW_ENABLED), false, TEST_LOCATION);

  // Test setting via property
  inputEditor.SetProperty(InputEditor::Property::AUTO_GROW_ENABLED, true);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::AUTO_GROW_ENABLED), true, TEST_LOCATION);
  DALI_TEST_EQUALS(inputEditor.IsAutoGrowEnabled(), true, TEST_LOCATION);

  // Test setting via property string name
  inputEditor.SetProperty(PROPERTY_NAME_AUTO_GROW_ENABLED, false);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::AUTO_GROW_ENABLED), false, TEST_LOCATION);
  DALI_TEST_EQUALS(inputEditor.IsAutoGrowEnabled(), false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorTypingTextColor(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  UiColor color(Color::BLUE);
  inputEditor.SetTypingTextColor(color);
  DALI_TEST_EQUALS(inputEditor.GetTypingTextColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  UiColor color2(Color::RED);
  inputEditor.SetTypingTextColor(color2);
  DALI_TEST_EQUALS(inputEditor.GetTypingTextColor().GetRgba(), Color::RED, TEST_LOCATION);

  // Test setter
  inputEditor.SetTypingTextColor(Color::GREEN);
  DALI_TEST_EQUALS(inputEditor.GetTypingTextColor().GetRgba(), Color::GREEN, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorTypingFontFamily(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetTypingFontFamily("Arial");
  DALI_TEST_EQUALS(inputEditor.GetTypingFontFamily(), std::string("Arial"), TEST_LOCATION);

  inputEditor.SetTypingFontFamily("Roboto");
  DALI_TEST_EQUALS(inputEditor.GetTypingFontFamily(), std::string("Roboto"), TEST_LOCATION);

  // Test setter
  inputEditor.SetTypingFontFamily("DejaVu Sans");
  DALI_TEST_EQUALS(inputEditor.GetTypingFontFamily(), std::string("DejaVu Sans"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorTypingFontSize(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetTypingFontSize(20.0f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputEditor.GetTypingFontSize(), 20.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  inputEditor.SetTypingFontSize(32.5f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputEditor.GetTypingFontSize(), 32.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Test setter
  inputEditor.SetTypingFontSize(28.0f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputEditor.GetTypingFontSize(), 28.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorTypingFontWeight(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetTypingFontWeight(Text::FontWeight::BOLD);
  DALI_TEST_EQUALS(inputEditor.GetTypingFontWeight(), Text::FontWeight::BOLD, TEST_LOCATION);

  inputEditor.SetTypingFontWeight(Text::FontWeight::LIGHT);
  DALI_TEST_EQUALS(inputEditor.GetTypingFontWeight(), Text::FontWeight::LIGHT, TEST_LOCATION);

  // Test setter
  inputEditor.SetTypingFontWeight(Text::FontWeight::MEDIUM);
  DALI_TEST_EQUALS(inputEditor.GetTypingFontWeight(), Text::FontWeight::MEDIUM, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorTypingFontWidth(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetTypingFontWidth(Text::FontWidth::EXPANDED);
  DALI_TEST_EQUALS(inputEditor.GetTypingFontWidth(), Text::FontWidth::EXPANDED, TEST_LOCATION);

  inputEditor.SetTypingFontWidth(Text::FontWidth::CONDENSED);
  DALI_TEST_EQUALS(inputEditor.GetTypingFontWidth(), Text::FontWidth::CONDENSED, TEST_LOCATION);

  // Test setter
  inputEditor.SetTypingFontWidth(Text::FontWidth::NORMAL);
  DALI_TEST_EQUALS(inputEditor.GetTypingFontWidth(), Text::FontWidth::NORMAL, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorTypingFontSlant(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  inputEditor.SetTypingFontSlant(Text::FontSlant::ITALIC);
  DALI_TEST_EQUALS(inputEditor.GetTypingFontSlant(), Text::FontSlant::ITALIC, TEST_LOCATION);

  inputEditor.SetTypingFontSlant(Text::FontSlant::OBLIQUE);
  DALI_TEST_EQUALS(inputEditor.GetTypingFontSlant(), Text::FontSlant::OBLIQUE, TEST_LOCATION);

  // Test setter
  inputEditor.SetTypingFontSlant(Text::FontSlant::NORMAL);
  DALI_TEST_EQUALS(inputEditor.GetTypingFontSlant(), Text::FontSlant::NORMAL, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorAdjustedFontSizeScale(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Test clamping to minimum from default scale 1.0
  inputEditor.SetMinimumFontSizeScale(1.2f);
  inputEditor.SetMaximumFontSizeScale(2.0f);
  inputEditor.SetSystemFontSizeScaleEnabled(false);
  DALI_TEST_EQUALS(inputEditor.GetAdjustedFontSizeScale(), 1.2f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Test clamping to maximum from default scale 1.0
  inputEditor.SetMinimumFontSizeScale(0.1f);
  inputEditor.SetMaximumFontSizeScale(0.8f);
  DALI_TEST_EQUALS(inputEditor.GetAdjustedFontSizeScale(), 0.8f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Test normal range with default scale 1.0
  inputEditor.SetMinimumFontSizeScale(0.5f);
  inputEditor.SetMaximumFontSizeScale(2.0f);
  DALI_TEST_EQUALS(inputEditor.GetAdjustedFontSizeScale(), 1.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorFontVariation(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Set via axis API
  Dali::Vector<Text::FontVariation::Axis> axes;
  axes.PushBack(Text::FontVariation::Axis("wght", 700.0f));
  axes.PushBack(Text::FontVariation::Axis("wdth", 90.0f));

  inputEditor.SetFontVariation(axes);

  Dali::Vector<Text::FontVariation::Axis> result = inputEditor.GetFontVariation();

  DALI_TEST_EQUALS(result.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetTag(), Dali::String("wght"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetValue(), 700.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetTag(), Dali::String("wdth"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetValue(), 90.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Set via string API
  inputEditor.SetFontVariation("wght=500,wdth=80");

  result = inputEditor.GetFontVariation();

  DALI_TEST_EQUALS(result.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetTag(), Dali::String("wght"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetValue(), 500.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetTag(), Dali::String("wdth"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetValue(), 80.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Empty string is invalid and should not clear or change the font variation.
  inputEditor.SetFontVariation("");

  result = inputEditor.GetFontVariation();

  DALI_TEST_EQUALS(result.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetTag(), Dali::String("wght"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetValue(), 500.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetTag(), Dali::String("wdth"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetValue(), 80.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Clear via None()
  inputEditor.SetFontVariation(Text::FontVariation::None());

  result = inputEditor.GetFontVariation();
  DALI_TEST_EQUALS(result.Count(), 0u, TEST_LOCATION);

  END_TEST;
}

// Property
int UtcDaliInputEditorGetProperty(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Check Property Indices are correct
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TEXT) == InputEditor::Property::TEXT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_FONT_FAMILY) == InputEditor::Property::FONT_FAMILY);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_FONT_SIZE) == InputEditor::Property::FONT_SIZE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TEXT_COLOR) == InputEditor::Property::TEXT_COLOR);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_LINE_WRAP_MODE) == InputEditor::Property::LINE_WRAP_MODE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_HORIZONTAL_ALIGNMENT) == InputEditor::Property::HORIZONTAL_ALIGNMENT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_VERTICAL_ALIGNMENT) == InputEditor::Property::VERTICAL_ALIGNMENT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_OVERFLOW_MODE) == InputEditor::Property::OVERFLOW_MODE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_LINE_HEIGHT) == InputEditor::Property::LINE_HEIGHT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_LINE_HEIGHT_MODE) == InputEditor::Property::LINE_HEIGHT_MODE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_PLACEHOLDER) == InputEditor::Property::PLACEHOLDER);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_PLACEHOLDER_COLOR) == InputEditor::Property::PLACEHOLDER_COLOR);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SHOW_PLACEHOLDER_ON_FOCUS) == InputEditor::Property::SHOW_PLACEHOLDER_ON_FOCUS);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_CURSOR_WIDTH) == InputEditor::Property::CURSOR_WIDTH);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_CURSOR_COLOR) == InputEditor::Property::CURSOR_COLOR);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_CURSOR_BLINK_ENABLED) == InputEditor::Property::CURSOR_BLINK_ENABLED);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_CURSOR_BLINK_INTERVAL) == InputEditor::Property::CURSOR_BLINK_INTERVAL);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_CURSOR_POSITION) == InputEditor::Property::CURSOR_POSITION);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SELECTION_ENABLED) == InputEditor::Property::SELECTION_ENABLED);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SELECTION_COLOR) == InputEditor::Property::SELECTION_COLOR);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SELECTED_TEXT) == InputEditor::Property::SELECTED_TEXT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SELECTED_TEXT_START) == InputEditor::Property::SELECTED_TEXT_START);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SELECTED_TEXT_END) == InputEditor::Property::SELECTED_TEXT_END);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TEXT_HANDLE_ENABLED) == InputEditor::Property::TEXT_HANDLE_ENABLED);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TEXT_HANDLE_COLOR) == InputEditor::Property::TEXT_HANDLE_COLOR);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_CURSOR_HANDLE_IMAGE) == InputEditor::Property::CURSOR_HANDLE_IMAGE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_CURSOR_HANDLE_PRESSED_IMAGE) == InputEditor::Property::CURSOR_HANDLE_PRESSED_IMAGE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SELECTION_HANDLE_IMAGE_LEFT) == InputEditor::Property::SELECTION_HANDLE_IMAGE_LEFT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SELECTION_HANDLE_IMAGE_RIGHT) == InputEditor::Property::SELECTION_HANDLE_IMAGE_RIGHT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SELECTION_HANDLE_PRESSED_IMAGE_LEFT) == InputEditor::Property::SELECTION_HANDLE_PRESSED_IMAGE_LEFT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SELECTION_HANDLE_PRESSED_IMAGE_RIGHT) == InputEditor::Property::SELECTION_HANDLE_PRESSED_IMAGE_RIGHT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_MAXIMUM_LENGTH) == InputEditor::Property::MAXIMUM_LENGTH);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_EDITABLE) == InputEditor::Property::EDITABLE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_LAYOUT_DIRECTION_MODE) == InputEditor::Property::LAYOUT_DIRECTION_MODE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_FONT_WEIGHT) == InputEditor::Property::FONT_WEIGHT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_FONT_WIDTH) == InputEditor::Property::FONT_WIDTH);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_FONT_SLANT) == InputEditor::Property::FONT_SLANT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TEXT_BACKGROUND_COLOR) == InputEditor::Property::TEXT_BACKGROUND_COLOR);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_MINIMUM_FONT_SIZE_SCALE) == InputEditor::Property::MINIMUM_FONT_SIZE_SCALE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_MAXIMUM_FONT_SIZE_SCALE) == InputEditor::Property::MAXIMUM_FONT_SIZE_SCALE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_SYSTEM_FONT_SIZE_SCALE_ENABLED) == InputEditor::Property::SYSTEM_FONT_SIZE_SCALE_ENABLED);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_AUTO_GROW_ENABLED) == InputEditor::Property::AUTO_GROW_ENABLED);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TYPING_TEXT_COLOR) == InputEditor::Property::TYPING_TEXT_COLOR);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TYPING_FONT_FAMILY) == InputEditor::Property::TYPING_FONT_FAMILY);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TYPING_FONT_SIZE) == InputEditor::Property::TYPING_FONT_SIZE);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TYPING_FONT_WEIGHT) == InputEditor::Property::TYPING_FONT_WEIGHT);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TYPING_FONT_WIDTH) == InputEditor::Property::TYPING_FONT_WIDTH);
  DALI_TEST_CHECK(inputEditor.GetPropertyIndex(PROPERTY_NAME_TYPING_FONT_SLANT) == InputEditor::Property::TYPING_FONT_SLANT);

  END_TEST;
}

int UtcDaliInputEditorSetProperty(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // TEXT
  inputEditor.SetProperty(InputEditor::Property::TEXT, "Hello world");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Dali::String>(InputEditor::Property::TEXT), std::string("Hello world"), TEST_LOCATION);

  // FONT_FAMILY
  inputEditor.SetProperty(InputEditor::Property::FONT_FAMILY, "Arial");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Dali::String>(InputEditor::Property::FONT_FAMILY), std::string("Arial"), TEST_LOCATION);

  // FONT_SIZE
  inputEditor.SetProperty(InputEditor::Property::FONT_SIZE, 20.0f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputEditor.GetProperty<float>(InputEditor::Property::FONT_SIZE), 20.0f, TEST_LOCATION);

  // TEXT_COLOR
  inputEditor.SetProperty(InputEditor::Property::TEXT_COLOR, Color::BLUE);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Vector4>(InputEditor::Property::TEXT_COLOR), Color::BLUE, TEST_LOCATION);

  // LINE_WRAP_MODE
  inputEditor.SetProperty(InputEditor::Property::LINE_WRAP_MODE, Text::LineWrapMode::WORD);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::LineWrapMode>(InputEditor::Property::LINE_WRAP_MODE), Text::LineWrapMode::WORD, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::LINE_WRAP_MODE, "CHARACTER");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::LineWrapMode>(InputEditor::Property::LINE_WRAP_MODE), Text::LineWrapMode::CHARACTER, TEST_LOCATION);

  // HORIZONTAL_ALIGNMENT
  inputEditor.SetProperty(InputEditor::Property::HORIZONTAL_ALIGNMENT, Text::Alignment::CENTER);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::Alignment>(InputEditor::Property::HORIZONTAL_ALIGNMENT), Text::Alignment::CENTER, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::HORIZONTAL_ALIGNMENT, "END");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::Alignment>(InputEditor::Property::HORIZONTAL_ALIGNMENT), Text::Alignment::END, TEST_LOCATION);

  // VERTICAL_ALIGNMENT
  inputEditor.SetProperty(InputEditor::Property::VERTICAL_ALIGNMENT, Text::Alignment::CENTER);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::Alignment>(InputEditor::Property::VERTICAL_ALIGNMENT), Text::Alignment::CENTER, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::VERTICAL_ALIGNMENT, "END");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::Alignment>(InputEditor::Property::VERTICAL_ALIGNMENT), Text::Alignment::END, TEST_LOCATION);

  // OVERFLOW_MODE
  inputEditor.SetProperty(InputEditor::Property::OVERFLOW_MODE, Text::OverflowMode::ELLIPSIS);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::OverflowMode>(InputEditor::Property::OVERFLOW_MODE), Text::OverflowMode::ELLIPSIS, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::OVERFLOW_MODE, "CLIP");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::OverflowMode>(InputEditor::Property::OVERFLOW_MODE), Text::OverflowMode::CLIP, TEST_LOCATION);

  // LINE_HEIGHT
  inputEditor.SetProperty(InputEditor::Property::LINE_HEIGHT, 1.5f);
  DALI_TEST_EQUALS(inputEditor.GetProperty<float>(InputEditor::Property::LINE_HEIGHT), 1.5f, TEST_LOCATION);

  // LINE_HEIGHT_MODE
  inputEditor.SetProperty(InputEditor::Property::LINE_HEIGHT_MODE, Text::LineHeightMode::ABSOLUTE);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::LineHeightMode>(InputEditor::Property::LINE_HEIGHT_MODE), Text::LineHeightMode::ABSOLUTE, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::LINE_HEIGHT_MODE, "RELATIVE");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::LineHeightMode>(InputEditor::Property::LINE_HEIGHT_MODE), Text::LineHeightMode::RELATIVE, TEST_LOCATION);

  // PLACEHOLDER
  inputEditor.SetProperty(InputEditor::Property::PLACEHOLDER, "Enter text");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Dali::String>(InputEditor::Property::PLACEHOLDER), std::string("Enter text"), TEST_LOCATION);

  // PLACEHOLDER_COLOR
  inputEditor.SetProperty(InputEditor::Property::PLACEHOLDER_COLOR, Color::GRAY);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Vector4>(InputEditor::Property::PLACEHOLDER_COLOR), Color::GRAY, TEST_LOCATION);

  // SHOW_PLACEHOLDER_ON_FOCUS
  inputEditor.SetProperty(InputEditor::Property::SHOW_PLACEHOLDER_ON_FOCUS, true);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::SHOW_PLACEHOLDER_ON_FOCUS), true, TEST_LOCATION);

  // CURSOR_WIDTH
  inputEditor.SetProperty(InputEditor::Property::CURSOR_WIDTH, 2);
  DALI_TEST_EQUALS(inputEditor.GetProperty<int>(InputEditor::Property::CURSOR_WIDTH), 2, TEST_LOCATION);

  // CURSOR_COLOR
  inputEditor.SetProperty(InputEditor::Property::CURSOR_COLOR, Color::BLUE);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Vector4>(InputEditor::Property::CURSOR_COLOR), Color::BLUE, TEST_LOCATION);

  // CURSOR_BLINK_ENABLED
  inputEditor.SetProperty(InputEditor::Property::CURSOR_BLINK_ENABLED, true);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::CURSOR_BLINK_ENABLED), true, TEST_LOCATION);

  // CURSOR_BLINK_INTERVAL
  inputEditor.SetProperty(InputEditor::Property::CURSOR_BLINK_INTERVAL, 0.5f);
  DALI_TEST_EQUALS(inputEditor.GetProperty<float>(InputEditor::Property::CURSOR_BLINK_INTERVAL), 0.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // CURSOR_POSITION
  inputEditor.SetProperty(InputEditor::Property::CURSOR_POSITION, 5);
  DALI_TEST_EQUALS(inputEditor.GetProperty<int>(InputEditor::Property::CURSOR_POSITION), 5, TEST_LOCATION);

  // SELECTION_ENABLED
  inputEditor.SetProperty(InputEditor::Property::SELECTION_ENABLED, false);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::SELECTION_ENABLED), false, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::SELECTION_ENABLED, true);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::SELECTION_ENABLED), true, TEST_LOCATION);

  // SELECTION_COLOR
  inputEditor.SetProperty(InputEditor::Property::SELECTION_COLOR, Color::CYAN);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Vector4>(InputEditor::Property::SELECTION_COLOR), Color::CYAN, TEST_LOCATION);

  // SELECTED_TEXT (read-only)
  // Get selected text returns empty string if no selection
  DALI_TEST_CHECK(inputEditor.GetProperty<Dali::String>(InputEditor::Property::SELECTED_TEXT).Size() >= 0u);

  // SELECTED_TEXT_START (read-only)
  DALI_TEST_CHECK(inputEditor.GetProperty<int>(InputEditor::Property::SELECTED_TEXT_START) >= 0);

  // SELECTED_TEXT_END (read-only)
  DALI_TEST_CHECK(inputEditor.GetProperty<int>(InputEditor::Property::SELECTED_TEXT_END) >= 0);

  // TEXT_HANDLE_ENABLED
  inputEditor.SetProperty(InputEditor::Property::TEXT_HANDLE_ENABLED, true);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::TEXT_HANDLE_ENABLED), true, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::TEXT_HANDLE_ENABLED, false);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::TEXT_HANDLE_ENABLED), false, TEST_LOCATION);

  // TEXT_HANDLE_COLOR
  inputEditor.SetProperty(InputEditor::Property::TEXT_HANDLE_COLOR, Color::BLUE);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Vector4>(InputEditor::Property::TEXT_HANDLE_COLOR), Color::BLUE, TEST_LOCATION);

  // CURSOR_HANDLE_IMAGE
  inputEditor.SetProperty(InputEditor::Property::CURSOR_HANDLE_IMAGE, "cursor-handle.png");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Dali::String>(InputEditor::Property::CURSOR_HANDLE_IMAGE), std::string("cursor-handle.png"), TEST_LOCATION);

  // CURSOR_HANDLE_PRESSED_IMAGE
  inputEditor.SetProperty(InputEditor::Property::CURSOR_HANDLE_PRESSED_IMAGE, "cursor-handle-pressed.png");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Dali::String>(InputEditor::Property::CURSOR_HANDLE_PRESSED_IMAGE), std::string("cursor-handle-pressed.png"), TEST_LOCATION);

  // SELECTION_HANDLE_IMAGE_LEFT
  inputEditor.SetProperty(InputEditor::Property::SELECTION_HANDLE_IMAGE_LEFT, "selection-left.png");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Dali::String>(InputEditor::Property::SELECTION_HANDLE_IMAGE_LEFT), std::string("selection-left.png"), TEST_LOCATION);

  // SELECTION_HANDLE_IMAGE_RIGHT
  inputEditor.SetProperty(InputEditor::Property::SELECTION_HANDLE_IMAGE_RIGHT, "selection-right.png");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Dali::String>(InputEditor::Property::SELECTION_HANDLE_IMAGE_RIGHT), std::string("selection-right.png"), TEST_LOCATION);

  // SELECTION_HANDLE_PRESSED_IMAGE_LEFT
  inputEditor.SetProperty(InputEditor::Property::SELECTION_HANDLE_PRESSED_IMAGE_LEFT, "selection-left-pressed.png");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Dali::String>(InputEditor::Property::SELECTION_HANDLE_PRESSED_IMAGE_LEFT), std::string("selection-left-pressed.png"), TEST_LOCATION);

  // SELECTION_HANDLE_PRESSED_IMAGE_RIGHT
  inputEditor.SetProperty(InputEditor::Property::SELECTION_HANDLE_PRESSED_IMAGE_RIGHT, "selection-right-pressed.png");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Dali::String>(InputEditor::Property::SELECTION_HANDLE_PRESSED_IMAGE_RIGHT), std::string("selection-right-pressed.png"), TEST_LOCATION);

  // MAXIMUM_LENGTH
  inputEditor.SetProperty(InputEditor::Property::MAXIMUM_LENGTH, 50);
  DALI_TEST_EQUALS(inputEditor.GetProperty<int>(InputEditor::Property::MAXIMUM_LENGTH), 50, TEST_LOCATION);

  // EDITABLE
  inputEditor.SetProperty(InputEditor::Property::EDITABLE, false);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::EDITABLE), false, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::EDITABLE, true);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::EDITABLE), true, TEST_LOCATION);

  // LAYOUT_DIRECTION_MODE
  inputEditor.SetProperty(InputEditor::Property::LAYOUT_DIRECTION_MODE, Text::LayoutDirectionMode::LOCALE);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::LayoutDirectionMode>(InputEditor::Property::LAYOUT_DIRECTION_MODE), Text::LayoutDirectionMode::LOCALE, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::LAYOUT_DIRECTION_MODE, "CONTENTS");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::LayoutDirectionMode>(InputEditor::Property::LAYOUT_DIRECTION_MODE), Text::LayoutDirectionMode::CONTENTS, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::LAYOUT_DIRECTION_MODE, "INHERIT");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::LayoutDirectionMode>(InputEditor::Property::LAYOUT_DIRECTION_MODE), Text::LayoutDirectionMode::INHERIT, TEST_LOCATION);

  // FONT_WEIGHT
  inputEditor.SetProperty(InputEditor::Property::FONT_WEIGHT, Text::FontWeight::BOLD);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontWeight>(InputEditor::Property::FONT_WEIGHT), Text::FontWeight::BOLD, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::FONT_WEIGHT, "LIGHT");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontWeight>(InputEditor::Property::FONT_WEIGHT), Text::FontWeight::LIGHT, TEST_LOCATION);

  // FONT_WIDTH
  inputEditor.SetProperty(InputEditor::Property::FONT_WIDTH, Text::FontWidth::EXPANDED);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontWidth>(InputEditor::Property::FONT_WIDTH), Text::FontWidth::EXPANDED, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::FONT_WIDTH, "CONDENSED");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontWidth>(InputEditor::Property::FONT_WIDTH), Text::FontWidth::CONDENSED, TEST_LOCATION);

  // FONT_SLANT
  inputEditor.SetProperty(InputEditor::Property::FONT_SLANT, Text::FontSlant::ITALIC);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontSlant>(InputEditor::Property::FONT_SLANT), Text::FontSlant::ITALIC, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::FONT_SLANT, "OBLIQUE");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontSlant>(InputEditor::Property::FONT_SLANT), Text::FontSlant::OBLIQUE, TEST_LOCATION);

  // TEXT_BACKGROUND_COLOR
  inputEditor.SetProperty(InputEditor::Property::TEXT_BACKGROUND_COLOR, Color::YELLOW);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Vector4>(InputEditor::Property::TEXT_BACKGROUND_COLOR), Color::YELLOW, TEST_LOCATION);

  // MINIMUM_FONT_SIZE_SCALE
  inputEditor.SetProperty(InputEditor::Property::MINIMUM_FONT_SIZE_SCALE, 0.5f);
  DALI_TEST_EQUALS(inputEditor.GetProperty<float>(InputEditor::Property::MINIMUM_FONT_SIZE_SCALE), 0.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // MAXIMUM_FONT_SIZE_SCALE
  inputEditor.SetProperty(InputEditor::Property::MAXIMUM_FONT_SIZE_SCALE, 2.0f);
  DALI_TEST_EQUALS(inputEditor.GetProperty<float>(InputEditor::Property::MAXIMUM_FONT_SIZE_SCALE), 2.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // SYSTEM_FONT_SIZE_SCALE_ENABLED
  inputEditor.SetProperty(InputEditor::Property::SYSTEM_FONT_SIZE_SCALE_ENABLED, true);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::SYSTEM_FONT_SIZE_SCALE_ENABLED), true, TEST_LOCATION);

  // AUTO_GROW_ENABLED
  inputEditor.SetProperty(InputEditor::Property::AUTO_GROW_ENABLED, true);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::AUTO_GROW_ENABLED), true, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::AUTO_GROW_ENABLED, false);
  DALI_TEST_EQUALS(inputEditor.GetProperty<bool>(InputEditor::Property::AUTO_GROW_ENABLED), false, TEST_LOCATION);

  // TYPING_TEXT_COLOR
  inputEditor.SetProperty(InputEditor::Property::TYPING_TEXT_COLOR, Color::BLUE);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Vector4>(InputEditor::Property::TYPING_TEXT_COLOR), Color::BLUE, TEST_LOCATION);

  // TYPING_FONT_FAMILY
  inputEditor.SetProperty(InputEditor::Property::TYPING_FONT_FAMILY, "Arial");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Dali::String>(InputEditor::Property::TYPING_FONT_FAMILY), std::string("Arial"), TEST_LOCATION);

  // TYPING_FONT_SIZE
  inputEditor.SetProperty(InputEditor::Property::TYPING_FONT_SIZE, 20.0f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputEditor.GetProperty<float>(InputEditor::Property::TYPING_FONT_SIZE), 20.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // TYPING_FONT_WEIGHT
  inputEditor.SetProperty(InputEditor::Property::TYPING_FONT_WEIGHT, Text::FontWeight::BOLD);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontWeight>(InputEditor::Property::TYPING_FONT_WEIGHT), Text::FontWeight::BOLD, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::TYPING_FONT_WEIGHT, "LIGHT");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontWeight>(InputEditor::Property::TYPING_FONT_WEIGHT), Text::FontWeight::LIGHT, TEST_LOCATION);

  // TYPING_FONT_WIDTH
  inputEditor.SetProperty(InputEditor::Property::TYPING_FONT_WIDTH, Text::FontWidth::EXPANDED);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontWidth>(InputEditor::Property::TYPING_FONT_WIDTH), Text::FontWidth::EXPANDED, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::TYPING_FONT_WIDTH, "CONDENSED");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontWidth>(InputEditor::Property::TYPING_FONT_WIDTH), Text::FontWidth::CONDENSED, TEST_LOCATION);

  // TYPING_FONT_SLANT
  inputEditor.SetProperty(InputEditor::Property::TYPING_FONT_SLANT, Text::FontSlant::ITALIC);
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontSlant>(InputEditor::Property::TYPING_FONT_SLANT), Text::FontSlant::ITALIC, TEST_LOCATION);

  inputEditor.SetProperty(InputEditor::Property::TYPING_FONT_SLANT, "OBLIQUE");
  DALI_TEST_EQUALS(inputEditor.GetProperty<Text::FontSlant>(InputEditor::Property::TYPING_FONT_SLANT), Text::FontSlant::OBLIQUE, TEST_LOCATION);

  END_TEST;
}

// Localization test helpers for InputEditor
namespace
{

bool InputEditorLocalizationOverride(StringView resourceId, StringView domain, Dali::String& outString)
{
  const std::string rid = ToStdString(resourceId);
  const std::string dom = ToStdString(domain);

  if(rid == "IDS_INPUT_PLACEHOLDER")
  {
    if(dom == "domainA")
    {
      outString = "Placeholder A";
    }
    else if(dom == "domainB")
    {
      outString = "Placeholder B";
    }
    else
    {
      outString = "Placeholder Default";
    }
    return true;
  }

  return false;
}

void CleanupInputEditorLocalization(InputEditor& inputEditor)
{
  inputEditor.ClearTranslatablePlaceholder();
  UiLocalizationManager::Get().ClearLocalizedStringOverride();
  UiLocalizationManager::Get().SetBypassEnabled(false);
  UiLocalizationManager::Get().SetDefaultDomain("");
}

} // anonymous namespace

int UtcDaliInputEditorSetTranslatablePlaceholderDefaultDomainP(void)
{
  TestApplication application;
  InputEditor inputEditor = InputEditor::New();
  application.GetScene().Add(inputEditor);

  UiLocalizationManager locManager = UiLocalizationManager::Get();
  locManager.SetLocalizedStringOverride(&InputEditorLocalizationOverride);

  inputEditor.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER");
  DALI_TEST_EQUALS(inputEditor.GetTranslatablePlaceholder(), "IDS_INPUT_PLACEHOLDER", TEST_LOCATION);
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);

  CleanupInputEditorLocalization(inputEditor);
  END_TEST;
}

int UtcDaliInputEditorSetTranslatablePlaceholderExplicitDomainP(void)
{
  TestApplication application;
  InputEditor inputEditor = InputEditor::New();
  application.GetScene().Add(inputEditor);

  UiLocalizationManager locManager = UiLocalizationManager::Get();
  locManager.SetLocalizedStringOverride(&InputEditorLocalizationOverride);

  inputEditor.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER", "domainA");
  DALI_TEST_EQUALS(inputEditor.GetTranslatablePlaceholder(), "IDS_INPUT_PLACEHOLDER", TEST_LOCATION);
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Placeholder A", TEST_LOCATION);

  // Change default domain - explicit domain binding should remain
  locManager.SetDefaultDomain("domainB");
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Placeholder A", TEST_LOCATION);

  CleanupInputEditorLocalization(inputEditor);
  END_TEST;
}

int UtcDaliInputEditorSetTranslatablePlaceholderDefaultDomainAfterExplicitDomainP(void)
{
  TestApplication application;
  InputEditor inputEditor = InputEditor::New();
  application.GetScene().Add(inputEditor);

  UiLocalizationManager locManager = UiLocalizationManager::Get();
  locManager.SetLocalizedStringOverride(&InputEditorLocalizationOverride);

  // Set default domain to domainB
  locManager.SetDefaultDomain("domainB");

  // First, set with explicit domainA
  inputEditor.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER", "domainA");
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Placeholder A", TEST_LOCATION);

  // Now call SetTranslatablePlaceholder(resourceId) without domain.
  // This should use default domain (domainB), NOT reuse the previous explicit domainA.
  inputEditor.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER");
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Placeholder B", TEST_LOCATION);

  CleanupInputEditorLocalization(inputEditor);
  END_TEST;
}

int UtcDaliInputEditorClearTranslatablePlaceholderP(void)
{
  TestApplication application;
  InputEditor inputEditor = InputEditor::New();
  application.GetScene().Add(inputEditor);

  UiLocalizationManager locManager = UiLocalizationManager::Get();
  locManager.SetLocalizedStringOverride(&InputEditorLocalizationOverride);

  inputEditor.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER");
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);

  inputEditor.ClearTranslatablePlaceholder();
  // Current placeholder value is maintained after clear
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);
  DALI_TEST_EQUALS(inputEditor.GetTranslatablePlaceholder(), Dali::String(), TEST_LOCATION);

  // RefreshBindings should not change the placeholder after clear
  locManager.RefreshBindings();
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);

  CleanupInputEditorLocalization(inputEditor);
  END_TEST;
}

int UtcDaliInputEditorGetInputMethodContextP(void)
{
  UiTestApplication application;
  InputEditor inputEditor = InputEditor::New();
  DALI_TEST_CHECK(inputEditor);

  // Get the InputMethodContext - it should not be empty after control is created
  InputMethodContext context = inputEditor.GetInputMethodContext();
  DALI_TEST_CHECK(context);

  // Calling GetInputMethodContext() twice should return the same context handle
  InputMethodContext context2 = inputEditor.GetInputMethodContext();
  DALI_TEST_CHECK(context2);
  DALI_TEST_CHECK(context == context2);

  END_TEST;
}

int UtcDaliInputEditorSetPlaceholderDoesNotClearTranslatablePlaceholderP(void)
{
  TestApplication application;
  InputEditor inputEditor = InputEditor::New();
  application.GetScene().Add(inputEditor);

  UiLocalizationManager locManager = UiLocalizationManager::Get();
  locManager.SetLocalizedStringOverride(&InputEditorLocalizationOverride);

  inputEditor.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER");
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);

  inputEditor.SetPlaceholder("Manual Placeholder");
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Manual Placeholder", TEST_LOCATION);
  // TranslatablePlaceholder binding is still active
  DALI_TEST_EQUALS(inputEditor.GetTranslatablePlaceholder(), "IDS_INPUT_PLACEHOLDER", TEST_LOCATION);

  // RefreshBindings overwrites Placeholder with localized string
  locManager.RefreshBindings();
  DALI_TEST_EQUALS(inputEditor.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);

  CleanupInputEditorLocalization(inputEditor);
  END_TEST;
}

int UtcDaliInputEditorTextGradientDefaultsP(void)
{
  UiTestApplication application;
  InputEditor      editor = InputEditor::New();

  DALI_TEST_EQUALS(editor.GetTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetPlaceholderTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetTextGradientBoundsMode(), Text::GradientBoundsMode::CONTENT_BOUND, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorTextGradientSetGetCopyAndBoundsP(void)
{
  UiTestApplication application;
  InputEditor      editor = InputEditor::New();

  Gradient::Linear source = MakeInputEditorGradient(Color::RED, Color::BLUE);
  editor.SetTextGradient(source);
  editor.SetTextGradient(source); // Identical authored value is a public no-op.
  ExpectInputEditorGradient(editor.GetTextGradient(), Color::RED, Color::BLUE);

  source.SetStartAndEndPosition(Vector2(10.0f, 20.0f), Vector2(30.0f, 40.0f));
  source.SetStopNodes({Gradient::StopNode(0.0f, UiColor(Color::GREEN)),
                       Gradient::StopNode(1.0f, UiColor(Color::YELLOW))});
  ExpectInputEditorGradient(editor.GetTextGradient(), Color::RED, Color::BLUE);

  editor.SetTextGradientBoundsMode(Text::GradientBoundsMode::VIEW_BOUND);
  DALI_TEST_EQUALS(editor.GetTextGradientBoundsMode(), Text::GradientBoundsMode::VIEW_BOUND, TEST_LOCATION);
  editor.SetTextGradientBoundsMode(Text::GradientBoundsMode::CONTENT_BOUND);
  DALI_TEST_EQUALS(editor.GetTextGradientBoundsMode(), Text::GradientBoundsMode::CONTENT_BOUND, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorTextGradientRadialConicAuthoredP(void)
{
  UiTestApplication application;
  InputEditor      editor = InputEditor::New();

  editor.SetTextGradient(MakeInputEditorRadialGradient());
  ExpectInputEditorRadialGradient(editor.GetTextGradient());

  editor.SetPlaceholderTextGradient(MakeInputEditorConicGradient());
  ExpectInputEditorConicGradient(editor.GetPlaceholderTextGradient());
  END_TEST;
}

int UtcDaliInputEditorTextGradientNormalPlaceholderIndependentP(void)
{
  UiTestApplication application;
  InputEditor      editor = InputEditor::New();

  editor.SetTextGradient(MakeInputEditorGradient(Color::RED, Color::BLUE));
  editor.SetPlaceholderTextGradient(MakeInputEditorGradient(Color::GREEN, Color::YELLOW));
  ExpectInputEditorGradient(editor.GetTextGradient(), Color::RED, Color::BLUE);
  ExpectInputEditorGradient(editor.GetPlaceholderTextGradient(), Color::GREEN, Color::YELLOW);

  editor.SetTextGradient(Gradient::Base::None());
  DALI_TEST_EQUALS(editor.GetTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  ExpectInputEditorGradient(editor.GetPlaceholderTextGradient(), Color::GREEN, Color::YELLOW);

  editor.SetPlaceholderTextGradient(Gradient::Base::None());
  DALI_TEST_EQUALS(editor.GetPlaceholderTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorTextGradientColorFallbackP(void)
{
  UiTestApplication application;
  InputEditor      editor = InputEditor::New();

  editor.SetTextColor(UiColor(Color::RED));
  editor.SetTextGradient(MakeInputEditorGradient(Color::GREEN, Color::YELLOW));
  editor.SetTextColor(UiColor(Color::BLUE));
  DALI_TEST_EQUALS(editor.GetTextGradient().GetType(), Gradient::Type::LINEAR, TEST_LOCATION);
  editor.SetTextGradient(Gradient::Base::None());
  DALI_TEST_EQUALS(editor.GetTextColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  editor.SetPlaceholderColor(UiColor(Color::CYAN));
  editor.SetPlaceholderTextGradient(MakeInputEditorGradient(Color::RED, Color::BLUE));
  editor.SetPlaceholderColor(UiColor(Color::MAGENTA));
  DALI_TEST_EQUALS(editor.GetPlaceholderTextGradient().GetType(), Gradient::Type::LINEAR, TEST_LOCATION);
  editor.SetPlaceholderTextGradient(Gradient::Base::None());
  DALI_TEST_EQUALS(editor.GetPlaceholderColor().GetRgba(), Color::MAGENTA, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorTextGradientRejectInvalidP(void)
{
  UiTestApplication application;
  InputEditor      editor = InputEditor::New();

  Gradient::Linear oneStop(Vector2::ZERO, Vector2::ONE);
  oneStop.SetStopNodes({Gradient::StopNode(0.5f, UiColor(Color::RED))});

  editor.SetTextGradient(MakeInputEditorGradient(Color::RED, Color::BLUE));
  editor.SetTextGradient(oneStop);
  DALI_TEST_EQUALS(editor.GetTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);

  editor.SetPlaceholderTextGradient(MakeInputEditorGradient(Color::GREEN, Color::YELLOW));
  editor.SetPlaceholderTextGradient(oneStop);
  DALI_TEST_EQUALS(editor.GetPlaceholderTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorTextGradientControlLifecycleP(void)
{
  TestApplication application;

  for(uint32_t iteration = 0u; iteration < 6u; ++iteration)
  {
    InputEditor editor = InputEditor::New();
    DALI_TEST_CHECK(editor);
    editor.SetProperty(Actor::Property::SIZE, Vector2(240.0f, 100.0f));
    editor.SetPlaceholder("multiline\nplaceholder");
    editor.SetTextGradient(MakeInputEditorGradient(Color::CYAN, Color::MAGENTA));
    editor.SetPlaceholderTextGradient(MakeInputEditorGradient(Color::GREEN, Color::YELLOW));
    editor.SetTextGradientBoundsMode(Text::GradientBoundsMode::VIEW_BOUND);

    application.GetScene().Add(editor);
    editor.SetText("line one\nline two\nline three\nline four");
    editor.SetText("");
    editor.SetPlaceholderTextGradient(Gradient::Base::None());
    editor.SetTextGradientBoundsMode(Text::GradientBoundsMode::CONTENT_BOUND);
    application.GetScene().Remove(editor);
    editor.Reset();
  }
  END_TEST;
}

int UtcDaliInputEditorTextGradientStartOffsetAnimationP(void)
{
  UiTestApplication application;
  InputEditor     editor = InputEditor::New();

  Animation noGradientAnimation = Animation::New(0.1f);
  editor.Animate(noGradientAnimation)
    .TextGradientStartOffset(0.75f, Duration(0.1f))
    .TextGradientStartOffsetBy(0.1f, Duration(0.1f))
    .PlaceholderTextGradientStartOffset(0.5f, Duration(0.1f))
    .PlaceholderTextGradientStartOffsetBy(0.1f, Duration(0.1f));
  DALI_TEST_EQUALS(editor.GetPropertyIndex(TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), Property::INVALID_INDEX, TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetPropertyIndex(PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), Property::INVALID_INDEX, TEST_LOCATION);

  InputEditorAnimationSpec noGradientSpec = InputEditor::NewAnimationSpec();
  noGradientSpec.TextGradientStartOffset(0.25f, Duration(0.1f))
    .PlaceholderTextGradientStartOffset(0.35f, Duration(0.1f));
  noGradientSpec.ApplyTo(noGradientAnimation, editor);
  DALI_TEST_EQUALS(editor.GetPropertyIndex(TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), Property::INVALID_INDEX, TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetPropertyIndex(PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), Property::INVALID_INDEX, TEST_LOCATION);

  editor.SetTextGradient(MakeInputEditorRadialGradient());
  editor.SetPlaceholderTextGradient(MakeInputEditorConicGradient());

  Animation animation = Animation::New(0.1f);
  application.GetScene().Add(editor);
  application.SendNotification();
  application.Render();
  editor.Animate(animation)
    .TextGradientStartOffset(0.75f, Duration(0.1f))
    .PlaceholderTextGradientStartOffset(0.5f, Duration(0.1f));

  const Property::Index normalIndex = editor.GetPropertyIndex(TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME);
  const Property::Index placeholderIndex = editor.GetPropertyIndex(PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME);
  DALI_TEST_CHECK(normalIndex != Property::INVALID_INDEX);
  DALI_TEST_CHECK(placeholderIndex != Property::INVALID_INDEX);
  DALI_TEST_CHECK(normalIndex != placeholderIndex);
  DALI_TEST_EQUALS(editor.GetProperty<float>(normalIndex), 0.125f, EPSILON, TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetProperty<float>(placeholderIndex), -0.25f, EPSILON, TEST_LOCATION);
  animation.Play();
  application.SendNotification();
  application.Render(50);
  application.SendNotification();
  application.Render(50);
  DALI_TEST_CHECK(editor.GetProperty<float>(placeholderIndex) > -0.25f);
  animation.Stop();
  application.SendNotification();
  application.Render();

  InputEditorAnimationSpec spec = InputEditor::NewAnimationSpec();
  spec.TextGradientStartOffsetBy(0.05f, Duration(0.1f))
    .PlaceholderTextGradientStartOffsetBy(0.05f, Duration(0.1f));
  Animation specAnimation = Animation::New(0.1f);
  spec.ApplyTo(specAnimation, editor);
  DALI_TEST_EQUALS(editor.GetPropertyIndex(TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), normalIndex, TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetPropertyIndex(PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), placeholderIndex, TEST_LOCATION);

  editor.SetTextGradient(Gradient::Base::None());
  editor.SetPlaceholderTextGradient(Gradient::Base::None());

  Animation afterClearAnimation = Animation::New(0.1f);
  editor.Animate(afterClearAnimation)
    .TextGradientStartOffset(0.2f, Duration(0.1f))
    .PlaceholderTextGradientStartOffset(0.3f, Duration(0.1f));
  DALI_TEST_EQUALS(editor.GetPropertyIndex(TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), normalIndex, TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetPropertyIndex(PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), placeholderIndex, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorKeyboardEditingAcrossLinesP(void)
{
  UiTestApplication application;
  InputEditor editor = InputEditor::New();
  editor.SetRequestedWidth(300.0f);
  editor.SetRequestedHeight(140.0f);
  editor.SetFocusable(true);
  editor.SetText("one\ntwo");
  application.GetScene().Add(editor);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(editor));
  editor.SetCursorPosition(4u);
  DALI_TEST_EQUALS(editor.GetCursorPosition(), 4u, TEST_LOCATION);

  Dali::Integration::KeyEvent backspace(
    "BackSpace", "BackSpace", "", DALI_KEY_BACKSPACE, 0, 100u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(backspace);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("onetwo"), TEST_LOCATION);
  DALI_TEST_EQUALS(editor.GetCursorPosition(), 3u, TEST_LOCATION);

  Dali::Integration::KeyEvent typed(
    "z", "z", "Z", 90, 0, 200u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(typed);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("oneZtwo"), TEST_LOCATION);

  Dali::Integration::KeyEvent selectAll(
    "a", "a", "", 38, Dali::KeyEvent::CTRL, 300u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(selectAll);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetSelectedText(), Dali::String("oneZtwo"), TEST_LOCATION);

  Dali::Integration::KeyEvent replace(
    "q", "q", "Q", 24, 0, 400u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(replace);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("Q"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputEditorSelectAndClearMultilineTextP(void)
{
  UiTestApplication application;
  InputEditor editor = InputEditor::New();
  editor.SetFocusable(true);
  editor.SetRequestedWidth(300.0f);
  editor.SetRequestedHeight(140.0f);
  editor.SetText("one\ntwo");
  application.GetScene().Add(editor);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(editor));
  editor.SelectText(2u, 5u);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetSelectedText(), Dali::String("e\nt"), TEST_LOCATION);
  editor.SelectWholeText();
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetSelectedText(), Dali::String("one\ntwo"), TEST_LOCATION);
  editor.ClearSelection();
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetSelectedText(), Dali::String(""), TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorInputMethodPreeditAndSelectionP(void)
{
  UiTestApplication application;
  InputEditor editor = InputEditor::New();
  editor.SetFocusable(true);
  editor.SetRequestedWidth(300.0f);
  editor.SetRequestedHeight(140.0f);
  editor.SetText("one\ntwo");
  application.GetScene().Add(editor);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(editor));
  editor.SetCursorPosition(7u);

  namespace InputMethod = Dali::Integration::InputMethodContext;
  InputMethodContext context = editor.GetInputMethodContext();
  DALI_TEST_CHECK(context);
  auto preedit = InputMethod::EventData(InputMethod::PRE_EDIT, Dali::String("x"), 0, 1);
  auto result = InputMethod::KeyboardEventReceivedSignal(context).Emit(context, preedit);
  DALI_TEST_CHECK(result.update);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("one\ntwox"), TEST_LOCATION);

  preedit = InputMethod::EventData(InputMethod::PRE_EDIT, Dali::String("xy"), 0, 2);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, preedit);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("one\ntwoxy"), TEST_LOCATION);

  auto commit = InputMethod::EventData(InputMethod::COMMIT, Dali::String("Z"), 0, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, commit);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("one\ntwoZ"), TEST_LOCATION);

  auto surrounding = InputMethod::EventData(InputMethod::GET_SURROUNDING, Dali::String(), 0, 0);
  result = InputMethod::KeyboardEventReceivedSignal(context).Emit(context, surrounding);
  DALI_TEST_CHECK(result.update);
  DALI_TEST_EQUALS(result.currentText, Dali::String("one\ntwoZ"), TEST_LOCATION);

  auto selection = InputMethod::EventData(InputMethod::SELECTION_SET, 2, 5);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, selection);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetSelectedText(), Dali::String("e\nt"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorTouchSelectionGesturesP(void)
{
  UiTestApplication application;
  InputEditor editor = InputEditor::New();
  editor.SetText("alpha beta gamma\nsecond line of editable text\nthird line");
  editor.SetRequestedWidth(300.0f);
  editor.SetRequestedHeight(160.0f);
  editor.SetProperty(Actor::Property::PARENT_ORIGIN, ParentOrigin::TOP_LEFT);
  editor.SetProperty(Actor::Property::PIVOT, Pivot::TOP_LEFT);
  application.GetScene().Add(editor);
  application.SendNotification();
  application.Render();

  TestGenerateTap(application, 40.0f, 30.0f, 100u);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(FocusManager::Get().GetCurrentFocusView() == editor);

  TestGenerateTap(application, 40.0f, 30.0f, 300u);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(editor.GetCursorPosition() <= editor.GetText().Size());
  DALI_TEST_CHECK(editor.GetSelectedText().Size() > 0u);

  TestGenerateLongPress(application, 40.0f, 30.0f, 700u);
  application.SendNotification();
  application.Render();
  TestEndLongPress(application, 40.0f, 30.0f, 700u);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(editor.GetText().Size() > 0u);

  editor.SetText("first line\nsecond line\nthird line\nfourth line\nfifth line\nsixth line\nseventh line");
  editor.SetRequestedHeight(60.0f);
  editor.SetCursorPosition(0u);
  // Keep the glyph atlas as the only textured visual in the pan fixture.
  editor.SetTextHandleEnabled(false);
  application.SendNotification();
  application.Render();

  const Actor textActor = FindInputEditorTextActor(editor);
  DALI_TEST_CHECK(textActor);
  DALI_TEST_CHECK(textActor.GetCurrentProperty<float>(Actor::Property::SIZE_HEIGHT) >
                  editor.GetCurrentProperty<float>(Actor::Property::SIZE_HEIGHT));
  const float initialY = textActor.GetCurrentProperty<float>(Actor::Property::POSITION_Y);

  uint32_t panTime = 900u;
  TestStartPan(application, Vector2(40.0f, 45.0f), Vector2(40.0f, 25.0f), panTime);
  TestMovePan(application, Vector2(40.0f, 10.0f), panTime + 16u);
  TestEndPan(application, Vector2(40.0f, 10.0f), panTime + 32u);
  application.SendNotification();
  application.Render();

  const Actor scrolledTextActor = FindInputEditorTextActor(editor);
  DALI_TEST_CHECK(scrolledTextActor);
  DALI_TEST_CHECK(scrolledTextActor.GetCurrentProperty<float>(Actor::Property::POSITION_Y) < initialY);
  END_TEST;
}

int UtcDaliInputEditorSelectionAndInputSignalsP(void)
{
  UiTestApplication application;
  InputEditor control = InputEditor::New();
  control.SetFocusable(true);
  control.SetRequestedWidth(300.0f);
  control.SetRequestedHeight(100.0f);
  application.GetScene().Add(control);
  application.SendNotification();
  application.Render();

  unsigned int textChanged = 0u;
  unsigned int maximumReached = 0u;
  unsigned int inputRejected = 0u;
  unsigned int selectionStarted = 0u;
  unsigned int selectionChanged = 0u;
  unsigned int selectionCleared = 0u;
  control.TextChangedSignal().Connect(&application, [&](View) { ++textChanged; });
  control.MaximumLengthReachedSignal().Connect(&application, [&](View) { ++maximumReached; });
  control.InputRejectedSignal().Connect(&application, [&](View, Text::InputFilter::RejectReason) { ++inputRejected; });
  control.SelectionStartedSignal().Connect(&application, [&](View) { ++selectionStarted; });
  control.SelectionChangedSignal().Connect(&application, [&](View, uint32_t, uint32_t) { ++selectionChanged; });
  control.SelectionClearedSignal().Connect(&application, [&](View) { ++selectionCleared; });

  control.SetText("abc");
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(textChanged > 0u);

  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(control));
  control.SelectText(0u, 2u);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(control.GetSelectedText(), Dali::String("ab"), TEST_LOCATION);
  control.ClearSelection();
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(control.GetSelectedText(), Dali::String(""), TEST_LOCATION);
  DALI_TEST_CHECK(selectionStarted + selectionChanged + selectionCleared > 0u);

  Text::InputFilter filter;
  filter.SetAllowPattern("[a-z]");
  control.SetInputFilter(filter);
  control.SetMaximumLength(3);
  control.SetCursorPosition(3u);
  InputMethodContext context = control.GetInputMethodContext();
  DALI_TEST_CHECK(context);
  namespace InputMethod = Dali::Integration::InputMethodContext;
  auto rejected = InputMethod::EventData(InputMethod::COMMIT, Dali::String("4"), 0, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, rejected);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(control.GetText(), Dali::String("abc"), TEST_LOCATION);
  DALI_TEST_CHECK(inputRejected > 0u);

  auto overflow = InputMethod::EventData(InputMethod::COMMIT, Dali::String("d"), 0, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, overflow);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(control.GetText(), Dali::String("abc"), TEST_LOCATION);
  DALI_TEST_CHECK(maximumReached > 0u);
  FocusManager::Get().ClearFocus();
  END_TEST;
}

int UtcDaliInputEditorLayoutAndTypingStyleAccessorsP(void)
{
  UiTestApplication application;
  InputEditor editor = InputEditor::New();
  editor.SetText("first line\nsecond line");
  editor.SetRequestedWidth(240.0f);
  editor.SetRequestedHeight(120.0f);
  application.GetScene().Add(editor);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(editor.GetLineCount() >= 2);
  DALI_TEST_CHECK(editor.GetLineCount(240.0f) >= 2);
  DALI_TEST_CHECK(editor.CursorPositionChangedSignal().Empty());
  DALI_TEST_CHECK(editor.TypingStyleChangedSignal().Empty());

  auto& impl = static_cast<Dali::Ui::Integration::InputEditorImpl&>(editor.GetImplementation());
  impl.SetFontSizeScale(1.25f);
  DALI_TEST_EQUALS(impl.GetFontSizeScale(), 1.25f, TEST_LOCATION);
  impl.SetLetterSpacing(2.0f);
  DALI_TEST_EQUALS(impl.GetLetterSpacing(), 2.0f, TEST_LOCATION);
  DALI_TEST_CHECK(impl.GetFontSize() > 0.0f);
  END_TEST;
}

int UtcDaliInputEditorClipboardCopyCutPasteP(void)
{
  UiTestApplication application;
  InputEditor editor = InputEditor::New();
  editor.SetFocusable(true);
  editor.SetText("alpha beta");
  editor.SetRequestedWidth(240.0f);
  editor.SetRequestedHeight(80.0f);
  application.GetScene().Add(editor);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(editor));
  auto& impl = static_cast<Dali::Ui::Integration::InputEditorImpl&>(editor.GetImplementation());

  editor.SelectText(0u, 5u);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetSelectedText(), Dali::String("alpha"), TEST_LOCATION);
  DALI_TEST_EQUALS(impl.CopyText(), std::string("alpha"), TEST_LOCATION);
  editor.SelectText(6u, 10u);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetSelectedText(), Dali::String("beta"), TEST_LOCATION);
  DALI_TEST_EQUALS(impl.CutText(), std::string("beta"), TEST_LOCATION);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("alpha "), TEST_LOCATION);

  impl.PasteText();
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(editor.GetText(), Dali::String("alpha beta"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorTypingStyleSelectionAndBackgroundP(void)
{
  UiTestApplication application;
  InputEditor editor = InputEditor::New();
  editor.SetText("sample text");
  editor.SetRequestedWidth(240.0f);
  editor.SetRequestedHeight(100.0f);
  editor.SetBackgroundColor(UiColor(Color::CYAN));
  application.GetScene().Add(editor);
  application.SendNotification();
  application.Render();

  auto& impl = static_cast<Dali::Ui::Integration::InputEditorImpl&>(editor.GetImplementation());
  Vector4 background = Color::TRANSPARENT;
  impl.GetControlBackgroundColor(background);
  DALI_TEST_EQUALS(background, Color::CYAN, TEST_LOCATION);

  int signalCount = 0;
  Text::TypingStyle::Mask observedMask = Text::TypingStyle::NONE;
  editor.TypingStyleChangedSignal().Connect(&application, [&](View, Text::TypingStyle::Mask mask)
  {
    ++signalCount;
    observedMask = mask;
  });
  impl.InputStyleChanged(Dali::Ui::Integration::Text::InputStyle::NONE);
  impl.InputStyleChanged(Dali::Ui::Integration::Text::InputStyle::INPUT_LINE_SPACING);
  DALI_TEST_EQUALS(signalCount, 0, TEST_LOCATION);
  impl.InputStyleChanged(static_cast<Dali::Ui::Integration::Text::InputStyle::Mask>(
    Dali::Ui::Integration::Text::InputStyle::INPUT_COLOR | Dali::Ui::Integration::Text::InputStyle::INPUT_POINT_SIZE | Dali::Ui::Integration::Text::InputStyle::INPUT_FONT_WEIGHT));
  DALI_TEST_EQUALS(signalCount, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(observedMask),
                   static_cast<int>(Text::TypingStyle::TEXT_COLOR | Text::TypingStyle::FONT_SIZE | Text::TypingStyle::FONT_WEIGHT),
                   TEST_LOCATION);

  editor.SelectText(0u, 6u);
  application.SendNotification();
  application.Render();
  const Dali::Ui::Integration::Text::Uint32Pair selection = impl.GetTextSelectionRange();
  DALI_TEST_EQUALS(selection.first, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(selection.second, 6u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputEditorStyledAnchorLookupP(void)
{
  UiTestApplication application;
  InputEditor editor = InputEditor::New();
  editor.SetRequestedWidth(240.0f);
  editor.SetRequestedHeight(80.0f);
  editor.SetStyledText(Text::StyledText::FromMarkup("<a href='help'>Help</a> text"));
  application.GetScene().Add(editor);
  application.SendNotification();
  application.Render();

  auto& impl = static_cast<Dali::Ui::Integration::InputEditorImpl&>(editor.GetImplementation());
  auto& anchorControl = static_cast<Dali::Ui::Integration::Text::AnchorControlInterface&>(impl);
  std::string href;
  DALI_TEST_CHECK(anchorControl.AnchorClicked(1u, href));
  DALI_TEST_EQUALS(href, std::string("help"), TEST_LOCATION);
  DALI_TEST_CHECK(!anchorControl.AnchorClicked(100u, href));
  END_TEST;
}

int UtcDaliInputEditorEditableImeFocusCycleP(void)
{
  UiTestApplication application;
  InputEditor       control = InputEditor::New();
  control.SetFocusable(true);
  control.SetText("aaa");
  control.SetCursorPosition(3u);
  application.GetScene().Add(control);
  application.SendNotification();
  application.Render();

  namespace InputMethod      = Dali::Integration::InputMethodContext;
  InputMethodContext context = control.GetInputMethodContext();
  DALI_TEST_CHECK(context);
  auto manager = FocusManager::Get();
  DALI_TEST_CHECK(manager.SetCurrentFocusView(control));
  DALI_TEST_CHECK(!InputMethod::KeyboardEventReceivedSignal(context).Empty());

  auto commit = InputMethod::EventData(InputMethod::COMMIT, Dali::String("b"), 0, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, commit);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(control.GetText(), Dali::String("aaab"), TEST_LOCATION);
  DALI_TEST_EQUALS(control.GetCursorPosition(), 4u, TEST_LOCATION);

  manager.ClearFocus();
  DALI_TEST_CHECK(InputMethod::KeyboardEventReceivedSignal(context).Empty());
  DALI_TEST_CHECK(manager.SetCurrentFocusView(control));
  DALI_TEST_CHECK(!InputMethod::KeyboardEventReceivedSignal(context).Empty());
  auto surrounding = InputMethod::EventData(InputMethod::GET_SURROUNDING, Dali::String(), 0, 0);
  auto result      = InputMethod::KeyboardEventReceivedSignal(context).Emit(context, surrounding);
  DALI_TEST_CHECK(result.update);
  DALI_TEST_EQUALS(result.currentText, Dali::String("aaab"), TEST_LOCATION);
  DALI_TEST_EQUALS(result.cursorPosition, 4, TEST_LOCATION);
  manager.ClearFocus();
  DALI_TEST_CHECK(InputMethod::KeyboardEventReceivedSignal(context).Empty());
  END_TEST;
}

int UtcDaliInputEditorReadOnlyImeFocusCycleP(void)
{
  UiTestApplication application;
  InputEditor       control = InputEditor::New();
  control.SetFocusable(true);
  control.SetEditable(false);
  control.SetText("aaa");
  application.GetScene().Add(control);
  application.SendNotification();
  application.Render();

  namespace InputMethod      = Dali::Integration::InputMethodContext;
  InputMethodContext context = control.GetInputMethodContext();
  DALI_TEST_CHECK(context);
  auto manager = FocusManager::Get();
  DALI_TEST_CHECK(manager.SetCurrentFocusView(control));
  DALI_TEST_CHECK(InputMethod::KeyboardEventReceivedSignal(context).Empty());
  DALI_TEST_EQUALS(control.GetText(), Dali::String("aaa"), TEST_LOCATION);

  manager.ClearFocus();
  control.SetEditable(true);
  DALI_TEST_CHECK(manager.SetCurrentFocusView(control));
  DALI_TEST_CHECK(!InputMethod::KeyboardEventReceivedSignal(context).Empty());
  DALI_TEST_EQUALS(control.GetText(), Dali::String("aaa"), TEST_LOCATION);
  manager.ClearFocus();
  DALI_TEST_CHECK(InputMethod::KeyboardEventReceivedSignal(context).Empty());
  END_TEST;
}

int UtcDaliInputEditorGetLineCountScalesWidthLimitsP(void)
{
  UiTestApplication application;
  LayoutScaleManager::Get().SetUiScale(2.0f);

  // One-letter words: with any font a line holds about twice as many of them at twice the width.
  const char* text =
    "a b c d e f g h i j k l m n o p q r s t u v w x y z "
    "a b c d e f g h i j k l m n o p q r s t u v w x y z "
    "a b c d e f g h i j k l m n o p q r s t u v w x y z "
    "a b c d e f g h i j k l m n o p q r s t u v w x y z";

  // 300 units are 600 pixels at scale 2; the maximum width of 150 units clamps them to 300 pixels.
  InputEditor editor = InputEditor::New();
  editor.SetText(text);
  editor.SetRequestedWidth(300.0f);
  editor.SetMaximumWidth(150.0f);

  application.GetScene().Add(editor);
  application.SendNotification();
  application.Render();
  application.SendNotification();
  application.Render();

  const float laidOutWidth = editor.GetProperty<float>(Actor::Property::SIZE_WIDTH);
  DALI_TEST_EQUALS(laidOutWidth, 300.0f, 0.01f, TEST_LOCATION);

  // Half the width needs more lines, so a clamp with the unscaled maximum of 150 would show.
  const int halfWidthLineCount = editor.GetLineCount(laidOutWidth * 0.5f);
  const int laidOutLineCount   = editor.GetLineCount(laidOutWidth);
  DALI_TEST_CHECK(halfWidthLineCount > laidOutLineCount);
  // The line count is taken at the laid-out width: the maximum is 150 units x 2.
  DALI_TEST_EQUALS(editor.GetLineCount(), laidOutLineCount, TEST_LOCATION);

  // Until the next layout the editor keeps the width, padding and fonts of its last layout; a new UI
  // scale moves the effective scale at once but must not clamp the laid-out 300 pixels to 150.
  LayoutScaleManager::Get().SetUiScale(1.0f);
  auto& editorImpl = static_cast<Dali::Ui::Integration::InputEditorImpl&>(editor.GetImplementation());
  DALI_TEST_EQUALS(Ui::Extension::View::GetEffectiveLayoutScale(editorImpl), 1.0f, 0.001f, TEST_LOCATION); // The transition is real.
  DALI_TEST_EQUALS(editor.GetProperty<float>(Actor::Property::SIZE_WIDTH), 300.0f, 0.01f, TEST_LOCATION);  // Not laid out again.
  DALI_TEST_EQUALS(editor.GetLineCount(), editor.GetLineCount(laidOutWidth), TEST_LOCATION);

  END_TEST;
}
