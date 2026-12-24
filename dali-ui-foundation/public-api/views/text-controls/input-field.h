#pragma once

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
#include <dali/public-api/adaptor-framework/input-method-context.h>
#include <functional>

// INTERNAL INCLUDES
#include <dali-ui-foundation/public-api/dali-ui-common.h>
#include <dali-ui-foundation/public-api/gradient/gradient-base.h>
#include <dali-ui-foundation/public-api/text/font-variation/font-variation.h>
#include <dali-ui-foundation/public-api/text/input-field-properties.h>
#include <dali-ui-foundation/public-api/text/input-filter.h>
#include <dali-ui-foundation/public-api/text/style/line-through.h>
#include <dali-ui-foundation/public-api/text/style/outline.h>
#include <dali-ui-foundation/public-api/text/style/shadow.h>
#include <dali-ui-foundation/public-api/text/style/underline.h>
#include <dali-ui-foundation/public-api/text/styled-text/styled-text.h>
#include <dali-ui-foundation/public-api/text/text-enumerations.h>
#include <dali-ui-foundation/public-api/types/ui-color.h>
#include <dali-ui-foundation/public-api/views/view.h>

namespace DALI_NAMESPACE
{

namespace Ui
{
class InputFieldAnimationBridge;
class InputFieldAnimationSpec;

namespace Integration
{
class InputFieldImpl;
}

// @ANIMATION_CONFIG(InputField, View, 3_0.0)
/**
 * @brief InputField is a single-line editable text view.
 *
 * It supports user interaction for text input and editing,
 * and handles text layout and rendering.
 * @SINCE_3_0.0
 */
class DALI_UI_API InputField : public View
{
public:
  /**
   * @brief Property indices for InputField.
   *
   * @SINCE_3_0.0
   * @note See Dali::Ui::Text::InputFieldPropertyIndex for the underlying property definitions.
   */
  struct Property
  {
    enum
    {
      TEXT                                 = Text::InputFieldPropertyIndex::TEXT,
      FONT_FAMILY                          = Text::InputFieldPropertyIndex::FONT_FAMILY,
      FONT_SIZE                            = Text::InputFieldPropertyIndex::FONT_SIZE,
      TEXT_COLOR                           = Text::InputFieldPropertyIndex::TEXT_COLOR,
      HORIZONTAL_ALIGNMENT                 = Text::InputFieldPropertyIndex::HORIZONTAL_ALIGNMENT,
      VERTICAL_ALIGNMENT                   = Text::InputFieldPropertyIndex::VERTICAL_ALIGNMENT,
      OVERFLOW_MODE                        = Text::InputFieldPropertyIndex::OVERFLOW_MODE,
      PLACEHOLDER                          = Text::InputFieldPropertyIndex::PLACEHOLDER,
      PLACEHOLDER_COLOR                    = Text::InputFieldPropertyIndex::PLACEHOLDER_COLOR,
      SHOW_PLACEHOLDER_ON_FOCUS            = Text::InputFieldPropertyIndex::SHOW_PLACEHOLDER_ON_FOCUS,
      CURSOR_WIDTH                         = Text::InputFieldPropertyIndex::CURSOR_WIDTH,
      CURSOR_COLOR                         = Text::InputFieldPropertyIndex::CURSOR_COLOR,
      CURSOR_BLINK_ENABLED                 = Text::InputFieldPropertyIndex::CURSOR_BLINK_ENABLED,
      CURSOR_BLINK_INTERVAL                = Text::InputFieldPropertyIndex::CURSOR_BLINK_INTERVAL,
      CURSOR_POSITION                      = Text::InputFieldPropertyIndex::CURSOR_POSITION,
      SELECTION_ENABLED                    = Text::InputFieldPropertyIndex::SELECTION_ENABLED,
      SELECTION_COLOR                      = Text::InputFieldPropertyIndex::SELECTION_COLOR,
      SELECTED_TEXT                        = Text::InputFieldPropertyIndex::SELECTED_TEXT,
      SELECTED_TEXT_START                  = Text::InputFieldPropertyIndex::SELECTED_TEXT_START,
      SELECTED_TEXT_END                    = Text::InputFieldPropertyIndex::SELECTED_TEXT_END,
      TEXT_HANDLE_ENABLED                  = Text::InputFieldPropertyIndex::TEXT_HANDLE_ENABLED,
      TEXT_HANDLE_COLOR                    = Text::InputFieldPropertyIndex::TEXT_HANDLE_COLOR,
      CURSOR_HANDLE_IMAGE                  = Text::InputFieldPropertyIndex::CURSOR_HANDLE_IMAGE,
      CURSOR_HANDLE_PRESSED_IMAGE          = Text::InputFieldPropertyIndex::CURSOR_HANDLE_PRESSED_IMAGE,
      SELECTION_HANDLE_IMAGE_LEFT          = Text::InputFieldPropertyIndex::SELECTION_HANDLE_IMAGE_LEFT,
      SELECTION_HANDLE_IMAGE_RIGHT         = Text::InputFieldPropertyIndex::SELECTION_HANDLE_IMAGE_RIGHT,
      SELECTION_HANDLE_PRESSED_IMAGE_LEFT  = Text::InputFieldPropertyIndex::SELECTION_HANDLE_PRESSED_IMAGE_LEFT,
      SELECTION_HANDLE_PRESSED_IMAGE_RIGHT = Text::InputFieldPropertyIndex::SELECTION_HANDLE_PRESSED_IMAGE_RIGHT,
      MAXIMUM_LENGTH                       = Text::InputFieldPropertyIndex::MAXIMUM_LENGTH,
      PASSWORD_MODE                        = Text::InputFieldPropertyIndex::PASSWORD_MODE,
      PASSWORD_MASK_CHARACTER              = Text::InputFieldPropertyIndex::PASSWORD_MASK_CHARACTER,
      PASSWORD_REVEAL_DURATION             = Text::InputFieldPropertyIndex::PASSWORD_REVEAL_DURATION,
      EDITABLE                             = Text::InputFieldPropertyIndex::EDITABLE,
      LAYOUT_DIRECTION_MODE                = Text::InputFieldPropertyIndex::LAYOUT_DIRECTION_MODE,
      FONT_WEIGHT                          = Text::InputFieldPropertyIndex::FONT_WEIGHT,
      FONT_WIDTH                           = Text::InputFieldPropertyIndex::FONT_WIDTH,
      FONT_SLANT                           = Text::InputFieldPropertyIndex::FONT_SLANT,
      TEXT_BACKGROUND_COLOR                = Text::InputFieldPropertyIndex::TEXT_BACKGROUND_COLOR,
      MINIMUM_FONT_SIZE_SCALE              = Text::InputFieldPropertyIndex::MINIMUM_FONT_SIZE_SCALE,
      MAXIMUM_FONT_SIZE_SCALE              = Text::InputFieldPropertyIndex::MAXIMUM_FONT_SIZE_SCALE,
      SYSTEM_FONT_SIZE_SCALE_ENABLED       = Text::InputFieldPropertyIndex::SYSTEM_FONT_SIZE_SCALE_ENABLED,
      TYPING_TEXT_COLOR                    = Text::InputFieldPropertyIndex::TYPING_TEXT_COLOR,
      TYPING_FONT_FAMILY                   = Text::InputFieldPropertyIndex::TYPING_FONT_FAMILY,
      TYPING_FONT_SIZE                     = Text::InputFieldPropertyIndex::TYPING_FONT_SIZE,
      TYPING_FONT_WEIGHT                   = Text::InputFieldPropertyIndex::TYPING_FONT_WEIGHT,
      TYPING_FONT_WIDTH                    = Text::InputFieldPropertyIndex::TYPING_FONT_WIDTH,
      TYPING_FONT_SLANT                    = Text::InputFieldPropertyIndex::TYPING_FONT_SLANT
    };
  };

public: // Creation & Destruction
  /**
   * @brief Creates an uninitialized InputField handle.
   *
   * Only derived versions can be instantiated. Calling member
   * functions with an uninitialized Dali::Object is not allowed.
   * @SINCE_3_0.0
   */
  InputField();

