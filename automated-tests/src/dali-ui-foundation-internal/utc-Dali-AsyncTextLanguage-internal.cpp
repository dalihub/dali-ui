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

#include <dali-ui-foundation/integration-api/label-impl.h>
#include <dali-ui-foundation/internal/text/async-text/async-text-manager-impl.h>
#include <dali-ui-foundation/public-api/views/text-controls/label.h>
#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-async-task-manager.h>
#include <dali-ui/ui-text-abstraction.h>
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/integration-api/core.h>
#include <dali/integration-api/pixel-data-integ.h>
#include <cstring>
#include <thread>
#include <utility>
#include <vector>

using namespace Dali;
namespace UiText = Dali::Ui::Text;

namespace
{
struct LanguageTaskCapture
{
  LanguageTaskCapture()
  {
    Test::AsyncTaskManager::SetTaskCaptureEnabled(true);
  }
  ~LanguageTaskCapture()
  {
    Test::AsyncTaskManager::SetTaskCaptureEnabled(false);
    Test::AsyncTaskManager::TakeCapturedTasks();
  }

  Ui::Internal::TextLoadingTaskPtr Take()
  {
    auto tasks = Test::AsyncTaskManager::TakeCapturedTasks();
    DALI_TEST_EQUALS(tasks.size(), 1u, TEST_LOCATION);
    return Ui::Internal::TextLoadingTaskPtr(static_cast<Ui::Internal::TextLoadingTask*>(tasks.front().Get()));
  }

  void Process(Ui::Internal::TextLoadingTaskPtr task)
  {
    DALI_TEST_CHECK(task && task->IsReady());
    std::thread worker([task]()
    { task->Process(); });
    worker.join();
  }

  void Deliver(Ui::Internal::TextLoadingTaskPtr task)
  {
    auto manager = UiText::AsyncTextManager::Get();
    UiText::GetImplementation(manager).LoadComplete(task);
  }
};
} // namespace

int UtcDaliAsyncTextLanguageSnapshotAndPublicationP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  auto                label = Ui::Label::New("Language snapshot");
  auto&               impl  = static_cast<Ui::Integration::LabelImpl&>(label.GetImplementation());
  DevelActor::SetLanguage(label, "KO_kr.UTF-8");
  label.SetAsyncRendering(true);
  DALI_TEST_CHECK(label.IsAsyncRendering());
  label.SetRequestedWidth(220.0f);
  label.SetRequestedHeight(80.0f);
  unsigned          completed = 0u;
  ConnectionTracker tracker;
  label.AsyncRenderFinishedSignal().Connect(&tracker, [&](Ui::View, float, float)
  { ++completed; });
  application.GetScene().Add(label);
  application.SendNotification();
  application.Render();
  auto first = capture.Take();
  DALI_TEST_CHECK(first);
  DALI_TEST_EQUALS(first->mParameters.language, std::string("ko-kr"), TEST_LOCATION);
  capture.Process(first);

  // The completed result is still waiting for the event-thread callback.
  // A -> B -> A must invalidate it even though the language strings match.
  DevelActor::SetLanguage(label, "ja-JP");
  DevelActor::SetLanguage(label, "ko-KR");
  capture.Deliver(first);
  DALI_TEST_EQUALS(completed, 0u, TEST_LOCATION);
  application.SendNotification();
  application.Render();
  auto latest = capture.Take();
  DALI_TEST_CHECK(latest);
  DALI_TEST_CHECK(latest->GetId() != first->GetId());
  DevelActor::SetLanguage(label, "KO_kr.UTF-8");
  DevelActor::SetLanguage(label, "ja--JP");
  capture.Process(latest);
  capture.Deliver(latest);
  DALI_TEST_EQUALS(completed, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String("ko-kr"), TEST_LOCATION);

  label.SetAsyncRendering(false);
  DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String("ko-kr"), TEST_LOCATION);
  label.SetAsyncRendering(true);
  DevelActor::SetLanguage(label, "");
  DALI_TEST_CHECK(label.IsAsyncRendering());
  application.SendNotification();
  application.Render();
  auto system = capture.Take();
  DALI_TEST_CHECK(system);
  DALI_TEST_CHECK(system->mParameters.language.empty());
  capture.Process(system);
  capture.Deliver(system);
  DALI_TEST_EQUALS(completed, 2u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliAsyncTextLanguageMeasurementSnapshotP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  auto                label     = Ui::Label::New("Measurement language");
  auto&               impl      = static_cast<Ui::Integration::LabelImpl&>(label.GetImplementation());
  unsigned            completed = 0u;
  ConnectionTracker   tracker;
  label.AsyncNaturalSizeComputedSignal().Connect(&tracker, [&](Ui::View, float, float)
  { ++completed; });
  DevelActor::SetLanguage(label, "ja-JP");
  label.RequestAsyncNaturalSize();
  auto first = capture.Take();
  DALI_TEST_CHECK(first);
  DALI_TEST_EQUALS(first->mParameters.language, std::string("ja-jp"), TEST_LOCATION);
  capture.Process(first);
  DevelActor::SetLanguage(label, "zh-TW");
  capture.Deliver(first);
  DALI_TEST_EQUALS(completed, 0u, TEST_LOCATION);
  label.RequestAsyncNaturalSize();
  auto latest = capture.Take();
  DALI_TEST_CHECK(latest);
  DALI_TEST_EQUALS(latest->mParameters.language, std::string("zh-tw"), TEST_LOCATION);
  capture.Process(latest);
  capture.Deliver(latest);
  DALI_TEST_EQUALS(completed, 1u, TEST_LOCATION);
  // An implicit sync-selected family is not an authored request constraint.
  // Conversely, an authored family survives capture with either language mode.
  for(const char* language : {"", "ko-KR", "ja-JP", "sr-RS"})
  {
    for(const char* family : {"", "DejaVu Sans"})
    {
      label.SetFontFamily("");
      DevelActor::SetLanguage(label, "");
      label.GetNaturalSize();
      DevelActor::SetLanguage(label, language);
      label.SetFontFamily(family);
      label.RequestAsyncNaturalSize();
      auto request = capture.Take();
      DALI_TEST_EQUALS(request->mParameters.language, std::string(impl.GetTextLanguage().CStr()), TEST_LOCATION);
      DALI_TEST_EQUALS(request->mParameters.fontFamily, std::string(family), TEST_LOCATION);
      // The queued request owns both values after later component edits.
      label.SetFontFamily("DejaVu Serif");
      DALI_TEST_EQUALS(request->mParameters.fontFamily, std::string(family), TEST_LOCATION);
      capture.Process(request);
      capture.Deliver(request);
    }
  }
  END_TEST;
}

