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

#include <dali-ui-foundation/integration-api/text/input-style.h>
#include <dali-ui-foundation/internal/text/async-text/async-text-loader-impl.h>
#include <dali-ui-foundation/internal/text/controller/text-controller-impl.h>
#include <dali-ui-foundation/internal/text/hyphenator.h>
#include <dali-ui-foundation/internal/text/logical-model-impl.h>
#include <dali-ui-foundation/internal/text/multi-language-support.h>
#define private public
#include <dali-ui-foundation/internal/text/multi-language-support-impl.h>
#undef private
#include <dali-ui-foundation/internal/text/replacement/replacement-processing-source.h>
#include <dali-ui-foundation/public-api/text/styled-text/styled-text.h>
#include <dali-ui-foundation/public-api/views/text-controls/label.h>
#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-event-thread-callback.h>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

using namespace Dali;

namespace Dali
{
namespace EnvironmentVariable
{
void SetTestEnvironmentVariable(const char* variable, const char* value);
}
}
using namespace Dali::Ui;
using namespace Dali::Ui::Text;

void utc_dali_text_logical_model_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_text_logical_model_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

int UtcDaliTextVariationsDefaultAndValidationP(void)
{
  UiTestApplication application;
  auto              controller = Controller::New();
  auto&             logical    = *Controller::Impl::GetImplementation(*controller.Get()).mModel->mLogicalModel;
  DALI_TEST_CHECK(!logical.mVariationsMap);
  DALI_TEST_CHECK(controller->GetVariations().Empty());
  Property::Map output;
  output.Insert("wght", 500.0f);
  controller->GetVariationsMap(output);
  DALI_TEST_CHECK(output.Empty());
  controller->ClearVariationsMap();
  controller->SetText("Hello");
  controller->Relayout(Size(200.0f, 60.0f));
  DALI_TEST_CHECK(!logical.mVariationsMap);

  Vector<FontVariation::Axis> invalid;
  invalid.PushBack(FontVariation::Axis("bad", 400.0f));
  invalid.PushBack(FontVariation::Axis("wght", std::numeric_limits<float>::quiet_NaN()));
  invalid.PushBack(FontVariation::Axis("wdth", std::numeric_limits<float>::infinity()));
  controller->SetVariations(invalid);
  Property::Map invalidMap;
  invalidMap.Insert("bad", 400.0f);
  invalidMap.Insert("wght", "not a number");
  invalidMap.Insert(123, 500.0f);
  controller->SetVariationsMap(invalidMap);
  DALI_TEST_CHECK(!logical.mVariationsMap);

  Vector<FontVariation::Axis> axes;
  axes.PushBack(FontVariation::Axis("wght", 500.0f));
  axes.PushBack(FontVariation::Axis("wdth", 90.0f));
  controller->SetVariations(axes);
  DALI_TEST_EQUALS(controller->GetVariations().Count(), 2u, TEST_LOCATION);
  auto* storage = logical.GetVariationsMap();
  DALI_TEST_CHECK(storage);
  controller->GetVariationsMap(output);
  DALI_TEST_CHECK(output == *storage);
  controller->SetVariations(invalid); // Invalid setter still clears previous content.
  DALI_TEST_CHECK(logical.mVariationsMap.has_value());
  DALI_TEST_CHECK(!logical.GetVariationsMap());
  DALI_TEST_CHECK(!static_cast<const LogicalModel&>(logical).GetVariationsMap());
  controller->GetVariationsMap(output);
  DALI_TEST_CHECK(output.Empty());
  controller->SetVariations(axes);
  DALI_TEST_CHECK(logical.GetVariationsMap() == storage);

  // The Map API accepts non-finite float values; the axes API above rejects them.
  Property::Map nonFinite;
  nonFinite.Insert("wght", std::numeric_limits<float>::quiet_NaN());
  nonFinite.Insert("wdth", std::numeric_limits<float>::infinity());
  controller->SetVariationsMap(nonFinite);
  controller->GetVariationsMap(output);
  float value = 0.0f;
  DALI_TEST_CHECK(output.Find("wght")->Get(value) && std::isnan(value));
  DALI_TEST_CHECK(output.Find("wdth")->Get(value) && std::isinf(value));
  controller->SetVariationsMap(invalidMap);
  DALI_TEST_CHECK(!logical.GetVariationsMap());
  DALI_TEST_CHECK(&*logical.mVariationsMap == storage);
  END_TEST;
}

