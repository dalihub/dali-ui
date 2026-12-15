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
#include <dali/integration-api/debug.h>
#include <dali/integration-api/pixel-data-integ.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/text/async-text/async-text-loader-impl.h>
#include <dali-ui-foundation/internal/text/bidirectional-support.h>
#include <dali-ui-foundation/internal/text/character-set-conversion.h>
#include <dali-ui-foundation/internal/text/color-glyph-helper.h>
#include <dali-ui-foundation/internal/text/color-segmentation.h>
#include <dali-ui-foundation/internal/text/decoration-scale.h>
#include <dali-ui-foundation/internal/text/ellipsis/ellipsis-resolver.h>
#include <dali-ui-foundation/internal/text/hyphenator.h>
#include <dali-ui-foundation/internal/text/marquee/marquee-start-geometry.h>
#include <dali-ui-foundation/internal/text/rendering/text-cutout-render-data.h>
#include <dali-ui-foundation/internal/text/rendering/text-raster-coordinate.h>
#include <dali-ui-foundation/internal/text/replacement/replacement-glyph-helper.h>
#include <dali-ui-foundation/internal/text/replacement/replacement-layout-data.h>
#include <dali-ui-foundation/internal/text/replacement/replacement-placement.h>
#include <dali-ui-foundation/internal/text/replacement/replacement-processing-source.h>
#include <dali-ui-foundation/internal/text/reveal/text-reveal-blur-preparation.h>
#include <dali-ui-foundation/internal/text/segmentation.h>
#include <dali-ui-foundation/internal/text/shaper.h>
#include <dali-ui-foundation/internal/text/styled-text/gradient-span-data.h>
#include <dali-ui-foundation/internal/text/styled-text/styled-text-applier.h>
#include <dali-ui-foundation/internal/text/text-alignment.h>
#include <dali-ui-foundation/internal/text/text-geometry.h>
#include <dali-ui-foundation/internal/text/text-gradient-bounds.h>
#include <dali-ui-foundation/internal/text/text-locale.h>
#include <dali-ui-foundation/internal/text/text-trace.h>
#include <dali-ui-foundation/internal/text/text-view.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace
{
DALI_INIT_TRACE_FILTER(gTraceFilter, DALI_TRACE_TEXT_PERFORMANCE_MARKER, false);

constexpr float MAX_FLOAT = std::numeric_limits<float>::max();

const float VERTICAL_ALIGNMENT_TABLE[static_cast<int>(Text::Alignment::END) + 1] = {
  0.0f, // Text::Alignment::START
  0.5f, // Text::Alignment::CENTER
  1.0f  // Text::Alignment::END
};

float ConvertToEven(float value)
{
  int intValue(static_cast<int>(value));
  return static_cast<float>(intValue + (intValue & 1));
}

float GetDpi(TextAbstraction::FontClient& fontClient)
{
  static std::atomic<uint32_t> cachedDpi{0u};
  uint32_t                     dpi = cachedDpi.load(std::memory_order_relaxed);

  if(DALI_UNLIKELY(dpi == 0u))
  {
    uint32_t horizontalDpi = 0u;
    uint32_t verticalDpi   = 0u;
    fontClient.GetDpi(horizontalDpi, verticalDpi);
    if(horizontalDpi != 0u)
    {
      // Keep the first nonzero value. A zero result must allow a later retry.
      if(cachedDpi.compare_exchange_strong(dpi, horizontalDpi, std::memory_order_relaxed))
      {
        dpi = horizontalDpi;
      }
    }
    else
    {
      dpi = cachedDpi.load(std::memory_order_relaxed);
    }
  }
  return static_cast<float>(dpi);
}

float ConvertPixelToPoint(float pixel, TextAbstraction::FontClient& fontClient)
{
  return pixel * 72.0f / GetDpi(fontClient);
}

float ConvertPointToPixel(float point, TextAbstraction::FontClient& fontClient)
{
  // Pixel size = Point size * DPI / 72.f
  return point * GetDpi(fontClient) / 72.0f;
}

bool UseLogicalReplacementAutoLineMetrics(const Text::AsyncTextParameters& parameters, bool hasActiveReplacement)
{
  return hasActiveReplacement &&
         parameters.renderScale > 1.0f &&
         parameters.relativeLineSize < 0.0f &&
         parameters.minLineSize == 0.0f;
}

std::string AnchorHrefToString(const Text::Anchor& anchor)
{
  return anchor.href == nullptr ? std::string() : std::string(anchor.href);
}

bool MatchesAnchorClickedState(const Text::AsyncAnchorClickedState& state, const Text::Anchor& anchor)
{
  return state.characterIndex == anchor.startIndex &&
         state.numberOfCharacters == anchor.endIndex - anchor.startIndex &&
         state.href == AnchorHrefToString(anchor);
}

void ApplyAsyncAnchorClickedStates(const Text::AsyncTextParameters& parameters, Text::LogicalModel& logicalModel)
{
  if(parameters.clickedAnchors.empty() || logicalModel.mAnchors.Empty())
  {
    return;
  }

  for(auto& anchor : logicalModel.mAnchors)
  {
    const auto clickedIt = std::find_if(parameters.clickedAnchors.begin(),
                                        parameters.clickedAnchors.end(),
                                        [&anchor](const Text::AsyncAnchorClickedState& state)
    {
      return MatchesAnchorClickedState(state, anchor);
    });

    if(clickedIt == parameters.clickedAnchors.end())
    {
      continue;
    }

    anchor.isClicked              = true;
    const Vector4  color          = anchor.isMarkupClickedColorSet ? anchor.markupClickedColor : parameters.anchorClickedColor;
    const uint32_t colorIndex     = anchor.colorRunIndex;
    const uint32_t underlineIndex = anchor.underlinedCharacterRunIndex;

    if(logicalModel.mColorRuns.Count() > colorIndex)
    {
      logicalModel.mColorRuns[colorIndex].color = color;
    }
    if(logicalModel.mUnderlinedCharacterRuns.Count() > underlineIndex)
    {
      logicalModel.mUnderlinedCharacterRuns[underlineIndex].properties.color = color;
    }
  }
}

std::vector<Text::AsyncAnchorHitRegion> BuildAsyncAnchorHitRegions(
  Text::ModelPtr                     semanticModel,
  Text::ModelPtr                     geometryModel,
  const Text::ReplacementProjection* projection,
  const Text::FinalElisionResult*    finalElision,
  const Text::AsyncTextParameters&   parameters)
{
  std::vector<Text::AsyncAnchorHitRegion> regions;
  if(!semanticModel || !geometryModel || semanticModel->mLogicalModel->mAnchors.Empty())
  {
    return regions;
  }

  const float coordinateScale = parameters.renderScale > 1.0f ? 1.0f / parameters.renderScale : 1.0f;
  regions.reserve(semanticModel->mLogicalModel->mAnchors.Count());

  for(const auto& anchor : semanticModel->mLogicalModel->mAnchors)
  {
    if(anchor.endIndex <= anchor.startIndex)
    {
      continue;
    }

    Text::CharacterIndex geometryStart = anchor.startIndex;
    Text::CharacterIndex geometryEnd   = anchor.endIndex;
    if(projection)
    {
      geometryStart = projection->LogicalBoundaryToProjected(
        anchor.startIndex,
        Text::ReplacementProjection::BoundaryAffinity::LEADING);
      geometryEnd = projection->LogicalBoundaryToProjected(
        anchor.endIndex,
        Text::ReplacementProjection::BoundaryAffinity::TRAILING);
    }
    if(geometryEnd <= geometryStart)
    {
      continue;
    }

    Vector<Vector2> sizes;
    Vector<Vector2> positions;
    Text::GetTextGeometry(geometryModel,
                          geometryStart,
                          geometryEnd - 1u,
                          sizes,
                          positions,
                          finalElision);
    if(sizes.Empty() || sizes.Count() != positions.Count())
    {
      continue;
    }

    Text::AsyncAnchorHitRegion region;
    region.characterIndex     = anchor.startIndex;
    region.numberOfCharacters = anchor.endIndex - anchor.startIndex;
    region.href               = AnchorHrefToString(anchor);
    region.hasColor           = anchor.isMarkupColorSet;
    region.hasClickedColor    = anchor.isMarkupClickedColorSet;
    region.isClicked          = anchor.isClicked;
    region.clickedColor       = anchor.isMarkupClickedColorSet ? anchor.markupClickedColor : parameters.anchorClickedColor;

    if(semanticModel->mLogicalModel->mColorRuns.Count() > anchor.colorRunIndex)
    {
      region.color = semanticModel->mLogicalModel->mColorRuns[anchor.colorRunIndex].color;
    }
    else
    {
      region.color = anchor.isClicked ? region.clickedColor : parameters.anchorColor;
    }

    region.rectangles.reserve(sizes.Count());
    for(uint32_t index = 0u; index < sizes.Count(); ++index)
    {
      const Vector2& size     = sizes[index];
      const Vector2& position = positions[index];
      if(size.x <= Math::MACHINE_EPSILON_1000 || size.y <= Math::MACHINE_EPSILON_1000)
      {
        continue;
      }

      region.rectangles.emplace_back(position.x * coordinateScale,
                                     position.y * coordinateScale,
                                     size.x * coordinateScale,
                                     size.y * coordinateScale);
    }

    if(!region.rectangles.empty())
    {
      regions.push_back(std::move(region));
    }
  }

  return regions;
}

} // namespace

