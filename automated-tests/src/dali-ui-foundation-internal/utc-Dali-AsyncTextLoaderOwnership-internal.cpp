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

#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-environment-variable.h>
#include <dali-ui/ui-text-abstraction.h>
#include <dali-ui-foundation/internal/text/async-text/async-text-loader.h>
#include <dali-ui-foundation/internal/text/async-text/async-text-manager.h>
#include <map>
#include <memory>
#include <queue>
#include <string>
#include <vector>

// Inspect ownership state without adding hooks to production code.
#define private public
#include <dali-ui-foundation/internal/text/async-text/async-text-loader-impl.h>
#include <dali-ui-foundation/internal/text/async-text/async-text-manager-impl.h>
#undef private

using namespace Dali;

namespace
{
namespace UiText = Dali::Ui::Text;
}

int UtcDaliAsyncTextLoaderCountFromEnvironmentP(void)
{
  constexpr char LOADER_COUNT_ENV[] = "DALI_TEXT_NUMBER_OF_ASYNC_TEXT_LOADER";
  struct LoaderCountCase
  {
    const char* value;
    size_t      expected;
  };
  constexpr LoaderCountCase cases[] = {
    {nullptr, 4u},
    {" \t+7suffix", 7u},
    {"", 1u},
    {"invalid", 1u},
    {"999999999999999999999999999999", 16u},
    {"-999999999999999999999999999999", 1u},
  };

  UiTestApplication application;
  for(const auto& testCase : cases)
  {
    // Leave the variable unset for the first case.
    if(testCase.value)
    {
      EnvironmentVariable::SetTestEnvironmentVariable(LOADER_COUNT_ENV, testCase.value);
    }

    auto manager = UiText::Internal::AsyncTextManager::New();
    DALI_TEST_EQUALS(manager->mAvailableLoaders.size(), testCase.expected, TEST_LOCATION);
  }
  END_TEST;
}

int UtcDaliAsyncTextCustomFontRequestOrderP(void)
{
  UiTestApplication application;
  auto              manager = UiText::AsyncTextManager::Get();
  auto&             impl    = UiText::GetImplementation(manager);
  auto              running = impl.GetAvailableLoader();
  DALI_TEST_CHECK(running);

  std::vector<UiText::AsyncTextLoader> loaders = impl.mAvailableLoaders;
  loaders.push_back(running);
  // Style updates are deferred and coalesced for both idle and busy loaders.
  impl.OnStyleChanged(StyleMonitor(), StyleChange::DEFAULT_FONT_CHANGE);
  impl.OnStyleChanged(StyleMonitor(), StyleChange::DEFAULT_FONT_CHANGE);
  for(auto& loader : loaders)
  {
    auto& state  = UiText::GetImplementation(loader);
    auto& client = state.mModule.GetFontClient();
    DALI_TEST_CHECK(state.mFontConfigurationUpdateNeeded);
    DALI_TEST_EQUALS(TextAbstraction::GetTestSystemDefaultsResetCount(client), 0u, TEST_LOCATION);
    UiText::AsyncTextParameters parameters;
    parameters.text     = "Worker configuration";
    parameters.language = "sr-rs";
    const auto first    = loader.GetNaturalSize(parameters);
    DALI_TEST_CHECK(first.renderedSize.width > 0.0f && first.renderedSize.height > 0.0f);
    DALI_TEST_CHECK(!state.mFontConfigurationUpdateNeeded);
    DALI_TEST_EQUALS(TextAbstraction::GetTestSystemDefaultsResetCount(client), 1u, TEST_LOCATION);
    DALI_TEST_EQUALS(TextAbstraction::GetTestShapingLanguage(state.mModule.GetShaping()), parameters.language, TEST_LOCATION);
    parameters.language = "ru-ru";
    const auto second   = loader.GetNaturalSize(parameters);
    DALI_TEST_EQUALS(second.renderedSize, first.renderedSize, TEST_LOCATION);
    DALI_TEST_EQUALS(TextAbstraction::GetTestShapingLanguage(state.mModule.GetShaping()), parameters.language, TEST_LOCATION);
    DALI_TEST_EQUALS(TextAbstraction::GetTestSystemDefaultsResetCount(client), 1u, TEST_LOCATION);
  }

  // The same font path may be added repeatedly; keep the existing ordering
  // and duplicate semantics for both available and running loaders.
  impl.OnCustomFontAdded("first/font/path");
  impl.OnCustomFontAdded("second/font/path");
  impl.OnCustomFontAdded("first/font/path");

  for(auto& loader : loaders)
  {
    auto& state = UiText::GetImplementation(loader);
    DALI_TEST_EQUALS(state.mCustomFonts.size(), 3u, TEST_LOCATION);
    DALI_TEST_EQUALS(state.mCustomFonts[0], std::string("first/font/path"), TEST_LOCATION);
    DALI_TEST_EQUALS(state.mCustomFonts[1], std::string("second/font/path"), TEST_LOCATION);
    DALI_TEST_EQUALS(state.mCustomFonts[2], std::string("first/font/path"), TEST_LOCATION);
  }

  // Returning/reassigning a loader does not consume or duplicate its requests.
  impl.ReleaseLoader(nullptr, running);
  auto reused = impl.GetAvailableLoader();
  DALI_TEST_CHECK(reused == running);
  DALI_TEST_EQUALS(UiText::GetImplementation(reused).mCustomFonts.size(), 3u, TEST_LOCATION);
  impl.ReleaseLoader(nullptr, reused);
  END_TEST;
}

