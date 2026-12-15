#ifndef DALI_UI_TEXT_SHAPER_H
#define DALI_UI_TEXT_SHAPER_H

/*
 * Copyright (c) 2024 Samsung Electronics Co., Ltd.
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
#include <dali/devel-api/text-abstraction/font-client.h>
#include <dali/devel-api/text-abstraction/shaping.h>
#include <dali/public-api/common/dali-vector.h>

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/text/font-run.h>
#include <dali-ui-foundation/internal/text/script-run.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Text
{
/**
 * @brief Shapes a character range and inserts its glyph clusters.
 *
 * @param[in] shaping Shaping to use in this function.
 * @param[in] fontClient FontClient to use in this function.
 * @param[in] text Vector of UTF-32 characters.
 * @param[in] lineBreakInfo The line break info.
 * @param[in] scripts Vector containing the script runs for the whole text.
 * @param[in] fonts Vector with validated fonts.
 * @param[in] startCharacterIndex The character from where the text is shaped.
 * @param[in] startGlyphIndex The glyph from where the text is shaped.
 * @param[in] numberOfCharacters The number of characters to be shaped.
 * @param[in,out] glyphs Vector of glyphs in logical cluster order.
 * @param[in,out] glyphToCharacterMap Vector containing the first character in the logical model that each glyph relates
 * to.
 * @param[in,out] charactersPerGlyph Vector containing the number of characters per glyph.
 * @param[in,out] newParagraphGlyphs Vector containing the indices to the new paragraph glyphs.
 * @param[in] language Canonical font selection language; empty preserves system default font selection.
 * @param[in] shapingLanguage HarfBuzz language; empty uses the current system language.
 * Workers pass their owned system language snapshot ("und" if empty) independently of font selection.
 * @return True if shaping completed; false if a nonempty run failed after the
 * bounded default-face recovery attempt. On failure,
 * all glyph output vectors are cleared and the caller must discard derived visual data.
 */
bool ShapeText(TextAbstraction::Shaping&    shaping,
               TextAbstraction::FontClient& fontClient,
               const Vector<Character>&     text,
               const Vector<LineBreakInfo>& lineBreakInfo,
               const Vector<ScriptRun>&     scripts,
               const Vector<FontRun>&       fonts,
               CharacterIndex               startCharacterIndex,
               GlyphIndex                   startGlyphIndex,
               Length                       numberOfCharacters,
               Vector<GlyphInfo>&           glyphs,
               Vector<CharacterIndex>&      glyphToCharacterMap,
               Vector<Length>&              charactersPerGlyph,
               Vector<GlyphIndex>&          newParagraphGlyphs,
               const std::string&           language,
               const std::string&           shapingLanguage);

} // namespace Text

} // namespace Ui

} //namespace DALI_NAMESPACE

#endif // DALI_UI_TEXT_SHAPER_H