int UtcDaliAsyncTextLanguageDirectionSnapshotP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  auto                label = Ui::Label::New("Latin snapshot");
  label.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  for(auto mode : {UiText::LayoutDirectionMode::LOCALE, UiText::LayoutDirectionMode::CONTENTS, UiText::LayoutDirectionMode::INHERIT})
  {
    DevelActor::SetLanguage(label, "az-Arab");
    label.SetLayoutDirectionMode(mode);
    label.RequestAsyncNaturalSize();
    auto task = capture.Take();
    DALI_TEST_CHECK(task);
    if(task)
    {
      DALI_TEST_EQUALS(task->mParameters.layoutDirectionPolicy, mode, TEST_LOCATION);
      DALI_TEST_EQUALS(task->mParameters.layoutDirection,
                       mode == UiText::LayoutDirectionMode::LOCALE ? LayoutDirection::RIGHT_TO_LEFT : LayoutDirection::LEFT_TO_RIGHT,
                       TEST_LOCATION);
      DevelActor::SetLanguage(label, "ar-Latn");
      DALI_TEST_EQUALS(task->mParameters.language, std::string("az-arab"), TEST_LOCATION);
      capture.Process(task);
      DALI_TEST_CHECK(task->mRenderInfo.renderedSize.width > 0.0f && task->mRenderInfo.renderedSize.height > 0.0f);
      capture.Deliver(task);
    }
  }
  END_TEST;
}

int UtcDaliAsyncTextLanguageHyphenationP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  auto                label = Ui::Label::New("Internationalization localization representation");
  auto&               impl  = static_cast<Ui::Integration::LabelImpl&>(label.GetImplementation());
  label.SetMultiLine(true);
  label.SetLineWrapMode(UiText::LineWrapMode::HYPHENATION);
  unsigned          completed = 0u;
  ConnectionTracker tracker;
  label.AsyncHeightForWidthComputedSignal().Connect(&tracker, [&](Ui::View, float width, float height)
  {
    DALI_TEST_CHECK(width > 0.0f && height > 0.0f);
    ++completed;
  });
  for(const char* language : {"en-US", "sr-Latn-RS", ""})
  {
    DevelActor::SetLanguage(label, language);
    label.RequestAsyncHeightForWidth(100.0f);
    auto task = capture.Take();
    DALI_TEST_EQUALS(task->mParameters.language, std::string(impl.GetTextLanguage().CStr()), TEST_LOCATION);
    DALI_TEST_EQUALS(task->mParameters.lineWrapMode, UiText::LineWrapMode::HYPHENATION, TEST_LOCATION);
    capture.Process(task);
    DALI_TEST_CHECK(task->mRenderInfo.lineCount > 0);
    capture.Deliver(task);
  }
  DALI_TEST_EQUALS(completed, 3u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliAsyncTextSceneConnectionDirectionMeasurementP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  application.GetScene().GetRootLayer().SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  for(const char* language : {"", "en-US", "ar-SA"})
  {
    auto  label = Ui::Label::New("Detached measurement");
    label.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
    label.SetLayoutDirectionMode(UiText::LayoutDirectionMode::LOCALE);
    DevelActor::SetLanguage(label, language);
    unsigned          completed = 0u;
    ConnectionTracker tracker;
    label.AsyncNaturalSizeComputedSignal().Connect(&tracker, [&](Ui::View, float, float)
    { ++completed; });
    label.RequestAsyncNaturalSize();
    auto task = capture.Take();
    capture.Process(task);
    application.GetScene().Add(label);
    capture.Deliver(task);
    // SystemDefault changes from detached LTR to Root RTL. Explicit LOCALE
    // keeps the captured direction, so its independent measurement survives.
    DALI_TEST_EQUALS(completed, *language ? 1u : 0u, TEST_LOCATION);
    label.RequestAsyncNaturalSize();
    auto current = capture.Take();
    DALI_TEST_EQUALS(current->mParameters.layoutDirection,
                     std::string(language) == "en-US" ? LayoutDirection::LEFT_TO_RIGHT : LayoutDirection::RIGHT_TO_LEFT,
                     TEST_LOCATION);
    capture.Process(current);
    capture.Deliver(current);
    DALI_TEST_EQUALS(completed, *language ? 2u : 1u, TEST_LOCATION);
    label.Unparent();
  }
  END_TEST;
}