  /**
   * @brief Creates an initialized InputField.
   *
   * @SINCE_3_0.0
   * @return A handle to a newly allocated Dali resource
   */
  static InputField New();

  /**
   * @brief Copy constructor.
   *
   * Creates another handle that points to the same real object.
   * @SINCE_3_0.0
   * @param[in] inputField Handle to copy
   */
  InputField(const InputField& inputField);

  /**
   * @brief Move constructor.
   *
   * @SINCE_3_0.0
   * @param[in] rhs Handle to move
   */
  InputField(InputField&& rhs) noexcept;

  /**
   * @brief Virtual destructor.
   *
   * This is non-virtual since derived Handle types must not contain data or virtual methods.
   * @SINCE_3_0.0
   */
  ~InputField();

public: // Operators
  /**
   * @brief Copy assignment operator.
   *
   * Changes this handle to point to another real object.
   * @SINCE_3_0.0
   * @param[in] handle Object to assign this to
   * @return Reference to this
   */
  InputField& operator=(const InputField& handle);

  /**
   * @brief Move assignment operator.
   *
   * @SINCE_3_0.0
   * @param[in] rhs Object to assign this to
   * @return Reference to this
   */
  InputField& operator=(InputField&& rhs) noexcept;

  DALI_UI_VIEW_WITH(InputField)

public: // Static Methods
  /**
   * @brief Downcasts a handle to InputField handle.
   *
   * If handle points to an InputField, the downcast produces a valid handle.
   * If not, the returned handle is left uninitialized.
   *
   * @SINCE_3_0.0
   * @param[in] handle Handle to an object
   * @return A handle to an InputField or an uninitialized handle
   */
  static InputField DownCast(BaseHandle handle);

public: // Text Size Measurement
  /**
   * @brief Returns the natural size required to lay out the text.
   *
   * @SINCE_3_0.0
   * @return The natural size, including padding.
   */
  Vector3 GetNaturalSize() const;

public: // Setters for chaining
  /**
   * @brief Sets the text.
   *
   * @SINCE_3_0.0
   * @param[in] text The text to display in UTF-8 format.
   */
  void SetText(const Dali::String& text);

  /**
   * @brief Gets the text.
   *
   * @note This method returns the original, unmasked text even when
   * password mode is enabled. The caller is responsible for handling
   * sensitive information securely and minimizing its lifetime.
   *
   * @SINCE_3_0.0
   * @return The text currently set on the inputField in UTF-8 format.
   */
  Dali::String GetText() const;

  /**
   * @brief Replaces the current editable text with styled text.
   *
   * The plain text is taken from the StyledText snapshot, and supported visual
   * spans are applied as the initial editable style runs. Subsequent user
   * editing and typing style changes may update the internal style runs. This
   * API does not provide StyledText round-tripping; use GetText() to retrieve
   * plain text.
   *
   * Text edits update the ranges of surviving span attachments. SetText()
   * clears the styled text state.
   *
   * @SINCE_3_0.0
   * @param[in] styledText The styled text snapshot to apply.
   */
  void SetStyledText(const Text::StyledText& styledText);

  /**
   * @brief Sets the font family of the text.
   *
   * @SINCE_3_0.0
   * @param[in] fontFamily The requested font family to use.
   */
  void SetFontFamily(const Dali::String& fontFamily);

  /**
   * @brief Gets the font family of the text.
   *
   * @SINCE_3_0.0
   * @return The font family currently set on the inputField.
   */
  Dali::String GetFontFamily() const;

  /**
   * @brief Sets the font size of the text.
   *
   * @SINCE_3_0.0
   * @param[in] fontSize The font size in pixels.
   */
  void SetFontSize(float fontSize);

  /**
   * @brief Gets the font size of the text.
   *
   * @SINCE_3_0.0
   * @return The font size currently set on the inputField, in pixels.
   */
  float GetFontSize() const;

  /**
   * @brief Sets the color of the text.
   *
   * @SINCE_3_0.0
   * @param[in] color The required text color value.
   */
  void SetTextColor(const UiColor& color);

  /**
   * @brief Gets the color of the text.
   *
   * @SINCE_3_0.0
   * @return The text color currently set on the inputField.
   */
  UiColor GetTextColor();

