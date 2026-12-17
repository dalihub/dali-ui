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

#include <dali-ui-foundation/integration-api/input-editor-impl.h>
#include <dali-ui-foundation/integration-api/input-field-impl.h>
#include <dali-ui-foundation/integration-api/label-impl.h>
#include <dali-ui-foundation/internal/text/controller/text-controller-impl.h>
#include <dali-ui-foundation/internal/text/decorator/text-decorator.h>
#include <dali-ui-foundation/internal/views/view/view-data-impl.h>
#include <dali-ui-foundation/public-api/views/text-controls/input-editor.h>
#include <dali-ui-foundation/public-api/views/text-controls/input-field.h>
#include <dali-ui-foundation/public-api/views/text-controls/label.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/core.h>

using namespace Dali;

namespace
{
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
  using Type = Ui::Text::ControllerPtr Ui::Integration::LabelImpl::*;
  friend Type                          GetMember(LabelController);
};
template struct MemberAccess<LabelController, &Ui::Integration::LabelImpl::mController>;

Ui::Text::ControllerPtr ControllerFor(Ui::Label control)
{
  return static_cast<Ui::Integration::LabelImpl&>(control.GetImplementation()).*GetMember(LabelController{});
}

struct InputFieldController
{
  using Type = Ui::Text::ControllerPtr Ui::Integration::InputFieldImpl::*;
  friend Type                          GetMember(InputFieldController);
};
template struct MemberAccess<InputFieldController, &Ui::Integration::InputFieldImpl::mController>;

Ui::Text::ControllerPtr ControllerFor(Ui::InputField control)
{
  return static_cast<Ui::Integration::InputFieldImpl&>(control.GetImplementation()).*GetMember(InputFieldController{});
}

struct InputEditorController
{
  using Type = Ui::Text::ControllerPtr Ui::Integration::InputEditorImpl::*;
  friend Type                          GetMember(InputEditorController);
};
template struct MemberAccess<InputEditorController, &Ui::Integration::InputEditorImpl::mController>;

Ui::Text::ControllerPtr ControllerFor(Ui::InputEditor control)
{
  return static_cast<Ui::Integration::InputEditorImpl&>(control.GetImplementation()).*GetMember(InputEditorController{});
}

template<typename Control>
void FontFamilyGetterCompatibility(UiTestApplication& application)
{
  auto untouched = Ui::Text::Controller::New();
  DALI_TEST_CHECK(untouched->GetDefaultFontFamily().empty());
  DALI_TEST_CHECK(!Ui::Text::Controller::Impl::GetImplementation(*untouched).mFontDefaults);

  auto control    = Control::New();
  auto controller = ControllerFor(control);
  auto& impl      = Ui::Text::Controller::Impl::GetImplementation(*controller);
  auto parent     = Actor::New();
  application.GetScene().Add(parent);
  parent.Add(control);
  control.SetFontSize(16.0f);

  auto checkImplicit = [&]()
  {
    TextAbstraction::FontDescription expected;
    impl.GetFontClient().GetDefaultPlatformFontDescription(expected);
    const auto family   = impl.mFontDefaults->GetFontDescription().family;
    const auto path     = impl.mFontDefaults->GetFontDescription().path;
    const auto revision = impl.mRenderRevision;
    DALI_TEST_EQUALS(std::string(control.GetFontFamily().CStr()), expected.family, TEST_LOCATION);
    DALI_TEST_EQUALS(impl.mFontDefaults->GetFontDescription().family, family, TEST_LOCATION);
    DALI_TEST_EQUALS(controller->GetDefaultFontFamily(), family, TEST_LOCATION);
    DALI_TEST_EQUALS(impl.mFontDefaults->GetFontDescription().path, path, TEST_LOCATION);
    DALI_TEST_EQUALS(impl.mRenderRevision, revision, TEST_LOCATION);
    DALI_TEST_CHECK(!controller->IsDefaultFontFamilyDefined());
    if(!controller->GetTextLanguage().empty())
    {
      TextAbstraction::FontDescription selection;
      impl.ResolveDefaultFontDescription(selection);
      DALI_TEST_CHECK(selection.family.empty());
      DALI_TEST_CHECK(selection.path.empty());
    }
  };

  checkImplicit();
  DevelActor::SetLanguage(control, "ja_JP.UTF-8");
  checkImplicit();
  DevelActor::SetLanguage(parent, "ko_KR");
  DevelActor::SetLanguage(control, "");
  checkImplicit();
  Adaptor::Get().LocaleChangedSignal().Emit("zh_TW");
  checkImplicit();

  for(bool familyFirst : {false, true})
  {
    control.SetFontFamily("");
    if(familyFirst)
    {
      control.SetFontFamily("Authored Family");
    }
    control.SetFontSize(20.0f);
    DevelActor::SetLanguage(control, "en_US");
    if(!familyFirst)
    {
      control.SetFontFamily("Authored Family");
    }
    DALI_TEST_EQUALS(std::string(control.GetFontFamily().CStr()), std::string("Authored Family"), TEST_LOCATION);
    DALI_TEST_CHECK(controller->IsDefaultFontFamilyDefined());
    control.SetFontFamily("");
    checkImplicit();
  }
}

