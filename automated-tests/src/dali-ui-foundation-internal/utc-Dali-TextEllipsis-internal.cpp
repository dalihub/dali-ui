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

// EXTERNAL INCLUDES
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <utility>

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/text/async-text/async-text-loader.h>
#include <dali-ui-foundation/internal/text/controller/text-controller-impl.h>
#include <dali-ui-foundation/internal/text/controller/text-controller.h>
#include <dali-ui-foundation/internal/text/ellipsis/ellipsis-resolver.h>
#include <dali-ui-foundation/internal/text/glyph-metrics-helper.h>
#include <dali-ui-foundation/internal/text/layouts/layout-parameters.h>
#include <dali-ui-foundation/internal/text/line-helper-functions.h>
#include <dali-ui-foundation/internal/text/marquee/marquee-start-geometry.h>
#include <dali-ui-foundation/internal/text/rendering/styles/character-spacing-helper-functions.h>
#include <dali-ui-foundation/internal/text/rendering/styles/underline-helper-functions.h>
#include <dali-ui-foundation/internal/text/rendering/text-cutout-render-data.h>
#include <dali-ui-foundation/internal/text/rendering/text-typesetter.h>
#include <dali-ui-foundation/internal/text/rendering/view-model.h>
#include <dali-ui-foundation/public-api/text/styled-text/background-color-span.h>
#include <dali-ui-foundation/public-api/text/styled-text/foreground-color-span.h>
#include <dali-ui-foundation/public-api/text/styled-text/image-span.h>
#include <dali-ui-foundation/public-api/text/styled-text/styled-text-builder.h>
#include <dali-ui-foundation/public-api/text/styled-text/underline-span.h>
#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-text-abstraction.h>
#include <dali/integration-api/pixel-data-integ.h>

using namespace Dali;
using namespace Dali::Ui;

namespace
{
#if defined(__cpp_char8_t) && (__cpp_char8_t >= 201811L)
inline const char* u8s(const char8_t* s)
{
  return reinterpret_cast<const char*>(s);
}
#else
inline const char* u8s(const char* s)
{
  return s;
}
#endif

float CalculateMarqueeAnchorControlX(float textureX, float viewportOrigin, float initialDelta)
{
  return textureX - viewportOrigin - initialDelta;
}

struct VisualGeometrySnapshot
{
  Vector<Text::GlyphInfo> glyphs;
  Vector<Vector2>         positions;
  Vector<Text::LineRun>   lines;
  Size                    layoutSize{Size::ZERO};
};

VisualGeometrySnapshot SnapshotVisualGeometry(const Text::VisualModel& visual)
{
  return {visual.mGlyphs, visual.mGlyphPositions, visual.mLines, visual.GetLayoutSize()};
}

bool IsSameVisualGeometry(const VisualGeometrySnapshot& snapshot, const Text::VisualModel& visual)
{
  bool same = true;
  if(snapshot.glyphs.Count() != visual.mGlyphs.Count())
  {
    tet_printf("IsSameVisualGeometry: glyph count: snapshot=%u visual=%u\n",
               static_cast<unsigned int>(snapshot.glyphs.Count()),
               static_cast<unsigned int>(visual.mGlyphs.Count()));
    same = false;
  }
  if(snapshot.positions.Count() != visual.mGlyphPositions.Count())
  {
    tet_printf("IsSameVisualGeometry: position count: snapshot=%u visual=%u\n",
               static_cast<unsigned int>(snapshot.positions.Count()),
               static_cast<unsigned int>(visual.mGlyphPositions.Count()));
    same = false;
  }
  if(snapshot.lines.Count() != visual.mLines.Count())
  {
    tet_printf("IsSameVisualGeometry: line count: snapshot=%u visual=%u\n",
               static_cast<unsigned int>(snapshot.lines.Count()),
               static_cast<unsigned int>(visual.mLines.Count()));
    same = false;
  }
  const Size layoutSize = visual.GetLayoutSize();
  if(snapshot.layoutSize != layoutSize)
  {
    tet_printf("IsSameVisualGeometry: layout size: snapshot=(%.9g, %.9g) visual=(%.9g, %.9g)\n",
               snapshot.layoutSize.width, snapshot.layoutSize.height, layoutSize.width, layoutSize.height);
    same = false;
  }
  for(Text::GlyphIndex index = 0u; index < std::min(snapshot.glyphs.Count(), visual.mGlyphs.Count()); ++index)
  {
    const Text::GlyphInfo& left  = snapshot.glyphs[index];
    const Text::GlyphInfo& right = visual.mGlyphs[index];
    if(left.fontId != right.fontId || left.index != right.index || left.width != right.width ||
       left.height != right.height || left.xBearing != right.xBearing || left.yBearing != right.yBearing ||
       left.advance != right.advance || left.scaleFactor != right.scaleFactor ||
       left.isItalicRequired != right.isItalicRequired || left.isBoldRequired != right.isBoldRequired ||
       left.isShaped != right.isShaped)
    {
      auto PrintGlyph = [index](const char* source, const Text::GlyphInfo& glyph)
      {
        tet_printf("IsSameVisualGeometry: glyph[%u] %s: fontId=%u index=%u width=%.9g height=%.9g xBearing=%.9g yBearing=%.9g advance=%.9g scaleFactor=%.9g italic=%d bold=%d shaped=%d\n",
                   static_cast<unsigned int>(index), source,
                   static_cast<unsigned int>(glyph.fontId), static_cast<unsigned int>(glyph.index),
                   glyph.width, glyph.height, glyph.xBearing, glyph.yBearing, glyph.advance, glyph.scaleFactor,
                   static_cast<int>(glyph.isItalicRequired), static_cast<int>(glyph.isBoldRequired),
                   static_cast<int>(glyph.isShaped));
      };
      PrintGlyph("snapshot", left);
      PrintGlyph("visual", right);
      same = false;
    }
  }
  for(Text::GlyphIndex index = 0u; index < std::min(snapshot.positions.Count(), visual.mGlyphPositions.Count()); ++index)
  {
    const Vector2& left  = snapshot.positions[index];
    const Vector2& right = visual.mGlyphPositions[index];
    if(left != right)
    {
      tet_printf("IsSameVisualGeometry: position[%u]: snapshot=(%.9g, %.9g) visual=(%.9g, %.9g)\n",
                 static_cast<unsigned int>(index), left.x, left.y, right.x, right.y);
      same = false;
    }
  }
  for(Text::LineIndex index = 0u; index < std::min(snapshot.lines.Count(), visual.mLines.Count()); ++index)
  {
    const Text::LineRun& left  = snapshot.lines[index];
    const Text::LineRun& right = visual.mLines[index];
    if(left.glyphRun.glyphIndex != right.glyphRun.glyphIndex ||
       left.glyphRun.numberOfGlyphs != right.glyphRun.numberOfGlyphs ||
       left.characterRun.characterIndex != right.characterRun.characterIndex ||
       left.characterRun.numberOfCharacters != right.characterRun.numberOfCharacters ||
       left.width != right.width || left.ascender != right.ascender || left.descender != right.descender ||
       left.extraLength != right.extraLength || left.alignmentOffset != right.alignmentOffset ||
       left.lineSpacing != right.lineSpacing || left.direction != right.direction || left.ellipsis != right.ellipsis)
    {
      auto PrintLine = [index](const char* source, const Text::LineRun& line)
      {
        tet_printf("IsSameVisualGeometry: line[%u] %s: glyphRun=(%u, %u) characterRun=(%u, %u) width=%.9g ascender=%.9g descender=%.9g extraLength=%.9g alignmentOffset=%.9g lineSpacing=%.9g direction=%d ellipsis=%d\n",
                   static_cast<unsigned int>(index), source,
                   static_cast<unsigned int>(line.glyphRun.glyphIndex), static_cast<unsigned int>(line.glyphRun.numberOfGlyphs),
                   static_cast<unsigned int>(line.characterRun.characterIndex), static_cast<unsigned int>(line.characterRun.numberOfCharacters),
                   line.width, line.ascender, line.descender, line.extraLength, line.alignmentOffset, line.lineSpacing,
                   static_cast<int>(line.direction), static_cast<int>(line.ellipsis));
      };
      PrintLine("snapshot", left);
      PrintLine("visual", right);
      same = false;
    }
  }
  return same;
}

bool IsSameVisualLayoutGeometry(const VisualGeometrySnapshot& snapshot, const Text::VisualModel& visual)
{
  bool same = true;
  if(snapshot.glyphs.Count() != visual.mGlyphs.Count())
  {
    tet_printf("IsSameVisualLayoutGeometry: glyph count: snapshot=%u visual=%u\n",
               static_cast<unsigned int>(snapshot.glyphs.Count()),
               static_cast<unsigned int>(visual.mGlyphs.Count()));
    same = false;
  }
  if(snapshot.positions.Count() != visual.mGlyphPositions.Count())
  {
    tet_printf("IsSameVisualLayoutGeometry: position count: snapshot=%u visual=%u\n",
               static_cast<unsigned int>(snapshot.positions.Count()),
               static_cast<unsigned int>(visual.mGlyphPositions.Count()));
    same = false;
  }
  if(snapshot.lines.Count() != visual.mLines.Count())
  {
    tet_printf("IsSameVisualLayoutGeometry: line count: snapshot=%u visual=%u\n",
               static_cast<unsigned int>(snapshot.lines.Count()),
               static_cast<unsigned int>(visual.mLines.Count()));
    same = false;
  }
  const Size layoutSize = visual.GetLayoutSize();
  if(snapshot.layoutSize != layoutSize)
  {
    tet_printf("IsSameVisualLayoutGeometry: layout size: snapshot=(%.9g, %.9g) visual=(%.9g, %.9g)\n",
               snapshot.layoutSize.width, snapshot.layoutSize.height, layoutSize.width, layoutSize.height);
    same = false;
  }
  for(Text::GlyphIndex index = 0u; index < std::min(snapshot.positions.Count(), visual.mGlyphPositions.Count()); ++index)
  {
    const Vector2& left  = snapshot.positions[index];
    const Vector2& right = visual.mGlyphPositions[index];
    if(left != right)
    {
      tet_printf("IsSameVisualLayoutGeometry: position[%u]: snapshot=(%.9g, %.9g) visual=(%.9g, %.9g)\n",
                 static_cast<unsigned int>(index), left.x, left.y, right.x, right.y);
      same = false;
    }
  }
  for(Text::LineIndex index = 0u; index < std::min(snapshot.lines.Count(), visual.mLines.Count()); ++index)
  {
    const Text::LineRun& left  = snapshot.lines[index];
    const Text::LineRun& right = visual.mLines[index];
    if(left.glyphRun.glyphIndex != right.glyphRun.glyphIndex ||
       left.glyphRun.numberOfGlyphs != right.glyphRun.numberOfGlyphs ||
       left.characterRun.characterIndex != right.characterRun.characterIndex ||
       left.characterRun.numberOfCharacters != right.characterRun.numberOfCharacters ||
       left.width != right.width || left.ascender != right.ascender || left.descender != right.descender ||
       left.extraLength != right.extraLength || left.alignmentOffset != right.alignmentOffset ||
       left.lineSpacing != right.lineSpacing || left.direction != right.direction || left.ellipsis != right.ellipsis)
    {
      auto PrintLine = [index](const char* source, const Text::LineRun& line)
      {
        tet_printf("IsSameVisualLayoutGeometry: line[%u] %s: glyphRun=(%u, %u) characterRun=(%u, %u) width=%.9g ascender=%.9g descender=%.9g extraLength=%.9g alignmentOffset=%.9g lineSpacing=%.9g direction=%d ellipsis=%d\n",
                   static_cast<unsigned int>(index), source,
                   static_cast<unsigned int>(line.glyphRun.glyphIndex), static_cast<unsigned int>(line.glyphRun.numberOfGlyphs),
                   static_cast<unsigned int>(line.characterRun.characterIndex), static_cast<unsigned int>(line.characterRun.numberOfCharacters),
                   line.width, line.ascender, line.descender, line.extraLength, line.alignmentOffset, line.lineSpacing,
                   static_cast<int>(line.direction), static_cast<int>(line.ellipsis));
      };
      PrintLine("snapshot", left);
      PrintLine("visual", right);
      same = false;
    }
  }
  return same;
}

Text::CharacterIndex GetRetainedCharacterEnd(const Text::FinalElisionResult& result)
{
  if(result.ellipsisLineIndex >= result.lines.Count())
  {
    return 0u;
  }
  const Text::LineRun& line = result.lines[result.ellipsisLineIndex];
  return line.characterRun.characterIndex + line.characterRun.numberOfCharacters;
}

uint32_t CountGeneratedGlyphs(const Text::FinalElisionResult& result)
{
  uint32_t count = 0u;
  for(Text::GlyphIndex sourceGlyph : result.finalToSourceGlyphIndices)
  {
    count += sourceGlyph == Text::FinalElisionResult::INVALID_GLYPH_INDEX ? 1u : 0u;
  }
  return count;
}

bool HasGeneratedEllipsis(const Text::FinalElisionResult& result)
{
  return result.HasAuthoritativeLayout() && result.ellipsisFinalGlyphIndex < result.glyphs.Count() &&
         result.ellipsisLineIndex < result.lines.Count() &&
         result.finalToSourceGlyphIndices.Count() == result.glyphs.Count() &&
         result.finalToSourceGlyphIndices[result.ellipsisFinalGlyphIndex] ==
           Text::FinalElisionResult::INVALID_GLYPH_INDEX &&
         CountGeneratedGlyphs(result) == 1u;
}

void CheckGeneratedEllipsis(const Text::FinalElisionResult& result, float controlWidth)
{
  DALI_TEST_CHECK(HasGeneratedEllipsis(result));
  DALI_TEST_CHECK(result.applied);
  DALI_TEST_EQUALS(result.ellipsisUnitCount, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(result.ellipsisOmissionReason,
                   Text::FinalElisionResult::EllipsisOmissionReason::NONE,
                   TEST_LOCATION);
  DALI_TEST_CHECK(result.lines[result.ellipsisLineIndex].width <= controlWidth + 0.01f);
  DALI_TEST_EQUALS(result.glyphs.Count(), result.lineLocalGlyphPositions.Count(), TEST_LOCATION);
  DALI_TEST_EQUALS(result.glyphs.Count(), result.viewGlyphPositions.Count(), TEST_LOCATION);
}

void CheckViewGlyphAccess(const Text::ControllerPtr&      controller,
                          const Text::FinalElisionResult& result)
{
  const Text::Length glyphCount = controller->GetView().GetNumberOfGlyphs();
  DALI_TEST_EQUALS(glyphCount, result.glyphs.Count(), TEST_LOCATION);
  DALI_TEST_CHECK(glyphCount > 0u);

  Vector<Text::GlyphInfo> glyphs;
  Vector<Vector2>         positions;
  glyphs.Resize(glyphCount);
  positions.Resize(glyphCount);
  float minimumLineOffset = 0.0f;
  DALI_TEST_EQUALS(controller->GetView().GetGlyphs(glyphs.Begin(),
                                                   positions.Begin(),
                                                   minimumLineOffset,
                                                   0u,
                                                   glyphCount),
                   glyphCount,
                   TEST_LOCATION);
}

void CheckEndReplaceContract(const Text::ControllerPtr&      controller,
                             const Text::FinalElisionResult& result,
                             float                           controlWidth)
{
  CheckGeneratedEllipsis(result, controlWidth);
  const Text::Controller::Impl& impl        = Text::Controller::Impl::GetImplementation(*controller.Get());
  const Text::VisualModel&      source      = *impl.mModel->mVisualModel;
  const Text::LogicalModel&     logical     = *impl.mModel->mLogicalModel;
  const Text::LineRun&          line        = result.lines[result.ellipsisLineIndex];
  const Text::CharacterIndex    retainedEnd = GetRetainedCharacterEnd(result);
  DALI_TEST_CHECK(retainedEnd < logical.mText.Count());
  DALI_TEST_CHECK(retainedEnd < source.mCharactersToGlyph.Count());

  const Text::GlyphIndex firstRemovedGlyph = source.mCharactersToGlyph[retainedEnd];
  DALI_TEST_CHECK(firstRemovedGlyph < source.mGlyphs.Count());
  DALI_TEST_CHECK(firstRemovedGlyph < result.sourceToFinalGlyphIndices.Count());
  DALI_TEST_EQUALS(result.sourceToFinalGlyphIndices[firstRemovedGlyph],
                   Text::FinalElisionResult::INVALID_GLYPH_INDEX,
                   TEST_LOCATION);

  const float removedPen = source.mGlyphPositions[firstRemovedGlyph].x -
                           source.mGlyphs[firstRemovedGlyph].xBearing;
  const Text::GlyphIndex ellipsisIndex      = result.ellipsisFinalGlyphIndex;
  const Text::GlyphInfo& ellipsis           = result.glyphs[ellipsisIndex];
  const float            ellipsisPen        = result.lineLocalGlyphPositions[ellipsisIndex].x - ellipsis.xBearing;
  const Text::GlyphIndex ellipsisStyleGlyph = result.finalToStyleGlyphIndices[ellipsisIndex];
  DALI_TEST_CHECK(ellipsisStyleGlyph < source.mGlyphs.Count());
  const float ellipsisSpacing = Text::GetGlyphCharacterSpacing(ellipsisStyleGlyph,
                                                               source.GetCharacterSpacingGlyphRuns(),
                                                               source.GetCharacterSpacing());
  const float ellipsisAdvance = Text::GetCalculatedAdvance(0x2026u, ellipsisSpacing, ellipsis.advance);

  bool                   hasLeftRetained   = false;
  bool                   hasRightRetained  = false;
  float                  retainedLeftEdge  = -std::numeric_limits<float>::max();
  float                  retainedRightEdge = std::numeric_limits<float>::max();
  const Text::GlyphIndex lineEnd           = line.glyphRun.glyphIndex + line.glyphRun.numberOfGlyphs;
  for(Text::GlyphIndex finalGlyph = line.glyphRun.glyphIndex; finalGlyph < lineEnd; ++finalGlyph)
  {
    const Text::GlyphInfo& glyph    = result.glyphs[finalGlyph];
    const Vector2&         position = result.lineLocalGlyphPositions[finalGlyph];
    DALI_TEST_CHECK(position.x >= -0.01f);
    DALI_TEST_CHECK(position.x + std::max(0.0f, glyph.width) <= line.width + 0.01f);
    if(finalGlyph == ellipsisIndex)
    {
      continue;
    }

    const Text::GlyphIndex sourceGlyph = result.finalToSourceGlyphIndices[finalGlyph];
    DALI_TEST_CHECK(sourceGlyph < source.mGlyphs.Count());
    DALI_TEST_CHECK(source.mGlyphsToCharacters[sourceGlyph] < retainedEnd);
    const float                sourcePen       = source.mGlyphPositions[sourceGlyph].x - source.mGlyphs[sourceGlyph].xBearing;
    const float                finalPen        = position.x - glyph.xBearing;
    const Text::CharacterIndex sourceCharacter = source.mGlyphsToCharacters[sourceGlyph];
    const float                sourceSpacing   = Text::GetGlyphCharacterSpacing(sourceGlyph,
                                                                                source.GetCharacterSpacingGlyphRuns(),
                                                                                source.GetCharacterSpacing());
    const float                sourceAdvance   = Text::GetCalculatedAdvance(logical.mText[sourceCharacter],
                                                                            sourceSpacing,
                                                                            glyph.advance);
    if(sourcePen < removedPen - 0.01f)
    {
      hasLeftRetained  = true;
      retainedLeftEdge = std::max(retainedLeftEdge, finalPen + sourceAdvance);
    }
    else if(sourcePen > removedPen + 0.01f)
    {
      hasRightRetained  = true;
      retainedRightEdge = std::min(retainedRightEdge, finalPen);
    }
  }
  DALI_TEST_CHECK(hasLeftRetained || hasRightRetained);
  if(hasLeftRetained)
  {
    DALI_TEST_EQUALS(retainedLeftEdge, ellipsisPen, 0.02f, TEST_LOCATION);
  }
  if(hasRightRetained)
  {
    DALI_TEST_EQUALS(retainedRightEdge, ellipsisPen + ellipsisAdvance, 0.02f, TEST_LOCATION);
  }
}

void CheckSameFinalOutput(const Text::FinalElisionResult& left, const Text::FinalElisionResult& right)
{
  DALI_TEST_EQUALS(GetRetainedCharacterEnd(left), GetRetainedCharacterEnd(right), TEST_LOCATION);
  DALI_TEST_EQUALS(left.glyphs.Count(), right.glyphs.Count(), TEST_LOCATION);
  DALI_TEST_EQUALS(left.finalToSourceGlyphIndices.Count(), right.finalToSourceGlyphIndices.Count(), TEST_LOCATION);
  for(Text::GlyphIndex index = 0u; index < left.glyphs.Count(); ++index)
  {
    DALI_TEST_EQUALS(left.glyphs[index].fontId, right.glyphs[index].fontId, TEST_LOCATION);
    DALI_TEST_EQUALS(left.glyphs[index].index, right.glyphs[index].index, TEST_LOCATION);
    DALI_TEST_EQUALS(left.finalToSourceGlyphIndices[index], right.finalToSourceGlyphIndices[index], TEST_LOCATION);
  }
}

bool HaveSamePixels(const PixelData& left, const PixelData& right)
{
  if(!left || !right || left.GetWidth() != right.GetWidth() || left.GetHeight() != right.GetHeight() ||
     left.GetPixelFormat() != right.GetPixelFormat() || left.GetStrideBytes() != right.GetStrideBytes())
  {
    return false;
  }
  const Dali::Integration::PixelDataBuffer leftBuffer  = Dali::Integration::GetPixelDataBuffer(left);
  const Dali::Integration::PixelDataBuffer rightBuffer = Dali::Integration::GetPixelDataBuffer(right);
  const size_t                             byteCount   = static_cast<size_t>(left.GetStrideBytes()) * left.GetHeight();
  return leftBuffer.buffer && rightBuffer.buffer && memcmp(leftBuffer.buffer, rightBuffer.buffer, byteCount) == 0;
}

Text::ControllerPtr MakeEndController(const std::string& text, float width, float height, bool multiline = false)
{
  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetText(text);
  controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(multiline);
  controller->SetLineWrapMode(Text::LineWrapMode::WORD);
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(width, height));
  return controller;
}

Text::AsyncTextParameters MakeAsyncEndParameters(const std::string& text, float width, float height, bool multiline = false)
{
  uint32_t horizontalDpi = 0u;
  uint32_t verticalDpi   = 0u;
  TextAbstraction::FontClient::Get().GetDpi(horizontalDpi, verticalDpi);
  Text::AsyncTextParameters parameters;
  parameters.text             = text;
  parameters.fontSize         = 18.0f * 72.0f / static_cast<float>(horizontalDpi);
  parameters.textWidth        = width;
  parameters.textHeight       = height;
  parameters.isMultiLine      = multiline;
  parameters.lineWrapMode     = Text::LineWrapMode::WORD;
  parameters.ellipsis         = true;
  return parameters;
}
} // unnamed namespace

int UtcDaliEndEllipsisInactiveP(void)
{
  UiTestApplication application;

  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetText("Short text");
  controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(false);
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(400.0f, 44.0f));

  DALI_TEST_CHECK(controller->GetFinalElisionResult() == nullptr);
  DALI_TEST_EQUALS(controller->GetView().GetNumberOfGlyphs(),
                   Text::Controller::Impl::GetImplementation(*controller.Get()).mModel->mVisualModel->mGlyphs.Count(),
                   TEST_LOCATION);

  END_TEST;
}

int UtcDaliEndEllipsisAuthoredOverflowInvalidationP(void)
{
  UiTestApplication application;
  const std::string source = "First line alpha bravo charlie delta\nSecond line echo foxtrot golf\nThird line hotel india juliet";
  for(bool multiline : {false, true})
  {
    auto controller = MakeEndController(source, 130.0f, 44.0f, multiline);
    auto reference  = Text::Controller::New();
    reference->SetText(source);
    reference->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
    reference->SetMultiLineEnabled(multiline);
    reference->SetLineWrapMode(Text::LineWrapMode::WORD);
    // Independent CLIP layout, not a render of the subject being tested.
    reference->SetTextElideEnabled(false);
    reference->Relayout(Size(130.0f, 44.0f));
    auto&       impl         = Text::Controller::Impl::GetImplementation(*controller);
    const auto* glyphStorage = impl.mModel->mVisualModel->mGlyphs.Begin();
    for(int iteration = 0; iteration < 3; ++iteration)
    {
      controller->SetTextElideEnabledForControl(false);
      DALI_TEST_CHECK((impl.mOperationsPending & Text::Controller::LAYOUT) != 0);
      DALI_TEST_CHECK((impl.mOperationsPending & Text::Controller::SHAPE_TEXT) == 0);
      DALI_TEST_CHECK((controller->Relayout(Size(130.0f, 44.0f)) & Text::Controller::MODEL_UPDATED) != 0);
      auto render = [](const Text::ControllerPtr& model)
      {
        return Text::Typesetter::New(model->GetRenderTextModel())->Render(Size(130.0f, 44.0f), Text::Direction::LEFT_TO_RIGHT, Text::Typesetter::RENDER_NO_STYLES, false, Pixel::L8);
      };
      // Hidden glyph placements need not match; the rendered CLIP result must.
      DALI_TEST_CHECK(HaveSamePixels(render(reference), render(controller)));
      DALI_TEST_CHECK(glyphStorage == impl.mModel->mVisualModel->mGlyphs.Begin());
      controller->SetTextElideEnabledForControl(false);
      DALI_TEST_EQUALS(impl.mOperationsPending, Text::Controller::NO_OPERATION, TEST_LOCATION);
      controller->SetTextElideEnabledForControl(true);
      controller->Relayout(Size(130.0f, 44.0f));
      DALI_TEST_CHECK(controller->GetFinalElisionResult());
    }
  }
  END_TEST;
}