int UtcDaliAsyncTextLocalePendingCustomFontP(void)
{
  UiTestApplication application;
  auto              manager = UiText::AsyncTextManager::Get();
  auto&             impl    = UiText::GetImplementation(manager);
  // Fix the initial manager locale so the first transition is independent of
  // the host locale. This changes loader state, not the process or OS locale.
  impl.OnLocaleChanged("en_US.UTF-8");
  auto loader = impl.GetAvailableLoader();
  DALI_TEST_CHECK(loader);

  // A running loader becomes locale-pending when its worker returns it.
  impl.OnLocaleChanged("ar_SA.UTF-8");
  impl.ReleaseLoader(nullptr, loader);
  DALI_TEST_EQUALS(impl.mLocaleChangedLoaders.size(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(impl.mLocaleChangedLoaders.front() == loader);

  impl.OnCustomFontAdded("first/font/path");
  impl.OnCustomFontAdded("second/font/path");
  auto& state = UiText::GetImplementation(loader);
  DALI_TEST_EQUALS(state.mCustomFonts.size(), 2u, TEST_LOCATION);

  impl.OnStyleChanged(StyleMonitor(), StyleChange::DEFAULT_FONT_CHANGE);
  DALI_TEST_CHECK(state.mFontConfigurationUpdateNeeded);

  // ClearModule and SetLocale must retain the queue for the next Initialize.
  impl.OnLocaleChanged("he_IL.UTF-8");
  impl.OnLocaleChanged("en_US.UTF-8");
  DALI_TEST_CHECK(impl.mLocaleChangedLoaders.empty());
  DALI_TEST_CHECK(impl.mRunningLoaders.empty());
  DALI_TEST_EQUALS(state.mLocale, std::string("en_US.UTF-8"), TEST_LOCATION);
  DALI_TEST_CHECK(!loader.IsModuleClearNeeded());
  DALI_TEST_CHECK(!loader.IsLocaleUpdateNeeded());
  DALI_TEST_EQUALS(state.mCustomFonts.size(), 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(state.mCustomFonts[0], std::string("first/font/path"), TEST_LOCATION);
  DALI_TEST_EQUALS(state.mCustomFonts[1], std::string("second/font/path"), TEST_LOCATION);
  DALI_TEST_CHECK(state.mFontConfigurationUpdateNeeded);
  END_TEST;
}

int UtcDaliAsyncTextLoaderClearRetainsCapacityP(void)
{
  UiTestApplication application;
  auto              loader = UiText::AsyncTextLoader::New();
  auto&             state  = UiText::GetImplementation(loader);
  auto&             text   = state.mTextModel->mLogicalModel->mText;
  text.Reserve(32u);
  text.PushBack('a');
  const auto capacity = text.Capacity();
  state.ClearTextModelData();
  DALI_TEST_CHECK(text.Empty());
  DALI_TEST_EQUALS(text.Capacity(), capacity, TEST_LOCATION);
  text.PushBack('b');
  DALI_TEST_EQUALS(text[0u], static_cast<UiText::Character>('b'), TEST_LOCATION);
  END_TEST;
}

int UtcDaliAsyncTextShapingFailureRecoveryP(void)
{
  UiTestApplication           application;
  auto                        loader = UiText::AsyncTextLoader::New();
  auto&                       state  = UiText::GetImplementation(loader);
  UiText::AsyncTextParameters parameters;
  parameters.text     = "Recoverable text";
  parameters.language = "sr-rs";
  TextAbstraction::SetTestShapingFailures(state.mModule.GetShaping(), 2u);
  const auto failed = loader.GetNaturalSize(parameters);
  DALI_TEST_EQUALS(failed.renderedSize, Size::ZERO, TEST_LOCATION);
  DALI_TEST_EQUALS(parameters.text, std::string("Recoverable text"), TEST_LOCATION);
  const auto recovered = loader.GetNaturalSize(parameters);
  DALI_TEST_CHECK(recovered.renderedSize.width > 0.0f && recovered.renderedSize.height > 0.0f);
  DALI_TEST_EQUALS(TextAbstraction::GetTestShapingLanguage(state.mModule.GetShaping()), parameters.language, TEST_LOCATION);
  END_TEST;
}