  /**
   * @brief Sets the gradient used to fill the default monochrome text glyphs.
   *
   * A renderable gradient replaces TextColor RGBA, including alpha, for
   * monochrome glyphs that otherwise use the default text color. Explicit
   * foreground colors, color glyphs, embedded items, and text decorations are
   * not replaced. Password masking glyphs are treated as
   * default monochrome glyphs and receive the gradient.
   *
   * Changing TextColor while a gradient is active does not clear the gradient.
   * Setting Gradient::Base::None(), or a gradient with fewer than two stops,
   * clears the gradient and restores the latest TextColor.
   *
   * Linear, Radial, and Conic gradients are supported, including their units,
   * spread method, start offset, and stop alpha values.
   * Gradient::Units::OBJECT_BOUNDING_BOX uses normalized coordinates in the
   * selected bounds, from (-0.5, -0.5) to (0.5, 0.5), while
   * Gradient::Units::USER_SPACE uses pixel coordinates in the same bounds.
   *
   * @SINCE_3_0.0
   * @param[in] gradient The authored gradient value.
   */
  void SetTextGradient(const Gradient::Base& gradient);

  /**
   * @brief Gets the text gradient.
   *
   * @SINCE_3_0.0
   * @return The authored text gradient, or Type::NONE if no gradient is set.
   */
  Gradient::Base GetTextGradient() const;

  /**
   * @brief Sets the bounds used to evaluate text and placeholder gradients.
   *
   * The default is Text::GradientBoundsMode::CONTENT_BOUND. It uses the actual
   * laid-out extents of the currently displayed text or placeholder. During
   * horizontal scrolling, the gradient moves with the text content so a glyph
   * keeps the same gradient color.
   *
   * Text::GradientBoundsMode::VIEW_BOUND uses the full InputField view bounds,
   * including padding. Scrolling glyphs then move below a gradient fixed to the
   * control view; the clipping or stencil rectangle does not reduce the bounds.
   *
   * The selected mode is shared by the normal and placeholder gradients.
   *
   * @SINCE_3_0.0
   * @param[in] mode The text gradient bounds mode.
   */
  void SetTextGradientBoundsMode(Text::GradientBoundsMode mode);

  /**
   * @brief Gets the shared bounds mode used for text and placeholder gradients.
   *
   * @SINCE_3_0.0
   * @return The current text gradient bounds mode.
   */
  Text::GradientBoundsMode GetTextGradientBoundsMode() const;

  /**
   * @brief Sets the horizontal alignment of the text within the inputField.
   *
   * @SINCE_3_0.0
   * @param[in] alignment The horizontal text alignment.
   */
  void SetHorizontalTextAlignment(Text::Alignment alignment);

  /**
   * @brief Gets the horizontal text alignment.
   *
   * @SINCE_3_0.0
   * @return The horizontal text alignment.
   */
  Text::Alignment GetHorizontalTextAlignment() const;

  /**
   * @brief Sets the vertical alignment of the text within the inputField.
   *
   * @SINCE_3_0.0
   * @param[in] alignment The vertical text alignment.
   */
  void SetVerticalTextAlignment(Text::Alignment alignment);

  /**
   * @brief Gets the vertical text alignment.
   *
   * @SINCE_3_0.0
   * @return The vertical text alignment.
   */
  Text::Alignment GetVerticalTextAlignment() const;

  /**
   * @brief Sets the overflow mode.
   *
   * @SINCE_3_0.0
   * @param[in] mode The overflow mode to apply.
   */
  void SetTextOverflowMode(Text::OverflowMode mode);

  /**
   * @brief Gets the overflow mode.
   *
   * @SINCE_3_0.0
   * @return The current overflow mode.
   */
  Text::OverflowMode GetTextOverflowMode() const;

  /**
   * @brief Sets the placeholder text displayed when the input field is empty.
   *
   * @SINCE_3_0.0
   * @param[in] text The placeholder text in UTF-8 encoding.
   */
  void SetPlaceholder(const Dali::String& text);

  /**
   * @brief Gets the placeholder text.
   *
   * @SINCE_3_0.0
   * @return The placeholder text in UTF-8 encoding.
   */
  Dali::String GetPlaceholder() const;

  /**
   * @brief Sets the color of the placeholder text.
   *
   * @SINCE_3_0.0
   * @param[in] color The placeholder text color as a UiColor.
   */
  void SetPlaceholderColor(const UiColor& color);

  /**
   * @brief Gets the color of the placeholder text.
   *
   * @SINCE_3_0.0
   * @return The placeholder text color as a UiColor.
   */
  UiColor GetPlaceholderColor();

  /**
   * @brief Sets the gradient used to fill the default monochrome placeholder glyphs.
   *
   * While the placeholder is displayed, a renderable gradient replaces
   * PlaceholderColor RGB and preserves PlaceholderColor alpha as an opacity
   * multiplier. Changing PlaceholderColor does not clear the gradient.
   * Setting Gradient::Base::None(), or a gradient with fewer than two stops,
   * restores the latest PlaceholderColor.
   *
   * This authored value is independent of the normal text gradient.
   * Linear, Radial, and Conic gradients have the same support as TextGradient.
   *
   * @SINCE_3_0.0
   * @param[in] gradient The authored placeholder gradient value.
   */
  void SetPlaceholderTextGradient(const Gradient::Base& gradient);

  /**
   * @brief Gets the placeholder text gradient.
   *
   * @SINCE_3_0.0
   * @return The authored placeholder gradient, or Type::NONE if none is set.
   */
  Gradient::Base GetPlaceholderTextGradient() const;

  /**
   * @brief Sets whether the placeholder text is shown when the input field has focus.
   *
   * @SINCE_3_0.0
   * @param[in] enabled True to show the placeholder text when focused, false otherwise.
   */
  void SetShowPlaceholderOnFocus(bool enabled);

  /**
   * @brief Returns whether the placeholder text is shown when the input field has focus.
   *
   * @SINCE_3_0.0
   * @return True if the placeholder text is shown when focused, false otherwise.
   */
  bool IsPlaceholderShownOnFocus() const;

  /**
   * @brief Sets the width of the text cursor.
   *
   * @SINCE_3_0.0
   * @param[in] width The cursor width in pixels.
   */
  void SetCursorWidth(int width);