namespace Text
{
namespace Internal
{
AsyncTextLoader::AsyncTextLoader()
: mModule(),
  mTextModel(),
  mMetrics(),
  mReplacementData(),
  mEndEllipsisResult(),
  mLocale(),
  mCustomFonts(),
  mNumberOfCharacters(0u),
  mFitActualEllipsis(true),
  mIsTextDirectionRTL(false),
  mIsTextMirrored(false),
  mModuleClearNeeded(false),
  mLocaleUpdateNeeded(false),
  mMutex()
{
  mModule = Dali::Ui::Text::AsyncTextModule::New();

  mTextModel = Model::New();

  mTypesetter = Text::Typesetter::New(mTextModel.Get());

  // Use this to access FontClient i.e. to get down-scaled Emoji metrics.
  mMetrics = Metrics::New(mModule.GetFontClient());
  mLayoutEngine.SetMetrics(mMetrics);

  SetLocale(GetSystemTextLocale());
}

AsyncTextLoader::~AsyncTextLoader()
{
  if(mReplacementData && mReplacementData->renderState.attempted)
  {
    mReplacementData->renderState.Clear(mModule.GetBidirectionalSupport());
  }
}

void AsyncTextLoader::SetLocale(const std::string& locale)
{
  if(mLocale != locale)
  {
    // Called before the first request or after a busy worker has completed.
    // Preserve FontIds and release reconstructible resources at this idle boundary.
    mModule.GetFontClient().ClearCacheOnLocaleChanged(locale);
  }
  mLocale = locale;
  mModule.GetMultilanguageSupport().SetLocale(mLocale);
  // Match LocaleContext::GetLanguageCode(), including a full BCP47 tag.
  // This is a shaping-only snapshot; font selection still receives empty
  // request language for SystemDefault.
  mShapingLanguage.assign(locale, 0u, locale.find('_'));
  if(mShapingLanguage.empty())
  {
    // Keep an empty system snapshot independent of later main-thread changes.
    mShapingLanguage = "und";
  }
}

void AsyncTextLoader::SetLocaleUpdateNeeded(bool update)
{
  Dali::Mutex::ScopedLock lock(mMutex);
  mLocaleUpdateNeeded = update;
}

bool AsyncTextLoader::IsLocaleUpdateNeeded()
{
  return mLocaleUpdateNeeded;
}

void AsyncTextLoader::ClearModule()
{
  mModule.ClearCache();
}

void AsyncTextLoader::SetCustomFontDirectories(const TextAbstraction::FontPathList& customFontDirectories)
{
  for(auto& path : customFontDirectories)
  {
    mModule.GetFontClient().AddCustomFontDirectory(path);
  }
}

void AsyncTextLoader::RequestAddCustomFont(const std::string& path)
{
  Dali::Mutex::ScopedLock lock(mMutex);
  mCustomFonts.push_back(path);
}

void AsyncTextLoader::RequestFontConfigurationUpdate()
{
  Dali::Mutex::ScopedLock lock(mMutex);
  mFontConfigurationUpdateNeeded = true;
}

void AsyncTextLoader::SetModuleClearNeeded(bool clear)
{
  Dali::Mutex::ScopedLock lock(mMutex);
  mModuleClearNeeded = clear;
}

bool AsyncTextLoader::IsModuleClearNeeded()
{
  return mModuleClearNeeded;
}

// Worker thread
void AsyncTextLoader::Initialize()
{
  TextAbstraction::FontPathList customFonts;
  bool                          fontConfigurationUpdateNeeded = false;
  {
    Dali::Mutex::ScopedLock lock(mMutex);
    customFonts.swap(mCustomFonts);
    fontConfigurationUpdateNeeded  = mFontConfigurationUpdateNeeded;
    mFontConfigurationUpdateNeeded = false;
  }
  // Consume this boundary's updates without holding the queue mutex while
  // Fontconfig scans directories. New event-thread updates remain pending.
  if(fontConfigurationUpdateNeeded)
  {
    mModule.GetFontClient().ResetSystemDefaults();
  }
  for(const auto& font : customFonts)
  {
    mModule.GetFontClient().AddCustomFontDirectory(font);
  }
  if(fontConfigurationUpdateNeeded || !customFonts.empty())
  {
    mModule.GetMultilanguageSupport().ClearCache();
  }

  if(mReplacementData)
  {
    if(mReplacementData->renderState.attempted)
    {
      mReplacementData->renderState.Clear(mModule.GetBidirectionalSupport());
    }
    mReplacementData.reset();
  }
  if(mTypesetter)
  {
    mTypesetter->SetFinalElisionResult(nullptr);
  }
  mEndEllipsisResult.reset();
  ClearTextModelData();

  mNumberOfCharacters = 0u;
  mIsTextDirectionRTL = false;
  mIsTextMirrored     = false;

  // Set the text properties to default
  mTextModel->mVisualModel->SetUnderlineEnabled(false);
  mTextModel->mVisualModel->SetUnderlineHeight(0.0f);
  mTextModel->mVisualModel->SetOutlineEnabled(false);
  mTextModel->mVisualModel->SetOutlineWidth(static_cast<uint16_t>(0.0f));
  mTextModel->mVisualModel->SetShadowEnabled(false);
  mTextModel->mVisualModel->SetShadowOffset(Vector2(0.0f, 0.0f));
  mTextModel->mVisualModel->SetStrikethroughEnabled(false);
  mTextModel->mVisualModel->SetStrikethroughHeight(0.0f);
  mTextModel->mVisualModel->SetBackgroundEnabled(false);
}

void AsyncTextLoader::ClearTextModelData()
{
  mTextModel->mLogicalModel->mText.Clear();
  mTextModel->mLogicalModel->mScriptRuns.Clear();
  mTextModel->mLogicalModel->mFontRuns.Clear();
  mTextModel->mLogicalModel->mColorRuns.Clear();
  mTextModel->mLogicalModel->mGradientSpanData.reset();
  mTextModel->mLogicalModel->mBackgroundColorRuns.Clear();
  mTextModel->mLogicalModel->mLineBreakInfo.Clear();
  mTextModel->mLogicalModel->mParagraphInfo.Clear();
  mTextModel->mLogicalModel->ClearBidirectionalParagraphInfo(mModule.GetBidirectionalSupport());
  mTextModel->mLogicalModel->mBidirectionalParagraphInfo.Clear();
  mTextModel->mLogicalModel->mCharacterDirections.Clear();
  mTextModel->mLogicalModel->mCharacterSpacingCharacterRuns.Clear();

  mTextModel->mLogicalModel->ClearFontDescriptionRuns();
  mTextModel->mLogicalModel->ClearStrikethroughRuns();
  mTextModel->mLogicalModel->ClearUnderlineRuns();
  mTextModel->mLogicalModel->ClearAnchors();
  mTextModel->mLogicalModel->SetVariationsMap(nullptr);

  // Free the allocated memory used to store the conversion table in the bidirectional line info run.
  for(Vector<BidirectionalLineInfoRun>::Iterator it    = mTextModel->mLogicalModel->mBidirectionalLineInfo.Begin(),
                                                 endIt = mTextModel->mLogicalModel->mBidirectionalLineInfo.End();
      it != endIt; ++it)
  {
    BidirectionalLineInfoRun& bidiLineInfo = *it;

    free(bidiLineInfo.visualToLogicalMap);
    bidiLineInfo.visualToLogicalMap = NULL;
  }
  mTextModel->mLogicalModel->mBidirectionalLineInfo.Clear();

  mTextModel->mVisualModel->ClearCaches();
  mTextModel->mVisualModel->mGlyphs.Clear();
  mTextModel->mVisualModel->mGlyphsToCharacters.Clear();
  mTextModel->mVisualModel->mCharactersToGlyph.Clear();
  mTextModel->mVisualModel->mCharactersPerGlyph.Clear();
  mTextModel->mVisualModel->mGlyphsPerCharacter.Clear();
  mTextModel->mVisualModel->mGlyphPositions.Clear();
  mTextModel->mVisualModel->mLines.Clear();
  mTextModel->mVisualModel->mColors.Clear();
  mTextModel->mVisualModel->mColorIndices.Clear();
  mTextModel->mVisualModel->mBackgroundColors.Clear();
  mTextModel->mVisualModel->mBackgroundColorIndices.Clear();
  mTextModel->mVisualModel->mUnderlineRuns.Clear();
  mTextModel->mVisualModel->mStrikethroughRuns.Clear();
  mTextModel->mVisualModel->mCharacterSpacingRuns.Clear();
}

void AsyncTextLoader::Update(AsyncTextParameters& parameters)
{
  if(parameters.language.empty())
  {
    mModule.GetFontClient().InitDefaultFontDescription();
  }
  else
  {
    // Font operations create the plugin lazily. Unit conversion still requires
    // DPI before the first lookup, even for an explicit-only worker.
    mModule.GetFontClient().SetDpiFromWindowSystem();
  }
  // The reusable model owns language metadata used by ellipsis and projected
  // layout. Reset it for SystemDefault too, including empty-text requests.
  if(mTextModel->mLogicalModel->GetLanguage() != parameters.language)
  {
    mTextModel->mLogicalModel->SetLanguage(parameters.language, true);
  }
  if(parameters.text.empty())
  {
    DALI_LOG_ERROR("Text is empty\n");
    return;
  }

  DALI_TEXT_TRACE_SCOPE(gTraceFilter, "DALI_TEXT_UPDATE");

  const uint8_t* utf8     = nullptr; // pointer to the first character of the text (encoded in utf8)
  Length         textSize = 0u;      // The length of the utf8 string.

  Length&                       numberOfCharacters = mNumberOfCharacters;
  Vector<Character>             mirroredUtf32Characters;
  ProjectedTextProcessingSource projectedSourceStorage;
  TextProcessingSource          processingSource;

  Vector<Character>&          utf32Characters = mTextModel->mLogicalModel->mText;          // Characters encoded in utf32.
  Vector<LineBreakInfo>&      lineBreakInfo   = mTextModel->mLogicalModel->mLineBreakInfo; // The line break info.
  Vector<ScriptRun>&          scripts         = mTextModel->mLogicalModel->mScriptRuns;    // Charactes's script.
  Vector<FontDescriptionRun>& fontDescriptionRuns =
    mTextModel->mLogicalModel->mFontDescriptionRuns;                                        // Desired font descriptions.
  Vector<FontRun>&                       validFonts = mTextModel->mLogicalModel->mFontRuns; // Validated fonts.
  Vector<BidirectionalParagraphInfoRun>& bidirectionalInfo =
    mTextModel->mLogicalModel->mBidirectionalParagraphInfo; // The bidirectional info per paragraph.
  // Set the default font's description with the given text parameters.
  TextAbstraction::FontDescription defaultFontDescription;
  defaultFontDescription.family = parameters.fontFamily;
  defaultFontDescription.weight = parameters.fontWeight;
  defaultFontDescription.width  = parameters.fontWidth;
  defaultFontDescription.slant  = parameters.fontSlant;

  mTextModel->mHorizontalAlignment   = parameters.horizontalAlignment;
  mTextModel->mVerticalAlignment     = parameters.verticalAlignment;
  mTextModel->mVerticalLineAlignment = parameters.verticalLineAlignment;
  mTextModel->mVisualModel->SetVerticalLineAlignment(parameters.verticalLineAlignment);

  mTextModel->mLogicalModel->SetVariationsMap(parameters.variationsMap ? &*parameters.variationsMap : nullptr);

  ////////////////////////////////////////////////////////////////////////////////
  // Update visual model.
  ////////////////////////////////////////////////////////////////////////////////

  // Store the size used to layout the text.
  // control size is used in ElideGlyphs in ViewModel.
  mTextModel->mVisualModel->mControlSize = Size(parameters.textWidth, parameters.textHeight);

  mTextModel->mRemoveFrontInset = false;
  mTextModel->mRemoveBackInset  = false;

  if(parameters.hasStyledTextStyleSnapshot)
  {
    Dali::Ui::Internal::Text::StyledTextApplier::ApplySnapshotToLogicalModel(parameters.styledTextStyleSnapshot,
                                                                             parameters.text,
                                                                             *mTextModel->mLogicalModel);
    // ApplySnapshotToLogicalModel updates logicalModel.mText; utf32Characters is a reference to it.
    numberOfCharacters = static_cast<Dali::Ui::Text::Length>(utf32Characters.Count());
  }
  else
  {
    textSize = static_cast<Dali::Ui::Text::Length>(parameters.text.size());

    // This is a bit horrible but std::string returns a (signed) char*
    utf8 = reinterpret_cast<const uint8_t*>(parameters.text.c_str());

    ////////////////////////////////////////////////////////////////////////////////
    // Convert from utf8 to utf32
    ////////////////////////////////////////////////////////////////////////////////

    utf32Characters.Resize(textSize);

    // Transform a text array encoded in utf8 into an array encoded in utf32.
    // It returns the actual number of characters.
    numberOfCharacters = Utf8ToUtf32(utf8, textSize, utf32Characters.Begin());
    utf32Characters.Resize(numberOfCharacters);
  }

  if(parameters.isCutoutEnabled)
  {
    const auto* gradientSpans  = mTextModel->GetGradientSpanModelData();
    parameters.isCutoutEnabled = IsShaderCutoutSupported(gradientSpans && !gradientSpans->characterRuns.Empty(), parameters.isMarqueeEnabled,
                                                         parameters.isTextGradientRequested, parameters.isTextGradientOverlayRequested,
                                                         parameters.isTextRevealEnabled, parameters.replacementSourceSnapshot.hasValidReplacementSource,
                                                         parameters.isEmbossEnabled);
  }

  // Update style properties. Ordinary text retains its original scale path.
  mTextModel->mVisualModel->SetDecorationUiScale(parameters.decorationUiScale);
  mTextModel->mVisualModel->SetTextColor(parameters.textColor);
  // Requests carry resolved colors, also used by runs when global style is off.
  // Always replace the previous worker request's fallback colors.
  mTextModel->mVisualModel->SetUnderlineColor(parameters.underlineColor);
  mTextModel->mVisualModel->SetStrikethroughColor(parameters.strikethroughColor);

  if(parameters.isUnderlineEnabled)
  {
    mTextModel->mVisualModel->SetUnderlineEnabled(parameters.isUnderlineEnabled);
    mTextModel->mVisualModel->SetUnderlineType(parameters.underlineType);
    mTextModel->mVisualModel->SetUnderlineHeight(parameters.underlineHeight);
    mTextModel->mVisualModel->SetDashedUnderlineWidth(parameters.dashedUnderlineWidth);
    mTextModel->mVisualModel->SetDashedUnderlineGap(parameters.dashedUnderlineGap);
  }

  if(parameters.isStrikethroughEnabled)
  {
    mTextModel->mVisualModel->SetStrikethroughEnabled(parameters.isStrikethroughEnabled);
    mTextModel->mVisualModel->SetStrikethroughHeight(parameters.strikethroughHeight);
  }

  if(parameters.isTextBackgroundEnabled)
  {
    mTextModel->mVisualModel->SetBackgroundEnabled(parameters.isTextBackgroundEnabled);
    mTextModel->mVisualModel->SetBackgroundColor(parameters.textBackgroundColor);
  }

  if(parameters.isShadowEnabled)
  {
    mTextModel->mVisualModel->SetShadowEnabled(true);
    mTextModel->mVisualModel->SetShadowBlurRadius(parameters.shadowBlurRadius);
    mTextModel->mVisualModel->SetShadowColor(parameters.shadowColor);
    mTextModel->mVisualModel->SetShadowOffset(parameters.shadowOffset);
  }
  else
  {
    mTextModel->mVisualModel->SetShadowEnabled(false);
  }

  if(parameters.isOutlineEnabled)
  {
    mTextModel->mVisualModel->SetOutlineEnabled(true);
    mTextModel->mVisualModel->SetOutlineColor(parameters.outlineColor);
    mTextModel->mVisualModel->SetOutlineWidth(parameters.outlineWidth);
    mTextModel->mVisualModel->SetOutlineBlurRadius(parameters.outlineBlurRadius);
    mTextModel->mVisualModel->SetOutlineOffset(parameters.outlineOffset);
  }
  else
  {
    mTextModel->mVisualModel->SetOutlineEnabled(false);
  }

  mTextModel->mVisualModel->SetCutoutEnabled(parameters.isCutoutEnabled);
  if(parameters.isCutoutEnabled)
  {
    // Only cropped cutout planes sample decorations in the supersampled canvas.
    const float density = std::max(parameters.renderScale, 1.f);
    mTextModel->mVisualModel->SetDecorationUiScale(parameters.decorationUiScale * density);
    if(parameters.isShadowEnabled)
    {
      mTextModel->mVisualModel->SetShadowBlurRadius(parameters.shadowBlurRadius * density);
    }
    if(parameters.isOutlineEnabled)
    {
      mTextModel->mVisualModel->SetOutlineBlurRadius(parameters.outlineBlurRadius * density);
    }
  }

  processingSource = MakeTextProcessingSource(*mTextModel);
  if(!parameters.replacementSourceSnapshot.runs.Empty())
  {
    mReplacementData                         = std::make_unique<ReplacementData>();
    ReplacementRenderState& replacementState = mReplacementData->renderState;
    mReplacementData->originalLogicalText    = utf32Characters;
    replacementState.attempted               = true;
    replacementState.sourceRevision          = parameters.replacementSourceSnapshot.sourceRevision;
    replacementState.layoutGeneration        = parameters.replacementLayoutGeneration;
    replacementState.projection              = ReplacementProjection::Build(
      mReplacementData->originalLogicalText,
      parameters.replacementSourceSnapshot.runs,
      parameters.effectiveTextScale * parameters.renderScale);
    if(replacementState.projection.HasReplacements() &&
       PrepareProjectedTextProcessingSource(*mTextModel,
                                            replacementState.projection,
                                            projectedSourceStorage))
    {
      processingSource = projectedSourceStorage.source;
      ApplyTextProcessingSource(processingSource, *mTextModel->mLogicalModel);
      // Applying in place releases the families borrowed by projectedSourceStorage.
      processingSource.fontDescriptionRuns = &fontDescriptionRuns;
      numberOfCharacters                   = static_cast<Dali::Ui::Text::Length>(utf32Characters.Count());
      replacementState.processingModel     = mTextModel;
    }
  }

  ApplyAsyncAnchorClickedStates(parameters, *mTextModel->mLogicalModel);

  ////////////////////////////////////////////////////////////////////////////////
  // Retrieve the Line and Word Break Info.
  ////////////////////////////////////////////////////////////////////////////////

  lineBreakInfo.Resize(numberOfCharacters, TextAbstraction::LINE_NO_BREAK);
  SetLineBreakInfo(mModule.GetSegmentation(), utf32Characters, 0u, numberOfCharacters, lineBreakInfo);

  // Check if an ICU-based line break update is required.
  if(mModule.GetMultilanguageSupport().IsICULineBreakNeeded(parameters.language))
  {
    std::string currentText;
    Utf32ToUtf8(mTextModel->mLogicalModel->mText.Begin(), numberOfCharacters, currentText);
    mModule.GetMultilanguageSupport().UpdateICULineBreak(currentText, numberOfCharacters, lineBreakInfo.Begin(), parameters.language);
  }

  // Hyphenation
  if(parameters.lineWrapMode == LineWrapMode::HYPHENATION ||
     parameters.lineWrapMode == LineWrapMode::MIXED)
  {
    CharacterIndex startIndex          = 0u;
    CharacterIndex end                 = numberOfCharacters;
    LineBreakInfo* lineBreakInfoBuffer = lineBreakInfo.Begin();

    const std::string dictionaryLocale = parameters.language.empty()
                                           ? std::string()
                                           : GetHyphenationLocale(mModule.GetHyphenation(), parameters.language);
    const char*       dictionary       = parameters.language.empty() ? nullptr : dictionaryLocale.c_str();

    for(CharacterIndex index = startIndex; index < end; index++)
    {
      CharacterIndex wordEnd = index;
      while((*(lineBreakInfoBuffer + wordEnd) != TextAbstraction::LINE_ALLOW_BREAK) &&
            (*(lineBreakInfoBuffer + wordEnd) != TextAbstraction::LINE_MUST_BREAK))
      {
        wordEnd++;
      }

      if((wordEnd + 1) == end) // add last char
      {
        wordEnd++;
      }

      Vector<bool> hyphens =
        GetWordHyphens(mModule.GetHyphenation(), utf32Characters.Begin() + index, wordEnd - index, dictionary);

      for(CharacterIndex i = 0; i < (wordEnd - index) && i < hyphens.Size(); i++)
      {
        if(hyphens[i])
        {
          *(lineBreakInfoBuffer + index + i) = TextAbstraction::LINE_HYPHENATION_BREAK;
        }
      }

      index = wordEnd;
    }
  }

  // Create the paragraph info.
  mTextModel->mLogicalModel->CreateParagraphInfo(0u, numberOfCharacters);

  ////////////////////////////////////////////////////////////////////////////////
  // Retrieve the script runs.
  ////////////////////////////////////////////////////////////////////////////////

  mModule.GetMultilanguageSupport().SetScripts(utf32Characters, 0u, numberOfCharacters, scripts);

  ////////////////////////////////////////////////////////////////////////////////
  // Validate Fonts.
  ////////////////////////////////////////////////////////////////////////////////

  // Fit selects the effective default size. Authored span sizes still need
  // effective scale, independently of that selection and raster quality.
  const float defaultFontScale = (parameters.isTextFitEnabled || parameters.isTextFitCandidatesEnabled) ? 1.0f : parameters.effectiveTextScale;
  const float defaultScale     = defaultFontScale * parameters.renderScale;
  const float runScale         = parameters.effectiveTextScale * parameters.renderScale;
  const auto  pointsPerUnit    = mModule.GetFontClient().GetNumberOfPointsPerOneUnitOfPointSize();
  const auto  defaultPointSize = static_cast<TextAbstraction::PointSize26Dot6>(parameters.fontSize * defaultScale * pointsPerUnit);

  Property::Map* variationsMapPtr = mTextModel->mLogicalModel->GetVariationsMap();

  // Validates the fonts. If there is a character with no assigned font it sets a default one.
  // After this call, fonts are validated.
  if(processingSource.HasReplacements())
  {
    ValidateFontsForProcessingSource(mModule.GetMultilanguageSupport(),
                                     mModule.GetFontClient(),
                                     processingSource,
                                     scripts,
                                     defaultFontDescription,
                                     defaultPointSize,
                                     runScale,
                                     0u,
                                     numberOfCharacters,
                                     validFonts,
                                     variationsMapPtr,
                                     parameters.language);

    // AUTO replacement layout needs the exact scale-1 font choices in order
    // to make the same line-boundary decision at higher raster resolutions.
    // Keep this data request-local and use the normal validation path so
    // fallback, emoji and variable-font selection are not reconstructed from
    // a scaled FontId.
    if(UseLogicalReplacementAutoLineMetrics(parameters, true))
    {
      const float                            logicalFontScale = parameters.effectiveTextScale;
      const TextAbstraction::PointSize26Dot6 logicalDefaultPointSize =
        static_cast<TextAbstraction::PointSize26Dot6>(parameters.fontSize * defaultFontScale * pointsPerUnit);
      ValidateFontsForProcessingSource(mModule.GetMultilanguageSupport(),
                                       mModule.GetFontClient(),
                                       processingSource,
                                       scripts,
                                       defaultFontDescription,
                                       logicalDefaultPointSize,
                                       logicalFontScale,
                                       0u,
                                       numberOfCharacters,
                                       mReplacementData->logicalFontRuns,
                                       variationsMapPtr,
                                       parameters.language);
      mReplacementData->logicalDefaultFontId =
        mModule.GetFontClient().GetFontId(defaultFontDescription, logicalDefaultPointSize, 0u, variationsMapPtr, parameters.language);
      mReplacementData->lineMetricRenderScale = parameters.renderScale;
    }
  }
  else
  {
    mModule.GetMultilanguageSupport().ValidateFonts(mModule.GetFontClient(), utf32Characters, scripts,
                                                    fontDescriptionRuns, defaultFontDescription, defaultPointSize,
                                                    runScale, 0u, numberOfCharacters, validFonts, variationsMapPtr, parameters.language);
  }

  ////////////////////////////////////////////////////////////////////////////////
  // Retrieve the Bidirectional info.
  ////////////////////////////////////////////////////////////////////////////////

  // Update the layout direction policy to text model.
  mTextModel->mLayoutDirectionMode = parameters.layoutDirectionPolicy;

  mIsTextMirrored                 = false;
  const Length numberOfParagraphs = static_cast<Dali::Ui::Text::Length>(mTextModel->mLogicalModel->mParagraphInfo.Count());

  bidirectionalInfo.Reserve(numberOfParagraphs);

  // Calculates the bidirectional info for the whole paragraph if it contains right to left scripts.
  SetBidirectionalInfo(mModule.GetBidirectionalSupport(), utf32Characters, scripts, lineBreakInfo, 0u,
                       numberOfCharacters, bidirectionalInfo, mTextModel->mLogicalModel->mBidirectionalLineInfo,
                       (mTextModel->mLayoutDirectionMode != LayoutDirectionMode::CONTENTS),
                       parameters.layoutDirection);

  if(0u != bidirectionalInfo.Count())
  {
    // Only set the character directions if there is right to left characters.
    Vector<CharacterDirection>& directions = mTextModel->mLogicalModel->mCharacterDirections;
    GetCharactersDirection(mModule.GetBidirectionalSupport(), bidirectionalInfo, numberOfCharacters, 0u,
                           numberOfCharacters, directions);

    // This paragraph has right to left text. Some characters may need to be mirrored.
    // TODO: consider if the mirrored string can be stored as well.

    mIsTextMirrored = GetMirroredText(mModule.GetBidirectionalSupport(), utf32Characters, directions, bidirectionalInfo,
                                      0u, numberOfCharacters, mirroredUtf32Characters);
  }
  else
  {
    // There is no right to left characters. Clear the directions vector.
    mTextModel->mLogicalModel->mCharacterDirections.Clear();
  }

  ////////////////////////////////////////////////////////////////////////////////
  // Retrieve the glyphs. Text shaping
  ////////////////////////////////////////////////////////////////////////////////

  Vector<GlyphInfo>& glyphs = mTextModel->mVisualModel->mGlyphs;
  Vector<GlyphIndex> newParagraphGlyphs;
  newParagraphGlyphs.Reserve(numberOfParagraphs);

  const Length currentNumberOfGlyphs = static_cast<Dali::Ui::Text::Length>(glyphs.Count());

  const Vector<Character>& textToShape = mIsTextMirrored ? mirroredUtf32Characters : utf32Characters;

  // Shapes the text.
  if(!ShapeTextForProcessingSource(mModule.GetShaping(),
                                   mModule.GetFontClient(),
                                   processingSource,
                                   textToShape,
                                   lineBreakInfo,
                                   scripts,
                                   validFonts,
                                   0u,
                                   0u,
                                   numberOfCharacters,
                                   *mTextModel->mVisualModel,
                                   newParagraphGlyphs,
                                   parameters.language,
                                   parameters.language.empty() ? mShapingLanguage : parameters.language))
  {
    // Keep the source text in the completion model; layout/render use its
    // empty visual state until a later request can shape successfully.
    return;
  }

  // Create the 'number of glyphs' per character and the glyph to character conversion tables.
  mTextModel->mVisualModel->CreateGlyphsPerCharacterTable(0u, 0u, numberOfCharacters);
  mTextModel->mVisualModel->CreateCharacterToGlyphTable(0u, 0u, numberOfCharacters);

  ////////////////////////////////////////////////////////////////////////////////
  // Retrieve the glyph's metrics.
  ////////////////////////////////////////////////////////////////////////////////

  const Length numberOfGlyphs = static_cast<Length>(glyphs.Count()) - currentNumberOfGlyphs;

  GetGlyphMetricsForProcessingSource(*mMetrics,
                                     processingSource,
                                     glyphs,
                                     0u,
                                     numberOfGlyphs,
                                     newParagraphGlyphs);

  ////////////////////////////////////////////////////////////////////////////////
  // Set the color runs in glyphs.
  ////////////////////////////////////////////////////////////////////////////////

  // Set the color runs in glyphs.
  SetColorSegmentationInfo(mTextModel->mLogicalModel->mColorRuns, mTextModel->mVisualModel->mCharactersToGlyph,
                           mTextModel->mVisualModel->mGlyphsPerCharacter, 0u, 0u, numberOfCharacters,
                           mTextModel->mVisualModel->mColors, mTextModel->mVisualModel->mColorIndices);

  if(mTextModel->mLogicalModel->mGradientSpanData)
  {
    Text::Internal::SetGradientSpanSegmentationInfo(*mTextModel->mLogicalModel->mGradientSpanData,
                                                    mTextModel->mVisualModel->mCharactersToGlyph,
                                                    mTextModel->mVisualModel->mGlyphsPerCharacter,
                                                    0u,
                                                    0u,
                                                    numberOfCharacters);
  }

  // Set the background color runs in glyphs.
  SetColorSegmentationInfo(mTextModel->mLogicalModel->mBackgroundColorRuns,
                           mTextModel->mVisualModel->mCharactersToGlyph, mTextModel->mVisualModel->mGlyphsPerCharacter,
                           0u, 0u, numberOfCharacters, mTextModel->mVisualModel->mBackgroundColors,
                           mTextModel->mVisualModel->mBackgroundColorIndices);

  ////////////////////////////////////////////////////////////////////////////////
  // Update visual model for StyledText range style.
  ////////////////////////////////////////////////////////////////////////////////

  if(parameters.hasStyledTextStyleSnapshot)
  {
    const Vector<UnderlinedCharacterRun>&    underlinedCharacterRuns = mTextModel->mLogicalModel->mUnderlinedCharacterRuns;
    const Vector<StrikethroughCharacterRun>& strikethroughCharacterRuns =
      mTextModel->mLogicalModel->mStrikethroughCharacterRuns;
    const Vector<CharacterSpacingCharacterRun>& characterSpacingCharacterRuns =
      mTextModel->mLogicalModel->mCharacterSpacingCharacterRuns;
    const Vector<GlyphIndex>& charactersToGlyph  = mTextModel->mVisualModel->mCharactersToGlyph;
    const Vector<Length>&     glyphsPerCharacter = mTextModel->mVisualModel->mGlyphsPerCharacter;

    ////////////////////////////////////////////////////////////////////////////////
    // Markup underline
    ////////////////////////////////////////////////////////////////////////////////

    // Should clear previous underline runs.
    mTextModel->mVisualModel->mUnderlineRuns.Clear();

    for(Vector<UnderlinedCharacterRun>::ConstIterator it    = underlinedCharacterRuns.Begin(),
                                                      endIt = underlinedCharacterRuns.End();
        it != endIt; ++it)
    {
      CharacterIndex characterIndex        = it->characterRun.characterIndex;
      Length         runNumberOfCharacters = it->characterRun.numberOfCharacters;

      if(runNumberOfCharacters == 0)
      {
        continue;
      }

      // Create one run for all glyphs of all run's characters that has same properties
      // This enhance performance and reduce the needed memory to store glyphs-runs
      UnderlinedGlyphRun underlineGlyphRun;
      underlineGlyphRun.properties              = ResolveDecorationProperties(it->properties, parameters.decorationUiScale);
      underlineGlyphRun.glyphRun.glyphIndex     = charactersToGlyph[characterIndex];
      underlineGlyphRun.glyphRun.numberOfGlyphs = glyphsPerCharacter[characterIndex];

      for(Length index = 1u; index < runNumberOfCharacters; index++)
      {
        underlineGlyphRun.glyphRun.numberOfGlyphs += glyphsPerCharacter[characterIndex + index];
      }

      mTextModel->mVisualModel->mUnderlineRuns.PushBack(underlineGlyphRun);
    }

    ////////////////////////////////////////////////////////////////////////////////
    // Markup strikethrough
    ////////////////////////////////////////////////////////////////////////////////

    // Should clear previous strikethrough runs.
    mTextModel->mVisualModel->mStrikethroughRuns.Clear();

    for(Vector<StrikethroughCharacterRun>::ConstIterator it    = strikethroughCharacterRuns.Begin(),
                                                         endIt = strikethroughCharacterRuns.End();
        it != endIt; ++it)
    {
      CharacterIndex characterIndex        = it->characterRun.characterIndex;
      Length         runNumberOfCharacters = it->characterRun.numberOfCharacters;

      if(runNumberOfCharacters == 0)
      {
        continue;
      }

      StrikethroughGlyphRun strikethroughGlyphRun;
      strikethroughGlyphRun.properties              = ResolveDecorationProperties(it->properties, parameters.decorationUiScale);
      strikethroughGlyphRun.glyphRun.glyphIndex     = charactersToGlyph[characterIndex];
      strikethroughGlyphRun.glyphRun.numberOfGlyphs = glyphsPerCharacter[characterIndex];

      for(Length index = 1u; index < runNumberOfCharacters; index++)
      {
        strikethroughGlyphRun.glyphRun.numberOfGlyphs += glyphsPerCharacter[characterIndex + index];
      }

      mTextModel->mVisualModel->mStrikethroughRuns.PushBack(strikethroughGlyphRun);
    }

    ////////////////////////////////////////////////////////////////////////////////
    // Markup character spacing
    ////////////////////////////////////////////////////////////////////////////////

    // Should clear previous character spacing runs.
    mTextModel->mVisualModel->mCharacterSpacingRuns.Clear();

    for(Vector<CharacterSpacingCharacterRun>::ConstIterator it    = characterSpacingCharacterRuns.Begin(),
                                                            endIt = characterSpacingCharacterRuns.End();
        it != endIt; ++it)
    {
      const CharacterIndex& characterIndex        = it->characterRun.characterIndex;
      const Length&         runNumberOfCharacters = it->characterRun.numberOfCharacters;

      if(runNumberOfCharacters == 0)
      {
        continue;
      }

      CharacterSpacingGlyphRun characterSpacingGlyphRun;
      characterSpacingGlyphRun.value                   = it->value;
      characterSpacingGlyphRun.glyphRun.glyphIndex     = charactersToGlyph[characterIndex];
      characterSpacingGlyphRun.glyphRun.numberOfGlyphs = glyphsPerCharacter[characterIndex];

      for(Length index = 1u; index < runNumberOfCharacters; index++)
      {
        characterSpacingGlyphRun.glyphRun.numberOfGlyphs += glyphsPerCharacter[characterIndex + index];
      }

      mTextModel->mVisualModel->mCharacterSpacingRuns.PushBack(characterSpacingGlyphRun);
    }
  }
}

void AsyncTextLoader::UpdateReplacementProcessing(AsyncTextParameters& parameters, FontId defaultFontId)
{
  if(!mReplacementData || !mReplacementData->renderState.projection.HasReplacements())
  {
    return;
  }

  ReplacementRenderState& replacementState = mReplacementData->renderState;

  View finalView;
  finalView.SetVisualModel(mTextModel->mVisualModel);
  finalView.SetLogicalModel(mTextModel->mLogicalModel);
  // One async request may perform natural-size, height-for-width, text-fit and
  // final fixed-size layouts. Each pass mutates the worker model and therefore
  // receives its own final-elision generation; the request generation remains
  // separately available for UI-thread stale-result rejection.
  const uint64_t finalGeneration             = ++mReplacementData->finalElisionGeneration;
  bool           useAuthoritativeEndEllipsis = false;
  if(mTextModel->mElideEnabled)
  {
    for(const LineRun& line : mTextModel->mVisualModel->mLines)
    {
      useAuthoritativeEndEllipsis |= line.ellipsis;
    }
    useAuthoritativeEndEllipsis |= mTextModel->mVisualModel->mLines.Empty() &&
                                   !mTextModel->mLogicalModel->mText.Empty();
  }
  bool authoritativeEndEllipsisResolved = false;
  if(useAuthoritativeEndEllipsis)
  {
    const Size textLayoutArea(parameters.textWidth, parameters.textHeight);
    authoritativeEndEllipsisResolved = ResolveEndEllipsis(*mTextModel,
                                                          textLayoutArea,
                                                          mModule.GetFontClient(),
                                                          replacementState.finalElision,
                                                          defaultFontId);
    DALI_ASSERT_DEBUG(authoritativeEndEllipsisResolved && replacementState.finalElision.resolved &&
                      "Supported async replacement END layout must publish an authoritative final result");
    if(authoritativeEndEllipsisResolved)
    {
      replacementState.finalElision.layoutGeneration = finalGeneration;
      FinalizeEndEllipsisGeometry(*mTextModel,
                                  textLayoutArea,
                                  parameters.layoutDirection,
                                  mTextModel->mLayoutDirectionMode != LayoutDirectionMode::CONTENTS,
                                  mLayoutEngine,
                                  replacementState.finalElision);
    }
  }
  if(!authoritativeEndEllipsisResolved)
  {
    finalView.ResolveFinalElision(mModule.GetFontClient(),
                                  replacementState.finalElision,
                                  finalGeneration);
  }

  ReplacementRenderState& result = replacementState;
  result.processingModel         = mTextModel;
  result.layoutSize              = result.finalElision.HasAuthoritativeLayout()
                                     ? result.finalElision.layoutSize
                                     : mTextModel->mVisualModel->GetLayoutSize();
  result.sourceRevision          = parameters.replacementSourceSnapshot.sourceRevision;
  result.layoutGeneration        = parameters.replacementLayoutGeneration;

  if(mReplacementData->lineMetricRenderScale > 1.0f && !mReplacementData->logicalFontRuns.Empty())
  {
    ReplacementLineMetricData lineMetricData;
    lineMetricData.logicalFontRuns      = &mReplacementData->logicalFontRuns;
    lineMetricData.logicalDefaultFontId = mReplacementData->logicalDefaultFontId;
    lineMetricData.renderScale          = mReplacementData->lineMetricRenderScale;
    ExtractReplacementPlacements(*mTextModel,
                                 result.projection,
                                 result.finalElision,
                                 mModule.GetFontClient(),
                                 defaultFontId,
                                 lineMetricData,
                                 result.placements);
  }
  else
  {
    ExtractReplacementPlacements(*mTextModel,
                                 result.projection,
                                 result.finalElision,
                                 mModule.GetFontClient(),
                                 defaultFontId,
                                 result.placements);
  }
}

void AsyncTextLoader::CopyReplacementResult(AsyncTextRenderInfo& renderInfo, float renderScale) const
{
  if(!mReplacementData || !mReplacementData->renderState.projection.HasReplacements())
  {
    return;
  }

  const ReplacementRenderState& replacementState = mReplacementData->renderState;
  renderInfo.replacementPlacements               = replacementState.placements;
  renderInfo.replacementSourceRevision           = replacementState.sourceRevision;
  renderInfo.replacementLayoutGeneration         = replacementState.layoutGeneration;
  if(renderScale > 1.0f)
  {
    const float logicalScale = 1.0f / renderScale;
    for(ReplacementPlacement& placement : renderInfo.replacementPlacements)
    {
      placement.position *= logicalScale;
      placement.size *= logicalScale;
    }
  }
}

const Model* AsyncTextLoader::GetRenderTextModel() const
{
  if(mReplacementData &&
     mReplacementData->renderState.processingModel &&
     mReplacementData->renderState.projection.HasReplacements())
  {
    return mReplacementData->renderState.processingModel.Get();
  }
  return mTextModel.Get();
}

void AsyncTextLoader::CopyRenderModelSummary(AsyncTextRenderInfo& renderInfo) const
{
  const Model* const renderModel = GetRenderTextModel();
  renderInfo.lineCount           = renderModel ? renderModel->GetNumberOfLines() : 0u;
  renderInfo.isTextDirectionRTL  = false;
  if(renderModel && !renderModel->mVisualModel->mLines.Empty())
  {
    renderInfo.isTextDirectionRTL = renderModel->mVisualModel->mLines[0u].direction;
  }
}

Size AsyncTextLoader::Layout(AsyncTextParameters& parameters, bool& updated)
{
  bool maximumNumberOfLinesExceeded = false;
  return Layout(parameters, updated, maximumNumberOfLinesExceeded);
}

Size AsyncTextLoader::Layout(AsyncTextParameters& parameters, bool& updated,
                             bool& maximumNumberOfLinesExceeded)
{
  maximumNumberOfLinesExceeded = false;

  ////////////////////////////////////////////////////////////////////////////////
  // Layout the text.
  ////////////////////////////////////////////////////////////////////////////////

  Length& numberOfCharacters = mNumberOfCharacters;

  const Size textLayoutArea(parameters.textWidth, parameters.textHeight);

  const Length totalNumberOfGlyphs = static_cast<Dali::Ui::Text::Length>(mTextModel->mVisualModel->mGlyphs.Count());

  if(0u == totalNumberOfGlyphs)
  {
    mTextModel->mVisualModel->SetLayoutSize(Size::ZERO);

    // Nothing else to do if there is no glyphs.
    UpdateReplacementProcessing(parameters, 0u);
    DALI_LOG_RELEASE_INFO("no glyphs\n");
    return Size::ZERO;
  }

  // Calculate the number of glyphs to layout.
  const Vector<GlyphIndex>& charactersToGlyph        = mTextModel->mVisualModel->mCharactersToGlyph;
  const Vector<Length>&     glyphsPerCharacter       = mTextModel->mVisualModel->mGlyphsPerCharacter;
  const GlyphIndex* const   charactersToGlyphBuffer  = charactersToGlyph.Begin();
  const Length* const       glyphsPerCharacterBuffer = glyphsPerCharacter.Begin();

  const CharacterIndex startIndex      = 0u;
  const CharacterIndex lastIndex       = numberOfCharacters > 0u ? numberOfCharacters - 1u : 0u;
  const GlyphIndex     startGlyphIndex = 0u;

  // Make sure the index is not out of bound
  if(charactersToGlyph.Count() != glyphsPerCharacter.Count() || numberOfCharacters > charactersToGlyph.Count() ||
     (lastIndex > charactersToGlyph.Count() && charactersToGlyph.Count() > 0u))
  {
    DALI_LOG_ERROR("Attempting to access invalid buffer\n");
    DALI_LOG_ERROR("Current text is: %s\n", parameters.text.c_str());
    DALI_LOG_ERROR(
      "startIndex: %u, lastIndex: %u, requestedNumberOfCharacters: %u, charactersToGlyph.Count = %lu, "
      "glyphsPerCharacter.Count = %lu\n",
      startIndex, lastIndex, numberOfCharacters, charactersToGlyph.Count(), glyphsPerCharacter.Count());
    return Size::ZERO;
  }

  const Length numberOfGlyphs =
    (numberOfCharacters > 0u)
      ? *(charactersToGlyphBuffer + lastIndex) + *(glyphsPerCharacterBuffer + lastIndex) - startGlyphIndex
      : 0u;
  const Text::Layout::Engine::Type layoutType =
    parameters.isMultiLine ? Text::Layout::Engine::MULTI_LINE_BOX : Text::Layout::Engine::SINGLE_LINE_BOX;
  mLayoutEngine.SetLayout(layoutType);

  // Set minimun line size, line spacing, relative line size.
  mLayoutEngine.SetFontSizeScale(parameters.effectiveTextScale);
  // Candidates keep authored line height in the completion snapshot. Apply
  // raster quality to their metrics here, just as SetupRenderScale does for
  // ordinary line height, without changing the candidate selection order.
  mLayoutEngine.SetDefaultLineSize(parameters.minLineSize * (parameters.isTextFitCandidatesEnabled ? parameters.renderScale : 1.f));
  mLayoutEngine.SetDefaultLineSpacing(0.0f);
  mLayoutEngine.SetRelativeLineSize(parameters.relativeLineSize);

  const ReplacementRenderState* replacementState     = mReplacementData ? &mReplacementData->renderState : nullptr;
  const bool                    hasActiveReplacement = replacementState && replacementState->projection.HasReplacements();

  // Text fit and fit candidates are already converted to effective scaled font sizes
  // before CheckForTextFit(). Avoid applying effectiveTextScale again here.
  float fontPointSize = (parameters.isTextFitEnabled || parameters.isTextFitCandidatesEnabled)
                          ? parameters.fontSize
                          : parameters.fontSize * parameters.effectiveTextScale;
  if(hasActiveReplacement && parameters.renderScale > 1.0f && parameters.relativeLineSize >= 0.0f)
  {
    // Replacement glyph metrics are in worker coordinates. Scale only the
    // relative-line-height reference used by that same replacement layout.
    fontPointSize *= parameters.renderScale;
  }
  mLayoutEngine.SetFontPixelSize(ConvertPointToPixel(fontPointSize, mModule.GetFontClient()));

  // Set vertical line alignment.
  mTextModel->mVerticalLineAlignment = parameters.verticalLineAlignment;
  mTextModel->mVisualModel->SetVerticalLineAlignment(parameters.verticalLineAlignment);

  // Set character spacing.
  mTextModel->mVisualModel->SetCharacterSpacing(parameters.characterSpacing);

  // Set the layout parameters.
  mTextModel->mLineWrapMode = parameters.lineWrapMode;

  // Set the layout parameters.
  Layout::Parameters layoutParameters(textLayoutArea, mTextModel, mModule.GetFontClient(),
                                      mModule.GetBidirectionalSupport());
  // Resize the vector of positions to have the same size than the vector of glyphs.
  Vector<Vector2>& glyphPositions = mTextModel->mVisualModel->mGlyphPositions;
  glyphPositions.Resize(totalNumberOfGlyphs);

  // The initial glyph and the number of glyphs to layout.
  layoutParameters.startGlyphIndex        = startGlyphIndex;
  layoutParameters.numberOfGlyphs         = numberOfGlyphs;
  layoutParameters.startLineIndex         = 0u;
  layoutParameters.estimatedNumberOfLines = 1u;
  layoutParameters.maximumNumberOfLines   = parameters.maximumNumberOfLines;
  layoutParameters.interGlyphExtraAdvance = 0.f;

  // Whether the last character is a new paragraph character.
  const Character* const textBuffer = mTextModel->mLogicalModel->mText.Begin();
  layoutParameters.isLastNewParagraph =
    TextAbstraction::IsNewParagraph(*(textBuffer + (mTextModel->mLogicalModel->mText.Count() - 1u)));

  // Update the ellipsis
  bool ellipsisEnabled      = parameters.ellipsis;
  mTextModel->mElideEnabled = ellipsisEnabled;
  mTextModel->mVisualModel->SetTextElideEnabled(ellipsisEnabled);

  // Update the visual model.
  Size       newLayoutSize; // The size of the text after it has been laid-out.
  bool       isMarqueeEnabled            = parameters.isMarqueeEnabled;
  bool       isMarqueeMaxTextureExceeded = parameters.isMarqueeMaxTextureExceeded;
  bool       isHiddenInputEnabled        = false;
  const auto layoutText                  = [&](ReplacementLayoutData* replacementLayoutData)
  {
    layoutParameters.replacementLayoutData = replacementLayoutData;
    updated                                = mLayoutEngine.LayoutText(layoutParameters, newLayoutSize, ellipsisEnabled, isMarqueeEnabled, isMarqueeMaxTextureExceeded, isHiddenInputEnabled);
  };

  FontId replacementDefaultFontId = 0u;
  if(hasActiveReplacement)
  {
    const bool                             textFit            = parameters.isTextFitEnabled || parameters.isTextFitCandidatesEnabled;
    const float                            effectiveTextScale = textFit ? 1.0f : parameters.effectiveTextScale;
    const float                            fontScale          = effectiveTextScale * parameters.renderScale;
    const uint32_t                         pointsPerUnit      = mModule.GetFontClient().GetNumberOfPointsPerOneUnitOfPointSize();
    const TextAbstraction::PointSize26Dot6 pointSize =
      static_cast<TextAbstraction::PointSize26Dot6>(parameters.fontSize * fontScale * pointsPerUnit);
    TextAbstraction::FontDescription defaultFontDescription;
    defaultFontDescription.family = parameters.fontFamily;
    defaultFontDescription.weight = parameters.fontWeight;
    defaultFontDescription.width  = parameters.fontWidth;
    defaultFontDescription.slant  = parameters.fontSlant;

    ReplacementLayoutData replacementLayoutData;
    replacementLayoutData.runs                = &replacementState->projection.GetReplacementRuns();
    replacementDefaultFontId                  = mModule.GetFontClient().GetFontId(defaultFontDescription, pointSize, 0u, nullptr, parameters.language);
    replacementLayoutData.defaultFontId       = replacementDefaultFontId;
    replacementLayoutData.horizontalAlignment = parameters.horizontalAlignment;
    replacementLayoutData.layoutDirection     = parameters.layoutDirection;
    replacementLayoutData.matchLayoutDirection =
      mTextModel->mLayoutDirectionMode != LayoutDirectionMode::CONTENTS;
    if(UseLogicalReplacementAutoLineMetrics(parameters, true) &&
       mReplacementData->lineMetricRenderScale == parameters.renderScale &&
       !mReplacementData->logicalFontRuns.Empty())
    {
      replacementLayoutData.lineMetricData.logicalFontRuns      = &mReplacementData->logicalFontRuns;
      replacementLayoutData.lineMetricData.logicalDefaultFontId = mReplacementData->logicalDefaultFontId;
      replacementLayoutData.lineMetricData.renderScale          = mReplacementData->lineMetricRenderScale;
    }
    layoutText(&replacementLayoutData);
  }
  else
  {
    layoutText(nullptr);
  }
  maximumNumberOfLinesExceeded = layoutParameters.maximumNumberOfLinesExceeded;

  mTextModel->mVisualModel->SetLayoutSize(newLayoutSize);
  if(mTypesetter)
  {
    mTypesetter->SetFinalElisionResult(nullptr);
  }
  mEndEllipsisResult.reset();
  bool hasEndEllipsisCandidate = false;
  for(const LineRun& line : mTextModel->mVisualModel->mLines)
  {
    hasEndEllipsisCandidate |= line.ellipsis;
  }
  const bool hasNoVisibleEndLine = !updated && mTextModel->mVisualModel->mLines.Empty() &&
                                   !mTextModel->mLogicalModel->mText.Empty();
  if(!hasActiveReplacement && ellipsisEnabled &&
     (hasEndEllipsisCandidate || hasNoVisibleEndLine))
  {
    mEndEllipsisResult  = std::make_unique<FinalElisionResult>();
    const bool resolved = ResolveEndEllipsis(*mTextModel,
                                             textLayoutArea,
                                             mModule.GetFontClient(),
                                             *mEndEllipsisResult);
    DALI_ASSERT_DEBUG(resolved && mEndEllipsisResult->resolved &&
                      "Supported async END layout must publish an authoritative final result");
    if(resolved)
    {
      newLayoutSize = mEndEllipsisResult->layoutSize;
    }
    else
    {
      mEndEllipsisResult.reset();
    }
  }
  mIsTextDirectionRTL = false;

  if(!mTextModel->mVisualModel->mLines.Empty())
  {
    mIsTextDirectionRTL = mTextModel->mVisualModel->mLines[0u].direction;
  }

  // Store the actual size of the text after it has been laid-out.
  // The source VisualModel keeps the pre-elision layout size set above.
  // newLayoutSize may now be the authoritative final-domain output size.

  ////////////////////////////////////////////////////////////////////////////////
  // Align the text.
  ////////////////////////////////////////////////////////////////////////////////

  mTextModel->mHorizontalAlignment = parameters.horizontalAlignment;

  Vector<LineRun>& lines = mTextModel->mVisualModel->mLines; // The laid out lines.

  // Calculate the horizontal offset according with the given alignment.
  float alignmentOffset = 0.f;

  // Need to align with the control's size as the text may contain lines
  // starting either with left to right text or right to left.
  AlignTextLines(mLayoutEngine,
                 textLayoutArea,
                 0u,
                 numberOfCharacters,
                 *mTextModel,
                 lines,
                 alignmentOffset,
                 parameters.layoutDirection,
                 mTextModel->mLayoutDirectionMode != LayoutDirectionMode::CONTENTS);
  if(mEndEllipsisResult)
  {
    FinalizeEndEllipsisGeometry(*mTextModel,
                                textLayoutArea,
                                parameters.layoutDirection,
                                mTextModel->mLayoutDirectionMode != LayoutDirectionMode::CONTENTS,
                                mLayoutEngine,
                                *mEndEllipsisResult);
  }

  // Calculate vertical offset.
  Size layoutSize = mEndEllipsisResult && mEndEllipsisResult->HasAuthoritativeLayout()
                      ? mEndEllipsisResult->layoutSize
                      : mTextModel->mVisualModel->GetLayoutSize();

  switch(parameters.verticalAlignment)
  {
    case Text::Alignment::START:
    {
      mTextModel->mScrollPosition.y = 0.f;
      break;
    }
    case Text::Alignment::CENTER:
    {
      mTextModel->mScrollPosition.y = floorf(0.5f * (textLayoutArea.height - layoutSize.height));
      break;
    }
    case Text::Alignment::END:
    {
      mTextModel->mScrollPosition.y = textLayoutArea.height - layoutSize.height;
      break;
    }
  }

  // Every secondary layout/text-fit/max-size path calls Layout(), so this is the final aligned placement source.
  UpdateReplacementProcessing(parameters, replacementDefaultFontId);

  if(replacementState && replacementState->processingModel &&
     replacementState->projection.HasReplacements())
  {
    if(!replacementState->processingModel->mVisualModel->mLines.Empty())
    {
      mIsTextDirectionRTL = replacementState->processingModel->mVisualModel->mLines[0u].direction;
    }
    return replacementState->layoutSize;
  }

  return newLayoutSize;
}

AsyncTextRenderInfo AsyncTextLoader::Render(AsyncTextParameters& parameters)
{
  // Horizontal marquee textures use local glyph coordinates. Natural-size
  // measurement leaves line alignment relative to MAX_FLOAT in the model;
  // final screen alignment belongs to TextScroller. Apply the same policy to
  // every payload, including the common text/style passes before marquee.
  const bool ignoreHorizontalAlignment = parameters.isMarqueeEnabled &&
                                         parameters.marqueeOrientation == Text::MarqueeOrientation::HORIZONTAL;

  ReplacementRenderState* replacementState = mReplacementData ? &mReplacementData->renderState : nullptr;
  ModelPtr                renderModel      = (replacementState && replacementState->processingModel &&
                          replacementState->projection.HasReplacements())
                                               ? replacementState->processingModel
                                               : mTextModel;

  // render test
  mTypesetter->SetFontClient(mModule.GetFontClient());
  mTypesetter->SetModel(renderModel.Get());
  if(replacementState && replacementState->projection.HasReplacements())
  {
    mTypesetter->SetFinalElisionResult(&replacementState->finalElision);
  }
  else if(mEndEllipsisResult && mEndEllipsisResult->resolved)
  {
    mTypesetter->SetFinalElisionResult(mEndEllipsisResult.get());
  }

  // Check whether it is a markup text with multiple text colors
  const Vector4* const    colorsBuffer       = renderModel->GetColors();
  const ColorIndex* const colorIndicesBuffer = renderModel->GetColorIndices();

  const Text::GlyphInfo* const glyphsBuffer          = renderModel->GetGlyphs();
  const Text::Length           numberOfGlyphs        = renderModel->GetNumberOfGlyphs();
  const bool                   hasColorIndexBuffer   = nullptr != colorsBuffer && nullptr != colorIndicesBuffer;
  TextAbstraction::FontClient& fontClient            = mModule.GetFontClient();
  const auto*                  gradientSpanData      = renderModel->GetGradientSpanModelData();
  const bool                   hasGradientSpan       = gradientSpanData && !gradientSpanData->glyphPaintIndices.Empty();
  bool                         hasMultipleTextColors = hasGradientSpan;
  bool                         containsColorGlyph    = false;
  for(Text::Length glyphIndex = 0; glyphIndex < numberOfGlyphs; glyphIndex++)
  {
    if(hasColorIndexBuffer && *(colorIndicesBuffer + glyphIndex) > 0u)
    {
      hasMultipleTextColors = true;
    }

    if(!containsColorGlyph)
    {
      const Text::GlyphInfo* const glyphInfo = glyphsBuffer + glyphIndex;
      if(IsRenderableColorGlyph(fontClient, glyphInfo->fontId, glyphInfo->index))
      {
        containsColorGlyph = true;
      }
    }

    if(hasMultipleTextColors && containsColorGlyph)
    {
      break;
    }
  }

  // Check whether the text contains any style colors (e.g. underline color, shadow color, etc.)
  const bool     shadowEnabled = renderModel->IsShadowEnabled();
  const Vector2& shadowOffset  = renderModel->GetShadowOffset();

  const bool outlineEnabled    = renderModel->IsOutlineEnabled();
  const bool backgroundEnabled = renderModel->IsBackgroundEnabled();
  // Legacy "Markup" accessors also report range decoration runs produced by StyledText spans.
  const bool underlineRunEnabled     = renderModel->IsMarkupUnderlineSet();
  const bool strikethroughRunEnabled = renderModel->IsMarkupStrikethroughSet();
  const bool underlineEnabled        = renderModel->IsUnderlineEnabled() || underlineRunEnabled;
  const bool strikethroughEnabled    = renderModel->IsStrikethroughEnabled() || strikethroughRunEnabled;
  const bool backgroundMarkupSet     = renderModel->IsMarkupBackgroundColorSet();
  const bool cutoutEnabled           = renderModel->IsCutoutEnabled();
  const bool styleTextureEnabled     = shadowEnabled || outlineEnabled || backgroundEnabled || backgroundMarkupSet;
  const bool styleBlocksTextGradient = cutoutEnabled;
  const bool styleEnabled            = styleTextureEnabled || styleBlocksTextGradient;
  const bool isOverlayStyle          = underlineEnabled || strikethroughEnabled;
  const bool embossEnabled           = parameters.isEmbossEnabled;
  const bool marqueeGradientCoverage = parameters.isMarqueeEnabled && parameters.isTextGradientRequested &&
                                       !hasMultipleTextColors && !containsColorGlyph &&
                                       !styleBlocksTextGradient && !embossEnabled;

  // Create RGBA texture if the text contains emojis or multiple text colors, otherwise L8 texture
  Pixel::Format textPixelFormat =
    (containsColorGlyph || hasMultipleTextColors || cutoutEnabled) ? Pixel::RGBA8888 : Pixel::L8;

  // The width is the control's width, height is the minimum height of the text.
  // This calculated layout size determines the size of the pixel data buffer.
  Size layoutSize = renderModel->mVisualModel->GetLayoutSize();
  layoutSize.x    = parameters.textWidth;

  if(parameters.isMarqueeEnabled && parameters.marqueeOrientation == Text::MarqueeOrientation::VERTICAL)
  {
    layoutSize.y = parameters.textHeight;
  }

  if(shadowEnabled && shadowOffset.y > Math::MACHINE_EPSILON_1)
  {
    layoutSize.y += shadowOffset.y;
  }

  float outlineWidth = outlineEnabled ? renderModel->GetOutlineWidth() : 0.0f;
  layoutSize.y += outlineWidth * 2.0f;
  layoutSize.y = std::min(layoutSize.y, parameters.textHeight);

  if(cutoutEnabled)
  {
    // We need to store the offset including padding and vertical alignment.
    const float density = parameters.isMarqueeEnabled ? 1.f : std::max(parameters.renderScale, 1.f);
    const float xOffset = std::round(parameters.padding.start * density);
    const float yOffset = std::round(parameters.padding.top * density + (parameters.textHeight - layoutSize.y) *
                                                                          VERTICAL_ALIGNMENT_TABLE[static_cast<int>(parameters.verticalAlignment)]);
    renderModel->mVisualModel->SetOffsetWithCutout(Vector2(xOffset, yOffset));

    // The layout size is set to the text control size including padding.
    layoutSize.x = parameters.textWidth + (parameters.padding.start + parameters.padding.end) * density;
    layoutSize.y = parameters.textHeight + (parameters.padding.top + parameters.padding.bottom) * density;
  }

  // Use the same return object on every path to preserve return-value elision.
  AsyncTextRenderInfo renderInfo;

  // Height tiles currently use display-pixel coordinates. They cannot crop a
  // scaled raster without losing content. Keep 1x height tiling, but reject a
  // scaled request before producing any bitmap if its raster needs tiling.
  // Marquee has already resolved its actual, capped raster size at this point.
  if(!cutoutEnabled && parameters.maxTextureSize > 0 && (parameters.renderScale > 1.0f || parameters.isMarqueeEnabled))
  {
    int32_t width, height;
    if(!Raster::Convert(layoutSize.x, width) || !Raster::Convert(layoutSize.y, height) ||
       width > parameters.maxTextureSize || height > parameters.maxTextureSize)
    {
      DALI_LOG_ERROR("Async text raster size (%f, %f) exceeds texture limit %d at RenderScale %f\n",
                     layoutSize.x, layoutSize.y, parameters.maxTextureSize, parameters.renderScale);
      // Keep the rejected raster dimensions so completion can distinguish this
      // limit check from other results that legitimately contain no pixels.
      renderInfo.size = layoutSize;
      return renderInfo;
    }
  }

  // Match the synchronous Label's width clipping. Height can use the existing
  // 1x tile path; there is no horizontal tiling path.
  if(!cutoutEnabled && parameters.maxTextureSize > 0)
  {
    layoutSize.x = std::min(layoutSize.x, static_cast<float>(parameters.maxTextureSize));
  }

  // Check the text direction
  Direction textDirection = mIsTextDirectionRTL ? Direction::RIGHT_TO_LEFT : Direction::LEFT_TO_RIGHT;

  if(!parameters.isMarqueeEnabled)
  {
    renderInfo.isMarqueeStartAnchorResolved          = true;
    renderInfo.isMarqueeFittingStartGeometryResolved = true;
    renderInfo.marqueeStartAnchor =
      ResolveMarqueeStartAnchor(mEndEllipsisResult.get(), renderModel->mVisualModel.Get());
    renderInfo.marqueeFittingStartGeometry =
      ResolveMarqueeFittingStartGeometry(renderModel.Get());
    const float geometryScale = std::max(parameters.renderScale, 1.0f);
    if(renderInfo.marqueeStartAnchor.valid)
    {
      renderInfo.marqueeStartAnchor.staticControlX /= geometryScale;
    }
    if(renderInfo.marqueeFittingStartGeometry.valid)
    {
      renderInfo.marqueeFittingStartGeometry.staticTranslation /= geometryScale;
    }
  }

  bool isRenderScale = parameters.renderScale > 1.0f ? true : false;
  if(isRenderScale)
  {
    float width     = layoutSize.width / parameters.renderScale;
    float height    = layoutSize.height / parameters.renderScale;
    renderInfo.size = Size(width, height);
  }
  else
  {
    renderInfo.size = layoutSize;
  }
  renderInfo.textLogicalBounds = CalculateGradientContentBounds(layoutSize,
                                                                renderModel->mVisualModel->GetLayoutSize(),
                                                                renderModel->mVisualModel->mLines.Begin(),
                                                                static_cast<Dali::Ui::Text::Length>(renderModel->mVisualModel->mLines.Count()),
                                                                parameters.verticalAlignment,
                                                                parameters.isMarqueeEnabled &&
                                                                  parameters.marqueeOrientation == Text::MarqueeOrientation::HORIZONTAL);
  const Text::ReplacementProjection* activeProjection =
    (replacementState && replacementState->processingModel && replacementState->projection.HasReplacements())
      ? &replacementState->projection
      : nullptr;
  const Text::FinalElisionResult* activeFinalElision = activeProjection
                                                         ? &replacementState->finalElision
                                                         : nullptr;
  renderInfo.anchorHitRegions                        = BuildAsyncAnchorHitRegions(mTextModel,
                                                                                  renderModel,
                                                                                  activeProjection,
                                                                                  activeFinalElision,
                                                                                  parameters);

  std::optional<GradientRasterContext> gradientContext;
  if(Internal::RequiresGradientRasterContext(gradientSpanData))
  {
    const float   controlWidth  = isRenderScale ? parameters.renderScaleWidth : parameters.textWidth;
    const float   controlHeight = isRenderScale ? parameters.renderScaleHeight : parameters.textHeight;
    const Vector2 viewSize(controlWidth + parameters.padding.start + parameters.padding.end,
                           controlHeight + parameters.padding.top + parameters.padding.bottom);
    const bool    verticalScroll = parameters.isMarqueeEnabled && parameters.marqueeOrientation == Text::MarqueeOrientation::VERTICAL;
    const float   alignmentY     = verticalScroll ? 0.0f : (controlHeight - renderInfo.size.y) * VERTICAL_ALIGNMENT_TABLE[static_cast<int>(parameters.verticalAlignment)];
    Vector2       offset(std::round(parameters.padding.start),
                   isRenderScale ? std::round((renderInfo.size.y + parameters.padding.top + alignmentY) * 2.0f) * 0.5f - renderInfo.size.y
                                       : std::round(parameters.padding.top + alignmentY));
    if(cutoutEnabled)
    {
      offset = Vector2::ZERO;
    }
    gradientContext.emplace(GradientRasterContext{renderInfo.size,
                                                  CalculateGradientViewBounds(renderInfo.size, viewSize, offset), parameters.decorationUiScale});
  }

  const auto* context = gradientContext ? &*gradientContext : nullptr;

  // Set the direction of text.
  renderInfo.isTextDirectionRTL = mIsTextDirectionRTL;

  if(cutoutEnabled)
  {
    auto       data   = std::make_shared<CutoutRenderData>();
    const auto format = containsColorGlyph || hasMultipleTextColors ? Pixel::RGBA8888 : Pixel::L8;
    // Like ordinary rendering, a nonpositive request limit means no device cap.
    const uint32_t maxTextureSize = parameters.maxTextureSize > 0 ? static_cast<uint32_t>(parameters.maxTextureSize) : 0u;
    if(mTypesetter->RenderCutoutPlanes(layoutSize, *data, format, maxTextureSize))
    {
      renderInfo.cutout          = std::move(data);
      renderInfo.isCutoutEnabled = true;
    }
    else
    {
      DALI_LOG_ERROR("Cutout raster bounds exceed the texture limit or are invalid\n");
      return renderInfo;
    }
  }
  else
  {
    // Create ordinary glyph pixels, including all unsupported cutout combinations.
    renderInfo.textPixelData =
      marqueeGradientCoverage
        ? mTypesetter->RenderTextGradientMask(layoutSize, textDirection, ignoreHorizontalAlignment, textPixelFormat)
        : mTypesetter->Render(layoutSize, textDirection, Text::Typesetter::RENDER_NO_STYLES, ignoreHorizontalAlignment, textPixelFormat, Size::ZERO, context);
  }

  std::unique_ptr<Internal::Reveal::Plan> blurPlan;
  const bool                              prepareBlur = parameters.isTextRevealBlurRequested &&
                           parameters.textRevealBlurRadius > 0.0f && parameters.textRevealBlurDurationRatio > 0.0f &&
                           !embossEnabled;
  renderInfo.isTextRevealEnabled = parameters.isTextRevealEnabled && !cutoutEnabled && !parameters.isMarqueeEnabled;
  if(renderInfo.isTextRevealEnabled && renderInfo.textPixelData)
  {
    const bool hasReplacementProjection = replacementState && replacementState->processingModel &&
                                          replacementState->projection.HasReplacements() &&
                                          parameters.replacementSourceSnapshot.hasValidReplacementSource;
    auto buildSourcePlan = [&](bool includeImageReplacements)
    {
      if(includeImageReplacements && hasReplacementProjection)
      {
        return Internal::Reveal::BuildPlanWithImageReplacements(*renderModel,
                                                                parameters.textRevealUnit,
                                                                parameters.textRevealFadeDurationRatio,
                                                                mModule.GetSegmentation(),
                                                                parameters.replacementSourceSnapshot,
                                                                replacementState->placements);
      }
      switch(parameters.textRevealUnit)
      {
        case Internal::Reveal::Unit::WORD:
          return Internal::Reveal::BuildPlan(*renderModel,
                                             parameters.textRevealUnit,
                                             parameters.textRevealFadeDurationRatio,
                                             mModule.GetSegmentation());
        case Internal::Reveal::Unit::LINE:
          return Internal::Reveal::BuildLinePlan(*renderModel,
                                                 parameters.textRevealFadeDurationRatio);
        case Internal::Reveal::Unit::PIXEL:
          return Internal::Reveal::BuildPixelPlan(*renderModel,
                                                  parameters.textRevealFadeDurationRatio);
        case Internal::Reveal::Unit::CHARACTER:
        case Internal::Reveal::Unit::DISABLED:
        default:
          return Internal::Reveal::BuildCharacterPlan(*renderModel,
                                                      parameters.textRevealFadeDurationRatio);
      }
    };
    auto sourceRevealPlan = buildSourcePlan(hasReplacementProjection);
    auto revealPlan       = mTypesetter->CreateFinalRevealPlan(sourceRevealPlan,
                                                               parameters.textRevealUnit,
                                                               parameters.textRevealSequence,
                                                               parameters.textRevealSequenceStaggerRatio);
    if(hasReplacementProjection &&
       !mTypesetter->ExtractReplacementRevealTimings(revealPlan,
                                                     parameters.replacementSourceSnapshot,
                                                     replacementState->placements,
                                                     renderInfo.replacementRevealTimings))
    {
      // Keep text metadata and ImageSpan publication atomic. If the final
      // replacement mapping is incomplete, rebuild the established compact
      // text-only schedule rather than rasterizing an unbound timing gap.
      renderInfo.replacementRevealTimings.Clear();
      sourceRevealPlan = buildSourcePlan(false);
      revealPlan       = mTypesetter->CreateFinalRevealPlan(sourceRevealPlan,
                                                            parameters.textRevealUnit,
                                                            parameters.textRevealSequence,
                                                            parameters.textRevealSequenceStaggerRatio);
    }
    const uint32_t metadataWidth  = renderInfo.textPixelData.GetWidth();
    const uint32_t metadataHeight = renderInfo.textPixelData.GetHeight();
    const uint32_t tileLimit      = parameters.maxTextureSize > 0
                                      ? static_cast<uint32_t>(parameters.maxTextureSize)
                                      : metadataHeight;
    const Vector2  fullMetadataSize(static_cast<float>(metadataWidth), static_cast<float>(metadataHeight));
    const bool     isRendererTiled = parameters.maxTextureSize > 0 &&
                                 renderInfo.size.height > static_cast<float>(parameters.maxTextureSize);
    // With render scale, the worker raster is larger than the renderer's
    // logical projection. Height tiling uploads only the renderer-sized region
    // from that raster, so Reveal metadata must use those exact tile extents.
    const uint32_t metadataTileWidth   = isRendererTiled
                                           ? static_cast<uint32_t>(renderInfo.size.width)
                                           : metadataWidth;
    const uint32_t tiledMetadataHeight = isRendererTiled
                                           ? static_cast<uint32_t>(renderInfo.size.height)
                                           : metadataHeight;
    for(uint32_t offsetY = 0u; offsetY < tiledMetadataHeight; offsetY += tileLimit)
    {
      const uint32_t tileHeight = std::min(tileLimit, tiledMetadataHeight - offsetY);
      renderInfo.revealMetadataTiles.push_back(
        mTypesetter->RenderTextRevealMetadata(
          Vector2(static_cast<float>(metadataTileWidth), static_cast<float>(tileHeight)), textDirection,
          revealPlan, renderInfo.textRevealFadeDuration, offsetY, fullMetadataSize));
    }
    if(prepareBlur && !isRendererTiled)
    {
      blurPlan = std::make_unique<Internal::Reveal::Plan>(std::move(revealPlan));
    }
  }

  if(styleEnabled && !renderInfo.cutout)
  {
    // Create RGBA pixel data for all the text styles (without the text itself).
    renderInfo.stylePixelData =
      mTypesetter->Render(layoutSize, textDirection, Text::Typesetter::RENDER_NO_TEXT, ignoreHorizontalAlignment, Pixel::RGBA8888);
  }
  if(isOverlayStyle && !renderInfo.cutout)
  {
    // Create RGBA pixel data for all the overlay styles
    renderInfo.overlayStylePixelData =
      mTypesetter->Render(layoutSize, textDirection, Text::Typesetter::RENDER_OVERLAY_STYLE, ignoreHorizontalAlignment, Pixel::RGBA8888);
  }
  if(containsColorGlyph && !hasMultipleTextColors && !cutoutEnabled)
  {
    // Create a L8 pixel data as a mask to avoid color glyphs (e.g. emojis) to be affected by text color animation
    renderInfo.maskPixelData =
      mTypesetter->Render(layoutSize, textDirection, Text::Typesetter::RENDER_MASK, ignoreHorizontalAlignment, Pixel::L8);
  }
  const bool textGradientMixedPayloadBaseAllowed =
    parameters.isTextGradientRequested &&
    !styleBlocksTextGradient &&
    !embossEnabled &&
    !cutoutEnabled;
  const bool hasMixedColorTarget = hasMultipleTextColors || containsColorGlyph;
  const bool nonMarqueeTextGradientMixedPayload =
    textGradientMixedPayloadBaseAllowed &&
    !parameters.isMarqueeEnabled &&
    hasMixedColorTarget;
  const bool marqueeTextGradientMixedPayload =
    textGradientMixedPayloadBaseAllowed &&
    parameters.isMarqueeEnabled &&
    hasMixedColorTarget;
  // Mixed preserved/mask payload is driven by the base TextGradient. Overlay-only
  // mixed targets keep the simple overlay path instead of allocating mixed payloads.
  if(nonMarqueeTextGradientMixedPayload || marqueeTextGradientMixedPayload)
  {
    const Vector2 originSize = parameters.isMarqueeEnabled ? Size(parameters.originWidth, parameters.originHeight)
                                                           : Size::ZERO;
    renderInfo.textGradientPreservedPixelData =
      mTypesetter->RenderTextGradientPreserved(layoutSize, textDirection, ignoreHorizontalAlignment, Pixel::RGBA8888, originSize, context);
    renderInfo.textGradientMaskPixelData =
      mTypesetter->RenderTextGradientMask(layoutSize, textDirection, ignoreHorizontalAlignment, Pixel::L8, originSize);
  }

  const bool marqueeStylePayload =
    parameters.isMarqueeEnabled &&
    styleTextureEnabled &&
    !styleBlocksTextGradient &&
    !embossEnabled &&
    !cutoutEnabled &&
    (hasMixedColorTarget ? parameters.isTextGradientRequested
                         : (parameters.isTextGradientRequested || parameters.isTextGradientOverlayRequested));
  if(marqueeStylePayload)
  {
    const Vector2 originSize(parameters.originWidth, parameters.originHeight);
    if(!hasMixedColorTarget)
    {
      renderInfo.marqueeFillPixelData =
        marqueeGradientCoverage
          ? mTypesetter->RenderTextGradientMask(layoutSize, textDirection, ignoreHorizontalAlignment, Pixel::RGBA8888, originSize)
          : mTypesetter->Render(layoutSize, textDirection, Text::Typesetter::RENDER_NO_STYLES,
                                ignoreHorizontalAlignment, Pixel::RGBA8888, originSize);
    }
    renderInfo.marqueeStylePixelData =
      mTypesetter->Render(layoutSize, textDirection, Text::Typesetter::RENDER_NO_TEXT,
                          ignoreHorizontalAlignment, Pixel::RGBA8888, originSize);
  }

  if(parameters.isMarqueeEnabled && isOverlayStyle)
  {
    const Vector2 originSize(parameters.originWidth, parameters.originHeight);
    renderInfo.marqueeOverlayStylePixelData =
      mTypesetter->Render(layoutSize, textDirection, Text::Typesetter::RENDER_OVERLAY_STYLE,
                          ignoreHorizontalAlignment, Pixel::RGBA8888, originSize);
  }

  if(parameters.isMarqueeEnabled)
  {
    // This will be uploaded in async text interface's setup marquee.
    // Resolve immediately after the primary text render. Later supplemental
    // render passes must not replace the texture geometry used by the delta.
    renderInfo.marqueePixelData =
      marqueeGradientCoverage
        ? mTypesetter->RenderTextGradientMask(layoutSize, textDirection, ignoreHorizontalAlignment, Pixel::RGBA8888,
                                              Size(parameters.originWidth, parameters.originHeight))
        : mTypesetter->Render(layoutSize, textDirection, Text::Typesetter::RENDER_TEXT_AND_STYLES,
                              ignoreHorizontalAlignment, Pixel::RGBA8888,
                              Size(parameters.originWidth, parameters.originHeight), context);
    if(parameters.marqueeOrientation == Text::MarqueeOrientation::HORIZONTAL)
    {
      renderInfo.marqueeStartAnchor = parameters.marqueeStartAnchor;
      renderInfo.marqueeTextureAnchor =
        mTypesetter->ResolveMarqueeTextureAnchor(parameters.marqueeStartAnchor);
      if(renderInfo.marqueeTextureAnchor.valid)
      {
        const float geometryScale = std::max(parameters.renderScale, 1.0f);
        renderInfo.marqueeTextureAnchor.textureX /= geometryScale;
      }
    }
  }

  renderInfo.hasMultipleTextColors   = hasMultipleTextColors;
  renderInfo.containsColorGlyph      = containsColorGlyph;
  renderInfo.styleEnabled            = styleEnabled;
  renderInfo.styleTextureEnabled     = styleTextureEnabled;
  renderInfo.styleBlocksTextGradient = styleBlocksTextGradient;
  renderInfo.isOverlayStyle          = isOverlayStyle;
  renderInfo.lineCount               = renderModel->GetNumberOfLines();
  renderInfo.isEmbossEnabled         = embossEnabled;

  if(cutoutEnabled)
  {
    renderInfo.renderedSize = renderInfo.size;
  }
  else
  {
    float renderedWidth     = isRenderScale ? parameters.renderScaleWidth : parameters.textWidth;
    float renderedHeight    = isRenderScale ? parameters.renderScaleHeight : parameters.textHeight;
    renderInfo.renderedSize = Size(renderedWidth, renderedHeight);
  }

  if(blurPlan)
  {
    // Use only this request's Typesetter and worker FontClient. Ordinary planes
    // and timing stay intact until the event thread accepts the whole blur result.
    Ui::Internal::RevealBlurPreparationOptions options;
    options.rasterSize = Vector2(static_cast<float>(renderInfo.textPixelData.GetWidth()),
                                 static_cast<float>(renderInfo.textPixelData.GetHeight()));
    // Raster dimensions include renderScale; the capture target uses the same
    // displayed coordinates as TextVisual, including already-scaled UI padding.
    options.controlSize      = Vector2((isRenderScale ? parameters.renderScaleWidth : parameters.textWidth) + parameters.padding.start + parameters.padding.end,
                                       (isRenderScale ? parameters.renderScaleHeight : parameters.textHeight) + parameters.padding.top + parameters.padding.bottom);
    options.radius           = Ui::Internal::ResolveRevealBlurRadius(parameters.textRevealBlurRadius);
    options.maxTextureSize   = parameters.maxTextureSize > 0 ? static_cast<uint32_t>(parameters.maxTextureSize) : 0u;
    options.durationRatio    = parameters.textRevealBlurDurationRatio;
    options.stagger          = parameters.textRevealSequenceStaggerRatio;
    options.foregroundFormat = textPixelFormat;
    options.textDirection    = textDirection;
    options.perLine          = parameters.textRevealSequence == Internal::Reveal::Sequence::PER_LINE;
    options.gradientMixed    = nonMarqueeTextGradientMixedPayload;
    options.colorMask        = !parameters.isTextGradientRequested && containsColorGlyph && !hasMultipleTextColors;
    options.decorations      = styleEnabled || isOverlayStyle;
    renderInfo.revealBlur    = Ui::Internal::PrepareRevealBlur(*mTypesetter, std::move(*blurPlan),
                                                               renderInfo.replacementRevealTimings, options,
                                                            mReplacementData ? &mReplacementData->renderState.placements : nullptr, context);
  }

  CopyReplacementResult(renderInfo, parameters.renderScale);

  return renderInfo;
}

AsyncTextRenderInfo AsyncTextLoader::RenderText(AsyncTextParameters& parameters, bool useCachedNaturalSize,
                                                const Size& naturalSize)
{
  if(parameters.text.empty() && parameters.isCutoutEnabled)
  {
    AsyncTextRenderInfo info;
    auto                data     = std::make_shared<CutoutRenderData>();
    auto                coverage = PixelBuffer::New(1u, 1u, Pixel::L8);
    auto                style    = PixelBuffer::New(1u, 1u, Pixel::RGBA8888);
    memset(coverage.GetBuffer(), 0, 1u);
    memset(style.GetBuffer(), 0, 4u);
    data->coverage     = PixelBuffer::Convert(coverage);
    data->style        = PixelBuffer::Convert(style);
    data->rect         = Vector4(0.f, 0.f, 1.f, 1.f);
    const float width  = parameters.renderScale > 1.f ? parameters.renderScaleWidth : parameters.textWidth;
    const float height = parameters.renderScale > 1.f ? parameters.renderScaleHeight : parameters.textHeight;
    // Match the existing empty-request completion dimensions. Background drawing
    // uses the owner's quad; no unconstrained dimension becomes a raster extent.
    Size completedSize;
    switch(parameters.requestType)
    {
      case Ui::Integration::Text::Async::RENDER_FIXED_SIZE:
        completedSize = Size(width, height);
        break;
      case Ui::Integration::Text::Async::RENDER_FIXED_WIDTH:
        completedSize = Size(width, 0.f);
        break;
      case Ui::Integration::Text::Async::RENDER_FIXED_HEIGHT:
        completedSize = Size(0.f, height);
        break;
      default:
        completedSize = Size::ZERO;
        break;
    }
    completedSize += Size(parameters.padding.start + parameters.padding.end,
                          parameters.padding.top + parameters.padding.bottom);
    info.size = info.controlSize = info.renderedSize = completedSize;
    data->controlSize                                = completedSize;
    info.cutout                                      = std::move(data);
    info.isCutoutEnabled                             = true;
    return info;
  }
  Size textNaturalSize   = naturalSize;
  bool cachedNaturalSize = useCachedNaturalSize;

  if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_HEIGHT || parameters.requestType == Ui::Integration::Text::Async::RENDER_CONSTRAINT)
  {
    if(!cachedNaturalSize)
    {
      textNaturalSize   = ComputeNaturalSize(parameters);
      cachedNaturalSize = true;
    }
    // textWidth is widthConstraint
    if(parameters.textWidth > textNaturalSize.width)
    {
      parameters.textWidth = textNaturalSize.width;
    }
  }