template<typename Control>
void SourceAndInvalid(UiTestApplication& application)
{
  application.GetCore().SetDefaultLanguage("en_US");
  auto control    = Control::New();
  auto controller = ControllerFor(control);
  auto parent     = Actor::New();
  parent.Add(control);
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());
  DevelActor::SetLanguage(control, "sr_RS@latin");
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());
  DevelActor::SetLanguage(control, "ja_JP");
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ja-jp"), TEST_LOCATION);
  DevelActor::SetLanguage(control, "sr_RS@latin");
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ja-jp"), TEST_LOCATION);
  DevelActor::SetLanguage(control, "ko_KR");
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ko-kr"), TEST_LOCATION);
  auto&      model    = Ui::Text::Controller::Impl::GetImplementation(*controller);
  const auto revision = model.mRenderRevision;
  DevelActor::SetLanguage(control, "KO_kr.UTF-8");
  DevelActor::SetLanguage(control, "ko_KR.utf8");
  DALI_TEST_EQUALS(model.mRenderRevision, revision, TEST_LOCATION);
  DevelActor::SetLanguage(parent, "ja_JP");
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ko-kr"), TEST_LOCATION);
  DevelActor::SetLanguage(control, "");
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ja-jp"), TEST_LOCATION);
  DevelActor::SetLanguage(parent, "zh_TW.UTF-8");
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("zh-tw"), TEST_LOCATION);
  DevelActor::SetLanguage(parent, "");
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());
  DevelActor::SetLanguage(control, "ja_JP");
  DevelActor::SetLanguage(control, "invalid value");
  DevelActor::SetLanguage(control, "");
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());
}

template<typename Control, typename Impl>
void EventDrivenMeasurementAndScene(UiTestApplication& application)
{
  application.GetCore().SetDefaultLanguage("ja_JP");
  auto  control    = Control::New();
  auto  controller = ControllerFor(control);
  auto& impl       = static_cast<Impl&>(control.GetImplementation());
  control.SetText("Event driven text measurement");
  auto measure = [&]()
  {
    DALI_TEST_CHECK(control.GetNaturalSize().width > 0.0f);
    DALI_TEST_CHECK(impl.GetHeightForWidth(100.0f) > 0.0f);
    impl.Measure(100.0f, 100.0f);
  };

  // An ordinary effective change applies before any off-scene measurement.
  DevelActor::SetLanguage(control, "ko_KR");
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ko-kr"), TEST_LOCATION);
  measure();
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ko-kr"), TEST_LOCATION);
  DevelActor::SetLanguage(control, "");
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());

  auto parent = Actor::New();
  parent.Add(control);
  DevelActor::SetLanguage(parent, "ja_JP"); // Same effective language: no public signal.
  // Measurements now use the applied selection, including on a cache miss.
  measure();
  impl.Measure(101.0f, 101.0f);
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());
  application.GetScene().Add(parent);
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ja-jp"), TEST_LOCATION);

  // Detach does not notify language. Measuring must not repair this source change.
  parent.Remove(control);
  measure();
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ja-jp"), TEST_LOCATION);
  auto other = Actor::New();
  DevelActor::SetLanguage(other, "zh_CN");
  application.GetScene().Add(other);
  other.Add(control);
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("zh-cn"), TEST_LOCATION);
  parent.Add(control);
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ja-jp"), TEST_LOCATION);
  parent.Remove(control);
  application.GetScene().Add(control);
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());
  control.Unparent();

  impl.Measure(100.0f, 100.0f);
  auto& data = Ui::Internal::ViewDataImpl::Get(impl);
  DALI_TEST_CHECK(data.IsMeasureCacheValid());
  DevelActor::SetLanguage(control, "ja_JP");
  impl.Measure(100.0f, 100.0f);
  measure();
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());
  DevelActor::SetLanguage(control, "ko_KR");
  DALI_TEST_CHECK(!data.IsMeasureCacheValid());
  measure();
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ko-kr"), TEST_LOCATION);

  // The reverse same-effective transition also waits for an event, not a request.
  DevelActor::SetLanguage(control, "ja_JP");
  DevelActor::SetLanguage(control, "");
  measure();
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ja-jp"), TEST_LOCATION);
  application.GetScene().Add(control);
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());
}

