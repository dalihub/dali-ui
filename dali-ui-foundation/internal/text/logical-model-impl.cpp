/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd.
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
#include <dali-ui-foundation/internal/text/logical-model-impl.h>

// EXTERNAL INCLUDES
#include <algorithm>

// INTERNAL INCLUDES
#include <dali-ui-foundation/integration-api/text/input-style.h>
#include <dali-ui-foundation/internal/text/bounded-paragraph-helper-functions.h>
#include <dali-ui-foundation/internal/text/styled-text/gradient-span-data.h>
#include <dali-ui-foundation/internal/text/text-definitions.h>
#include <dali-ui-foundation/internal/text/text-run-container.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Text
{
namespace
{
/**
 * Wipes the given character buffer with zeroes.
 * @note Keep characters volatile to prevent the compiler from optimizing away the stores.
 * @param[in] characters The character buffer to wipe.
 * @param[in] count The number of characters to wipe.
 */
void WipeCharacters(volatile Character* characters, Vector<Character>::SizeType count)
{
  // Keep these stores observable even when the buffer is immediately released.
  for(Vector<Character>::SizeType index = 0u; index < count; ++index)
  {
    characters[index] = 0u;
  }
}
} // unnamed namespace

void FreeFontFamilyNames(Vector<FontDescriptionRun>& fontDescriptionRuns)
{
  for(Vector<FontDescriptionRun>::Iterator it = fontDescriptionRuns.Begin(), endIt = fontDescriptionRuns.End();
      it != endIt; ++it)
  {
    delete[](*it).familyName;
  }

  fontDescriptionRuns.Clear();
}

void FreeAnchors(Vector<Anchor>& anchors)
{
  for(auto&& anchor : anchors)
  {
    delete[] anchor.href;
  }

  anchors.Clear();
}

const std::string& LogicalModel::GetLanguage() const
{
  static const std::string systemDefault;
  return mLanguage ? *mLanguage : systemDefault;
}

void LogicalModel::SetLanguage(const std::string& language, bool retainStorage)
{
  if(language.empty() && (!retainStorage || !mLanguage))
  {
    mLanguage.reset();
  }
  else if(mLanguage)
  {
    *mLanguage = language;
  }
  else
  {
    mLanguage = std::make_unique<std::string>(language);
  }
}

LogicalModelPtr LogicalModel::New()
{
  return LogicalModelPtr(new LogicalModel());
}

void LogicalModel::SecureClear(bool secure)
{
  if(!secure)
  {
    mText.Clear();
    return;
  }

  // Include unused slots from previous edits without reallocating or reading them.
  mText.ResizeUninitialized(mText.Capacity());
  WipeCharacters(mText.Data(), mText.Count());
  mText.Release();
}

void LogicalModel::EraseText(CharacterIndex start, Length length, bool secure)
{
  if(!length || start >= mText.Count() || length > mText.Count() - start)
  {
    return;
  }
  if(length == mText.Count())
  {
    SecureClear(secure);
    return;
  }

  auto first = mText.Begin() + start;
  if(!secure)
  {
    mText.Erase(first, first + length);
    return;
  }

  // Move the suffix first, then overwrite the old tail while it is still live.
  const auto remaining = mText.Count() - length;
  std::move(first + length, mText.End(), first);
  WipeCharacters(mText.Begin() + remaining, length);
  mText.ResizeUninitialized(remaining);
}

void LogicalModel::ReserveSecureText(Length additionalCharacters)
{
  const auto capacity = mText.Capacity();
  if(!capacity || additionalCharacters <= capacity - mText.Count())
  {
    return;
  }

  Vector<Character> replacement;
  replacement.Reserve(std::max(capacity + capacity, mText.Count() + additionalCharacters));
  replacement.Insert(replacement.End(), mText.Begin(), mText.End());
  SecureClear(true);
  mText.Swap(replacement);
}

Property::Map* LogicalModel::GetVariationsMap()
{
  return mVariationsMap && !mVariationsMap->Empty() ? &*mVariationsMap : nullptr;
}

const Property::Map* LogicalModel::GetVariationsMap() const
{
  return mVariationsMap && !mVariationsMap->Empty() ? &*mVariationsMap : nullptr;
}

Property::Map& LogicalModel::GetOrCreateVariationsMap()
{
  if(!mVariationsMap)
  {
    mVariationsMap.emplace();
  }
  return *mVariationsMap;
}

void LogicalModel::SetVariationsMap(const Property::Map* map)
{
  if(map && !map->Empty())
  {
    GetOrCreateVariationsMap() = *map;
  }
  else if(mVariationsMap)
  {
    mVariationsMap->Clear();
  }
}

Script LogicalModel::GetScript(CharacterIndex characterIndex) const
{
  // If this operation is too slow, consider a binary search.

  const ScriptRun* const scriptRunBuffer = mScriptRuns.Begin();
  for(Length index = 0u, length = static_cast<Dali::Ui::Text::Length>(mScriptRuns.Count()); index < length; ++index)
  {
    const ScriptRun* const scriptRun = scriptRunBuffer + index;

    if((scriptRun->characterRun.characterIndex <= characterIndex) &&
       (characterIndex < scriptRun->characterRun.characterIndex + scriptRun->characterRun.numberOfCharacters))
    {
      return scriptRun->script;
    }
  }

  return TextAbstraction::UNKNOWN;
}

CharacterDirection LogicalModel::GetCharacterDirection(CharacterIndex characterIndex) const
{
  if(characterIndex >= mCharacterDirections.Count())
  {
    // The model has no right to left characters, so the vector of directions is void.
    return false;
  }

  return *(mCharacterDirections.Begin() + characterIndex);
}

CharacterIndex LogicalModel::GetLogicalCursorIndex(CharacterIndex visualCursorIndex)
{
  // The character's directions buffer.
  const CharacterDirection* const modelCharacterDirections = mCharacterDirections.Begin();

  // The bidirectional line info.
  const BidirectionalLineInfoRun* const bidirectionalLineInfo =
    mBidirectionalLineInfo.Begin() + mBidirectionalLineIndex;

  // Whether the paragraph starts with a right to left character.
  const bool isRightToLeftParagraph = bidirectionalLineInfo->direction;

  // The total number of characters of the line.
  const Length lastCharacterIndex =
    bidirectionalLineInfo->characterRun.characterIndex + bidirectionalLineInfo->characterRun.numberOfCharacters;

  CharacterIndex logicalCursorIndex = 0u;

  if(bidirectionalLineInfo->characterRun.characterIndex == visualCursorIndex)
  {
    if(isRightToLeftParagraph)
    {
      logicalCursorIndex = lastCharacterIndex;
    }
    else // else logical position is the first of the line.
    {
      logicalCursorIndex = bidirectionalLineInfo->characterRun.characterIndex;
    }
  }
  else if(lastCharacterIndex == visualCursorIndex)
  {
    if(isRightToLeftParagraph)
    {
      logicalCursorIndex = bidirectionalLineInfo->characterRun.characterIndex;
    }
    else // else logical position is the number of characters.
    {
      logicalCursorIndex = lastCharacterIndex;
    }
  }
  else
  {
    // Get the character indexed by  index - 1 and index
    // and calculate the logical position according the directions of
    // both characters and the direction of the paragraph.

    const CharacterIndex previousVisualCursorIndex = visualCursorIndex - 1u;
    const CharacterIndex previousLogicalCursorIndex =
      bidirectionalLineInfo->characterRun.characterIndex +
      (bidirectionalLineInfo->visualToLogicalMap
         ? *(bidirectionalLineInfo->visualToLogicalMap +
             static_cast<std::size_t>(previousVisualCursorIndex -
                                      bidirectionalLineInfo->characterRun.characterIndex))
         : 0u);
    const CharacterIndex currentLogicalCursorIndex =
      bidirectionalLineInfo->characterRun.characterIndex +
      (bidirectionalLineInfo->visualToLogicalMap
         ? *(bidirectionalLineInfo->visualToLogicalMap +
             static_cast<std::size_t>(visualCursorIndex - bidirectionalLineInfo->characterRun.characterIndex))
         : 0u);

    const CharacterDirection previousCharacterDirection = *(modelCharacterDirections + previousLogicalCursorIndex);
    const CharacterDirection currentCharacterDirection  = *(modelCharacterDirections + currentLogicalCursorIndex);

    if(previousCharacterDirection == currentCharacterDirection)
    {
      // Both glyphs have the same direction.
      if(previousCharacterDirection)
      {
        logicalCursorIndex = previousLogicalCursorIndex;
      }
      else
      {
        logicalCursorIndex = currentLogicalCursorIndex;
      }
    }
    else
    {
      if(isRightToLeftParagraph)
      {
        if(currentCharacterDirection)
        {
          logicalCursorIndex = currentLogicalCursorIndex + 1u;
        }
        else
        {
          logicalCursorIndex = previousLogicalCursorIndex;
        }
      }
      else
      {
        if(previousCharacterDirection)
        {
          logicalCursorIndex = currentLogicalCursorIndex;
        }
        else
        {
          logicalCursorIndex = previousLogicalCursorIndex + 1u;
        }
      }
    }
  }

  return logicalCursorIndex;
}

CharacterIndex LogicalModel::GetLogicalCharacterIndex(CharacterIndex visualCharacterIndex)
{
  // The bidirectional line info.
  const BidirectionalLineInfoRun* const bidirectionalLineInfo =
    mBidirectionalLineInfo.Begin() + mBidirectionalLineIndex;

  return bidirectionalLineInfo->characterRun.characterIndex +
         (bidirectionalLineInfo->visualToLogicalMap
            ? *(bidirectionalLineInfo->visualToLogicalMap +
                static_cast<std::size_t>(visualCharacterIndex - bidirectionalLineInfo->characterRun.characterIndex))
            : 0u);
}

bool LogicalModel::FetchBidirectionalLineInfo(CharacterIndex characterIndex)
{
  // The number of bidirectional lines.
  const Length numberOfBidirectionalLines = static_cast<Dali::Ui::Text::Length>(mBidirectionalLineInfo.Count());

  if(0u == numberOfBidirectionalLines)
  {
    // If there is no bidirectional info.
    return false;
  }

  // Find the bidi line where the character is laid-out.

  const BidirectionalLineInfoRun* const bidirectionalLineInfoBuffer = mBidirectionalLineInfo.Begin();

  // Check first if the character is in the previously fetched line.

  BidirectionalLineRunIndex bidiLineIndex                 = 0u;
  CharacterIndex            lastCharacterOfRightToLeftRun = 0u;
  if(mBidirectionalLineIndex < numberOfBidirectionalLines)
  {
    const BidirectionalLineInfoRun& bidiLineRun = *(bidirectionalLineInfoBuffer + mBidirectionalLineIndex);

    const CharacterIndex lastCharacterOfRunPlusOne =
      bidiLineRun.characterRun.characterIndex + bidiLineRun.characterRun.numberOfCharacters;
    if((bidiLineRun.characterRun.characterIndex <= characterIndex) && (characterIndex < lastCharacterOfRunPlusOne))
    {
      // The character is in the previously fetched bidi line.
      return true;
    }
    else
    {
      // The character is not in the previously fetched line.
      // Set the bidi line index from where to start the fetch.

      if(characterIndex < bidiLineRun.characterRun.characterIndex)
      {
        // Start the fetch from the beginning.
        bidiLineIndex = 0u;
      }
      else
      {
        // Start the fetch from the next line.
        bidiLineIndex                 = mBidirectionalLineIndex + 1u;
        lastCharacterOfRightToLeftRun = lastCharacterOfRunPlusOne - 1u;
      }
    }
  }

  // The character has not been found in the previously fetched bidi line.
  for(Vector<BidirectionalLineInfoRun>::ConstIterator it    = bidirectionalLineInfoBuffer + bidiLineIndex,
                                                      endIt = mBidirectionalLineInfo.End();
      it != endIt; ++it, ++bidiLineIndex)
  {
    const BidirectionalLineInfoRun& bidiLineRun = *it;

    if((lastCharacterOfRightToLeftRun < characterIndex) && (characterIndex < bidiLineRun.characterRun.characterIndex))
    {
      // The character is not inside a bidi line.
      return false;
    }

    const CharacterIndex lastCharacterOfRunPlusOne =
      bidiLineRun.characterRun.characterIndex + bidiLineRun.characterRun.numberOfCharacters;
    lastCharacterOfRightToLeftRun = lastCharacterOfRunPlusOne - 1u;
    if((bidiLineRun.characterRun.characterIndex <= characterIndex) && (characterIndex < lastCharacterOfRunPlusOne))
    {
      // Bidi line found. Fetch the line.
      mBidirectionalLineIndex = bidiLineIndex;
      return true;
    }
  }

  return false;
}

BidirectionalLineRunIndex LogicalModel::GetBidirectionalLineInfo() const
{
  return mBidirectionalLineIndex;
}

void LogicalModel::UpdateTextStyleRuns(CharacterIndex index, int numberOfCharacters)
{
  const Length totalNumberOfCharacters = static_cast<Dali::Ui::Text::Length>(mText.Count());

  // Process the color runs.
  Vector<ColorRun> removedColorRuns;
  UpdateCharacterRuns<ColorRun>(index, numberOfCharacters, totalNumberOfCharacters, mColorRuns, removedColorRuns);

  if(mGradientSpanData)
  {
    Vector<Internal::GradientSpanCharacterRun> removedGradientSpanRuns;
    UpdateCharacterRuns<Internal::GradientSpanCharacterRun>(index,
                                                            numberOfCharacters,
                                                            totalNumberOfCharacters,
                                                            mGradientSpanData->characterRuns,
                                                            removedGradientSpanRuns);
    if(mGradientSpanData->characterRuns.Empty())
    {
      mGradientSpanData.reset();
    }
  }

  // This is needed until now for underline tag in mark-up processor
  // Process the underlined runs.
  Vector<UnderlinedCharacterRun> removedUnderlinedCharacterRuns;
  UpdateCharacterRuns<UnderlinedCharacterRun>(index, numberOfCharacters, totalNumberOfCharacters,
                                              mUnderlinedCharacterRuns, removedUnderlinedCharacterRuns);

  // Process the strikethrough runs.
  Vector<StrikethroughCharacterRun> removedStrikethroughCharacterRuns;
  UpdateCharacterRuns<StrikethroughCharacterRun>(index, numberOfCharacters, totalNumberOfCharacters,
                                                 mStrikethroughCharacterRuns, removedStrikethroughCharacterRuns);

  // Process the background color runs.
  Vector<ColorRun> removedBackgroundColorRuns;
  UpdateCharacterRuns<ColorRun>(index, numberOfCharacters, totalNumberOfCharacters, mBackgroundColorRuns,
                                removedBackgroundColorRuns);

  // Process the font description runs.
  Vector<FontDescriptionRun> removedFontDescriptionRuns;
  UpdateCharacterRuns<FontDescriptionRun>(index, numberOfCharacters, totalNumberOfCharacters, mFontDescriptionRuns,
                                          removedFontDescriptionRuns);

  // Free memory allocated for the font family name.
  FreeFontFamilyNames(removedFontDescriptionRuns);

  // Process the bounded paragraph runs
  MergeBoundedParagraphRunsWhenRemoveCharacters(mText, index, numberOfCharacters, mBoundedParagraphRuns);

  Vector<BoundedParagraphRun> removedBoundedParagraphRuns;
  UpdateCharacterRuns<BoundedParagraphRun>(index, numberOfCharacters, totalNumberOfCharacters, mBoundedParagraphRuns,
                                           removedBoundedParagraphRuns);

  Vector<CharacterSpacingCharacterRun> removedCharacterSpacingCharacterRuns;
  UpdateCharacterRuns<CharacterSpacingCharacterRun>(index, numberOfCharacters, totalNumberOfCharacters,
                                                    mCharacterSpacingCharacterRuns,
                                                    removedCharacterSpacingCharacterRuns);
}

void LogicalModel::RetrieveStyle(CharacterIndex index, Ui::Integration::Text::InputStyle& style)
{
  unsigned int runIndex = 0u;

  // Set the text color.
  bool                  colorOverridden = false;
  unsigned int          colorIndex      = 0u;
  const ColorRun* const colorRunsBuffer = mColorRuns.Begin();
  for(Vector<ColorRun>::ConstIterator it = colorRunsBuffer, endIt = mColorRuns.End(); it != endIt; ++it, ++runIndex)
  {
    const ColorRun& colorRun = *it;

    if((colorRun.characterRun.characterIndex <= index) &&
       (index < colorRun.characterRun.characterIndex + colorRun.characterRun.numberOfCharacters))
    {
      colorIndex      = runIndex;
      colorOverridden = true;
    }
  }

  // Set the text's color if it's overridden.
  if(colorOverridden)
  {
    style.textColor      = (*(colorRunsBuffer + colorIndex)).color;
    style.isDefaultColor = false;
  }

  // Reset the run index.
  runIndex = 0u;

  // Set the font's parameters.
  bool                            nameOverridden            = false;
  bool                            weightOverridden          = false;
  bool                            widthOverridden           = false;
  bool                            slantOverridden           = false;
  bool                            sizeOverridden            = false;
  unsigned int                    nameIndex                 = 0u;
  unsigned int                    weightIndex               = 0u;
  unsigned int                    widthIndex                = 0u;
  unsigned int                    slantIndex                = 0u;
  unsigned int                    sizeIndex                 = 0u;
  const FontDescriptionRun* const fontDescriptionRunsBuffer = mFontDescriptionRuns.Begin();
  for(Vector<FontDescriptionRun>::ConstIterator it = fontDescriptionRunsBuffer, endIt = mFontDescriptionRuns.End();
      it != endIt; ++it, ++runIndex)
  {
    const FontDescriptionRun& fontDescriptionRun = *it;

    if((fontDescriptionRun.characterRun.characterIndex <= index) &&
       (index < fontDescriptionRun.characterRun.characterIndex + fontDescriptionRun.characterRun.numberOfCharacters))
    {
      if(fontDescriptionRun.familyDefined)
      {
        nameIndex      = runIndex;
        nameOverridden = true;
      }

      if(fontDescriptionRun.weightDefined)
      {
        weightIndex      = runIndex;
        weightOverridden = true;
      }

      if(fontDescriptionRun.widthDefined)
      {
        widthIndex      = runIndex;
        widthOverridden = true;
      }

      if(fontDescriptionRun.slantDefined)
      {
        slantIndex      = runIndex;
        slantOverridden = true;
      }

      if(fontDescriptionRun.sizeDefined)
      {
        sizeIndex      = runIndex;
        sizeOverridden = true;
      }
    }
  }

  // Set the font's family name if it's overridden.
  if(nameOverridden)
  {
    const FontDescriptionRun& fontDescriptionRun = *(fontDescriptionRunsBuffer + nameIndex);

    style.familyName      = std::string(fontDescriptionRun.familyName, fontDescriptionRun.familyLength);
    style.isFamilyDefined = true;
  }

  // Set the font's weight if it's overridden.
  if(weightOverridden)
  {
    const FontDescriptionRun& fontDescriptionRun = *(fontDescriptionRunsBuffer + weightIndex);

    style.weight          = fontDescriptionRun.weight;
    style.isWeightDefined = true;
  }

  // Set the font's width if it's overridden.
  if(widthOverridden)
  {
    const FontDescriptionRun& fontDescriptionRun = *(fontDescriptionRunsBuffer + widthIndex);

    style.width          = fontDescriptionRun.width;
    style.isWidthDefined = true;
  }

  // Set the font's slant if it's overridden.
  if(slantOverridden)
  {
    const FontDescriptionRun& fontDescriptionRun = *(fontDescriptionRunsBuffer + slantIndex);

    style.slant          = fontDescriptionRun.slant;
    style.isSlantDefined = true;
  }

  // Set the font's size if it's overridden.
  if(sizeOverridden)
  {
    const FontDescriptionRun& fontDescriptionRun = *(fontDescriptionRunsBuffer + sizeIndex);

    style.size          = static_cast<float>(fontDescriptionRun.size) / 64.f;
    style.isSizeDefined = true;
  }
}

void LogicalModel::ClearFontDescriptionRuns()
{
  FreeFontFamilyNames(mFontDescriptionRuns);
}

void LogicalModel::ClearStrikethroughRuns()
{
  mStrikethroughCharacterRuns.Clear();
}

void LogicalModel::ClearUnderlineRuns()
{
  mUnderlinedCharacterRuns.Clear();
}

void LogicalModel::CreateParagraphInfo(CharacterIndex startIndex, Length numberOfCharacters)
{
  const Length totalNumberOfCharacters = static_cast<Dali::Ui::Text::Length>(mLineBreakInfo.Count());

  // Count the number of LINE_MUST_BREAK to reserve some space for the vector of paragraph's info.
  Vector<CharacterIndex> paragraphs;
  paragraphs.Reserve(numberOfCharacters);
  const TextAbstraction::LineBreakInfo* lineBreakInfoBuffer       = mLineBreakInfo.Begin();
  const CharacterIndex                  lastCharacterIndexPlusOne = startIndex + numberOfCharacters;
  for(Length index = startIndex; index < lastCharacterIndexPlusOne; ++index)
  {
    if(TextAbstraction::LINE_MUST_BREAK == *(lineBreakInfoBuffer + index))
    {
      paragraphs.PushBack(index);
    }
  }

  // Whether the current paragraphs are updated or set from scratch.
  const bool updateCurrentParagraphs = numberOfCharacters < totalNumberOfCharacters;

  // Reserve space for current paragraphs plus new ones.
  const Length numberOfNewParagraphs   = static_cast<Dali::Ui::Text::Length>(paragraphs.Count());
  const Length totalNumberOfParagraphs = static_cast<Length>(mParagraphInfo.Count() + numberOfNewParagraphs);
  mParagraphInfo.Resize(totalNumberOfParagraphs);

  ParagraphRun*        paragraphInfoBuffer = NULL;
  Vector<ParagraphRun> newParagraphs;

  if(updateCurrentParagraphs)
  {
    newParagraphs.Resize(numberOfNewParagraphs);
    paragraphInfoBuffer = newParagraphs.Begin();
  }
  else
  {
    paragraphInfoBuffer = mParagraphInfo.Begin();
  }

  // Find where to insert the new paragraphs.
  ParagraphRunIndex paragraphIndex = 0u;
  CharacterIndex    firstIndex     = startIndex;

  if(updateCurrentParagraphs)
  {
    for(Vector<ParagraphRun>::ConstIterator
          it    = mParagraphInfo.Begin(),
          endIt = mParagraphInfo.Begin() + static_cast<std::size_t>(totalNumberOfParagraphs - numberOfNewParagraphs);
        it != endIt; ++it)
    {
      const ParagraphRun& paragraph(*it);

      if(startIndex < paragraph.characterRun.characterIndex + paragraph.characterRun.numberOfCharacters)
      {
        firstIndex = paragraph.characterRun.characterIndex;
        break;
      }

      ++paragraphIndex;
    }
  }

  // Create the paragraph info.
  ParagraphRunIndex newParagraphIndex = 0u;
  for(Vector<CharacterIndex>::ConstIterator it = paragraphs.Begin(), endIt = paragraphs.End(); it != endIt;
      ++it, ++newParagraphIndex)
  {
    const CharacterIndex index = *it;

    ParagraphRun& paragraph                   = *(paragraphInfoBuffer + newParagraphIndex);
    paragraph.characterRun.characterIndex     = firstIndex;
    paragraph.characterRun.numberOfCharacters = 1u + index - firstIndex;

    firstIndex += paragraph.characterRun.numberOfCharacters;
  }

  // Insert the new paragraphs.
  if(updateCurrentParagraphs)
  {
    mParagraphInfo.Insert(mParagraphInfo.Begin() + paragraphIndex, newParagraphs.Begin(), newParagraphs.End());

    mParagraphInfo.Resize(totalNumberOfParagraphs);

    // Update the next paragraph indices.
    for(Vector<ParagraphRun>::Iterator it    = mParagraphInfo.Begin() + paragraphIndex + newParagraphs.Count(),
                                       endIt = mParagraphInfo.End();
        it != endIt; ++it)
    {
      ParagraphRun& paragraph(*it);

      paragraph.characterRun.characterIndex += numberOfCharacters;
    }
  }
}

void LogicalModel::FindParagraphs(CharacterIndex index, Length numberOfCharacters,
                                  Vector<ParagraphRunIndex>& paragraphs)
{
  // Reserve som space for the paragraph indices.
  paragraphs.Reserve(mParagraphInfo.Count());

  // Traverse the paragraphs to find which ones contain the given characters.
  ParagraphRunIndex paragraphIndex = 0u;
  for(Vector<ParagraphRun>::ConstIterator it = mParagraphInfo.Begin(), endIt = mParagraphInfo.End(); it != endIt;
      ++it, ++paragraphIndex)
  {
    const ParagraphRun& paragraph(*it);

    if((paragraph.characterRun.characterIndex + paragraph.characterRun.numberOfCharacters > index) &&
       (paragraph.characterRun.characterIndex < index + numberOfCharacters))
    {
      paragraphs.PushBack(paragraphIndex);
    }
  }
}

Length LogicalModel::GetNumberOfBoundedParagraphRuns() const
{
  return static_cast<Dali::Ui::Text::Length>(mBoundedParagraphRuns.Count());
}

const Vector<BoundedParagraphRun>& LogicalModel::GetBoundedParagraphRuns() const
{
  return mBoundedParagraphRuns;
}

Length LogicalModel::GetNumberOfCharacterSpacingCharacterRuns() const
{
  return static_cast<Dali::Ui::Text::Length>(mCharacterSpacingCharacterRuns.Count());
}

const Vector<CharacterSpacingCharacterRun>& LogicalModel::GetCharacterSpacingCharacterRuns() const
{
  return mCharacterSpacingCharacterRuns;
}

void LogicalModel::ClearAnchors()
{
  FreeAnchors(mAnchors);
}

void LogicalModel::ClearBidirectionalParagraphInfo(TextAbstraction::BidirectionalSupport& bidirectionalSupport)
{
  if(bidirectionalSupport)
  {
    for(auto it = mBidirectionalParagraphInfo.Begin(), endIt = mBidirectionalParagraphInfo.End(); it != endIt; ++it)
    {
      auto infoIndex = it->bidirectionalInfoIndex;
      bidirectionalSupport.DestroyInfo(infoIndex);
    }
  }
}

LogicalModel::~LogicalModel()
{
  TextAbstraction::BidirectionalSupport bidirectionalSupport = TextAbstraction::BidirectionalSupport::Get();
  if(bidirectionalSupport)
  {
    ClearBidirectionalParagraphInfo(bidirectionalSupport);
  }

  for(auto&& info : mBidirectionalLineInfo)
  {
    free(info.visualToLogicalMap);
  }

  ClearFontDescriptionRuns();
  ClearAnchors();
}

LogicalModel::LogicalModel()
: mBidirectionalLineIndex(0u)
{
}

} // namespace Text

} // namespace Ui

} //namespace DALI_NAMESPACE