  if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_WIDTH || parameters.requestType == Ui::Integration::Text::Async::RENDER_CONSTRAINT)
  {
    // In case of CONSTRAINT, the natural size has already been calculated.
    // So we can skip Initialize and Update at this stage.
    // Only the layout is newly calculated to obtain the height.
    bool  layoutOnly = cachedNaturalSize;
    float height     = ComputeHeightForWidth(parameters, parameters.textWidth, layoutOnly);

    // textHeight is heightConstraint.
    if(parameters.textHeight < height)
    {
      bool layoutUpdated = false;
      // Re-layout is required to apply new height.
      Layout(parameters, layoutUpdated);
    }
    else
    {
      parameters.textHeight = height;
    }

    mTextModel->mVisualModel->mControlSize = Size(parameters.textWidth, parameters.textHeight);
  }
  else
  {
    if(!cachedNaturalSize)
    {
      Initialize();
      Update(parameters);
    }
    bool layoutUpdated = false;
    Layout(parameters, layoutUpdated);
  }

  return Render(parameters);
}

float AsyncTextLoader::ComputeHeightForWidth(AsyncTextParameters& parameters, float width, bool layoutOnly)
{
  return ComputeLayoutSize(parameters, width, MAX_FLOAT, layoutOnly).height;
}

Size AsyncTextLoader::ComputeLayoutSize(AsyncTextParameters& parameters, float width, float height, bool layoutOnly)
{
  float actualWidth  = parameters.textWidth;
  float actualHeight = parameters.textHeight;

  parameters.textWidth  = width;
  parameters.textHeight = height;

  if(!layoutOnly)
  {
    Initialize();
    Update(parameters);
  }

  bool layoutUpdated = false;
  Size layoutSize    = Layout(parameters, layoutUpdated);

  // Restore actual size.
  parameters.textWidth                   = actualWidth;
  parameters.textHeight                  = actualHeight;
  mTextModel->mVisualModel->mControlSize = Size(parameters.textWidth, parameters.textHeight);

  return layoutSize;
}

