/*
 * Copyright (c) 2026 Samsung Electronics Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <dali-ui-foundation/dali-ui-foundation.h>
#include <dali-ui-foundation/integration-api/input-editor-impl.h>
#include <dali-ui-foundation/integration-api/input-field-impl.h>
#include <dali-ui-foundation/integration-api/label-impl.h>
#include <dali-ui-foundation/internal/text/async-text/async-text-loader-impl.h>
#include <dali-ui-foundation/internal/text/controller/text-controller-impl.h>
#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-event-thread-callback.h>
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/integration-api/core.h>
#include <initializer_list>
#include <type_traits>
#include <utility>

using namespace Dali;
using namespace Dali::Ui;

void utc_dali_text_layout_direction_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_text_layout_direction_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
constexpr auto LTR = Dali::LayoutDirection::LEFT_TO_RIGHT;
constexpr auto RTL = Dali::LayoutDirection::RIGHT_TO_LEFT;
const Size     BOX(320.0f, 100.0f);

// Inspect the production layout and worker output without changing access
// levels or adding test-only APIs to the library.
template<typename Tag, typename Tag::Type member>
struct MemberAccess
{
  friend typename Tag::Type GetMember(Tag)
  {
    return member;
  }
};

struct LabelController
{
  using Type = Text::ControllerPtr Ui::Integration::LabelImpl::*;
  friend Type                      GetMember(LabelController);
};
struct FieldController
{
  using Type = Text::ControllerPtr Ui::Integration::InputFieldImpl::*;
  friend Type                      GetMember(FieldController);
};
struct EditorController
{
  using Type = Text::ControllerPtr Ui::Integration::InputEditorImpl::*;
  friend Type                      GetMember(EditorController);
};
struct LabelParameters
{
  using Type = Text::AsyncTextParameters (Ui::Integration::LabelImpl::*)(Ui::Integration::Text::Async::RequestType,
                                                                         const Vector2&, const Insets&, Dali::LayoutDirection::Type);
  friend Type GetMember(LabelParameters);
};
struct WorkerModel
{
  using Type = const Text::Model* (Text::Internal::AsyncTextLoader::*)() const;
  friend Type GetMember(WorkerModel);
};

template struct MemberAccess<LabelController, &Ui::Integration::LabelImpl::mController>;
template struct MemberAccess<FieldController, &Ui::Integration::InputFieldImpl::mController>;
template struct MemberAccess<EditorController, &Ui::Integration::InputEditorImpl::mController>;
template struct MemberAccess<LabelParameters, &Ui::Integration::LabelImpl::GetAsyncTextParameters>;
template struct MemberAccess<WorkerModel, &Text::Internal::AsyncTextLoader::GetRenderTextModel>;

Text::ControllerPtr ControllerFor(Label control)
{
  return static_cast<Ui::Integration::LabelImpl&>(GetImpl(control)).*GetMember(LabelController{});
}
Text::ControllerPtr ControllerFor(InputField control)
{
  return static_cast<Ui::Integration::InputFieldImpl&>(GetImpl(control)).*GetMember(FieldController{});
}
Text::ControllerPtr ControllerFor(InputEditor control)
{
  return static_cast<Ui::Integration::InputEditorImpl&>(GetImpl(control)).*GetMember(EditorController{});
}

void CheckAlignment(const Text::Model& model, Dali::LayoutDirection::Type expected)
{
  // Verify actual laid-out text, not just the actor direction property: those
  // properties already reported LTR in the original failing Korean panel.
  const auto& lines = model.mVisualModel->mLines;
  DALI_TEST_EQUALS(lines.Count(), 1u, TEST_LOCATION);
  if(lines.Empty())
  {
    return;
  }
  DALI_TEST_CHECK(lines[0].width > 0.0f && lines[0].width < BOX.width - 100.0f);
  if(expected == LTR)
  {
    DALI_TEST_EQUALS(lines[0].alignmentOffset, 0.0f, 0.01f, TEST_LOCATION);
  }
  else
  {
    DALI_TEST_CHECK(lines[0].alignmentOffset > 100.0f);
  }
}

template<typename Control>
void CheckAlignment(Control control, Dali::LayoutDirection::Type expected)
{
  CheckAlignment(*Text::Controller::Impl::GetImplementation(*ControllerFor(control)).mModel, expected);
}

template<typename Control>
void Configure(Control control)
{
  control.SetRequestedWidth(BOX.width);
  control.SetRequestedHeight(BOX.height);
  control.SetFontSize(16.0f);
  control.SetText("Hello Alex");
  control.SetHorizontalTextAlignment(Text::Alignment::START);
  control.SetLayoutDirectionMode(Text::LayoutDirectionMode::INHERIT);
}

void Relayout(UiTestApplication& application)
{
  application.SendNotification();
  application.Render();
}

void SetRootDirection(UiTestApplication& application, Dali::LayoutDirection::Type direction)
{
  // Reproduce the root-direction update and locale notification delivered by
  // SetApplicationLocale(), without mutating the test process's C locale.
  application.GetScene().GetRootLayer().SetLayoutDirection(direction);
  application.GetAdaptor().LocaleChangedSignal().Emit(direction == RTL ? "ar_AE" : "en_US");
  Relayout(application);
}

View Panel(Dali::LayoutDirection::Type direction)
{
  View panel = View::New();
  panel.SetRequestedWidth(BOX.width);
  panel.SetRequestedHeight(BOX.height);
  panel.SetLayoutDirection(direction);
  return panel;
}

template<typename Control>
void FixedLtrBoundary(UiTestApplication& application, Control control, bool initiallyRtl)
{
  SetRootDirection(application, initiallyRtl ? RTL : LTR);
  View panel = Panel(LTR);
  Configure(control);
  unsigned          directionChanges = 0u;
  ConnectionTracker tracker;
  control.LayoutDirectionChangedSignal().Connect(&tracker, [&directionChanges](Actor, Dali::LayoutDirection::Type)
  {
    ++directionChanges;
  });
  panel.Add(control);
  application.GetScene().Add(panel);
  Relayout(application);
  CheckAlignment(control, LTR);

  for(auto direction : {RTL, LTR, RTL, LTR})
  {
    SetRootDirection(application, direction);
    DALI_TEST_EQUALS(control.GetEffectiveLayoutDirection(), LTR, TEST_LOCATION);
    DALI_TEST_EQUALS(directionChanges, 0u, TEST_LOCATION);
    CheckAlignment(control, LTR);
  }
  panel.Unparent();
}

template<typename Control>
void PolicyMatrix(UiTestApplication& application, Control control)
{
  Configure(control);
  View panel = Panel(LTR);
  panel.Add(control);
  application.GetScene().Add(panel);
  for(auto rootDirection : {LTR, RTL})
  {
    for(auto panelDirection : {LTR, RTL, Dali::LayoutDirection::INHERIT})
    {
      panel.SetLayoutDirection(panelDirection);
      SetRootDirection(application, rootDirection);
      for(auto mode : {Text::LayoutDirectionMode::INHERIT, Text::LayoutDirectionMode::LOCALE, Text::LayoutDirectionMode::CONTENTS})
      {
        control.SetLayoutDirectionMode(mode);
        Relayout(application);
        const auto expected = mode == Text::LayoutDirectionMode::CONTENTS ? LTR
                              : mode == Text::LayoutDirectionMode::LOCALE ? rootDirection
                                                                          : panel.GetEffectiveLayoutDirection();
        CheckAlignment(control, expected);
      }
    }
  }
  panel.Unparent();
}
} // namespace

int UtcDaliTextLayoutDirectionFixedLtrBoundaryP(void)
{
  UiTestApplication application;
  FixedLtrBoundary(application, Label::New(), false);
  END_TEST;
}

int UtcDaliTextLayoutDirectionInputFieldFixedLtrBoundaryP(void)
{
  UiTestApplication application;
  FixedLtrBoundary(application, InputField::New(), false);
  END_TEST;
}

int UtcDaliTextLayoutDirectionInputEditorFixedLtrBoundaryP(void)
{
  UiTestApplication application;
  FixedLtrBoundary(application, InputEditor::New(), false);
  END_TEST;
}

int UtcDaliTextLayoutDirectionInitiallyRtlSceneP(void)
{
  UiTestApplication application;
  FixedLtrBoundary(application, Label::New(), true);
  END_TEST;
}

int UtcDaliTextLayoutDirectionInputFieldInitiallyRtlSceneP(void)
{
  UiTestApplication application;
  FixedLtrBoundary(application, InputField::New(), true);
  END_TEST;
}

int UtcDaliTextLayoutDirectionInputEditorInitiallyRtlSceneP(void)
{
  UiTestApplication application;
  FixedLtrBoundary(application, InputEditor::New(), true);
  END_TEST;
}

int UtcDaliTextLayoutDirectionPolicyMatrixP(void)
{
  UiTestApplication application;
  PolicyMatrix(application, Label::New());
  PolicyMatrix(application, InputField::New());
  PolicyMatrix(application, InputEditor::New());
  END_TEST;
}

int UtcDaliTextLayoutDirectionReparentP(void)
{
  UiTestApplication application;
  SetRootDirection(application, RTL);
  View ltrPanel = Panel(LTR);
  View rtlPanel = Panel(RTL);
  View nested   = Panel(Dali::LayoutDirection::INHERIT);
  auto label    = Label::New();
  Configure(label);
  nested.Add(label);
  ltrPanel.Add(nested);
  application.GetScene().Add(ltrPanel);
  application.GetScene().Add(rtlPanel);
  Relayout(application);
  CheckAlignment(label, LTR);
  rtlPanel.Add(nested);
  Relayout(application);
  CheckAlignment(label, RTL);
  ltrPanel.Add(nested);
  Relayout(application);
  CheckAlignment(label, LTR);
  ltrPanel.Unparent();
  application.GetScene().Add(ltrPanel);
  Relayout(application);
  CheckAlignment(label, LTR);
  END_TEST;
}

int UtcDaliTextLayoutDirectionOffSceneP(void)
{
  UiTestApplication application;
  auto              label      = Label::New();
  auto              controller = ControllerFor(label);
  Configure(label);
  Actor actor = label;
  DALI_TEST_EQUALS(controller->GetLayoutDirection(actor), LTR, TEST_LOCATION);
  label.SetLayoutDirection(RTL);
  DALI_TEST_EQUALS(controller->GetLayoutDirection(actor), RTL, TEST_LOCATION);
  label.SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
  DALI_TEST_EQUALS(controller->GetLayoutDirection(actor), LTR, TEST_LOCATION);
  END_TEST;
}

int UtcDaliTextLayoutDirectionAsyncWorkerP(void)
{
  UiTestApplication application;
  View              panel = Panel(LTR);
  auto              label = Label::New();
  Configure(label);
  panel.Add(label);
  application.GetScene().Add(panel);
  auto worker = Text::AsyncTextLoader::New();
  worker.SetLocale("en_US");
  for(auto rootDirection : {LTR, RTL, LTR})
  {
    SetRootDirection(application, rootDirection);
    auto& implementation = static_cast<Ui::Integration::LabelImpl&>(GetImpl(label));
    Actor actor          = label;
    auto  parameters     = (implementation.*GetMember(LabelParameters{}))(
      Ui::Integration::Text::Async::RENDER_FIXED_SIZE, BOX, Insets(0.0f, 0.0f, 0.0f, 0.0f), ControllerFor(label)->GetLayoutDirection(actor));
    auto output = worker.RenderText(parameters, false, Size::ZERO);
    DALI_TEST_CHECK(output.textPixelData);
    CheckAlignment(*(Text::GetImplementation(worker).*GetMember(WorkerModel{}))(), LTR);
  }
  END_TEST;
}

int UtcDaliTextLayoutDirectionAsyncRenderingP(void)
{
  UiTestApplication application;
  SetRootDirection(application, RTL);
  View panel = Panel(LTR);
  auto label = Label::New();
  Configure(label);
  label.SetLayoutMode(LayoutMode::STANDALONE);
  label.SetMultiLine(true);
  label.SetAsyncRendering(true);

  uint32_t          completions    = 0u;
  int               completedLines = 0;
  Vector2           renderedSize;
  ConnectionTracker tracker;
  label.AsyncRenderFinishedSignal().Connect(&tracker, [&](View view, float width, float height)
  {
    DALI_TEST_CHECK(view == label);
    ++completions;
    // Capture the published render's line count here, so an old completion or
    // an async size computation cannot satisfy the next text update's wait.
    completedLines = label.GetAsyncLineCount();
    renderedSize   = Vector2(width, height);
  });
  panel.Add(label);
  application.GetScene().Add(panel);

  constexpr int      ASYNC_TEXT_THREAD_TIMEOUT = 5;
  constexpr uint32_t MAX_TRIGGER_COUNT         = 4u;
  const auto         directions                = {RTL, LTR, RTL};
  const char*        texts[]                   = {"Hello Alex", "Hello Alex\nFirst update", "Hello Alex\nFirst update\nSecond update"};
  uint32_t           phase                     = 0u;
  for(auto direction : directions)
  {
    if(phase > 0u)
    {
      SetRootDirection(application, direction);
      // Root changes need not emit a direction signal for this LTR label.
      // Request fresh work through the public API after the prior render ends.
      label.SetText(texts[phase]);
    }
    const uint32_t previousCompletions = completions;
    const int      expectedLines       = static_cast<int>(phase + 1u);
    Relayout(application);
    // Nonempty, fixed-size content must wait for the worker completion pump.
    DALI_TEST_EQUALS(completions, previousCompletions, TEST_LOCATION);
    for(uint32_t trigger = 0u; trigger < MAX_TRIGGER_COUNT &&
                               (completions == previousCompletions || completedLines != expectedLines);
        ++trigger)
    {
      DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1, ASYNC_TEXT_THREAD_TIMEOUT));
      Relayout(application);
    }
    DALI_TEST_CHECK(completions > previousCompletions);
    DALI_TEST_EQUALS(completedLines, expectedLines, TEST_LOCATION);
    DALI_TEST_EQUALS(label.GetAsyncLineCount(), expectedLines, TEST_LOCATION);
    DALI_TEST_EQUALS(renderedSize, Vector2(BOX.width, BOX.height), TEST_LOCATION);
    DALI_TEST_EQUALS(application.GetScene().GetRootLayer().GetEffectiveLayoutDirection(), direction, TEST_LOCATION);
    DALI_TEST_EQUALS(label.GetEffectiveLayoutDirection(), LTR, TEST_LOCATION);
    DALI_TEST_CHECK(label.IsAsyncRendering());
    DALI_TEST_CHECK(label.IsResourceReady());
    DALI_TEST_CHECK(label.GetRendererCount() > 0u);
    TextureSet textures = label.GetRendererAt(0u).GetTextures();
    DALI_TEST_CHECK(textures && textures.GetTextureCount() > 0u);
    Texture texture = textures.GetTexture(0u);
    DALI_TEST_CHECK(texture && texture.GetWidth() > 0u && texture.GetHeight() > 0u);
    ++phase;
  }

  const uint32_t settledCompletions = completions;
  Relayout(application);
  DALI_TEST_EQUALS(completions, settledCompletions, TEST_LOCATION);
  DALI_TEST_EQUALS(label.GetAsyncLineCount(), 3, TEST_LOCATION);
  label.Unparent();
  Relayout(application);
  DALI_TEST_EQUALS(completions, settledCompletions, TEST_LOCATION);
  END_TEST;
}

namespace
{
template<typename Control, typename Implementation>
void ExplicitLanguagePolicy(UiTestApplication& application, Control control, Implementation& implementation)
{
  Configure(control);
  control.SetLayoutDirection(LTR);
  auto  controller = ControllerFor(control);
  Actor actor      = control;

  // Detached measurements must use the language before the first scene layout.
  control.SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
  DevelActor::SetLanguage(control, "ar_SA.UTF-8");
  implementation.GetNaturalSize();
  implementation.GetHeightForWidth(BOX.width);
  DALI_TEST_EQUALS(Text::Controller::Impl::GetImplementation(*controller).mLayoutDirection, RTL, TEST_LOCATION);
  DALI_TEST_EQUALS(controller->GetLayoutDirection(actor), RTL, TEST_LOCATION);
  DALI_TEST_EQUALS(control.GetEffectiveLayoutDirection(), LTR, TEST_LOCATION);
  application.GetScene().Add(control);

  for(auto rootDirection : {LTR, RTL})
  {
    SetRootDirection(application, rootDirection);
    for(auto actorDirection : {LTR, RTL})
    {
      control.SetLayoutDirection(actorDirection);
      for(auto item : {std::pair<const char*, bool>{"ko-KR", false}, {"ja-JP", false}, {"ar-SA", true}, {"he-IL", true}, {"en-US", false}, {"ckb", true}, {"syr", true}, {"ara", true}, {"arn", false}, {"ks", false}, {"sd", false}, {"ug-KZ", false}, {"mey-SN", false}, {"ff-Adlm", true}, {"ar-Latn", false}, {"", false}})
      {
        const auto language = item.first;
        DevelActor::SetLanguage(control, language);
        const auto languageDirection = language[0] == '\0' ? rootDirection
                                       : item.second       ? RTL
                                                           : LTR;
        for(auto mode : {Text::LayoutDirectionMode::INHERIT, Text::LayoutDirectionMode::LOCALE,
                         Text::LayoutDirectionMode::CONTENTS, Text::LayoutDirectionMode::LOCALE,
                         Text::LayoutDirectionMode::INHERIT})
        {
          control.SetLayoutDirectionMode(mode);
          implementation.GetNaturalSize();
          implementation.GetHeightForWidth(BOX.width);
          Relayout(application);
          CheckAlignment(control, mode == Text::LayoutDirectionMode::CONTENTS ? LTR
                                  : mode == Text::LayoutDirectionMode::LOCALE ? languageDirection
                                                                              : actorDirection);
          DALI_TEST_EQUALS(control.GetEffectiveLayoutDirection(), actorDirection, TEST_LOCATION);
        }
      }
    }
  }
  DevelActor::SetLanguage(control, "ar-SA");
  control.SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
  Relayout(application);
  const auto revision = Text::Controller::Impl::GetImplementation(*controller).mRenderRevision;
  DevelActor::SetLanguage(control, "AR_sa.UTF-8");
  DevelActor::SetLanguage(control, "ar--SA");
  DALI_TEST_EQUALS(Text::Controller::Impl::GetImplementation(*controller).mRenderRevision, revision, TEST_LOCATION);
  if constexpr(!std::is_same_v<Control, Label>)
  {
    control.SetLayoutDirection(LTR);
    controller->KeyboardFocusGainEvent();
    controller->SetPrimaryCursorPosition(3u, true);
    Relayout(application);
    auto&      impl  = Text::Controller::Impl::GetImplementation(*controller);
    const auto state = impl.mEventData->mState;
    for(auto mode : {Text::LayoutDirectionMode::INHERIT, Text::LayoutDirectionMode::CONTENTS, Text::LayoutDirectionMode::LOCALE})
    {
      control.SetLayoutDirectionMode(mode);
      Relayout(application);
      DALI_TEST_EQUALS(controller->GetPrimaryCursorPosition(), 3u, TEST_LOCATION);
      DALI_TEST_EQUALS(impl.mEventData->mState, state, TEST_LOCATION);
      Text::CursorInfo expected;
      impl.GetCursorPosition(3u, expected);
      float x, y, height, lineHeight;
      impl.mEventData->mDecorator->GetPosition(Text::PRIMARY_CURSOR, x, y, height, lineHeight);
      DALI_TEST_EQUALS(x, expected.primaryPosition.x + impl.mModel->mScrollPosition.x, 0.01f, TEST_LOCATION);
      DALI_TEST_EQUALS(y, expected.primaryPosition.y + impl.mModel->mScrollPosition.y, 0.01f, TEST_LOCATION);
    }
  }
  control.Unparent();
}
} // namespace

int UtcDaliTextLayoutDirectionExplicitLanguagePolicyP(void)
{
  UiTestApplication application;
  auto              label  = Label::New();
  auto              field  = InputField::New();
  auto              editor = InputEditor::New();
  ExplicitLanguagePolicy(application, label, static_cast<Ui::Integration::LabelImpl&>(GetImpl(label)));
  ExplicitLanguagePolicy(application, field, static_cast<Ui::Integration::InputFieldImpl&>(GetImpl(field)));
  ExplicitLanguagePolicy(application, editor, static_cast<Ui::Integration::InputEditorImpl&>(GetImpl(editor)));
  END_TEST;
}

int UtcDaliTextLayoutDirectionLocaleCallbackFixedActorP(void)
{
  UiTestApplication application;
  Label             label;
  InputField        field;
  InputEditor       editor;
  uint64_t          labelRevision  = 0u;
  uint64_t          fieldRevision  = 0u;
  uint64_t          editorRevision = 0u;
  ConnectionTracker earlySubscriber;
  // The subscriber precedes the components and measures before their locale callbacks.
  application.GetAdaptor().LocaleChangedSignal().Connect(&earlySubscriber, [&](std::string)
  {
    label.GetNaturalSize();
    field.GetNaturalSize();
    editor.GetNaturalSize();
    labelRevision  = ControllerFor(label)->GetRenderRevision();
    fieldRevision  = ControllerFor(field)->GetRenderRevision();
    editorRevision = ControllerFor(editor)->GetRenderRevision();
  });
  label  = Label::New("Latin layout");
  field  = InputField::New();
  editor = InputEditor::New();
  field.SetText("Latin layout");
  editor.SetText("Latin layout");
  label.SetAsyncRendering(false);
  const auto configure = [&](auto control)
  {
    control.SetProperty(Actor::Property::LAYOUT_DIRECTION, LTR);
    control.SetLayoutDirectionMode(Text::LayoutDirectionMode::LOCALE);
    control.SetRequestedWidth(BOX.width);
    control.SetRequestedHeight(BOX.height);
    application.GetScene().Add(control);
  };
  configure(label);
  configure(field);
  configure(editor);
  Relayout(application);
  for(auto direction : {RTL, LTR, RTL})
  {
    application.GetScene().GetRootLayer().SetProperty(Actor::Property::LAYOUT_DIRECTION, direction);
    // This mock notification leaves the stored locale unchanged. Direction still changed.
    application.GetAdaptor().LocaleChangedSignal().Emit(direction == RTL ? "ar_AE" : "en_US");
    // Measurement does not consume locale notifications. The component callback
    // must invalidate even when an earlier subscriber already measured the text.
    DALI_TEST_CHECK(ControllerFor(label)->GetRenderRevision() != labelRevision);
    DALI_TEST_CHECK(ControllerFor(field)->GetRenderRevision() != fieldRevision);
    DALI_TEST_CHECK(ControllerFor(editor)->GetRenderRevision() != editorRevision);
    Relayout(application);
    const auto check = [&](auto control)
    {
      auto controller = ControllerFor(control);
      DALI_TEST_EQUALS(control.GetEffectiveLayoutDirection(), LTR, TEST_LOCATION);
      DALI_TEST_EQUALS(Text::Controller::Impl::GetImplementation(*controller).mLayoutDirection, direction, TEST_LOCATION);
      CheckAlignment(*Text::Controller::Impl::GetImplementation(*controller).mModel, direction);
    };
    check(label);
    check(field);
    check(editor);
    const auto beforeLabel  = ControllerFor(label)->GetRenderRevision();
    const auto beforeField  = ControllerFor(field)->GetRenderRevision();
    const auto beforeEditor = ControllerFor(editor)->GetRenderRevision();
    application.GetAdaptor().LocaleChangedSignal().Emit(direction == RTL ? "ar_AE" : "en_US");
    // Repeated locale notifications can invalidate again without a snapshot;
    // the normal layout path must still produce the same final direction.
    DALI_TEST_CHECK(ControllerFor(label)->GetRenderRevision() != beforeLabel);
    DALI_TEST_CHECK(ControllerFor(field)->GetRenderRevision() != beforeField);
    DALI_TEST_CHECK(ControllerFor(editor)->GetRenderRevision() != beforeEditor);
    Relayout(application);
    check(label);
    check(field);
    check(editor);
  }
  END_TEST;
}

namespace
{
template<typename Control>
void MeasureDirectionBeforeRelayout(Control control)
{
  Configure(control);
  auto& implementation = static_cast<typename std::conditional<std::is_same<Control, Label>::value,
                                                               Ui::Integration::LabelImpl, typename std::conditional<std::is_same<Control, InputField>::value, Ui::Integration::InputFieldImpl, Ui::Integration::InputEditorImpl>::type>::type&>(GetImpl(control));
  Actor parent         = Actor::New();
  parent.Add(control);
  control.SetLayoutDirection(LayoutDirection::INHERIT);
  DevelActor::SetLanguage(control, "ar-SA");
  for(auto mode : {Text::LayoutDirectionMode::INHERIT, Text::LayoutDirectionMode::CONTENTS})
  {
    control.SetLayoutDirectionMode(mode);
    for(auto direction : {RTL, LTR, RTL})
    {
      parent.SetProperty(Actor::Property::LAYOUT_DIRECTION, direction);
      // The inherited callback must store the direction before measurement.
      DALI_TEST_EQUALS(Text::Controller::Impl::GetImplementation(*ControllerFor(control)).mLayoutDirection, direction, TEST_LOCATION);
      implementation.GetNaturalSize();
      implementation.GetHeightForWidth(BOX.width);
      DALI_TEST_EQUALS(Text::Controller::Impl::GetImplementation(*ControllerFor(control)).mLayoutDirection, direction, TEST_LOCATION);
    }
  }
}
} //namespace

int UtcDaliTextLayoutDirectionCallbackMeasurementP(void)
{
  UiTestApplication application;
  MeasureDirectionBeforeRelayout(Label::New());
  MeasureDirectionBeforeRelayout(InputField::New());
  MeasureDirectionBeforeRelayout(InputEditor::New());
  END_TEST;
}

namespace
{
template<typename Control>
void CheckSceneConnectionDirection(UiTestApplication& application, Control control)
{
  Configure(control);
  control.SetLayoutDirection(LTR);
  auto  controller = ControllerFor(control);
  auto& impl       = Text::Controller::Impl::GetImplementation(*controller);
  Actor actor      = control;
  for(auto mode : {Text::LayoutDirectionMode::INHERIT, Text::LayoutDirectionMode::LOCALE})
  {
    control.SetLayoutDirectionMode(mode);
    controller->SetLayoutDirection(LTR);
    controller->GetNaturalSize();
    application.GetScene().Add(control);
    const auto expected = mode == Text::LayoutDirectionMode::LOCALE ? RTL : LTR;
    DALI_TEST_EQUALS(controller->GetLayoutDirection(actor), expected, TEST_LOCATION);
    DALI_TEST_EQUALS(impl.mLayoutDirection, expected, TEST_LOCATION);
    controller->GetNaturalSize();
    controller->GetHeightForWidth(BOX.width);
    Relayout(application);
    CheckAlignment(control, expected);
    DALI_TEST_EQUALS(control.GetEffectiveLayoutDirection(), LTR, TEST_LOCATION);
    const auto revision = controller->GetRenderRevision();
    control.SetLayoutDirectionMode(mode);
    DALI_TEST_EQUALS(controller->GetRenderRevision(), revision, TEST_LOCATION);
    control.Unparent();
    DALI_TEST_EQUALS(controller->GetLayoutDirection(actor), LTR, TEST_LOCATION);
    // Keep the applied model across a transient detach. Rebuilding it for a
    // detached synchronous measurement is a separate, deferred correction.
    application.GetScene().Add(control);
    DALI_TEST_EQUALS(controller->GetRenderRevision(), revision, TEST_LOCATION);
    DALI_TEST_EQUALS(impl.mLayoutDirection, expected, TEST_LOCATION);
    control.Unparent();
  }
}
} // namespace

int UtcDaliTextLayoutDirectionSceneConnectionMeasurementP(void)
{
  UiTestApplication application;
  application.GetScene().GetRootLayer().SetLayoutDirection(RTL);
  CheckSceneConnectionDirection(application, Label::New());
  CheckSceneConnectionDirection(application, InputField::New());
  CheckSceneConnectionDirection(application, InputEditor::New());
  END_TEST;
}

namespace
{
template<typename Control, typename Implementation>
void InheritedLanguageDirection(UiTestApplication& application)
{
  for(auto mode : {Text::LayoutDirectionMode::LOCALE, Text::LayoutDirectionMode::INHERIT})
  {
    application.GetCore().SetDefaultLanguage("ko_KR");
    SetRootDirection(application, LTR);
    auto parent = Panel(LTR);
    DevelActor::SetLanguage(parent, "ar_SA");
    auto control = Control::New();
    Configure(control);
    control.SetLayoutDirectionMode(mode);
    control.SetPadding(7.0f, 21.0f, 3.0f, 5.0f);
    parent.Add(control);
    application.GetScene().Add(parent);
    auto& implementation = static_cast<Implementation&>(control.GetImplementation());
    auto  controller     = ControllerFor(control);
    auto& model          = Text::Controller::Impl::GetImplementation(*controller);
    const auto check = [&](const char* language, LayoutDirection::Type localeDirection, LayoutDirection::Type actorDirection)
    {
      const auto expected = mode == Text::LayoutDirectionMode::LOCALE ? localeDirection : actorDirection;
      DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string(language), TEST_LOCATION);
      DALI_TEST_EQUALS(control.GetEffectiveLayoutDirection(), actorDirection, TEST_LOCATION);
      // Direction must be ready before measurement, not repaired by it.
      DALI_TEST_EQUALS(model.mLayoutDirection, expected, TEST_LOCATION);
      DALI_TEST_CHECK(implementation.GetNaturalSize().width > 0.0f);
      DALI_TEST_CHECK(implementation.GetHeightForWidth(BOX.width) > 0.0f);
      implementation.Measure(BOX.width, BOX.height);
      Relayout(application);
      CheckAlignment(control, expected);
    };

    check("ar-sa", RTL, LTR); // LD08: language authored before scene connection.
    DevelActor::SetLanguage(parent, "ja_JP");
    check("ja-jp", LTR, LTR);
    DevelActor::SetLanguage(parent, "ar_SA");
    check("ar-sa", RTL, LTR); // LD01
    parent.SetLayoutDirection(RTL);
    DevelActor::SetLanguage(parent, "ja_JP");
    check("ja-jp", LTR, RTL); // LD02
    parent.SetLayoutDirection(LTR);
    check("ja-jp", LTR, LTR);
    parent.SetLayoutDirection(RTL);
    check("ja-jp", LTR, RTL); // LD03

    parent.SetLayoutDirection(LayoutDirection::INHERIT);
    check("ja-jp", LTR, LTR);
    SetRootDirection(application, RTL);
    application.GetCore().SetDefaultLanguage("ar_SA");
    check("ja-jp", LTR, RTL); // LD05: explicit language, inherited root direction.
    DevelActor::SetLanguage(parent, "");
    check("", RTL, RTL); // LD10
    SetRootDirection(application, LTR);
    application.GetCore().SetDefaultLanguage("ko_KR");
    check("", LTR, LTR);
    SetRootDirection(application, RTL);
    application.GetCore().SetDefaultLanguage("ar_SA");
    check("", RTL, RTL); // LD04

    DevelActor::SetLanguage(parent, "ar-SA");
    check("ar-sa", RTL, RTL);
    const auto revision = controller->GetRenderRevision();
    DevelActor::SetLanguage(parent, "AR_sa.UTF-8");
    DALI_TEST_EQUALS(controller->GetRenderRevision(), revision, TEST_LOCATION); // LD07
    DevelActor::SetLanguage(parent, "invalid value");
    DALI_TEST_EQUALS(controller->GetRenderRevision(), revision, TEST_LOCATION);
    check("ar-sa", RTL, RTL); // LD06

    DevelActor::SetLanguage(parent, "ja_JP");
    auto other = Panel(LTR);
    DevelActor::SetLanguage(other, "ar_SA");
    application.GetScene().Add(other);
    other.Add(control);
    check("ar-sa", RTL, LTR); // LD09
    parent.Unparent();
    other.Unparent();
  }
}
} // namespace

int UtcDaliTextLayoutDirectionInheritedLanguageP(void)
{
  UiTestApplication application;
  InheritedLanguageDirection<Label, Ui::Integration::LabelImpl>(application);
  InheritedLanguageDirection<InputField, Ui::Integration::InputFieldImpl>(application);
  InheritedLanguageDirection<InputEditor, Ui::Integration::InputEditorImpl>(application);
  END_TEST;
}
