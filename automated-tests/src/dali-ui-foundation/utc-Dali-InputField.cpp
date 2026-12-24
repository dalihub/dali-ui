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
#include <dali/integration-api/adaptor-framework/input-method-context-integ.h>
#include <dali/integration-api/events/key-event-integ.h>
#include <stdlib.h>
#include <cmath>
#include <iostream>
#include <limits>

// INTERNAL INCLUDES
#include <dali-ui-foundation/dali-ui-foundation.h>
#include <dali-ui-foundation/integration-api/text/input-style.h>
#include <dali-ui-foundation/integration-api/text/text-selectable-control-interface.h>
#include <dali-ui-foundation/integration-api/input-field-impl.h>
#include <dali-ui-foundation/internal/text/replacement/editable-inline-replacement-data.h>
#include <dali-ui-foundation/internal/views/view/view-data-impl.h>
#include <dali-ui-test-suite-utils.h>
#include <test-gesture-generator.h>

using namespace Dali;
using namespace Dali::Ui;

using Dali::Integration::ToStdString;

namespace
{
const char* const PROPERTY_NAME_TEXT                                 = "text";
const char* const PROPERTY_NAME_FONT_FAMILY                          = "fontFamily";
const char* const PROPERTY_NAME_FONT_SIZE                            = "fontSize";
const char* const PROPERTY_NAME_TEXT_COLOR                           = "textColor";
const char* const PROPERTY_NAME_HORIZONTAL_ALIGNMENT                 = "horizontalAlignment";
const char* const PROPERTY_NAME_VERTICAL_ALIGNMENT                   = "verticalAlignment";
const char* const PROPERTY_NAME_OVERFLOW_MODE                        = "overflowMode";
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
const char* const PROPERTY_NAME_PASSWORD_MODE                        = "passwordMode";
const char* const PROPERTY_NAME_PASSWORD_MASK_CHARACTER              = "passwordMaskCharacter";
const char* const PROPERTY_NAME_PASSWORD_REVEAL_DURATION             = "passwordRevealDuration";
const char* const PROPERTY_NAME_EDITABLE                             = "editable";
const char* const PROPERTY_NAME_LAYOUT_DIRECTION_MODE                = "layoutDirectionMode";
const char* const PROPERTY_NAME_FONT_WEIGHT                          = "fontWeight";
const char* const PROPERTY_NAME_FONT_WIDTH                           = "fontWidth";
const char* const PROPERTY_NAME_FONT_SLANT                           = "fontSlant";
const char* const PROPERTY_NAME_TEXT_BACKGROUND_COLOR                = "textBackgroundColor";
const char* const PROPERTY_NAME_MINIMUM_FONT_SIZE_SCALE              = "minimumFontSizeScale";
const char* const PROPERTY_NAME_MAXIMUM_FONT_SIZE_SCALE              = "maximumFontSizeScale";
const char* const PROPERTY_NAME_SYSTEM_FONT_SIZE_SCALE_ENABLED       = "systemFontSizeScaleEnabled";
const char* const PROPERTY_NAME_TYPING_TEXT_COLOR                    = "typingTextColor";
const char* const PROPERTY_NAME_TYPING_FONT_FAMILY                   = "typingFontFamily";
const char* const PROPERTY_NAME_TYPING_FONT_SIZE                     = "typingFontSize";
const char* const PROPERTY_NAME_TYPING_FONT_WEIGHT                   = "typingFontWeight";
const char* const PROPERTY_NAME_TYPING_FONT_WIDTH                    = "typingFontWidth";
const char* const PROPERTY_NAME_TYPING_FONT_SLANT                    = "typingFontSlant";

constexpr const char* TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME             = "uTextGradientStartOffset";
constexpr const char* PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME = "uPlaceholderTextGradientStartOffset";
constexpr float       EPSILON                                              = Math::MACHINE_EPSILON_1000;

Gradient::Linear MakeInputFieldGradient(const Vector4& first, const Vector4& second)
{
  Gradient::Linear gradient(Vector2(-0.5f, 0.0f), Vector2(0.5f, 0.0f));
  gradient.SetStopNodes({Gradient::StopNode(0.0f, UiColor(first)), Gradient::StopNode(1.0f, UiColor(second))});
  return gradient;
}

Gradient::Radial MakeInputFieldRadialGradient()
{
  Gradient::Radial gradient(Vector2(12.0f, 18.0f), 24.0f);
  gradient.SetUnits(Gradient::Units::USER_SPACE);
  gradient.SetSpreadMethod(Gradient::SpreadMethod::REPEAT);
  gradient.SetStartOffset(0.125f);
  gradient.SetStopNodes({Gradient::StopNode(0.0f, UiColor(Vector4(1.0f, 0.0f, 0.0f, 0.0f))),
                         Gradient::StopNode(0.5f, UiColor(Color::GREEN)),
                         Gradient::StopNode(1.0f, UiColor(Color::BLUE))});
  return gradient;
}

Gradient::Conic MakeInputFieldConicGradient()
{
  Gradient::Conic gradient(Vector2(0.25f, 0.75f), Radian(0.75f));
  gradient.SetUnits(Gradient::Units::OBJECT_BOUNDING_BOX);
  gradient.SetSpreadMethod(Gradient::SpreadMethod::REFLECT);
  gradient.SetStartOffset(-0.25f);
  gradient.SetStopNodes({Gradient::StopNode(0.0f, UiColor(Color::CYAN)),
                         Gradient::StopNode(1.0f, UiColor(Vector4(1.0f, 1.0f, 0.0f, 0.35f)))});
  return gradient;
}

void ExpectInputFieldGradient(const Gradient::Base& gradient, const Vector4& first, const Vector4& second)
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

void ExpectInputFieldRadialGradient(const Gradient::Base& gradient)
{
  DALI_TEST_EQUALS(gradient.GetType(), Gradient::Type::RADIAL, TEST_LOCATION);
  const auto radial = Gradient::Radial::DownCast(gradient);
  DALI_TEST_EQUALS(radial.GetUnits(), Gradient::Units::USER_SPACE, TEST_LOCATION);
  DALI_TEST_EQUALS(radial.GetSpreadMethod(), Gradient::SpreadMethod::REPEAT, TEST_LOCATION);
  DALI_TEST_EQUALS(radial.GetStartOffset(), 0.125f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  DALI_TEST_EQUALS(radial.GetCenter(), Vector2(12.0f, 18.0f), TEST_LOCATION);
  DALI_TEST_EQUALS(radial.GetRadius(), 24.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  const auto stops = radial.GetStopNodes();
  DALI_TEST_EQUALS(stops.Count(), 3u, TEST_LOCATION);
  DALI_TEST_EQUALS(stops[0u].GetColor().GetRgba(), Vector4(1.0f, 0.0f, 0.0f, 0.0f), TEST_LOCATION);
}

void ExpectInputFieldConicGradient(const Gradient::Base& gradient)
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

} // namespace

void utc_dali_input_field_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_input_field_cleanup(void)
{
  test_return_value = TET_PASS;
}

int UtcDaliInputFieldLanguageLocaleContractP(void)
{
  UiTestApplication application;
  auto              field = InputField::New();
  auto              peer  = InputField::New();
  auto&             impl  = static_cast<Dali::Ui::Integration::InputFieldImpl&>(field.GetImplementation());
  auto&             other = static_cast<Dali::Ui::Integration::InputFieldImpl&>(peer.GetImplementation());
  field.SetLanguage("KO_kr.UTF-8");
  peer.SetLanguage("zh-TW");
  DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String("ko-kr"), TEST_LOCATION);
  field.SetPlaceholder("Placeholder");
  field.SetRequestedWidth(300.f);
  field.SetRequestedHeight(60.f);
  application.GetScene().Add(field);
  auto settle = [&]()
  { application.SendNotification(); application.Render(); };
  settle();
  settle();
  unsigned int      layouts     = 0u;
  unsigned int      textChanges = 0u;
  ConnectionTracker tracker;
  field.LayoutFinishedSignal().Connect(&tracker, [&](View, LayoutRect)
  { ++layouts; });
  field.TextChangedSignal().Connect(&tracker, [&](View)
  { ++textChanges; });
  field.SetLanguage("ko-KR");
  field.SetLanguage("ko--KR");
  settle();
  DALI_TEST_EQUALS(layouts, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(textChanges, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String("ko-kr"), TEST_LOCATION);
  field.SetLanguage("ja-JP");
  settle();
  DALI_TEST_EQUALS(field.GetText(), Dali::String(""), TEST_LOCATION);
  DALI_TEST_EQUALS(other.GetTextLanguage(), Dali::String("zh-tw"), TEST_LOCATION);
  field.SetLanguage("");
  field.SetLanguage("");
  settle();
  DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String(""), TEST_LOCATION);
  DALI_TEST_EQUALS(textChanges, 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldLanguageLocaleSelectionAndEditP(void)
{
  UiTestApplication application;
  auto              field = InputField::New();
  auto&             impl  = static_cast<Dali::Ui::Integration::InputFieldImpl&>(field.GetImplementation());
  field.SetFocusable(true);
  field.SetRequestedWidth(300.f);
  field.SetRequestedHeight(60.f);
  field.SetText("abcde");
  application.GetScene().Add(field);
  auto settle = [&]()
  { application.SendNotification(); application.Render(); };
  settle();
  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(field));
  field.SelectText(1u, 4u);
  settle();
  const auto        cursor           = field.GetCursorPosition();
  unsigned int      textChanges      = 0u;
  unsigned int      selectionChanges = 0u;
  ConnectionTracker tracker;
  field.TextChangedSignal().Connect(&tracker, [&](View)
  { ++textChanges; });
  field.SelectionChangedSignal().Connect(&tracker, [&](View, uint32_t, uint32_t)
  { ++selectionChanges; });
  field.SetLanguage("ja-JP");
  settle();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("abcde"), TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetSelectedText(), Dali::String("bcd"), TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetCursorPosition(), cursor, TEST_LOCATION);
  DALI_TEST_EQUALS(FocusManager::Get().GetCurrentFocusView(), field, TEST_LOCATION);
  DALI_TEST_EQUALS(textChanges, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(selectionChanges, 0u, TEST_LOCATION);
  namespace InputMethod = Dali::Integration::InputMethodContext;
  auto context          = field.GetInputMethodContext();
  auto commit           = InputMethod::EventData(InputMethod::COMMIT, Dali::String("Z"), 0, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, commit);
  settle();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("aZe"), TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetCursorPosition(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String("ja-jp"), TEST_LOCATION);
  DALI_TEST_EQUALS(textChanges, 1u, TEST_LOCATION);
  textChanges = 0u;
  Dali::String      callbackText;
  ConnectionTracker callbackTracker;
  field.TextChangedSignal().Connect(&callbackTracker, [&](View)
  { callbackText = field.GetText(); });
  commit      = InputMethod::EventData(InputMethod::COMMIT, Dali::String(), 0, 0);
  auto result = InputMethod::KeyboardEventReceivedSignal(context).Emit(context, commit);
  settle();
  // Commit notification is preserved even when the logical string is unchanged.
  DALI_TEST_EQUALS(textChanges, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(callbackText, Dali::String("aZe"), TEST_LOCATION);
  DALI_TEST_CHECK(result.update);
  DALI_TEST_EQUALS(result.cursorPosition, 2, TEST_LOCATION);
  auto preedit = InputMethod::EventData(InputMethod::PRE_EDIT, Dali::String("한"), 0, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, preedit);
  settle();
  textChanges = 0u;
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, commit);
  settle();
  DALI_TEST_EQUALS(textChanges, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(callbackText, Dali::String("aZe"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldConstructorP(void)
{
  UiTestApplication application;
  InputField inputField;
  DALI_TEST_CHECK(!inputField);
  END_TEST;
}

int UtcDaliInputFieldNewP(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);
  END_TEST;
}

int UtcDaliInputFieldGetNaturalSizeP(void)
{
  UiTestApplication application;
  InputField        inputField = InputField::New();
  inputField.SetText("Natural size");
  const InputField constInputField(inputField);

  const Vector3 naturalSize = constInputField.GetNaturalSize();
  DALI_TEST_CHECK(naturalSize.width > 0.0f);
  DALI_TEST_CHECK(naturalSize.height > 0.0f);
  DALI_TEST_EQUALS(naturalSize.depth, 0.0f, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldCopyConstructorP(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  InputField copy(inputField);
  DALI_TEST_CHECK(copy);
  DALI_TEST_CHECK(inputField == copy);
  END_TEST;
}

int UtcDaliInputFieldMoveConstructor(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_EQUALS(1, inputField.GetBaseObject().ReferenceCount(), TEST_LOCATION);

  InputField moved = std::move(inputField);
  DALI_TEST_CHECK(moved);
  DALI_TEST_EQUALS(1, moved.GetBaseObject().ReferenceCount(), TEST_LOCATION);
  DALI_TEST_CHECK(!inputField);
  END_TEST;
}

int UtcDaliInputFieldAssignmentOperatorP(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  InputField copy;
  copy = inputField;
  DALI_TEST_CHECK(copy);
  DALI_TEST_CHECK(inputField == copy);
  END_TEST;
}

int UtcDaliInputFieldMoveAssignment(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_EQUALS(1, inputField.GetBaseObject().ReferenceCount(), TEST_LOCATION);

  InputField moved;
  moved = std::move(inputField);
  DALI_TEST_CHECK(moved);
  DALI_TEST_EQUALS(1, moved.GetBaseObject().ReferenceCount(), TEST_LOCATION);
  DALI_TEST_CHECK(!inputField);
  END_TEST;
}

int UtcDaliInputFieldDownCastP(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  BaseHandle object(inputField);
  InputField inputField2 = InputField::DownCast(object);
  InputField inputField3 = DownCast<InputField>(object);
  DALI_TEST_CHECK(inputField2);
  DALI_TEST_CHECK(inputField3);
  END_TEST;
}

int UtcDaliInputFieldDownCastN(void)
{
  UiTestApplication application;
  BaseHandle unInitializedObject;
  InputField inputField1 = InputField::DownCast(unInitializedObject);
  InputField inputField2 = DownCast<InputField>(unInitializedObject);
  DALI_TEST_CHECK(!inputField1);
  DALI_TEST_CHECK(!inputField2);
  END_TEST;
}

// Setter, Getter

int UtcDaliInputFieldText(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetText("Hello world");
  DALI_TEST_EQUALS(inputField.GetText(), std::string("Hello world"), TEST_LOCATION);

  inputField.SetText("Updated text");
  DALI_TEST_EQUALS(inputField.GetText(), std::string("Updated text"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldFontFamily(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetFontFamily("Arial");
  DALI_TEST_EQUALS(inputField.GetFontFamily(), std::string("Arial"), TEST_LOCATION);

  inputField.SetFontFamily("Roboto");
  DALI_TEST_EQUALS(inputField.GetFontFamily(), std::string("Roboto"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldFontSize(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetFontSize(20.0f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputField.GetFontSize(), 20.0f, TEST_LOCATION);

  inputField.SetFontSize(32.5f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputField.GetFontSize(), 32.5f, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldTextColor(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  UiColor color(Color::BLUE);
  inputField.SetTextColor(color);
  DALI_TEST_EQUALS(inputField.GetTextColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  UiColor color2(Color::RED);
  inputField.SetTextColor(color2);
  DALI_TEST_EQUALS(inputField.GetTextColor().GetRgba(), Color::RED, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldTextStyleNoneP(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  DALI_TEST_CHECK(inputField.GetTextUnderline() == Text::Underline::None());
  Text::Underline underline;
  inputField.SetTextUnderline(underline);
  DALI_TEST_CHECK(inputField.GetTextUnderline() != Text::Underline::None());
  inputField.SetTextUnderline(Text::Underline::None());
  DALI_TEST_CHECK(inputField.GetTextUnderline() == Text::Underline::None());

  DALI_TEST_CHECK(inputField.GetTextShadow() == Text::Shadow::None());
  Text::Shadow zeroOffsetShadow;
  zeroOffsetShadow.SetOffset(Vector2::ZERO);
  inputField.SetTextShadow(zeroOffsetShadow);
  DALI_TEST_CHECK(inputField.GetTextShadow() != Text::Shadow::None());
  inputField.SetTextShadow(Text::Shadow::None());
  DALI_TEST_CHECK(inputField.GetTextShadow() == Text::Shadow::None());

  DALI_TEST_CHECK(inputField.GetTextOutline() == Text::Outline::None());
  Text::Outline zeroWidthOutline;
  zeroWidthOutline.SetWidth(0.0f);
  inputField.SetTextOutline(zeroWidthOutline);
  DALI_TEST_CHECK(inputField.GetTextOutline() != Text::Outline::None());
  inputField.SetTextOutline(Text::Outline::None());
  DALI_TEST_CHECK(inputField.GetTextOutline() == Text::Outline::None());

  DALI_TEST_CHECK(inputField.GetTextLineThrough() == Text::LineThrough::None());
  Text::LineThrough lineThrough;
  inputField.SetTextLineThrough(lineThrough);
  DALI_TEST_CHECK(inputField.GetTextLineThrough() != Text::LineThrough::None());
  inputField.SetTextLineThrough(Text::LineThrough::None());
  DALI_TEST_CHECK(inputField.GetTextLineThrough() == Text::LineThrough::None());

  END_TEST;
}

int UtcDaliInputFieldHorizontalTextAlignment(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetHorizontalTextAlignment(Text::Alignment::CENTER);
  DALI_TEST_EQUALS(inputField.GetHorizontalTextAlignment(), Text::Alignment::CENTER, TEST_LOCATION);

  inputField.SetHorizontalTextAlignment(Text::Alignment::END);
  DALI_TEST_EQUALS(inputField.GetHorizontalTextAlignment(), Text::Alignment::END, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldVerticalTextAlignment(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetVerticalTextAlignment(Text::Alignment::CENTER);
  DALI_TEST_EQUALS(inputField.GetVerticalTextAlignment(), Text::Alignment::CENTER, TEST_LOCATION);

  inputField.SetVerticalTextAlignment(Text::Alignment::END);
  DALI_TEST_EQUALS(inputField.GetVerticalTextAlignment(), Text::Alignment::END, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldOverflowMode(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetTextOverflowMode(Text::OverflowMode::ELLIPSIS);
  DALI_TEST_EQUALS(inputField.GetTextOverflowMode(), Text::OverflowMode::ELLIPSIS, TEST_LOCATION);

  inputField.SetTextOverflowMode(Text::OverflowMode::CLIP);
  DALI_TEST_EQUALS(inputField.GetTextOverflowMode(), Text::OverflowMode::CLIP, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldPlaceholder(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetPlaceholder("Enter text");
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), std::string("Enter text"), TEST_LOCATION);

  inputField.SetPlaceholder("Type here");
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), std::string("Type here"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldPlaceholderColor(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  UiColor color(Color::GRAY);
  inputField.SetPlaceholderColor(color);
  DALI_TEST_EQUALS(inputField.GetPlaceholderColor().GetRgba(), Color::GRAY, TEST_LOCATION);

  UiColor color2(Color::BLUE);
  inputField.SetPlaceholderColor(color2);
  DALI_TEST_EQUALS(inputField.GetPlaceholderColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldShowPlaceholderOnFocus(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetShowPlaceholderOnFocus(true);
  DALI_TEST_EQUALS(inputField.IsPlaceholderShownOnFocus(), true, TEST_LOCATION);

  inputField.SetShowPlaceholderOnFocus(false);
  DALI_TEST_EQUALS(inputField.IsPlaceholderShownOnFocus(), false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldCursorWidth(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetCursorWidth(2);
  DALI_TEST_EQUALS(inputField.GetCursorWidth(), 2, TEST_LOCATION);

  inputField.SetCursorWidth(4);
  DALI_TEST_EQUALS(inputField.GetCursorWidth(), 4, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldCursorColor(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  UiColor color(Color::BLUE);
  inputField.SetCursorColor(color);
  DALI_TEST_EQUALS(inputField.GetCursorColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  UiColor color2(Color::RED);
  inputField.SetCursorColor(color2);
  DALI_TEST_EQUALS(inputField.GetCursorColor().GetRgba(), Color::RED, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldCursorBlinkEnabled(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetCursorBlinkEnabled(true);
  DALI_TEST_EQUALS(inputField.IsCursorBlinkEnabled(), true, TEST_LOCATION);

  inputField.SetCursorBlinkEnabled(false);
  DALI_TEST_EQUALS(inputField.IsCursorBlinkEnabled(), false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldCursorBlinkInterval(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetCursorBlinkInterval(0.5f);
  DALI_TEST_EQUALS(inputField.GetCursorBlinkInterval(), 0.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  inputField.SetCursorBlinkInterval(1.0f);
  DALI_TEST_EQUALS(inputField.GetCursorBlinkInterval(), 1.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldCursorPosition(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Empty text: cursor position should be clamped to 0.
  inputField.SetCursorPosition(5u);
  DALI_TEST_EQUALS(inputField.GetCursorPosition(), 0u, TEST_LOCATION);

  Dali::String text = "Hello world";
  inputField.SetText(text);

  // Clamp to the end when the requested position exceeds text length.
  inputField.SetCursorPosition(50u);
  DALI_TEST_EQUALS(inputField.GetCursorPosition(), text.Size(), TEST_LOCATION);

  inputField.SetCursorPosition(text.Size());
  DALI_TEST_EQUALS(inputField.GetCursorPosition(), text.Size(), TEST_LOCATION);

  inputField.SetCursorPosition(5u);
  DALI_TEST_EQUALS(inputField.GetCursorPosition(), 5u, TEST_LOCATION);

  inputField.SetCursorPosition(0u);
  DALI_TEST_EQUALS(inputField.GetCursorPosition(), 0u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldSelectionEnabled(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Default should be true
  DALI_TEST_EQUALS(inputField.IsSelectionEnabled(), true, TEST_LOCATION);

  inputField.SetSelectionEnabled(false);
  DALI_TEST_EQUALS(inputField.IsSelectionEnabled(), false, TEST_LOCATION);

  inputField.SetSelectionEnabled(true);
  DALI_TEST_EQUALS(inputField.IsSelectionEnabled(), true, TEST_LOCATION);

  // Test setter
  inputField.SetSelectionEnabled(false);

  END_TEST;
}

int UtcDaliInputFieldSelectionColor(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  UiColor color(Color::CYAN);
  inputField.SetSelectionColor(color);
  DALI_TEST_EQUALS(inputField.GetSelectionColor().GetRgba(), Color::CYAN, TEST_LOCATION);

  UiColor color2(Color::MAGENTA);
  inputField.SetSelectionColor(color2);
  DALI_TEST_EQUALS(inputField.GetSelectionColor().GetRgba(), Color::MAGENTA, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldTextHandle(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Test SetTextHandleEnabled
  inputField.SetTextHandleEnabled(true);
  DALI_TEST_EQUALS(inputField.IsTextHandleEnabled(), true, TEST_LOCATION);

  inputField.SetTextHandleEnabled(false);
  DALI_TEST_EQUALS(inputField.IsTextHandleEnabled(), false, TEST_LOCATION);

  // Test setter for SetTextHandleEnabled
  inputField.SetTextHandleEnabled(true);

  // Test SetTextHandleColor
  UiColor handleColor(Color::BLUE);
  inputField.SetTextHandleColor(handleColor);
  DALI_TEST_EQUALS(inputField.GetTextHandleColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  UiColor handleColor2(Color::RED);
  inputField.SetTextHandleColor(handleColor2);
  DALI_TEST_EQUALS(inputField.GetTextHandleColor().GetRgba(), Color::RED, TEST_LOCATION);

  // Test setter for SetTextHandleColor
  inputField.SetTextHandleColor(Color::GREEN);

  END_TEST;
}

int UtcDaliInputFieldHandleImages(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Test cursor handle image
  inputField.SetCursorHandleImage("cursor-handle.png");
  DALI_TEST_EQUALS(inputField.GetCursorHandleImage(), std::string("cursor-handle.png"), TEST_LOCATION);

  inputField.SetCursorHandleImage("cursor-handle-2.png");
  DALI_TEST_EQUALS(inputField.GetCursorHandleImage(), std::string("cursor-handle-2.png"), TEST_LOCATION);

  // Test cursor handle pressed image
  inputField.SetCursorHandlePressedImage("cursor-handle-pressed.png");
  DALI_TEST_EQUALS(inputField.GetCursorHandlePressedImage(), std::string("cursor-handle-pressed.png"), TEST_LOCATION);

  // Test selection handle images
  inputField.SetSelectionHandleImageLeft("selection-left.png");
  DALI_TEST_EQUALS(inputField.GetSelectionHandleImageLeft(), std::string("selection-left.png"), TEST_LOCATION);

  inputField.SetSelectionHandleImageRight("selection-right.png");
  DALI_TEST_EQUALS(inputField.GetSelectionHandleImageRight(), std::string("selection-right.png"), TEST_LOCATION);

  inputField.SetSelectionHandlePressedImageLeft("selection-left-pressed.png");
  DALI_TEST_EQUALS(inputField.GetSelectionHandlePressedImageLeft(), std::string("selection-left-pressed.png"), TEST_LOCATION);

  inputField.SetSelectionHandlePressedImageRight("selection-right-pressed.png");
  DALI_TEST_EQUALS(inputField.GetSelectionHandlePressedImageRight(), std::string("selection-right-pressed.png"), TEST_LOCATION);

  // Test setter for a couple of setters
  inputField.SetCursorHandleImage("new-cursor.png");

  inputField.SetSelectionHandleImageLeft("new-left.png");

  END_TEST;
}

int UtcDaliInputFieldMaximumLength(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetMaximumLength(10);
  DALI_TEST_EQUALS(inputField.GetMaximumLength(), 10, TEST_LOCATION);

  inputField.SetMaximumLength(100);
  DALI_TEST_EQUALS(inputField.GetMaximumLength(), 100, TEST_LOCATION);

  END_TEST;
}


// Password API tests
int UtcDaliInputFieldPasswordMode(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Default should be NONE
  DALI_TEST_EQUALS(inputField.GetPasswordMode(), Text::PasswordMode::NONE, TEST_LOCATION);

  // Test setter
  inputField.SetPasswordMode(Text::PasswordMode::HIDE_ALL);

  inputField.SetPasswordMode(Text::PasswordMode::HIDE_ALL);
  DALI_TEST_EQUALS(inputField.GetPasswordMode(), Text::PasswordMode::HIDE_ALL, TEST_LOCATION);

  inputField.SetPasswordMode(Text::PasswordMode::REVEAL_LAST_CHARACTER);
  DALI_TEST_EQUALS(inputField.GetPasswordMode(), Text::PasswordMode::REVEAL_LAST_CHARACTER, TEST_LOCATION);

  inputField.SetPasswordMode(Text::PasswordMode::NONE);
  DALI_TEST_EQUALS(inputField.GetPasswordMode(), Text::PasswordMode::NONE, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldPasswordMaskCharacter(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Test with '*' (U+002A)
  inputField.SetPasswordMaskCharacter(0x2A);
  DALI_TEST_EQUALS(inputField.GetPasswordMaskCharacter(), 0x2Au, TEST_LOCATION);

  // Test with '•' (U+2022)
  inputField.SetPasswordMaskCharacter(0x2022);
  DALI_TEST_EQUALS(inputField.GetPasswordMaskCharacter(), 0x2022u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldPasswordRevealDuration(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Test with 0
  inputField.SetPasswordRevealDuration(0u);
  DALI_TEST_EQUALS(inputField.GetPasswordRevealDuration(), 0u, TEST_LOCATION);

  // Test with 1000ms
  inputField.SetPasswordRevealDuration(1000u);
  DALI_TEST_EQUALS(inputField.GetPasswordRevealDuration(), 1000u, TEST_LOCATION);

  // Test with 500ms
  inputField.SetPasswordRevealDuration(500u);
  DALI_TEST_EQUALS(inputField.GetPasswordRevealDuration(), 500u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldInputFilter(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  DALI_TEST_CHECK(inputField.GetInputFilter() == Text::InputFilter::None());

  Text::InputFilter inputFilter;
  inputFilter.SetAllowPattern("[\\d]");
  inputFilter.SetDenyPattern("[0-5]");
  inputField.SetInputFilter(inputFilter);

  Text::InputFilter currentInputFilter = inputField.GetInputFilter();
  DALI_TEST_EQUALS(currentInputFilter.GetAllowPattern(), Dali::String("[\\d]"), TEST_LOCATION);
  DALI_TEST_EQUALS(currentInputFilter.GetDenyPattern(), Dali::String("[0-5]"), TEST_LOCATION);
  DALI_TEST_CHECK(currentInputFilter == inputFilter);
  DALI_TEST_CHECK(currentInputFilter != Text::InputFilter::None());

  inputField.SetInputFilter(Text::InputFilter::None());
  DALI_TEST_CHECK(inputField.GetInputFilter() == Text::InputFilter::None());

  END_TEST;
}

int UtcDaliInputFieldPasswordProperties(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Check Property Indices are correct
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_PASSWORD_MODE) == InputField::Property::PASSWORD_MODE);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_PASSWORD_MASK_CHARACTER) == InputField::Property::PASSWORD_MASK_CHARACTER);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_PASSWORD_REVEAL_DURATION) == InputField::Property::PASSWORD_REVEAL_DURATION);

  // PASSWORD_MODE property
  inputField.SetProperty(InputField::Property::PASSWORD_MODE, static_cast<int>(Text::PasswordMode::HIDE_ALL));
  DALI_TEST_EQUALS(inputField.GetPasswordMode(), Text::PasswordMode::HIDE_ALL, TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetProperty<int>(InputField::Property::PASSWORD_MODE), static_cast<int>(Text::PasswordMode::HIDE_ALL), TEST_LOCATION);

  inputField.SetProperty(InputField::Property::PASSWORD_MODE, static_cast<int>(Text::PasswordMode::REVEAL_LAST_CHARACTER));
  DALI_TEST_EQUALS(inputField.GetPasswordMode(), Text::PasswordMode::REVEAL_LAST_CHARACTER, TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetProperty<int>(InputField::Property::PASSWORD_MODE), static_cast<int>(Text::PasswordMode::REVEAL_LAST_CHARACTER), TEST_LOCATION);

  // PASSWORD_MODE property with string values
  inputField.SetProperty(InputField::Property::PASSWORD_MODE, "NONE");
  DALI_TEST_EQUALS(inputField.GetPasswordMode(), Text::PasswordMode::NONE, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::PASSWORD_MODE, "HIDE_ALL");
  DALI_TEST_EQUALS(inputField.GetPasswordMode(), Text::PasswordMode::HIDE_ALL, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::PASSWORD_MODE, "REVEAL_LAST_CHARACTER");
  DALI_TEST_EQUALS(inputField.GetPasswordMode(), Text::PasswordMode::REVEAL_LAST_CHARACTER, TEST_LOCATION);

  // PASSWORD_MASK_CHARACTER property
  inputField.SetProperty(InputField::Property::PASSWORD_MASK_CHARACTER, 0x2022);
  DALI_TEST_EQUALS(inputField.GetPasswordMaskCharacter(), 0x2022u, TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetProperty<int>(InputField::Property::PASSWORD_MASK_CHARACTER), 0x2022, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::PASSWORD_MASK_CHARACTER, 0x2A);
  DALI_TEST_EQUALS(inputField.GetPasswordMaskCharacter(), 0x2Au, TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetProperty<int>(InputField::Property::PASSWORD_MASK_CHARACTER), 0x2A, TEST_LOCATION);

  // PASSWORD_REVEAL_DURATION property
  inputField.SetProperty(InputField::Property::PASSWORD_REVEAL_DURATION, 1000);
  DALI_TEST_EQUALS(inputField.GetPasswordRevealDuration(), 1000u, TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetProperty<int>(InputField::Property::PASSWORD_REVEAL_DURATION), 1000, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::PASSWORD_REVEAL_DURATION, 500);
  DALI_TEST_EQUALS(inputField.GetPasswordRevealDuration(), 500u, TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetProperty<int>(InputField::Property::PASSWORD_REVEAL_DURATION), 500, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldEditable(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Default should be true
  DALI_TEST_CHECK(inputField.IsEditable());

  inputField.SetEditable(false);
  DALI_TEST_EQUALS(inputField.IsEditable(), false, TEST_LOCATION);

  inputField.SetEditable(true);
  DALI_TEST_EQUALS(inputField.IsEditable(), true, TEST_LOCATION);

  // Test setter
  inputField.SetEditable(false);

  END_TEST;
}

int UtcDaliInputFieldLayoutDirectionMode(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
  DALI_TEST_EQUALS(inputField.GetLayoutDirectionMode(), Text::LayoutDirectionMode::LOCALE, TEST_LOCATION);

  inputField.SetLayoutDirectionMode(Text::LayoutDirectionMode::CONTENTS);
  DALI_TEST_EQUALS(inputField.GetLayoutDirectionMode(), Text::LayoutDirectionMode::CONTENTS, TEST_LOCATION);

  END_TEST;
}


int UtcDaliInputFieldSetStyledText(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetStyledText(Text::StyledText::FromMarkup("<color value='red'>Hello</color>"));
  DALI_TEST_EQUALS(inputField.GetText(), "Hello", TEST_LOCATION);

  inputField.SetStyledText(Text::StyledText::FromMarkup("<annotation style='muted'>Muted</annotation>"));
  DALI_TEST_EQUALS(inputField.GetText(), "Muted", TEST_LOCATION);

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
  inputField.SetStyledText(builder.Build());
  DALI_TEST_EQUALS(inputField.GetText(), "Hello", TEST_LOCATION);

  Gradient::Linear fieldGradient(Vector2(-0.5f, 0.0f), Vector2(0.5f, 0.0f));
  fieldGradient.SetUnits(Gradient::Units::OBJECT_BOUNDING_BOX);
  fieldGradient.SetStopNodes({Gradient::StopNode(0.0f, Color::RED), Gradient::StopNode(1.0f, Color::YELLOW)});
  Text::StyledTextBuilder gradientBuilder = Text::StyledTextBuilder::New("Search smart devices");
  DALI_TEST_CHECK(gradientBuilder.SetSpan(
    Text::GradientSpan::New(fieldGradient, Text::GradientSpan::BoundsMode::SPAN_BOUND), 0u, 6u));
  inputField.SetStyledText(gradientBuilder.Build());
  DALI_TEST_EQUALS(inputField.GetText(), "Search smart devices", TEST_LOCATION);

  Gradient::Linear userSpaceGradient(Vector2(8.0f, 6.0f), Vector2(72.0f, 6.0f));
  userSpaceGradient.SetUnits(Gradient::Units::USER_SPACE);
  userSpaceGradient.SetSpreadMethod(Gradient::SpreadMethod::REFLECT);
  userSpaceGradient.SetStartOffset(0.2f);
  userSpaceGradient.SetStopNodes({Gradient::StopNode(0.0f, Color::GREEN),
                                  Gradient::StopNode(1.0f, Color::BLUE)});
  Text::StyledTextBuilder userSpaceBuilder = Text::StyledTextBuilder::New("USER space field");
  DALI_TEST_CHECK(userSpaceBuilder.SetSpan(
    Text::GradientSpan::New(userSpaceGradient, Text::GradientSpan::BoundsMode::CONTENT_BOUND), 0u, 10u));
  inputField.SetStyledText(userSpaceBuilder.Build());
  DALI_TEST_EQUALS(inputField.GetText(), "USER space field", TEST_LOCATION);

  Text::StyledTextBuilder replacementBuilder = Text::StyledTextBuilder::New("AiconB");
  DALI_TEST_CHECK(replacementBuilder.SetSpan(
    Text::GradientSpan::New(userSpaceGradient, Text::GradientSpan::BoundsMode::CONTENT_BOUND), 0u, 6u));
  DALI_TEST_CHECK(replacementBuilder.SetSpan(
    Text::ImageSpan::New(Text::ImageAttributes("unused.png", Vector2(24.0f, 18.0f))), 1u, 5u));
  inputField.SetStyledText(replacementBuilder.Build());

  inputField.SetCursorPosition(3u);
  DALI_TEST_EQUALS(inputField.GetCursorPosition(), 1u, TEST_LOCATION);
  inputField.SetCursorPosition(5u);
  DALI_TEST_EQUALS(inputField.GetCursorPosition(), 5u, TEST_LOCATION);

  uint32_t selectionStart = 3u;
  uint32_t selectionEnd   = 6u;
  auto&    inputFieldImpl = static_cast<Dali::Ui::Integration::InputFieldImpl&>(inputField.GetImplementation());
  inputFieldImpl.SetTextSelectionRange(&selectionStart, &selectionEnd);
  DALI_TEST_EQUALS(inputField.GetSelectedTextStart(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetSelectedTextEnd(), 6u, TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetSelectedText(), "iconB", TEST_LOCATION);

  inputField.SetText("<color value='red'>Hello</color>");
  DALI_TEST_EQUALS(inputField.GetText(), "<color value='red'>Hello</color>", TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldFontWeight(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetFontWeight(Text::FontWeight::BOLD);
  DALI_TEST_EQUALS(inputField.GetFontWeight(), Text::FontWeight::BOLD, TEST_LOCATION);

  inputField.SetFontWeight(Text::FontWeight::LIGHT);
  DALI_TEST_EQUALS(inputField.GetFontWeight(), Text::FontWeight::LIGHT, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldFontWidth(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetFontWidth(Text::FontWidth::EXPANDED);
  DALI_TEST_EQUALS(inputField.GetFontWidth(), Text::FontWidth::EXPANDED, TEST_LOCATION);

  inputField.SetFontWidth(Text::FontWidth::CONDENSED);
  DALI_TEST_EQUALS(inputField.GetFontWidth(), Text::FontWidth::CONDENSED, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldFontSlant(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetFontSlant(Text::FontSlant::ITALIC);
  DALI_TEST_EQUALS(inputField.GetFontSlant(), Text::FontSlant::ITALIC, TEST_LOCATION);

  inputField.SetFontSlant(Text::FontSlant::OBLIQUE);
  DALI_TEST_EQUALS(inputField.GetFontSlant(), Text::FontSlant::OBLIQUE, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldTextBackgroundColor(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  UiColor color(Color::YELLOW);
  inputField.SetTextBackgroundColor(color);
  DALI_TEST_EQUALS(inputField.GetTextBackgroundColor().GetRgba(), Color::YELLOW, TEST_LOCATION);

  UiColor color2(Color::GREEN);
  inputField.SetTextBackgroundColor(color2);
  DALI_TEST_EQUALS(inputField.GetTextBackgroundColor().GetRgba(), Color::GREEN, TEST_LOCATION);

  // Clear text background color
  inputField.ClearTextBackgroundColor();
  DALI_TEST_EQUALS(inputField.GetTextBackgroundColor().GetRgba(), Color::TRANSPARENT, TEST_LOCATION);

  // Set again after clear
  inputField.SetTextBackgroundColor(Color::BLUE);
  DALI_TEST_EQUALS(inputField.GetTextBackgroundColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldMinimumFontSizeScale(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetMinimumFontSizeScale(0.5f);
  DALI_TEST_EQUALS(inputField.GetMinimumFontSizeScale(), 0.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  inputField.SetMinimumFontSizeScale(0.8f);
  DALI_TEST_EQUALS(inputField.GetMinimumFontSizeScale(), 0.8f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldMaximumFontSizeScale(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetMaximumFontSizeScale(2.0f);
  DALI_TEST_EQUALS(inputField.GetMaximumFontSizeScale(), 2.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  inputField.SetMaximumFontSizeScale(1.5f);
  DALI_TEST_EQUALS(inputField.GetMaximumFontSizeScale(), 1.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldSystemFontSizeScaleEnabled(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetSystemFontSizeScaleEnabled(true);
  DALI_TEST_EQUALS(inputField.IsSystemFontSizeScaleEnabled(), true, TEST_LOCATION);

  inputField.SetSystemFontSizeScaleEnabled(false);
  DALI_TEST_EQUALS(inputField.IsSystemFontSizeScaleEnabled(), false, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldTypingTextColor(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  UiColor color(Color::BLUE);
  inputField.SetTypingTextColor(color);
  DALI_TEST_EQUALS(inputField.GetTypingTextColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  UiColor color2(Color::RED);
  inputField.SetTypingTextColor(color2);
  DALI_TEST_EQUALS(inputField.GetTypingTextColor().GetRgba(), Color::RED, TEST_LOCATION);

  // Test setter
  inputField.SetTypingTextColor(Color::GREEN);
  DALI_TEST_EQUALS(inputField.GetTypingTextColor().GetRgba(), Color::GREEN, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldTypingFontFamily(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetTypingFontFamily("Arial");
  DALI_TEST_EQUALS(inputField.GetTypingFontFamily(), std::string("Arial"), TEST_LOCATION);

  inputField.SetTypingFontFamily("Roboto");
  DALI_TEST_EQUALS(inputField.GetTypingFontFamily(), std::string("Roboto"), TEST_LOCATION);

  // Test setter
  inputField.SetTypingFontFamily("DejaVu Sans");
  DALI_TEST_EQUALS(inputField.GetTypingFontFamily(), std::string("DejaVu Sans"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldTypingFontSize(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetTypingFontSize(20.0f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputField.GetTypingFontSize(), 20.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  inputField.SetTypingFontSize(32.5f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputField.GetTypingFontSize(), 32.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Test setter
  inputField.SetTypingFontSize(28.0f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputField.GetTypingFontSize(), 28.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldTypingFontWeight(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetTypingFontWeight(Text::FontWeight::BOLD);
  DALI_TEST_EQUALS(inputField.GetTypingFontWeight(), Text::FontWeight::BOLD, TEST_LOCATION);

  inputField.SetTypingFontWeight(Text::FontWeight::LIGHT);
  DALI_TEST_EQUALS(inputField.GetTypingFontWeight(), Text::FontWeight::LIGHT, TEST_LOCATION);

  // Test setter
  inputField.SetTypingFontWeight(Text::FontWeight::MEDIUM);
  DALI_TEST_EQUALS(inputField.GetTypingFontWeight(), Text::FontWeight::MEDIUM, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldTypingFontWidth(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetTypingFontWidth(Text::FontWidth::EXPANDED);
  DALI_TEST_EQUALS(inputField.GetTypingFontWidth(), Text::FontWidth::EXPANDED, TEST_LOCATION);

  inputField.SetTypingFontWidth(Text::FontWidth::CONDENSED);
  DALI_TEST_EQUALS(inputField.GetTypingFontWidth(), Text::FontWidth::CONDENSED, TEST_LOCATION);

  // Test setter
  inputField.SetTypingFontWidth(Text::FontWidth::NORMAL);
  DALI_TEST_EQUALS(inputField.GetTypingFontWidth(), Text::FontWidth::NORMAL, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldTypingFontSlant(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  inputField.SetTypingFontSlant(Text::FontSlant::ITALIC);
  DALI_TEST_EQUALS(inputField.GetTypingFontSlant(), Text::FontSlant::ITALIC, TEST_LOCATION);

  inputField.SetTypingFontSlant(Text::FontSlant::OBLIQUE);
  DALI_TEST_EQUALS(inputField.GetTypingFontSlant(), Text::FontSlant::OBLIQUE, TEST_LOCATION);

  // Test setter
  inputField.SetTypingFontSlant(Text::FontSlant::NORMAL);
  DALI_TEST_EQUALS(inputField.GetTypingFontSlant(), Text::FontSlant::NORMAL, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldAdjustedFontSizeScale(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Test clamping to minimum from default scale 1.0
  inputField.SetMinimumFontSizeScale(1.2f);
  inputField.SetMaximumFontSizeScale(2.0f);
  inputField.SetSystemFontSizeScaleEnabled(false);
  DALI_TEST_EQUALS(inputField.GetAdjustedFontSizeScale(), 1.2f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Test clamping to maximum from default scale 1.0
  inputField.SetMinimumFontSizeScale(0.1f);
  inputField.SetMaximumFontSizeScale(0.8f);
  DALI_TEST_EQUALS(inputField.GetAdjustedFontSizeScale(), 0.8f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Test normal range with default scale 1.0
  inputField.SetMinimumFontSizeScale(0.5f);
  inputField.SetMaximumFontSizeScale(2.0f);
  DALI_TEST_EQUALS(inputField.GetAdjustedFontSizeScale(), 1.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldFontVariation(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Set via axis API
  Dali::Vector<Text::FontVariation::Axis> axes;
  axes.PushBack(Text::FontVariation::Axis("wght", 700.0f));
  axes.PushBack(Text::FontVariation::Axis("wdth", 90.0f));

  inputField.SetFontVariation(axes);

  Dali::Vector<Text::FontVariation::Axis> result = inputField.GetFontVariation();

  DALI_TEST_EQUALS(result.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetTag(), Dali::String("wght"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetValue(), 700.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetTag(), Dali::String("wdth"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetValue(), 90.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Set via string API
  inputField.SetFontVariation("wght=500,wdth=80");

  result = inputField.GetFontVariation();

  DALI_TEST_EQUALS(result.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetTag(), Dali::String("wght"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetValue(), 500.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetTag(), Dali::String("wdth"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetValue(), 80.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Empty string is invalid and should not clear or change the font variation.
  inputField.SetFontVariation("");

  result = inputField.GetFontVariation();

  DALI_TEST_EQUALS(result.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetTag(), Dali::String("wght"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[0].GetValue(), 500.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetTag(), Dali::String("wdth"), TEST_LOCATION);
  DALI_TEST_EQUALS(result[1].GetValue(), 80.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // Clear via None()
  inputField.SetFontVariation(Text::FontVariation::None());

  result = inputField.GetFontVariation();
  DALI_TEST_EQUALS(result.Count(), 0u, TEST_LOCATION);

  END_TEST;
}

// Property
int UtcDaliInputFieldGetProperty(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Check Property Indices are correct
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TEXT) == InputField::Property::TEXT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_FONT_FAMILY) == InputField::Property::FONT_FAMILY);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_FONT_SIZE) == InputField::Property::FONT_SIZE);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TEXT_COLOR) == InputField::Property::TEXT_COLOR);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_HORIZONTAL_ALIGNMENT) == InputField::Property::HORIZONTAL_ALIGNMENT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_VERTICAL_ALIGNMENT) == InputField::Property::VERTICAL_ALIGNMENT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_OVERFLOW_MODE) == InputField::Property::OVERFLOW_MODE);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_PLACEHOLDER) == InputField::Property::PLACEHOLDER);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_PLACEHOLDER_COLOR) == InputField::Property::PLACEHOLDER_COLOR);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SHOW_PLACEHOLDER_ON_FOCUS) == InputField::Property::SHOW_PLACEHOLDER_ON_FOCUS);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_CURSOR_WIDTH) == InputField::Property::CURSOR_WIDTH);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_CURSOR_COLOR) == InputField::Property::CURSOR_COLOR);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_CURSOR_BLINK_ENABLED) == InputField::Property::CURSOR_BLINK_ENABLED);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_CURSOR_BLINK_INTERVAL) == InputField::Property::CURSOR_BLINK_INTERVAL);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_CURSOR_POSITION) == InputField::Property::CURSOR_POSITION);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SELECTION_ENABLED) == InputField::Property::SELECTION_ENABLED);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SELECTION_COLOR) == InputField::Property::SELECTION_COLOR);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SELECTED_TEXT) == InputField::Property::SELECTED_TEXT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SELECTED_TEXT_START) == InputField::Property::SELECTED_TEXT_START);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SELECTED_TEXT_END) == InputField::Property::SELECTED_TEXT_END);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TEXT_HANDLE_ENABLED) == InputField::Property::TEXT_HANDLE_ENABLED);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TEXT_HANDLE_COLOR) == InputField::Property::TEXT_HANDLE_COLOR);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_CURSOR_HANDLE_IMAGE) == InputField::Property::CURSOR_HANDLE_IMAGE);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_CURSOR_HANDLE_PRESSED_IMAGE) == InputField::Property::CURSOR_HANDLE_PRESSED_IMAGE);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SELECTION_HANDLE_IMAGE_LEFT) == InputField::Property::SELECTION_HANDLE_IMAGE_LEFT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SELECTION_HANDLE_IMAGE_RIGHT) == InputField::Property::SELECTION_HANDLE_IMAGE_RIGHT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SELECTION_HANDLE_PRESSED_IMAGE_LEFT) == InputField::Property::SELECTION_HANDLE_PRESSED_IMAGE_LEFT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SELECTION_HANDLE_PRESSED_IMAGE_RIGHT) == InputField::Property::SELECTION_HANDLE_PRESSED_IMAGE_RIGHT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_MAXIMUM_LENGTH) == InputField::Property::MAXIMUM_LENGTH);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_EDITABLE) == InputField::Property::EDITABLE);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_LAYOUT_DIRECTION_MODE) == InputField::Property::LAYOUT_DIRECTION_MODE);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_FONT_WEIGHT) == InputField::Property::FONT_WEIGHT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_FONT_WIDTH) == InputField::Property::FONT_WIDTH);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_FONT_SLANT) == InputField::Property::FONT_SLANT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TEXT_BACKGROUND_COLOR) == InputField::Property::TEXT_BACKGROUND_COLOR);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_MINIMUM_FONT_SIZE_SCALE) == InputField::Property::MINIMUM_FONT_SIZE_SCALE);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_MAXIMUM_FONT_SIZE_SCALE) == InputField::Property::MAXIMUM_FONT_SIZE_SCALE);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_SYSTEM_FONT_SIZE_SCALE_ENABLED) == InputField::Property::SYSTEM_FONT_SIZE_SCALE_ENABLED);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TYPING_TEXT_COLOR) == InputField::Property::TYPING_TEXT_COLOR);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TYPING_FONT_FAMILY) == InputField::Property::TYPING_FONT_FAMILY);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TYPING_FONT_SIZE) == InputField::Property::TYPING_FONT_SIZE);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TYPING_FONT_WEIGHT) == InputField::Property::TYPING_FONT_WEIGHT);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TYPING_FONT_WIDTH) == InputField::Property::TYPING_FONT_WIDTH);
  DALI_TEST_CHECK(inputField.GetPropertyIndex(PROPERTY_NAME_TYPING_FONT_SLANT) == InputField::Property::TYPING_FONT_SLANT);

  END_TEST;
}

int UtcDaliInputFieldSetProperty(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // TEXT
  inputField.SetProperty(InputField::Property::TEXT, "Hello world");
  DALI_TEST_EQUALS(inputField.GetProperty<Dali::String>(InputField::Property::TEXT), std::string("Hello world"), TEST_LOCATION);

  // FONT_FAMILY
  inputField.SetProperty(InputField::Property::FONT_FAMILY, "Arial");
  DALI_TEST_EQUALS(inputField.GetProperty<Dali::String>(InputField::Property::FONT_FAMILY), std::string("Arial"), TEST_LOCATION);

  // FONT_SIZE
  inputField.SetProperty(InputField::Property::FONT_SIZE, 20.0f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputField.GetProperty<float>(InputField::Property::FONT_SIZE), 20.0f, TEST_LOCATION);

  // TEXT_COLOR
  inputField.SetProperty(InputField::Property::TEXT_COLOR, Color::BLUE);
  DALI_TEST_EQUALS(inputField.GetProperty<Vector4>(InputField::Property::TEXT_COLOR), Color::BLUE, TEST_LOCATION);

  // HORIZONTAL_ALIGNMENT
  inputField.SetProperty(InputField::Property::HORIZONTAL_ALIGNMENT, Text::Alignment::CENTER);
  DALI_TEST_EQUALS(inputField.GetProperty<Text::Alignment>(InputField::Property::HORIZONTAL_ALIGNMENT), Text::Alignment::CENTER, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::HORIZONTAL_ALIGNMENT, "END");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::Alignment>(InputField::Property::HORIZONTAL_ALIGNMENT), Text::Alignment::END, TEST_LOCATION);

  // VERTICAL_ALIGNMENT
  inputField.SetProperty(InputField::Property::VERTICAL_ALIGNMENT, Text::Alignment::CENTER);
  DALI_TEST_EQUALS(inputField.GetProperty<Text::Alignment>(InputField::Property::VERTICAL_ALIGNMENT), Text::Alignment::CENTER, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::VERTICAL_ALIGNMENT, "END");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::Alignment>(InputField::Property::VERTICAL_ALIGNMENT), Text::Alignment::END, TEST_LOCATION);

  // OVERFLOW_MODE
  inputField.SetProperty(InputField::Property::OVERFLOW_MODE, Text::OverflowMode::ELLIPSIS);
  DALI_TEST_EQUALS(inputField.GetProperty<Text::OverflowMode>(InputField::Property::OVERFLOW_MODE), Text::OverflowMode::ELLIPSIS, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::OVERFLOW_MODE, "CLIP");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::OverflowMode>(InputField::Property::OVERFLOW_MODE), Text::OverflowMode::CLIP, TEST_LOCATION);

  // PLACEHOLDER
  inputField.SetProperty(InputField::Property::PLACEHOLDER, "Enter text");
  DALI_TEST_EQUALS(inputField.GetProperty<Dali::String>(InputField::Property::PLACEHOLDER), std::string("Enter text"), TEST_LOCATION);

  // PLACEHOLDER_COLOR
  inputField.SetProperty(InputField::Property::PLACEHOLDER_COLOR, Color::GRAY);
  DALI_TEST_EQUALS(inputField.GetProperty<Vector4>(InputField::Property::PLACEHOLDER_COLOR), Color::GRAY, TEST_LOCATION);

  // SHOW_PLACEHOLDER_ON_FOCUS
  inputField.SetProperty(InputField::Property::SHOW_PLACEHOLDER_ON_FOCUS, true);
  DALI_TEST_EQUALS(inputField.GetProperty<bool>(InputField::Property::SHOW_PLACEHOLDER_ON_FOCUS), true, TEST_LOCATION);

  // CURSOR_WIDTH
  inputField.SetProperty(InputField::Property::CURSOR_WIDTH, 2);
  DALI_TEST_EQUALS(inputField.GetProperty<int>(InputField::Property::CURSOR_WIDTH), 2, TEST_LOCATION);

  // CURSOR_COLOR
  inputField.SetProperty(InputField::Property::CURSOR_COLOR, Color::BLUE);
  DALI_TEST_EQUALS(inputField.GetProperty<Vector4>(InputField::Property::CURSOR_COLOR), Color::BLUE, TEST_LOCATION);

  // CURSOR_BLINK_ENABLED
  inputField.SetProperty(InputField::Property::CURSOR_BLINK_ENABLED, true);
  DALI_TEST_EQUALS(inputField.GetProperty<bool>(InputField::Property::CURSOR_BLINK_ENABLED), true, TEST_LOCATION);

  // CURSOR_BLINK_INTERVAL
  inputField.SetProperty(InputField::Property::CURSOR_BLINK_INTERVAL, 0.5f);
  DALI_TEST_EQUALS(inputField.GetProperty<float>(InputField::Property::CURSOR_BLINK_INTERVAL), 0.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // CURSOR_POSITION
  inputField.SetProperty(InputField::Property::CURSOR_POSITION, 5);
  DALI_TEST_EQUALS(inputField.GetProperty<int>(InputField::Property::CURSOR_POSITION), 5, TEST_LOCATION);

  // SELECTION_ENABLED
  inputField.SetProperty(InputField::Property::SELECTION_ENABLED, false);
  DALI_TEST_EQUALS(inputField.GetProperty<bool>(InputField::Property::SELECTION_ENABLED), false, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::SELECTION_ENABLED, true);
  DALI_TEST_EQUALS(inputField.GetProperty<bool>(InputField::Property::SELECTION_ENABLED), true, TEST_LOCATION);

  // SELECTION_COLOR
  inputField.SetProperty(InputField::Property::SELECTION_COLOR, Color::CYAN);
  DALI_TEST_EQUALS(inputField.GetProperty<Vector4>(InputField::Property::SELECTION_COLOR), Color::CYAN, TEST_LOCATION);

  // SELECTED_TEXT (read-only)
  // Get selected text returns empty string if no selection
  DALI_TEST_CHECK(inputField.GetProperty<Dali::String>(InputField::Property::SELECTED_TEXT).Size() >= 0u);

  // SELECTED_TEXT_START (read-only)
  DALI_TEST_CHECK(inputField.GetProperty<int>(InputField::Property::SELECTED_TEXT_START) >= 0);

  // SELECTED_TEXT_END (read-only)
  DALI_TEST_CHECK(inputField.GetProperty<int>(InputField::Property::SELECTED_TEXT_END) >= 0);

  // TEXT_HANDLE_ENABLED
  inputField.SetProperty(InputField::Property::TEXT_HANDLE_ENABLED, true);
  DALI_TEST_EQUALS(inputField.GetProperty<bool>(InputField::Property::TEXT_HANDLE_ENABLED), true, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::TEXT_HANDLE_ENABLED, false);
  DALI_TEST_EQUALS(inputField.GetProperty<bool>(InputField::Property::TEXT_HANDLE_ENABLED), false, TEST_LOCATION);

  // TEXT_HANDLE_COLOR
  inputField.SetProperty(InputField::Property::TEXT_HANDLE_COLOR, Color::BLUE);
  DALI_TEST_EQUALS(inputField.GetProperty<Vector4>(InputField::Property::TEXT_HANDLE_COLOR), Color::BLUE, TEST_LOCATION);

  // CURSOR_HANDLE_IMAGE
  inputField.SetProperty(InputField::Property::CURSOR_HANDLE_IMAGE, "cursor-handle.png");
  DALI_TEST_EQUALS(inputField.GetProperty<Dali::String>(InputField::Property::CURSOR_HANDLE_IMAGE), std::string("cursor-handle.png"), TEST_LOCATION);

  // CURSOR_HANDLE_PRESSED_IMAGE
  inputField.SetProperty(InputField::Property::CURSOR_HANDLE_PRESSED_IMAGE, "cursor-handle-pressed.png");
  DALI_TEST_EQUALS(inputField.GetProperty<Dali::String>(InputField::Property::CURSOR_HANDLE_PRESSED_IMAGE), std::string("cursor-handle-pressed.png"), TEST_LOCATION);

  // SELECTION_HANDLE_IMAGE_LEFT
  inputField.SetProperty(InputField::Property::SELECTION_HANDLE_IMAGE_LEFT, "selection-left.png");
  DALI_TEST_EQUALS(inputField.GetProperty<Dali::String>(InputField::Property::SELECTION_HANDLE_IMAGE_LEFT), std::string("selection-left.png"), TEST_LOCATION);

  // SELECTION_HANDLE_IMAGE_RIGHT
  inputField.SetProperty(InputField::Property::SELECTION_HANDLE_IMAGE_RIGHT, "selection-right.png");
  DALI_TEST_EQUALS(inputField.GetProperty<Dali::String>(InputField::Property::SELECTION_HANDLE_IMAGE_RIGHT), std::string("selection-right.png"), TEST_LOCATION);

  // SELECTION_HANDLE_PRESSED_IMAGE_LEFT
  inputField.SetProperty(InputField::Property::SELECTION_HANDLE_PRESSED_IMAGE_LEFT, "selection-left-pressed.png");
  DALI_TEST_EQUALS(inputField.GetProperty<Dali::String>(InputField::Property::SELECTION_HANDLE_PRESSED_IMAGE_LEFT), std::string("selection-left-pressed.png"), TEST_LOCATION);

  // SELECTION_HANDLE_PRESSED_IMAGE_RIGHT
  inputField.SetProperty(InputField::Property::SELECTION_HANDLE_PRESSED_IMAGE_RIGHT, "selection-right-pressed.png");
  DALI_TEST_EQUALS(inputField.GetProperty<Dali::String>(InputField::Property::SELECTION_HANDLE_PRESSED_IMAGE_RIGHT), std::string("selection-right-pressed.png"), TEST_LOCATION);

  // MAXIMUM_LENGTH
  inputField.SetProperty(InputField::Property::MAXIMUM_LENGTH, 50);
  DALI_TEST_EQUALS(inputField.GetProperty<int>(InputField::Property::MAXIMUM_LENGTH), 50, TEST_LOCATION);

  // EDITABLE
  inputField.SetProperty(InputField::Property::EDITABLE, false);
  DALI_TEST_EQUALS(inputField.GetProperty<bool>(InputField::Property::EDITABLE), false, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::EDITABLE, true);
  DALI_TEST_EQUALS(inputField.GetProperty<bool>(InputField::Property::EDITABLE), true, TEST_LOCATION);

  // LAYOUT_DIRECTION_MODE
  inputField.SetProperty(InputField::Property::LAYOUT_DIRECTION_MODE, Text::LayoutDirectionMode::LOCALE);
  DALI_TEST_EQUALS(inputField.GetProperty<Text::LayoutDirectionMode>(InputField::Property::LAYOUT_DIRECTION_MODE), Text::LayoutDirectionMode::LOCALE, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::LAYOUT_DIRECTION_MODE, "CONTENTS");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::LayoutDirectionMode>(InputField::Property::LAYOUT_DIRECTION_MODE), Text::LayoutDirectionMode::CONTENTS, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::LAYOUT_DIRECTION_MODE, "INHERIT");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::LayoutDirectionMode>(InputField::Property::LAYOUT_DIRECTION_MODE), Text::LayoutDirectionMode::INHERIT, TEST_LOCATION);

  // FONT_WEIGHT
  inputField.SetProperty(InputField::Property::FONT_WEIGHT, Text::FontWeight::BOLD);
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontWeight>(InputField::Property::FONT_WEIGHT), Text::FontWeight::BOLD, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::FONT_WEIGHT, "LIGHT");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontWeight>(InputField::Property::FONT_WEIGHT), Text::FontWeight::LIGHT, TEST_LOCATION);

  // FONT_WIDTH
  inputField.SetProperty(InputField::Property::FONT_WIDTH, Text::FontWidth::EXPANDED);
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontWidth>(InputField::Property::FONT_WIDTH), Text::FontWidth::EXPANDED, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::FONT_WIDTH, "CONDENSED");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontWidth>(InputField::Property::FONT_WIDTH), Text::FontWidth::CONDENSED, TEST_LOCATION);

  // FONT_SLANT
  inputField.SetProperty(InputField::Property::FONT_SLANT, Text::FontSlant::ITALIC);
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontSlant>(InputField::Property::FONT_SLANT), Text::FontSlant::ITALIC, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::FONT_SLANT, "OBLIQUE");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontSlant>(InputField::Property::FONT_SLANT), Text::FontSlant::OBLIQUE, TEST_LOCATION);

  // TEXT_BACKGROUND_COLOR
  inputField.SetProperty(InputField::Property::TEXT_BACKGROUND_COLOR, Color::YELLOW);
  DALI_TEST_EQUALS(inputField.GetProperty<Vector4>(InputField::Property::TEXT_BACKGROUND_COLOR), Color::YELLOW, TEST_LOCATION);

  // MINIMUM_FONT_SIZE_SCALE
  inputField.SetProperty(InputField::Property::MINIMUM_FONT_SIZE_SCALE, 0.5f);
  DALI_TEST_EQUALS(inputField.GetProperty<float>(InputField::Property::MINIMUM_FONT_SIZE_SCALE), 0.5f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // MAXIMUM_FONT_SIZE_SCALE
  inputField.SetProperty(InputField::Property::MAXIMUM_FONT_SIZE_SCALE, 2.0f);
  DALI_TEST_EQUALS(inputField.GetProperty<float>(InputField::Property::MAXIMUM_FONT_SIZE_SCALE), 2.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // SYSTEM_FONT_SIZE_SCALE_ENABLED
  inputField.SetProperty(InputField::Property::SYSTEM_FONT_SIZE_SCALE_ENABLED, true);
  DALI_TEST_EQUALS(inputField.GetProperty<bool>(InputField::Property::SYSTEM_FONT_SIZE_SCALE_ENABLED), true, TEST_LOCATION);

  // TYPING_TEXT_COLOR
  inputField.SetProperty(InputField::Property::TYPING_TEXT_COLOR, Color::BLUE);
  DALI_TEST_EQUALS(inputField.GetProperty<Vector4>(InputField::Property::TYPING_TEXT_COLOR), Color::BLUE, TEST_LOCATION);

  // TYPING_FONT_FAMILY
  inputField.SetProperty(InputField::Property::TYPING_FONT_FAMILY, "Arial");
  DALI_TEST_EQUALS(inputField.GetProperty<Dali::String>(InputField::Property::TYPING_FONT_FAMILY), std::string("Arial"), TEST_LOCATION);

  // TYPING_FONT_SIZE
  inputField.SetProperty(InputField::Property::TYPING_FONT_SIZE, 20.0f);
  // TODO: Enable once UTC provides a font client for FONT_SIZE property resolution.
  // DALI_TEST_EQUALS(inputField.GetProperty<float>(InputField::Property::TYPING_FONT_SIZE), 20.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);

  // TYPING_FONT_WEIGHT
  inputField.SetProperty(InputField::Property::TYPING_FONT_WEIGHT, Text::FontWeight::BOLD);
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontWeight>(InputField::Property::TYPING_FONT_WEIGHT), Text::FontWeight::BOLD, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::TYPING_FONT_WEIGHT, "LIGHT");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontWeight>(InputField::Property::TYPING_FONT_WEIGHT), Text::FontWeight::LIGHT, TEST_LOCATION);

  // TYPING_FONT_WIDTH
  inputField.SetProperty(InputField::Property::TYPING_FONT_WIDTH, Text::FontWidth::EXPANDED);
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontWidth>(InputField::Property::TYPING_FONT_WIDTH), Text::FontWidth::EXPANDED, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::TYPING_FONT_WIDTH, "CONDENSED");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontWidth>(InputField::Property::TYPING_FONT_WIDTH), Text::FontWidth::CONDENSED, TEST_LOCATION);

  // TYPING_FONT_SLANT
  inputField.SetProperty(InputField::Property::TYPING_FONT_SLANT, Text::FontSlant::ITALIC);
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontSlant>(InputField::Property::TYPING_FONT_SLANT), Text::FontSlant::ITALIC, TEST_LOCATION);

  inputField.SetProperty(InputField::Property::TYPING_FONT_SLANT, "OBLIQUE");
  DALI_TEST_EQUALS(inputField.GetProperty<Text::FontSlant>(InputField::Property::TYPING_FONT_SLANT), Text::FontSlant::OBLIQUE, TEST_LOCATION);

  END_TEST;
}

// Localization test helpers for InputField
namespace
{

bool InputFieldLocalizationOverride(StringView resourceId, StringView domain, Dali::String& outString)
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

void CleanupInputFieldLocalization(InputField& inputField)
{
  inputField.ClearTranslatablePlaceholder();
  UiLocalizationManager::Get().ClearLocalizedStringOverride();
  UiLocalizationManager::Get().SetBypassEnabled(false);
  UiLocalizationManager::Get().SetDefaultDomain("");
}

} // anonymous namespace

int UtcDaliInputFieldSetTranslatablePlaceholderDefaultDomainP(void)
{
  TestApplication application;
  InputField inputField = InputField::New();
  application.GetScene().Add(inputField);

  UiLocalizationManager locManager = UiLocalizationManager::Get();
  locManager.SetLocalizedStringOverride(&InputFieldLocalizationOverride);

  inputField.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER");
  DALI_TEST_EQUALS(inputField.GetTranslatablePlaceholder(), "IDS_INPUT_PLACEHOLDER", TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);

  CleanupInputFieldLocalization(inputField);
  END_TEST;
}

int UtcDaliInputFieldSetTranslatablePlaceholderExplicitDomainP(void)
{
  TestApplication application;
  InputField inputField = InputField::New();
  application.GetScene().Add(inputField);

  UiLocalizationManager locManager = UiLocalizationManager::Get();
  locManager.SetLocalizedStringOverride(&InputFieldLocalizationOverride);

  inputField.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER", "domainA");
  DALI_TEST_EQUALS(inputField.GetTranslatablePlaceholder(), "IDS_INPUT_PLACEHOLDER", TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Placeholder A", TEST_LOCATION);

  // Change default domain - explicit domain binding should remain
  locManager.SetDefaultDomain("domainB");
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Placeholder A", TEST_LOCATION);

  CleanupInputFieldLocalization(inputField);
  END_TEST;
}

int UtcDaliInputFieldSetTranslatablePlaceholderDefaultDomainAfterExplicitDomainP(void)
{
  TestApplication application;
  InputField inputField = InputField::New();
  application.GetScene().Add(inputField);

  UiLocalizationManager locManager = UiLocalizationManager::Get();
  locManager.SetLocalizedStringOverride(&InputFieldLocalizationOverride);

  // Set default domain to domainB
  locManager.SetDefaultDomain("domainB");

  // First, set with explicit domainA
  inputField.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER", "domainA");
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Placeholder A", TEST_LOCATION);

  // Now call SetTranslatablePlaceholder(resourceId) without domain.
  // This should use default domain (domainB), NOT reuse the previous explicit domainA.
  inputField.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER");
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Placeholder B", TEST_LOCATION);

  CleanupInputFieldLocalization(inputField);
  END_TEST;
}

int UtcDaliInputFieldClearTranslatablePlaceholderP(void)
{
  TestApplication application;
  InputField inputField = InputField::New();
  application.GetScene().Add(inputField);

  UiLocalizationManager locManager = UiLocalizationManager::Get();
  locManager.SetLocalizedStringOverride(&InputFieldLocalizationOverride);

  inputField.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER");
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);

  inputField.ClearTranslatablePlaceholder();
  // Current placeholder value is maintained after clear
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);
  DALI_TEST_EQUALS(inputField.GetTranslatablePlaceholder(), Dali::String(), TEST_LOCATION);

  // RefreshBindings should not change the placeholder after clear
  locManager.RefreshBindings();
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);