Size AsyncTextLoader::SetupRenderScale(AsyncTextParameters& parameters, bool& cachedNaturalSize)
{
  // ConvertToEven and marquee gap use signed integers. Check in double before
  // any scaled font/layout calculation or float-to-integer conversion.
  const double largestInput = std::max({static_cast<double>(parameters.textWidth),
                                        static_cast<double>(parameters.textHeight),
                                        static_cast<double>(parameters.minLineSize),
                                        std::abs(static_cast<double>(parameters.marqueeGap))});
  if(!std::isfinite(parameters.renderScale) ||
     largestInput * parameters.renderScale >= std::numeric_limits<int>::max() - 1.0)
  {
    parameters.renderScale = 1.0f;
    cachedNaturalSize      = false;
    return Size::ZERO;
  }

  if(parameters.isTextFitEnabled || parameters.isTextFitCandidatesEnabled)
  {
    // If text fit, only update the scaled size.
    parameters.renderScaleWidth  = parameters.textWidth;
    parameters.renderScaleHeight = parameters.textHeight;
    parameters.textWidth         = ConvertToEven(ceil(parameters.textWidth * parameters.renderScale));
    parameters.textHeight        = ConvertToEven(ceil(parameters.textHeight * parameters.renderScale));
    parameters.minLineSize *= parameters.isTextFitCandidatesEnabled ? 1.f : parameters.renderScale;
    parameters.marqueeGap = static_cast<int>(parameters.marqueeGap * parameters.renderScale);
    cachedNaturalSize     = false;
    return Size::ZERO;
  }

  float renderScale = parameters.renderScale;
  // Set render scale to 1.0 to compute the original scale natural size.
  parameters.renderScale   = 1.0f;
  Size originalNaturalSize = ComputeNaturalSize(parameters);

  // Restore render scale.
  parameters.renderScale = renderScale;

  // Check if the original text is ellipsized or not.
  bool widthEllipsized  = parameters.textWidth < originalNaturalSize.width ? true : false;
  bool heightEllipsized = parameters.textHeight < originalNaturalSize.height ? true : false;

  Size naturalSize = Size::ZERO;
  if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_HEIGHT || parameters.requestType == Ui::Integration::Text::Async::RENDER_CONSTRAINT)
  {
    naturalSize       = ComputeNaturalSize(parameters);
    cachedNaturalSize = true;
    if(parameters.textWidth > naturalSize.width)
    {
      parameters.textWidth = naturalSize.width;
    }
  }

  if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_WIDTH || parameters.requestType == Ui::Integration::Text::Async::RENDER_CONSTRAINT)
  {
    bool  layoutOnly = cachedNaturalSize;
    float height     = ComputeHeightForWidth(parameters, parameters.textWidth, layoutOnly);
    if(parameters.textHeight > height)
    {
      parameters.textHeight = height;
    }
  }

  if(!cachedNaturalSize)
  {
    naturalSize       = ComputeNaturalSize(parameters);
    cachedNaturalSize = true;
  }

  // Update the scaled size.
  parameters.renderScaleWidth  = parameters.textWidth;
  parameters.renderScaleHeight = parameters.textHeight;
  parameters.textWidth         = ConvertToEven(ceil(parameters.textWidth * parameters.renderScale));
  parameters.textHeight        = ConvertToEven(ceil(parameters.textHeight * parameters.renderScale));
  parameters.minLineSize       = parameters.minLineSize * parameters.renderScale;
  parameters.marqueeGap        = static_cast<int>(parameters.marqueeGap * parameters.renderScale);

  // The texture in RenderScale needs to be resized because it exceeds the control size.
  if(!widthEllipsized && naturalSize.width > parameters.textWidth)
  {
    float renderScaleGap = ceil(naturalSize.width - parameters.textWidth);
    if(renderScaleGap > 0.0f)
    {
      Vector<GlyphInfo>& glyphs         = mTextModel->mVisualModel->mGlyphs;
      const Length       numberOfGlyphs = static_cast<Length>(glyphs.Count());
      if(numberOfGlyphs > 1u)
      {
        naturalSize.width -= (renderScaleGap - 1.0f);
        parameters.textWidth = naturalSize.width;

        uint32_t numberOfAdvance = 0u;
        float    sumOfGap        = 0.0f;
        float    gap             = renderScaleGap / static_cast<float>(numberOfGlyphs - 1u);

        // Reduce the advance of all glyphs slightly to fit the width to the control size.
        // Reducing the advance of the last glyph is pointless.
        for(Length index = 0u; index < numberOfGlyphs - 1u; index++)
        {
          if(glyphs[index].advance > 0.0f)
          {
            glyphs[index].advance -= gap;
            numberOfAdvance++;
            sumOfGap += gap;
          }
        }

        // Remove all remaining gaps.
        if(numberOfAdvance > 0u && fabsf(renderScaleGap - sumOfGap) > Math::MACHINE_EPSILON_1000)
        {
          float remainedGap = (renderScaleGap - sumOfGap) / static_cast<float>(numberOfAdvance);
          for(Length index = 0u; index < numberOfGlyphs - 1u; index++)
          {
            if(glyphs[index].advance > 0.0f)
            {
              glyphs[index].advance -= remainedGap;
            }
          }
        }
      }
    }
  }

  // Adjust the size to ensure same ellipsis behavior as the original text.
  parameters.textWidth  = widthEllipsized ? std::min(parameters.textWidth, naturalSize.width - 1)
                                          : std::max(parameters.textWidth, naturalSize.width);
  parameters.textHeight = heightEllipsized ? std::min(parameters.textHeight, naturalSize.height - 1)
                                           : std::max(parameters.textHeight, naturalSize.height);

  // Update the control size because textWidth and textHeight have been adjusted. (Skip Initialize and Update)
  mTextModel->mVisualModel->mControlSize = Size(parameters.textWidth, parameters.textHeight);

  return naturalSize;
}