int UtcDaliTextVariationsReplacementCopyP(void)
{
  UiTestApplication application;
  auto              source = Model::New();
  auto              target = Model::New();
  CopyTextProcessingProperties(*source, *target);
  DALI_TEST_CHECK(!source->mLogicalModel->mVariationsMap);
  DALI_TEST_CHECK(!target->mLogicalModel->mVariationsMap);

  Property::Map values;
  values.Insert("wght", 450.0f);
  values.Insert("wdth", 90.0f);
  source->mLogicalModel->SetVariationsMap(&values);
  CopyTextProcessingProperties(*source, *target);
  auto* targetMap = target->mLogicalModel->GetVariationsMap();
  DALI_TEST_CHECK(*targetMap == values);
  DALI_TEST_CHECK(targetMap != source->mLogicalModel->GetVariationsMap());
  (*source->mLogicalModel->GetVariationsMap())["wght"] = 700.0f;
  DALI_TEST_CHECK(*targetMap == values);

  source->mLogicalModel->SetVariationsMap(nullptr);
  CopyTextProcessingProperties(*source, *target);
  DALI_TEST_CHECK(!target->mLogicalModel->GetVariationsMap());
  DALI_TEST_CHECK(&*target->mLogicalModel->mVariationsMap == targetMap);
  auto fresh = Model::New();
  CopyTextProcessingProperties(*source, *fresh); // Engaged-empty also copies as empty.
  DALI_TEST_CHECK(!fresh->mLogicalModel->mVariationsMap);
  source->mLogicalModel->SetVariationsMap(&values);
  CopyTextProcessingProperties(*source, *target);
  DALI_TEST_CHECK(target->mLogicalModel->GetVariationsMap() == targetMap);
  DALI_TEST_CHECK(*targetMap == values);
  END_TEST;
}