  CleanupInputFieldLocalization(inputField);
  END_TEST;
}

int UtcDaliInputFieldGetInputMethodContextP(void)
{
  UiTestApplication application;
  InputField inputField = InputField::New();
  DALI_TEST_CHECK(inputField);

  // Get the InputMethodContext - it should not be empty after control is created
  InputMethodContext context = inputField.GetInputMethodContext();
  DALI_TEST_CHECK(context);

  // Calling GetInputMethodContext() twice should return the same context handle
  InputMethodContext context2 = inputField.GetInputMethodContext();
  DALI_TEST_CHECK(context2);
  DALI_TEST_CHECK(context == context2);

  END_TEST;
}

int UtcDaliInputFieldSetPlaceholderDoesNotClearTranslatablePlaceholderP(void)
{
  TestApplication application;
  InputField inputField = InputField::New();
  application.GetScene().Add(inputField);

  UiLocalizationManager locManager = UiLocalizationManager::Get();
  locManager.SetLocalizedStringOverride(&InputFieldLocalizationOverride);

  inputField.SetTranslatablePlaceholder("IDS_INPUT_PLACEHOLDER");
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);

  inputField.SetPlaceholder("Manual Placeholder");
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Manual Placeholder", TEST_LOCATION);
  // TranslatablePlaceholder binding is still active
  DALI_TEST_EQUALS(inputField.GetTranslatablePlaceholder(), "IDS_INPUT_PLACEHOLDER", TEST_LOCATION);

  // RefreshBindings overwrites Placeholder with localized string
  locManager.RefreshBindings();
  DALI_TEST_EQUALS(inputField.GetPlaceholder(), "Placeholder Default", TEST_LOCATION);

  CleanupInputFieldLocalization(inputField);
  END_TEST;
}