int UtcDaliAsyncTextSceneReconnectPreservesMeasurementP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  application.GetScene().GetRootLayer().SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  for(bool heightForWidth : {false, true})
  {
    auto label = Ui::Label::New("Same direction measurement");
    label.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
    label.SetLayoutDirectionMode(UiText::LayoutDirectionMode::LOCALE);
    application.GetScene().Add(label);
    unsigned          completed = 0u;
    ConnectionTracker tracker;
    auto&             signal = heightForWidth ? label.AsyncHeightForWidthComputedSignal() : label.AsyncNaturalSizeComputedSignal();
    signal.Connect(&tracker, [&](Ui::View, float, float)
    { ++completed; });
    if(heightForWidth)
    {
      label.RequestAsyncHeightForWidth(120.0f);
    }
    else
    {
      label.RequestAsyncNaturalSize();
    }
    auto task = capture.Take();
    capture.Process(task);
    label.Unparent();
    application.GetScene().Add(label);
    capture.Deliver(task);
    DALI_TEST_EQUALS(completed, 1u, TEST_LOCATION);
    label.Unparent();
  }
  END_TEST;
}

int UtcDaliAsyncTextLanguageMeasurementReentryP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  for(bool heightForWidth : {false, true})
  {
    auto     label     = Ui::Label::New("Reentrant measurement");
    unsigned completed = 0u;
    auto     request   = [&]()
    {
      if(heightForWidth)
      {
        label.RequestAsyncHeightForWidth(120.0f);
      }
      else
      {
        label.RequestAsyncNaturalSize();
      }
    };
    ConnectionTracker tracker;
    auto&             signal = heightForWidth ? label.AsyncHeightForWidthComputedSignal() : label.AsyncNaturalSizeComputedSignal();
    signal.Connect(&tracker, [&](Ui::View, float, float)
    {
      if(++completed == 1u)
      {
        DevelActor::SetLanguage(label, "ja-JP");
        request();
      }
    });
    request();
    auto first = capture.Take();
    capture.Process(first);
    capture.Deliver(first);
    auto second = capture.Take();
    DALI_TEST_CHECK(second && second->GetId() != first->GetId());
    DevelActor::SetLanguage(label, "JA_jp.UTF-8");
    DevelActor::SetLanguage(label, "ja--JP");
    capture.Process(second);
    capture.Deliver(second);
    DALI_TEST_EQUALS(completed, 2u, TEST_LOCATION);
  }
  END_TEST;
}

