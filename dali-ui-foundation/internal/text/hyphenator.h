#ifndef DALI_UI_TEXT_HYPHENATOR_H
#define DALI_UI_TEXT_HYPHENATOR_H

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
#include <dali/devel-api/text-abstraction/hyphenation.h>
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
 * Gets a vector of booleans that indicates possible hyphen locations.
 *
 * @param[in] hyphenation Hyphenation to use in this function.
 * @param[in] word the word to get possible hyphens for.
 * @param[in] wordSize the number of UTF-32 characters in the word.
 * @param[in] lang Dictionary locale (e.g. "en_US"), or nullptr for the Adaptor's default dictionary.
 *
 * @return vector of boolean, true if possible to hyphenate at this character position.
 */
Vector<bool> GetWordHyphens(TextAbstraction::Hyphenation& hyphenation, const Character* word, Length wordSize,
                            const char* lang);

} // namespace Text

} // namespace Ui

} //namespace DALI_NAMESPACE

#endif // DALI_UI_TEXT_HYPHENATOR_H