  /**
   * @brief Gets the width of the text cursor.
   *
   * @SINCE_3_0.0
   * @return The cursor width in pixels.
   */
  int GetCursorWidth() const;

  /**
   * @brief Sets the color of the text cursor
   *
   * This color is applied to both primary and secondary cursors
   * when a split cursor is shown in bidirectional text.
   *
   * @SINCE_3_0.0
   * @param[in] color The cursor color as a UiColor.
   */
  void SetCursorColor(const UiColor& color);

  /**
   * @brief Gets the color of the text cursor.
   *
   * @SINCE_3_0.0
   * @return The cursor color as a UiColor.
   */
  UiColor GetCursorColor();

  /**
   * @brief Sets whether the cursor should blink.
   *
   * @SINCE_3_0.0
   * @param[in] enabled True to enable cursor blinking, false otherwise.
   */
  void SetCursorBlinkEnabled(bool enabled);

  /**
   * @brief Returns whether the cursor is set to blink.
   *
   * @SINCE_3_0.0
   * @return True if cursor blinking is enabled, false otherwise.
   */
  bool IsCursorBlinkEnabled() const;

  /**
   * @brief Sets the time interval in seconds between cursor on and off states.
   *
   * @SINCE_3_0.0
   * @param[in] interval The cursor blink interval in seconds.
   */
  void SetCursorBlinkInterval(float interval);

  /**
   * @brief Returns the time interval in seconds between cursor on and off states.
   *
   * @SINCE_3_0.0
   * @return The cursor blink interval in seconds.
   */
  float GetCursorBlinkInterval() const;

  /**
   * @brief Sets the cursor position.
   *
   * The position is specified as a character index in the current text.
   *
   * @SINCE_3_0.0
   * @param[in] position The cursor position.
   */
  void SetCursorPosition(uint32_t position);

  /**
   * @brief Returns the current cursor position.
   *
   * The returned value is the character index in the current text.
   *
   * @SINCE_3_0.0
   * @return The current cursor position.
   */
  uint32_t GetCursorPosition() const;

  /**
   * @brief Sets whether text selection is enabled.
   *
   * @SINCE_3_0.0
   * @param[in] enabled True to enable text selection, false otherwise.
   */
  void SetSelectionEnabled(bool enabled);

  /**
   * @brief Returns whether text selection is enabled.
   *
   * @SINCE_3_0.0
   * @return True if text selection is enabled, false otherwise.
   */
  bool IsSelectionEnabled() const;

  /**
   * @brief Sets the highlight color of the selected text region.
   *
   * @SINCE_3_0.0
   * @param[in] color The selection highlight color as a UiColor.
   */
  void SetSelectionColor(const UiColor& color);

  /**
   * @brief Gets the highlight color of the selected text region.
   *
   * @SINCE_3_0.0
   * @return The selection highlight color as a UiColor.
   */
  UiColor GetSelectionColor();

  /**
   * @brief Sets whether text editing handles are enabled.
   *
   * Text editing handles include the cursor handle (shown below the insertion cursor)
   * and the left/right selection handles (shown at both ends of the selected text range).
   *
   * @SINCE_3_0.0
   * @param[in] enabled True to enable text editing handles, false otherwise.
   */
  void SetTextHandleEnabled(bool enabled);

  /**
   * @brief Returns whether text editing handles are enabled.
   *
   * @SINCE_3_0.0
   * @return True if text editing handles are enabled, false otherwise.
   */
  bool IsTextHandleEnabled() const;

  /**
   * @brief Sets the color of the text editing handles.
   *
   * This color is applied to both the cursor handle and the left/right selection handles.
   *
   * @SINCE_3_0.0
   * @param[in] color The text editing handle color as a UiColor.
   */
  void SetTextHandleColor(const UiColor& color);

  /**
   * @brief Gets the color of the text editing handles.
   *
   * @SINCE_3_0.0
   * @return The text editing handle color as a UiColor.
   */
  UiColor GetTextHandleColor() const;

  /**
   * @brief Sets the cursor handle image.
   *
   * The cursor handle is shown below the insertion cursor when there is no selection range.
   *
   * @SINCE_3_0.0
   * @param[in] image The cursor handle image URL.
   */
  void SetCursorHandleImage(const Dali::String& image);

  /**
   * @brief Gets the cursor handle image.
   *
   * @SINCE_3_0.0
   * @return The cursor handle image URL.
   */
  Dali::String GetCursorHandleImage() const;

  /**
   * @brief Sets the pressed cursor handle image.
   *
   * The cursor handle is shown below the insertion cursor when there is no selection range.
   *
   * @SINCE_3_0.0
   * @param[in] image The pressed cursor handle image URL.
   */
  void SetCursorHandlePressedImage(const Dali::String& image);

  /**
   * @brief Gets the pressed cursor handle image.
   *
   * @SINCE_3_0.0
   * @return The pressed cursor handle image URL.
   */
  Dali::String GetCursorHandlePressedImage() const;

  /**
   * @brief Sets the left selection handle image.
   *
   * The selection handle is shown at the left bound of the selected text range.
   *
   * @SINCE_3_0.0
   * @param[in] image The left selection handle image URL.
   */
  void SetSelectionHandleImageLeft(const Dali::String& image);

  /**
   * @brief Gets the left selection handle image.
   *
   * @SINCE_3_0.0
   * @return The left selection handle image URL.
   */
  Dali::String GetSelectionHandleImageLeft() const;

  /**
   * @brief Sets the right selection handle image.
   *
   * The selection handle is shown at the right bound of the selected text range.
   *
   * @SINCE_3_0.0
   * @param[in] image The right selection handle image URL.
   */
  void SetSelectionHandleImageRight(const Dali::String& image);

  /**
   * @brief Gets the right selection handle image.
   *
   * @SINCE_3_0.0
   * @return The right selection handle image URL.
   */
  Dali::String GetSelectionHandleImageRight() const;

  /**
   * @brief Sets the pressed left selection handle image.
   *
   * The selection handle is shown at the left bound of the selected text range.
   *
   * @SINCE_3_0.0
   * @param[in] image The pressed left selection handle image URL.
   */
  void SetSelectionHandlePressedImageLeft(const Dali::String& image);