int UtcDaliAsyncTextRenderCancelPreservesMeasurementsP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  auto                label     = Ui::Label::New("Independent measurements");
  unsigned            completed = 0u;
  ConnectionTracker   tracker;
  label.AsyncNaturalSizeComputedSignal().Connect(&tracker, [&](Ui::View, float, float)
  { ++completed; });
  label.AsyncHeightForWidthComputedSignal().Connect(&tracker, [&](Ui::View, float, float)
  { ++completed; });
  label.SetAsyncRendering(true);
  label.RequestAsyncNaturalSize();
  auto natural = capture.Take();
  capture.Process(natural);
  label.RequestAsyncHeightForWidth(120.0f);
  auto height = capture.Take();
  label.SetAsyncRendering(false);
  label.SetAsyncRendering(true);
  capture.Deliver(natural);
  capture.Process(height);
  capture.Deliver(height);
  DALI_TEST_EQUALS(completed, 2u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliAsyncTextLanguageCancelsWaitingMeasurementP(void)
{
  UiTestApplication                             application;
  LanguageTaskCapture                           capture;
  auto                                          manager = UiText::AsyncTextManager::Get();
  std::vector<Ui::Internal::TextLoadingTaskPtr> blockers;
  // Seventeen requests exhaust even the maximum supported sixteen loaders.
  for(unsigned i = 0u; i < 17u; ++i)
  {
    UiText::AsyncTextParameters parameters;
    parameters.text        = "Occupy loader";
    parameters.requestType = Ui::Integration::Text::Async::COMPUTE_NATURAL_SIZE;
    manager.RequestLoad(std::move(parameters), nullptr);
    blockers.push_back(capture.Take());
  }
  auto              label     = Ui::Label::New("Queued measurement");
  unsigned          completed = 0u;
  ConnectionTracker tracker;
  label.AsyncHeightForWidthComputedSignal().Connect(&tracker, [&](Ui::View, float, float)
  { ++completed; });
  DevelActor::SetLanguage(label, "ko-KR");
  label.RequestAsyncHeightForWidth(120.0f);
  auto stale = capture.Take();
  DALI_TEST_CHECK(stale && !stale->IsReady());
  DevelActor::SetLanguage(label, "ja-JP");
  label.RequestAsyncHeightForWidth(120.0f);
  auto latest = capture.Take();
  for(auto& task : blockers)
  {
    if(!task->IsReady())
    {
      manager.RequestCancel(task->GetId());
    }
  }
  for(auto& task : blockers)
  {
    if(task->IsReady())
    {
      capture.Process(task);
      capture.Deliver(task);
    }
  }
  capture.Deliver(stale);
  DALI_TEST_EQUALS(completed, 0u, TEST_LOCATION);
  capture.Process(latest);
  capture.Deliver(latest);
  DALI_TEST_EQUALS(completed, 1u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliAsyncTextLanguageTransitionMatrixP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  for(unsigned type = 0u; type < 3u; ++type)
  {
    for(unsigned transition = 0u; transition < 8u; ++transition)
    {
      for(unsigned phase = 0u; phase < 3u; ++phase)
      {
        auto              label     = Ui::Label::New("Transition matrix");
        auto&             impl      = static_cast<Ui::Integration::LabelImpl&>(label.GetImplementation());
        unsigned          completed = 0u;
        ConnectionTracker tracker;
        label.SetAsyncRendering(true);
        label.SetLayoutDirectionMode(UiText::LayoutDirectionMode::LOCALE);
        label.SetRequestedWidth(220.0f);
        label.SetRequestedHeight(80.0f);
        DevelActor::SetLanguage(label, transition == 2u ? "" : "ko-KR");
        application.GetScene().Add(label);
        auto& signal = type == 0u ? label.AsyncRenderFinishedSignal() : type == 1u ? label.AsyncNaturalSizeComputedSignal()
                                                                                   : label.AsyncHeightForWidthComputedSignal();
        signal.Connect(&tracker, [&](Ui::View, float, float)
        { ++completed; });
        auto request = [&]()
        {
          if(type == 0u)
          {
            impl.RequestAsyncRenderWithFixedSize(220.0f, 80.0f);
          }
          else if(type == 1u)
          {
            label.RequestAsyncNaturalSize();
          }
          else
          {
            label.RequestAsyncHeightForWidth(120.0f);
          }
        };
        request();
        auto first = capture.Take();
        if(phase != 0u)
        {
          capture.Process(first);
        }
        switch(transition)
        {
          case 0u:
            DevelActor::SetLanguage(label, "ja-JP");
            break;
          case 1u:
            DevelActor::SetLanguage(label, "ja-JP");
            DevelActor::SetLanguage(label, "ko-KR");
            break;
          case 2u:
            DevelActor::SetLanguage(label, "ko-KR");
            break;
          case 3u:
            DevelActor::SetLanguage(label, "");
            break;
          case 4u:
            label.SetAsyncRendering(false);
            label.SetAsyncRendering(true);
            break;
          case 5u:
            label.SetLayoutDirectionMode(UiText::LayoutDirectionMode::INHERIT);
            break;
          case 6u:
            DevelActor::SetLanguage(label, "KO_kr.UTF-8");
            break;
          case 7u:
            DevelActor::SetLanguage(label, "ko--KR");
            break;
        }
        Ui::Internal::TextLoadingTaskPtr latest;
        if(phase == 2u)
        {
          request();
          latest = capture.Take();
        }
        if(phase == 0u)
        {
          capture.Process(first);
        }
        capture.Deliver(first);
        const bool cancelled = phase == 2u || transition < 4u || transition == 5u ||
                               (transition == 4u && type == 0u);
        DALI_TEST_EQUALS(completed, cancelled ? 0u : 1u, TEST_LOCATION);
        if(phase != 2u)
        {
          request();
          latest = capture.Take();
        }
        capture.Process(latest);
        capture.Deliver(latest);
        DALI_TEST_EQUALS(completed, cancelled ? 1u : 2u, TEST_LOCATION);
        label.Unparent();
      }
    }
  }
  END_TEST;
}

int UtcDaliAsyncTextSystemLocaleFinalResultP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  struct RestoreLocale
  {
    std::string locale{TextAbstraction::GetLocaleFull()};
    std::string language{TextAbstraction::GetLocale()};
    ~RestoreLocale()
    {
      TextAbstraction::SetLocale(language.size() > locale.size() ? language : locale);
    }
  } restore;
  auto changeLocale = [](const std::string& locale)
  {
    TextAbstraction::SetLocale(locale);
    Dali::Adaptor::Get().LocaleChangedSignal().Emit(locale);
  };
  for(unsigned type = 0u; type < 3u; ++type)
  {
    for(unsigned transition = 0u; transition < 4u; ++transition)
    {
      for(bool processed : {false, true})
      {
        changeLocale("ko_KR");
        auto  label = Ui::Label::New("Locale result 漢字 бгдпт");
        label.SetAsyncRendering(true);
        application.GetScene().Add(label);
        if(transition == 3u)
        {
          // Explicit and SystemDefault initially resolve to the same language.
          DevelActor::SetLanguage(label, "ko-KR");
        }
        unsigned          completed = 0u;
        Size              published;
        ConnectionTracker tracker;
        auto&             signal = type == 0u ? label.AsyncRenderFinishedSignal() : type == 1u ? label.AsyncNaturalSizeComputedSignal()
                                                                                               : label.AsyncHeightForWidthComputedSignal();
        signal.Connect(&tracker, [&](Ui::View, float width, float height)
        {
          ++completed;
          published = Size(width, height);
        });
        auto request = [type](Ui::Label target)
        {
          if(type == 0u)
          {
            static_cast<Ui::Integration::LabelImpl&>(target.GetImplementation()).RequestAsyncRenderWithFixedSize(220.0f, 80.0f);
          }
          else if(type == 1u)
          {
            target.RequestAsyncNaturalSize();
          }
          else
          {
            target.RequestAsyncHeightForWidth(120.0f);
          }
        };
        request(label);
        auto stale = capture.Take();
        if(processed)
        {
          capture.Process(stale);
        }
        Ui::Internal::TextLoadingTaskPtr middle;
        if(transition == 2u)
        {
          // No component or loader observes B. An existing A result is valid.
          TextAbstraction::SetLocale("ja_JP");
          TextAbstraction::SetLocale("ko_KR");
        }
        else
        {
          changeLocale("ja_JP");
          if(transition == 1u)
          {
            // This task really runs after the manager has applied B. Its
            // completed output must not be published after returning to A.
            request(label);
            middle = capture.Take();
            capture.Process(middle);
            changeLocale("ko_KR");
          }
        }
        if(!processed)
        {
          capture.Process(stale);
        }
        // Deliver before requesting anything else: cancellation cannot rely
        // on replacement by a newer request.
        capture.Deliver(stale);
        if(middle)
        {
          capture.Deliver(middle);
        }
        DALI_TEST_EQUALS(completed, transition < 2u ? 0u : 1u, TEST_LOCATION);
        request(label);
        auto latest = capture.Take();
        capture.Process(latest);
        capture.Deliver(latest);
        DALI_TEST_EQUALS(completed, transition < 2u ? 1u : 2u, TEST_LOCATION);
        DALI_TEST_EQUALS(published, latest->mRenderInfo.renderedSize, TEST_LOCATION);

        // Compare with a fresh control at the final language, including the
        // actual render buffer, rather than a fixed request ID or callback order.
        auto control = Ui::Label::New("Locale result 漢字 бгдпт");
        control.SetAsyncRendering(true);
        application.GetScene().Add(control);
        if(transition == 3u)
        {
          DevelActor::SetLanguage(control, "ko-KR");
        }
        request(control);
        auto reference = capture.Take();
        capture.Process(reference);
        DALI_TEST_EQUALS(latest->mRenderInfo.renderedSize, reference->mRenderInfo.renderedSize, TEST_LOCATION);
        DALI_TEST_EQUALS(latest->mRenderInfo.lineCount, reference->mRenderInfo.lineCount, TEST_LOCATION);
        if(type == 0u)
        {
          auto actual   = latest->mRenderInfo.textPixelData;
          auto expected = reference->mRenderInfo.textPixelData;
          DALI_TEST_CHECK(actual && expected);
          DALI_TEST_EQUALS(actual.GetWidth(), expected.GetWidth(), TEST_LOCATION);
          DALI_TEST_EQUALS(actual.GetHeight(), expected.GetHeight(), TEST_LOCATION);
          const auto actualBuffer   = Dali::Integration::GetPixelDataBuffer(actual);
          const auto expectedBuffer = Dali::Integration::GetPixelDataBuffer(expected);
          DALI_TEST_EQUALS(actualBuffer.bufferSize, expectedBuffer.bufferSize, TEST_LOCATION);
          DALI_TEST_EQUALS(std::memcmp(actualBuffer.buffer, expectedBuffer.buffer, actualBuffer.bufferSize), 0, TEST_LOCATION);
        }
        capture.Deliver(reference);
        control.Unparent();
        label.Unparent();
      }
    }
  }
  END_TEST;
}

int UtcDaliAsyncTextEarlierLocaleSubscriberP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  struct RestoreLocale
  {
    std::string locale{TextAbstraction::GetLocaleFull()};
    std::string language{TextAbstraction::GetLocale()};
    ~RestoreLocale()
    {
      TextAbstraction::SetLocale(language.size() > locale.size() ? language : locale);
    }
  } restore;
  auto pump = [&]()
  {
    application.SendNotification();
    application.Render();
  };
  for(unsigned type = 0u; type < 3u; ++type)
  {
    for(bool detached : {false, true})
    {
      TextAbstraction::SetLocale("ko_KR");
      Ui::Label                        label;
      Ui::Internal::TextLoadingTaskPtr early;
      auto                             request = [type](Ui::Label target)
      {
        if(type == 0u)
        {
          static_cast<Ui::Integration::LabelImpl&>(target.GetImplementation()).RequestAsyncRenderWithFixedSize(220.0f, 80.0f);
        }
        else if(type == 1u)
        {
          target.RequestAsyncNaturalSize();
        }
        else
        {
          target.RequestAsyncHeightForWidth(120.0f);
        }
      };
      ConnectionTracker earlier;
      Dali::Adaptor::Get().LocaleChangedSignal().Connect(&earlier, [&](std::string)
      {
        request(label);
        auto tasks = Test::AsyncTaskManager::TakeCapturedTasks();
        DALI_TEST_CHECK(tasks.size() <= 1u);
        early.Reset();
        if(!tasks.empty())
        {
          early = Ui::Internal::TextLoadingTaskPtr(static_cast<Ui::Internal::TextLoadingTask*>(tasks.front().Get()));
          // Finish B before the later component subscriber can cancel it.
          capture.Process(early);
        }
        else
        {
          // Off-scene render dispatch can be deferred until scene reconnection.
          DALI_TEST_CHECK(detached && type == 0u);
        }
      });
      label = Ui::Label::New("Earlier subscriber 漢字骨直令 бгдпт");
      label.GetNaturalSize(); // Populate an implicit sync default.
      label.SetRequestedWidth(220.0f);
      label.SetRequestedHeight(80.0f);
      label.SetAsyncRendering(type == 0u);
      unsigned          completed = 0u;
      Size              published;
      ConnectionTracker tracker;
      auto&             signal = type == 0u ? label.AsyncRenderFinishedSignal() : type == 1u ? label.AsyncNaturalSizeComputedSignal()
                                                                                             : label.AsyncHeightForWidthComputedSignal();
      signal.Connect(&tracker, [&](Ui::View, float width, float height)
      {
        ++completed;
        published = Size(width, height);
      });
      application.GetScene().Add(label);
      pump();
      if(type == 0u)
      {
        auto initial = capture.Take();
        capture.Process(initial);
        capture.Deliver(initial);
        pump();
        DALI_TEST_CHECK(Test::AsyncTaskManager::TakeCapturedTasks().empty());
      }
      for(const char* locale : {"ja_JP", "ja_JP", "ja_JP.UTF-8", "ko_KR"})
      {
        if(detached)
        {
          label.Unparent();
        }
        completed = 0u;
        TextAbstraction::SetLocale(locale);
        Dali::Adaptor::Get().LocaleChangedSignal().Emit(locale);
        if(early)
        {
          capture.Deliver(early);
        }
        auto latest = early;
        if(detached)
        {
          application.GetScene().Add(label);
        }
        pump();
        auto tasks = Test::AsyncTaskManager::TakeCapturedTasks();
        if(type == 0u)
        {
          // No further text/property/manual request: normal relayout must
          // replace a canceled render, including after scene reconnection.
          DALI_TEST_CHECK(tasks.size() <= 1u);
          if(!tasks.empty())
          {
            latest = Ui::Internal::TextLoadingTaskPtr(static_cast<Ui::Internal::TextLoadingTask*>(tasks.front().Get()));
            capture.Process(latest);
            capture.Deliver(latest);
          }
          DALI_TEST_CHECK(completed >= 1u && completed <= 2u);
        }
        else
        {
          // Measurement remains request based; no implicit replacement is made.
          DALI_TEST_CHECK(tasks.empty());
          const unsigned before = completed;
          request(label);
          latest = capture.Take();
          capture.Process(latest);
          capture.Deliver(latest);
          DALI_TEST_EQUALS(completed, before + 1u, TEST_LOCATION);
        }
        DALI_TEST_EQUALS(published, latest->mRenderInfo.renderedSize, TEST_LOCATION);
        DALI_TEST_CHECK(latest->mParameters.language.empty());
        auto control = Ui::Label::New("Earlier subscriber 漢字骨直令 бгдпт");
        control.SetAsyncRendering(type == 0u);
        control.SetRequestedWidth(220.0f);
        control.SetRequestedHeight(80.0f);
        application.GetScene().Add(control);
        request(control);
        auto reference = capture.Take();
        capture.Process(reference);
        DALI_TEST_EQUALS(latest->mRenderInfo.renderedSize, reference->mRenderInfo.renderedSize, TEST_LOCATION);
        DALI_TEST_EQUALS(latest->mRenderInfo.lineCount, reference->mRenderInfo.lineCount, TEST_LOCATION);
        if(type == 0u)
        {
          auto actual   = latest->mRenderInfo.textPixelData;
          auto expected = reference->mRenderInfo.textPixelData;
          DALI_TEST_CHECK(actual && expected);
          DALI_TEST_EQUALS(actual.GetWidth(), expected.GetWidth(), TEST_LOCATION);
          DALI_TEST_EQUALS(actual.GetHeight(), expected.GetHeight(), TEST_LOCATION);
          auto actualBuffer   = Dali::Integration::GetPixelDataBuffer(actual);
          auto expectedBuffer = Dali::Integration::GetPixelDataBuffer(expected);
          DALI_TEST_EQUALS(actualBuffer.bufferSize, expectedBuffer.bufferSize, TEST_LOCATION);
          DALI_TEST_EQUALS(std::memcmp(actualBuffer.buffer, expectedBuffer.buffer, actualBuffer.bufferSize), 0, TEST_LOCATION);
        }
        capture.Deliver(reference);
        control.Unparent();
        for(unsigned frame = 0u; frame < 3u; ++frame)
        {
          pump();
          DALI_TEST_CHECK(Test::AsyncTaskManager::TakeCapturedTasks().empty());
        }
      }
      label.Unparent();
    }
  }
  END_TEST;
}

