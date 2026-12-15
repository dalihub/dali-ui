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

#include <dali-ui-foundation/internal/text/controller/text-controller.h>
#include <dali-ui-foundation/internal/text/multi-language-support-impl.h>
#include <dali-ui-foundation/internal/text/shaper.h>
#include <dali-ui-foundation/internal/text/text-geometry.h>
#include <dali-ui-foundation/internal/text/text-model.h>
#include <dali-ui-foundation/internal/text/visual-model-impl.h>
#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-text-abstraction.h>

using namespace Dali;
using namespace Dali::Ui::Text;

void utc_dali_text_shaping_failure_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_text_shaping_failure_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
bool Shape(VisualModel& visual, CharacterIndex missingStart, Length missingCount,
           CharacterIndex start = 0u, GlyphIndex glyphStart = 0u, Length count = 6u, unsigned int failures = 0u)
{
  auto fontClient = TextAbstraction::FontClient::Get();
  auto shaping    = TextAbstraction::Shaping::New();
  TextAbstraction::SetTestShapingFailures(shaping, failures);
  Vector<Character>     text;
  Vector<LineBreakInfo> breaks;
  Vector<FontRun>       fonts;
  for(CharacterIndex index = 0u; index < 6u; ++index)
  {
    text.PushBack('A' + index);
    breaks.PushBack(index == 5u ? TextAbstraction::LINE_MUST_BREAK : TextAbstraction::LINE_NO_BREAK);
    FontRun font{};
    font.characterRun = {index, 1u};
    font.fontId       = index >= missingStart && index < missingStart + missingCount ? 0u : 1u;
    fonts.PushBack(font);
  }
  Vector<ScriptRun> scripts;
  ScriptRun         script{};
  script.characterRun = {0u, 6u};
  script.script       = TextAbstraction::LATIN;
  scripts.PushBack(script);
  Vector<GlyphIndex> paragraphs;
  const bool         shaped = ShapeText(shaping, fontClient, text, breaks, scripts, fonts, start, glyphStart, count,
                                        visual.mGlyphs, visual.mGlyphsToCharacters, visual.mCharactersPerGlyph, paragraphs, {}, {});
  if(!shaped)
  {
    visual.ClearGlyphData();
    return false;
  }
  visual.CreateGlyphsPerCharacterTable(start, glyphStart, count);
  visual.CreateCharacterToGlyphTable(start, glyphStart, count);
  return true;
}

void ExpectCompleteModel(const VisualModel& visual)
{
  DALI_TEST_EQUALS(visual.mGlyphs.Count(), 6u, TEST_LOCATION);
  DALI_TEST_EQUALS(visual.mCharactersPerGlyph.Count(), 6u, TEST_LOCATION);
  DALI_TEST_EQUALS(visual.mGlyphsPerCharacter.Count(), 6u, TEST_LOCATION);
  DALI_TEST_EQUALS(visual.mCharactersToGlyph.Count(), 6u, TEST_LOCATION);
  for(CharacterIndex character = 0u; character < 6u; ++character)
  {
    DALI_TEST_EQUALS(visual.mCharactersToGlyph[character], character, TEST_LOCATION);
    DALI_TEST_EQUALS(visual.mGlyphsToCharacters[character], character, TEST_LOCATION);
    DALI_TEST_EQUALS(visual.mGlyphsPerCharacter[character], 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(visual.mCharactersPerGlyph[character], 1u, TEST_LOCATION);
    DALI_TEST_CHECK(visual.mGlyphs[character].fontId != 0u);
  }
}
} //namespace

int UtcDaliTextShapingFailureDiscardsPartialOutputP(void)
{
  UiTestApplication application;
  for(CharacterIndex start : {0u, 2u, 4u})
  {
    auto visual = VisualModel::New();
    DALI_TEST_CHECK(!Shape(*visual, start, 2u));
    DALI_TEST_CHECK(visual->mGlyphs.Empty());
    DALI_TEST_CHECK(visual->mGlyphsToCharacters.Empty());
    DALI_TEST_CHECK(visual->mCharactersPerGlyph.Empty());
    DALI_TEST_CHECK(visual->mCharactersToGlyph.Empty());
    DALI_TEST_CHECK(visual->mGlyphsPerCharacter.Empty());
    DALI_TEST_CHECK(Shape(*visual, 0u, 0u));
    ExpectCompleteModel(*visual);
  }
  END_TEST;
}