Size AsyncTextLoader::ComputeNaturalSize(AsyncTextParameters& parameters)
{
  float actualWidth  = parameters.textWidth;
  float actualHeight = parameters.textHeight;

  // To measure natural size, set the size of the control to the maximum.
  parameters.textWidth  = MAX_FLOAT;
  parameters.textHeight = MAX_FLOAT;

  Initialize();
  Update(parameters);
  bool layoutUpdated = false;

  Size naturalSize = Layout(parameters, layoutUpdated);

  // Restore actual size.
  parameters.textWidth                   = actualWidth;
  parameters.textHeight                  = actualHeight;
  mTextModel->mVisualModel->mControlSize = Size(parameters.textWidth, parameters.textHeight);

  return naturalSize;
}

AsyncTextRenderInfo AsyncTextLoader::GetHeightForWidth(AsyncTextParameters& parameters)
{
  float height = ComputeHeightForWidth(parameters, parameters.textWidth, false);

  AsyncTextRenderInfo renderInfo;
  renderInfo.renderedSize.width  = parameters.textWidth;
  renderInfo.renderedSize.height = height;
  renderInfo.requestType         = Ui::Integration::Text::Async::COMPUTE_HEIGHT_FOR_WIDTH;
  CopyRenderModelSummary(renderInfo);
  CopyReplacementResult(renderInfo, parameters.renderScale);

  return renderInfo;
}