int UtcDaliAsyncTextActorLanguageCaptureUsesAppliedLanguageP(void)
{
  UiTestApplication application;
  application.GetCore().SetDefaultLanguage("ar_SA");
  LanguageTaskCapture capture;
  for(unsigned type = 0u; type < 6u; ++type)
  {
    auto  label  = Ui::Label::New("Event driven request");
    auto& impl   = static_cast<Ui::Integration::LabelImpl&>(label.GetImplementation());
    auto  parent = Actor::New();
    parent.Add(label);
    label.SetAsyncRendering(true);
    label.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
    label.SetLayoutDirectionMode(UiText::LayoutDirectionMode::LOCALE);
    label.SetPadding(7.0f, 21.0f, 3.0f, 5.0f);
    if(type >= 2u)
    {
      application.GetScene().Add(parent);
    }
    DevelActor::SetLanguage(parent, "ar_SA"); // Same effective source change is intentionally unobserved.
    auto request = [&]()
    {
      switch(type)
      {
        case 0u:
          label.RequestAsyncNaturalSize();
          break;
        case 1u:
          label.RequestAsyncHeightForWidth(140.0f);
          break;
        case 2u:
          impl.RequestAsyncRenderWithFixedSize(140.0f, 60.0f);
          break;
        case 3u:
          impl.RequestAsyncRenderWithFixedWidth(140.0f, 60.0f);
          break;
        case 4u:
          impl.RequestAsyncRenderWithFixedHeight(140.0f, 60.0f);
          break;
        case 5u:
          impl.RequestAsyncRenderWithConstraints(140.0f, 60.0f);
          break;
      }
    };
    request();
    auto first = capture.Take();
    DALI_TEST_CHECK(impl.GetTextLanguage().Empty());
    DALI_TEST_CHECK(first->mParameters.language.empty());
    DALI_TEST_EQUALS(first->mParameters.layoutDirection, LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
    DALI_TEST_EQUALS(first->mParameters.padding.start, 7.0f, TEST_LOCATION);
    DALI_TEST_EQUALS(first->mParameters.padding.end, 21.0f, TEST_LOCATION);
    capture.Process(first);
    capture.Deliver(first);

    // Scene connection, rather than request capture, applies the explicit source.
    parent.Unparent();
    application.GetScene().Add(parent);
    DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String("ar-sa"), TEST_LOCATION);
    request();
    auto explicitRequest = capture.Take();
    DALI_TEST_EQUALS(explicitRequest->mParameters.language, std::string("ar-sa"), TEST_LOCATION);
    DALI_TEST_EQUALS(explicitRequest->mParameters.layoutDirection, LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
    DALI_TEST_EQUALS(explicitRequest->mParameters.padding.start, 7.0f, TEST_LOCATION);
    DALI_TEST_EQUALS(explicitRequest->mParameters.padding.end, 21.0f, TEST_LOCATION);
    DALI_TEST_EQUALS(label.GetEffectiveLayoutDirection(), LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
    DevelActor::SetLanguage(parent, "ja_JP");
    DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String("ja-jp"), TEST_LOCATION);
    DALI_TEST_EQUALS(explicitRequest->mParameters.language, std::string("ar-sa"), TEST_LOCATION);
    capture.Process(explicitRequest);
    capture.Deliver(explicitRequest);
    parent.Unparent();
  }
  END_TEST;
}

int UtcDaliAsyncTextInheritedLanguageDirectionP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  for(auto mode : {UiText::LayoutDirectionMode::LOCALE, UiText::LayoutDirectionMode::INHERIT})
  {
    for(unsigned type = 0u; type < 3u; ++type)
    {
      auto parent = Actor::New();
      DevelActor::SetLanguage(parent, "ar_SA");
      parent.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
      auto  label = Ui::Label::New("Inherited direction snapshot");
      auto& impl  = static_cast<Ui::Integration::LabelImpl&>(label.GetImplementation());
      label.SetAsyncRendering(true);
      label.SetLayoutDirectionMode(mode);
      label.SetPadding(7.0f, 21.0f, 3.0f, 5.0f);
      parent.Add(label);
      application.GetScene().Add(parent);
      unsigned          completed = 0u;
      ConnectionTracker tracker;
      auto& signal = type == 0u ? label.AsyncRenderFinishedSignal() : type == 1u ? label.AsyncNaturalSizeComputedSignal()
                                                                               : label.AsyncHeightForWidthComputedSignal();
      signal.Connect(&tracker, [&](Ui::View, float, float)
      { ++completed; });
      const auto request = [&]()
      {
        if(type == 0u)
        {
          impl.RequestAsyncRenderWithFixedSize(220.0f, 80.0f);
        }
        else if(type == 1u)
        {
          label.RequestAsyncNaturalSize();
        }
        else
        {
          label.RequestAsyncHeightForWidth(120.0f);
        }
        return capture.Take();
      };
      const auto check = [&](Ui::Internal::TextLoadingTaskPtr task, const char* language, LayoutDirection::Type direction)
      {
        DALI_TEST_EQUALS(task->mParameters.language, std::string(language), TEST_LOCATION);
        DALI_TEST_EQUALS(task->mParameters.layoutDirection, direction, TEST_LOCATION);
        const bool swapped = label.GetEffectiveLayoutDirection() == LayoutDirection::RIGHT_TO_LEFT;
        DALI_TEST_EQUALS(task->mParameters.padding.start, swapped ? 21.0f : 7.0f, TEST_LOCATION);
        DALI_TEST_EQUALS(task->mParameters.padding.end, swapped ? 7.0f : 21.0f, TEST_LOCATION);
      };
      auto first = request();
      check(first, "ar-sa", mode == UiText::LayoutDirectionMode::LOCALE ? LayoutDirection::RIGHT_TO_LEFT : LayoutDirection::LEFT_TO_RIGHT);
      // A waiting request owns its previous language/direction after the event.
      DevelActor::SetLanguage(parent, "ja_JP");
      capture.Process(first);
      capture.Deliver(first);
      DALI_TEST_EQUALS(completed, 0u, TEST_LOCATION);
      auto latest = request();
      check(latest, "ja-jp", LayoutDirection::LEFT_TO_RIGHT);
      capture.Process(latest);
      // A changed padding origin invalidates rendering even if text direction is unchanged.
      // Measurement remains valid when only start/end positions are exchanged.
      parent.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
      capture.Deliver(latest);
      const bool measurementUnaffected = mode == UiText::LayoutDirectionMode::LOCALE && type != 0u;
      DALI_TEST_EQUALS(completed, measurementUnaffected ? 1u : 0u, TEST_LOCATION);
      latest = request();
      check(latest, "ja-jp", mode == UiText::LayoutDirectionMode::LOCALE ? LayoutDirection::LEFT_TO_RIGHT : LayoutDirection::RIGHT_TO_LEFT);
      DevelActor::SetLanguage(parent, "JA_jp.UTF-8");
      DevelActor::SetLanguage(parent, "invalid value");
      capture.Process(latest);
      capture.Deliver(latest);
      DALI_TEST_EQUALS(completed, measurementUnaffected ? 2u : 1u, TEST_LOCATION);
      DALI_TEST_EQUALS(impl.GetTextLanguage(), Dali::String("ja-jp"), TEST_LOCATION);
      parent.Unparent();
    }
  }
  END_TEST;
}