int UtcDaliTextShapingPartialFailureAndRecoveryP(void)
{
  UiTestApplication application;
  auto              visual = VisualModel::New();
  DALI_TEST_CHECK(Shape(*visual, 0u, 0u));
  visual->mGlyphs.Erase(visual->mGlyphs.Begin() + 2u, visual->mGlyphs.Begin() + 4u);
  visual->mGlyphsToCharacters.Erase(visual->mGlyphsToCharacters.Begin() + 2u, visual->mGlyphsToCharacters.Begin() + 4u);
  visual->mCharactersPerGlyph.Erase(visual->mCharactersPerGlyph.Begin() + 2u, visual->mCharactersPerGlyph.Begin() + 4u);
  visual->mGlyphsPerCharacter.Erase(visual->mGlyphsPerCharacter.Begin() + 2u, visual->mGlyphsPerCharacter.Begin() + 4u);
  visual->mCharactersToGlyph.Erase(visual->mCharactersToGlyph.Begin() + 2u, visual->mCharactersToGlyph.Begin() + 4u);
  for(GlyphIndex index = 2u; index < 4u; ++index)
  {
    visual->mGlyphsToCharacters[index] -= 2u;
    visual->mCharactersToGlyph[index] -= 2u;
  }
  visual->mLines.Resize(1u);
  visual->mGlyphPositions.Resize(6u);
  DALI_TEST_CHECK(!Shape(*visual, 2u, 2u, 2u, 2u, 2u));
  DALI_TEST_CHECK(visual->mGlyphs.Empty());
  DALI_TEST_CHECK(visual->mLines.Empty());
  auto model          = Model::New();
  model->mVisualModel = visual;
  model->mLogicalModel->mText.Resize(6u, 'A');
  Vector<Vector2> sizes;
  Vector<Vector2> positions;
  GetTextGeometry(model, 0u, 5u, sizes, positions);
  DALI_TEST_CHECK(sizes.Empty());
  DALI_TEST_CHECK(positions.Empty());
  DALI_TEST_CHECK(Shape(*visual, 0u, 0u));
  ExpectCompleteModel(*visual);
  END_TEST;
}