  /**
   * @brief Gets the pressed left selection handle image.
   *
   * @SINCE_3_0.0
   * @return The pressed left selection handle image URL.
   */
  Dali::String GetSelectionHandlePressedImageLeft() const;

  /**
   * @brief Sets the pressed right selection handle image.
   *
   * The selection handle is shown at the right bound of the selected text range.
   *
   * @SINCE_3_0.0
   * @param[in] image The pressed right selection handle image URL.
   */
  void SetSelectionHandlePressedImageRight(const Dali::String& image);

  /**
   * @brief Gets the pressed right selection handle image.
   *
   * @SINCE_3_0.0
   * @return The pressed right selection handle image URL.
   */
  Dali::String GetSelectionHandlePressedImageRight() const;

  /**
   * @brief Sets the maximum number of characters that can be entered into the InputField.
   *
   * @SINCE_3_0.0
   * @param[in] length The maximum number of characters allowed.
   */
  void SetMaximumLength(int length);

  /**
   * @brief Gets the maximum number of characters allowed in the InputField.
   *
   * @SINCE_3_0.0
   * @return The maximum character count.
   */
  int GetMaximumLength() const;

  /**
   * @brief Sets the input filter.
   *
   * The input filter defines allow and deny patterns used to filter text
   * before it is inserted.
   *
   * If an allow pattern is set, input that does not match the pattern is rejected.
   * If a deny pattern is set, input that matches the pattern is rejected.
   *
   * If both patterns are set, input must match the allow pattern and must not
   * match the deny pattern.
   *
   * @SINCE_3_0.0
   * @note This filter is applied to inserted input, such as user input, input
   * method commits, and paste operations. It is not applied when text is set
   * directly with SetText().
   * Pass Text::InputFilter::None() to clear the input filter.
   *
   * @param[in] inputFilter The input filter to apply.
   */
  void SetInputFilter(const Text::InputFilter& inputFilter);

  /**
   * @brief Gets the input filter.
   *
   * @SINCE_3_0.0
   * @return The current input filter, or Text::InputFilter::None() if not set.
   */
  Text::InputFilter GetInputFilter() const;

  /**
   * @brief Sets the password display mode.
   *
   * - PasswordMode::NONE: Password masking is not used. The input text is displayed as-is.
   * - PasswordMode::HIDE_ALL: All input characters are displayed using the password mask character.
   * - PasswordMode::REVEAL_LAST_CHARACTER: The last entered character is briefly displayed
   *   for the password reveal duration, then replaced with the password mask character.
   *
   * In both masked modes, copy and cut leave the clipboard and selection unchanged.
   * Users can still select text and paste into an editable field.
   *
   * @SINCE_3_0.0
   * @param[in] mode The password display mode.
   * @return This input field.
   */
  void SetPasswordMode(Text::PasswordMode mode);

  /**
   * @brief Gets the current password display mode.
   *
   * @SINCE_3_0.0
   * @return The current password display mode.
   */
  Text::PasswordMode GetPasswordMode() const;

  /**
   * @brief Sets the password mask character as a Unicode code point.
   *
   * This character is used to mask the password text when PasswordMode is
   * HIDE_ALL or REVEAL_LAST_CHARACTER.
   *
   * The parameter is a Unicode code point. For example:
   * - '*' is U+002A (0x2A)
   * - '•' is U+2022 (0x2022)
   *
   * @SINCE_3_0.0
   * @note Although the parameter type is uint32_t, only valid Unicode code points
   *       should be used. When setting this property via the property system,
   *       Property::INTEGER is used, so only code points within the int range
   *       can be safely passed through the property system.
   *
   * @param[in] character The Unicode code point of the password mask character.
   * @return This input field.
   */
  void SetPasswordMaskCharacter(uint32_t character);

  /**
   * @brief Gets the password mask character as a Unicode code point.
   *
   * @SINCE_3_0.0
   * @return The Unicode code point of the password mask character.
   */
  uint32_t GetPasswordMaskCharacter() const;

  /**
   * @brief Sets the password reveal duration in milliseconds.
   *
   * This value is used when PasswordMode is REVEAL_LAST_CHARACTER to determine
   * how long the last entered character remains visible before being masked.
   *
   * A duration of 0 means the character is immediately masked.
   *
   * @SINCE_3_0.0
   * @param[in] duration The password reveal duration in milliseconds.
   * @return This input field.
   */
  void SetPasswordRevealDuration(uint32_t duration);

  /**
   * @brief Gets the password reveal duration in milliseconds.
   *
   * @SINCE_3_0.0
   * @return The password reveal duration in milliseconds.
   */
  uint32_t GetPasswordRevealDuration() const;

  /**
   * @brief Sets whether the InputField can be edited by user interaction.
   *
   * @SINCE_3_0.0
   * @param[in] editable True to allow editing, false otherwise.
   */
  void SetEditable(bool editable);

  /**
   * @brief Returns whether the InputField can be edited by user interaction.
   *
   * @SINCE_3_0.0
   * @return True if the InputField is editable, false otherwise.
   */
  bool IsEditable() const;

  /**
   * @brief Sets how the layout direction of the text is resolved.
   *
   * - LayoutDirectionMode::CONTENTS:
   *   The layout direction is determined from the text content itself.
   *
   * - LayoutDirectionMode::INHERIT:
   *   The layout direction is inherited from the parent view.
   *
   * - LayoutDirectionMode::LOCALE:
   *   The layout direction is determined based on the system locale.
   *
   * @SINCE_3_0.0
   * @note The default layout direction mode of InputField is LayoutDirectionMode::INHERIT.
   *
   * @param[in] mode The LayoutDirectionMode used to determine the text layout direction.
   */
  void SetLayoutDirectionMode(Text::LayoutDirectionMode mode);

  /**
   * @brief Gets the current layout direction mode.
   *
   * @SINCE_3_0.0
   * @return The LayoutDirectionMode used to resolve the text layout direction.
   */
  Text::LayoutDirectionMode GetLayoutDirectionMode() const;

  /**
   * @brief Sets the font weight.
   *
   * @SINCE_3_0.0
   * @param[in] weight The font weight.
   */
  void SetFontWeight(Text::FontWeight weight);