int UtcDaliAsyncTextLoaderCutoutReuseP(void)
{
  UiTestApplication application;

  Text::AsyncTextLoader reusedLoader = Text::AsyncTextLoader::New();

  Text::AsyncTextParameters firstCutout     = MakeAsyncEndParameters("First cutout worker request", 240.0f, 64.0f);
  firstCutout.ellipsis                      = false;
  firstCutout.isCutoutEnabled               = true;
  firstCutout.padding                       = Insets(3.0f, 5.0f, 7.0f, 11.0f);
  const Text::AsyncTextRenderInfo firstInfo = reusedLoader.RenderText(firstCutout, false, Size::ZERO);
  DALI_TEST_CHECK(firstInfo.isCutoutEnabled);
  DALI_TEST_CHECK(firstInfo.cutout);
  DALI_TEST_CHECK(firstInfo.cutout->coverage);
  DALI_TEST_CHECK(firstInfo.cutout->style);

  Text::AsyncTextParameters ordinary                     = MakeAsyncEndParameters("Ordinary request after cutout", 240.0f, 64.0f);
  ordinary.ellipsis                                      = false;
  Text::AsyncTextParameters       ordinaryForFreshLoader = ordinary;
  const Text::AsyncTextRenderInfo reusedOrdinary         = reusedLoader.RenderText(ordinary, false, Size::ZERO);
  Text::AsyncTextLoader           freshOrdinaryLoader    = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo freshOrdinary =
    freshOrdinaryLoader.RenderText(ordinaryForFreshLoader, false, Size::ZERO);
  DALI_TEST_CHECK(!reusedOrdinary.isCutoutEnabled);
  DALI_TEST_CHECK(!freshOrdinary.isCutoutEnabled);
  DALI_TEST_EQUALS(reusedOrdinary.size, freshOrdinary.size, TEST_LOCATION);
  DALI_TEST_CHECK(HaveSamePixels(reusedOrdinary.textPixelData, freshOrdinary.textPixelData));
  DALI_TEST_CHECK(!reusedOrdinary.stylePixelData);
  DALI_TEST_CHECK(!freshOrdinary.stylePixelData);

  Text::AsyncTextParameters secondCutout                     = MakeAsyncEndParameters("Second cutout worker request", 280.0f, 72.0f);
  secondCutout.ellipsis                                      = false;
  secondCutout.isCutoutEnabled                               = true;
  secondCutout.padding                                       = Insets(13.0f, 17.0f, 19.0f, 23.0f);
  Text::AsyncTextParameters       secondCutoutForFreshLoader = secondCutout;
  const Text::AsyncTextRenderInfo reusedSecondCutout =
    reusedLoader.RenderText(secondCutout, false, Size::ZERO);
  Text::AsyncTextLoader           freshCutoutLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo freshSecondCutout =
    freshCutoutLoader.RenderText(secondCutoutForFreshLoader, false, Size::ZERO);
  DALI_TEST_CHECK(reusedSecondCutout.isCutoutEnabled);
  DALI_TEST_CHECK(freshSecondCutout.isCutoutEnabled);
  DALI_TEST_EQUALS(reusedSecondCutout.size, freshSecondCutout.size, TEST_LOCATION);
  DALI_TEST_CHECK(reusedSecondCutout.cutout && freshSecondCutout.cutout);
  DALI_TEST_EQUALS(reusedSecondCutout.cutout->rect, freshSecondCutout.cutout->rect, TEST_LOCATION);
  DALI_TEST_CHECK(HaveSamePixels(reusedSecondCutout.cutout->coverage, freshSecondCutout.cutout->coverage));
  DALI_TEST_CHECK(HaveSamePixels(reusedSecondCutout.cutout->style, freshSecondCutout.cutout->style));

  END_TEST;
}