AsyncTextRenderInfo AsyncTextLoader::GetNaturalSize(AsyncTextParameters& parameters)
{
  Size textNaturalSize   = ComputeNaturalSize(parameters);
  textNaturalSize.width  = ConvertToEven(textNaturalSize.width);
  textNaturalSize.height = ConvertToEven(textNaturalSize.height);

  AsyncTextRenderInfo renderInfo;
  renderInfo.renderedSize = textNaturalSize;
  renderInfo.requestType  = Ui::Integration::Text::Async::COMPUTE_NATURAL_SIZE;
  CopyRenderModelSummary(renderInfo);
  CopyReplacementResult(renderInfo, parameters.renderScale);

  return renderInfo;
}

AsyncTextRenderInfo AsyncTextLoader::RenderMarquee(AsyncTextParameters& parameters, bool useCachedNaturalSize,
                                                   const Size& naturalSize)
{
  const auto maximumLines = parameters.maximumNumberOfLines;
  if(parameters.isCutoutEnabled)
  {
    parameters.isCutoutEnabled = false;
    // Rebuild cached decoration scaling and model flags for ordinary scrolling.
    useCachedNaturalSize = false;
  }
  Size selectedNaturalSize = naturalSize;
  if(parameters.marqueeTriggerPolicy == Text::MarqueeTriggerPolicy::MANUAL &&
     (parameters.isTextFitEnabled || parameters.isTextFitCandidatesEnabled))
  {
    // Select against the viewport, then reuse the shaped model for the full
    // scrolling source. No intermediate static raster is needed.
    const bool ellipsis         = parameters.ellipsis;
    parameters.isMarqueeEnabled = false;
    bool       fits             = false;
    const bool prepared         = PrepareTextFit(parameters, useCachedNaturalSize, naturalSize, fits);
    parameters.isMarqueeEnabled = true;
    parameters.ellipsis         = ellipsis;
    if(!prepared)
    {
      return {};
    }
    parameters.maximumNumberOfLines = 0u;
    useCachedNaturalSize            = true;
    if(parameters.marqueeOrientation == Text::MarqueeOrientation::HORIZONTAL)
    {
      selectedNaturalSize = ComputeLayoutSize(parameters, MAX_FLOAT, MAX_FLOAT, true);
    }
  }
  Size      controlSize(parameters.textWidth, parameters.textHeight);
  Size      verifiedSize;
  float     wrapGap               = 0.0f;
  bool      isHorizontal          = parameters.marqueeOrientation == Text::MarqueeOrientation::HORIZONTAL;
  const int maxTextureSize        = parameters.maxTextureSize;
  bool      isTextContentOverflow = false;

  if(isHorizontal)
  {
    // As relayout of text may not be done at this point natural size is used to get size. Single line scrolling only.
    Size textNaturalSize   = useCachedNaturalSize ? selectedNaturalSize : ComputeNaturalSize(parameters);
    textNaturalSize.width  = ConvertToEven(textNaturalSize.width);
    textNaturalSize.height = ConvertToEven(textNaturalSize.height);

    isTextContentOverflow = textNaturalSize.width > controlSize.width;

    if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_WIDTH || parameters.requestType == Ui::Integration::Text::Async::RENDER_CONSTRAINT)
    {
      // The real height calculated during layout should be set.
      parameters.textHeight                  = textNaturalSize.height;
      controlSize.height                     = parameters.textHeight;
      mTextModel->mVisualModel->mControlSize = Size(parameters.textWidth, parameters.textHeight);
    }

    // Calculate the actual gap before scrolling wraps.
    int textPadding     = static_cast<int>(std::max(controlSize.x - textNaturalSize.x, 0.0f));
    wrapGap             = static_cast<float>(std::max(parameters.marqueeGap, textPadding));
    Vector2 textureSize = textNaturalSize + Vector2(wrapGap, 0.0f); // Add the gap as a part of the texture.

    // Calculate a size of texture for text scrolling
    verifiedSize = textureSize;

    // If the texture size width exceed maxTextureSize, modify the visual model size and enabled the ellipsis.
    if(verifiedSize.width > maxTextureSize)
    {
      verifiedSize.width = static_cast<float>(maxTextureSize);
      if(textNaturalSize.width > maxTextureSize)
      {
        float actualWidth  = parameters.textWidth;
        float actualHeight = parameters.textHeight;

        parameters.textWidth                   = verifiedSize.width - static_cast<float>(parameters.marqueeGap);
        parameters.textHeight                  = textNaturalSize.height;
        parameters.isMarqueeMaxTextureExceeded = true;

        bool layoutUpdated = false;

        // Re-layout is required to apply ellipsis.
        Layout(parameters, layoutUpdated);

        parameters.textWidth  = actualWidth;
        parameters.textHeight = actualHeight;
      }
      wrapGap = std::max(maxTextureSize - textNaturalSize.width, static_cast<float>(parameters.marqueeGap));
    }
  }
  else // MarqueeOrientation::VERTICAL
  {
    const float maxTextureHeight = static_cast<float>(maxTextureSize);
    bool        layoutOnly       = useCachedNaturalSize;
    bool        useCachedHeight  = false;
    float       textHeight       = 0.0f;
    if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_WIDTH || parameters.requestType == Ui::Integration::Text::Async::RENDER_CONSTRAINT)
    {
      // The real height calculated during layout should be set.
      textHeight      = ComputeHeightForWidth(parameters, parameters.textWidth, layoutOnly);
      useCachedHeight = true;
      layoutOnly      = true;

      if(parameters.textHeight > textHeight)
      {
        parameters.textHeight                  = textHeight;
        controlSize.height                     = parameters.textHeight;
        mTextModel->mVisualModel->mControlSize = Size(parameters.textWidth, parameters.textHeight);
      }
    }

    Size originSize                = Size::ZERO;
    bool needLayoutSizeCalculation = parameters.verticalAlignment != Text::Alignment::START ? true : false;
    if(needLayoutSizeCalculation)
    {
      parameters.isMarqueeEnabled = false;
      originSize                  = ComputeLayoutSize(parameters, parameters.textWidth, parameters.textHeight, layoutOnly);
      parameters.isMarqueeEnabled = true;
      parameters.originWidth      = originSize.width;
      parameters.originHeight     = originSize.height;
      layoutOnly                  = true;
    }

    textHeight = useCachedHeight ? textHeight : ComputeHeightForWidth(parameters, parameters.textWidth, layoutOnly);

    // Calculate the actual gap before scrolling wraps.
    int textPadding = static_cast<int>(std::max(controlSize.y - textHeight, 0.0f));
    wrapGap         = static_cast<float>(std::max(parameters.marqueeGap, textPadding));
    Vector2 textureSize(controlSize.width, textHeight + wrapGap); // Add the gap as a part of the texture

    // Calculate a size of texture for text scrolling
    verifiedSize = textureSize;

    // If the texture size height exceed maxTextureSize, modify the visual model size and enabled the ellipsis.
    if(verifiedSize.height > maxTextureHeight)
    {
      verifiedSize.height = maxTextureHeight;
      if(textHeight > maxTextureHeight)
      {
        float actualWidth  = parameters.textWidth;
        float actualHeight = parameters.textHeight;

        parameters.textWidth        = verifiedSize.width;
        parameters.textHeight       = verifiedSize.height;
        parameters.isMarqueeEnabled = false;

        bool layoutUpdated = false;

        // Re-layout is required to apply ellipsis.
        Layout(parameters, layoutUpdated);

        parameters.textWidth        = actualWidth;
        parameters.textHeight       = actualHeight;
        parameters.isMarqueeEnabled = true;
      }
      wrapGap = std::max(maxTextureHeight - textHeight, 0.0f);
    }
  }

  uint32_t actualWidth  = static_cast<uint32_t>(parameters.textWidth);
  uint32_t actualHeight = static_cast<uint32_t>(parameters.textHeight);
  parameters.textWidth  = verifiedSize.width;
  parameters.textHeight = verifiedSize.height;

  AsyncTextRenderInfo renderInfo = Render(parameters);

  parameters.textWidth  = static_cast<float>(actualWidth);
  parameters.textHeight = static_cast<float>(actualHeight);

  // Store the control size and calculated wrap gap in render info.
  bool  isRenderScale                 = parameters.renderScale > 1.0f ? true : false;
  float renderedWidth                 = isRenderScale ? parameters.renderScaleWidth : controlSize.width;
  float renderedHeight                = isRenderScale ? parameters.renderScaleHeight : controlSize.height;
  renderInfo.controlSize              = Size(renderedWidth, renderedHeight);
  renderInfo.renderedSize             = Size(renderedWidth, renderedHeight);
  renderInfo.marqueeWrapGap           = wrapGap;
  renderInfo.isMarqueeContentOverflow = isTextContentOverflow;
  parameters.maximumNumberOfLines     = maximumLines;
  return renderInfo;
}

