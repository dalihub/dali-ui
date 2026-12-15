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

// CLASS HEADER
#include <dali-ui-foundation/internal/text/hyphenator.h>

// EXTERNAL INCLUDES

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/text/character-set-conversion.h>

#include <cstring> // for strcmp

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Text
{
const char* UTF8 = "UTF-8";

std::string GetHyphenationLocale(TextAbstraction::Hyphenation& hyphenation, const std::string& language)
{
  // Explicit input is already canonical at the Text Integration boundary.
  // SystemDefault bypasses this conversion and passes nullptr to the backend.
  std::string locale(language);
  size_t      start = locale.find('-');
  while(start != std::string::npos)
  {
    locale[start++]     = '_';
    const size_t end    = locale.find('-', start);
    const size_t length = (end == std::string::npos ? locale.size() : end) - start;
    for(size_t index = start; index < start + length; ++index)
    {
      if((length == 2u || (length == 4u && index == start)) && locale[index] >= 'a' && locale[index] <= 'z')
      {
        locale[index] += 'A' - 'a';
      }
    }
    start = end;
  }
  if(!locale.empty() && hyphenation.GetDictionaryEncoding(locale.c_str()))
  {
    return locale;
  }
  // Only an explicit language-only English request may use the English default.
  if(locale == "en" && hyphenation.GetDictionaryEncoding("en_US"))
  {
    return "en_US";
  }
  return {};
}

Vector<bool> GetWordHyphens(TextAbstraction::Hyphenation& hyphenation, const Character* word, Length wordSize,
                            const char* lang)
{
  Vector<bool> hyphens;

  if(0u == wordSize || word == nullptr || (lang && !*lang))
  {
    // Nothing to do if there are no characters.
    return hyphens;
  }

  // first get the needed encoding
  std::string text;
  const char* dictionaryEncodingName = hyphenation.GetDictionaryEncoding(lang);
  if(DALI_LIKELY(dictionaryEncodingName) && strcmp(dictionaryEncodingName, UTF8) == 0)
  {
    Utf32ToUtf8(word, wordSize, text);
  }
  else
  {
    text = std::string((char*)word, (size_t)(wordSize * sizeof(Character)));
  }

  return hyphenation.GetWordHyphens(text.c_str(), (int)text.length(), lang);
}

} // namespace Text

} // namespace Ui

} //namespace DALI_NAMESPACE