int UtcDaliAsyncTextPaddingDirectionPublicationP(void)
{
  UiTestApplication   application;
  LanguageTaskCapture capture;
  auto                label = Ui::Label::New("abc אבג مرحبا");
  DevelActor::SetLanguage(label, "ar-SA");
  label.SetLayoutDirectionMode(UiText::LayoutDirectionMode::LOCALE);
  label.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  label.SetPadding(10.0f, 30.0f, 5.0f, 7.0f);
  label.SetRequestedWidth(240.0f);
  label.SetRequestedHeight(80.0f);
  label.SetAsyncRendering(true);
  unsigned          completed = 0u;
  ConnectionTracker tracker;
  label.AsyncRenderFinishedSignal().Connect(&tracker, [&](Ui::View, float, float)
  { ++completed; });
  auto render = [&]()
  { application.SendNotification(); application.Render(); };
  application.GetScene().Add(label);
  render();
  auto first = capture.Take();
  DALI_TEST_EQUALS(first->mParameters.padding.start, 10.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(first->mParameters.layoutDirection, LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  capture.Process(first);

  // Actor direction changes while a completed Arabic result is waiting.
  label.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  capture.Deliver(first);
  DALI_TEST_EQUALS(completed, 0u, TEST_LOCATION);
  render();
  auto second = capture.Take();
  DALI_TEST_EQUALS(second->mParameters.padding.start, 30.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(second->mParameters.padding.end, 10.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(second->mParameters.layoutDirection, LayoutDirection::RIGHT_TO_LEFT, TEST_LOCATION);
  // Changing language must cancel old content without changing the inset origin.
  DevelActor::SetLanguage(label, "en-US");
  capture.Process(second);
  capture.Deliver(second);
  DALI_TEST_EQUALS(completed, 0u, TEST_LOCATION);
  render();
  auto latest = capture.Take();
  DALI_TEST_EQUALS(latest->mParameters.padding.start, 30.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(latest->mParameters.layoutDirection, LayoutDirection::LEFT_TO_RIGHT, TEST_LOCATION);
  capture.Process(latest);
  capture.Deliver(latest);
  DALI_TEST_EQUALS(completed, 1u, TEST_LOCATION);
  for(unsigned frame = 0u; frame < 3u; ++frame)
  {
    render();
    DALI_TEST_CHECK(Test::AsyncTaskManager::TakeCapturedTasks().empty());
  }

  // With symmetric padding, changing only the Actor direction needs no new render.
  label.SetPadding(10.0f, 10.0f, 5.0f, 7.0f);
  render();
  auto symmetric = capture.Take();
  capture.Process(symmetric);
  capture.Deliver(symmetric);
  render();
  DALI_TEST_CHECK(Test::AsyncTaskManager::TakeCapturedTasks().empty());
  label.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  render();
  DALI_TEST_CHECK(Test::AsyncTaskManager::TakeCapturedTasks().empty());
  DALI_TEST_EQUALS(completed, 2u, TEST_LOCATION);
  END_TEST;
}