int UtcDaliTextShapingGlyphIndexZeroIsValidP(void)
{
  UiTestApplication application;
  auto              client  = TextAbstraction::FontClient::Get();
  auto              shaping = TextAbstraction::Shaping::New();
  Vector<Character> text;
  text.PushBack(0u); // The existing shaping mock preserves this as glyph index 0.
  Vector<LineBreakInfo> breaks;
  breaks.PushBack(TextAbstraction::LINE_NO_BREAK);
  Vector<FontRun> fonts;
  FontRun         font{};
  font.fontId       = 1u;
  font.characterRun = {0u, 1u};
  fonts.PushBack(font);
  Vector<ScriptRun> scripts;
  ScriptRun         script{};
  script.script       = TextAbstraction::LATIN;
  script.characterRun = {0u, 1u};
  scripts.PushBack(script);
  auto               visual = VisualModel::New();
  Vector<GlyphIndex> paragraphs;
  DALI_TEST_CHECK(ShapeText(shaping, client, text, breaks, scripts, fonts, 0u, 0u, 1u,
                            visual->mGlyphs, visual->mGlyphsToCharacters, visual->mCharactersPerGlyph, paragraphs, {}, {}));
  DALI_TEST_EQUALS(visual->mGlyphs.Count(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(visual->mGlyphs[0u].fontId, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(visual->mGlyphs[0u].index, 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(visual->mCharactersPerGlyph[0u], 1u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextFontCacheRejectsInvalidIdP(void)
{
  UiTestApplication                                application;
  Dali::Ui::Text::Internal::ValidateFontsPerScript valid;
  valid.Cache(0u);
  DALI_TEST_CHECK(!valid.IsValidFont(0u));
  valid.Cache(1u);
  DALI_TEST_CHECK(valid.IsValidFont(1u));
  Dali::Ui::Text::Internal::DefaultFonts defaults;
  TextAbstraction::FontDescription       description;
  auto                                   client = TextAbstraction::FontClient::Get();
  defaults.Cache(client, description, 0u, "ko-kr");
  DALI_TEST_CHECK(defaults.mFonts.empty());
  defaults.Cache(client, description, 1u, "ko-kr");
  DALI_TEST_EQUALS(defaults.mFonts.size(), 1u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextLocaleInvalidationPerControllerP(void)
{
  UiTestApplication application;
  struct RestoreLocale
  {
    std::string locale{TextAbstraction::GetLocaleFull()};
    std::string language{TextAbstraction::GetLocale()};
    ~RestoreLocale()
    {
      TextAbstraction::SetLocale(language.size() > locale.size() ? language : locale);
    }
  } restoreLocale;
  TextAbstraction::SetLocale("ko_KR");
  auto actor  = Actor::New();
  auto first  = Controller::New(nullptr);
  auto second = Controller::New(nullptr);
  DALI_TEST_CHECK(first->InvalidateLocaleData(actor));
  DALI_TEST_CHECK(second->InvalidateLocaleData(actor));
  TextAbstraction::SetLocale("ja_JP");
  DALI_TEST_CHECK(first->InvalidateLocaleData(actor));
  DALI_TEST_CHECK(second->InvalidateLocaleData(actor));
  DALI_TEST_CHECK(first->InvalidateLocaleData(actor));
  // Repeated notifications invalidate SystemDefault without storing history.
  // Existing request flags coalesce work; explicit models keep their revision.
  DALI_TEST_CHECK(first->GetTextLanguage().empty());
  first->SetTextLanguage("en-US");
  const auto explicitRevision = first->GetRenderRevision();
  TextAbstraction::SetLocale("ko_KR");
  DALI_TEST_CHECK(!first->InvalidateLocaleData(actor));
  DALI_TEST_EQUALS(first->GetRenderRevision(), explicitRevision, TEST_LOCATION);
  DALI_TEST_CHECK(second->InvalidateLocaleData(actor));
  auto createdAfterChange = Controller::New(nullptr);
  DALI_TEST_CHECK(createdAfterChange->InvalidateLocaleData(actor));
  DALI_TEST_CHECK(first->SetTextLanguage(""));
  TextAbstraction::SetLocale("ja_JP");
  DALI_TEST_CHECK(first->InvalidateLocaleData(actor));
  DALI_TEST_CHECK(second->InvalidateLocaleData(actor));
  DALI_TEST_CHECK(createdAfterChange->InvalidateLocaleData(actor));
  END_TEST;
}

int UtcDaliTextFontCacheSyncSignalLifetimeP(void)
{
  UiTestApplication application;
  auto              client      = TextAbstraction::FontClient::Get();
  auto&             signal      = client.FontCacheClearedSignal();
  const auto        connections = signal.GetConnectionCount();
  {
    auto sync = MultilanguageSupport::New(true);
    DALI_TEST_EQUALS(signal.GetConnectionCount(), connections + 1u, TEST_LOCATION);
    auto worker = MultilanguageSupport::New(false);
    DALI_TEST_EQUALS(signal.GetConnectionCount(), connections + 1u, TEST_LOCATION);
    signal.Emit();
  }
  DALI_TEST_EQUALS(signal.GetConnectionCount(), connections, TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextFallbackCacheRequiresSameRequestP(void)
{
  UiTestApplication                application;
  auto                             client = TextAbstraction::FontClient::Get();
  TextAbstraction::FontDescription authored;
  authored.family                           = "Cached family";
  authored.weight                           = TextAbstraction::FontWeight::BOLD;
  const auto                             id = client.GetFontId(authored, 12u * 64u);
  Dali::Ui::Text::Internal::DefaultFonts defaults;
  defaults.Cache(client, authored, id, "en-us");
  const auto pointSize = client.GetPointSize(id);
  DALI_TEST_EQUALS(defaults.FindFont(client, authored, pointSize, 'A', "en-us"), id, TEST_LOCATION);

  DALI_TEST_EQUALS(defaults.FindFont(client, authored, pointSize + 64u, 'A', "en-us"), 0u, TEST_LOCATION);

  auto implicit = authored;
  implicit.family.clear();
  DALI_TEST_EQUALS(defaults.FindFont(client, implicit, pointSize, 'A', "en-us"), 0u, TEST_LOCATION);
  implicit        = authored;
  implicit.weight = TextAbstraction::FontWeight::NONE;
  DALI_TEST_EQUALS(defaults.FindFont(client, implicit, pointSize, 'A', "en-us"), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(defaults.FindFont(client, authored, pointSize, 'A', "ja-jp"), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextFallbackCacheKeepsDistinctEntriesP(void)
{
  UiTestApplication                      application;
  auto                                   client = TextAbstraction::FontClient::Get();
  Dali::Ui::Text::Internal::DefaultFonts defaults;
  TextAbstraction::FontDescription       authored;
  authored.family             = "Cached family";
  const auto id               = client.GetFontId(authored, 12u * 64u);
  const auto next             = client.GetFontId(authored, 24u * 64u);
  auto       otherDescription = authored;
  otherDescription.path       = "another/path";

  defaults.Cache(client, authored, id);
  defaults.Cache(client, authored, id);
  defaults.Cache(client, authored, next);
  defaults.Cache(client, otherDescription, id);
  defaults.Cache(client, authored, id, "en-us");
  defaults.Cache(client, authored, id);

  DALI_TEST_EQUALS(defaults.mFonts.size(), 4u, TEST_LOCATION);
  DALI_TEST_EQUALS(defaults.mFonts[0].fontId, id, TEST_LOCATION);
  DALI_TEST_EQUALS(defaults.mFonts[1].fontId, next, TEST_LOCATION);
  DALI_TEST_EQUALS(defaults.mFonts[2].description.path, otherDescription.path, TEST_LOCATION);
  DALI_TEST_EQUALS(defaults.mFonts[3].language, std::string("en-us"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextFallbackCachePreservesSystemDefaultP(void)
{
  UiTestApplication                application;
  auto                             client = TextAbstraction::FontClient::Get();
  TextAbstraction::FontDescription authored;
  authored.family                             = "Cached family";
  authored.weight                             = TextAbstraction::FontWeight::BOLD;
  authored.width                              = TextAbstraction::FontWidth::CONDENSED;
  authored.slant                              = TextAbstraction::FontSlant::ITALIC;
  const auto                             id   = client.GetFontId(authored, 12u * 64u);
  const auto                             size = client.GetPointSize(id);
  Dali::Ui::Text::Internal::DefaultFonts defaults;
  defaults.Cache(client, authored, id, "en-us");
  TextAbstraction::FontDescription implicit;
  DALI_TEST_EQUALS(defaults.FindFont(client, implicit, size, 'A'), 0u, TEST_LOCATION);
  defaults.Cache(client, authored, id);
  DALI_TEST_EQUALS(defaults.FindFont(client, implicit, size, 'A'), id, TEST_LOCATION);
  DALI_TEST_EQUALS(defaults.FindFont(client, implicit, size, 'A', "en-us"), 0u, TEST_LOCATION);
  implicit.weight = TextAbstraction::FontWeight::NORMAL;
  DALI_TEST_EQUALS(defaults.FindFont(client, implicit, size, 'A'), 0u, TEST_LOCATION);
  implicit        = authored;
  implicit.family = "Another family";
  DALI_TEST_EQUALS(defaults.FindFont(client, implicit, size, 'A'), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextSameFamilyBecomesExplicitP(void)
{
  UiTestApplication application;
  auto              controller = Controller::New(nullptr);
  controller->SetDefaultFontSize(12.0f, Controller::POINT_SIZE);
  controller->SetTextLanguage("ja-JP");
  controller->SetText("Family intent");
  controller->UpdateAfterFontChange("System family");
  controller->GetNaturalSize();
  const auto revision = controller->GetRenderRevision();
  DALI_TEST_CHECK(!controller->IsDefaultFontFamilyDefined());
  controller->SetDefaultFontFamily("System family");
  DALI_TEST_CHECK(controller->IsDefaultFontFamilyDefined());
  DALI_TEST_CHECK(controller->GetRenderRevision() != revision);
  const auto explicitRevision = controller->GetRenderRevision();
  controller->SetDefaultFontFamily("System family");
  DALI_TEST_EQUALS(controller->GetRenderRevision(), explicitRevision, TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextShapingTransientFailureRetryP(void)
{
  UiTestApplication application;
  auto              visual = VisualModel::New();
  // A valid face can temporarily fail. Retry once, then discard partial output.
  DALI_TEST_CHECK(Shape(*visual, 0u, 0u, 0u, 0u, 6u, 1u));
  ExpectCompleteModel(*visual);
  visual->ClearGlyphData();
  DALI_TEST_CHECK(!Shape(*visual, 0u, 0u, 0u, 0u, 6u, 2u));
  DALI_TEST_CHECK(visual->mGlyphs.Empty());
  DALI_TEST_CHECK(visual->mCharactersToGlyph.Empty());
  DALI_TEST_CHECK(Shape(*visual, 0u, 0u));
  ExpectCompleteModel(*visual);
  auto controller = Controller::New();
  controller->SetTextLanguage("sr-RS");
  controller->SetText("Recoverable text");
  auto shaping = TextAbstraction::Shaping::Get();
  TextAbstraction::SetTestShapingFailures(shaping, 2u);
  controller->GetNaturalSize(false);
  DALI_TEST_EQUALS(controller->GetRenderTextModel()->GetNumberOfGlyphs(), 0u, TEST_LOCATION);
  std::string text;
  controller->GetText(text);
  DALI_TEST_EQUALS(text, std::string("Recoverable text"), TEST_LOCATION);
  controller->SetTextLanguage("ru-RU");
  controller->GetNaturalSize(false);
  DALI_TEST_CHECK(controller->GetRenderTextModel()->GetNumberOfGlyphs() > 0u);
  DALI_TEST_EQUALS(TextAbstraction::GetTestShapingLanguage(shaping), std::string("ru-ru"), TEST_LOCATION);
  END_TEST;
}