  /**
   * @brief Returns the font weight.
   *
   * @SINCE_3_0.0
   * @return The font weight.
   */
  Text::FontWeight GetFontWeight() const;

  /**
   * @brief Sets the font width.
   *
   * @SINCE_3_0.0
   * @param[in] width The font width.
   */
  void SetFontWidth(Text::FontWidth width);

  /**
   * @brief Returns the font width.
   *
   * @SINCE_3_0.0
   * @return The font width.
   */
  Text::FontWidth GetFontWidth() const;

  /**
   * @brief Sets the font slant.
   *
   * @SINCE_3_0.0
   * @param[in] slant The font slant.
   */
  void SetFontSlant(Text::FontSlant slant);

  /**
   * @brief Returns the font slant.
   *
   * @SINCE_3_0.0
   * @return The font slant.
   */
  Text::FontSlant GetFontSlant() const;

  /**
   * @brief Sets the background color behind the text.
   *
   * The background is rendered behind the glyphs of the text.
   *
   * @SINCE_3_0.0
   * @param[in] color The text background color.
   *
   * @return This input field.
   */
  void SetTextBackgroundColor(const UiColor& color);

  /**
   * @brief Gets the background color behind the text.
   *
   * @SINCE_3_0.0
   * @return The current text background color.
   */
  UiColor GetTextBackgroundColor() const;

  /**
   * @brief Clears the text background color.
   *
   * Disables the text background and removes the previously set color.
   * @SINCE_3_0.0
   */
  void ClearTextBackgroundColor();

  /**
   * @brief Sets the underline style.
   *
   * Pass Text::Underline::None() to clear the underline style.
   *
   * @SINCE_3_0.0
   * @param[in] underline The underline configuration.
   */
  void SetTextUnderline(const Text::Underline& underline);

  /**
   * @brief Gets the underline style.
   *
   * @SINCE_3_0.0
   * @return The current underline style, or Text::Underline::None() if not set.
   */
  Text::Underline GetTextUnderline() const;

  /**
   * @brief Sets the shadow style.
   *
   * Pass Text::Shadow::None() to clear the shadow style.
   *
   * @SINCE_3_0.0
   * @param[in] shadow The shadow configuration.
   */
  void SetTextShadow(const Text::Shadow& shadow);

  /**
   * @brief Gets the shadow style.
   *
   * @SINCE_3_0.0
   * @return The current shadow style, or Text::Shadow::None() if not set.
   */
  Text::Shadow GetTextShadow() const;

  /**
   * @brief Sets the outline style.
   *
   * Pass Text::Outline::None() to clear the outline style.
   *
   * @SINCE_3_0.0
   * @param[in] outline The outline configuration.
   */
  void SetTextOutline(const Text::Outline& outline);

  /**
   * @brief Gets the outline style.
   *
   * @SINCE_3_0.0
   * @return The current outline style, or Text::Outline::None() if not set.
   */
  Text::Outline GetTextOutline() const;

  /**
   * @brief Sets the line-through style.
   *
   * Pass Text::LineThrough::None() to clear the line-through style.
   *
   * @SINCE_3_0.0
   * @param[in] lineThrough The line-through configuration.
   */
  void SetTextLineThrough(const Text::LineThrough& lineThrough);

  /**
   * @brief Gets the line-through style.
   *
   * @SINCE_3_0.0
   * @return The current line-through style, or Text::LineThrough::None() if not set.
   */
  Text::LineThrough GetTextLineThrough() const;

  /**
   * @brief Sets the minimum font size scale.
   *
   * If this value is greater than the maximum font size scale,
   * the adjusted font size scale follows this minimum value.
   *
   * @SINCE_3_0.0
   * @param[in] scale The minimum font size scale.
   */
  void SetMinimumFontSizeScale(float scale);

  /**
   * @brief Gets the minimum font size scale.
   *
   * @SINCE_3_0.0
   * @return The minimum font size scale.
   */
  float GetMinimumFontSizeScale() const;

  /**
   * @brief Sets the maximum font size scale.
   *
   * If this value is less than the minimum font size scale,
   * the adjusted font size scale follows the minimum font size scale.
   *
   * @SINCE_3_0.0
   * @param[in] scale The maximum font size scale.
   */
  void SetMaximumFontSizeScale(float scale);

  /**
   * @brief Gets the maximum font size scale.
   *
   * @SINCE_3_0.0
   * @return The maximum font size scale.
   */
  float GetMaximumFontSizeScale() const;

  /**
   * @brief Sets whether the system font size scale is applied.
   *
   * When enabled, the system font size scale is used instead of
   * the user-defined font size scale before applying the minimum
   * and maximum constraints.
   *
   * @SINCE_3_0.0
   * @param[in] enabled True to apply the system font size scale, false otherwise.
   */
  void SetSystemFontSizeScaleEnabled(bool enabled);

  /**
   * @brief Gets whether the system font size scale is applied.
   *
   * @SINCE_3_0.0
   * @return True if the system font size scale is applied, otherwise false.
   */
  bool IsSystemFontSizeScaleEnabled() const;

  /**
   * @brief Sets the text color used for typing.
   *
   * If a text range is selected, the color is applied to the selected text.
   * If the selection is collapsed, the color is applied to text inserted after
   * the current cursor position.
   *
   * @SINCE_3_0.0
   * @param[in] color The typing text color.
   * @return This input field.
   */
  void SetTypingTextColor(const UiColor& color);

  /**
   * @brief Gets the text color used for typing.
   *
   * @SINCE_3_0.0
   * @return The typing text color.
   */
  UiColor GetTypingTextColor() const;

  /**
   * @brief Sets the font family used for typing.
   *
   * If a text range is selected, the font family is applied to the selected text.
   * If the selection is collapsed, the font family is applied to text inserted after
   * the current cursor position.
   *
   * @SINCE_3_0.0
   * @param[in] fontFamily The typing font family.
   * @return This input field.
   */
  void SetTypingFontFamily(const Dali::String& fontFamily);

  /**
   * @brief Gets the font family used for typing.
   *
   * @SINCE_3_0.0
   * @return The typing font family.
   */
  Dali::String GetTypingFontFamily() const;