bool AsyncTextLoader::CheckForTextFit(AsyncTextParameters& parameters, float pointSize, const Size& allowedSize)
{
  parameters.fontSize = pointSize;

  Initialize();
  Update(parameters);
  bool layoutUpdated                = false;
  bool maximumNumberOfLinesExceeded = false;
  Size layoutSize                   = Layout(parameters, layoutUpdated, maximumNumberOfLinesExceeded);

  if(!layoutUpdated || maximumNumberOfLinesExceeded ||
     layoutSize.width > allowedSize.width || layoutSize.height > allowedSize.height)
  {
    return false;
  }
  return true;
}

AsyncTextRenderInfo AsyncTextLoader::RenderTextFit(AsyncTextParameters& parameters, bool useCachedNaturalSize,
                                                   const Size& naturalSize)
{
  const bool automatic = parameters.marqueeTriggerPolicy == Text::MarqueeTriggerPolicy::ON_OVERFLOW &&
                         !parameters.suppressAutoMarquee &&
                         ((!parameters.isMultiLine && parameters.marqueeOrientation == Text::MarqueeOrientation::HORIZONTAL) ||
                          (parameters.isMultiLine && parameters.marqueeOrientation == Text::MarqueeOrientation::VERTICAL));
  const bool ellipsis = parameters.ellipsis;
  if(automatic)
  {
    // Keep the selected fallback unelided until overflow has been evaluated.
    parameters.ellipsis = false;
  }
  bool fits = false;
  if(!PrepareTextFit(parameters, useCachedNaturalSize, naturalSize, fits))
  {
    parameters.ellipsis = ellipsis;
    return {};
  }
  if(!automatic || fits)
  {
    // A successful Fit trial already contains the full, aligned static model.
    // Reuse it without another measurement, shaping pass or raster.
    parameters.ellipsis = ellipsis;
    return Render(parameters);
  }

  // Fit can fail on the other axis or on MaximumLines. Measure the entire
  // selected source on the scrolling axis, without a line cap or ellipsis.
  const auto maximumLines         = parameters.maximumNumberOfLines;
  parameters.maximumNumberOfLines = 0u;
  const bool horizontal           = parameters.marqueeOrientation == Text::MarqueeOrientation::HORIZONTAL;
  const Size selectedSize         = ComputeLayoutSize(parameters, horizontal ? MAX_FLOAT : parameters.textWidth, MAX_FLOAT, true);
  parameters.isMarqueeEnabled     = horizontal ? parameters.textWidth < selectedSize.width : parameters.textHeight < selectedSize.height;
  parameters.ellipsis             = ellipsis;
  if(parameters.isMarqueeEnabled)
  {
    // The cached model and size both belong to the selected font. The task's
    // pre-Fit natural-size cache is no longer valid.
    auto renderInfo = RenderMarquee(parameters, true, selectedSize);
    // Publication validates the authored line limit as part of the snapshot.
    parameters.maximumNumberOfLines = maximumLines;
    return renderInfo;
  }
  parameters.maximumNumberOfLines = maximumLines;
  return RenderText(parameters, true, selectedSize);
}