template<typename Control>
void LanguageAuthoredBeforeInitialization(UiTestApplication& application)
{
  auto parent = Actor::New();
  DevelActor::SetLanguage(parent, "ja_JP");
  for(bool inherited : {false, true})
  {
    unsigned          created = 0u;
    ConnectionTracker tracker;
    application.GetCore().GetObjectRegistry().ObjectCreatedSignal().Connect(&tracker, [&](BaseHandle object)
    {
      if(auto control = Control::DownCast(object))
      {
        ++created;
        DALI_TEST_CHECK(!ControllerFor(control));
        if(inherited)
        {
          parent.Add(control); // Off-scene hierarchy can precede UI initialization too.
        }
        else
        {
          DevelActor::SetLanguage(control, "ja_JP");
        }
      }
    });
    auto control = Control::New();
    DALI_TEST_EQUALS(created, 1u, TEST_LOCATION);
    // Connecting a signal records its current effective value; it does not replay it.
    DALI_TEST_EQUALS(ControllerFor(control)->GetTextLanguage(), std::string("ja-jp"), TEST_LOCATION);
  }
}

template<typename Control>
void LocaleAndReentrancy(UiTestApplication& application)
{
  application.GetCore().SetDefaultLanguage("en_US");
  auto  control    = Control::New();
  auto  controller = ControllerFor(control);
  auto& model      = Ui::Text::Controller::Impl::GetImplementation(*controller);
  for(const char* initial : {"", "ja_JP"})
  {
    DevelActor::SetLanguage(control, initial);
    DevelActor::SetLanguage(control, "sr_RS@latin");
    const auto revision = model.mRenderRevision;
    Adaptor::Get().LocaleChangedSignal().Emit("ko_KR");
    DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string(*initial ? "ja-jp" : ""), TEST_LOCATION);
    DALI_TEST_EQUALS(model.mRenderRevision != revision, !*initial, TEST_LOCATION);
    application.GetCore().SetDefaultLanguage("ko_KR");
  }
  // Observe both no-signal source transitions at the locale boundary.
  DevelActor::SetLanguage(control, "");
  DevelActor::SetLanguage(control, "ko_KR");
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());
  Adaptor::Get().LocaleChangedSignal().Emit("ko_KR");
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("ko-kr"), TEST_LOCATION);
  DevelActor::SetLanguage(control, "");
  Adaptor::Get().LocaleChangedSignal().Emit("ko_KR");
  DALI_TEST_CHECK(controller->GetTextLanguage().empty());

  auto parent = Actor::New();
  auto other  = Actor::New();
  DevelActor::SetLanguage(other, "zh_TW");
  ConnectionTracker tracker;
  DevelActor::LanguageChangedSignal(parent).Connect(&tracker, [&](Actor, StringView)
  {
    other.Add(control);
  });
  parent.Add(control);
  DevelActor::SetLanguage(parent, "ja_JP");
  DALI_TEST_EQUALS(control.GetParent(), other, TEST_LOCATION);
  DALI_TEST_EQUALS(controller->GetTextLanguage(), std::string("zh-tw"), TEST_LOCATION);
}
} // namespace