  /**
   * @brief Sets the font size in pixels used for typing.
   *
   * If a text range is selected, the font size is applied to the selected text.
   * If the selection is collapsed, the font size is applied to text inserted after
   * the current cursor position.
   *
   * @SINCE_3_0.0
   * @param[in] fontSize The typing font size in pixels.
   * @return This input field.
   */
  void SetTypingFontSize(float fontSize);

  /**
   * @brief Gets the font size in pixels used for typing.
   *
   * @SINCE_3_0.0
   * @return The typing font size in pixels.
   */
  float GetTypingFontSize() const;

  /**
   * @brief Sets the font weight used for typing.
   *
   * If a text range is selected, the font weight is applied to the selected text.
   * If the selection is collapsed, the font weight is applied to text inserted after
   * the current cursor position.
   *
   * @SINCE_3_0.0
   * @param[in] weight The typing font weight.
   * @return This input field.
   */
  void SetTypingFontWeight(Text::FontWeight weight);

  /**
   * @brief Gets the font weight used for typing.
   *
   * @SINCE_3_0.0
   * @return The typing font weight.
   */
  Text::FontWeight GetTypingFontWeight() const;

  /**
   * @brief Sets the font width used for typing.
   *
   * If a text range is selected, the font width is applied to the selected text.
   * If the selection is collapsed, the font width is applied to text inserted after
   * the current cursor position.
   *
   * @SINCE_3_0.0
   * @param[in] width The typing font width.
   * @return This input field.
   */
  void SetTypingFontWidth(Text::FontWidth width);

  /**
   * @brief Gets the font width used for typing.
   *
   * @SINCE_3_0.0
   * @return The typing font width.
   */
  Text::FontWidth GetTypingFontWidth() const;

  /**
   * @brief Sets the font slant used for typing.
   *
   * If a text range is selected, the font slant is applied to the selected text.
   * If the selection is collapsed, the font slant is applied to text inserted after
   * the current cursor position.
   *
   * @SINCE_3_0.0
   * @param[in] slant The typing font slant.
   * @return This input field.
   */
  void SetTypingFontSlant(Text::FontSlant slant);

  /**
   * @brief Gets the font slant used for typing.
   *
   * @SINCE_3_0.0
   * @return The typing font slant.
   */
  Text::FontSlant GetTypingFontSlant() const;

  /**
   * @brief Sets the font variation axes.
   *
   * This replaces all previously set font variation axes. Passing
   * Text::FontVariation::None() or an empty axis vector clears the font variation.
   *
   * If duplicate axis tags are provided, the last value is used.
   *
   * Unsupported axis tags may be ignored depending on the selected font.
   *
   * @SINCE_3_0.0
   * @param[in] axes The font variation axes.
   */
  void SetFontVariation(const Dali::Vector<Text::FontVariation::Axis>& axes);

  /**
   * @brief Sets the font variation from a settings string.
   *
   * The settings string consists of one or more pairs of axis tags and
   * numeric values separated by commas.
   *
   * Supported formats include:
   * - wght=700,wdth=90 (recommended)
   * - "wght" 700, "wdth" 90
   * - 'wght' 700, 'wdth' 90
   *
   * In quoted formats, the axis tag must be wrapped with single quotes
   * (U+0027) or double quotes (U+0022).
   *
   * Each axis tag must contain exactly four printable ASCII characters
   * in the range U+0020..U+007E. Space is allowed only as trailing
   * characters in the axis tag.
   *
   * If duplicate axis tags are specified, the last value is used.
   *
   * If the input string is empty or invalid, the font variation is not changed.
   * Use SetFontVariation(Text::FontVariation::None()) to clear the font variation.
   *
   * Unsupported axis tags may be ignored depending on the selected font.
   *
   * @SINCE_3_0.0
   * @param[in] settings The font variation settings string.
   */
  void SetFontVariation(const Dali::String& settings);

  /**
   * @brief Returns the font variation axes.
   *
   * @SINCE_3_0.0
   * @return The font variation axes.
   */
  Dali::Vector<Text::FontVariation::Axis> GetFontVariation() const;

  /**
   * @brief Sets the translatable placeholder resource ID.
   *
   * Registers a localization binding that resolves the given resource ID
   * and displays the localized string for the given resourceId as placeholder text.
   *
   * The displayed placeholder is automatically updated when:
   * - UiLocalizationManager::RefreshBindings() is called
   * - The default domain changes
   * - The localization override or bypass mode changes
   *
   * @SINCE_3_0.0
   * @note SetPlaceholder() does not clear the translatable placeholder binding.
   *       Use ClearTranslatablePlaceholder() to remove the binding.
   *
   * @param[in] resourceId The resource ID for the localized string (e.g., "IDS_PLACEHOLDER").
   */
  void SetTranslatablePlaceholder(StringView resourceId);

  /**
   * @brief Sets the translatable placeholder resource ID with an explicit domain.
   *
   * Passing an empty domain makes the binding use the current default domain,
   * equivalent to SetTranslatablePlaceholder(resourceId).
   *
   * @SINCE_3_0.0
   * @param[in] resourceId The resource ID for the localized string (e.g., "IDS_PLACEHOLDER").
   * @param[in] domain The translation domain, or empty to use the default domain.
   */
  void SetTranslatablePlaceholder(StringView resourceId, StringView domain);

  /**
   * @brief Gets the translatable placeholder resource ID.
   *
   * @SINCE_3_0.0
   * @return The resource ID currently set, or an empty string if not set.
   */
  Dali::String GetTranslatablePlaceholder() const;

  /**
   * @brief Clears the translatable placeholder binding.
   *
   * Removes the localization binding from this InputField.
   * The current display placeholder is not changed.
   * Subsequent RefreshBindings() calls will no longer update this InputField's placeholder.
   * @SINCE_3_0.0
   */
  void ClearTranslatablePlaceholder();
  /**
   * @brief Gets the adjusted font size scale used for rendering.
   *
   * The adjusted font size scale is resolved after applying the current
   * minimum and maximum font size scale constraints and, if enabled,
   * the system font size scale.
   *
   * If the minimum font size scale is greater than the maximum font size scale,
   * the minimum font size scale takes precedence and is used as the adjusted scale.
   *
   * @SINCE_3_0.0
   * @return The adjusted font size scale used for rendering.
   */
  float GetAdjustedFontSizeScale() const;