int UtcDaliInputFieldTextGradientDefaultsP(void)
{
  UiTestApplication application;
  InputField       field = InputField::New();

  DALI_TEST_EQUALS(field.GetTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetPlaceholderTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetTextGradientBoundsMode(), Text::GradientBoundsMode::CONTENT_BOUND, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldTextGradientSetGetCopyAndBoundsP(void)
{
  UiTestApplication application;
  InputField       field = InputField::New();

  Gradient::Linear source = MakeInputFieldGradient(Color::RED, Color::BLUE);
  field.SetTextGradient(source);
  field.SetTextGradient(source); // Identical authored value is a public no-op.
  ExpectInputFieldGradient(field.GetTextGradient(), Color::RED, Color::BLUE);

  source.SetStartAndEndPosition(Vector2(10.0f, 20.0f), Vector2(30.0f, 40.0f));
  source.SetStopNodes({Gradient::StopNode(0.0f, UiColor(Color::GREEN)),
                       Gradient::StopNode(1.0f, UiColor(Color::YELLOW))});
  ExpectInputFieldGradient(field.GetTextGradient(), Color::RED, Color::BLUE);

  field.SetTextGradientBoundsMode(Text::GradientBoundsMode::VIEW_BOUND);
  DALI_TEST_EQUALS(field.GetTextGradientBoundsMode(), Text::GradientBoundsMode::VIEW_BOUND, TEST_LOCATION);
  field.SetTextGradientBoundsMode(Text::GradientBoundsMode::CONTENT_BOUND);
  DALI_TEST_EQUALS(field.GetTextGradientBoundsMode(), Text::GradientBoundsMode::CONTENT_BOUND, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldTextGradientRadialConicAuthoredP(void)
{
  UiTestApplication application;
  InputField       field = InputField::New();

  field.SetTextGradient(MakeInputFieldRadialGradient());
  ExpectInputFieldRadialGradient(field.GetTextGradient());

  field.SetPlaceholderTextGradient(MakeInputFieldConicGradient());
  ExpectInputFieldConicGradient(field.GetPlaceholderTextGradient());
  END_TEST;
}

int UtcDaliInputFieldTextGradientNormalPlaceholderIndependentP(void)
{
  UiTestApplication application;
  InputField       field = InputField::New();

  field.SetTextGradient(MakeInputFieldGradient(Color::RED, Color::BLUE));
  field.SetPlaceholderTextGradient(MakeInputFieldGradient(Color::GREEN, Color::YELLOW));
  ExpectInputFieldGradient(field.GetTextGradient(), Color::RED, Color::BLUE);
  ExpectInputFieldGradient(field.GetPlaceholderTextGradient(), Color::GREEN, Color::YELLOW);

  field.SetTextGradient(Gradient::Base::None());
  DALI_TEST_EQUALS(field.GetTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  ExpectInputFieldGradient(field.GetPlaceholderTextGradient(), Color::GREEN, Color::YELLOW);

  field.SetPlaceholderTextGradient(Gradient::Base::None());
  DALI_TEST_EQUALS(field.GetPlaceholderTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldTextGradientColorFallbackP(void)
{
  UiTestApplication application;
  InputField       field = InputField::New();

  field.SetTextColor(UiColor(Color::RED));
  field.SetTextGradient(MakeInputFieldGradient(Color::GREEN, Color::YELLOW));
  field.SetTextColor(UiColor(Color::BLUE));
  DALI_TEST_EQUALS(field.GetTextGradient().GetType(), Gradient::Type::LINEAR, TEST_LOCATION);
  field.SetTextGradient(Gradient::Base::None());
  DALI_TEST_EQUALS(field.GetTextColor().GetRgba(), Color::BLUE, TEST_LOCATION);

  field.SetPlaceholderColor(UiColor(Color::CYAN));
  field.SetPlaceholderTextGradient(MakeInputFieldGradient(Color::RED, Color::BLUE));
  field.SetPlaceholderColor(UiColor(Color::MAGENTA));
  DALI_TEST_EQUALS(field.GetPlaceholderTextGradient().GetType(), Gradient::Type::LINEAR, TEST_LOCATION);
  field.SetPlaceholderTextGradient(Gradient::Base::None());
  DALI_TEST_EQUALS(field.GetPlaceholderColor().GetRgba(), Color::MAGENTA, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldTextGradientRejectInvalidP(void)
{
  UiTestApplication application;
  InputField       field = InputField::New();

  Gradient::Linear oneStop(Vector2::ZERO, Vector2::ONE);
  oneStop.SetStopNodes({Gradient::StopNode(0.5f, UiColor(Color::RED))});

  field.SetTextGradient(MakeInputFieldGradient(Color::RED, Color::BLUE));
  field.SetTextGradient(oneStop);
  DALI_TEST_EQUALS(field.GetTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);

  field.SetPlaceholderTextGradient(MakeInputFieldGradient(Color::GREEN, Color::YELLOW));
  field.SetPlaceholderTextGradient(oneStop);
  DALI_TEST_EQUALS(field.GetPlaceholderTextGradient().GetType(), Gradient::Type::NONE, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldTextGradientControlLifecycleP(void)
{
  TestApplication application;

  for(uint32_t iteration = 0u; iteration < 6u; ++iteration)
  {
    InputField field = InputField::New();
    DALI_TEST_CHECK(field);
    field.SetProperty(Actor::Property::SIZE, Vector2(240.0f, 60.0f));
    field.SetPlaceholder("placeholder gradient");
    field.SetTextGradient(MakeInputFieldGradient(Color::RED, Color::BLUE));
    field.SetPlaceholderTextGradient(MakeInputFieldGradient(Color::GREEN, Color::YELLOW));
    field.SetTextGradientBoundsMode(Text::GradientBoundsMode::VIEW_BOUND);

    application.GetScene().Add(field);
    field.SetText("normal text that can scroll horizontally");
    field.SetTextGradient(MakeInputFieldGradient(Color::YELLOW, Color::CYAN));
    field.SetText("");
    field.SetTextGradient(Gradient::Base::None());
    field.SetTextGradientBoundsMode(Text::GradientBoundsMode::CONTENT_BOUND);
    application.GetScene().Remove(field);
    field.Reset();
  }
  END_TEST;
}

int UtcDaliInputFieldTextGradientStartOffsetAnimationP(void)
{
  UiTestApplication application;
  InputField      field = InputField::New();

  Animation noGradientAnimation = Animation::New(0.1f);
  field.Animate(noGradientAnimation)
    .TextGradientStartOffset(0.75f, Duration(0.1f))
    .TextGradientStartOffsetBy(0.1f, Duration(0.1f))
    .PlaceholderTextGradientStartOffset(0.5f, Duration(0.1f))
    .PlaceholderTextGradientStartOffsetBy(0.1f, Duration(0.1f));
  DALI_TEST_EQUALS(field.GetPropertyIndex(TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), Property::INVALID_INDEX, TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetPropertyIndex(PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), Property::INVALID_INDEX, TEST_LOCATION);

  InputFieldAnimationSpec noGradientSpec = InputField::NewAnimationSpec();
  noGradientSpec.TextGradientStartOffset(0.25f, Duration(0.1f))
    .PlaceholderTextGradientStartOffset(0.35f, Duration(0.1f));
  noGradientSpec.ApplyTo(noGradientAnimation, field);
  DALI_TEST_EQUALS(field.GetPropertyIndex(TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), Property::INVALID_INDEX, TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetPropertyIndex(PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), Property::INVALID_INDEX, TEST_LOCATION);

  field.SetTextGradient(MakeInputFieldRadialGradient());
  field.SetPlaceholderTextGradient(MakeInputFieldConicGradient());

  Animation animation = Animation::New(0.1f);
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();
  field.Animate(animation)
    .TextGradientStartOffset(0.75f, Duration(0.1f))
    .PlaceholderTextGradientStartOffset(0.5f, Duration(0.1f));

  const Property::Index normalIndex = field.GetPropertyIndex(TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME);
  const Property::Index placeholderIndex = field.GetPropertyIndex(PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME);
  DALI_TEST_CHECK(normalIndex != Property::INVALID_INDEX);
  DALI_TEST_CHECK(placeholderIndex != Property::INVALID_INDEX);
  DALI_TEST_CHECK(normalIndex != placeholderIndex);
  DALI_TEST_EQUALS(field.GetProperty<float>(normalIndex), 0.125f, EPSILON, TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetProperty<float>(placeholderIndex), -0.25f, EPSILON, TEST_LOCATION);
  animation.Play();
  application.SendNotification();
  application.Render(50);
  application.SendNotification();
  application.Render(50);
  DALI_TEST_CHECK(field.GetProperty<float>(placeholderIndex) > -0.25f);
  animation.Stop();
  application.SendNotification();
  application.Render();

  InputFieldAnimationSpec spec = InputField::NewAnimationSpec();
  spec.TextGradientStartOffsetBy(0.05f, Duration(0.1f))
    .PlaceholderTextGradientStartOffsetBy(0.05f, Duration(0.1f));
  Animation specAnimation = Animation::New(0.1f);
  spec.ApplyTo(specAnimation, field);
  DALI_TEST_EQUALS(field.GetPropertyIndex(TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), normalIndex, TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetPropertyIndex(PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), placeholderIndex, TEST_LOCATION);

  field.SetTextGradient(Gradient::Base::None());
  field.SetPlaceholderTextGradient(Gradient::Base::None());

  Animation afterClearAnimation = Animation::New(0.1f);
  field.Animate(afterClearAnimation)
    .TextGradientStartOffset(0.2f, Duration(0.1f))
    .PlaceholderTextGradientStartOffset(0.3f, Duration(0.1f));
  DALI_TEST_EQUALS(field.GetPropertyIndex(TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), normalIndex, TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetPropertyIndex(PLACEHOLDER_TEXT_GRADIENT_START_OFFSET_PROPERTY_NAME), placeholderIndex, TEST_LOCATION);

  END_TEST;
}

namespace
{
constexpr const char* SCROLLING_PLACEHOLDER = "A long placeholder that can be dragged in the focused input field";
constexpr char        LONG_INPUT[]          = "Long text entered at once must scroll all the way to the active cursor";
constexpr auto        LONG_INPUT_LENGTH     = static_cast<uint32_t>(sizeof(LONG_INPUT) - 1u);
namespace InputMethodIntegration            = Dali::Integration::InputMethodContext;

void RenderInputField(UiTestApplication& application)
{
  application.SendNotification();
  application.Render();
}

template<typename Predicate>
Actor FindFieldDescendant(Actor parent, const Predicate& matches)
{
  for(uint32_t index = 0; index < parent.GetChildCount(); ++index)
  {
    Actor child = parent.GetChildAt(index);
    if(matches(child))
    {
      return child;
    }
    if(Actor descendant = FindFieldDescendant(child, matches))
    {
      return descendant;
    }
  }
  return {};
}

Actor FindInputTextActor(InputField field)
{
  // The fixture uses a glyph atlas for text and solid colors for its other visuals.
  const Actor mesh = FindFieldDescendant(field, [](Actor actor) {
    if(actor.GetRendererCount() == 0u)
    {
      return false;
    }
    const auto textures = actor.GetRendererAt(0u).GetTextures();
    return textures && textures.GetTextureCount() > 0u && textures.GetTexture(0u);
  });
  // The atlas renderer positions the mesh's shared text container.
  return mesh ? mesh.GetParent() : Actor{};
}

Actor GetInputTextActor(InputField field)
{
  const Actor text = FindInputTextActor(field);
  DALI_TEST_CHECK(text);
  return text;
}

float GetInputTextX(InputField field)
{
  return GetInputTextActor(field).GetProperty<Vector3>(Actor::Property::POSITION).x;
}

float GetInputTextWidth(InputField field)
{
  return GetInputTextActor(field).GetProperty<Vector3>(Actor::Property::SIZE).x;
}

float GetInputCursorX(InputField field)
{
  const auto cursorColor = field.GetCursorColor().GetRgba();
  const Actor cursor      = FindFieldDescendant(field, [cursorColor](Actor actor) {
    View view = View::DownCast(actor);
    return view && view.GetRendererCount() > 0u && view.GetProperty<bool>(Actor::Property::VISIBLE) &&
           view.GetBackgroundColor().GetRgba() == cursorColor;
  });
  DALI_TEST_CHECK(cursor);
  return cursor.GetProperty<Vector3>(Actor::Property::POSITION).x;
}

InputField CreatePlaceholderInputField()
{
  InputField field = InputField::New();
  field.SetRequestedWidth(160.0f);
  field.SetRequestedHeight(60.0f);
  field.SetFontSize(20.0f);
  field.SetMaximumLength(LONG_INPUT_LENGTH);
  field.SetFocusable(true);
  field.SetCursorBlinkEnabled(false);
  field.SetCursorColor(UiColor(Color::MAGENTA));
  field.SetTextHandleEnabled(false);
  field.SetPlaceholder(SCROLLING_PLACEHOLDER);
  field.SetShowPlaceholderOnFocus(true);
  return field;
}

void FocusInputField(UiTestApplication& application, InputField field)
{
  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(field));
  RenderInputField(application);
}

void CheckInputCursorVisible(InputField field, float viewportWidth)
{
  const float cursorX = GetInputCursorX(field);
  DALI_TEST_CHECK(cursorX >= -EPSILON && cursorX + field.GetCursorWidth() <= viewportWidth + EPSILON);
}

void PanInputField(UiTestApplication& application, InputField field, float distance, uint32_t& time)
{
  const auto    bounds = field.CalculateScreenBounds();
  const Vector2 start(bounds.x + bounds.width * 0.5f, bounds.y + bounds.height * 0.5f);
  TestStartPan(application, start, start + Vector2(distance * 0.5f, 0.0f), time);
  for(float fraction : {0.625f, 0.75f, 0.875f, 1.0f})
  {
    TestMovePan(application, start + Vector2(distance * fraction, 0.0f), time);
    time += TestGetFrameInterval();
  }
  TestEndPan(application, start + Vector2(distance, 0.0f), time);
  time += TestGetFrameInterval();
  RenderInputField(application);
}

void SendInputFieldKey(UiTestApplication& application, const char* name, const char* text, int code, uint32_t& time)
{
  application.ProcessEvent(Dali::Integration::KeyEvent(
    name, name, text, code, 0, time, Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE));
  RenderInputField(application);
  time += TestGetFrameInterval();
}

void SendInputFieldIme(UiTestApplication& application, InputField field, InputMethodIntegration::EventType event, const char* text)
{
  auto context = field.GetInputMethodContext();
  InputMethodIntegration::KeyboardEventReceivedSignal(context).Emit(context, InputMethodIntegration::EventData(event, Dali::String(text), 0, 0));
  RenderInputField(application);
}
} // namespace

int UtcDaliInputFieldHiddenPlaceholderAfterDeleteP(void)
{
  UiTestApplication application;
  InputField        field = CreatePlaceholderInputField();
  field.SetShowPlaceholderOnFocus(false);
  field.SetTextOverflowMode(Text::OverflowMode::ELLIPSIS);
  application.GetScene().Add(field);
  RenderInputField(application);
  DALI_TEST_CHECK(FindInputTextActor(field));

  FocusInputField(application, field);
  DALI_TEST_CHECK(!FindInputTextActor(field));
  uint32_t time = 100u;
  SendInputFieldKey(application, "a", "a", 38, time);
  DALI_TEST_CHECK(FindInputTextActor(field));
  SendInputFieldKey(application, "BackSpace", "", DALI_KEY_BACKSPACE, time);
  DALI_TEST_CHECK(field.GetText().Empty());
  DALI_TEST_CHECK(!FindInputTextActor(field));

  FocusManager::Get().ClearFocus();
  RenderInputField(application);
  DALI_TEST_CHECK(FindInputTextActor(field));

  END_TEST;
}

int UtcDaliInputFieldFirstKeyAfterPlaceholderPanP(void)
{
  UiTestApplication application;

  struct Case
  {
    Text::OverflowMode overflow;
    Text::Alignment    alignment;
    bool               rtl;
    bool               panBack;
  };
  const Case cases[] = {
    {Text::OverflowMode::ELLIPSIS, Text::Alignment::START, false, false},
    {Text::OverflowMode::CLIP, Text::Alignment::START, false, true},
    {Text::OverflowMode::ELLIPSIS, Text::Alignment::CENTER, false, false},
    {Text::OverflowMode::CLIP, Text::Alignment::END, true, false},
  };

  uint32_t time = 100u;
  for(const auto& test : cases)
  {
    InputField field = CreatePlaceholderInputField();
    field.SetHorizontalTextAlignment(test.alignment);
    field.SetTextOverflowMode(test.overflow);
    if(test.rtl)
    {
      field.SetPlaceholder("טקסט מציין מיקום ארוך המשמש לבדיקה של גלילת טקסט בשדה הקלט");
      field.SetProperty(Actor::Property::LAYOUT_DIRECTION, LayoutDirection::RIGHT_TO_LEFT);
      field.SetLayoutDirectionMode(Text::LayoutDirectionMode::INHERIT);
    }
    application.GetScene().Add(field);
    RenderInputField(application);
    FocusInputField(application, field);

    const float viewportWidth = field.CalculateScreenBounds().width;
    const char* first         = test.rtl ? "א" : "a";
    const char* second        = test.rtl ? "ב" : "b";
    SendInputFieldKey(application, "a", first, 38, time);
    const float firstTextX   = GetInputTextX(field);
    const float firstCursorX = GetInputCursorX(field);
    DALI_TEST_CHECK(firstTextX >= -EPSILON && firstTextX + GetInputTextWidth(field) <= viewportWidth + EPSILON);
    CheckInputCursorVisible(field, viewportWidth);
    SendInputFieldKey(application, "b", second, 56, time);
    const float secondTextX   = GetInputTextX(field);
    const float secondCursorX = GetInputCursorX(field);

    for(unsigned int repeat = 0; repeat < 2u; ++repeat)
    {
      SendInputFieldKey(application, "BackSpace", "", DALI_KEY_BACKSPACE, time);
      SendInputFieldKey(application, "BackSpace", "", DALI_KEY_BACKSPACE, time);
      DALI_TEST_CHECK(field.GetText().Empty());

      const float initialX  = GetInputTextX(field);
      const float trailingX = viewportWidth - GetInputTextWidth(field);
      DALI_TEST_CHECK(trailingX < 0.0f);
      const float distance = (initialX > trailingX * 0.5f ? -1.0f : 1.0f) * viewportWidth * 0.4f;
      PanInputField(application, field, distance, time);
      const float pannedX = GetInputTextX(field);
      DALI_TEST_CHECK(std::abs(pannedX - initialX) > EPSILON);
      if(test.panBack)
      {
        PanInputField(application, field, -distance * 0.6f, time);
        const float remaining = std::abs(GetInputTextX(field) - initialX);
        DALI_TEST_CHECK(remaining > EPSILON && remaining < std::abs(pannedX - initialX));
      }

      if(repeat == 0u)
      {
        SendInputFieldKey(application, "a", first, 38, time);
      }
      else
      {
        SendInputFieldIme(application, field, InputMethodIntegration::PRE_EDIT, first);
      }
      DALI_TEST_EQUALS(field.GetText(), Dali::String(first), TEST_LOCATION);
      DALI_TEST_EQUALS(field.GetCursorPosition(), 1u, TEST_LOCATION);
      DALI_TEST_EQUALS(GetInputTextX(field), firstTextX, EPSILON, TEST_LOCATION);
      DALI_TEST_EQUALS(GetInputCursorX(field), firstCursorX, EPSILON, TEST_LOCATION);

      if(repeat != 0u)
      {
        SendInputFieldIme(application, field, InputMethodIntegration::COMMIT, first);
      }
      SendInputFieldKey(application, "b", second, 56, time);
      DALI_TEST_EQUALS(field.GetText(), Dali::String(test.rtl ? "אב" : "ab"), TEST_LOCATION);
      DALI_TEST_EQUALS(field.GetCursorPosition(), 2u, TEST_LOCATION);
      DALI_TEST_EQUALS(GetInputTextX(field), secondTextX, EPSILON, TEST_LOCATION);
      DALI_TEST_EQUALS(GetInputCursorX(field), secondCursorX, EPSILON, TEST_LOCATION);
    }

    FocusManager::Get().ClearFocus();
    field.Unparent();
  }

  END_TEST;
}

int UtcDaliInputFieldLongInputAfterPlaceholderPanP(void)
{
  UiTestApplication application;
  InputField        field = CreatePlaceholderInputField();
  application.GetScene().Add(field);
  RenderInputField(application);
  FocusInputField(application, field);

  const float viewportWidth = field.CalculateScreenBounds().width;
  uint32_t    time          = 100u;
  auto panPlaceholder = [&] {
    DALI_TEST_CHECK(field.GetText().Empty());
    DALI_TEST_CHECK(GetInputTextWidth(field) > viewportWidth);
    const float initialX = GetInputTextX(field);
    PanInputField(application, field, -viewportWidth * 0.4f, time);
    DALI_TEST_CHECK(GetInputTextX(field) < initialX - EPSILON);
  };

  SendInputFieldIme(application, field, InputMethodIntegration::COMMIT, LONG_INPUT);
  const float expectedTextX   = GetInputTextX(field);
  const float expectedCursorX = GetInputCursorX(field);
  DALI_TEST_CHECK(GetInputTextWidth(field) > viewportWidth && expectedTextX < -EPSILON);
  CheckInputCursorVisible(field, viewportWidth);

  auto checkLongInput = [&] {
    DALI_TEST_EQUALS(field.GetText(), Dali::String(LONG_INPUT), TEST_LOCATION);
    DALI_TEST_EQUALS(field.GetCursorPosition(), LONG_INPUT_LENGTH, TEST_LOCATION);
    DALI_TEST_EQUALS(GetInputTextX(field), expectedTextX, EPSILON, TEST_LOCATION);
    DALI_TEST_EQUALS(GetInputCursorX(field), expectedCursorX, EPSILON, TEST_LOCATION);
  };
  checkLongInput();

  field.SetText("");
  RenderInputField(application);
  panPlaceholder();
  SendInputFieldIme(application, field, InputMethodIntegration::PRE_EDIT, LONG_INPUT);
  checkLongInput();
  SendInputFieldIme(application, field, InputMethodIntegration::COMMIT, LONG_INPUT);
  checkLongInput();

  field.SetText("");
  RenderInputField(application);
  panPlaceholder();
  SendInputFieldIme(application, field, InputMethodIntegration::PRE_EDIT, LONG_INPUT);
  SendInputFieldIme(application, field, InputMethodIntegration::COMMIT, "");
  DALI_TEST_CHECK(field.GetText().Empty() && GetInputTextWidth(field) > viewportWidth);

  panPlaceholder();
  SendInputFieldIme(application, field, InputMethodIntegration::COMMIT, LONG_INPUT);
  checkLongInput();

  field.SelectWholeText();
  RenderInputField(application);
  auto& impl = static_cast<Dali::Ui::Integration::InputFieldImpl&>(field.GetImplementation());
  DALI_TEST_EQUALS(impl.CutText(), std::string(LONG_INPUT), TEST_LOCATION);
  RenderInputField(application);
  panPlaceholder();
  impl.PasteText();
  RenderInputField(application);
  checkLongInput();

  END_TEST;
}

int UtcDaliInputFieldRejectedInputKeepsPlaceholderScrollP(void)
{
  UiTestApplication application;
  InputField        field = CreatePlaceholderInputField();
  application.GetScene().Add(field);
  RenderInputField(application);
  FocusInputField(application, field);

  uint32_t    time          = 100u;
  const float viewportWidth = field.CalculateScreenBounds().width;
  const float initialX      = GetInputTextX(field);
  PanInputField(application, field, -viewportWidth * 0.4f, time);
  const float pannedX = GetInputTextX(field);
  DALI_TEST_CHECK(pannedX < initialX - EPSILON);
  auto checkPlaceholder = [&] {
    DALI_TEST_CHECK(field.GetText().Empty());
    DALI_TEST_EQUALS(field.GetCursorPosition(), 0u, TEST_LOCATION);
    DALI_TEST_EQUALS(GetInputTextX(field), pannedX, EPSILON, TEST_LOCATION);
  };

  field.SetMaximumLength(0);
  SendInputFieldKey(application, "a", "a", 38, time);
  checkPlaceholder();
  field.SetMaximumLength(LONG_INPUT_LENGTH);

  Text::InputFilter filter;
  filter.SetAllowPattern("[A-Z]");
  field.SetInputFilter(filter);
  SendInputFieldKey(application, "a", "a", 38, time);
  checkPlaceholder();
  SendInputFieldIme(application, field, InputMethodIntegration::COMMIT, "a");
  checkPlaceholder();

  SendInputFieldIme(application, field, InputMethodIntegration::PRE_EDIT, "");
  checkPlaceholder();
  SendInputFieldIme(application, field, InputMethodIntegration::COMMIT, "");
  checkPlaceholder();

  END_TEST;
}

int UtcDaliInputFieldEditKeepsValidTextScrollP(void)
{
  UiTestApplication application;
  InputField        field = CreatePlaceholderInputField();
  field.SetMaximumLength(LONG_INPUT_LENGTH + 1u);
  field.SetText(LONG_INPUT);
  application.GetScene().Add(field);
  RenderInputField(application);
  FocusInputField(application, field);

  const auto  middle        = LONG_INPUT_LENGTH / 2u;
  const float viewportWidth = field.CalculateScreenBounds().width;
  field.SetCursorPosition(middle);
  RenderInputField(application);
  const float scrolledX = GetInputTextX(field);
  const float cursorX   = GetInputCursorX(field);
  uint32_t    time      = 100u;
  PanInputField(application, field, viewportWidth * (cursorX > viewportWidth * 0.5f ? -0.4f : 0.4f), time);
  const float pannedX = GetInputTextX(field);
  DALI_TEST_CHECK(pannedX < -EPSILON && std::abs(pannedX - scrolledX) > EPSILON);
  const float pannedCursorX = GetInputCursorX(field);
  DALI_TEST_CHECK(pannedCursorX > EPSILON && pannedCursorX + field.GetCursorWidth() < viewportWidth);

  SendInputFieldKey(application, "a", "a", 38, time);
  DALI_TEST_EQUALS(field.GetCursorPosition(), middle + 1u, TEST_LOCATION);
  DALI_TEST_CHECK(GetInputCursorX(field) > pannedCursorX);
  CheckInputCursorVisible(field, viewportWidth);
  // The inserted glyph still fits beside the panned cursor, so the scroll is valid.
  DALI_TEST_EQUALS(GetInputTextX(field), pannedX, EPSILON, TEST_LOCATION);

  SendInputFieldKey(application, "BackSpace", "", DALI_KEY_BACKSPACE, time);
  DALI_TEST_EQUALS(field.GetText(), Dali::String(LONG_INPUT), TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetCursorPosition(), middle, TEST_LOCATION);
  DALI_TEST_CHECK(GetInputTextX(field) < -EPSILON);
  CheckInputCursorVisible(field, viewportWidth);

  END_TEST;
}

int UtcDaliInputFieldKeyboardEditingP(void)
{
  UiTestApplication application;
  InputField field = InputField::New();
  field.SetRequestedWidth(300.0f);
  field.SetRequestedHeight(60.0f);
  field.SetFocusable(true);
  field.SetText("abc");
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(field));
  field.SetCursorPosition(3u);
  DALI_TEST_EQUALS(field.GetCursorPosition(), 3u, TEST_LOCATION);

  Dali::Integration::KeyEvent left(
    "Left", "Left", "", DALI_KEY_CURSOR_LEFT, 0, 100u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(left);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetCursorPosition(), 2u, TEST_LOCATION);

  Dali::Integration::KeyEvent backspace(
    "BackSpace", "BackSpace", "", DALI_KEY_BACKSPACE, 0, 200u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(backspace);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("ac"), TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetCursorPosition(), 1u, TEST_LOCATION);

  Dali::Integration::KeyEvent typed(
    "z", "z", "Z", 90, 0, 300u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(typed);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("aZc"), TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetCursorPosition(), 2u, TEST_LOCATION);

  Dali::Integration::KeyEvent selectAll(
    "a", "a", "", 38, Dali::KeyEvent::CTRL, 400u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(selectAll);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetSelectedText(), Dali::String("aZc"), TEST_LOCATION);

  Dali::Integration::KeyEvent replace(
    "q", "q", "Q", 24, 0, 500u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(replace);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("Q"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldKeyboardSelectionAndReadOnlyP(void)
{
  UiTestApplication application;
  InputField field = InputField::New();
  field.SetRequestedWidth(300.0f);
  field.SetRequestedHeight(60.0f);
  field.SetFocusable(true);
  field.SetText("abcd");
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(field));
  field.SetCursorPosition(4u);

  Dali::Integration::KeyEvent selectLeft(
    "Left", "Left", "", DALI_KEY_CURSOR_LEFT, Dali::KeyEvent::SHIFT, 100u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(selectLeft);
  application.ProcessEvent(selectLeft);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetSelectedText(), Dali::String("cd"), TEST_LOCATION);

  Dali::Integration::KeyEvent deleteKey(
    "Delete", "Delete", "", DALI_KEY_DELETE, 0, 200u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(deleteKey);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("ab"), TEST_LOCATION);

  field.SetEditable(false);
  Dali::Integration::KeyEvent typed(
    "z", "z", "Z", 90, 0, 300u,
    Dali::Integration::KeyEvent::DOWN, "", "",
    Device::Class::KEYBOARD, Device::Subclass::NONE);
  application.ProcessEvent(typed);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("ab"), TEST_LOCATION);

  END_TEST;
}

int UtcDaliInputFieldSelectAndClearTextP(void)
{
  UiTestApplication application;
  InputField field = InputField::New();
  field.SetFocusable(true);
  field.SetRequestedWidth(300.0f);
  field.SetRequestedHeight(60.0f);
  field.SetText("hello");
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(field));
  field.SelectText(1u, 4u);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetSelectedText(), Dali::String("ell"), TEST_LOCATION);
  DALI_TEST_EQUALS(field.GetText(), Dali::String("hello"), TEST_LOCATION);
  field.SelectWholeText();
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetSelectedText(), Dali::String("hello"), TEST_LOCATION);
  field.ClearSelection();
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetSelectedText(), Dali::String(""), TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldInputMethodCommitSelectionAndDeleteP(void)
{
  UiTestApplication application;
  InputField field = InputField::New();
  field.SetFocusable(true);
  field.SetRequestedWidth(300.0f);
  field.SetRequestedHeight(60.0f);
  field.SetText("ab");
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(field));
  field.SetCursorPosition(2u);

  InputMethodContext context = field.GetInputMethodContext();
  DALI_TEST_CHECK(context);
  namespace InputMethod = Dali::Integration::InputMethodContext;
  auto commit = InputMethod::EventData(InputMethod::COMMIT, Dali::String("Z"), 0, 0);
  auto result = InputMethod::KeyboardEventReceivedSignal(context).Emit(context, commit);
  DALI_TEST_CHECK(result.update);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("abZ"), TEST_LOCATION);

  auto surrounding = InputMethod::EventData(InputMethod::GET_SURROUNDING, Dali::String(), 0, 0);
  result = InputMethod::KeyboardEventReceivedSignal(context).Emit(context, surrounding);
  DALI_TEST_CHECK(result.update);
  DALI_TEST_EQUALS(result.currentText, Dali::String("abZ"), TEST_LOCATION);

  auto selection = InputMethod::EventData(InputMethod::SELECTION_SET, 0, 2);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, selection);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetSelectedText(), Dali::String("ab"), TEST_LOCATION);

  auto cursor = InputMethod::EventData(InputMethod::SELECTION_SET, 1, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, cursor);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetCursorPosition(), 1u, TEST_LOCATION);

  auto deletion = InputMethod::EventData(InputMethod::DELETE_SURROUNDING, Dali::String(), -1, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, deletion);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("bZ"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldInputMethodPreeditAndFocusP(void)
{
  UiTestApplication application;
  InputField field = InputField::New();
  field.SetFocusable(true);
  field.SetRequestedWidth(300.0f);
  field.SetRequestedHeight(60.0f);
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(field));

  namespace InputMethod = Dali::Integration::InputMethodContext;
  InputMethodContext context = field.GetInputMethodContext();
  DALI_TEST_CHECK(context);
  auto preedit = InputMethod::EventData(InputMethod::PRE_EDIT, Dali::String("a"), 0, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, preedit);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("a"), TEST_LOCATION);

  preedit = InputMethod::EventData(InputMethod::PRE_EDIT, Dali::String("ab"), 0, 2);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, preedit);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("ab"), TEST_LOCATION);

  auto commit = InputMethod::EventData(InputMethod::COMMIT, Dali::String("Q"), 0, 1);
  InputMethod::KeyboardEventReceivedSignal(context).Emit(context, commit);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("Q"), TEST_LOCATION);

  context.StatusChangedSignal().Emit(context, Dali::InputMethodContext::State::SHOW);
  application.SendNotification();
  application.Render();
  context.StatusChangedSignal().Emit(context, Dali::InputMethodContext::State::HIDE);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("Q"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldTouchSelectionGesturesP(void)
{
  UiTestApplication application;
  InputField field = InputField::New();
  field.SetText("alpha beta gamma");
  field.SetRequestedWidth(300.0f);
  field.SetRequestedHeight(60.0f);
  field.SetProperty(Actor::Property::PARENT_ORIGIN, ParentOrigin::TOP_LEFT);
  field.SetProperty(Actor::Property::PIVOT, Pivot::TOP_LEFT);
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();

  TestGenerateTap(application, 40.0f, 30.0f, 100u);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(FocusManager::Get().GetCurrentFocusView() == field);

  TestGenerateTap(application, 40.0f, 30.0f, 300u);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(field.GetCursorPosition() <= field.GetText().Size());
  DALI_TEST_CHECK(field.GetSelectedText().Size() > 0u);

  TestGenerateLongPress(application, 40.0f, 30.0f, 700u);
  application.SendNotification();
  application.Render();
  TestEndLongPress(application, 40.0f, 30.0f, 700u);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(field.GetText().Size() > 0u);
  END_TEST;
}

int UtcDaliInputFieldSelectionAndInputSignalsP(void)
{
  UiTestApplication application;
  InputField control = InputField::New();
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

int UtcDaliInputFieldTypingStyleAccessorsP(void)
{
  UiTestApplication application;
  InputField field = InputField::New();
  field.SetText("field text");
  field.SetRequestedWidth(240.0f);
  field.SetRequestedHeight(60.0f);
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(field.CursorPositionChangedSignal().Empty());
  DALI_TEST_CHECK(field.TypingStyleChangedSignal().Empty());

  auto& impl = static_cast<Dali::Ui::Integration::InputFieldImpl&>(field.GetImplementation());
  impl.SetFontSizeScale(1.25f);
  DALI_TEST_EQUALS(impl.GetFontSizeScale(), 1.25f, TEST_LOCATION);
  impl.SetLetterSpacing(2.0f);
  DALI_TEST_EQUALS(impl.GetLetterSpacing(), 2.0f, TEST_LOCATION);
  DALI_TEST_CHECK(impl.GetFontSize() > 0.0f);
  END_TEST;
}

int UtcDaliInputFieldClipboardCopyCutPasteP(void)
{
  UiTestApplication application;
  InputField field = InputField::New();
  field.SetFocusable(true);
  field.SetText("green blue");
  field.SetRequestedWidth(240.0f);
  field.SetRequestedHeight(60.0f);
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(FocusManager::Get().SetCurrentFocusView(field));
  auto& impl = static_cast<Dali::Ui::Integration::InputFieldImpl&>(field.GetImplementation());

  field.SelectText(0u, 5u);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetSelectedText(), Dali::String("green"), TEST_LOCATION);
  DALI_TEST_EQUALS(impl.CopyText(), std::string("green"), TEST_LOCATION);
  field.SelectText(6u, 10u);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetSelectedText(), Dali::String("blue"), TEST_LOCATION);
  DALI_TEST_EQUALS(impl.CutText(), std::string("blue"), TEST_LOCATION);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("green "), TEST_LOCATION);

  impl.PasteText();
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(field.GetText(), Dali::String("green blue"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldPasswordClipboardP(void)
{
  UiTestApplication application;
  InputField        field = InputField::New();
  field.SetFocusable(true);
  field.SetRequestedWidth(240.0f);
  field.SetRequestedHeight(60.0f);
  application.GetScene().Add(field);
  RenderInputField(application);
  FocusInputField(application, field);
  auto& impl = static_cast<Dali::Ui::Integration::InputFieldImpl&>(field.GetImplementation());

  auto SendShortcut = [&](const char* name, int code)
  {
    Dali::Integration::KeyEvent shortcut(name, name, "", code, Dali::KeyEvent::CTRL, 400u,
                                         Dali::Integration::KeyEvent::DOWN, "", "",
                                         Device::Class::KEYBOARD, Device::Subclass::NONE);
    application.ProcessEvent(shortcut);
    RenderInputField(application);
  };

  for(auto mode : {Text::PasswordMode::HIDE_ALL, Text::PasswordMode::REVEAL_LAST_CHARACTER})
  {
    field.SetPasswordMode(Text::PasswordMode::NONE);
    field.SetText("green blue");
    RenderInputField(application);
    field.SelectText(0u, 5u);
    RenderInputField(application);
    DALI_TEST_EQUALS(impl.CopyText(), std::string("green"), TEST_LOCATION);

    field.SetPasswordMode(mode);
    field.SelectText(6u, 10u);
    RenderInputField(application);
    DALI_TEST_EQUALS(field.GetSelectedTextStart(), 6u, TEST_LOCATION);
    DALI_TEST_EQUALS(field.GetSelectedTextEnd(), 10u, TEST_LOCATION);
    DALI_TEST_CHECK(impl.CopyText().empty());
    DALI_TEST_CHECK(impl.CutText().empty());
    SendShortcut("c", 54);
    SendShortcut("Insert", 118);
    SendShortcut("x", 53);
    DALI_TEST_EQUALS(field.GetText(), Dali::String("green blue"), TEST_LOCATION);
    DALI_TEST_EQUALS(field.GetSelectedTextStart(), 6u, TEST_LOCATION);
    DALI_TEST_EQUALS(field.GetSelectedTextEnd(), 10u, TEST_LOCATION);

    // Pasting must replace the selection with the original clipboard contents.
    SendShortcut("v", 55);
    DALI_TEST_EQUALS(field.GetText(), Dali::String("green green"), TEST_LOCATION);
  }
  FocusManager::Get().ClearFocus();
  END_TEST;
}

int UtcDaliInputFieldPasswordSelectedTextLifetimeP(void)
{
  UiTestApplication application;
  InputField        field = InputField::New();
  field.SetFocusable(true);
  field.SetRequestedWidth(400.0f);
  field.SetRequestedHeight(60.0f);
  application.GetScene().Add(field);
  RenderInputField(application);
  FocusInputField(application, field);

  for(auto mode : {Text::PasswordMode::NONE, Text::PasswordMode::HIDE_ALL, Text::PasswordMode::REVEAL_LAST_CHARACTER})
  {
    field.SetPasswordMode(mode);
    field.SetText("[01234567890123456789]");
    RenderInputField(application);
    field.SelectText(1u, 21u);
    RenderInputField(application);
    const auto selected = field.GetSelectedText();
    field.SetText("");
    RenderInputField(application);
    DALI_TEST_EQUALS(field.GetSelectedText(), Dali::String(""), TEST_LOCATION);
    DALI_TEST_EQUALS(selected, Dali::String("01234567890123456789"), TEST_LOCATION);
  }
  FocusManager::Get().ClearFocus();
  END_TEST;
}

int UtcDaliInputFieldPasswordFilteredEditingP(void)
{
  UiTestApplication application;
  InputField        field = InputField::New();
  field.SetFocusable(true);
  field.SetRequestedWidth(240.0f);
  field.SetRequestedHeight(60.0f);
  field.SetPasswordMode(Text::PasswordMode::HIDE_ALL);
  application.GetScene().Add(field);
  RenderInputField(application);
  FocusInputField(application, field);

  uint32_t time = 100u;
  SendInputFieldKey(application, "a", "a", 38, time);
  Text::InputFilter filter;
  filter.SetAllowPattern("[a-z]");
  filter.SetDenyPattern("b");
  field.SetInputFilter(filter);
  SendInputFieldKey(application, "1", "1", 10, time);
  SendInputFieldKey(application, "b", "b", 56, time);
  SendInputFieldKey(application, "c", "c", 54, time);
  DALI_TEST_EQUALS(field.GetText(), Dali::String("ac"), TEST_LOCATION);

  SendInputFieldIme(application, field, InputMethodIntegration::PRE_EDIT, "d");
  SendInputFieldIme(application, field, InputMethodIntegration::COMMIT, "b2ef");
  DALI_TEST_EQUALS(field.GetText(), Dali::String("acef"), TEST_LOCATION);
  SendInputFieldKey(application, "BackSpace", "", DALI_KEY_BACKSPACE, time);
  DALI_TEST_EQUALS(field.GetText(), Dali::String("ace"), TEST_LOCATION);
  FocusManager::Get().ClearFocus();
  END_TEST;
}

int UtcDaliInputFieldTypingStyleSelectionAndBackgroundP(void)
{
  UiTestApplication application;
  InputField field = InputField::New();
  field.SetText("sample text");
  field.SetRequestedWidth(240.0f);
  field.SetRequestedHeight(60.0f);
  field.SetBackgroundColor(UiColor(Color::CYAN));
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();

  auto& impl = static_cast<Dali::Ui::Integration::InputFieldImpl&>(field.GetImplementation());
  Vector4 background = Color::TRANSPARENT;
  impl.GetControlBackgroundColor(background);
  DALI_TEST_EQUALS(background, Color::CYAN, TEST_LOCATION);

  int signalCount = 0;
  Text::TypingStyle::Mask observedMask = Text::TypingStyle::NONE;
  field.TypingStyleChangedSignal().Connect(&application, [&](View, Text::TypingStyle::Mask mask)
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

  field.SelectText(0u, 6u);
  application.SendNotification();
  application.Render();
  const Dali::Ui::Integration::Text::Uint32Pair selection = impl.GetTextSelectionRange();
  DALI_TEST_EQUALS(selection.first, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(selection.second, 6u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliInputFieldStyledAnchorLookupP(void)
{
  UiTestApplication application;
  InputField field = InputField::New();
  field.SetRequestedWidth(240.0f);
  field.SetRequestedHeight(60.0f);
  field.SetStyledText(Text::StyledText::FromMarkup("<a href='help'>Help</a> text"));
  application.GetScene().Add(field);
  application.SendNotification();
  application.Render();

  auto& impl = static_cast<Dali::Ui::Integration::InputFieldImpl&>(field.GetImplementation());
  auto& anchorControl = static_cast<Dali::Ui::Integration::Text::AnchorControlInterface&>(impl);
  std::string href;
  DALI_TEST_CHECK(anchorControl.AnchorClicked(1u, href));
  DALI_TEST_EQUALS(href, std::string("help"), TEST_LOCATION);
  DALI_TEST_CHECK(!anchorControl.AnchorClicked(100u, href));
  END_TEST;
}

int UtcDaliInputFieldEditableImeFocusCycleP(void)
{
  UiTestApplication application;
  InputField        control = InputField::New();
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

int UtcDaliInputFieldReadOnlyImeFocusCycleP(void)
{
  UiTestApplication application;
  InputField        control = InputField::New();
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