bool AsyncTextLoader::PrepareTextFit(AsyncTextParameters& parameters, bool useCachedNaturalSize,
                                     const Size& naturalSize, bool& fits)
{
  Size textNaturalSize   = naturalSize;
  bool cachedNaturalSize = useCachedNaturalSize;

  if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_HEIGHT || parameters.requestType == Ui::Integration::Text::Async::RENDER_CONSTRAINT)
  {
    if(!cachedNaturalSize)
    {
      textNaturalSize   = ComputeNaturalSize(parameters);
      cachedNaturalSize = true;
    }
    // textWidth is widthConstraint
    if(parameters.textWidth > textNaturalSize.width)
    {
      parameters.textWidth = textNaturalSize.width;
    }
  }

  if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_WIDTH || parameters.requestType == Ui::Integration::Text::Async::RENDER_CONSTRAINT)
  {
    // In case of CONSTRAINT, the natural size has already been calculated.
    // So we can skip Initialize and Update at this stage.
    // Only the layout is newly calculated to obtain the height.
    bool  layoutOnly = cachedNaturalSize;
    float height     = ComputeHeightForWidth(parameters, parameters.textWidth, layoutOnly);

    // textHeight is heightConstraint
    if(parameters.textHeight > height)
    {
      parameters.textHeight = height;
    }
    DALI_LOG_DEBUG_INFO("TextFit requires a fixed size. Render with natural size : %f, %f\n", parameters.textWidth,
                        parameters.textHeight);
  }

  if(parameters.isTextFitCandidatesEnabled)
  {
    Dali::Vector<Ui::Text::Fit::Candidate> fitCandidates  = parameters.textFitCandidates;
    int                                    candidateCount = static_cast<int>(fitCandidates.Count());

    if(candidateCount == 0)
    {
      DALI_LOG_ERROR("fitCandidates is empty, render with default value, point size:%f, line height:%f\n",
                     parameters.fontSize, parameters.minLineSize);
      fitCandidates.PushBack(Ui::Text::Fit::Candidate(ConvertPointToPixel(parameters.fontSize, mModule.GetFontClient()), parameters.minLineSize));
      candidateCount = 1;
    }

    mFitActualEllipsis  = parameters.ellipsis;
    parameters.ellipsis = false;

    Size allowedSize(parameters.textWidth, parameters.textHeight);

    // Sort in ascending order by font size.
    std::sort(fitCandidates.Begin(), fitCandidates.End(), compareByPointSize);

    // Decide whether to use binary search.
    // If lineHeight is not sorted in ascending order,
    // binary search cannot guarantee that it will always find the best value.
    bool  binarySearch   = true;
    float prevLineHeight = 0.0f;
    for(auto it = fitCandidates.Begin(); it != fitCandidates.End(); ++it)
    {
      const float candidateLineHeight = it->GetLineHeight();
      if(prevLineHeight > candidateLineHeight)
      {
        binarySearch = false;
        break;
      }
      prevLineHeight = candidateLineHeight;
    }

    // Set the first candidate (minimum font size) as the default best value.
    // If the search does not find an optimal value, the minimum point size will be used to text fit.
    const Ui::Text::Fit::Candidate& firstCandidate    = fitCandidates[0];
    bool                            bestSizeIsCurrent = false;
    float                           bestPointSize     = ConvertPixelToPoint(firstCandidate.GetFontSize(), mModule.GetFontClient()) * parameters.effectiveTextScale;
    float                           bestLineHeight    = firstCandidate.GetLineHeight();

    if(binarySearch)
    {
      int left  = 0;
      int right = candidateCount - 1;

      while(left <= right)
      {
        const int                       mid            = left + (right - left) / 2;
        const Ui::Text::Fit::Candidate& candidate      = fitCandidates[mid];
        const float                     testPointSize  = ConvertPixelToPoint(candidate.GetFontSize(), mModule.GetFontClient()) * parameters.effectiveTextScale;
        const float                     testLineHeight = candidate.GetLineHeight();
        parameters.minLineSize                         = testLineHeight;

        if(CheckForTextFit(parameters, testPointSize, allowedSize))
        {
          bestSizeIsCurrent = true;
          bestPointSize     = testPointSize;
          bestLineHeight    = testLineHeight;
          left              = mid + 1;
        }
        else
        {
          bestSizeIsCurrent = false;
          right             = mid - 1;
        }
      }
    }
    else
    {
      // If binary search is not possible, search sequentially from the largest font size.
      for(auto it = fitCandidates.End(); it != fitCandidates.Begin();)
      {
        --it;

        const float testPointSize  = ConvertPixelToPoint(it->GetFontSize(), mModule.GetFontClient()) * parameters.effectiveTextScale;
        const float testLineHeight = it->GetLineHeight();
        parameters.minLineSize     = testLineHeight;

        if(CheckForTextFit(parameters, testPointSize, allowedSize))
        {
          bestSizeIsCurrent = true;
          bestPointSize     = testPointSize;
          bestLineHeight    = testLineHeight;
          break;
        }
        else
        {
          bestSizeIsCurrent = false;
        }
      }
    }

    // Reuse the selected model only when the last trial selected the best size.
    fits = bestSizeIsCurrent;
    if(!bestSizeIsCurrent)
    {
      parameters.ellipsis    = mFitActualEllipsis;
      parameters.minLineSize = bestLineHeight;
      fits                   = CheckForTextFit(parameters, bestPointSize, allowedSize);
    }

    return true;
  }
  else if(parameters.isTextFitEnabled)
  {
    float minPointSize  = parameters.textFitMinSize * parameters.effectiveTextScale;
    float maxPointSize  = parameters.textFitMaxSize * parameters.effectiveTextScale;
    float pointInterval = parameters.textFitStepSize * parameters.effectiveTextScale;

    mFitActualEllipsis  = parameters.ellipsis;
    parameters.ellipsis = false;

    Size allowedSize(parameters.textWidth, parameters.textHeight);

    // check zero value
    if(pointInterval < 1.f)
    {
      pointInterval = 1.0f;
    }

    uint32_t pointSizeRange = static_cast<uint32_t>(ceil((maxPointSize - minPointSize) / pointInterval));

    // Ensure minPointSize + pointSizeRange * pointInterval >= maxPointSize
    while(minPointSize + static_cast<float>(pointSizeRange) * pointInterval < maxPointSize)
    {
      ++pointSizeRange;
    }

    uint32_t bestSizeIndex = 0;
    uint32_t minIndex      = bestSizeIndex + 1u;
    uint32_t maxIndex      = pointSizeRange + 1u;

    bool bestSizeIsCurrent = false;
    // Find best size as binary search.
    // Range format as [l r). (left closed, right opened)
    // It means, we already checked all i < l are valid, and r <= i are invalid.
    // Below binary search will check m = (l+r)/2 point.
    // Search area separates as [l m) or [m+1 r)
    //
    // Basically, we can assume that 0 (minPointSize) is always valid.
    // Now, we will check [1 pointSizeRange] range where pointSizeRange means the maxPointSize.
    while(minIndex < maxIndex)
    {
      const uint32_t testIndex     = minIndex + ((maxIndex - minIndex) >> 1u);
      const float    testPointSize = std::min(maxPointSize, minPointSize + static_cast<float>(testIndex) * pointInterval);

      if(CheckForTextFit(parameters, testPointSize, allowedSize))
      {
        bestSizeIsCurrent = true;

        bestSizeIndex = testIndex;
        minIndex      = testIndex + 1u;
      }
      else
      {
        bestSizeIsCurrent = false;
        maxIndex          = testIndex;
      }
    }
    const float bestPointSize = std::min(maxPointSize, minPointSize + static_cast<float>(bestSizeIndex) * pointInterval);

    // Reuse the selected model only when the last trial selected the best size.
    fits = bestSizeIsCurrent;
    if(!bestSizeIsCurrent)
    {
      parameters.ellipsis = mFitActualEllipsis;
      fits                = CheckForTextFit(parameters, bestPointSize, allowedSize);
    }

    return true;
  }
  else
  {
    DALI_LOG_ERROR("Cannot prepare text fit without a range or candidates.\n");
    return false;
  }
}

} // namespace Internal

} // namespace Text

} // namespace Ui

} //namespace DALI_NAMESPACE