  /**
   * @brief Gets the currently selected text.
   *
   * @SINCE_3_0.0
   * @return The selected text in UTF-8 format.
   */
  Dali::String GetSelectedText() const;

  /**
   * @brief Gets the start index of the currently selected text.
   *
   * @SINCE_3_0.0
   * @return The start index of the selected text.
   */
  uint32_t GetSelectedTextStart() const;

  /**
   * @brief Gets the end index of the currently selected text.
   *
   * @SINCE_3_0.0
   * @return The end index of the selected text.
   */
  uint32_t GetSelectedTextEnd() const;
  /**
   * @brief Selects the text within the specified index range.
   *
   * @SINCE_3_0.0
   * @param[in] startIndex The start index of the selection.
   * @param[in] endIndex The end index of the selection.
   * @return This input field.
   */
  void SelectText(uint32_t startIndex, uint32_t endIndex);

  /**
   * @brief Selects the whole text.
   *
   * @SINCE_3_0.0
   * @return This input field.
   */
  void SelectWholeText();

  /**
   * @brief Clears the current selection.
   *
   * @SINCE_3_0.0
   * @return This input field.
   */
  void ClearSelection();

  /**
   * @brief Gets the input method context used by this input field.
   *
   * The returned context can be used to control input panel behavior and
   * configure application-level input method options.
   *
   * @SINCE_3_0.0
   * @return The input method context.
   */
  InputMethodContext GetInputMethodContext();

public: // Signals
  /**
   * @brief This signal is emitted when the text content changes.
   *
   * @code
   *   void OnTextChanged(View view);
   * @endcode
   * @SINCE_3_0.0
   * @return The signal to connect to.
   */
  Signal<void(View)>& TextChangedSignal();

  /**
   * @brief This signal is emitted when the text input reaches the maximum allowed length.
   *
   * The signal is triggered when an attempt is made to insert additional
   * characters beyond the configured maximum length.
   *
   * @code
   *   void OnMaximumLengthReached(View view);
   * @endcode
   *
   * @SINCE_3_0.0
   * @return The signal to connect to.
   */
  Signal<void(View)>& MaximumLengthReachedSignal();

  /**
   * @brief This signal is emitted when input is rejected by the input filter.
   *
   * The signal is triggered when an attempt is made to insert text that does
   * not match the allow pattern, or matches the deny pattern.
   *
   * @code
   *   void OnInputRejected(View view, Text::InputFilter::RejectReason reason);
   * @endcode
   *
   * The reason indicates whether the input did not match the allow pattern,
   * or matched the deny pattern.
   *
   * @SINCE_3_0.0
   * @return The signal to connect to.
   */
  Signal<void(View, Text::InputFilter::RejectReason)>& InputRejectedSignal();

  /**
   * @brief This signal is emitted when the cursor position changes.
   *
   * @code
   *   void OnCursorPositionChanged(View view, uint32_t position);
   * @endcode
   *
   * @SINCE_3_0.0
   * @param[in] view The view whose cursor position changed.
   * @param[in] position The current cursor position.
   *
   * @return The signal to connect to.
   */
  Signal<void(View, uint32_t)>& CursorPositionChangedSignal();

  /**
   * @brief This signal is emitted when text selection starts.
   *
   * @code
   *   void OnSelectionStarted(View view);
   * @endcode
   *
   * @SINCE_3_0.0
   * @return The signal to connect to.
   */
  Signal<void(View)>& SelectionStartedSignal();

  /**
   * @brief This signal is emitted when the text selection changes.
   *
   * @code
   *   void OnSelectionChanged(View view, uint32_t start, uint32_t end);
   * @endcode
   *
   * @SINCE_3_0.0
   * @param[in] view The view whose selection changed.
   * @param[in] start The current selection start index.
   * @param[in] end The current selection end index.
   *
   * @return The signal to connect to.
   */
  Signal<void(View, uint32_t, uint32_t)>& SelectionChangedSignal();

  /**
   * @brief This signal is emitted when the text selection is cleared.
   *
   * @code
   *   void OnSelectionCleared(View view);
   * @endcode
   *
   * @SINCE_3_0.0
   * @return The signal to connect to.
   */
  Signal<void(View)>& SelectionClearedSignal();

  /**
   * @brief This signal is emitted when the current typing style changes.
   *
   * The signal is emitted when the typing style attributes resolved at the
   * current cursor position or selected text range change, for example after
   * cursor movement or selection changes.
   *
   * The mask indicates which typing style attributes changed.
   *
   * @SINCE_3_0.0
   * @note This signal is intended to notify changes detected from the current
   * cursor position or selection, not to mirror every SetTyping*() API call.
   *
   * @code
   *   void OnTypingStyleChanged(View view, Text::TypingStyle::Mask mask);
   * @endcode
   *
   * @return The signal to connect to.
   */
  Signal<void(View, Text::TypingStyle::Mask)>& TypingStyleChangedSignal();

public: // Not intended for application developers
  /// @cond internal
  /**
   * @brief Creates a handle using the Internal implementation.
   *
   * @param[in] implementation The InputField implementation
   */
  explicit InputField(Integration::InputFieldImpl& implementation);

  /**
   * @brief Allows the creation of this InputField from an Internal::CustomActor pointer.
   *
   * @param[in] internal A pointer to the internal CustomActor
   */
  explicit InputField(Dali::Internal::CustomActor* internal);
  /// @endcond

  // @ANIMATABLE_MANUAL(TextGradientStartOffset, float, 3_0.0)
  // @ANIMATABLE_MANUAL(PlaceholderTextGradientStartOffset, float, 3_0.0)
public: // Animation
  /**
   * @brief Creates an InputFieldAnimationBridge for this InputField.
   *
   * @SINCE_3_0.0
   * @param[in] animation The Animation to apply to
   * @return An InputFieldAnimationBridge
   */
  InputFieldAnimationBridge Animate(Animation animation);

  /**
   * @brief Creates a new InputFieldAnimationSpec.
   *
   * @SINCE_3_0.0
   * @return A new InputFieldAnimationSpec
   */
  static InputFieldAnimationSpec NewAnimationSpec();

public:
};

} // namespace Ui

} //namespace DALI_NAMESPACE