int UtcDaliEndEllipsisMarqueeStartAnchorP(void)
{
  UiTestApplication application;

  auto resolve = [](const std::string&          text,
                    Text::Alignment             alignment,
                    Dali::LayoutDirection::Type layoutDirection)
  {
    Text::ControllerPtr controller = MakeEndController(text, 120.0f, 40.0f);
    controller->SetHorizontalAlignment(alignment);
    controller->SetLayoutDirection(layoutDirection);
    controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
    controller->Relayout(Size(120.0f, 40.0f));
    return std::make_pair(controller, controller->GetMarqueeStartAnchor());
  };

  const std::string ltrText = "A long left to right line that requires END ellipsis before marquee starts";
  const std::string rtlText =
    "\xD7\xA2\xD7\x91\xD7\xA8\xD7\x99\xD7\xAA \xD7\x90\xD7\xA8\xD7\x95\xD7\x9B\xD7\x94 \xD7\x9E\xD7\x90\xD7\x95\xD7\x93 \xD7\x9C\xD7\x91\xD7\x93\xD7\x99\xD7\xA7\xD7\xAA \xD7\xA8\xD7\xA6\xD7\xA3";

  const auto ltrStart  = resolve(ltrText, Text::Alignment::START, Dali::LayoutDirection::LEFT_TO_RIGHT);
  const auto ltrCenter = resolve(ltrText, Text::Alignment::CENTER, Dali::LayoutDirection::LEFT_TO_RIGHT);
  const auto ltrEnd    = resolve(ltrText, Text::Alignment::END, Dali::LayoutDirection::LEFT_TO_RIGHT);
  const auto rtlStart  = resolve(rtlText, Text::Alignment::START, Dali::LayoutDirection::RIGHT_TO_LEFT);
  const auto rtlCenter = resolve(rtlText, Text::Alignment::CENTER, Dali::LayoutDirection::RIGHT_TO_LEFT);
  const auto rtlEnd    = resolve(rtlText, Text::Alignment::END, Dali::LayoutDirection::RIGHT_TO_LEFT);
  DALI_TEST_CHECK(ltrStart.second.valid);
  DALI_TEST_CHECK(ltrCenter.second.valid);
  DALI_TEST_CHECK(ltrEnd.second.valid);
  DALI_TEST_CHECK(rtlStart.second.valid);
  DALI_TEST_CHECK(rtlCenter.second.valid);
  DALI_TEST_CHECK(rtlEnd.second.valid);
  DALI_TEST_CHECK(!Text::ResolveMarqueeFittingStartGeometry(ltrCenter.first->GetRenderTextModel()).valid);
  DALI_TEST_CHECK(!Text::ResolveMarqueeFittingStartGeometry(rtlCenter.first->GetRenderTextModel()).valid);

  // The production transform must solve the same first-frame invariant for
  // every direction/alignment combination without direction-specific signs.
  const auto checkTransition = [](const Text::MarqueeStartAnchor& anchor,
                                  bool                            direction,
                                  Text::Alignment                 alignment,
                                  float                           expectedDelta)
  {
    constexpr float controlWidth = 120.0f;
    constexpr float textureWidth = 360.0f;
    constexpr float wrapGap      = 20.0f;
    const float     horizontalAlignment =
      Text::ResolveHorizontalMarqueeAlignment(true, direction, alignment);
    const float viewportOrigin =
      Text::ResolveLegacyHorizontalMarqueeViewportOrigin(horizontalAlignment,
                                                         textureWidth,
                                                         controlWidth,
                                                         wrapGap);
    const Text::MarqueeTextureAnchor textureAnchor{
      anchor.staticControlX + viewportOrigin + expectedDelta,
      true};
    const Text::MarqueeInitialDelta initialDelta =
      Text::ResolveMarqueeInitialDelta(anchor,
                                       textureAnchor,
                                       horizontalAlignment,
                                       textureWidth,
                                       controlWidth,
                                       wrapGap);
    DALI_TEST_CHECK(initialDelta.valid);
    DALI_TEST_EQUALS(initialDelta.value, expectedDelta, 0.001f, TEST_LOCATION);
    DALI_TEST_EQUALS(CalculateMarqueeAnchorControlX(textureAnchor.textureX,
                                                    viewportOrigin,
                                                    initialDelta.value),
                     anchor.staticControlX,
                     0.001f,
                     TEST_LOCATION);
  };

  checkTransition(ltrStart.second, false, Text::Alignment::START, 2.0f);
  checkTransition(ltrCenter.second, false, Text::Alignment::CENTER, -3.0f);
  checkTransition(ltrEnd.second, false, Text::Alignment::END, 4.0f);
  checkTransition(rtlStart.second, true, Text::Alignment::START, -2.0f);
  checkTransition(rtlCenter.second, true, Text::Alignment::CENTER, 3.0f);
  checkTransition(rtlEnd.second, true, Text::Alignment::END, -4.0f);

  Text::ControllerPtr mixedEquivalent = MakeEndController("English אבג trailing words force END ellipsis", 100.0f, 44.0f);
  mixedEquivalent->SetHorizontalAlignment(Text::Alignment::CENTER);
  mixedEquivalent->SetLayoutDirection(Dali::LayoutDirection::LEFT_TO_RIGHT);
  mixedEquivalent->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
  mixedEquivalent->Relayout(Size(100.0f, 44.0f), Dali::LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_CHECK(mixedEquivalent->GetMarqueeStartAnchor().valid);

  Text::ControllerPtr mixedNonRigid = MakeEndController("אבג 123 abcdef", 97.0f, 44.0f);
  mixedNonRigid->SetHorizontalAlignment(Text::Alignment::CENTER);
  mixedNonRigid->SetLayoutDirection(Dali::LayoutDirection::LEFT_TO_RIGHT);
  mixedNonRigid->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
  mixedNonRigid->Relayout(Size(97.0f, 44.0f), Dali::LayoutDirection::LEFT_TO_RIGHT);
  DALI_TEST_CHECK(!mixedNonRigid->GetMarqueeStartAnchor().valid);

  // A retained run that requires another translation must conservatively keep legacy marquee behavior.
  Text::FinalElisionResult nonRigid   = *ltrCenter.first->GetFinalElisionResult();
  Text::GlyphIndex         movedGlyph = Text::FinalElisionResult::INVALID_GLYPH_INDEX;
  for(Text::GlyphIndex finalGlyph = 0u; finalGlyph < nonRigid.glyphs.Count(); ++finalGlyph)
  {
    if(finalGlyph != nonRigid.ellipsisFinalGlyphIndex &&
       nonRigid.finalToSourceGlyphIndices[finalGlyph] != Text::FinalElisionResult::INVALID_GLYPH_INDEX &&
       nonRigid.glyphs[finalGlyph].width > 0.01f && nonRigid.glyphs[finalGlyph].height > 0.01f)
    {
      movedGlyph = finalGlyph;
      break;
    }
  }
  DALI_TEST_CHECK(movedGlyph != Text::FinalElisionResult::INVALID_GLYPH_INDEX);
  nonRigid.viewGlyphPositions[movedGlyph].x += 36.0f;
  const Text::Controller::Impl& ltrImpl =
    Text::Controller::Impl::GetImplementation(*ltrCenter.first.Get());
  DALI_TEST_CHECK(!Text::ResolveMarqueeStartAnchor(&nonRigid,
                                                   ltrImpl.mModel->mVisualModel.Get())
                     .valid);

  // Protect the complete synchronous production geometry chain: capture from
  // the final static END layout, render the actual natural-width marquee
  // texture, resolve the same retained glyph, and solve the first-frame delta.
  const auto checkActualSyncTransition = [](Text::ControllerPtr             controller,
                                            const Text::MarqueeStartAnchor& staticAnchor,
                                            Text::Alignment                 alignment,
                                            Dali::LayoutDirection::Type     layoutDirection)
  {
    constexpr float controlWidth  = 120.0f;
    constexpr float controlHeight = 40.0f;
    constexpr float wrapGap       = 20.0f;

    controller->SetMarqueeEnabled(true, false, Text::MarqueeOrientation::HORIZONTAL);
    controller->Relayout(Size(controlWidth, controlHeight), layoutDirection);
    const float naturalWidth = controller->GetNaturalSize(false).width;

    Text::TypesetterPtr         typesetter = Text::Typesetter::New(controller->GetRenderTextModel());
    TextAbstraction::FontClient fontClient = TextAbstraction::FontClient::Get();
    typesetter->SetFontClient(fontClient);
    typesetter->SetFinalElisionResult(controller->GetFinalElisionResult());
    typesetter->Render(Size(naturalWidth + wrapGap, controlHeight),
                       controller->GetTextDirection(),
                       Text::Typesetter::RENDER_TEXT_AND_STYLES,
                       true,
                       Pixel::RGBA8888);

    const Text::MarqueeTextureAnchor textureAnchor =
      typesetter->ResolveMarqueeTextureAnchor(staticAnchor);
    DALI_TEST_CHECK(textureAnchor.valid);

    const float horizontalAlignment =
      Text::ResolveHorizontalMarqueeAlignment(true,
                                              controller->GetMarqueeTextDirection(),
                                              alignment);
    const Text::MarqueeInitialDelta initialDelta =
      Text::ResolveMarqueeInitialDelta(staticAnchor,
                                       textureAnchor,
                                       horizontalAlignment,
                                       naturalWidth + wrapGap,
                                       controlWidth,
                                       wrapGap);
    DALI_TEST_CHECK(initialDelta.valid);
    const float viewportOrigin =
      Text::ResolveLegacyHorizontalMarqueeViewportOrigin(horizontalAlignment,
                                                         naturalWidth + wrapGap,
                                                         controlWidth,
                                                         wrapGap);
    DALI_TEST_EQUALS(CalculateMarqueeAnchorControlX(textureAnchor.textureX,
                                                    viewportOrigin,
                                                    initialDelta.value),
                     staticAnchor.staticControlX,
                     0.01f,
                     TEST_LOCATION);
  };

  checkActualSyncTransition(ltrCenter.first,
                            ltrCenter.second,
                            Text::Alignment::CENTER,
                            Dali::LayoutDirection::LEFT_TO_RIGHT);
  checkActualSyncTransition(rtlEnd.first,
                            rtlEnd.second,
                            Text::Alignment::END,
                            Dali::LayoutDirection::RIGHT_TO_LEFT);

  Text::AsyncTextParameters asyncParameters = MakeAsyncEndParameters(ltrText, 120.0f, 40.0f);
  asyncParameters.horizontalAlignment       = Text::Alignment::END;
  Text::AsyncTextLoader     loader          = Text::AsyncTextLoader::New();
  Text::AsyncTextRenderInfo asyncInfo       = loader.RenderText(asyncParameters, false, Size::ZERO);
  DALI_TEST_CHECK(asyncInfo.isMarqueeStartAnchorResolved);
  DALI_TEST_CHECK(asyncInfo.marqueeStartAnchor.valid);
  DALI_TEST_CHECK(std::isfinite(asyncInfo.marqueeStartAnchor.staticControlX));
  DALI_TEST_CHECK(asyncInfo.isMarqueeFittingStartGeometryResolved);
  DALI_TEST_CHECK(!asyncInfo.marqueeFittingStartGeometry.valid);

  Text::AsyncTextParameters scaledParameters  = MakeAsyncEndParameters(ltrText, 120.0f, 40.0f);
  scaledParameters.horizontalAlignment        = Text::Alignment::END;
  scaledParameters.renderScale                = 2.0f;
  bool                      cachedNaturalSize = false;
  const Size                scaledNaturalSize = loader.SetupRenderScale(scaledParameters, cachedNaturalSize);
  Text::AsyncTextRenderInfo scaledInfo =
    loader.RenderText(scaledParameters, cachedNaturalSize, scaledNaturalSize);
  DALI_TEST_CHECK(scaledInfo.isMarqueeStartAnchorResolved);
  DALI_TEST_CHECK(scaledInfo.marqueeStartAnchor.valid);
  DALI_TEST_CHECK(std::isfinite(scaledInfo.marqueeStartAnchor.staticControlX));
  DALI_TEST_EQUALS(scaledInfo.marqueeStartAnchor.staticControlX,
                   asyncInfo.marqueeStartAnchor.staticControlX,
                   0.05f,
                   TEST_LOCATION);

  const auto checkAsyncTransition = [&](const Text::AsyncTextRenderInfo& staticInfo,
                                        float                            renderScale)
  {
    Text::AsyncTextParameters marqueeParameters = MakeAsyncEndParameters(ltrText, 120.0f, 40.0f);
    marqueeParameters.horizontalAlignment       = Text::Alignment::END;
    marqueeParameters.renderScale               = renderScale;
    marqueeParameters.maxTextureSize            = 2048;
    marqueeParameters.marqueeGap                = 20;
    marqueeParameters.isMarqueeEnabled          = true;
    marqueeParameters.marqueeOrientation        = Text::MarqueeOrientation::HORIZONTAL;
    marqueeParameters.marqueeStartAnchor        = staticInfo.marqueeStartAnchor;

    Text::AsyncTextLoader marqueeLoader = Text::AsyncTextLoader::New();
    bool                  cached        = false;
    Size                  naturalSize   = Size::ZERO;
    if(renderScale > 1.0f)
    {
      naturalSize = marqueeLoader.SetupRenderScale(marqueeParameters, cached);
    }
    const Text::AsyncTextRenderInfo marqueeInfo =
      marqueeLoader.RenderMarquee(marqueeParameters, cached, naturalSize);
    DALI_TEST_CHECK(marqueeInfo.isMarqueeContentOverflow);
    DALI_TEST_CHECK(marqueeInfo.marqueeTextureAnchor.valid);

    const float horizontalAlignment =
      Text::ResolveHorizontalMarqueeAlignment(true,
                                              marqueeInfo.isTextDirectionRTL,
                                              Text::Alignment::END);
    const Text::MarqueeInitialDelta initialDelta =
      Text::ResolveMarqueeInitialDelta(staticInfo.marqueeStartAnchor,
                                       marqueeInfo.marqueeTextureAnchor,
                                       horizontalAlignment,
                                       marqueeInfo.size.width,
                                       marqueeInfo.controlSize.width,
                                       marqueeInfo.marqueeWrapGap);
    DALI_TEST_CHECK(initialDelta.valid);
    const float viewportOrigin =
      Text::ResolveLegacyHorizontalMarqueeViewportOrigin(horizontalAlignment,
                                                         marqueeInfo.size.width,
                                                         marqueeInfo.controlSize.width,
                                                         marqueeInfo.marqueeWrapGap);
    DALI_TEST_EQUALS(CalculateMarqueeAnchorControlX(marqueeInfo.marqueeTextureAnchor.textureX,
                                                    viewportOrigin,
                                                    initialDelta.value),
                     staticInfo.marqueeStartAnchor.staticControlX,
                     0.01f,
                     TEST_LOCATION);
  };

  checkAsyncTransition(asyncInfo, 1.0f);
  checkAsyncTransition(scaledInfo, 2.0f);

  Text::AsyncTextParameters fittingParameters = MakeAsyncEndParameters("Short text", 400.0f, 40.0f);
  Text::AsyncTextRenderInfo fittingInfo       = loader.RenderText(fittingParameters, false, Size::ZERO);
  DALI_TEST_CHECK(fittingInfo.isMarqueeStartAnchorResolved);
  DALI_TEST_CHECK(!fittingInfo.marqueeStartAnchor.valid);
  DALI_TEST_CHECK(fittingInfo.isMarqueeFittingStartGeometryResolved);
  DALI_TEST_CHECK(fittingInfo.marqueeFittingStartGeometry.valid);

  END_TEST;
}

int UtcDaliFittingMarqueeStartGeometryP(void)
{
  UiTestApplication application;

  const auto configure = [](const Text::ControllerPtr&  controller,
                            Text::Alignment             alignment,
                            Dali::LayoutDirection::Type layoutDirection,
                            const Size&                 size)
  {
    controller->SetHorizontalAlignment(alignment);
    controller->SetLayoutDirection(layoutDirection);
    controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
    controller->Relayout(size, layoutDirection);
  };

  const auto checkSyncTransition = [&](const std::string&          text,
                                       Text::Alignment             alignment,
                                       Dali::LayoutDirection::Type layoutDirection)
  {
    constexpr float height  = 40.0f;
    constexpr float wrapGap = 20.0f;

    Text::ControllerPtr naturalController = MakeEndController(text, 1000.0f, height);
    configure(naturalController, alignment, layoutDirection, Size(1000.0f, height));
    const float naturalWidth = naturalController->GetNaturalSize().width;
    const float controlWidth = naturalWidth + 21.0f; // Odd fitting remainder exercises half-pixel CENTER.

    Text::ControllerPtr staticController = MakeEndController(text, controlWidth, height);
    configure(staticController, alignment, layoutDirection, Size(controlWidth, height));
    const Text::ModelInterface*             staticModel = staticController->GetRenderTextModel();
    const Text::MarqueeFittingStartGeometry staticGeometry =
      Text::ResolveMarqueeFittingStartGeometry(staticModel);
    DALI_TEST_CHECK(staticGeometry.valid);
    DALI_TEST_EQUALS(staticModel->GetNumberOfLines(), 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(staticGeometry.staticTranslation,
                     static_cast<float>(static_cast<int32_t>(staticModel->GetLines()[0].alignmentOffset)),
                     0.001f,
                     TEST_LOCATION);

    const Text::Length staticGlyphCount = staticModel->GetNumberOfGlyphs();
    DALI_TEST_CHECK(staticGlyphCount > 0u);
    Vector<Vector2> staticPositions;
    staticPositions.Resize(staticGlyphCount);
    std::copy(staticModel->GetLayout(),
              staticModel->GetLayout() + staticGlyphCount,
              staticPositions.Begin());

    Text::ControllerPtr marqueeController = MakeEndController(text, naturalWidth, height);
    configure(marqueeController, alignment, layoutDirection, Size(naturalWidth, height));
    marqueeController->SetMarqueeEnabled(true, false, Text::MarqueeOrientation::HORIZONTAL);
    marqueeController->Relayout(Size(naturalWidth, height), layoutDirection);
    const Text::ModelInterface* marqueeModel = marqueeController->GetRenderTextModel();
    DALI_TEST_EQUALS(marqueeModel->GetNumberOfGlyphs(), staticGlyphCount, TEST_LOCATION);

    // Fitting keeps source topology rigid; only the static line translation is
    // absent from the natural-width marquee texture.
    const Vector2* marqueePositions = marqueeModel->GetLayout();
    DALI_TEST_CHECK(marqueePositions);
    for(Text::GlyphIndex glyphIndex = 0u; glyphIndex < staticGlyphCount; ++glyphIndex)
    {
      DALI_TEST_EQUALS(marqueePositions[glyphIndex].x,
                       staticPositions[glyphIndex].x,
                       0.01f,
                       TEST_LOCATION);
    }

    const float textureWidth = naturalWidth + wrapGap;
    const bool  direction    = layoutDirection == Dali::LayoutDirection::RIGHT_TO_LEFT;
    const float horizontalAlignment =
      Text::ResolveHorizontalMarqueeAlignment(false, direction, alignment);
    const Text::MarqueeInitialDelta initialDelta =
      Text::ResolveMarqueeFittingInitialDelta(staticGeometry,
                                              horizontalAlignment,
                                              textureWidth,
                                              controlWidth,
                                              wrapGap);
    DALI_TEST_CHECK(initialDelta.valid);
    const float viewportOrigin =
      Text::ResolveLegacyHorizontalMarqueeViewportOrigin(horizontalAlignment,
                                                         textureWidth,
                                                         controlWidth,
                                                         wrapGap);
    const float staticControlX  = staticPositions[0u].x + staticGeometry.staticTranslation;
    const float marqueeControlX = marqueePositions[0u].x - viewportOrigin - initialDelta.value;
    DALI_TEST_EQUALS(marqueeControlX, staticControlX, 0.01f, TEST_LOCATION);
  };

  const std::string ltrText = "Fitting marquee text";
  const std::string rtlText = "\xD7\x98\xD7\xA7\xD7\xA1\xD7\x98 \xD7\x9E\xD7\xAA\xD7\x90\xD7\x99\xD7\x9D \xD7\x9C\xD7\x9E\xD7\xA8\xD7\xA7\xD7\x99";
  for(Text::Alignment alignment : {Text::Alignment::START, Text::Alignment::CENTER, Text::Alignment::END})
  {
    checkSyncTransition(ltrText, alignment, Dali::LayoutDirection::LEFT_TO_RIGHT);
    checkSyncTransition(rtlText, alignment, Dali::LayoutDirection::RIGHT_TO_LEFT);
  }
  checkSyncTransition("English \xD7\xA2\xD7\x91\xD7\xA8\xD7\x99\xD7\xAA mixed fitting text",
                      Text::Alignment::CENTER,
                      Dali::LayoutDirection::RIGHT_TO_LEFT);

  const auto checkAsyncTransition = [](float renderScale)
  {
    Text::AsyncTextParameters staticParameters = MakeAsyncEndParameters("Async fitting marquee", 401.0f, 40.0f);
    staticParameters.horizontalAlignment       = Text::Alignment::CENTER;
    staticParameters.renderScale               = renderScale;

    Text::AsyncTextLoader staticLoader      = Text::AsyncTextLoader::New();
    bool                  staticCached      = false;
    Size                  staticNaturalSize = Size::ZERO;
    if(renderScale > 1.0f)
    {
      staticNaturalSize = staticLoader.SetupRenderScale(staticParameters, staticCached);
    }
    const Text::AsyncTextRenderInfo staticInfo =
      staticLoader.RenderText(staticParameters, staticCached, staticNaturalSize);
    DALI_TEST_CHECK(staticInfo.isMarqueeFittingStartGeometryResolved);
    DALI_TEST_CHECK(staticInfo.marqueeFittingStartGeometry.valid);

    Text::AsyncTextParameters marqueeParameters = MakeAsyncEndParameters("Async fitting marquee", 401.0f, 40.0f);
    marqueeParameters.horizontalAlignment       = Text::Alignment::CENTER;
    marqueeParameters.renderScale               = renderScale;
    marqueeParameters.maxTextureSize            = 2048;
    marqueeParameters.marqueeGap                = 20;
    marqueeParameters.isMarqueeEnabled          = true;
    marqueeParameters.marqueeOrientation        = Text::MarqueeOrientation::HORIZONTAL;

    Text::AsyncTextLoader marqueeLoader      = Text::AsyncTextLoader::New();
    bool                  marqueeCached      = false;
    Size                  marqueeNaturalSize = Size::ZERO;
    if(renderScale > 1.0f)
    {
      marqueeNaturalSize = marqueeLoader.SetupRenderScale(marqueeParameters, marqueeCached);
    }
    const Text::AsyncTextRenderInfo marqueeInfo =
      marqueeLoader.RenderMarquee(marqueeParameters, marqueeCached, marqueeNaturalSize);
    DALI_TEST_CHECK(!marqueeInfo.isMarqueeContentOverflow);

    const float horizontalAlignment =
      Text::ResolveHorizontalMarqueeAlignment(false,
                                              marqueeInfo.isTextDirectionRTL,
                                              Text::Alignment::CENTER);
    const Text::MarqueeInitialDelta initialDelta =
      Text::ResolveMarqueeFittingInitialDelta(staticInfo.marqueeFittingStartGeometry,
                                              horizontalAlignment,
                                              marqueeInfo.size.width,
                                              marqueeInfo.controlSize.width,
                                              marqueeInfo.marqueeWrapGap);
    DALI_TEST_CHECK(initialDelta.valid);
    const float viewportOrigin =
      Text::ResolveLegacyHorizontalMarqueeViewportOrigin(horizontalAlignment,
                                                         marqueeInfo.size.width,
                                                         marqueeInfo.controlSize.width,
                                                         marqueeInfo.marqueeWrapGap);
    DALI_TEST_EQUALS(-viewportOrigin - initialDelta.value,
                     staticInfo.marqueeFittingStartGeometry.staticTranslation,
                     0.01f,
                     TEST_LOCATION);
  };

  checkAsyncTransition(1.0f);
  checkAsyncTransition(2.0f);

  // Multiline geometry is ambiguous and must retain the legacy zero-delta fallback.
  Text::ControllerPtr multiline = MakeEndController("first line second line", 70.0f, 100.0f, true);
  DALI_TEST_CHECK(!Text::ResolveMarqueeFittingStartGeometry(multiline->GetRenderTextModel()).valid);

  END_TEST;
}

int UtcDaliEndEllipsisOwnershipAndParityP(void)
{
  UiTestApplication application;

  const std::string       text       = "Multiline text now shares one final END ellipsis result";
  Text::ControllerPtr     controller = MakeEndController(text, 100.0f, 35.0f);
  Text::Controller::Impl& impl       = Text::Controller::Impl::GetImplementation(*controller.Get());
  DALI_TEST_CHECK(!impl.HasReplacementData());
  DALI_TEST_CHECK(!controller->HasValidReplacementSource());
  DALI_TEST_CHECK(controller->GetRenderTextModel() == controller->GetLogicalTextModel());
  const Text::FinalElisionResult* syncFinal = controller->GetFinalElisionResult();
  DALI_TEST_CHECK(syncFinal);
  CheckGeneratedEllipsis(*syncFinal, 100.0f);

  Vector<Text::GlyphInfo> viewGlyphs;
  Vector<Vector2>         viewPositions;
  const Text::Length      finalGlyphCount = static_cast<Text::Length>(syncFinal->glyphs.Count());
  viewGlyphs.Resize(finalGlyphCount);
  viewPositions.Resize(finalGlyphCount);
  float              viewMinimumLineOffset = 0.0f;
  const Text::Length viewCount             = controller->GetView().GetGlyphs(viewGlyphs.Begin(),
                                                                             viewPositions.Begin(),
                                                                             viewMinimumLineOffset,
                                                                             0u,
                                                                             finalGlyphCount);
  DALI_TEST_EQUALS(viewCount, finalGlyphCount, TEST_LOCATION);
  for(Text::GlyphIndex index = 0u; index < viewCount; ++index)
  {
    DALI_TEST_EQUALS(viewGlyphs[index].fontId, syncFinal->glyphs[index].fontId, TEST_LOCATION);
    DALI_TEST_EQUALS(viewGlyphs[index].index, syncFinal->glyphs[index].index, TEST_LOCATION);
    DALI_TEST_EQUALS(viewPositions[index], syncFinal->viewGlyphPositions[index], TEST_LOCATION);
  }

  Text::AsyncTextParameters       parameters = MakeAsyncEndParameters(text, 100.0f, 35.0f);
  Text::AsyncTextLoader           loader     = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo asyncInfo  = loader.RenderText(parameters, false, Size::ZERO);
  DALI_TEST_EQUALS(asyncInfo.lineCount, static_cast<int>(syncFinal->lines.Count()), TEST_LOCATION);
  DALI_TEST_EQUALS(asyncInfo.isTextDirectionRTL, syncFinal->lines[0u].direction, TEST_LOCATION);

  Text::TypesetterPtr syncTypesetter = Text::Typesetter::New(controller->GetRenderTextModel());
  syncTypesetter->SetFinalElisionResult(syncFinal);
  const PixelData syncPixels = syncTypesetter->Render(asyncInfo.size,
                                                      syncFinal->lines[0u].direction
                                                        ? Text::Direction::RIGHT_TO_LEFT
                                                        : Text::Direction::LEFT_TO_RIGHT,
                                                      Text::Typesetter::RENDER_NO_STYLES,
                                                      false,
                                                      Pixel::L8);
  DALI_TEST_CHECK(HaveSamePixels(syncPixels, asyncInfo.textPixelData));

  END_TEST;
}

int UtcDaliEndEllipsisOmissionP(void)
{
  UiTestApplication application;

  Text::ControllerPtr     noVisibleLine = MakeEndController("No visible line can own an ellipsis", 1.0f, 24.0f, true);
  Text::Controller::Impl& noVisibleLineImpl =
    Text::Controller::Impl::GetImplementation(*noVisibleLine.Get());
  const Text::FinalElisionResult* noVisibleLineResult = noVisibleLine->GetFinalElisionResult();
  DALI_TEST_CHECK(noVisibleLineResult);
  DALI_TEST_CHECK(noVisibleLineImpl.mModel->mVisualModel->mLines.Empty());
  DALI_TEST_CHECK(noVisibleLineResult->HasAuthoritativeLayout());
  DALI_TEST_CHECK(!noVisibleLineResult->applied);
  DALI_TEST_EQUALS(noVisibleLineResult->ellipsisUnitCount, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(noVisibleLineResult->ellipsisOmissionReason,
                   Text::FinalElisionResult::EllipsisOmissionReason::NO_VISIBLE_LINE,
                   TEST_LOCATION);
  DALI_TEST_EQUALS(noVisibleLineResult->ellipsisFinalGlyphIndex,
                   Text::FinalElisionResult::INVALID_GLYPH_INDEX,
                   TEST_LOCATION);
  DALI_TEST_EQUALS(CountGeneratedGlyphs(*noVisibleLineResult), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(noVisibleLine->GetView().GetNumberOfGlyphs(),
                   noVisibleLineResult->glyphs.Count(),
                   TEST_LOCATION);

  Text::AsyncTextParameters       parameters = MakeAsyncEndParameters("No visible line can own an ellipsis",
                                                                      1.0f,
                                                                      24.0f,
                                                                      true);
  Text::AsyncTextLoader           loader     = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo asyncInfo  = loader.RenderText(parameters, false, Size::ZERO);
  DALI_TEST_EQUALS(asyncInfo.lineCount, 0, TEST_LOCATION);
  DALI_TEST_EQUALS(asyncInfo.replacementPlacements.Count(), 0u, TEST_LOCATION);

  Text::ControllerPtr cannotFit = Text::Controller::New();
  cannotFit->SetText("i i i i i");
  cannotFit->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
  cannotFit->SetCharacterSpacing(-5.0f);
  cannotFit->SetMultiLineEnabled(true);
  cannotFit->SetLineWrapMode(Text::LineWrapMode::WORD);
  cannotFit->SetTextElideEnabled(true);
  cannotFit->Relayout(Size(2.0f, 35.0f));
  Text::Controller::Impl& cannotFitImpl =
    Text::Controller::Impl::GetImplementation(*cannotFit.Get());
  const Text::VisualModel& cannotFitSource = *cannotFitImpl.mModel->mVisualModel;
  DALI_TEST_CHECK(!cannotFitSource.mLines.Empty());
  const auto ellipsisLine = std::find_if(cannotFitSource.mLines.Begin(),
                                         cannotFitSource.mLines.End(),
                                         [](const Text::LineRun& line)
  { return line.ellipsis; });
  DALI_TEST_CHECK(ellipsisLine != cannotFitSource.mLines.End());
  DALI_TEST_CHECK(ellipsisLine->glyphRun.numberOfGlyphs > 0u);
  DALI_TEST_CHECK(ellipsisLine->characterRun.numberOfCharacters > 0u);
  const Text::FinalElisionResult* cannotFitResult = cannotFit->GetFinalElisionResult();
  DALI_TEST_CHECK(cannotFitResult);
  DALI_TEST_CHECK(cannotFitResult->HasAuthoritativeLayout());
  DALI_TEST_CHECK(!cannotFitResult->applied);
  DALI_TEST_EQUALS(cannotFitResult->ellipsisUnitCount, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(cannotFitResult->ellipsisOmissionReason,
                   Text::FinalElisionResult::EllipsisOmissionReason::ELLIPSIS_CANNOT_FIT,
                   TEST_LOCATION);
  DALI_TEST_EQUALS(cannotFitResult->ellipsisFinalGlyphIndex,
                   Text::FinalElisionResult::INVALID_GLYPH_INDEX,
                   TEST_LOCATION);
  DALI_TEST_EQUALS(CountGeneratedGlyphs(*cannotFitResult), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(cannotFit->GetView().GetNumberOfGlyphs(), cannotFitResult->glyphs.Count(), TEST_LOCATION);

  END_TEST;
}

int UtcDaliEndEllipsisPlaceholderOwnershipP(void)
{
  UiTestApplication application;

  // Placeholder ellipsis is an effective controller state independent of the
  // stored text-elide flag. It must still publish the authoritative END result.
  Text::ControllerPtr      placeholderController = Text::Controller::New();
  Text::DecoratorPtr       decorator             = Text::Decorator::New(*placeholderController, *placeholderController);
  Dali::InputMethodContext inputMethodContext;
  placeholderController->EnableTextInput(decorator, inputMethodContext);
  placeholderController->SetPlaceholderText(Text::Controller::PLACEHOLDER_TYPE_INACTIVE,
                                            "Placeholder text must use one authoritative END ellipsis producer");
  placeholderController->SetPlaceholderTextElideEnabled(true);
  placeholderController->SetTextElideEnabled(false);
  placeholderController->SetMultiLineEnabled(false);
  placeholderController->Relayout(Size(100.0f, 35.0f));

  Text::Controller::Impl& placeholderImpl =
    Text::Controller::Impl::GetImplementation(*placeholderController.Get());
  DALI_TEST_CHECK(placeholderImpl.IsShowingPlaceholderText());
  DALI_TEST_CHECK(!placeholderImpl.mModel->mElideEnabled);
  DALI_TEST_CHECK(placeholderImpl.mEventData->mIsPlaceholderElideEnabled);
  const Text::FinalElisionResult* placeholderFinal = placeholderController->GetFinalElisionResult();
  DALI_TEST_CHECK(placeholderFinal);

  // Publishing the authoritative owner must preserve the standalone View
  // fallback output for this effective-placeholder state.
  placeholderImpl.mView.SetFinalElisionResult(nullptr);
  const Text::Length      standaloneCapacity = placeholderImpl.mView.GetNumberOfGlyphs();
  Vector<Text::GlyphInfo> standaloneGlyphs;
  Vector<Vector2>         standalonePositions;
  standaloneGlyphs.Resize(standaloneCapacity);
  standalonePositions.Resize(standaloneCapacity);
  float              standaloneMinimumLineOffset = 0.0f;
  const Text::Length standaloneCount             = placeholderImpl.mView.GetGlyphs(standaloneGlyphs.Begin(),
                                                                                   standalonePositions.Begin(),
                                                                                   standaloneMinimumLineOffset,
                                                                                   0u,
                                                                                   standaloneCapacity);
  placeholderImpl.mView.SetFinalElisionResult(placeholderFinal);

  DALI_TEST_EQUALS(standaloneCount, placeholderFinal->glyphs.Count(), TEST_LOCATION);
  for(Text::GlyphIndex index = 0u; index < standaloneCount; ++index)
  {
    DALI_TEST_EQUALS(standaloneGlyphs[index].fontId, placeholderFinal->glyphs[index].fontId, TEST_LOCATION);
    DALI_TEST_EQUALS(standaloneGlyphs[index].index, placeholderFinal->glyphs[index].index, TEST_LOCATION);
    DALI_TEST_EQUALS(standalonePositions[index].x,
                     placeholderFinal->viewGlyphPositions[index].x,
                     Math::MACHINE_EPSILON_1000,
                     TEST_LOCATION);
    DALI_TEST_EQUALS(standalonePositions[index].y,
                     placeholderFinal->viewGlyphPositions[index].y,
                     Math::MACHINE_EPSILON_1000,
                     TEST_LOCATION);
  }

  END_TEST;
}

int UtcDaliEndEllipsisPlaceholderFocusTransitionP(void)
{
  UiTestApplication application;
  constexpr const char* LONG_PLACEHOLDER = "Placeholder must be wider than the available field";
  const Size            fieldSize(100.0f, 45.0f);

  struct Case
  {
    const char* placeholder;
    bool        ellipsis;
    bool        showOnFocus;
    bool        expectElision;
    bool        multiline;
  };

  const Case cases[] = {
    {LONG_PLACEHOLDER, true, false, true, false},
    {LONG_PLACEHOLDER, false, false, false, false},
    {"Hint", true, false, false, false},
    {LONG_PLACEHOLDER, true, true, true, false},
    {"First line\nSecond line\nThird line\nFourth line", true, false, true, true},
  };

  for(const auto& test : cases)
  {
    auto                     controller = Text::Controller::New();
    auto                     decorator  = Text::Decorator::New(*controller, *controller);
    Dali::InputMethodContext inputMethodContext;
    controller->EnableTextInput(decorator, inputMethodContext);
    controller->SetMultiLineEnabled(test.multiline);
    controller->SetPlaceholderText(Text::Controller::PLACEHOLDER_TYPE_INACTIVE, test.placeholder);
    controller->SetPlaceholderText(Text::Controller::PLACEHOLDER_TYPE_ACTIVE, test.placeholder);
    controller->SetShowPlaceholderOnFocus(test.showOnFocus);
    controller->SetTextElideEnabled(test.ellipsis);
    controller->Relayout(fieldSize);

    const auto& view = controller->GetView();
    auto checkElision = [&] {
      const auto* result = controller->GetFinalElisionResult();
      DALI_TEST_EQUALS(result && result->applied, test.expectElision, TEST_LOCATION);
      DALI_TEST_CHECK(view.GetNumberOfGlyphs() > 0u);
    };
    checkElision();

    for(unsigned int repeat = 0; repeat < 2u; ++repeat)
    {
      controller->KeyboardFocusGainEvent();
      controller->Relayout(fieldSize);
      DALI_TEST_CHECK(controller->GetFinalElisionResult() == nullptr);
      if(test.showOnFocus)
      {
        DALI_TEST_CHECK(view.GetNumberOfGlyphs() > 0u);
      }
      else
      {
        DALI_TEST_EQUALS(view.GetNumberOfGlyphs(), 0u, TEST_LOCATION);
        DALI_TEST_EQUALS(controller->GetRenderTextModel()->GetLayoutSize(), Size::ZERO, TEST_LOCATION);
      }

      controller->KeyboardFocusLostEvent();
      controller->Relayout(fieldSize);
      checkElision();
    }
  }

  END_TEST;
}

int UtcDaliEndEllipsisImageOnlyReplacementLayoutP(void)
{
  UiTestApplication application;
  auto              controller = Text::Controller::New();
  auto              builder    = Text::StyledTextBuilder::New(Dali::String("x"));
  const Vector2     imageSize(24.0f, 18.0f);
  DALI_TEST_CHECK(builder.SetSpan(Text::ImageSpan::New(Text::ImageAttributes("image-only.png", imageSize)), 0u, 1u));
  controller->SetStyledText(builder.Build());
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(100.0f, 45.0f));

  auto& impl       = Text::Controller::Impl::GetImplementation(*controller);
  auto& baseGlyphs = impl.mModel->mVisualModel->mGlyphs;
  const auto layoutGeneration = impl.GetReplacementRenderState().layoutGeneration;
  // The projection owns relayout even when the ordinary glyph cache is empty.
  baseGlyphs.Clear();
  const Size resized(120.0f, 45.0f);
  controller->Relayout(resized);
  DALI_TEST_EQUALS(baseGlyphs.Count(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(controller->HasValidReplacementSource());

  const auto& replacement = impl.GetReplacementRenderState();
  DALI_TEST_CHECK(replacement.processingModel);
  DALI_TEST_CHECK(replacement.layoutGeneration > layoutGeneration);
  DALI_TEST_EQUALS(controller->GetRenderTextModel()->GetControlSize(), resized, TEST_LOCATION);
  DALI_TEST_EQUALS(replacement.placements.Count(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(replacement.placements[0u].visible);
  DALI_TEST_EQUALS(replacement.placements[0u].size, imageSize, TEST_LOCATION);

  const auto& glyphs = replacement.processingModel->mVisualModel->mGlyphs;
  DALI_TEST_EQUALS(glyphs.Count(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(Text::IsSyntheticReplacementGlyph(glyphs[0u]));

  END_TEST;
}

int UtcDaliEndEllipsisFinalShapeAndClusterP(void)
{
  UiTestApplication application;

  struct Case
  {
    const char* text;
    float       width;
    float       characterSpacing;
  };
  const Case cases[] = {
    {"cafe\xCC\x81 cafe\xCC\x81 cafe\xCC\x81", 105.0f, 1.0f},
    {"بببببببببببببببب", 90.0f, 0.0f},
  };

  for(const Case& testCase : cases)
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText(testCase.text);
    controller->SetDefaultFontSize(22.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(false);
    controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::CONTENTS);
    controller->SetCharacterSpacing(testCase.characterSpacing);
    controller->SetTextElideEnabled(true);
    controller->SetHorizontalAlignment(Text::Alignment::CENTER);
    controller->Relayout(Size(testCase.width, 50.0f));

    Text::Controller::Impl&         impl  = Text::Controller::Impl::GetImplementation(*controller.Get());
    const Text::FinalElisionResult* final = controller->GetFinalElisionResult();
    DALI_TEST_CHECK(final);
    CheckGeneratedEllipsis(*final, testCase.width);
    const Text::LineRun& finalLine = final->lines[final->ellipsisLineIndex];

    const Text::VisualModel&   sourceVisual = *impl.mModel->mVisualModel;
    const Text::CharacterIndex keptEnd      = finalLine.characterRun.characterIndex +
                                         finalLine.characterRun.numberOfCharacters;
    DALI_TEST_CHECK(keptEnd < impl.mModel->mLogicalModel->mText.Count());
    if(keptEnd > 0u)
    {
      DALI_TEST_CHECK(sourceVisual.mCharactersToGlyph[keptEnd - 1u] !=
                      sourceVisual.mCharactersToGlyph[keptEnd]);
    }
    const Text::GlyphIndex firstRemovedGlyph = sourceVisual.mCharactersToGlyph[keptEnd];
    DALI_TEST_CHECK(firstRemovedGlyph < final->sourceToFinalGlyphIndices.Count());
    DALI_TEST_EQUALS(final->sourceToFinalGlyphIndices[firstRemovedGlyph],
                     Text::FinalElisionResult::INVALID_GLYPH_INDEX,
                     TEST_LOCATION);

    // END projects source-shaped glyphs. U+2026 is generated once,
    // but never changes the authored glyph identities or their joining
    // context by re-shaping a shortened paragraph.
    for(Text::GlyphIndex finalGlyph = finalLine.glyphRun.glyphIndex;
        finalGlyph < finalLine.glyphRun.glyphIndex + finalLine.glyphRun.numberOfGlyphs;
        ++finalGlyph)
    {
      if(finalGlyph == final->ellipsisFinalGlyphIndex)
      {
        continue;
      }
      const Text::GlyphIndex sourceGlyph = final->finalToSourceGlyphIndices[finalGlyph];
      DALI_TEST_CHECK(sourceGlyph < sourceVisual.mGlyphs.Count());
      DALI_TEST_EQUALS(final->glyphs[finalGlyph].fontId, sourceVisual.mGlyphs[sourceGlyph].fontId, TEST_LOCATION);
      DALI_TEST_EQUALS(final->glyphs[finalGlyph].index, sourceVisual.mGlyphs[sourceGlyph].index, TEST_LOCATION);
      DALI_TEST_EQUALS(final->glyphs[finalGlyph].advance,
                       sourceVisual.mGlyphs[sourceGlyph].advance,
                       Math::MACHINE_EPSILON_1000,
                       TEST_LOCATION);
    }
    const Vector2& ellipsisLocal = final->lineLocalGlyphPositions[final->ellipsisFinalGlyphIndex];
    const Vector2& ellipsisView  = final->viewGlyphPositions[final->ellipsisFinalGlyphIndex];
    DALI_TEST_EQUALS(ellipsisView.x - ellipsisLocal.x,
                     finalLine.alignmentOffset,
                     Math::MACHINE_EPSILON_1000,
                     TEST_LOCATION);
  }

  END_TEST;
}

int UtcDaliEndEllipsisRepresentativeBoundariesP(void)
{
  UiTestApplication application;

  struct Probe
  {
    const char*                 text;
    float                       width;
    Dali::LayoutDirection::Type direction;
  };
  const Probe probes[] = {
    {"alpha beta gamma delta", 100.0f, LayoutDirection::LEFT_TO_RIGHT},
    {"עברית חושפת מילים", 100.0f, LayoutDirection::RIGHT_TO_LEFT},
    {"אבג 123 abcdef", 97.0f, LayoutDirection::LEFT_TO_RIGHT}, // #050
    {"abc 123 אבגדה", 80.0f, LayoutDirection::RIGHT_TO_LEFT},  // #055
  };

  for(const Probe& probe : probes)
  {
    const Dali::LayoutDirection::Type forcedDirection = probe.direction;
    const float                       width           = probe.width;
    Text::ControllerPtr               controller      = Text::Controller::New();
    controller->SetText(probe.text);
    controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(false);
    controller->SetLayoutDirection(forcedDirection);
    controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
    controller->SetTextElideEnabled(true);
    controller->Relayout(Size(width, 44.0f), forcedDirection);

    const Text::FinalElisionResult* final = controller->GetFinalElisionResult();
    DALI_TEST_CHECK(final);
    CheckEndReplaceContract(controller, *final, width);
  }
  END_TEST;
}

int UtcDaliEndEllipsisHistoricalPhysicalTopologyP(void)
{
  UiTestApplication application;

  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetText("אבג 123 abcdef"); // #050
  controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(false);
  controller->SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(97.0f, 44.0f), LayoutDirection::LEFT_TO_RIGHT);

  const Text::FinalElisionResult* baselinePtr = controller->GetFinalElisionResult();
  DALI_TEST_CHECK(baselinePtr);
  CheckEndReplaceContract(controller, *baselinePtr, 97.0f);
  const Text::FinalElisionResult baseline = *baselinePtr;

  Text::Controller::Impl&    impl                = Text::Controller::Impl::GetImplementation(*controller.Get());
  Text::VisualModel&         source              = *impl.mModel->mVisualModel;
  const Text::LineRun&       line                = source.mLines[baseline.ellipsisLineIndex];
  const Text::CharacterIndex retainedEnd         = GetRetainedCharacterEnd(baseline);
  const Text::GlyphIndex     removedGlyph        = source.mCharactersToGlyph[retainedEnd];
  const float                removedPen          = source.mGlyphPositions[removedGlyph].x - source.mGlyphs[removedGlyph].xBearing;
  const float                baselineEllipsisPen = baseline.lineLocalGlyphPositions[baseline.ellipsisFinalGlyphIndex].x -
                                    baseline.glyphs[baseline.ellipsisFinalGlyphIndex].xBearing;

  Text::GlyphIndex       partnerGlyph = Text::FinalElisionResult::INVALID_GLYPH_INDEX;
  float                  partnerPen   = removedPen;
  float                  greatestDistance{0.0f};
  const Text::GlyphIndex lineEnd = line.glyphRun.glyphIndex + line.glyphRun.numberOfGlyphs;
  for(Text::GlyphIndex glyph = line.glyphRun.glyphIndex; glyph < lineEnd; ++glyph)
  {
    if(glyph == removedGlyph || glyph >= source.mCharactersPerGlyph.Count() ||
       source.mCharactersPerGlyph[glyph] != 1u ||
       glyph >= baseline.sourceToFinalGlyphIndices.Count() ||
       baseline.sourceToFinalGlyphIndices[glyph] == Text::FinalElisionResult::INVALID_GLYPH_INDEX)
    {
      continue;
    }
    const float pen      = source.mGlyphPositions[glyph].x - source.mGlyphs[glyph].xBearing;
    const float distance = std::fabs(pen - removedPen);
    if(distance > greatestDistance)
    {
      greatestDistance = distance;
      partnerGlyph     = glyph;
      partnerPen       = pen;
    }
  }
  DALI_TEST_CHECK(partnerGlyph < source.mGlyphs.Count());
  DALI_TEST_CHECK(greatestDistance > 0.01f);

  source.mGlyphPositions[removedGlyph].x = partnerPen + source.mGlyphs[removedGlyph].xBearing;
  source.mGlyphPositions[partnerGlyph].x = removedPen + source.mGlyphs[partnerGlyph].xBearing;

  Text::FinalElisionResult reordered;
  DALI_TEST_CHECK(Text::ResolveEndEllipsis(*impl.mModel,
                                           Size(97.0f, 44.0f),
                                           impl.GetFontClient(),
                                           reordered));
  Text::FinalizeEndEllipsisGeometry(*impl.mModel,
                                    Size(97.0f, 44.0f),
                                    LayoutDirection::LEFT_TO_RIGHT,
                                    true,
                                    impl.mLayoutEngine,
                                    reordered);
  CheckEndReplaceContract(controller, reordered, 97.0f);
  DALI_TEST_EQUALS(GetRetainedCharacterEnd(reordered), retainedEnd, TEST_LOCATION);
  const float reorderedEllipsisPen = reordered.lineLocalGlyphPositions[reordered.ellipsisFinalGlyphIndex].x -
                                     reordered.glyphs[reordered.ellipsisFinalGlyphIndex].xBearing;
  DALI_TEST_CHECK(std::fabs(reorderedEllipsisPen - baselineEllipsisPen) > 0.01f);

  END_TEST;
}

int UtcDaliEndEllipsisAlignmentAndWidthBoundaryP(void)
{
  UiTestApplication application;

  struct Case
  {
    const char* text;
    float       characterSpacing;
  };
  const Case cases[] = {
    {"LTR office cafe\xCC\x81 tail sequence", 1.5f},
    {"עברית العربية 123 English tail", -0.5f},
  };
  const Text::Alignment alignments[] = {
    Text::Alignment::START,
    Text::Alignment::CENTER,
    Text::Alignment::END,
  };
  constexpr float width = 120.0f;

  for(const Case& testCase : cases)
  {
    for(Text::Alignment alignment : alignments)
    {
      Text::ControllerPtr controller = Text::Controller::New();
      controller->SetText(testCase.text);
      controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
      controller->SetMultiLineEnabled(false);
      controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::CONTENTS);
      controller->SetCharacterSpacing(testCase.characterSpacing);
      controller->SetTextElideEnabled(true);
      controller->SetHorizontalAlignment(alignment);
      controller->Relayout(Size(width, 44.0f));

      const Text::FinalElisionResult* final = controller->GetFinalElisionResult();
      DALI_TEST_CHECK(final);
      CheckGeneratedEllipsis(*final, width);
      DALI_TEST_EQUALS(final->lines.Count(), 1u, TEST_LOCATION);
      const Text::LineRun& line = final->lines[0u];

      const bool lineIsRtl      = line.direction;
      float      expectedOffset = 0.0f;
      if(alignment == Text::Alignment::START)
      {
        expectedOffset = lineIsRtl ? width - (line.width + line.extraLength) : 0.0f;
      }
      else if(alignment == Text::Alignment::CENTER)
      {
        expectedOffset = std::floor(0.5f * (width - line.width) - (lineIsRtl ? line.extraLength : 0.0f));
      }
      else
      {
        expectedOffset = lineIsRtl ? -line.extraLength : width - line.width;
      }
      DALI_TEST_EQUALS(line.alignmentOffset,
                       expectedOffset,
                       Math::MACHINE_EPSILON_1000,
                       TEST_LOCATION);

      for(Text::GlyphIndex glyph = 0u; glyph < final->glyphs.Count(); ++glyph)
      {
        DALI_TEST_EQUALS(final->viewGlyphPositions[glyph].x - final->lineLocalGlyphPositions[glyph].x,
                         expectedOffset,
                         Math::MACHINE_EPSILON_1000,
                         TEST_LOCATION);
      }
      DALI_TEST_EQUALS(final->finalToSourceGlyphIndices[final->ellipsisFinalGlyphIndex],
                       Text::FinalElisionResult::INVALID_GLYPH_INDEX,
                       TEST_LOCATION);
    }
  }

  END_TEST;
}

int UtcDaliEndEllipsisFinalStyleDomainP(void)
{
  UiTestApplication application;

  const std::string       plainText       = "Styled END ellipsis keeps authored color ownership";
  const uint32_t          plainTextLength = static_cast<uint32_t>(plainText.size());
  Text::StyledTextBuilder builder         = Text::StyledTextBuilder::New(Dali::String(plainText.c_str()));
  DALI_TEST_CHECK(builder.SetSpan(Text::ForegroundColorSpan::New(Dali::Ui::UiColor(Color::RED)),
                                  0u,
                                  16u));
  DALI_TEST_CHECK(builder.SetSpan(Text::ForegroundColorSpan::New(Dali::Ui::UiColor(Color::BLUE)),
                                  16u,
                                  plainTextLength));
  Text::Underline underline;
  underline.SetColor(Dali::Ui::UiColor(Color::GREEN));
  underline.SetThickness(2.0f);
  DALI_TEST_CHECK(builder.SetSpan(Text::UnderlineSpan::New(underline), 16u, plainTextLength));
  DALI_TEST_CHECK(builder.SetSpan(Text::BackgroundColorSpan::New(Dali::Ui::UiColor(Color::YELLOW)),
                                  16u,
                                  plainTextLength));

  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetStyledText(builder.Build());
  controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(false);
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(130.0f, 44.0f));

  Text::Controller::Impl&         impl   = Text::Controller::Impl::GetImplementation(*controller.Get());
  const Text::VisualModel&        source = *impl.mModel->mVisualModel;
  const Text::FinalElisionResult* final  = controller->GetFinalElisionResult();
  DALI_TEST_CHECK(final);
  CheckGeneratedEllipsis(*final, 130.0f);
  DALI_TEST_EQUALS(final->colorIndices.Count(), final->glyphs.Count(), TEST_LOCATION);
  DALI_TEST_EQUALS(final->backgroundColorIndices.Count(), final->glyphs.Count(), TEST_LOCATION);
  DALI_TEST_EQUALS(final->finalToStyleGlyphIndices.Count(), final->glyphs.Count(), TEST_LOCATION);
  for(Text::GlyphIndex glyph = 0u; glyph < final->glyphs.Count(); ++glyph)
  {
    const Text::GlyphIndex styleGlyph = final->finalToStyleGlyphIndices[glyph];
    DALI_TEST_CHECK(styleGlyph < source.mGlyphs.Count());
    DALI_TEST_EQUALS(final->colorIndices[glyph], source.mColorIndices[styleGlyph], TEST_LOCATION);
    DALI_TEST_EQUALS(final->backgroundColorIndices[glyph],
                     source.mBackgroundColorIndices[styleGlyph],
                     TEST_LOCATION);
  }
  DALI_TEST_EQUALS(final->finalToSourceGlyphIndices[final->ellipsisFinalGlyphIndex],
                   Text::FinalElisionResult::INVALID_GLYPH_INDEX,
                   TEST_LOCATION);
  const Text::GlyphIndex ellipsisStyleGlyph = final->finalToStyleGlyphIndices[final->ellipsisFinalGlyphIndex];
  DALI_TEST_CHECK(ellipsisStyleGlyph < source.mGlyphs.Count());

  // The retained prefix ends in the RED run, while the source layout's END
  // insertion boundary is in the first removed BLUE run. END keeps
  // that established insertion-point inheritance for every style consumer.
  const Text::CharacterIndex retainedEnd = final->lines[final->ellipsisLineIndex].characterRun.characterIndex +
                                           final->lines[final->ellipsisLineIndex].characterRun.numberOfCharacters;
  const Text::CharacterIndex ellipsisStyleCharacter = source.mGlyphsToCharacters[ellipsisStyleGlyph];
  DALI_TEST_CHECK(retainedEnd <= 16u);
  DALI_TEST_CHECK(ellipsisStyleCharacter >= 16u);
  DALI_TEST_EQUALS(final->colorIndices[final->ellipsisFinalGlyphIndex],
                   source.mColorIndices[ellipsisStyleGlyph],
                   TEST_LOCATION);
  DALI_TEST_EQUALS(final->backgroundColorIndices[final->ellipsisFinalGlyphIndex],
                   source.mBackgroundColorIndices[ellipsisStyleGlyph],
                   TEST_LOCATION);
  Vector<Text::UnderlinedGlyphRun>::ConstIterator underlineRun = source.mUnderlineRuns.End();
  DALI_TEST_CHECK(Text::IsGlyphUnderlined(ellipsisStyleGlyph, source.mUnderlineRuns, underlineRun));

  Text::TypesetterPtr typesetter = Text::Typesetter::New(controller->GetRenderTextModel());
  typesetter->SetFinalElisionResult(final);
  const Text::GlyphIndex* consumerStyleMap = typesetter->GetViewModel()->GetFinalGlyphStyleSourceIndices();
  DALI_TEST_CHECK(consumerStyleMap);
  DALI_TEST_EQUALS(consumerStyleMap[final->ellipsisFinalGlyphIndex], ellipsisStyleGlyph, TEST_LOCATION);
  const PixelData overlayPixels = typesetter->Render(Size(130.0f, 44.0f),
                                                     final->lines[0u].direction
                                                       ? Text::Direction::RIGHT_TO_LEFT
                                                       : Text::Direction::LEFT_TO_RIGHT,
                                                     Text::Typesetter::RENDER_OVERLAY_STYLE,
                                                     false,
                                                     Pixel::RGBA8888);
  DALI_TEST_CHECK(overlayPixels);
  if(retainedEnd > 0u)
  {
    const Text::GlyphIndex retainedStyleGlyph = source.mCharactersToGlyph[retainedEnd - 1u];
    DALI_TEST_CHECK(retainedStyleGlyph < source.mColorIndices.Count());
    DALI_TEST_CHECK(source.mColorIndices[retainedStyleGlyph] != source.mColorIndices[ellipsisStyleGlyph]);
  }

  END_TEST;
}

int UtcDaliEndEllipsisSourceImmutableAndStateP(void)
{
  UiTestApplication application;

  constexpr float     WIDTH      = 132.0f;
  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetText("Immutable source geometry العربية office cafe\xCC\x81 trailing text");
  controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(false);
  controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::CONTENTS);
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(WIDTH, 44.0f));

  Text::Controller::Impl&          impl       = Text::Controller::Impl::GetImplementation(*controller.Get());
  const Text::VisualModel&         source     = *impl.mModel->mVisualModel;
  const VisualGeometrySnapshot     before     = SnapshotVisualGeometry(source);
  const Text::Layout::Engine::Type modeBefore = impl.mLayoutEngine.GetLayout();
  Text::FinalElisionResult         resolved;
  DALI_TEST_CHECK(Text::ResolveEndEllipsis(*impl.mModel,
                                           Size(WIDTH, 44.0f),
                                           impl.GetFontClient(),
                                           resolved));
  DALI_TEST_CHECK(IsSameVisualGeometry(before, source));
  DALI_TEST_EQUALS(impl.mLayoutEngine.GetLayout(), modeBefore, TEST_LOCATION);

  Text::BoundedParagraphRun boundedParagraph;
  boundedParagraph.characterRun               = {0u, static_cast<Text::Length>(impl.mModel->mLogicalModel->mText.Count())};
  boundedParagraph.horizontalAlignment        = Text::Alignment::CENTER;
  boundedParagraph.horizontalAlignmentDefined = true;
  impl.mModel->mLogicalModel->mBoundedParagraphRuns.PushBack(boundedParagraph);
  Text::FinalizeEndEllipsisGeometry(*impl.mModel,
                                    Size(WIDTH, 44.0f),
                                    LayoutDirection::LEFT_TO_RIGHT,
                                    false,
                                    impl.mLayoutEngine,
                                    resolved);
  DALI_TEST_CHECK(IsSameVisualGeometry(before, source));
  DALI_TEST_CHECK(resolved.HasAuthoritativeLayout());
  DALI_TEST_CHECK(HasGeneratedEllipsis(resolved));
  DALI_TEST_CHECK(resolved.layoutSize.height > 0.0f);
  const Text::LineRun& boundedFinalLine      = resolved.lines[resolved.ellipsisLineIndex];
  const float          expectedBoundedOffset = std::floor(0.5f * (WIDTH - boundedFinalLine.width) -
                                                          (boundedFinalLine.direction ? boundedFinalLine.extraLength : 0.0f));
  DALI_TEST_EQUALS(boundedFinalLine.alignmentOffset,
                   expectedBoundedOffset,
                   Math::MACHINE_EPSILON_1000,
                   TEST_LOCATION);
  DALI_TEST_EQUALS(resolved.glyphs.Count(), resolved.lineLocalGlyphPositions.Count(), TEST_LOCATION);
  DALI_TEST_EQUALS(resolved.glyphs.Count(), resolved.viewGlyphPositions.Count(), TEST_LOCATION);
  DALI_TEST_EQUALS(resolved.glyphs.Count(), resolved.finalToSourceGlyphIndices.Count(), TEST_LOCATION);
  DALI_TEST_EQUALS(resolved.glyphs.Count(), resolved.finalToStyleGlyphIndices.Count(), TEST_LOCATION);

  END_TEST;
}

int UtcDaliEndEllipsisAppendContractP(void)
{
  UiTestApplication application;

  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetText(
    "first visible line with horizontal slack\n"
    "second line\nthird line\nfourth line\nfifth line\nsixth line\n"
    "seventh line\neighth line\nninth line\ntenth line");
  controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(true);
  controller->SetLineWrapMode(Text::LineWrapMode::WORD);
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(800.0f, 24.0f), LayoutDirection::LEFT_TO_RIGHT);

  const Text::FinalElisionResult* final = controller->GetFinalElisionResult();
  DALI_TEST_CHECK(final);
  CheckGeneratedEllipsis(*final, 800.0f);
  Text::Controller::Impl&    impl           = Text::Controller::Impl::GetImplementation(*controller.Get());
  const Text::VisualModel&   source         = *impl.mModel->mVisualModel;
  const Text::LineRun&       sourceLine     = source.mLines[final->ellipsisLineIndex];
  const Text::LogicalModel&  logical        = *impl.mModel->mLogicalModel;
  const Text::CharacterIndex representedEnd = std::min<Text::CharacterIndex>(
    sourceLine.characterRun.characterIndex + sourceLine.characterRun.numberOfCharacters,
    static_cast<Text::CharacterIndex>(logical.mText.Count()));
  Text::CharacterIndex semanticEnd = sourceLine.characterRun.characterIndex;
  while(semanticEnd < representedEnd && !TextAbstraction::IsNewParagraph(logical.mText[semanticEnd]))
  {
    ++semanticEnd;
  }
  DALI_TEST_CHECK(semanticEnd < logical.mText.Count());

  const Text::GlyphIndex sourceLineEnd = sourceLine.glyphRun.glyphIndex + sourceLine.glyphRun.numberOfGlyphs;
  for(Text::GlyphIndex sourceGlyph = sourceLine.glyphRun.glyphIndex;
      sourceGlyph < sourceLineEnd;
      ++sourceGlyph)
  {
    if(source.mGlyphsToCharacters[sourceGlyph] >= semanticEnd)
    {
      continue;
    }
    DALI_TEST_CHECK(sourceGlyph < final->sourceToFinalGlyphIndices.Count());
    DALI_TEST_CHECK(final->sourceToFinalGlyphIndices[sourceGlyph] !=
                    Text::FinalElisionResult::INVALID_GLYPH_INDEX);
  }
  DALI_TEST_EQUALS(GetRetainedCharacterEnd(*final), semanticEnd, TEST_LOCATION);

  END_TEST;
}

int UtcDaliEndEllipsisHistoricalMixedLineMembershipP(void)
{
  UiTestApplication application;

  const char* text =
    "Character reveal keeps office ligatures and cafe\xCC\x81 combining sequences atomic.\n"
    "한국어 순차 표시와 한글 자모를 확인합니다.\n"
    "العربية تكشف الكلمات — mixed עברית 123.\n"
    "Emoji: 👩‍💻 👍🏽 👨‍👩‍👧‍👦";

  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetText(text);
  controller->SetDefaultFontSize(28.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(true);
  controller->SetLineWrapMode(Text::LineWrapMode::WORD);
  controller->SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(206.0f, 96.0f), LayoutDirection::RIGHT_TO_LEFT);

  const Text::Controller::Impl&   impl  = Text::Controller::Impl::GetImplementation(*controller.Get());
  const Text::FinalElisionResult* final = controller->GetFinalElisionResult();
  DALI_TEST_CHECK(final);
  CheckGeneratedEllipsis(*final, 206.0f);
  const Text::LineRun&       finalLine   = final->lines[final->ellipsisLineIndex];
  const Text::CharacterIndex retainedEnd = finalLine.characterRun.characterIndex +
                                           finalLine.characterRun.numberOfCharacters;

  const Text::VisualModel& source = *impl.mModel->mVisualModel;
  for(Text::GlyphIndex finalGlyph = finalLine.glyphRun.glyphIndex;
      finalGlyph < finalLine.glyphRun.glyphIndex + finalLine.glyphRun.numberOfGlyphs;
      ++finalGlyph)
  {
    if(finalGlyph == final->ellipsisFinalGlyphIndex)
    {
      continue;
    }
    const Text::GlyphIndex sourceGlyph = final->finalToSourceGlyphIndices[finalGlyph];
    DALI_TEST_CHECK(sourceGlyph < source.mGlyphs.Count());
    DALI_TEST_CHECK(source.mGlyphsToCharacters[sourceGlyph] < retainedEnd);
  }

  END_TEST;
}

int UtcDaliEndEllipsisLifecycleP(void)
{
  UiTestApplication application;

  constexpr float         ACTIVE_WIDTH   = 112.0f;
  constexpr float         CONTROL_HEIGHT = 44.0f;
  const std::string       longText       = "Lifecycle updates must never retain stale END ellipsis geometry";
  Text::ControllerPtr     controller     = MakeEndController(longText, ACTIVE_WIDTH, CONTROL_HEIGHT);
  Text::Controller::Impl& impl           = Text::Controller::Impl::GetImplementation(*controller.Get());
  LayoutDirection::Type   direction      = LayoutDirection::LEFT_TO_RIGHT;

  const Text::FinalElisionResult* initial = controller->GetFinalElisionResult();
  DALI_TEST_CHECK(initial);
  CheckGeneratedEllipsis(*initial, ACTIVE_WIDTH);
  const float initialAlignment = initial->lines[initial->ellipsisLineIndex].alignmentOffset;

  // Horizontal alignment must produce a valid END ellipsis result with
  // updated final-domain placement.
  controller->SetHorizontalAlignment(Text::Alignment::END);
  DALI_TEST_CHECK(controller->GetFinalElisionResult());
  controller->Relayout(Size(ACTIVE_WIDTH, CONTROL_HEIGHT));
  const Text::FinalElisionResult* aligned = controller->GetFinalElisionResult();
  DALI_TEST_CHECK(aligned);
  CheckGeneratedEllipsis(*aligned, ACTIVE_WIDTH);
  DALI_TEST_CHECK(aligned->lines[aligned->ellipsisLineIndex].alignmentOffset > initialAlignment);

  controller->Relayout(Size(800.0f, CONTROL_HEIGHT));
  DALI_TEST_CHECK(controller->GetFinalElisionResult() == nullptr);

  controller->Relayout(Size(ACTIVE_WIDTH, CONTROL_HEIGHT));
  const auto checkInvalidation = [&](const auto& change)
  {
    DALI_TEST_CHECK(controller->GetFinalElisionResult());
    change();
    DALI_TEST_CHECK(controller->GetFinalElisionResult() == nullptr);
    controller->Relayout(Size(ACTIVE_WIDTH, CONTROL_HEIGHT), direction);
    DALI_TEST_CHECK(controller->GetFinalElisionResult());
  };
  checkInvalidation([&]
  { controller->SetCharacterSpacing(1.0f); });
  checkInvalidation([&]
  { controller->SetDefaultFontSize(19.0f, Text::Controller::PIXEL_SIZE); });
  checkInvalidation([&]
  { impl.ClearFontData(); });
  checkInvalidation([&]
  {
    direction = LayoutDirection::RIGHT_TO_LEFT;
    controller->SetLayoutDirection(direction);
  });
  checkInvalidation([&]
  { controller->SetLineWrapMode(Text::LineWrapMode::CHARACTER); });
  checkInvalidation([&]
  {
    controller->SetMultiLineEnabled(true);
    controller->SetMultiLineEnabled(false);
  });
  checkInvalidation([&]
  {
    controller->SetMarqueeEnabled(true);
    controller->SetMarqueeEnabled(false);
  });
  checkInvalidation([&]
  {
    controller->SetText("A different long source also invalidates final ownership immediately");
  });

  DALI_TEST_CHECK(controller->GetFinalElisionResult());
  controller->SetTextElideEnabled(false);
  DALI_TEST_CHECK(controller->GetFinalElisionResult() == nullptr);
  DALI_TEST_EQUALS(controller->GetView().GetNumberOfGlyphs(),
                   impl.mModel->mVisualModel->mGlyphs.Count(),
                   TEST_LOCATION);

  // Reusing one async loader must produce the same inactive output as a fresh
  // loader after an active END render.
  Text::AsyncTextParameters activeParameters =
    MakeAsyncEndParameters(longText, ACTIVE_WIDTH, CONTROL_HEIGHT);
  Text::AsyncTextLoader           reusedLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo activeInfo =
    reusedLoader.RenderText(activeParameters, false, Size::ZERO);
  DALI_TEST_CHECK(activeInfo.lineCount > 0);

  Text::AsyncTextParameters inactiveParameters =
    MakeAsyncEndParameters("Short", 400.0f, CONTROL_HEIGHT);
  const Text::AsyncTextRenderInfo reusedInactive =
    reusedLoader.RenderText(inactiveParameters, false, Size::ZERO);
  Text::AsyncTextLoader           freshLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo freshInactive =
    freshLoader.RenderText(inactiveParameters, false, Size::ZERO);
  DALI_TEST_EQUALS(reusedInactive.lineCount, freshInactive.lineCount, TEST_LOCATION);
  DALI_TEST_EQUALS(reusedInactive.size, freshInactive.size, TEST_LOCATION);
  DALI_TEST_CHECK(HaveSamePixels(reusedInactive.textPixelData, freshInactive.textPixelData));

  // One Controller must switch final-result ownership cleanly across
  // non-replacement END -> ImageSpan END -> non-replacement END.
  constexpr float   OWNERSHIP_WIDTH = 112.0f;
  const std::string ownershipText =
    "Ownership transitions keep one final END producer across replacement updates";
  Text::ControllerPtr ownershipController =
    MakeEndController(ownershipText, OWNERSHIP_WIDTH, CONTROL_HEIGHT);
  Text::Controller::Impl& ownershipImpl =
    Text::Controller::Impl::GetImplementation(*ownershipController.Get());

  DALI_TEST_CHECK(!ownershipController->HasValidReplacementSource());
  const Text::FinalElisionResult* plainFinal = ownershipController->GetFinalElisionResult();
  DALI_TEST_CHECK(plainFinal);
  CheckGeneratedEllipsis(*plainFinal, OWNERSHIP_WIDTH);
  CheckViewGlyphAccess(ownershipController, *plainFinal);

  Text::StyledTextBuilder imageBuilder = Text::StyledTextBuilder::New(Dali::String(ownershipText.c_str()));
  DALI_TEST_CHECK(imageBuilder.SetSpan(
    Text::ImageSpan::New(Text::ImageAttributes("unused-ellipsis-lifecycle.png", Vector2(40.0f, 30.0f))),
    10u,
    21u));
  ownershipController->SetStyledText(imageBuilder.Build());
  ownershipController->Relayout(Size(OWNERSHIP_WIDTH, CONTROL_HEIGHT));

  DALI_TEST_CHECK(ownershipController->HasValidReplacementSource());
  const Text::ReplacementRenderState& replacementState = ownershipImpl.GetReplacementRenderState();
  DALI_TEST_CHECK(replacementState.processingModel);
  DALI_TEST_EQUALS(replacementState.placements.Count(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(replacementState.placements[0u].visible != replacementState.placements[0u].elided);
  const Text::FinalElisionResult* replacementFinal = ownershipController->GetFinalElisionResult();
  DALI_TEST_CHECK(replacementFinal == &replacementState.finalElision);
  DALI_TEST_CHECK(replacementFinal->resolved);
  DALI_TEST_CHECK(replacementFinal->textElided);
  DALI_TEST_CHECK(replacementFinal->applied);
  DALI_TEST_EQUALS(replacementFinal->ellipsisUnitCount, 1u, TEST_LOCATION);
  CheckViewGlyphAccess(ownershipController, *replacementFinal);

  ownershipController->SetText(ownershipText);
  ownershipController->Relayout(Size(OWNERSHIP_WIDTH, CONTROL_HEIGHT));
  DALI_TEST_CHECK(!ownershipController->HasValidReplacementSource());
  DALI_TEST_CHECK(!ownershipImpl.mReplacementData);
  const Text::FinalElisionResult* restoredPlainFinal = ownershipController->GetFinalElisionResult();
  DALI_TEST_CHECK(restoredPlainFinal);
  CheckGeneratedEllipsis(*restoredPlainFinal, OWNERSHIP_WIDTH);
  CheckViewGlyphAccess(ownershipController, *restoredPlainFinal);

  END_TEST;
}

int UtcDaliEndEllipsisMetamorphicLayoutP(void)
{
  UiTestApplication application;

  const char* text           = "prefix العربية 123 mixed עברית office cafe\xCC\x81 trailing sequence";
  auto        makeController = [&]()
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText(text);
    controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(false);
    controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::CONTENTS);
    controller->SetTextElideEnabled(true);
    return controller;
  };

  auto compare = [](const Text::FinalElisionResult& lhs, const Text::FinalElisionResult& rhs)
  {
    CheckSameFinalOutput(lhs, rhs);
  };

  Text::ControllerPtr persistent = makeController();
  persistent->Relayout(Size(96.0f, 44.0f));
  const Text::FinalElisionResult first = *persistent->GetFinalElisionResult();
  persistent->Relayout(Size(128.0f, 44.0f));
  const Text::FinalElisionResult resized = *persistent->GetFinalElisionResult();
  persistent->Relayout(Size(128.0f, 44.0f));
  compare(resized, *persistent->GetFinalElisionResult());

  Text::ControllerPtr fresh = makeController();
  fresh->Relayout(Size(128.0f, 44.0f));
  compare(resized, *fresh->GetFinalElisionResult());

  Text::CharacterIndex previousRetainedEnd = first.lines[first.ellipsisLineIndex].characterRun.characterIndex +
                                             first.lines[first.ellipsisLineIndex].characterRun.numberOfCharacters;
  for(float width : {104.0f, 112.0f, 120.0f, 128.0f, 136.0f})
  {
    Text::ControllerPtr probe = makeController();
    probe->Relayout(Size(width, 44.0f));
    const Text::FinalElisionResult* final = probe->GetFinalElisionResult();
    DALI_TEST_CHECK(final);
    CheckGeneratedEllipsis(*final, width);
    const Text::LineRun&       line        = final->lines[final->ellipsisLineIndex];
    const Text::CharacterIndex retainedEnd = line.characterRun.characterIndex + line.characterRun.numberOfCharacters;
    DALI_TEST_CHECK(retainedEnd >= previousRetainedEnd);
    previousRetainedEnd = retainedEnd;
  }

  END_TEST;
}

int UtcDaliEndEllipsisMaximalWidthUtilizationP(void)
{
  UiTestApplication application;
  struct Probe
  {
    const char*                 text;
    float                       width;
    Dali::LayoutDirection::Type direction;
    Text::CharacterIndex        expectedRetainedEnd;
    float                       expectedFinalWidth;
  };
  const Probe probes[] = {
    {"The quick brown fox jumps over the lazy dog and keeps going",
     303.0f,
     LayoutDirection::LEFT_TO_RIGHT,
     39u,
     300.0f},
    {"עברית חושפת מילים וממשיכה לאורך השורה לבדיקה",
     250.0f,
     LayoutDirection::RIGHT_TO_LEFT,
     32u,
     247.5f},
  };
  for(const Probe& probe : probes)
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText(probe.text);
    controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(false);
    controller->SetLayoutDirection(probe.direction);
    controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
    controller->SetTextElideEnabled(true);
    controller->Relayout(Size(probe.width, 44.0f), probe.direction);
    const Text::FinalElisionResult* final = controller->GetFinalElisionResult();
    DALI_TEST_CHECK(final);
    CheckEndReplaceContract(controller, *final, probe.width);
    DALI_TEST_EQUALS(GetRetainedCharacterEnd(*final), probe.expectedRetainedEnd, TEST_LOCATION);
    DALI_TEST_EQUALS(final->lines[final->ellipsisLineIndex].width,
                     probe.expectedFinalWidth,
                     0.01f,
                     TEST_LOCATION);
  }
  END_TEST;
}

int UtcDaliMaximumLinesControllerLayoutP(void)
{
  UiTestApplication application;
  const std::string fiveLines = "A\nB\nC\nD\nE";

  auto makeController = [&](Text::Length                 maximumNumberOfLines,
                            bool                         ellipsis,
                            const std::string&           text = std::string(),
                            bool                         setMaximumNumberOfLines = true)
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText(text.empty() ? fiveLines : text);
    controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(true);
    controller->SetLineWrapMode(Text::LineWrapMode::WORD);
    controller->SetTextElideEnabled(ellipsis);
    if(setMaximumNumberOfLines)
    {
      controller->SetMaximumNumberOfLines(static_cast<int>(maximumNumberOfLines));
    }
    controller->Relayout(Size(500.0f, 500.0f));
    return controller;
  };

  Text::ControllerPtr normalized = Text::Controller::New();
  DALI_TEST_EQUALS(normalized->GetMaximumNumberOfLines(), Text::MAXIMUM_LINES_UNLIMITED, TEST_LOCATION);
  DALI_TEST_EQUALS(normalized->GetMaximumNumberOfLinesRevision(), 0u, TEST_LOCATION);
  normalized->SetMaximumNumberOfLines(-5);
  DALI_TEST_EQUALS(normalized->GetMaximumNumberOfLines(), Text::MAXIMUM_LINES_UNLIMITED, TEST_LOCATION);
  DALI_TEST_EQUALS(normalized->GetMaximumNumberOfLinesRevision(), 0u, TEST_LOCATION);
  normalized->SetMaximumNumberOfLines(3);
  DALI_TEST_EQUALS(normalized->GetMaximumNumberOfLines(), 3, TEST_LOCATION);
  DALI_TEST_EQUALS(normalized->GetMaximumNumberOfLinesRevision(), 1u, TEST_LOCATION);
  normalized->SetMaximumNumberOfLines(3);
  DALI_TEST_EQUALS(normalized->GetMaximumNumberOfLinesRevision(), 1u, TEST_LOCATION);

  Text::ControllerPtr defaultUnlimited = makeController(Text::MAXIMUM_LINES_UNLIMITED,
                                                                   false,
                                                                   std::string(),
                                                                   false);
  Text::ControllerPtr explicitUnlimited = makeController(Text::MAXIMUM_LINES_UNLIMITED,
                                                                   false);
  const Text::Controller::Impl& defaultImpl =
    Text::Controller::Impl::GetImplementation(*defaultUnlimited.Get());
  const Text::Controller::Impl& explicitImpl =
    Text::Controller::Impl::GetImplementation(*explicitUnlimited.Get());
  const VisualGeometrySnapshot defaultGeometry = SnapshotVisualGeometry(*defaultImpl.mModel->mVisualModel);
  DALI_TEST_CHECK(IsSameVisualLayoutGeometry(defaultGeometry, *explicitImpl.mModel->mVisualModel));
  DALI_TEST_CHECK(defaultUnlimited->GetFinalElisionResult() == nullptr);
  DALI_TEST_CHECK(explicitUnlimited->GetFinalElisionResult() == nullptr);
  DALI_TEST_EQUALS(defaultUnlimited->GetRenderTextModel()->GetNumberOfLines(), 5, TEST_LOCATION);
  DALI_TEST_EQUALS(explicitUnlimited->GetRenderTextModel()->GetNumberOfLines(), 5, TEST_LOCATION);
  explicitUnlimited->SetMaximumNumberOfLines(Text::MAXIMUM_LINES_UNLIMITED);
  DALI_TEST_EQUALS(explicitUnlimited->Relayout(Size(500.0f, 500.0f)),
                   Text::Controller::NONE_UPDATED,
                   TEST_LOCATION);
  DALI_TEST_CHECK(IsSameVisualLayoutGeometry(defaultGeometry, *explicitImpl.mModel->mVisualModel));

  Text::ControllerPtr           clip     = makeController(3u, false);
  const Text::Controller::Impl& clipImpl = Text::Controller::Impl::GetImplementation(*clip.Get());
  DALI_TEST_EQUALS(clip->GetRenderTextModel()->GetNumberOfLines(), 3, TEST_LOCATION);
  for(const Text::LineRun& line : clipImpl.mModel->mVisualModel->mLines)
  {
    DALI_TEST_CHECK(!line.ellipsis);
  }
  DALI_TEST_EQUALS(clip->GetLineCount(500.0f), 3, TEST_LOCATION);
  clip->Relayout(Size(500.0f, 500.0f));
  DALI_TEST_EQUALS(clip->GetRenderTextModel()->GetNumberOfLines(), 3, TEST_LOCATION);
  DALI_TEST_EQUALS(clip->Relayout(Size(500.0f, 500.0f)), Text::Controller::NONE_UPDATED, TEST_LOCATION);
  clip->SetMaximumNumberOfLines(3);
  DALI_TEST_EQUALS(clip->Relayout(Size(500.0f, 500.0f)), Text::Controller::NONE_UPDATED, TEST_LOCATION);

  struct GeometryCase
  {
    const char*                 fullText;
    const char*                 visibleText;
    Dali::LayoutDirection::Type layoutDirection;
  };
  const GeometryCase geometryCases[] = {
    {"A\nB\nC\nD\nE", "A\nB\nC", Dali::LayoutDirection::LEFT_TO_RIGHT},
    {"\xD7\x90\n\xD7\x91\n\xD7\x92\n\xD7\x93\n\xD7\x94",
     "\xD7\x90\n\xD7\x91\n\xD7\x92",
     Dali::LayoutDirection::RIGHT_TO_LEFT},
  };
  for(const GeometryCase& geometryCase : geometryCases)
  {
    for(Text::Alignment alignment : {Text::Alignment::START, Text::Alignment::CENTER, Text::Alignment::END})
    {
      auto makeGeometryController = [&](const char* text, int maximumNumberOfLines)
      {
        Text::ControllerPtr controller = Text::Controller::New();
        controller->SetText(text);
        controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
        controller->SetMultiLineEnabled(true);
        controller->SetTextElideEnabled(false);
        controller->SetHorizontalAlignment(alignment);
        controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
        controller->SetMaximumNumberOfLines(maximumNumberOfLines);
        controller->Relayout(Size(500.0f, 500.0f), geometryCase.layoutDirection);
        return controller;
      };

      Text::ControllerPtr cappedGeometry = makeGeometryController(geometryCase.fullText, 3);
      Text::ControllerPtr referenceGeometry =
        makeGeometryController(geometryCase.visibleText, Text::MAXIMUM_LINES_UNLIMITED);
      const Text::VisualModel& cappedVisual =
        *Text::Controller::Impl::GetImplementation(*cappedGeometry.Get()).mModel->mVisualModel;
      const Text::VisualModel& referenceVisual =
        *Text::Controller::Impl::GetImplementation(*referenceGeometry.Get()).mModel->mVisualModel;

      DALI_TEST_EQUALS(cappedVisual.GetLayoutSize(), referenceVisual.GetLayoutSize(), 0.01f, TEST_LOCATION);
      DALI_TEST_EQUALS(cappedVisual.mLines.Count(), referenceVisual.mLines.Count(), TEST_LOCATION);
      for(Text::LineIndex lineIndex = 0u; lineIndex < referenceVisual.mLines.Count(); ++lineIndex)
      {
        const Text::LineRun& cappedLine    = cappedVisual.mLines[lineIndex];
        const Text::LineRun& referenceLine = referenceVisual.mLines[lineIndex];
        DALI_TEST_EQUALS(cappedLine.width, referenceLine.width, 0.01f, TEST_LOCATION);
        DALI_TEST_EQUALS(cappedLine.alignmentOffset, referenceLine.alignmentOffset, 0.01f, TEST_LOCATION);
        DALI_TEST_EQUALS(cappedLine.direction, referenceLine.direction, TEST_LOCATION);
      }

      const Text::LineRun& referenceLastLine = referenceVisual.mLines.Back();
      const Text::GlyphIndex retainedGlyphEnd =
        referenceLastLine.glyphRun.glyphIndex + referenceLastLine.glyphRun.numberOfGlyphs;
      for(Text::GlyphIndex glyphIndex = 0u; glyphIndex < retainedGlyphEnd; ++glyphIndex)
      {
        DALI_TEST_EQUALS(cappedVisual.mGlyphPositions[glyphIndex],
                         referenceVisual.mGlyphPositions[glyphIndex],
                         0.01f,
                         TEST_LOCATION);
      }

      {
        auto makeEllipsisGeometryController = [&](int maximumNumberOfLines, float height)
        {
          Text::ControllerPtr controller = Text::Controller::New();
          controller->SetText(geometryCase.fullText);
          controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
          controller->SetMultiLineEnabled(true);
          controller->SetTextElideEnabled(true);
          controller->SetHorizontalAlignment(alignment);
          controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
          controller->SetMaximumNumberOfLines(maximumNumberOfLines);
          controller->Relayout(Size(500.0f, height), geometryCase.layoutDirection);
          return controller;
        };

        Text::ControllerPtr cappedEllipsis = makeEllipsisGeometryController(3, 500.0f);
        const Text::VisualModel& cappedEllipsisVisual =
          *Text::Controller::Impl::GetImplementation(*cappedEllipsis.Get()).mModel->mVisualModel;
        Text::ControllerPtr heightEllipsis =
          makeEllipsisGeometryController(Text::MAXIMUM_LINES_UNLIMITED, cappedEllipsisVisual.GetLayoutSize().height);
        const Text::VisualModel& heightEllipsisVisual =
          *Text::Controller::Impl::GetImplementation(*heightEllipsis.Get()).mModel->mVisualModel;
        DALI_TEST_CHECK(IsSameVisualGeometry(SnapshotVisualGeometry(cappedEllipsisVisual),
                                             heightEllipsisVisual));

        const Text::FinalElisionResult* cappedFinal = cappedEllipsis->GetFinalElisionResult();
        const Text::FinalElisionResult* heightFinal = heightEllipsis->GetFinalElisionResult();
        DALI_TEST_CHECK(cappedFinal);
        DALI_TEST_CHECK(heightFinal);
        DALI_TEST_EQUALS(cappedFinal->layoutSize, heightFinal->layoutSize, 0.01f, TEST_LOCATION);
        DALI_TEST_EQUALS(cappedFinal->lines.Count(), heightFinal->lines.Count(), TEST_LOCATION);
        DALI_TEST_EQUALS(cappedFinal->glyphs.Count(), heightFinal->glyphs.Count(), TEST_LOCATION);
        for(Text::GlyphIndex glyphIndex = 0u; glyphIndex < heightFinal->glyphs.Count(); ++glyphIndex)
        {
          DALI_TEST_EQUALS(cappedFinal->viewGlyphPositions[glyphIndex],
                           heightFinal->viewGlyphPositions[glyphIndex],
                           0.01f,
                           TEST_LOCATION);
        }
      }
    }
  }

  {
    Text::ControllerPtr           controller = makeController(3u, true);
    const Text::Controller::Impl& impl       = Text::Controller::Impl::GetImplementation(*controller.Get());
    DALI_TEST_EQUALS(controller->GetRenderTextModel()->GetNumberOfLines(), 3, TEST_LOCATION);
    DALI_TEST_CHECK(std::any_of(impl.mModel->mVisualModel->mLines.Begin(),
                                impl.mModel->mVisualModel->mLines.End(),
                                [](const Text::LineRun& line)
    { return line.ellipsis; }));

    const Text::FinalElisionResult* final = controller->GetFinalElisionResult();
    DALI_TEST_CHECK(final);
    CheckGeneratedEllipsis(*final, 500.0f);
  }

  {
    Text::ControllerPtr regular = makeController(3u, true, "A\nB\nC\nD");
    Text::ControllerPtr fourthLong =
      makeController(3u, true, "A\nB\nC\nTHIS_IS_AN_EXTREMELY_LONG_HIDDEN_FOURTH_LINE");
    Text::ControllerPtr fourthLongUnlimited = makeController(Text::MAXIMUM_LINES_UNLIMITED,
                                                                true,
                                                                "A\nB\nC\nTHIS_IS_AN_EXTREMELY_LONG_HIDDEN_FOURTH_LINE");
    const Vector3       regularNatural       = regular->GetNaturalSize();
    const Vector3       fourthLongNatural    = fourthLong->GetNaturalSize();
    const Vector3       fullNatural          = fourthLongUnlimited->GetNaturalSize();
    DALI_TEST_CHECK(std::isfinite(fourthLongNatural.width));
    DALI_TEST_CHECK(std::isfinite(fourthLongNatural.height));
    DALI_TEST_CHECK(fourthLongNatural.width <= fullNatural.width + 0.01f);
    DALI_TEST_EQUALS(fourthLongNatural.height, regularNatural.height, 0.01f, TEST_LOCATION);
    DALI_TEST_EQUALS(fourthLongNatural, regularNatural, 0.01f, TEST_LOCATION);
  }

  Text::ControllerPtr           exact     = makeController(3u, true, "A\nB\nC");
  const Text::Controller::Impl& exactImpl = Text::Controller::Impl::GetImplementation(*exact.Get());
  DALI_TEST_EQUALS(exact->GetRenderTextModel()->GetNumberOfLines(), 3, TEST_LOCATION);
  DALI_TEST_CHECK(exact->GetFinalElisionResult() == nullptr);
  DALI_TEST_CHECK(std::none_of(exactImpl.mModel->mVisualModel->mLines.Begin(),
                               exactImpl.mModel->mVisualModel->mLines.End(),
                               [](const Text::LineRun& line)
  { return line.ellipsis; }));

  // Representative complex strings retain their complete authored source while
  // the final line model is capped after shaping and line breaking.
  const std::string complexTexts[] = {
    "LTR\nRTL \xD7\xA2\xD7\x91\xD7\xA8\xD7\x99\xD7\xAA\nArabic \xD8\xA7\xD9\x84\xD8\xB9\xD8\xB1\xD8\xA8\xD9\x8A\xD8\xA9\nend",
    "\xD7\xA2\xD7\x91\xD7\xA8\xD7\x99\xD7\xAA\n\xD7\xA2\xD7\x91\xD7\xA8\xD7\x99\xD7\xAA ABC\n\xD8\xA7\xD9\x84\xD8\xB9\xD8\xB1\xD8\xA8\xD9\x8A\xD8\xA9\nend",
    "emoji \xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x92\xBB\ncombining cafe\xCC\x81\nmixed \xD7\xA2\xD7\x91\xD7\xA8\xD7\x99\xD7\xAA text\nend",
  };
  for(const std::string& authored : complexTexts)
  {
    Text::ControllerPtr controller = makeController(2u, false, authored);
    DALI_TEST_EQUALS(controller->GetRenderTextModel()->GetNumberOfLines(), 2, TEST_LOCATION);
    std::string retainedSource;
    controller->GetText(retainedSource);
    DALI_TEST_EQUALS(retainedSource, authored, TEST_LOCATION);
  }

  END_TEST;
}

int UtcDaliMaximumLinesSoftWrapEllipsisBoundaryP(void)
{
  UiTestApplication application;
  constexpr float   WIDTH  = 180.0f;
  constexpr float   HEIGHT = 1000.0f;
  const std::string complexText =
    "internationalization representation localization words العربية עברית "
    "cafe\xCC\x81 family \xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x92\xBB "
    "extraordinarycharactersequencewithoutspaces trailing content keeps wrapping";

  auto makeController = [&](Text::LineWrapMode wrapMode,
                            int                maximumNumberOfLines,
                            bool               ellipsis,
                            float              height)
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText(complexText);
    controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(true);
    controller->SetLineWrapMode(wrapMode);
    controller->SetTextElideEnabled(ellipsis);
    controller->SetMaximumNumberOfLines(maximumNumberOfLines);
    controller->Relayout(Size(WIDTH, height));
    return controller;
  };

  for(Text::LineWrapMode wrapMode : {Text::LineWrapMode::WORD,
                                     Text::LineWrapMode::CHARACTER,
                                     Text::LineWrapMode::HYPHENATION,
                                     Text::LineWrapMode::MIXED})
  {
    Text::ControllerPtr unlimited = makeController(wrapMode, Text::MAXIMUM_LINES_UNLIMITED, false, HEIGHT);
    const int requiredLines = unlimited->GetRenderTextModel()->GetNumberOfLines();
    DALI_TEST_CHECK(requiredLines > 2);

    // Exactly N soft-wrapped lines must not be marked as overflow merely
    // because the Nth line was produced by wrapping instead of a paragraph.
    Text::ControllerPtr exact = makeController(wrapMode, requiredLines, true, HEIGHT);
    const Text::VisualModel& exactVisual =
      *Text::Controller::Impl::GetImplementation(*exact.Get()).mModel->mVisualModel;
    DALI_TEST_EQUALS(exact->GetRenderTextModel()->GetNumberOfLines(), requiredLines, TEST_LOCATION);
    DALI_TEST_CHECK(exact->GetFinalElisionResult() == nullptr);
    DALI_TEST_CHECK(std::none_of(exactVisual.mLines.Begin(),
                                 exactVisual.mLines.End(),
                                 [](const Text::LineRun& line)
    { return line.ellipsis; }));

    Text::ControllerPtr clip = makeController(wrapMode, 2, false, HEIGHT);
    const Text::VisualModel& clipVisual =
      *Text::Controller::Impl::GetImplementation(*clip.Get()).mModel->mVisualModel;
    DALI_TEST_EQUALS(clip->GetRenderTextModel()->GetNumberOfLines(), 2, TEST_LOCATION);
    DALI_TEST_CHECK(clip->GetFinalElisionResult() == nullptr);
    DALI_TEST_CHECK(std::none_of(clipVisual.mLines.Begin(),
                                 clipVisual.mLines.End(),
                                 [](const Text::LineRun& line)
    { return line.ellipsis; }));

    // A discarded N+1 hyphenation candidate must not leave renderer metadata
    // that points beyond the retained two-line glyph domain.
    Text::GlyphIndex retainedGlyphEnd = 0u;
    for(const Text::LineRun& line : clipVisual.mLines)
    {
      retainedGlyphEnd = std::max(retainedGlyphEnd,
                                  line.glyphRun.glyphIndex + line.glyphRun.numberOfGlyphs);
    }
    DALI_TEST_EQUALS(clipVisual.mHyphen.glyph.Count(), clipVisual.mHyphen.index.Count(), TEST_LOCATION);
    for(Text::Length hyphenIndex : clipVisual.mHyphen.index)
    {
      DALI_TEST_CHECK(hyphenIndex <= retainedGlyphEnd);
    }

    Text::ControllerPtr cappedEllipsis = makeController(wrapMode, 2, true, HEIGHT);
    const Text::Controller::Impl& cappedImpl =
      Text::Controller::Impl::GetImplementation(*cappedEllipsis.Get());
    const Text::VisualModel& cappedVisual = *cappedImpl.mModel->mVisualModel;
    DALI_TEST_EQUALS(cappedEllipsis->GetRenderTextModel()->GetNumberOfLines(), 2, TEST_LOCATION);
    const Text::FinalElisionResult* cappedFinal = cappedEllipsis->GetFinalElisionResult();
    DALI_TEST_CHECK(cappedFinal);
    CheckEndReplaceContract(cappedEllipsis, *cappedFinal, WIDTH);

    // MaximumLines must use the established finite-height END implementation even
    // for BiDi, combining, ZWJ and hyphenation-aware soft wrapping.
    Text::ControllerPtr heightReference =
      makeController(wrapMode, Text::MAXIMUM_LINES_UNLIMITED, true, cappedVisual.GetLayoutSize().height);
    const Text::Controller::Impl& heightImpl =
      Text::Controller::Impl::GetImplementation(*heightReference.Get());
    const Text::VisualModel& heightVisual = *heightImpl.mModel->mVisualModel;
    DALI_TEST_CHECK(IsSameVisualGeometry(SnapshotVisualGeometry(cappedVisual), heightVisual));
    const Text::FinalElisionResult* heightFinal = heightReference->GetFinalElisionResult();
    DALI_TEST_CHECK(heightFinal);
    DALI_TEST_EQUALS(cappedFinal->layoutSize, heightFinal->layoutSize, 0.01f, TEST_LOCATION);
    DALI_TEST_EQUALS(cappedFinal->lines.Count(), heightFinal->lines.Count(), TEST_LOCATION);
    DALI_TEST_EQUALS(cappedFinal->glyphs.Count(), heightFinal->glyphs.Count(), TEST_LOCATION);
    for(Text::GlyphIndex glyphIndex = 0u; glyphIndex < heightFinal->glyphs.Count(); ++glyphIndex)
    {
      DALI_TEST_EQUALS(cappedFinal->viewGlyphPositions[glyphIndex],
                       heightFinal->viewGlyphPositions[glyphIndex],
                       0.01f,
                       TEST_LOCATION);
    }
  }

  END_TEST;
}

int UtcDaliMaximumLinesReplacementAtomicP(void)
{
  UiTestApplication application;

  const Dali::String      source("A\n[x]\n[y]\nD");
  Text::StyledTextBuilder builder = Text::StyledTextBuilder::New(source);
  DALI_TEST_CHECK(builder.SetSpan(
    Text::ImageSpan::New(Text::ImageAttributes("unused-maximum-lines-first.png", Vector2(32.0f, 24.0f))),
    2u,
    5u));
  DALI_TEST_CHECK(builder.SetSpan(
    Text::ImageSpan::New(Text::ImageAttributes("unused-maximum-lines-second.png", Vector2(36.0f, 28.0f))),
    6u,
    9u));

  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetStyledText(builder.Build());
  controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(true);
  controller->SetTextElideEnabled(false); // Explicit CLIP keeps replacement boxes atomic.
  controller->SetMaximumNumberOfLines(2);

  Dali::Vector<Text::Fit::Candidate> candidates;
  candidates.PushBack(Text::Fit::Candidate(12.0f, 16.0f));
  candidates.PushBack(Text::Fit::Candidate(36.0f, 40.0f));
  controller->SetTextFitCandidatesEnabled(true);
  controller->SetTextFitCandidates(candidates);
  controller->FitCandidatesPointSizeForLayout(Size(400.0f, 500.0f));
  DALI_TEST_EQUALS(controller->GetTextFitFontSize(Text::Controller::PIXEL_SIZE),
                   12.0f,
                   Math::MACHINE_EPSILON_1000,
                   TEST_LOCATION);
  controller->Relayout(Size(400.0f, 500.0f));

  const Text::Controller::Impl&       impl        = Text::Controller::Impl::GetImplementation(*controller.Get());
  const Text::ReplacementRenderState& replacement = impl.GetReplacementRenderState();
  DALI_TEST_CHECK(replacement.processingModel);
  DALI_TEST_EQUALS(replacement.processingModel->mVisualModel->mLines.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(replacement.placements.Count(), 2u, TEST_LOCATION);

  uint32_t visibleCount = 0u;
  uint32_t hiddenCount  = 0u;
  for(const Text::ReplacementPlacement& placement : replacement.placements)
  {
    DALI_TEST_CHECK(!(placement.visible && placement.elided));
    visibleCount += placement.visible ? 1u : 0u;
    hiddenCount += placement.visible ? 0u : 1u;
  }
  DALI_TEST_EQUALS(visibleCount, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(hiddenCount, 1u, TEST_LOCATION);

  controller->SetMaximumNumberOfLines(Text::MAXIMUM_LINES_UNLIMITED);
  controller->Relayout(Size(400.0f, 500.0f));
  DALI_TEST_EQUALS(replacement.processingModel->mVisualModel->mLines.Count(), 4u, TEST_LOCATION);
  for(const Text::ReplacementPlacement& placement : replacement.placements)
  {
    DALI_TEST_CHECK(placement.visible);
    DALI_TEST_CHECK(!placement.elided);
  }
  std::string retainedSource;
  controller->GetText(retainedSource);
  DALI_TEST_EQUALS(retainedSource, source, TEST_LOCATION);

  // END is the public replacement ellipsis policy. Exercise MaximumLines as the
  // overflow trigger (rather than finite height) and keep replacement boxes
  // atomic across the final elision mapping.
  const std::string endSourceText = "A\nbefore [x] after\n[y]\nD";
  const uint32_t    endFirstStart = static_cast<uint32_t>(endSourceText.find("[x]"));
  const uint32_t    endSecondStart = static_cast<uint32_t>(endSourceText.find("[y]"));
  Text::StyledTextBuilder endBuilder = Text::StyledTextBuilder::New(Dali::String(endSourceText.c_str()));
  DALI_TEST_CHECK(endBuilder.SetSpan(
    Text::ImageSpan::New(Text::ImageAttributes("unused-maximum-lines-end-first.png", Vector2(32.0f, 24.0f))),
    endFirstStart,
    endFirstStart + 3u));
  DALI_TEST_CHECK(endBuilder.SetSpan(
    Text::ImageSpan::New(Text::ImageAttributes("unused-maximum-lines-end-second.png", Vector2(36.0f, 28.0f))),
    endSecondStart,
    endSecondStart + 3u));
  Text::ControllerPtr endController = Text::Controller::New();
  endController->SetStyledText(endBuilder.Build());
  endController->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
  endController->SetMultiLineEnabled(true);
  endController->SetTextElideEnabled(true);
  endController->SetMaximumNumberOfLines(2);
  endController->Relayout(Size(400.0f, 500.0f));

  const Text::Controller::Impl& endImpl =
    Text::Controller::Impl::GetImplementation(*endController.Get());
  const Text::ReplacementRenderState& endReplacement = endImpl.GetReplacementRenderState();
  DALI_TEST_CHECK(endReplacement.processingModel);
  DALI_TEST_EQUALS(endReplacement.processingModel->mVisualModel->mLines.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(endReplacement.placements.Count(), 2u, TEST_LOCATION);
  const Text::FinalElisionResult* endFinal = endController->GetFinalElisionResult();
  DALI_TEST_CHECK(endFinal == &endReplacement.finalElision);
  DALI_TEST_CHECK(endFinal->resolved);
  DALI_TEST_CHECK(endFinal->textElided);
  DALI_TEST_CHECK(endFinal->applied);
  DALI_TEST_EQUALS(endFinal->ellipsisUnitCount, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(endFinal->ellipsisOmissionReason,
                   Text::FinalElisionResult::EllipsisOmissionReason::NONE,
                   TEST_LOCATION);
  CheckViewGlyphAccess(endController, *endFinal);
  uint32_t endVisibleCount = 0u;
  uint32_t endHiddenCount  = 0u;
  for(const Text::ReplacementPlacement& placement : endReplacement.placements)
  {
    DALI_TEST_CHECK(placement.visible != placement.elided);
    DALI_TEST_EQUALS(placement.visible,
                     endFinal->IsOriginalGlyphVisible(placement.syntheticGlyphIndex),
                     TEST_LOCATION);
    endVisibleCount += placement.visible ? 1u : 0u;
    endHiddenCount += placement.visible ? 0u : 1u;
  }
  DALI_TEST_EQUALS(endVisibleCount, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(endHiddenCount, 1u, TEST_LOCATION);

  endController->SetMaximumNumberOfLines(Text::MAXIMUM_LINES_UNLIMITED);
  endController->Relayout(Size(400.0f, 500.0f));
  const Text::FinalElisionResult* unlimitedEndFinal = endController->GetFinalElisionResult();
  DALI_TEST_CHECK(unlimitedEndFinal);
  DALI_TEST_CHECK(!unlimitedEndFinal->textElided);
  DALI_TEST_CHECK(!unlimitedEndFinal->applied);
  DALI_TEST_EQUALS(endReplacement.processingModel->mVisualModel->mLines.Count(), 4u, TEST_LOCATION);
  for(const Text::ReplacementPlacement& placement : endReplacement.placements)
  {
    DALI_TEST_CHECK(placement.visible);
    DALI_TEST_CHECK(!placement.elided);
  }

  END_TEST;
}

int UtcDaliMaximumLinesFiniteHeightP(void)
{
  UiTestApplication application;
  constexpr float   WIDTH = 500.0f;

  auto makeController = [&](int maximumNumberOfLines, bool ellipsis, float height)
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText("A\nB\nC\nD\nE");
    controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(true);
    controller->SetTextElideEnabled(ellipsis);
    controller->SetMaximumNumberOfLines(maximumNumberOfLines);
    controller->Relayout(Size(WIDTH, height));
    return controller;
  };

  Text::ControllerPtr oneLine = Text::Controller::New();
  oneLine->SetText("A");
  oneLine->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
  oneLine->SetMultiLineEnabled(true);
  oneLine->Relayout(Size(WIDTH, 500.0f));
  const Text::VisualModel& oneLineVisual =
    *Text::Controller::Impl::GetImplementation(*oneLine.Get()).mModel->mVisualModel;
  const float constrainedHeight = oneLineVisual.GetLayoutSize().height * 1.75f;

  for(bool ellipsis : {false, true})
  {
    Text::ControllerPtr capped = makeController(3, ellipsis, constrainedHeight);
    Text::ControllerPtr unlimited =
      makeController(Text::MAXIMUM_LINES_UNLIMITED, ellipsis, constrainedHeight);
    const Text::VisualModel& cappedVisual =
      *Text::Controller::Impl::GetImplementation(*capped.Get()).mModel->mVisualModel;
    const Text::VisualModel& unlimitedVisual =
      *Text::Controller::Impl::GetImplementation(*unlimited.Get()).mModel->mVisualModel;

    DALI_TEST_CHECK(cappedVisual.mLines.Count() > 0u);
    if(ellipsis)
    {
      DALI_TEST_CHECK(cappedVisual.mLines.Count() < 3u);
      DALI_TEST_CHECK(IsSameVisualGeometry(SnapshotVisualGeometry(unlimitedVisual), cappedVisual));
    }
    else
    {
      DALI_TEST_EQUALS(cappedVisual.mLines.Count(), 3u, TEST_LOCATION);
      DALI_TEST_EQUALS(unlimitedVisual.mLines.Count(), 5u, TEST_LOCATION);
    }
    for(const Text::LineRun& line : cappedVisual.mLines)
    {
      DALI_TEST_CHECK(std::isfinite(line.width));
      DALI_TEST_CHECK(std::isfinite(line.alignmentOffset));
      DALI_TEST_CHECK(std::isfinite(line.ascender));
      DALI_TEST_CHECK(std::isfinite(line.descender));
      DALI_TEST_CHECK(line.ascender - line.descender > 0.0f);
      DALI_TEST_CHECK(line.glyphRun.glyphIndex + line.glyphRun.numberOfGlyphs <= cappedVisual.mGlyphs.Count());
    }
    for(const Vector2& positionValue : cappedVisual.mGlyphPositions)
    {
      DALI_TEST_CHECK(std::isfinite(positionValue.x));
      DALI_TEST_CHECK(std::isfinite(positionValue.y));
    }

    DALI_TEST_CHECK(capped->GetLineCount(WIDTH) <= 3);
    capped->Relayout(Size(WIDTH, constrainedHeight));
    for(const Vector2& positionValue : cappedVisual.mGlyphPositions)
    {
      DALI_TEST_CHECK(std::isfinite(positionValue.x));
      DALI_TEST_CHECK(std::isfinite(positionValue.y));
    }
  }

  END_TEST;
}

int UtcDaliMaximumLinesAsyncLoaderP(void)
{
  UiTestApplication application;
  constexpr float   WIDTH        = 500.0f;
  constexpr float   HEIGHT       = 500.0f;
  constexpr float   SIZE_EPSILON = 0.01f;

  Text::AsyncTextParameters threeLines   = MakeAsyncEndParameters("A\nB\nC", WIDTH, HEIGHT, true);
  threeLines.ellipsis                    = false;
  Text::AsyncTextLoader referenceLoader  = Text::AsyncTextLoader::New();
  const Size            referenceNatural = referenceLoader.ComputeNaturalSize(threeLines);
  const float           referenceHfw     = referenceLoader.ComputeHeightForWidth(threeLines, WIDTH, true);

  Text::AsyncTextParameters capped    = MakeAsyncEndParameters("A\nB\nC\nD\nE", WIDTH, HEIGHT, true);
  capped.ellipsis                     = false;
  capped.maximumNumberOfLines         = 3u;
  Text::AsyncTextLoader cappedLoader  = Text::AsyncTextLoader::New();
  const Size            cappedNatural = cappedLoader.ComputeNaturalSize(capped);
  const float           cappedHfw     = cappedLoader.ComputeHeightForWidth(capped, WIDTH, true);
  DALI_TEST_EQUALS(cappedNatural, referenceNatural, SIZE_EPSILON, TEST_LOCATION);
  DALI_TEST_EQUALS(cappedHfw, referenceHfw, SIZE_EPSILON, TEST_LOCATION);

  Text::AsyncTextParameters cappedRender       = MakeAsyncEndParameters("A\nB\nC\nD\nE", WIDTH, HEIGHT, true);
  cappedRender.maximumNumberOfLines            = 3u;
  Text::AsyncTextLoader           renderLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo cappedInfo   = renderLoader.RenderText(cappedRender, false, Size::ZERO);
  DALI_TEST_EQUALS(cappedInfo.lineCount, 3, TEST_LOCATION);

  Text::AsyncTextParameters unlimitedRender       = MakeAsyncEndParameters("A\nB\nC\nD\nE", WIDTH, HEIGHT, true);
  unlimitedRender.ellipsis                        = false;
  unlimitedRender.maximumNumberOfLines            = Text::MAXIMUM_LINES_UNLIMITED;
  Text::AsyncTextLoader           unlimitedLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo unlimitedInfo =
    unlimitedLoader.RenderText(unlimitedRender, false, Size::ZERO);
  DALI_TEST_EQUALS(unlimitedInfo.lineCount, 5, TEST_LOCATION);

  constexpr float   FIT_WIDTH          = 200.0f;
  constexpr float   FIT_HEIGHT         = 1000.0f;
  constexpr float   MIN_FIT_POINT_SIZE = 6.0f;
  constexpr float   MAX_FIT_POINT_SIZE = 30.0f;
  const char* const LONG_TEXT          = "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA";

  auto makeRangeParameters = [&](const char* text, Text::Length maximumNumberOfLines)
  {
    Text::AsyncTextParameters parameters = MakeAsyncEndParameters(text, FIT_WIDTH, FIT_HEIGHT, true);
    parameters.lineWrapMode              = Text::LineWrapMode::CHARACTER;
    parameters.maximumNumberOfLines      = maximumNumberOfLines;
    parameters.isTextFitEnabled          = true;
    parameters.textFitMinSize            = MIN_FIT_POINT_SIZE;
    parameters.textFitMaxSize            = MAX_FIT_POINT_SIZE;
    parameters.textFitStepSize           = 3.0f;
    return parameters;
  };

  Text::AsyncTextParameters rangeUnlimitedFit =
    makeRangeParameters(LONG_TEXT, Text::MAXIMUM_LINES_UNLIMITED);
  Text::AsyncTextLoader           rangeUnlimitedFitLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo rangeUnlimitedFitInfo =
    rangeUnlimitedFitLoader.RenderTextFit(rangeUnlimitedFit, false, Size::ZERO);
  const float unlimitedRangePointSize = rangeUnlimitedFit.fontSize;
  DALI_TEST_CHECK(rangeUnlimitedFitInfo.lineCount > 2);

  Text::AsyncTextParameters       rangeCappedFit       = makeRangeParameters(LONG_TEXT, 2u);
  Text::AsyncTextLoader           rangeCappedFitLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo rangeCappedFitInfo =
    rangeCappedFitLoader.RenderTextFit(rangeCappedFit, false, Size::ZERO);
  DALI_TEST_CHECK(rangeCappedFit.fontSize < unlimitedRangePointSize);
  DALI_TEST_CHECK(rangeCappedFitInfo.lineCount <= 2);

  auto makeSyncRangeController = [&](Text::Length maximumNumberOfLines)
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText(LONG_TEXT);
    controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(true);
    controller->SetLineWrapMode(Text::LineWrapMode::CHARACTER);
    controller->SetTextElideEnabled(true);
    controller->SetMaximumNumberOfLines(static_cast<int>(maximumNumberOfLines));
    controller->SetTextFitEnabled(true);
    controller->SetTextFitMinSize(MIN_FIT_POINT_SIZE, Text::Controller::POINT_SIZE);
    controller->SetTextFitMaxSize(MAX_FIT_POINT_SIZE, Text::Controller::POINT_SIZE);
    controller->SetTextFitStepSize(3.0f, Text::Controller::POINT_SIZE);
    controller->FitPointSizeforLayout(Size(FIT_WIDTH, FIT_HEIGHT));
    return controller;
  };

  Text::ControllerPtr syncRangeUnlimited = makeSyncRangeController(Text::MAXIMUM_LINES_UNLIMITED);
  Text::ControllerPtr syncRangeCapped    = makeSyncRangeController(2u);
  DALI_TEST_EQUALS(syncRangeUnlimited->GetTextFitFontSize(Text::Controller::POINT_SIZE),
                   rangeUnlimitedFit.fontSize,
                   Math::MACHINE_EPSILON_1000,
                   TEST_LOCATION);
  DALI_TEST_EQUALS(syncRangeCapped->GetTextFitFontSize(Text::Controller::POINT_SIZE),
                   rangeCappedFit.fontSize,
                   Math::MACHINE_EPSILON_1000,
                   TEST_LOCATION);
  syncRangeCapped->Relayout(Size(FIT_WIDTH, FIT_HEIGHT));
  DALI_TEST_EQUALS(syncRangeCapped->GetLineCount(FIT_WIDTH), rangeCappedFitInfo.lineCount, TEST_LOCATION);

  auto makeCandidateParameters = [&](Text::Length maximumNumberOfLines)
  {
    Text::AsyncTextParameters parameters  = MakeAsyncEndParameters(LONG_TEXT, FIT_WIDTH, FIT_HEIGHT, true);
    parameters.lineWrapMode               = Text::LineWrapMode::CHARACTER;
    parameters.maximumNumberOfLines       = maximumNumberOfLines;
    parameters.isTextFitCandidatesEnabled = true;
    parameters.textFitCandidates.PushBack(Text::Fit::Candidate(8.0f, 10.0f));
    parameters.textFitCandidates.PushBack(Text::Fit::Candidate(16.0f, 18.0f));
    parameters.textFitCandidates.PushBack(Text::Fit::Candidate(24.0f, 26.0f));
    parameters.textFitCandidates.PushBack(Text::Fit::Candidate(32.0f, 34.0f));
    parameters.textFitCandidates.PushBack(Text::Fit::Candidate(40.0f, 42.0f));
    return parameters;
  };

  Text::AsyncTextParameters candidatesUnlimitedFit =
    makeCandidateParameters(Text::MAXIMUM_LINES_UNLIMITED);
  Text::AsyncTextLoader           candidatesUnlimitedFitLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo candidatesUnlimitedFitInfo =
    candidatesUnlimitedFitLoader.RenderTextFit(candidatesUnlimitedFit, false, Size::ZERO);
  const float unlimitedCandidatePointSize = candidatesUnlimitedFit.fontSize;
  DALI_TEST_CHECK(candidatesUnlimitedFitInfo.lineCount > 2);

  Text::AsyncTextParameters       candidatesCappedFit       = makeCandidateParameters(2u);
  Text::AsyncTextLoader           candidatesCappedFitLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo candidatesCappedFitInfo =
    candidatesCappedFitLoader.RenderTextFit(candidatesCappedFit, false, Size::ZERO);
  DALI_TEST_CHECK(candidatesCappedFit.fontSize < unlimitedCandidatePointSize);
  DALI_TEST_CHECK(candidatesCappedFitInfo.lineCount <= 2);

  auto makeSyncCandidateController = [&](Text::Length maximumNumberOfLines)
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText(LONG_TEXT);
    controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(true);
    controller->SetLineWrapMode(Text::LineWrapMode::CHARACTER);
    controller->SetMaximumNumberOfLines(static_cast<int>(maximumNumberOfLines));
    controller->SetTextFitCandidatesEnabled(true);
    controller->SetTextFitCandidates(makeCandidateParameters(maximumNumberOfLines).textFitCandidates);
    controller->FitCandidatesPointSizeForLayout(Size(FIT_WIDTH, FIT_HEIGHT));
    return controller;
  };

  Text::ControllerPtr syncCandidatesUnlimited = makeSyncCandidateController(Text::MAXIMUM_LINES_UNLIMITED);
  Text::ControllerPtr syncCandidatesCapped    = makeSyncCandidateController(2u);
  DALI_TEST_EQUALS(syncCandidatesUnlimited->GetTextFitFontSize(Text::Controller::POINT_SIZE),
                   candidatesUnlimitedFit.fontSize,
                   Math::MACHINE_EPSILON_1000,
                   TEST_LOCATION);
  DALI_TEST_EQUALS(syncCandidatesCapped->GetTextFitFontSize(Text::Controller::POINT_SIZE),
                   candidatesCappedFit.fontSize,
                   Math::MACHINE_EPSILON_1000,
                   TEST_LOCATION);

  Text::AsyncTextParameters       exactFit       = makeRangeParameters("A\nB", 2u);
  Text::AsyncTextLoader           exactFitLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo exactFitInfo =
    exactFitLoader.RenderTextFit(exactFit, false, Size::ZERO);
  DALI_TEST_EQUALS(exactFit.fontSize, MAX_FIT_POINT_SIZE, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
  DALI_TEST_EQUALS(exactFitInfo.lineCount, 2, TEST_LOCATION);

  Text::AsyncTextParameters       explicitOverflowFit       = makeRangeParameters("A\nB\nC", 2u);
  Text::AsyncTextLoader           explicitOverflowFitLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo explicitOverflowFitInfo =
    explicitOverflowFitLoader.RenderTextFit(explicitOverflowFit, false, Size::ZERO);
  DALI_TEST_EQUALS(explicitOverflowFit.fontSize,
                   MIN_FIT_POINT_SIZE,
                   Math::MACHINE_EPSILON_1000,
                   TEST_LOCATION);
  DALI_TEST_EQUALS(explicitOverflowFitInfo.lineCount, 2, TEST_LOCATION);

  Text::AsyncTextParameters       trailingNewlineFit       = makeRangeParameters("A\nB\n", 2u);
  Text::AsyncTextLoader           trailingNewlineFitLoader = Text::AsyncTextLoader::New();
  const Text::AsyncTextRenderInfo trailingNewlineFitInfo =
    trailingNewlineFitLoader.RenderTextFit(trailingNewlineFit, false, Size::ZERO);
  DALI_TEST_EQUALS(trailingNewlineFit.fontSize,
                   MIN_FIT_POINT_SIZE,
                   Math::MACHINE_EPSILON_1000,
                   TEST_LOCATION);
  DALI_TEST_EQUALS(trailingNewlineFitInfo.lineCount, 2, TEST_LOCATION);

  END_TEST;
}

int UtcDaliTextViewLateEllipsisFailurePreservesPrefixP(void)
{
  UiTestApplication application;
  struct RestoreFailurePointSize
  {
    unsigned int previous = TextAbstraction::SetTestEllipsisFailurePointSize(0u);
    ~RestoreFailurePointSize()
    {
      TextAbstraction::SetTestEllipsisFailurePointSize(previous);
    }
  } restore;

  // Reduced geometry from the real-font mixed-RTL case: fitting writes a
  // provisional marker at C, continues left, then requests B's larger size.
  Text::VisualModelPtr  visual   = Text::VisualModel::New();
  Text::LogicalModelPtr logical  = Text::LogicalModel::New();
  visual->mControlSize           = Size(55.0f, 80.0f);
  const unsigned int sizes[]     = {1152u, 1200u, 576u, 576u, 576u, 576u};
  const float        advances[]  = {16.0f, 17.0f, 8.0f, 4.0f, 6.0f, 6.0f};
  const float        widths[]    = {15.0f, 16.0f, 7.0f, 0.0f, 3.0f, 3.0f};
  const float        positions[] = {14.0f, 32.0f, 47.0f, 10.0f, 3.0f, 0.0f};
  for(unsigned int i = 0u; i < 6u; ++i)
  {
    Text::GlyphInfo glyph{};
    glyph.fontId  = sizes[i];
    glyph.index   = 'A' + i;
    glyph.advance = advances[i];
    glyph.width   = widths[i];
    glyph.height  = 10.0f;
    // The UTC GlyphInfo constructor does not initialize metrics or flags.
    glyph.xBearing         = 0.0f;
    glyph.yBearing         = 8.0f;
    glyph.scaleFactor      = 1.0f;
    glyph.isItalicRequired = false;
    glyph.isBoldRequired   = false;
    glyph.isShaped         = false;
    visual->mGlyphs.PushBack(glyph);
    visual->mGlyphPositions.PushBack(Vector2(positions[i], -8.0f));
    visual->mGlyphsToCharacters.PushBack(i);
    visual->mCharactersToGlyph.PushBack(i);
    logical->mText.PushBack(i == 3u ? ' ' : 'A' + i);
  }
  Text::LineRun line{};
  line.glyphRun        = {0u, 5u};
  line.characterRun    = {0u, 5u};
  line.ascender        = 24.0f;
  line.descender       = -6.0f;
  line.width           = 55.0f;
  line.alignmentOffset = 2.0f;
  line.ellipsis        = true;
  line.direction       = true;
  visual->mLines.PushBack(line);
  const auto source = SnapshotVisualGeometry(*visual);
  Text::View view;
  view.SetVisualModel(visual);
  view.SetLogicalModel(logical);
  std::array<Text::GlyphInfo, 6u> firstGlyphs{}, lateGlyphs{};
  std::array<Vector2, 6u>         firstPositions{}, latePositions{};
  float                           minimumLineOffset = 0.0f;
  TextAbstraction::SetTestEllipsisFailurePointSize(576u);
  DALI_TEST_EQUALS(view.GetGlyphs(firstGlyphs.data(), firstPositions.data(), minimumLineOffset, 0u, 6u), 5u, TEST_LOCATION);
  TextAbstraction::SetTestEllipsisFailurePointSize(1200u);
  DALI_TEST_EQUALS(view.GetGlyphs(lateGlyphs.data(), latePositions.data(), minimumLineOffset, 0u, 6u), 5u, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetEndIndexOfElidedGlyphs(), 4u, TEST_LOCATION);
  for(unsigned int i = 0u; i < 5u; ++i)
  {
    DALI_TEST_EQUALS(lateGlyphs[i].index, source.glyphs[i].index, TEST_LOCATION);
    DALI_TEST_EQUALS(lateGlyphs[i].fontId, source.glyphs[i].fontId, TEST_LOCATION);
    DALI_TEST_EQUALS(latePositions[i], firstPositions[i], TEST_LOCATION);
    DALI_TEST_EQUALS(visual->mGlyphsToCharacters[i], i, TEST_LOCATION);
    DALI_TEST_EQUALS(visual->mCharactersToGlyph[i], i, TEST_LOCATION);
  }
  DALI_TEST_CHECK(IsSameVisualGeometry(source, *visual));
  TextAbstraction::SetTestEllipsisFailurePointSize(0u);
  const auto recoveredCount = view.GetGlyphs(lateGlyphs.data(), latePositions.data(), minimumLineOffset, 0u, 6u);
  DALI_TEST_CHECK(recoveredCount > 0u);
  DALI_TEST_EQUALS(lateGlyphs[view.GetEndIndexOfElidedGlyphs()].index, 0x2026u, TEST_LOCATION);
  // The typesetter's renderer-owned view must preserve the same prefix.
  auto model           = Text::Model::New();
  model->mLogicalModel = logical;
  model->mVisualModel  = visual;
  model->mElideEnabled = true;
  logical->SetLanguage("sr-rs", true);
  auto fontClient = TextAbstraction::FontClient::Get();
  for(bool mapping : {false, true})
  {
    Text::ViewModel viewModel(model.Get());
    DALI_TEST_EQUALS(viewModel.GetLanguage(), std::string("sr-rs"), TEST_LOCATION);
    if(mapping)
    {
      viewModel.EnableFinalGlyphMapping();
    }
    TextAbstraction::SetTestEllipsisFailurePointSize(576u);
    viewModel.ElideGlyphs(fontClient);
    DALI_TEST_EQUALS(viewModel.GetNumberOfGlyphs(), 5u, TEST_LOCATION);
    DALI_TEST_EQUALS(viewModel.GetEndIndexOfElidedGlyphs(), 4u, TEST_LOCATION);
    for(unsigned int i = 0u; i < 5u; ++i)
    {
      DALI_TEST_EQUALS(viewModel.GetGlyphs()[i].index, source.glyphs[i].index, TEST_LOCATION);
      DALI_TEST_EQUALS(viewModel.GetGlyphs()[i].fontId, source.glyphs[i].fontId, TEST_LOCATION);
    }
    DALI_TEST_CHECK(IsSameVisualGeometry(source, *visual));
  }
  TextAbstraction::SetTestEllipsisFailurePointSize(0u);
  END_TEST;
}

int UtcDaliTextViewModelLateEllipsisFailureRestoresPrefixP(void)
{
  UiTestApplication application;
  struct RestoreFailurePointSize
  {
    unsigned int previous = TextAbstraction::SetTestEllipsisFailurePointSize(0u);
    ~RestoreFailurePointSize()
    {
      TextAbstraction::SetTestEllipsisFailurePointSize(previous);
    }
  } restore;

  struct Case
  {
    Text::Alignment alignment;
    bool            rtl;
    bool            mixed;
    unsigned int    precedingLines;
    float           offset;
    float           firstX;
    float           secondX;
  };
  const Case cases[] = {
    {Text::Alignment::START, false, false, 0u, 0.0f, 0.0f, 8.0f},
    {Text::Alignment::CENTER, false, false, 0u, 12.0f, 0.0f, 8.0f},
    {Text::Alignment::END, false, false, 0u, 24.0f, 0.0f, 8.0f},
    {Text::Alignment::START, true, false, 0u, 24.0f, 8.0f, 0.0f},
    {Text::Alignment::CENTER, true, false, 0u, 12.0f, 8.0f, 0.0f},
    {Text::Alignment::CENTER, true, true, 0u, 12.0f, 0.0f, 40.0f},
    {Text::Alignment::END, true, true, 0u, 24.0f, 0.0f, 40.0f},
    {Text::Alignment::CENTER, true, true, 2u, 12.0f, 0.0f, 40.0f},
  };
  for(const auto& testCase : cases)
  {
    const unsigned int base     = testCase.precedingLines;
    auto               model    = Text::Model::New();
    auto&              visual   = *model->mVisualModel;
    auto&              logical  = *model->mLogicalModel;
    visual.mControlSize         = Size(96.0f, 120.0f);
    model->mHorizontalAlignment = testCase.alignment;
    model->mElideEnabled        = true;
    // In mixed-direction cases, the second glyph writes a provisional marker
    // before fitting continues at the preceding glyph's larger font size.
    // The third glyph is outside the last line.
    for(unsigned int index = 0u; index < base + 3u; ++index)
    {
      Text::GlyphInfo glyph{};
      glyph.fontId           = index == base ? 1200u : 576u;
      glyph.index            = 'A' + index;
      glyph.width            = 8.0f;
      glyph.height           = 10.0f;
      glyph.advance          = 8.0f;
      glyph.xBearing         = testCase.mixed && index == base + 1u ? 2.0f : 0.0f;
      glyph.yBearing         = 8.0f;
      glyph.scaleFactor      = 1.0f;
      glyph.isItalicRequired = false;
      glyph.isBoldRequired   = false;
      glyph.isShaped         = false;
      visual.mGlyphs.PushBack(glyph);
      const float x = index < base ? 4.0f : (index == base + 1u ? testCase.secondX : testCase.firstX);
      visual.mGlyphPositions.PushBack(Vector2(x, -8.0f));
      visual.mGlyphsToCharacters.PushBack(index);
      visual.mCharactersToGlyph.PushBack(index);
      logical.mText.PushBack('A' + index);
      logical.mCharacterDirections.PushBack(testCase.rtl && (!testCase.mixed || index == base + 1u));
    }
    for(unsigned int index = 0u; index < base; ++index)
    {
      Text::LineRun preceding{};
      preceding.glyphRun        = {index, 1u};
      preceding.characterRun    = {index, 1u};
      preceding.ascender        = 24.0f;
      preceding.descender       = -6.0f;
      preceding.width           = 8.0f;
      preceding.alignmentOffset = 3.0f + index;
      visual.mLines.PushBack(preceding);
    }
    Text::LineRun line{};
    line.glyphRun        = {base, 2u};
    line.characterRun    = {base, 2u};
    line.ascender        = 24.0f;
    line.descender       = -6.0f;
    line.width           = 96.0f - 2.0f * testCase.offset;
    line.alignmentOffset = testCase.offset;
    line.ellipsis        = true;
    line.direction       = testCase.rtl;
    visual.mLines.PushBack(line);
    visual.SetEndIndexOfElidedGlyphs(base + 1u);
    logical.SetLanguage(testCase.mixed ? "sr-rs" : "", true);
    // The reference renders precisely the laid-out prefix with its ordinary line alignment.
    model->mElideEnabled         = false;
    visual.mLines[base].ellipsis = false;
    auto render                  = [&](Text::TypesetterPtr typesetter, bool mask, bool ignoreAlignment)
    {
      return mask ? typesetter->RenderTextGradientMask(visual.mControlSize, Text::Direction::LEFT_TO_RIGHT, ignoreAlignment, Pixel::L8)
                  : typesetter->Render(visual.mControlSize, Text::Direction::LEFT_TO_RIGHT, Text::Typesetter::RENDER_NO_STYLES, ignoreAlignment, Pixel::L8);
    };
    auto       referenceTypesetter = Text::Typesetter::New(model.Get());
    const auto reference           = render(referenceTypesetter, false, false);
    const auto referenceMask       = render(referenceTypesetter, true, false);
    const auto referenceUnaligned  = render(referenceTypesetter, false, true);
    const auto referenceBuffer     = Dali::Integration::GetPixelDataBuffer(reference);
    DALI_TEST_CHECK(referenceBuffer.buffer);
    DALI_TEST_CHECK(std::any_of(referenceBuffer.buffer, referenceBuffer.buffer + reference.GetStrideBytes() * reference.GetHeight(), [](uint8_t value)
    { return value != 0u; }));
    model->mElideEnabled         = true;
    visual.mLines[base].ellipsis = true;
    const auto source            = SnapshotVisualGeometry(visual);
    auto       fontClient        = TextAbstraction::FontClient::Get();

    for(bool mapping : {false, true})
    {
      auto  typesetter = Text::Typesetter::New(model.Get());
      auto& view       = *typesetter->GetViewModel();
      view.ElideGlyphs(fontClient);
      const auto markerIndex    = view.GetEndIndexOfElidedGlyphs();
      const auto markerPosition = view.GetLayout()[markerIndex];
      const auto markerOffset   = view.GetElidedOffset();
      DALI_TEST_EQUALS(view.GetGlyphs()[markerIndex].index, 0x2026u, TEST_LOCATION);
      const auto successPixels = render(typesetter, false, false);
      for(unsigned int failureSize : {576u, 1200u})
      {
        if(failureSize == 1200u && !testCase.mixed)
        {
          continue;
        }
        TextAbstraction::SetTestEllipsisFailurePointSize(failureSize);
        if(mapping)
        {
          view.EnableFinalGlyphMapping();
        }
        view.ElideGlyphs(fontClient);
        DALI_TEST_EQUALS(view.GetNumberOfGlyphs(), base + 2u, TEST_LOCATION);
        DALI_TEST_EQUALS(view.GetEndIndexOfElidedGlyphs(), base + 1u, TEST_LOCATION);
        DALI_TEST_EQUALS(view.GetElidedOffset(), line.alignmentOffset, TEST_LOCATION);
        DALI_TEST_EQUALS(view.GetEllipsisFinalGlyphIndex(), Text::FinalElisionResult::INVALID_GLYPH_INDEX, TEST_LOCATION);
        const auto* finalToSource = view.GetFinalToSourceGlyphIndices();
        DALI_TEST_CHECK(mapping ? finalToSource != nullptr : finalToSource == nullptr);
        for(unsigned int index = 0u; index < base + 2u; ++index)
        {
          DALI_TEST_EQUALS(view.GetGlyphs()[index].index, source.glyphs[index].index, TEST_LOCATION);
          DALI_TEST_EQUALS(view.GetGlyphs()[index].fontId, source.glyphs[index].fontId, TEST_LOCATION);
          DALI_TEST_EQUALS(view.GetGlyphs()[index].advance, source.glyphs[index].advance, TEST_LOCATION);
          DALI_TEST_EQUALS(view.GetGlyphs()[index].xBearing, source.glyphs[index].xBearing, TEST_LOCATION);
          DALI_TEST_EQUALS(view.GetLayout()[index], source.positions[index], TEST_LOCATION);
          if(mapping)
          {
            DALI_TEST_EQUALS(finalToSource[index], index, TEST_LOCATION);
          }
        }
        const auto pixels    = render(typesetter, false, false);
        const auto mask      = render(typesetter, true, false);
        const auto unaligned = render(typesetter, false, true);
        DALI_TEST_CHECK(HaveSamePixels(pixels, reference));
        DALI_TEST_CHECK(HaveSamePixels(mask, referenceMask));
        DALI_TEST_CHECK(HaveSamePixels(unaligned, referenceUnaligned));
        TextAbstraction::SetTestEllipsisFailurePointSize(0u);
        view.ElideGlyphs(fontClient);
        DALI_TEST_EQUALS(view.GetEndIndexOfElidedGlyphs(), markerIndex, TEST_LOCATION);
        DALI_TEST_EQUALS(view.GetGlyphs()[markerIndex].index, 0x2026u, TEST_LOCATION);
        DALI_TEST_EQUALS(view.GetLayout()[markerIndex], markerPosition, TEST_LOCATION);
        DALI_TEST_EQUALS(view.GetElidedOffset(), markerOffset, TEST_LOCATION);
        DALI_TEST_CHECK(HaveSamePixels(render(typesetter, false, false), successPixels));
        DALI_TEST_CHECK(IsSameVisualGeometry(source, visual));
      }
    }
  }
  // A real narrow layout can retain an ellipsis line with no laid-out glyphs.
  auto controller = Text::Controller::New();
  controller->SetText("ABC");
  controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(false);
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(1.0f, 40.0f));
  const auto& visual = *Text::Controller::Impl::GetImplementation(*controller.Get()).mModel->mVisualModel;
  DALI_TEST_EQUALS(visual.mLines.Count(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(visual.mLines[0u].glyphRun.numberOfGlyphs, 0u, TEST_LOCATION);
  DALI_TEST_CHECK(visual.mLines[0u].ellipsis);
  auto fontClient = TextAbstraction::FontClient::Get();
  TextAbstraction::SetTestEllipsisFailurePointSize(fontClient.GetPointSize(visual.mGlyphs[0u].fontId));
  auto  typesetter = Text::Typesetter::New(controller->GetRenderTextModel());
  auto& view       = *typesetter->GetViewModel();
  view.EnableFinalGlyphMapping();
  view.ElideGlyphs(fontClient);
  DALI_TEST_EQUALS(view.GetNumberOfGlyphs(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetEndIndexOfElidedGlyphs(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(view.GetFinalToSourceGlyphIndices() == nullptr);
  const PixelData emptyPixels[] = {
    typesetter->Render(Size(1.0f, 40.0f), Text::Direction::LEFT_TO_RIGHT, Text::Typesetter::RENDER_NO_STYLES, false, Pixel::L8),
    typesetter->RenderTextGradientMask(Size(1.0f, 40.0f), Text::Direction::LEFT_TO_RIGHT, false, Pixel::L8),
  };
  for(const auto& pixels : emptyPixels)
  {
    DALI_TEST_CHECK(pixels);
    const auto buffer = Dali::Integration::GetPixelDataBuffer(pixels);
    DALI_TEST_CHECK(buffer.buffer);
    DALI_TEST_CHECK(std::all_of(buffer.buffer, buffer.buffer + pixels.GetStrideBytes() * pixels.GetHeight(), [](uint8_t value)
    { return value == 0u; }));
  }
  END_TEST;
}

int UtcDaliTextViewModelFallbackAndFinalResultP(void)
{
  UiTestApplication application;
  Text::View view;

  DALI_TEST_EQUALS(view.GetControlSize(), Vector2::ZERO, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetLayoutSize(), Vector2::ZERO, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetNumberOfLines(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(view.GetLines() == nullptr);
  DALI_TEST_EQUALS(view.GetNumberOfGlyphs(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(view.GetColors() == nullptr);
  DALI_TEST_CHECK(view.GetColorIndices() == nullptr);
  DALI_TEST_CHECK(view.GetBackgroundColors() == nullptr);
  DALI_TEST_CHECK(view.GetBackgroundColorIndices() == nullptr);
  DALI_TEST_CHECK(!view.IsMarkupBackgroundColorSet());
  DALI_TEST_CHECK(!view.IsShadowEnabled());
  DALI_TEST_CHECK(!view.IsUnderlineEnabled());
  DALI_TEST_CHECK(!view.IsOutlineEnabled());
  DALI_TEST_CHECK(!view.IsStrikethroughEnabled());
  DALI_TEST_CHECK(!view.IsCutoutEnabled());
  DALI_TEST_EQUALS(view.GetNumberOfUnderlineRuns(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetNumberOfStrikethroughRuns(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetNumberOfBoundedParagraphRuns(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetVerticalLineAlignment(), Text::Alignment::CENTER, TEST_LOCATION);

  Text::VisualModelPtr visual = Text::VisualModel::New();
  Text::LogicalModelPtr logical = Text::LogicalModel::New();
  visual->mControlSize = Size(120.0f, 40.0f);
  visual->SetLayoutSize(Size(100.0f, 20.0f));
  visual->SetTextColor(Color::RED);
  visual->SetCharacterSpacing(2.5f);
  visual->SetCutoutEnabled(true);
  visual->SetVerticalLineAlignment(Text::Alignment::END);
  visual->mColors.PushBack(Color::BLUE);
  visual->mColorIndices.PushBack(0u);
  visual->mBackgroundColors.PushBack(Color::GREEN);
  visual->mBackgroundColorIndices.PushBack(0u);
  visual->mGlyphs.PushBack(Text::GlyphInfo{});
  visual->mGlyphPositions.PushBack(Vector2(3.0f, 4.0f));
  visual->mLines.PushBack(Text::LineRun{});
  logical->mText.PushBack('A');

  view.SetVisualModel(visual);
  view.SetLogicalModel(logical);
  DALI_TEST_EQUALS(view.GetControlSize(), Size(120.0f, 40.0f), TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetLayoutSize(), Size(100.0f, 20.0f), TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetNumberOfLines(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(view.GetLines() == visual->mLines.Begin());
  DALI_TEST_EQUALS(view.GetNumberOfGlyphs(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(view.GetColors() == visual->mColors.Begin());
  DALI_TEST_CHECK(view.GetColorIndices() == visual->mColorIndices.Begin());
  DALI_TEST_CHECK(view.GetBackgroundColors() == visual->mBackgroundColors.Begin());
  DALI_TEST_CHECK(view.GetBackgroundColorIndices() == visual->mBackgroundColorIndices.Begin());
  DALI_TEST_CHECK(view.IsMarkupBackgroundColorSet());
  DALI_TEST_EQUALS(view.GetTextColor(), Color::RED, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetCharacterSpacing(), 2.5f, TEST_LOCATION);
  DALI_TEST_CHECK(view.IsCutoutEnabled());
  DALI_TEST_EQUALS(view.GetVerticalLineAlignment(), Text::Alignment::END, TEST_LOCATION);
  DALI_TEST_CHECK(view.GetTextBuffer() == logical->mText.Begin());

  Text::FinalElisionResult result;
  result.resolved = true;
  result.textElided = true;
  result.authoritativeLines = true;
  result.layoutSize = Size(60.0f, 20.0f);
  result.minimumLineOffset = -2.0f;
  result.glyphs.PushBack(Text::GlyphInfo{});
  result.viewGlyphPositions.PushBack(Vector2(5.0f, 6.0f));
  result.lines.PushBack(Text::LineRun{});
  result.finalToStyleGlyphIndices.PushBack(0u);
  result.colorIndices.PushBack(0u);
  result.backgroundColorIndices.PushBack(0u);
  view.SetFinalElisionResult(&result);

  DALI_TEST_EQUALS(view.GetLayoutSize(), Size(60.0f, 20.0f), TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetNumberOfLines(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(view.GetLines() == result.lines.Begin());
  DALI_TEST_EQUALS(view.GetNumberOfGlyphs(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(view.GetFinalGlyphStyleSourceIndices() == result.finalToStyleGlyphIndices.Begin());
  DALI_TEST_CHECK(view.GetColorIndices() == result.colorIndices.Begin());
  DALI_TEST_CHECK(view.GetBackgroundColorIndices() == result.backgroundColorIndices.Begin());

  Text::GlyphInfo glyph;
  Vector2 position;
  float minLineOffset = 0.0f;
  DALI_TEST_EQUALS(view.GetGlyphs(&glyph, &position, minLineOffset, 0u, 1u), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(position, Vector2(5.0f, 6.0f), TEST_LOCATION);
  DALI_TEST_EQUALS(minLineOffset, -2.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetGlyphs(&glyph, &position, minLineOffset, 1u, 1u), 0u, TEST_LOCATION);

  view.SetFinalElisionResult(nullptr);
  DALI_TEST_EQUALS(view.GetLayoutSize(), Size(100.0f, 20.0f), TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextViewUncachedEndEllipsisP(void)
{
  UiTestApplication application;
  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetText("Physical ellipsis path with several words and a narrow viewport");
  controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(false);
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(95.0f, 35.0f));

  auto& impl = Text::Controller::Impl::GetImplementation(*controller.Get());
  DALI_TEST_CHECK(impl.mModel->mVisualModel->mGlyphs.Count() > 1u);
  DALI_TEST_CHECK(impl.mModel->mVisualModel->mLines.Count() > 0u);
  DALI_TEST_CHECK(impl.mModel->mVisualModel->mLines[0u].ellipsis);

  Text::View legacyView;
  legacyView.SetVisualModel(impl.mModel->mVisualModel);
  legacyView.SetLogicalModel(impl.mModel->mLogicalModel);
  const Text::Length glyphCount = legacyView.GetNumberOfGlyphs();
  Vector<Text::GlyphInfo> glyphs;
  Vector<Vector2> positions;
  glyphs.Resize(glyphCount);
  positions.Resize(glyphCount);
  float minimumLineOffset = 0.0f;
  const Text::Length visibleGlyphCount =
    legacyView.GetGlyphs(glyphs.Begin(), positions.Begin(), minimumLineOffset, 0u, glyphCount);
  DALI_TEST_CHECK(visibleGlyphCount > 0u);
  DALI_TEST_CHECK(visibleGlyphCount <= glyphCount);
  END_TEST;
}

int UtcDaliTextRendererOwnedEndElisionP(void)
{
  UiTestApplication application;
  for(bool multiLine : {false, true})
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText(multiLine
                          ? "First line of text with enough words to wrap\nSecond line of text with more words\nThird line"
                          : "A long single line of text with enough words to require ellipsis");
    controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(multiLine);
    controller->SetTextElideEnabled(true);
    if(multiLine)
    {
      controller->SetMaximumNumberOfLines(1);
    }
    controller->Relayout(Size(90.0f, multiLine ? 38.0f : 30.0f));

    auto& impl = Text::Controller::Impl::GetImplementation(*controller.Get());
    DALI_TEST_CHECK(impl.mModel->mVisualModel->mLines.Count() > 0u);
    DALI_TEST_CHECK(impl.mModel->mVisualModel->mLines[0u].ellipsis);

    Text::TypesetterPtr typesetter = Text::Typesetter::New(controller->GetRenderTextModel());
    Text::ViewModel* view = typesetter->GetViewModel();
    TextAbstraction::FontClient fontClient = TextAbstraction::FontClient::Get();
    view->EnableFinalGlyphMapping();
    view->ElideGlyphs(fontClient);
    DALI_TEST_CHECK(view->GetNumberOfGlyphs() > 0u);
    DALI_TEST_CHECK(view->GetNumberOfGlyphs() <= impl.mModel->mVisualModel->mGlyphs.Count());
    DALI_TEST_CHECK(view->GetGlyphs() != nullptr);
    DALI_TEST_CHECK(view->GetLayout() != nullptr);
  }
  END_TEST;
}

int UtcDaliTextRendererOwnedEllipsisLineAdvanceP(void)
{
  UiTestApplication           application;
  TextAbstraction::FontClient fontClient = TextAbstraction::FontClient::Get();

  // These deliberately non-contiguous runs isolate the advance sum's line
  // selection. They are not a model produced by a previous production elision.
  // With 15 glyphs the wrong line stays inside the allocation, but its large
  // advances make the result fail deterministically even without sanitizers.
  // With 13 glyphs the same wrong-line sum also exceeds the glyph buffer.
  for(Text::Length sourceCount : {15u, 13u})
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText(std::string(sourceCount, 'a'));
    controller->SetDefaultFontSize(12.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(true);
    controller->SetTextElideEnabled(true);
    controller->Relayout(Size(40.0f, 32.0f));

    auto& impl        = Text::Controller::Impl::GetImplementation(*controller.Get());
    auto  visualModel = impl.mModel->mVisualModel;
    DALI_TEST_EQUALS(visualModel->mGlyphs.Count(), sourceCount, TEST_LOCATION);
    for(Text::GlyphIndex index = 0u; index < sourceCount; ++index)
    {
      visualModel->mGlyphs[index].advance = index < 10u ? 1.0f : 100.0f;
    }
    const Text::LineRun lines[] = {
      {{0u, 2u}, {0u, 2u}, 16.0f, 12.0f, -3.0f, 0.0f, 0.0f, 0.0f, false, false},
      {{5u, 5u}, {5u, 5u}, 40.0f, 12.0f, -3.0f, 0.0f, 0.0f, 0.0f, false, true},
      {{10u, 3u}, {10u, 3u}, 24.0f, 12.0f, -3.0f, 0.0f, 0.0f, 0.0f, false, false},
    };
    visualModel->mLines.Clear();
    for(const Text::LineRun& line : lines)
    {
      visualModel->mLines.PushBack(line);
    }

    const Text::GlyphInfo sourceGlyph    = visualModel->mGlyphs[9u];
    const Vector2         sourcePosition = visualModel->mGlyphPositions[9u];
    const Text::GlyphInfo ellipsisGlyph  = fontClient.GetEllipsisGlyph(fontClient.GetPointSize(sourceGlyph.fontId));
    Text::TypesetterPtr   typesetter     = Text::Typesetter::New(controller->GetRenderTextModel());
    Text::ViewModel*      view           = typesetter->GetViewModel();
    for(unsigned int repeat = 0u; repeat < 2u; ++repeat)
    {
      view->EnableFinalGlyphMapping();
      view->ElideGlyphs(fontClient);
      DALI_TEST_EQUALS(view->GetNumberOfGlyphs(), 10u, TEST_LOCATION);
      DALI_TEST_EQUALS(view->GetEndIndexOfElidedGlyphs(), 9u, TEST_LOCATION);
      DALI_TEST_CHECK(view->GetEndIndexOfElidedGlyphs() < view->GetNumberOfGlyphs());
      DALI_TEST_EQUALS(view->GetEllipsisFinalGlyphIndex(), 9u, TEST_LOCATION);
      DALI_TEST_EQUALS(view->GetGlyphs()[9u].fontId, ellipsisGlyph.fontId, TEST_LOCATION);
      DALI_TEST_EQUALS(view->GetGlyphs()[9u].index, ellipsisGlyph.index, TEST_LOCATION);
      DALI_TEST_EQUALS(view->GetFinalToSourceGlyphIndices()[9u], Text::FinalElisionResult::INVALID_GLYPH_INDEX, TEST_LOCATION);
      DALI_TEST_EQUALS(visualModel->mGlyphs[9u].index, sourceGlyph.index, TEST_LOCATION);
      DALI_TEST_EQUALS(visualModel->mGlyphs[9u].advance, sourceGlyph.advance, TEST_LOCATION);
      DALI_TEST_EQUALS(visualModel->mGlyphPositions[9u], sourcePosition, TEST_LOCATION);
      for(Text::LineIndex index = 0u; index < 3u; ++index)
      {
        DALI_TEST_EQUALS(visualModel->mLines[index].glyphRun.glyphIndex, lines[index].glyphRun.glyphIndex, TEST_LOCATION);
        DALI_TEST_EQUALS(visualModel->mLines[index].glyphRun.numberOfGlyphs, lines[index].glyphRun.numberOfGlyphs, TEST_LOCATION);
      }
    }
  }
  END_TEST;
}

int UtcDaliTextViewUncachedMultilineAndDirectionP(void)
{
  UiTestApplication application;
  const std::array<std::string, 3u> texts{{
    "First paragraph with many words that must wrap before its end. Second sentence continues.",
    "Left to right text and العربية العربية العربية text at the end.",
    "First line\nSecond line contains enough words to wrap\nThird line remains invisible",
  }};

  for(const std::string& source : texts)
  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText(source);
    controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(true);
    controller->SetTextElideEnabled(true);
    controller->SetMaximumNumberOfLines(2);
    controller->Relayout(Size(100.0f, 42.0f));

    auto& impl = Text::Controller::Impl::GetImplementation(*controller.Get());
    const auto& visual = *impl.mModel->mVisualModel;
    DALI_TEST_CHECK(visual.mLines.Count() > 0u);
    DALI_TEST_CHECK(std::any_of(visual.mLines.Begin(),
                                visual.mLines.End(),
                                [](const Text::LineRun& line)
    {
      return line.ellipsis;
    }));

    Text::View view;
    view.SetVisualModel(impl.mModel->mVisualModel);
    view.SetLogicalModel(impl.mModel->mLogicalModel);
    const Text::Length sourceCount = view.GetNumberOfGlyphs();
    Vector<Text::GlyphInfo> glyphs;
    Vector<Vector2> positions;
    glyphs.Resize(sourceCount);
    positions.Resize(sourceCount);
    float minimumLineOffset = 0.0f;
    const Text::Length visibleCount =
      view.GetGlyphs(glyphs.Begin(), positions.Begin(), minimumLineOffset, 0u, sourceCount);
    DALI_TEST_CHECK(visibleCount > 0u);
    DALI_TEST_CHECK(visibleCount <= sourceCount);
  }
  END_TEST;
}

int UtcDaliTextViewResolveFinalElisionP(void)
{
  UiTestApplication application;
  TextAbstraction::FontClient fontClient = TextAbstraction::FontClient::Get();

  {
    Text::ControllerPtr controller = Text::Controller::New();
    controller->SetText("A long single line with enough words to require ellipsis");
    controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
    controller->SetMultiLineEnabled(false);
    controller->SetTextElideEnabled(true);
    controller->Relayout(Size(90.0f, 35.0f));

    auto& impl = Text::Controller::Impl::GetImplementation(*controller.Get());
    Text::View view;
    view.SetVisualModel(impl.mModel->mVisualModel);
    view.SetLogicalModel(impl.mModel->mLogicalModel);
    Text::FinalElisionResult result;
    view.ResolveFinalElision(fontClient, result, 1u);
    DALI_TEST_CHECK(result.resolved);
    DALI_TEST_CHECK(result.textElided);
    DALI_TEST_CHECK(result.glyphs.Count() > 0u);
    DALI_TEST_EQUALS(result.layoutGeneration, 1u, TEST_LOCATION);

    const Text::Length glyphCount = static_cast<Text::Length>(result.glyphs.Count());
    view.ResolveFinalElision(fontClient, result, 1u);
    DALI_TEST_EQUALS(result.glyphs.Count(), glyphCount, TEST_LOCATION);
    view.ResolveFinalElision(fontClient, result, 2u);
    DALI_TEST_EQUALS(result.layoutGeneration, 2u, TEST_LOCATION);
  }
  END_TEST;
}

int UtcDaliTextViewOptionalModelGettersP(void)
{
  UiTestApplication application;
  Text::View empty;
  DALI_TEST_CHECK(!empty.IsTextElideEnabled());
  DALI_TEST_CHECK(!empty.IsCutoutEnabled());
  DALI_TEST_CHECK(!empty.IsMarkupUnderlineSet());
  DALI_TEST_CHECK(!empty.IsMarkupStrikethroughSet());
  DALI_TEST_EQUALS(empty.GetUnderlineHeight(), 0.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetHyphensCount(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetNumberOfBoundedParagraphRuns(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetNumberOfStrikethroughRuns(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetOutlineWidth(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetDashedUnderlineWidth(), 0.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetDashedUnderlineGap(), 0.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetEndIndexOfElidedGlyphs(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!empty.GetHyphens());
  DALI_TEST_CHECK(!empty.GetHyphenIndices());
  DALI_TEST_CHECK(!empty.IsOutlineEnabled());
  DALI_TEST_EQUALS(empty.GetTextColor(), Vector4::ZERO, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetShadowOffset(), Vector2::ZERO, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetShadowColor(), Vector4::ZERO, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetUnderlineColor(), Vector4::ZERO, TEST_LOCATION);
  DALI_TEST_EQUALS(empty.GetOutlineColor(), Vector4::ZERO, TEST_LOCATION);
  DALI_TEST_CHECK(!empty.IsShadowEnabled());
  DALI_TEST_CHECK(!empty.IsUnderlineEnabled());
  DALI_TEST_EQUALS(empty.GetVerticalLineAlignment(), Text::Alignment::CENTER, TEST_LOCATION);

  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetText("Styled view getters");
  controller->Relayout(Size(200.0f, 50.0f));
  auto& impl = Text::Controller::Impl::GetImplementation(*controller.Get());
  Text::View view;
  view.SetVisualModel(impl.mModel->mVisualModel);
  view.SetLogicalModel(impl.mModel->mLogicalModel);
  DALI_TEST_CHECK(view.GetTextBuffer());
  DALI_TEST_CHECK(view.GetHyphensCount() == 0u);
  DALI_TEST_CHECK(view.GetNumberOfBoundedParagraphRuns() == 0u);
  DALI_TEST_CHECK(view.GetBoundedParagraphRuns().Count() == 0u);
  DALI_TEST_CHECK(view.GetNumberOfStrikethroughRuns() == 0u);
  DALI_TEST_CHECK(!view.IsMarkupStrikethroughSet());
  DALI_TEST_CHECK(!view.IsMarkupUnderlineSet());
  DALI_TEST_CHECK(view.GetCharacterSpacing() == 0.0f);
  DALI_TEST_CHECK(view.GetGlyphsToCharacters().Count() > 0u);
  DALI_TEST_CHECK(!view.IsCutoutEnabled());
  DALI_TEST_CHECK(view.GetVerticalLineAlignment() == Text::Alignment::CENTER);
  END_TEST;
}

int UtcDaliTextViewEllipsisTallerThanControlP(void)
{
  UiTestApplication application;
  Text::ControllerPtr controller = Text::Controller::New();
  controller->SetText("Tall ellipsis line with sufficient glyphs to truncate");
  controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
  controller->SetMultiLineEnabled(false);
  controller->SetTextElideEnabled(true);
  controller->Relayout(Size(90.0f, 35.0f));
  auto& impl = Text::Controller::Impl::GetImplementation(*controller.Get());
  auto& visual = *impl.mModel->mVisualModel;
  DALI_TEST_CHECK(visual.mLines.Count() > 0u);
  DALI_TEST_CHECK(visual.mLines[0u].ellipsis);
  const Text::Length glyphCount = static_cast<Text::Length>(visual.mGlyphs.Count());
  DALI_TEST_CHECK(glyphCount > 1u);
  visual.mControlSize.height = 1.0f;

  Text::View view;
  view.SetVisualModel(impl.mModel->mVisualModel);
  view.SetLogicalModel(impl.mModel->mLogicalModel);
  Vector<Text::GlyphInfo> glyphs;
  Vector<Vector2> positions;
  glyphs.Resize(glyphCount);
  positions.Resize(glyphCount);
  float minimumLineOffset = 0.0f;
  const Text::Length visibleCount =
    view.GetGlyphs(glyphs.Begin(), positions.Begin(), minimumLineOffset, 0u, glyphCount);
  DALI_TEST_CHECK(visibleCount <= glyphCount);
  END_TEST;
}

// The removed split-line path once reordered beyond the first bidi paragraph
// at tiny heights. Keep that corpus as an END source-mapping safety regression.
int UtcDaliTextEndEllipsisTwoBidiParagraphsTinyViewportP(void)
{
  UiTestApplication application;
  const std::string source = u8s(u8"Latin אבג العربية 123 first paragraph\nעברית ABC مرحبا second paragraph");
  for(bool multiline : {false, true})
  {
    for(float width : {1.0f, 15.0f, 80.0f})
    {
      for(float height : {1.0f, 18.0f, 45.0f})
      {
        for(auto direction : {LayoutDirection::LEFT_TO_RIGHT, LayoutDirection::RIGHT_TO_LEFT})
        {
          auto controller = Text::Controller::New();
          controller->SetText(source);
          controller->SetDefaultFontSize(18.0f, Text::Controller::PIXEL_SIZE);
          controller->SetMultiLineEnabled(multiline);
          controller->SetTextElideEnabled(true);
          controller->SetMaximumNumberOfLines(2);
          controller->SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
          controller->Relayout(Size(width, height), direction);
          auto&       impl        = Text::Controller::Impl::GetImplementation(*controller.Get());
          const auto  sourceCount = impl.mModel->mVisualModel->mGlyphs.Count();
          const auto* final       = controller->GetFinalElisionResult();
          DALI_TEST_CHECK(final);
          DALI_TEST_CHECK(final->resolved);
          DALI_TEST_EQUALS(final->glyphs.Count(), final->viewGlyphPositions.Count(), TEST_LOCATION);
          DALI_TEST_EQUALS(final->glyphs.Count(), final->finalToSourceGlyphIndices.Count(), TEST_LOCATION);
          for(Text::GlyphIndex index = 0u; index < final->glyphs.Count(); ++index)
          {
            const auto retained = final->finalToSourceGlyphIndices[index];
            DALI_TEST_CHECK(retained == Text::FinalElisionResult::INVALID_GLYPH_INDEX || retained < sourceCount);
            DALI_TEST_CHECK(std::isfinite(final->viewGlyphPositions[index].x));
            DALI_TEST_CHECK(std::isfinite(final->viewGlyphPositions[index].y));
          }
          for(const auto& line : final->lines)
          {
            DALI_TEST_CHECK(line.glyphRun.glyphIndex <= final->glyphs.Count());
            DALI_TEST_CHECK(line.glyphRun.numberOfGlyphs <= final->glyphs.Count() - line.glyphRun.glyphIndex);
          }
        }
      }
    }
  }
  END_TEST;
}

namespace
{
/**
 * @brief Checks that subranges equal full-output slices without writing outside
 * caller buffers, and preserve the cached/uncached minimum-offset contract.
 * @param[in] view View to query; source and resolved-result owners remain alive.
 * @param[in] final Bound result, or nullptr for uncached requests.
 * @return Zero on success; a test failure code otherwise.
 */
int CheckViewGlyphSubranges(Text::View& view, const Text::FinalElisionResult* final)
{
  const Text::Length available = view.GetNumberOfGlyphs();
  Vector<Text::GlyphInfo> reference;
  Vector<Vector2> referencePositions;
  reference.Resize(available + 1u);
  referencePositions.Resize(available + 1u);
  float minimum = -123.5f;
  const Text::Length visible = view.GetGlyphs(reference.Begin(), referencePositions.Begin(), minimum, 0u, available);
  DALI_TEST_CHECK(visible <= available);
  const bool authoritative = final && final->resolved && final->textElided;
  for(Text::GlyphIndex start : {0u, 1u, available / 2u, available ? available - 1u : 0u, visible ? visible - 1u : 0u, available, available + 1u})
  {
    for(Text::Length requested : {0u, 1u, 2u, 10u, available, available + 3u})
    {
      Vector<Text::GlyphInfo> glyphs;
      Vector<Vector2> positions;
      glyphs.Resize(requested + 2u);
      positions.Resize(requested + 2u);
      glyphs[0u].index = glyphs[requested + 1u].index = 0x12345678u;
      positions[0u] = positions[requested + 1u] = Vector2(123.0f, 456.0f);
      float offset = -123.5f;
      const Text::Length count = view.GetGlyphs(glyphs.Begin() + 1u, positions.Begin() + 1u, offset, start, requested);
      DALI_TEST_EQUALS(count, start < visible ? std::min(requested, visible - start) : 0u, TEST_LOCATION);
      DALI_TEST_EQUALS(offset, !authoritative && (requested == 0u || start >= available) ? 0.0f : minimum, TEST_LOCATION);
      for(Text::Length boundary : {0u, requested + 1u})
      {
        DALI_TEST_EQUALS(glyphs[boundary].index, 0x12345678u, TEST_LOCATION);
        DALI_TEST_EQUALS(positions[boundary], Vector2(123.0f, 456.0f), TEST_LOCATION);
      }
      for(Text::Length index = 0u; index < count; ++index)
      {
        const auto& actual = glyphs[index + 1u];
        const auto& expected = reference[start + index];
        DALI_TEST_EQUALS(actual.index, expected.index, TEST_LOCATION);
        DALI_TEST_EQUALS(actual.fontId, expected.fontId, TEST_LOCATION);
        DALI_TEST_EQUALS(actual.width, expected.width, TEST_LOCATION);
        DALI_TEST_EQUALS(actual.height, expected.height, TEST_LOCATION);
        DALI_TEST_EQUALS(actual.xBearing, expected.xBearing, TEST_LOCATION);
        DALI_TEST_EQUALS(actual.yBearing, expected.yBearing, TEST_LOCATION);
        DALI_TEST_EQUALS(actual.advance, expected.advance, TEST_LOCATION);
        DALI_TEST_EQUALS(actual.scaleFactor, expected.scaleFactor, TEST_LOCATION);
        DALI_TEST_CHECK(actual.isItalicRequired == expected.isItalicRequired);
        DALI_TEST_CHECK(actual.isBoldRequired == expected.isBoldRequired);
        DALI_TEST_CHECK(actual.isShaped == expected.isShaped);
        DALI_TEST_CHECK(positions[index + 1u].x == referencePositions[start + index].x);
        DALI_TEST_CHECK(positions[index + 1u].y == referencePositions[start + index].y);
      }
    }
  }
  return 0;
}
} // unnamed namespace

int UtcDaliTextViewGlyphSubrangeBoundsP(void)
{
  UiTestApplication application;
  for(const char* text : {"First line with a long suffix\nSecond line with more words", "ABC אבג العربية 123 text with a long suffix\nNext paragraph"})
  {
    for(bool elide : {false, true})
    {
      for(bool multiline : {false, true})
      {
        Text::ControllerPtr controller = Text::Controller::New();
        controller->SetText(text);
        controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
        controller->SetMultiLineEnabled(multiline);
        controller->SetTextElideEnabled(elide);
        controller->SetMaximumNumberOfLines(2);
        controller->Relayout(Size(95.0f, 65.0f));
        auto& impl = Text::Controller::Impl::GetImplementation(*controller.Get());
        for(bool authoritative : {false, true})
        {
          Text::View view;
          view.SetVisualModel(impl.mModel->mVisualModel);
          view.SetLogicalModel(impl.mModel->mLogicalModel);
          if(authoritative)
          {
            view.SetFinalElisionResult(controller->GetFinalElisionResult());
          }
          const Text::Length available = view.GetNumberOfGlyphs();
          DALI_TEST_CHECK(available > 1u);
          DALI_TEST_EQUALS(CheckViewGlyphSubranges(view, authoritative ? controller->GetFinalElisionResult() : nullptr), 0, TEST_LOCATION);
        }
      }
    }
  }
  END_TEST;
}

int UtcDaliTextViewGlyphSubrangeContractsP(void)
{
  UiTestApplication application;
  const std::array<const char*, 6u> texts{{"", "\n\n", "a\n", "First line\n\nExtraordinary internationalization suffix\n", "אבג דהו العربية 123", "ABC אבג العربية á office suffix\nNext paragraph"}};
  unsigned fixture = 0u;
  for(const char* text : texts)
  {
    for(bool elide : {false, true})
    {
      for(bool multiline : {false, true})
      {
        for(Text::Alignment alignment : {Text::Alignment::START, Text::Alignment::CENTER, Text::Alignment::END})
        {
          ++fixture;
          auto controller = Text::Controller::New();
          controller->SetDefaultFontSize(20.0f, Text::Controller::PIXEL_SIZE);
          controller->SetMultiLineEnabled(multiline);
          controller->SetTextElideEnabled(elide);
          controller->SetHorizontalAlignment(alignment);
          controller->SetVerticalAlignment(alignment);
          controller->SetVerticalLineAlignment(alignment);
          controller->SetDefaultLineSpacing(2.25f);
          controller->SetCharacterSpacing(-1.25f);
          controller->SetLineWrapMode(static_cast<Text::LineWrapMode>(fixture % 4u));
          controller->SetMaximumNumberOfLines(fixture % 3u);
          for(unsigned cycle = 0u; cycle < 3u; ++cycle)
          {
            const std::string source = cycle == 1u ? std::string(text) + "\nAppended text" : text;
            if(fixture % 7u == 0u)
            {
              auto builder = Text::StyledTextBuilder::New(("[x] " + source).c_str());
              builder.SetSpan(Text::ImageSpan::New(Text::ImageAttributes("unused-subrange-image.png", Vector2(24.0f, 28.0f))), 0u, 3u);
              controller->SetStyledText(builder.Build());
            }
            else
            {
              controller->SetText(source);
            }
            controller->Relayout(cycle == 0u ? Size(40.0f, 40.0f) : cycle == 1u ? Size(86.25f, 42.5f) : Size(240.0f, 180.0f));
            auto& impl = Text::Controller::Impl::GetImplementation(*controller.Get());
            Text::View view;
            view.SetVisualModel(impl.mModel->mVisualModel);
            view.SetLogicalModel(impl.mModel->mLogicalModel);
            DALI_TEST_EQUALS(CheckViewGlyphSubranges(view, nullptr), 0, TEST_LOCATION);
            const auto* final = controller->GetFinalElisionResult();
            view.SetFinalElisionResult(final);
            DALI_TEST_EQUALS(CheckViewGlyphSubranges(view, final), 0, TEST_LOCATION);
          }
        }
      }
    }
  }
  Text::View empty;
  DALI_TEST_EQUALS(CheckViewGlyphSubranges(empty, nullptr), 0, TEST_LOCATION);
  auto controller = Text::Controller::New();
  controller->SetText("Shaped text with no laid-out line");
  controller->Relayout(Size(300.0f, 100.0f));
  auto& impl = Text::Controller::Impl::GetImplementation(*controller.Get());
  impl.mModel->mVisualModel->mLines.Clear();
  Text::View view;
  view.SetVisualModel(impl.mModel->mVisualModel);
  view.SetLogicalModel(impl.mModel->mLogicalModel);
  DALI_TEST_EQUALS(CheckViewGlyphSubranges(view, nullptr), 0, TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextLayoutEmptyTrailingParagraphP(void)
{
  UiTestApplication application;
  auto              controller = Text::Controller::New();
  controller->SetText("line\n");
  controller->SetMultiLineEnabled(true);
  controller->SetTextElideEnabled(false);
  controller->Relayout(Size(300.0f, 200.0f));
  auto  model = Text::Controller::Impl::GetImplementation(*controller.Get()).mModel;
  auto& lines = model->mVisualModel->mLines;
  DALI_TEST_EQUALS(lines.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(lines.Back().characterRun.numberOfCharacters, 0u, TEST_LOCATION);
  const Text::LineRun retainedLine = lines[0u];
  lines.Resize(1u);

  // A partial layout at the paragraph end can have no new glyphs, while still
  // needing the empty cursor line. MaximumLines must govern that line as well.
  auto                     fontClient = TextAbstraction::FontClient::Get();
  auto                     bidi       = TextAbstraction::BidirectionalSupport::Get();
  Text::Layout::Parameters parameters(Size(300.0f, 200.0f), model, fontClient, bidi);
  parameters.startGlyphIndex      = static_cast<Text::GlyphIndex>(model->mVisualModel->mGlyphs.Count());
  parameters.isLastNewParagraph   = true;
  parameters.maximumNumberOfLines = 1u;
  Size  size;
  bool  marquee = false;
  auto& engine  = controller->GetLayoutEngine();
  DALI_TEST_CHECK(!engine.LayoutText(parameters, size, false, marquee, false, false));
  DALI_TEST_CHECK(parameters.maximumNumberOfLinesExceeded);
  DALI_TEST_EQUALS(lines.Count(), 1u, TEST_LOCATION);

  parameters.maximumNumberOfLines = static_cast<Text::Length>(Text::MAXIMUM_LINES_UNLIMITED);
  DALI_TEST_CHECK(!engine.LayoutText(parameters, size, false, marquee, false, false));
  DALI_TEST_CHECK(!parameters.maximumNumberOfLinesExceeded);
  DALI_TEST_EQUALS(lines.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(lines[0u].characterRun.characterIndex, retainedLine.characterRun.characterIndex, TEST_LOCATION);
  DALI_TEST_EQUALS(lines[0u].characterRun.numberOfCharacters, retainedLine.characterRun.numberOfCharacters, TEST_LOCATION);
  DALI_TEST_EQUALS(lines[0u].width, retainedLine.width, TEST_LOCATION);
  DALI_TEST_EQUALS(lines.Back().characterRun.characterIndex, model->GetNumberOfCharacters(), TEST_LOCATION);
  DALI_TEST_EQUALS(lines.Back().characterRun.numberOfCharacters, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(lines.Back().glyphRun.glyphIndex, parameters.startGlyphIndex, TEST_LOCATION);
  DALI_TEST_EQUALS(lines.Back().glyphRun.numberOfGlyphs, 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!lines.Back().ellipsis);
  DALI_TEST_CHECK(!engine.LayoutText(parameters, size, false, marquee, false, false));
  DALI_TEST_EQUALS(lines.Count(), 2u, TEST_LOCATION);
  END_TEST;
}

namespace
{
// Feed the real engine fixed glyphs and explicit hyphen opportunities. Neither
// shaping nor the platform hyphenation dictionary chooses the line breaks.
struct MaximumLinesHyphenFixture
{
  TextAbstraction::FontClient           fontClient = TextAbstraction::FontClient::New();
  TextAbstraction::BidirectionalSupport bidi       = TextAbstraction::BidirectionalSupport::New();
  Text::ModelPtr                        model      = Text::Model::New();
  Text::MetricsPtr                      metrics    = Text::Metrics::New(fontClient);
  Text::Layout::Engine                  engine;
  Size                                  size;
  bool                                  exceeded = false;

  MaximumLinesHyphenFixture(Text::LineWrapMode mode, bool retainedHyphens, unsigned length = 16u)
  {
    engine.SetMetrics(metrics);
    engine.SetLayout(Text::Layout::Engine::MULTI_LINE_BOX);
    engine.SetFontPixelSize(20.0f);
    model->mLineWrapMode = mode;
    SetText(retainedHyphens, length);
  }

  void SetText(bool retainedHyphens, unsigned length)
  {
    // Request the common FontClient mock's fixed 20px metrics through the API
    // rather than encoding the mock's FontId.
    const auto fontId  = fontClient.GetFontId(TextAbstraction::FontDescription{}, 20u * fontClient.GetNumberOfPointsPerOneUnitOfPointSize());
    auto&      logical = *model->mLogicalModel;
    auto&      visual  = *model->mVisualModel;
    logical.mText.Clear();
    logical.mLineBreakInfo.Clear();
    visual.mGlyphs.Clear();
    visual.mGlyphsToCharacters.Clear();
    visual.mCharactersToGlyph.Clear();
    visual.mCharactersPerGlyph.Clear();
    visual.mGlyphsPerCharacter.Clear();
    visual.mLines.Clear();
    visual.mGlyphPositions.Clear();
    for(unsigned index = 0u; index < length; ++index)
    {
      logical.mText.PushBack('a' + index % 26u);
      const bool hyphen = index % 2u == 1u && (retainedHyphens || index >= 7u);
      logical.mLineBreakInfo.PushBack(index + 1u == length ? TextAbstraction::LINE_MUST_BREAK : hyphen ? TextAbstraction::LINE_HYPHENATION_BREAK
                                                                                                       : TextAbstraction::LINE_NO_BREAK);
      Text::GlyphInfo glyph;
      glyph.fontId = fontId;
      glyph.index  = index + 1u;
      glyph.width = glyph.advance = 10.0f;
      glyph.height                = 20.0f;
      glyph.xBearing              = 0.0f;
      glyph.yBearing              = 16.0f;
      glyph.scaleFactor           = 1.0f;
      glyph.isItalicRequired      = false;
      glyph.isBoldRequired        = false;
      glyph.isShaped              = false;
      visual.mGlyphs.PushBack(glyph);
      visual.mGlyphsToCharacters.PushBack(index);
      visual.mCharactersToGlyph.PushBack(index);
      visual.mCharactersPerGlyph.PushBack(1u);
      visual.mGlyphsPerCharacter.PushBack(1u);
    }
  }

  void Layout(unsigned maximumLines, bool ellipsis = false, float width = 35.0f)
  {
    auto& visual = *model->mVisualModel;
    visual.mGlyphPositions.Resize(visual.mGlyphs.Count());
    std::fill(visual.mGlyphPositions.Begin(), visual.mGlyphPositions.End(), Vector2::ZERO);
    visual.mControlSize = Size(width, 1000.0f);
    Text::Layout::Parameters parameters(visual.mControlSize, model, fontClient, bidi);
    parameters.numberOfGlyphs         = static_cast<Text::Length>(visual.mGlyphs.Count());
    parameters.estimatedNumberOfLines = 1u;
    parameters.maximumNumberOfLines   = maximumLines;
    bool marquee                      = false;
    size                              = Size::ZERO;
    DALI_TEST_CHECK(engine.LayoutText(parameters, size, ellipsis, marquee, false, false));
    exceeded = parameters.maximumNumberOfLinesExceeded;
    visual.SetLayoutSize(size);
  }
};

void CheckHyphenRecord(const Text::GlyphInfo& actual, const Text::GlyphInfo& expected)
{
  // The common mock initializes only identity and metrics for generated hyphens.
  DALI_TEST_EQUALS(actual.fontId, expected.fontId, TEST_LOCATION);
  DALI_TEST_EQUALS(actual.index, expected.index, TEST_LOCATION);
  DALI_TEST_EQUALS(actual.width, expected.width, TEST_LOCATION);
  DALI_TEST_EQUALS(actual.height, expected.height, TEST_LOCATION);
  DALI_TEST_EQUALS(actual.xBearing, expected.xBearing, TEST_LOCATION);
  DALI_TEST_EQUALS(actual.yBearing, expected.yBearing, TEST_LOCATION);
  DALI_TEST_EQUALS(actual.advance, expected.advance, TEST_LOCATION);
}

void CheckDiscardedHyphen(Text::LineWrapMode mode, bool retainedHyphens)
{
  MaximumLinesHyphenFixture unlimited(mode, retainedHyphens);
  unlimited.Layout(0u);
  const auto& reference = *unlimited.model->mVisualModel;
  DALI_TEST_CHECK(reference.mLines.Count() > 2u);
  const auto&    second         = reference.mLines[1u].glyphRun;
  const auto&    third          = reference.mLines[2u].glyphRun;
  const unsigned retainedEnd    = second.glyphIndex + second.numberOfGlyphs;
  const unsigned candidateEnd   = third.glyphIndex + third.numberOfGlyphs;
  unsigned       retainedCount  = 0u;
  unsigned       candidateCount = 0u;
  for(unsigned record = 0u; record < reference.mHyphen.index.Count(); ++record)
  {
    const auto  index = reference.mHyphen.index[record];
    const auto& glyph = reference.mHyphen.glyph[record];
    DALI_TEST_EQUALS(glyph.width, 10.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
    DALI_TEST_EQUALS(glyph.height, 20.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
    DALI_TEST_EQUALS(glyph.advance, 10.0f, Math::MACHINE_EPSILON_1000, TEST_LOCATION);
    retainedCount += index <= retainedEnd;
    candidateCount += index > retainedEnd && index <= candidateEnd;
  }
  // A nonempty unlimited control proves that the discarded third candidate
  // really creates a hyphen, independently of dictionary availability.
  DALI_TEST_EQUALS(candidateCount, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(retainedCount, retainedHyphens ? 2u : 0u, TEST_LOCATION);
  tet_printf("hyphen mode=%d retained=%u discarded-candidate=%u", static_cast<int>(mode), retainedCount, candidateCount);

  MaximumLinesHyphenFixture clipped(mode, retainedHyphens);
  clipped.Layout(2u);
  const auto& visual = *clipped.model->mVisualModel;
  DALI_TEST_CHECK(clipped.exceeded);
  DALI_TEST_EQUALS(visual.mLines.Count(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(visual.mHyphen.glyph.Count(), retainedCount, TEST_LOCATION);
  DALI_TEST_EQUALS(visual.mHyphen.index.Count(), retainedCount, TEST_LOCATION);
  for(unsigned index = 0u; index < visual.mHyphen.index.Count(); ++index)
  {
    DALI_TEST_CHECK(visual.mHyphen.index[index] <= retainedEnd);
    if(index < retainedCount)
    {
      DALI_TEST_EQUALS(visual.mHyphen.index[index], reference.mHyphen.index[index], TEST_LOCATION);
      CheckHyphenRecord(visual.mHyphen.glyph[index], reference.mHyphen.glyph[index]);
    }
  }
  for(unsigned line = 0u; line < 2u; ++line)
  {
    DALI_TEST_EQUALS(visual.mLines[line].glyphRun.glyphIndex, reference.mLines[line].glyphRun.glyphIndex, TEST_LOCATION);
    DALI_TEST_EQUALS(visual.mLines[line].glyphRun.numberOfGlyphs, reference.mLines[line].glyphRun.numberOfGlyphs, TEST_LOCATION);
    DALI_TEST_EQUALS(visual.mLines[line].width, reference.mLines[line].width, TEST_LOCATION);
    DALI_TEST_CHECK(!visual.mLines[line].ellipsis);
  }
  for(unsigned glyph = 0u; glyph < retainedEnd; ++glyph)
  {
    DALI_TEST_EQUALS(visual.mGlyphPositions[glyph], reference.mGlyphPositions[glyph], TEST_LOCATION);
  }
  float height = Text::GetLineHeight(reference.mLines[0u], false) + Text::GetLineHeight(reference.mLines[1u], true);
  DALI_TEST_EQUALS(clipped.size.height, std::ceil(height), TEST_LOCATION);
  tet_printf("hyphen mode=%d retained=%u candidate=%u final=%u", static_cast<int>(mode), retainedCount, candidateCount, static_cast<unsigned>(visual.mHyphen.index.Count()));
}
} // namespace

int UtcDaliMaximumLinesClipDiscardedHyphenP(void)
{
  tet_infoline("Discard the N+1 candidate's hyphen in MaximumLines CLIP with HYPHENATION");
  CheckDiscardedHyphen(Text::LineWrapMode::HYPHENATION, false);
  END_TEST;
}

int UtcDaliMaximumLinesClipDiscardedHyphenMixedP(void)
{
  tet_infoline("Discard the N+1 candidate's hyphen in MaximumLines CLIP with MIXED wrapping");
  CheckDiscardedHyphen(Text::LineWrapMode::MIXED, false);
  END_TEST;
}

int UtcDaliMaximumLinesClipRetainedHyphensP(void)
{
  tet_infoline("Preserve retained HYPHENATION hyphens when MaximumLines CLIP discards a candidate");
  CheckDiscardedHyphen(Text::LineWrapMode::HYPHENATION, true);
  END_TEST;
}

int UtcDaliMaximumLinesClipRetainedHyphensMixedP(void)
{
  tet_infoline("Preserve retained MIXED hyphens when MaximumLines CLIP discards a candidate");
  CheckDiscardedHyphen(Text::LineWrapMode::MIXED, true);
  END_TEST;
}

int UtcDaliMaximumLinesHyphenPolicyAndRelayoutP(void)
{
  tet_infoline("Keep hyphen records consistent across MaximumLines, wrap policy and repeated layout changes");
  constexpr std::array<unsigned, 6u> limits{{2u, 3u, 0u, 1u, 2u, 0u}};
  MaximumLinesHyphenFixture          reused(Text::LineWrapMode::HYPHENATION, true);
  for(auto mode : {Text::LineWrapMode::HYPHENATION, Text::LineWrapMode::MIXED, Text::LineWrapMode::WORD, Text::LineWrapMode::CHARACTER})
  {
    reused.model->mLineWrapMode = mode;
    for(unsigned repeat = 0u; repeat < 2u; ++repeat)
    {
      for(unsigned step = 0u; step < 6u; ++step)
      {
        const unsigned limit    = limits[step];
        const bool     ellipsis = step == 1u || step == 4u;
        const float    width    = step < 3u ? 35.0f : 45.0f;
        const unsigned length   = repeat ? 24u : 16u;
        if(step == 0u)
        {
          reused.SetText(true, length);
        }
        reused.Layout(limit, ellipsis, width);
        MaximumLinesHyphenFixture fresh(mode, true, length);
        fresh.Layout(limit, ellipsis, width);
        DALI_TEST_CHECK(IsSameVisualGeometry(SnapshotVisualGeometry(*fresh.model->mVisualModel), *reused.model->mVisualModel));
        DALI_TEST_EQUALS(reused.exceeded, fresh.exceeded, TEST_LOCATION);
        const auto& actual   = reused.model->mVisualModel->mHyphen;
        const auto& expected = fresh.model->mVisualModel->mHyphen;
        DALI_TEST_EQUALS(actual.glyph.Count(), actual.index.Count(), TEST_LOCATION);
        DALI_TEST_EQUALS(actual.index.Count(), expected.index.Count(), TEST_LOCATION);
        if(!ellipsis && limit != 0u)
        {
          const auto& lastLine = reused.model->mVisualModel->mLines.Back().glyphRun;
          for(auto index : actual.index)
          {
            DALI_TEST_CHECK(index <= lastLine.glyphIndex + lastLine.numberOfGlyphs);
          }
        }
        for(unsigned index = 0u; index < std::min(actual.index.Count(), expected.index.Count()); ++index)
        {
          DALI_TEST_EQUALS(actual.index[index], expected.index[index], TEST_LOCATION);
          CheckHyphenRecord(actual.glyph[index], expected.glyph[index]);
        }
        if(!ellipsis && (limit == 0u || limit > 2u) && mode == Text::LineWrapMode::HYPHENATION)
        {
          DALI_TEST_CHECK(!actual.index.Empty());
        }
      }
    }
    // The final candidate fits without a hyphen. Rolling back an unchanged
    // count must still preserve a legitimate hyphen on the retained line.
    reused.SetText(true, 5u);
    reused.Layout(1u);
    DALI_TEST_CHECK(reused.exceeded);
    const unsigned retainedCount = (mode == Text::LineWrapMode::HYPHENATION || mode == Text::LineWrapMode::MIXED) ? 1u : 0u;
    DALI_TEST_EQUALS(reused.model->mVisualModel->mHyphen.glyph.Count(), retainedCount, TEST_LOCATION);
    DALI_TEST_EQUALS(reused.model->mVisualModel->mHyphen.index.Count(), retainedCount, TEST_LOCATION);
    reused.Layout(0u);
    DALI_TEST_CHECK(!reused.exceeded);
    DALI_TEST_EQUALS(reused.model->mVisualModel->mLines.Count(), 2u, TEST_LOCATION);
    DALI_TEST_EQUALS(reused.model->mVisualModel->mHyphen.glyph.Count(), retainedCount, TEST_LOCATION);
    DALI_TEST_EQUALS(reused.model->mVisualModel->mHyphen.index.Count(), retainedCount, TEST_LOCATION);

    reused.SetText(false, 7u);
    reused.Layout(2u);
    DALI_TEST_CHECK(reused.exceeded);
    DALI_TEST_CHECK(reused.model->mVisualModel->mHyphen.glyph.Empty());
    DALI_TEST_CHECK(reused.model->mVisualModel->mHyphen.index.Empty());
  }
  END_TEST;
}

int UtcDaliMaximumLinesClipHyphenRasterBoundsP(void)
{
  tet_infoline("Discarded hyphens do not disable cropped blur bounds; retained hyphens keep full bounds");
  for(auto mode : {Text::LineWrapMode::HYPHENATION, Text::LineWrapMode::MIXED})
  {
    MaximumLinesHyphenFixture clipped(mode, false);
    clipped.Layout(2u);
    auto typesetter = Text::Typesetter::New(clipped.model.Get());
    typesetter->SetFontClient(clipped.fontClient);
    auto bounds = typesetter->GetRuntimeBlurLineRasterBounds(Size(35.0f, 1000.0f), 0u);
    DALI_TEST_CHECK(bounds.height > 0u && bounds.height < 1000u);
    // A genuinely retained hyphen still selects the established conservative
    // full raster bounds; clearing the entire hyphen list would break this.
    MaximumLinesHyphenFixture retained(mode, true);
    retained.Layout(2u);
    typesetter = Text::Typesetter::New(retained.model.Get());
    typesetter->SetFontClient(retained.fontClient);
    bounds = typesetter->GetRuntimeBlurLineRasterBounds(Size(35.0f, 1000.0f), 0u);
    DALI_TEST_CHECK(bounds == Rect<uint32_t>(0u, 0u, 35u, 1000u));
  }
  END_TEST;
}