int UtcDaliTextVariationsFontCacheP(void)
{
  UiTestApplication application;
  auto              logical = LogicalModel::New();
  for(char c : std::string("Hello"))
  {
    logical->mText.PushBack(static_cast<Character>(c));
  }
  const auto characterCount = static_cast<Length>(logical->mText.Count());
  auto       support        = MultilanguageSupport::New(false);
  auto       client         = TextAbstraction::FontClient::Get();
  support.SetScripts(logical->mText, 0u, characterCount, logical->mScriptRuns);
  TextAbstraction::FontDescription description;
  description.family  = "DejaVu Sans";
  const auto size     = 12u * client.GetNumberOfPointsPerOneUnitOfPointSize();
  const auto validate = [&](Property::Map* variations)
  {
    Vector<FontRun> fonts;
    support.ValidateFonts(client, logical->mText, logical->mScriptRuns, logical->mFontDescriptionRuns,
                          description, size, 1.0f, 0u, characterCount, fonts, variations, {});
    return fonts.Empty() ? 0u : fonts[0].fontId;
  };
  const auto defaultFont = validate(logical->GetVariationsMap());
  DALI_TEST_CHECK(defaultFont != 0u);
  DALI_TEST_EQUALS(defaultFont, client.GetFontId(description, size, 0u, nullptr), TEST_LOCATION);
  DALI_TEST_CHECK(!logical->mVariationsMap);

  Property::Map reference;
  reference.Insert("wght", 450.0f);
  logical->SetVariationsMap(&reference);
  auto*      map       = logical->GetVariationsMap();
  const auto firstHash = map->GetHash();
  DALI_TEST_EQUALS(firstHash, reference.GetHash(), TEST_LOCATION);
  const auto variedFont = validate(map);
  DALI_TEST_EQUALS(variedFont, client.GetFontId(description, size, 0u, &reference), TEST_LOCATION);
  DALI_TEST_EQUALS(validate(map), variedFont, TEST_LOCATION);
  logical->SetVariationsMap(nullptr);
  DALI_TEST_CHECK(!logical->GetVariationsMap());
  DALI_TEST_EQUALS(validate(logical->GetVariationsMap()), defaultFont, TEST_LOCATION);

  reference["wght"] = 700.0f;
  logical->SetVariationsMap(&reference);
  DALI_TEST_CHECK(logical->GetVariationsMap() == map);
  DALI_TEST_CHECK(map->GetHash() != firstHash);
  const auto otherFont = validate(map);
  DALI_TEST_EQUALS(otherFont, client.GetFontId(description, size, 0u, &reference), TEST_LOCATION);
  DALI_TEST_EQUALS(validate(map), otherFont, TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextVariationsAsyncWorkerReuseP(void)
{
  UiTestApplication application;
  auto              controller = Controller::New();
  Property::Map     values;
  values.Insert("wght", 450.0f);
  values.Insert("wdth", 90.0f);
  controller->SetVariationsMap(values);
  AsyncTextParameters request;
  request.text       = "Hello";
  request.fontFamily = "DejaVu Sans";
  request.fontSize   = 16.0f;
  request.textWidth  = 200.0f;
  request.textHeight = 60.0f;
  request.variationsMap.emplace(*controller->GetVariationsMap());
  controller->ClearVariationsMap();
  DALI_TEST_CHECK(request.variationsMap == values);
  auto loader = AsyncTextLoader::New();
  for(int pass = 0; pass < 4; ++pass)
  {
    if(pass == 1) request.variationsMap.reset();
    if(pass == 2) request.variationsMap.emplace().Insert("wght", 700.0f);
    if(pass == 3)
    {
      ReplacementRunSnapshot replacement;
      replacement.logicalCharacterRange = {1u, 1u};
      replacement.metrics.width         = 20.0f;
      replacement.metrics.height        = 18.0f;
      replacement.occurrenceIdentity    = 1u;
      request.replacementSourceSnapshot.runs.PushBack(replacement);
      request.replacementSourceSnapshot.hasValidReplacementSource = true;
    }
    auto freshLoader  = AsyncTextLoader::New();
    auto freshRequest = request;
    auto expected     = freshLoader.GetNaturalSize(freshRequest);
    auto actual       = loader.GetNaturalSize(request);
    DALI_TEST_EQUALS(actual.renderedSize, expected.renderedSize, 0.001f, TEST_LOCATION);
    DALI_TEST_EQUALS(actual.lineCount, expected.lineCount, TEST_LOCATION);
    if(pass == 3)
    {
      auto* state = Text::GetImplementation(loader).GetReplacementRenderState();
      DALI_TEST_CHECK(state && state->processingModel);
      auto* copied = state->processingModel->mLogicalModel->GetVariationsMap();
      DALI_TEST_CHECK(copied && *copied == *request.variationsMap);
      const Property::Map expectedMap  = *request.variationsMap;
      (*request.variationsMap)["wght"] = 800.0f;
      DALI_TEST_CHECK(*copied == expectedMap);
    }
  }
  END_TEST;
}

int UtcDaliTextVariationsAsyncPendingP(void)
{
  UiTestApplication application;
  TextAbstraction::FontClient::Get();
  auto label = Label::New();
  label.SetRequestedWidth(200.0f);
  label.SetRequestedHeight(60.0f);
  label.SetStyledText(StyledText::FromMarkup("<b>Hello</b>"));
  label.SetAsyncRendering(true);
  application.GetScene().Add(label);
  unsigned int      completed = 0u;
  ConnectionTracker tracker;
  label.AsyncRenderFinishedSignal().Connect(&tracker, [&](Dali::Ui::View, float, float)
  { ++completed; });
  const auto drain = [&]()
  { application.SendNotification(); application.Render(); };
  label.SetFontVariation("wght=450,wdth=90");
  drain(); // Submit before changing the owner while its value snapshot is pending.
  label.SetFontVariation(FontVariation::None());
  label.SetFontVariation("wght=700");
  drain();
  for(int attempt = 0; attempt < 4 && !completed; ++attempt)
  {
    Test::WaitForEventThreadTrigger(1, 5);
    drain();
  }
  DALI_TEST_CHECK(completed > 0u);
  DALI_TEST_EQUALS(label.GetFontVariation().Count(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(label.GetFontVariation()[0].GetValue(), 700.0f, TEST_LOCATION);
  label.SetFontVariation("malformed");
  label.SetFontVariation("");
  DALI_TEST_EQUALS(label.GetFontVariation()[0].GetValue(), 700.0f, TEST_LOCATION);
  completed = 0u;
  label.SetFontVariation(FontVariation::None());
  drain();
  for(int attempt = 0; attempt < 4 && !completed; ++attempt)
  {
    Test::WaitForEventThreadTrigger(1, 5);
    drain();
  }
  DALI_TEST_CHECK(completed > 0u);
  DALI_TEST_CHECK(label.GetFontVariation().Empty());
  label.SetFontVariation("wght=550");
  drain();
  label.Unparent();
  label.Reset(); // Pending work owns values, not this Label's optional map.
  drain();
  END_TEST;
}

int UtcDaliTextLogicalModelRunsAndStyleP(void)
{
  UiTestApplication application;
  LogicalModelPtr model = LogicalModel::New();
  model->mText.PushBack('a');
  model->mText.PushBack('b');
  model->mText.PushBack('c');
  model->mText.PushBack('d');

  ScriptRun script{{1u, 2u}, TextAbstraction::LATIN, false};
  model->mScriptRuns.PushBack(script);
  DALI_TEST_EQUALS(static_cast<int>(model->GetScript(1u)), static_cast<int>(TextAbstraction::LATIN), TEST_LOCATION);
  DALI_TEST_EQUALS(static_cast<int>(model->GetScript(3u)), static_cast<int>(TextAbstraction::UNKNOWN), TEST_LOCATION);
  DALI_TEST_CHECK(!model->GetCharacterDirection(10u));
  model->mCharacterDirections.PushBack(false);
  model->mCharacterDirections.PushBack(true);
  DALI_TEST_CHECK(model->GetCharacterDirection(1u));

  ColorRun color;
  color.characterRun = {0u, 3u};
  color.color = Color::RED;
  model->mColorRuns.PushBack(color);

  char* family = new char[5];
  std::memcpy(family, "Sans", 5u);
  FontDescriptionRun font({0u, 3u}, family, 4u,
                          TextAbstraction::FontWeight::BOLD,
                          TextAbstraction::FontWidth::CONDENSED,
                          TextAbstraction::FontSlant::ITALIC,
                          12 * 64, true, true, true, true, true);
  model->mFontDescriptionRuns.PushBack(font);
  Ui::Integration::Text::InputStyle style;
  model->RetrieveStyle(1u, style);
  DALI_TEST_CHECK(!style.isDefaultColor);
  DALI_TEST_EQUALS(style.textColor, Color::RED, TEST_LOCATION);
  DALI_TEST_EQUALS(style.familyName, std::string("Sans"), TEST_LOCATION);
  DALI_TEST_CHECK(style.isWeightDefined && style.isWidthDefined && style.isSlantDefined && style.isSizeDefined);
  DALI_TEST_EQUALS(style.size, 12.0f, 0.001f, TEST_LOCATION);

  model->UpdateTextStyleRuns(1u, 1);
  model->UpdateTextStyleRuns(1u, -1);
  model->ClearStrikethroughRuns();
  model->ClearUnderlineRuns();
  model->ClearFontDescriptionRuns();
  END_TEST;
}

int UtcDaliTextLogicalModelParagraphAndBidiP(void)
{
  UiTestApplication application;
  LogicalModelPtr model = LogicalModel::New();
  for(uint32_t i = 0u; i < 8u; ++i)
  {
    model->mText.PushBack('a' + i);
    model->mCharacterDirections.PushBack(i % 2u != 0u);
    model->mLineBreakInfo.PushBack((i == 2u || i == 5u || i == 7u)
                                    ? TextAbstraction::LINE_MUST_BREAK
                                    : TextAbstraction::LINE_NO_BREAK);
  }
  model->CreateParagraphInfo(0u, 8u);
  DALI_TEST_EQUALS(model->mParagraphInfo.Count(), 3u, TEST_LOCATION);
  Vector<ParagraphRunIndex> paragraphs;
  model->FindParagraphs(1u, 5u, paragraphs);
  DALI_TEST_EQUALS(paragraphs.Count(), 2u, TEST_LOCATION);
  model->CreateParagraphInfo(3u, 3u);

  BidirectionalLineInfoRun first{};
  first.characterRun = {0u, 4u};
  first.visualToLogicalMap = static_cast<CharacterIndex*>(std::calloc(4u, sizeof(CharacterIndex)));
  first.visualToLogicalMap[0] = 3u;
  first.visualToLogicalMap[1] = 2u;
  first.visualToLogicalMap[2] = 1u;
  first.visualToLogicalMap[3] = 0u;
  first.direction = true;
  first.isIdentity = false;
  model->mBidirectionalLineInfo.PushBack(first);

  BidirectionalLineInfoRun second{};
  second.characterRun = {6u, 2u};
  second.visualToLogicalMap = static_cast<CharacterIndex*>(std::calloc(2u, sizeof(CharacterIndex)));
  second.visualToLogicalMap[0] = 0u;
  second.visualToLogicalMap[1] = 1u;
  second.direction = false;
  second.isIdentity = true;
  model->mBidirectionalLineInfo.PushBack(second);

  DALI_TEST_CHECK(model->FetchBidirectionalLineInfo(1u));
  DALI_TEST_EQUALS(model->GetLogicalCharacterIndex(0u), 3u, TEST_LOCATION);
  DALI_TEST_EQUALS(model->GetLogicalCursorIndex(0u), 4u, TEST_LOCATION);
  DALI_TEST_EQUALS(model->GetLogicalCursorIndex(4u), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!model->FetchBidirectionalLineInfo(5u));
  DALI_TEST_CHECK(model->FetchBidirectionalLineInfo(6u));
  DALI_TEST_EQUALS(model->GetBidirectionalLineInfo(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(!model->FetchBidirectionalLineInfo(20u));

  BoundedParagraphRun bounded;
  bounded.characterRun = {0u, 2u};
  model->mBoundedParagraphRuns.PushBack(bounded);
  CharacterSpacingCharacterRun spacing;
  spacing.characterRun = {0u, 2u};
  model->mCharacterSpacingCharacterRuns.PushBack(spacing);
  DALI_TEST_EQUALS(model->GetNumberOfBoundedParagraphRuns(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(model->GetBoundedParagraphRuns().Count(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(model->GetNumberOfCharacterSpacingCharacterRuns(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(model->GetCharacterSpacingCharacterRuns().Count(), 1u, TEST_LOCATION);
  model->ClearAnchors();
  END_TEST;
}

int UtcDaliMultilanguageScriptAndFontTransitionsP(void)
{
  UiTestApplication application;
  auto support = MultilanguageSupport::New(false);
  auto client = TextAbstraction::FontClient::Get();
  support.SetLocale("th_TH");
  DALI_TEST_EQUALS(support.GetLocale(), std::string("th_TH"), TEST_LOCATION);
  support.IsICULineBreakNeeded({});
  support.SetLocale("en_US");
  DALI_TEST_CHECK(!support.IsICULineBreakNeeded({}));
  support.ClearCache();

  const std::vector<std::vector<Character>> samples =
  {
    {' ', 'A', ' ', 0x05D0u, 0x05D1u, ' ', 'B', '\n', 0x0627u, ' ', '1', ':'},
    {'1', 0xFE0Fu, 0x20E3u, ' ', '2', 0xFE0Eu, 0x20E3u, ' ', 0x1F600u, 'A'},
    {0x0915u, ' ', 0x0E01u, '\n', 0x0410u, ' ', 0x05D0u, ' ', 0x0628u},
    {' ', '\t', '\n', ' ', 'A', ' ', 'B', ' '},
    {'#', 0xFE0Fu, 0x20E3u, ' ', '*', 0x20E3u, ' ', '0', 0xFE0Eu, 0x20E3u},
    {0x2764u, 0xFE0Eu, ' ', 0x2764u, 0xFE0Fu, ' ', 0x1F468u, 0x200Du, 0x1F469u},
    {0x05D0u, ' ', 'A', ' ', 0x0628u, '\n', '1', ':', '2'}
  };
  TextAbstraction::FontDescription defaultFont;
  defaultFont.family = "DejaVu Sans";
  const auto pointSize = 12u * client.GetNumberOfPointsPerOneUnitOfPointSize();

  for(const auto& sample : samples)
  {
    Vector<Character> text;
    for(Character character : sample)
    {
      text.PushBack(character);
    }

    Vector<ScriptRun> scripts;
    support.SetScripts(text, 0u, static_cast<Length>(text.Count()), scripts);
    DALI_TEST_CHECK(!scripts.Empty());
    CharacterIndex next = 0u;
    for(const ScriptRun& run : scripts)
    {
      DALI_TEST_EQUALS(run.characterRun.characterIndex, next, TEST_LOCATION);
      next += run.characterRun.numberOfCharacters;
    }
    DALI_TEST_EQUALS(next, static_cast<CharacterIndex>(text.Count()), TEST_LOCATION);

    Vector<FontDescriptionRun> descriptions;
    Vector<FontRun> fonts;
    support.ValidateFonts(client, text, scripts, descriptions, defaultFont, pointSize, 1.0f,
                          0u, static_cast<Length>(text.Count()), fonts, nullptr, {});
    DALI_TEST_CHECK(!fonts.Empty());
    support.ValidateFonts(client, text, scripts, descriptions, defaultFont, pointSize, 1.0f,
                          0u, static_cast<Length>(text.Count()), fonts, nullptr, {});

    Vector<ScriptRun> incremental;
    const Length firstHalf = static_cast<Length>(text.Count() / 2u);
    support.SetScripts(text, 0u, firstHalf, incremental);
    support.SetScripts(text, firstHalf, static_cast<Length>(text.Count()) - firstHalf, incremental);
    DALI_TEST_CHECK(!incremental.Empty());

    Vector<ScriptRun> revised = scripts;
    support.SetScripts(text, 1u, 1u, revised);
    DALI_TEST_CHECK(!revised.Empty());

    FontDescriptionRun styled;
    styled.characterRun = {1u, 3u};
    styled.weight = TextAbstraction::FontWeight::BOLD;
    styled.weightDefined = true;
    styled.slant = TextAbstraction::FontSlant::ITALIC;
    styled.slantDefined = true;
    descriptions.PushBack(styled);
    fonts.Clear();
    support.ValidateFonts(client, text, scripts, descriptions, defaultFont, pointSize, 1.25f,
                          0u, static_cast<Length>(text.Count()), fonts, nullptr, {});
    DALI_TEST_CHECK(!fonts.Empty());

    Vector<FontRun> incrementalFonts;
    support.ValidateFonts(client, text, scripts, descriptions, defaultFont, pointSize, 1.0f,
                          0u, firstHalf, incrementalFonts, nullptr, {});
    support.ValidateFonts(client, text, scripts, descriptions, defaultFont, pointSize, 1.0f,
                          firstHalf, static_cast<Length>(text.Count()) - firstHalf, incrementalFonts, nullptr, {});
    DALI_TEST_CHECK(!incrementalFonts.Empty());
  }
  END_TEST;
}

int UtcDaliMultilanguageFontLookupCacheAndLocaleP(void)
{
  UiTestApplication application;
  auto support = MultilanguageSupport::New(false);
  auto& impl = Text::GetImplementation(support);
  TextAbstraction::FontDescription description;
  description.family = "DejaVu Sans";

  impl.CacheFontId(description, 100u, 0u, 0u, 0u);
  DALI_TEST_EQUALS(impl.FindCachedFontId(description, 100u, 0u, 0u), 0u, TEST_LOCATION);
  for(uint32_t index = 0u; index < 33u; ++index)
  {
    impl.CacheFontId(description, 100u + index, 0u, 0u, index + 1u);
  }
  DALI_TEST_EQUALS(impl.mFontIdLookupCache.size(), 32u, TEST_LOCATION);
  DALI_TEST_EQUALS(impl.FindCachedFontId(description, 100u, 0u, 0u), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(impl.FindCachedFontId(description, 101u, 0u, 0u), 2u, TEST_LOCATION);
  impl.CacheFontId(description, 101u, 0u, 0u, 99u);
  DALI_TEST_EQUALS(impl.FindCachedFontId(description, 101u, 0u, 0u), 99u, TEST_LOCATION);
  impl.OnLocaleChanged("ko_KR");
  DALI_TEST_EQUALS(support.GetLocale(), std::string("ko_KR"), TEST_LOCATION);
  DALI_TEST_CHECK(impl.mFontIdLookupCache.empty());
  // Font configuration changes invalidate explicit selections as well.
  impl.CacheFontId(description, 101u, 0u, 0u, 99u, "ja-jp");
  impl.OnCustomFontAdded({});
  DALI_TEST_EQUALS(impl.FindCachedFontId(description, 101u, 0u, 0u, "ja-jp"), 0u, TEST_LOCATION);
  impl.CacheFontId(description, 101u, 0u, 0u, 99u, "ja-jp");
  impl.OnStyleChanged({}, Dali::StyleChange::DEFAULT_FONT_SIZE_CHANGE);
  DALI_TEST_EQUALS(impl.FindCachedFontId(description, 101u, 0u, 0u, "ja-jp"), 99u, TEST_LOCATION);
  impl.OnStyleChanged({}, Dali::StyleChange::DEFAULT_FONT_CHANGE);
  DALI_TEST_EQUALS(impl.FindCachedFontId(description, 101u, 0u, 0u, "ja-jp"), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliMultilanguageICULineBreakP(void)
{
  UiTestApplication application;
  EnvironmentVariable::SetTestEnvironmentVariable("DALI_TEXT_ENABLE_ICU", "1");
  auto support = MultilanguageSupport::New(false);
  EnvironmentVariable::SetTestEnvironmentVariable("DALI_TEXT_ENABLE_ICU", "");
  support.SetLocale("th_TH");
  DALI_TEST_CHECK(support.IsICULineBreakNeeded({}));
  TextAbstraction::LineBreakInfo breaks[11]{};
  support.UpdateICULineBreak("hello world", 11u, breaks, {});
  support.SetLocale("en_US");
  DALI_TEST_CHECK(!support.IsICULineBreakNeeded({}));
  DALI_TEST_CHECK(support.IsICULineBreakNeeded("th-th"));
  DALI_TEST_CHECK(!support.IsICULineBreakNeeded("en-us"));
  support.UpdateICULineBreak("hello world", 11u, breaks, "th-th");
  DALI_TEST_EQUALS(support.GetLocale(), std::string("en_US"), TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextLanguageHyphenationDefaultDictionaryP(void)
{
  UiTestApplication application;
  auto              controller  = Controller::New();
  auto&             logical     = *Controller::Impl::GetImplementation(*controller.Get()).mModel->mLogicalModel;
  auto              hyphenation = TextAbstraction::Hyphenation::Get();
  controller->SetMultiLineEnabled(true);
  controller->SetText("internationalisation");

  for(const auto mode : {LineWrapMode::HYPHENATION, LineWrapMode::MIXED})
  {
    controller->SetLineWrapMode(mode);
    controller->Relayout(Size(180.0f, 105.0f));
    DALI_TEST_CHECK(!logical.mText.Empty());
    // Use the backend's actual default dictionary so the test also works without dictionaries.
    const auto expected = GetWordHyphens(hyphenation, logical.mText.Begin(), logical.mText.Count(), nullptr);
    for(const char* language : {"", "en-us", "fr-fr", "fr", "de-de", ""})
    {
      controller->SetTextLanguage(language);
      controller->Relayout(Size(180.0f, 105.0f));
      DALI_TEST_EQUALS(logical.mLineBreakInfo.Count(), logical.mText.Count(), TEST_LOCATION);
      for(CharacterIndex index = 0u; index < logical.mLineBreakInfo.Count(); ++index)
      {
        const bool hasHyphen = logical.mLineBreakInfo[index] == TextAbstraction::LINE_HYPHENATION_BREAK;
        DALI_TEST_EQUALS(hasHyphen, index < expected.Count() && expected[index], TEST_LOCATION);
      }
    }
  }
  END_TEST;
}

int UtcDaliMultilanguageKeycapTextFallbackP(void)
{
  UiTestApplication application;
  auto support = MultilanguageSupport::New(false);
  auto client = TextAbstraction::FontClient::Get();
  Vector<Character> text;
  text.PushBack('1');
  text.PushBack(0xFE0Eu);
  text.PushBack(0x20E3u);

  ScriptRun script;
  script.characterRun = {0u, 3u};
  script.script = TextAbstraction::EMOJI_TEXT;
  script.isRightToLeft = false;
  Vector<ScriptRun> scripts;
  scripts.PushBack(script);
  Vector<FontDescriptionRun> descriptions;
  TextAbstraction::FontDescription fontDescription;
  fontDescription.family = "DejaVu Sans";
  Vector<FontRun> fonts;
  const auto pointSize = 12u * client.GetNumberOfPointsPerOneUnitOfPointSize();
  support.ValidateFonts(client, text, scripts, descriptions, fontDescription, pointSize, 1.0f, 0u, 3u, fonts, nullptr, {});
  DALI_TEST_CHECK(!fonts.Empty());
  END_TEST;
}

int UtcDaliTextVariationsOptionalRequestOwnershipP(void)
{
  UiTestApplication   application;
  auto                controller = Controller::New();
  AsyncTextParameters empty;
  DALI_TEST_CHECK(!empty.variationsMap);
  DALI_TEST_CHECK(!controller->GetVariationsMap());
  Property::Map values;
  values.Insert("wght", 450.0f);
  controller->SetVariationsMap(values);
  AsyncTextParameters request;
  request.variationsMap.emplace(*controller->GetVariationsMap());
  auto copy                        = request;
  (*request.variationsMap)["wght"] = 700.0f;
  controller->ClearVariationsMap();
  DALI_TEST_CHECK(!controller->GetVariationsMap());
  DALI_TEST_CHECK(copy.variationsMap && *copy.variationsMap == values);
  auto moved = std::move(copy);
  DALI_TEST_CHECK(moved.variationsMap && *moved.variationsMap == values);
  controller->SetVariationsMap(values);
  DALI_TEST_CHECK(controller->GetVariationsMap() && *controller->GetVariationsMap() == values);
  END_TEST;
}

int UtcDaliMultilanguageEmptyDefaultListsPreserveExplicitP(void)
{
  UiTestApplication application;
  auto              support = MultilanguageSupport::New(false);
  support.SetLocale("en_US");
  auto&      impl        = Text::GetImplementation(support);
  const auto latin       = TextAbstraction::LATIN;
  const auto arabic      = TextAbstraction::ARABIC;
  auto*&     systemFonts = impl.mDefaultFontPerScriptCache[latin];
  auto*&     mixedFonts  = impl.mDefaultFontPerScriptCache[arabic];
  DALI_TEST_CHECK(!systemFonts && !mixedFonts);
  systemFonts = new Text::Internal::DefaultFonts();
  mixedFonts  = new Text::Internal::DefaultFonts();
  TextAbstraction::FontDescription description;
  description.family = "DejaVu Sans";
  systemFonts->mFonts.push_back({description, 1u, 768u, {}});
  mixedFonts->mFonts.push_back({description, 2u, 768u, "ar"});
  mixedFonts->mFonts.push_back({description, 3u, 768u, {}});
  mixedFonts->mFonts.push_back({description, 4u, 768u, "ja"});
  auto* retained                         = mixedFonts;
  impl.mValidFontsPerScriptCache[arabic] = new Text::Internal::ValidateFontsPerScript();
  impl.mValidFontsPerScriptCache[arabic]->Cache(2u);
  const auto validFonts = impl.mValidFontsPerScriptCache[arabic];

  support.SetLocale("ko_KR");
  DALI_TEST_CHECK(systemFonts == nullptr);
  DALI_TEST_CHECK(mixedFonts == retained);
  DALI_TEST_EQUALS(mixedFonts->mFonts.size(), size_t(2u), TEST_LOCATION);
  DALI_TEST_EQUALS(mixedFonts->mFonts[0].fontId, 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(mixedFonts->mFonts[0].language, std::string("ar"), TEST_LOCATION);
  DALI_TEST_EQUALS(mixedFonts->mFonts[1].fontId, 4u, TEST_LOCATION);
  DALI_TEST_EQUALS(mixedFonts->mFonts[1].language, std::string("ja"), TEST_LOCATION);
  DALI_TEST_CHECK(impl.mValidFontsPerScriptCache[arabic] == validFonts);
  DALI_TEST_CHECK(validFonts->IsValidFont(2u));

  // Font validation remains usable after releasing the default script slot.
  // The mock reports full coverage; real fallback recreation is checked separately.
  auto              client = TextAbstraction::FontClient::Get();
  Vector<Character> text;
  text.PushBack('A');
  Vector<ScriptRun> scripts;
  support.SetScripts(text, 0u, 1u, scripts);
  Vector<FontDescriptionRun> descriptions;
  Vector<FontRun>            fonts;
  support.ValidateFonts(client, text, scripts, descriptions, description, 768u, 1.0f,
                        0u, 1u, fonts, nullptr, {});
  DALI_TEST_CHECK(!fonts.Empty());
  const auto fontId = fonts[0].fontId;
  support.SetLocale("ja_JP");
  DALI_TEST_CHECK(systemFonts == nullptr);
  fonts.Clear();
  support.ValidateFonts(client, text, scripts, descriptions, description, 768u, 1.0f,
                        0u, 1u, fonts, nullptr, {});
  DALI_TEST_CHECK(!fonts.Empty());
  DALI_TEST_EQUALS(fonts[0].fontId, fontId, TEST_LOCATION);
  DALI_TEST_CHECK(mixedFonts == retained && mixedFonts->mFonts.size() == 2u);
  END_TEST;
}