int UtcDaliActorTextLanguageLabelSourceP(void)
{
  UiTestApplication application;
  SourceAndInvalid<Ui::Label>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageLabelMeasurementUsesAppliedLanguageP(void)
{
  UiTestApplication application;
  EventDrivenMeasurementAndScene<Ui::Label, Ui::Integration::LabelImpl>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageLabelLocaleP(void)
{
  UiTestApplication application;
  LocaleAndReentrancy<Ui::Label>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageLabelFontFamilyGetterP(void)
{
  UiTestApplication application;
  FontFamilyGetterCompatibility<Ui::Label>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputFieldFontFamilyGetterP(void)
{
  UiTestApplication application;
  FontFamilyGetterCompatibility<Ui::InputField>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputEditorFontFamilyGetterP(void)
{
  UiTestApplication application;
  FontFamilyGetterCompatibility<Ui::InputEditor>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputFieldSourceP(void)
{
  UiTestApplication application;
  SourceAndInvalid<Ui::InputField>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputFieldMeasurementUsesAppliedLanguageP(void)
{
  UiTestApplication application;
  EventDrivenMeasurementAndScene<Ui::InputField, Ui::Integration::InputFieldImpl>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputFieldLocaleP(void)
{
  UiTestApplication application;
  LocaleAndReentrancy<Ui::InputField>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputEditorSourceP(void)
{
  UiTestApplication application;
  SourceAndInvalid<Ui::InputEditor>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputEditorMeasurementUsesAppliedLanguageP(void)
{
  UiTestApplication application;
  EventDrivenMeasurementAndScene<Ui::InputEditor, Ui::Integration::InputEditorImpl>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputEditorLocaleP(void)
{
  UiTestApplication application;
  LocaleAndReentrancy<Ui::InputEditor>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageLabelBeforeInitializationP(void)
{
  UiTestApplication application;
  LanguageAuthoredBeforeInitialization<Ui::Label>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputFieldBeforeInitializationP(void)
{
  UiTestApplication application;
  LanguageAuthoredBeforeInitialization<Ui::InputField>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputEditorBeforeInitializationP(void)
{
  UiTestApplication application;
  LanguageAuthoredBeforeInitialization<Ui::InputEditor>(application);
  END_TEST;
}

namespace
{
template<typename Control>
void PaddingFollowsActor(UiTestApplication& application)
{
  application.GetCore().SetDefaultLanguage("ko_KR");
  auto control = Control::New();
  auto parent  = Actor::New();
  parent.Add(control);
  application.GetScene().Add(parent);
  control.SetRequestedWidth(240.0f);
  control.SetRequestedHeight(80.0f);
  control.SetPadding(Insets(10.0f, 30.0f, 5.0f, 7.0f));
  control.SetText("abc אבג مرحبا");
  control.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  control.SetLayoutDirectionMode(Ui::Text::LayoutDirectionMode::LOCALE);
  DevelActor::SetLanguage(control, "ar-SA");
  auto  controller = ControllerFor(control);
  Actor actor      = control;
  auto  check      = [&](float left, LayoutDirection::Type textDirection)
  {
    application.SendNotification();
    application.Render();
    DALI_TEST_EQUALS(controller->GetLayoutOffsetWithPadding().x, left, 0.001f, TEST_LOCATION);
    DALI_TEST_EQUALS(controller->GetLayoutDirection(actor), textDirection, TEST_LOCATION);
  };
  check(10.0f, LayoutDirection::RIGHT_TO_LEFT);
  auto& model = Ui::Text::Controller::Impl::GetImplementation(*controller);
  DALI_TEST_CHECK(!model.mModel->mVisualModel->mGlyphPositions.Empty());
  const Vector2 firstGlyph = model.mModel->mVisualModel->mGlyphPositions[0u];
  control.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  check(30.0f, LayoutDirection::RIGHT_TO_LEFT);
  // Moving the inset origin must not reverse or move the content-local glyphs.
  DALI_TEST_EQUALS(model.mModel->mVisualModel->mGlyphPositions[0u], firstGlyph, 0.001f, TEST_LOCATION);
  DevelActor::SetLanguage(control, "en-US");
  check(30.0f, LayoutDirection::LEFT_TO_RIGHT);
  control.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  check(10.0f, LayoutDirection::LEFT_TO_RIGHT);
  DevelActor::SetLanguage(parent, "ar-SA");
  DevelActor::SetLanguage(control, "");
  check(10.0f, LayoutDirection::RIGHT_TO_LEFT);
  DevelActor::SetLanguage(parent, "en-US");
  check(10.0f, LayoutDirection::LEFT_TO_RIGHT);
  control.SetLayoutDirectionMode(Ui::Text::LayoutDirectionMode::INHERIT);
  DevelActor::SetLanguage(control, "ar-SA");
  check(10.0f, LayoutDirection::LEFT_TO_RIGHT);
  control.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  check(30.0f, LayoutDirection::RIGHT_TO_LEFT);
}

template<typename Control>
void PaddingPreservesInputGeometry(UiTestApplication& application)
{
  auto control = Control::New();
  control.SetRequestedWidth(240.0f);
  control.SetRequestedHeight(80.0f);
  control.SetPadding(Insets(10.0f, 30.0f, 5.0f, 7.0f));
  control.SetText("abc אבג مرحبا");
  DevelActor::SetLanguage(control, "ar-SA");
  control.SetLayoutDirectionMode(Ui::Text::LayoutDirectionMode::LOCALE);
  control.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  application.GetScene().Add(control);
  auto controller = ControllerFor(control);
  auto render     = [&]()
  { application.SendNotification(); application.Render(); };
  render();
  controller->KeyboardFocusGainEvent();
  controller->SetPrimaryCursorPosition(2u, true);
  render();
  auto&         impl      = Ui::Text::Controller::Impl::GetImplementation(*controller);
  auto          decorator = impl.mEventData->mDecorator;
  const Vector2 cursor    = decorator->GetPosition(Ui::Text::PRIMARY_CURSOR);
  DALI_TEST_EQUALS(impl.mEventData->mPrimaryCursorPosition, 2u, TEST_LOCATION);
  DALI_TEST_EQUALS(controller->GetLayoutOffsetWithPadding().x, 10.0f, 0.001f, TEST_LOCATION);
  control.SetLayoutDirection(LayoutDirection::RIGHT_TO_LEFT);
  render();
  DALI_TEST_EQUALS(controller->GetLayoutOffsetWithPadding().x, 30.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(decorator->GetPosition(Ui::Text::PRIMARY_CURSOR), cursor, 0.001f, TEST_LOCATION);
  controller->SelectText(1u, 4u);
  render();
  auto selection = controller->GetSelectionIndexes();
  DALI_TEST_EQUALS(selection.first, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(selection.second, 4, TEST_LOCATION);
  const Vector2 left  = decorator->GetPosition(Ui::Text::LEFT_SELECTION_HANDLE);
  const Vector2 right = decorator->GetPosition(Ui::Text::RIGHT_SELECTION_HANDLE);
  control.SetLayoutDirection(LayoutDirection::LEFT_TO_RIGHT);
  render();
  DALI_TEST_CHECK(controller->GetSelectionIndexes() == selection);
  DALI_TEST_EQUALS(controller->GetLayoutOffsetWithPadding().x, 10.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(decorator->GetPosition(Ui::Text::LEFT_SELECTION_HANDLE), left, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(decorator->GetPosition(Ui::Text::RIGHT_SELECTION_HANDLE), right, 0.001f, TEST_LOCATION);
}
} // namespace

int UtcDaliActorTextLanguageLabelPaddingP(void)
{
  UiTestApplication application;
  PaddingFollowsActor<Ui::Label>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputFieldPaddingP(void)
{
  UiTestApplication application;
  PaddingFollowsActor<Ui::InputField>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputEditorPaddingP(void)
{
  UiTestApplication application;
  PaddingFollowsActor<Ui::InputEditor>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputFieldPaddingGeometryP(void)
{
  UiTestApplication application;
  PaddingPreservesInputGeometry<Ui::InputField>(application);
  END_TEST;
}

int UtcDaliActorTextLanguageInputEditorPaddingGeometryP(void)
{
  UiTestApplication application;
  PaddingPreservesInputGeometry<Ui::InputEditor>(application);
  END_TEST;
}
