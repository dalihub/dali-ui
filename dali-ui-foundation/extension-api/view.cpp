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

// CLASS HEADER
#include <dali-ui-foundation/extension-api/view.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/adaptor-framework/accessibility-events.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/animation/time-period.h>

// INTERNAL INCLUDES
#include <dali-ui-foundation/integration-api/view-integ.h>
#include <dali-ui-foundation/integration-api/visuals/gradient-visual-properties-integ.h>
#include <dali-ui-foundation/internal/animation/view-animation-spec-impl.autogen.h>
#include <dali-ui-foundation/internal/views/view/view-data-impl.h>
#include <dali-ui-foundation/public-api/views/view-impl.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Extension
{
namespace View
{
namespace
{
using Entry = Ui::Internal::ViewAnimationSpecImpl::Entry;

void ApplyBorderlineGradientStartOffsetTo(Animation& animation, Ui::View view, const Entry& entry)
{
  Dali::Property property = Ui::Integration::View::GetVisualProperty(view, Ui::Integration::View::Property::BORDERLINE, Ui::Integration::GradientVisual::Property::START_OFFSET);
  if(property.propertyIndex != Dali::Property::INVALID_INDEX)
  {
    animation.AnimateTo(property, entry.value, entry.alpha, TimePeriod(entry.delay.InSeconds(), entry.duration.InSeconds()));
  }
}

void ApplyBorderlineGradientStartOffsetBy(Animation& animation, Ui::View view, const Entry& entry)
{
  Dali::Property property = Ui::Integration::View::GetVisualProperty(view, Ui::Integration::View::Property::BORDERLINE, Ui::Integration::GradientVisual::Property::START_OFFSET);
  if(property.propertyIndex != Dali::Property::INVALID_INDEX)
  {
    animation.AnimateBy(property, entry.value, entry.alpha, TimePeriod(entry.delay.InSeconds(), entry.duration.InSeconds()));
  }
}
} // namespace

namespace Internal
{
void SetNamedStateObserver(ViewImpl& viewImpl, const Dali::String& id, Dali::ConnectionTrackerInterface* tracker, CallbackBase* callback)
{
  Ui::Internal::ViewDataImpl::Get(viewImpl).SetNamedStateObserver(id, tracker, callback);
}
} // namespace Internal

void SetAccessibilityActivateCallback(Ui::View view, Callback<bool(Ui::View)> callback)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetAccessibilityActivateCallback(std::move(callback));
}

void SetAccessibilityEscapeCallback(Ui::View view, Callback<bool(Ui::View)> callback)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetAccessibilityEscapeCallback(std::move(callback));
}

void SetAccessibilityPanCallback(Ui::View view, Callback<bool(Ui::View, PanGesture)> callback)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetAccessibilityPanCallback(std::move(callback));
}

void SetAccessibilityValueChangeCallback(Ui::View view, Callback<bool(Ui::View, bool)> callback)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetAccessibilityValueChangeCallback(std::move(callback));
}

void SetAccessibilityScrollToChildCallback(Ui::View view, Callback<bool(Ui::View, Ui::View)> callback)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetAccessibilityScrollToChildCallback(std::move(callback));
}

void SetAccessibilityZoomCallback(Ui::View view, Callback<bool(Ui::View)> callback)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetAccessibilityZoomCallback(std::move(callback));
}

void SetAccessibilityRequestDefaultNameCallback(Ui::View view, Callback<bool(Ui::View, Dali::String&)> callback)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetAccessibilityRequestDefaultNameCallback(std::move(callback));
}

void SetAccessibilityRequestDefaultDescriptionCallback(Ui::View view, Callback<bool(Ui::View, Dali::String&)> callback)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetAccessibilityRequestDefaultDescriptionCallback(std::move(callback));
}

void SetAccessibilityRequestDefaultValueCallback(Ui::View view, Callback<bool(Ui::View, Dali::String&)> callback)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetAccessibilityRequestDefaultValueCallback(std::move(callback));
}

bool GrabAccessibilityHighlight(Ui::View view)
{
  auto accessible = Dali::Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).GetAccessibleObject();
  return DALI_LIKELY(accessible) && accessible->GrabHighlight();
}

bool ClearAccessibilityHighlight(Ui::View view)
{
  auto accessible = Dali::Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).GetAccessibleObject();
  return DALI_LIKELY(accessible) && accessible->ClearHighlight();
}

bool NotifyAccessibilityValueChanged(Ui::View view)
{
  if(!view)
  {
    return false;
  }

  auto accessible = Dali::Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).GetAccessibleObject();
  if(!accessible)
  {
    return false;
  }

  accessible->Emit(Dali::Devel::Accessibility::ObjectPropertyChangeEvent::VALUE);
  return true;
}

bool NotifyAccessibilityShowingChanged(Ui::View view, bool showing)
{
  if(!view)
  {
    return false;
  }

  auto accessible = Dali::Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).GetAccessibleObject();
  if(!accessible)
  {
    return false;
  }

  accessible->EmitShowing(showing);
  return true;
}

void SetState(ViewImpl& viewImpl, ViewState stateToChange, bool on, InputEvent cause)
{
  Ui::Internal::ViewDataImpl::Get(viewImpl).SetState(stateToChange, on, cause);
}

void SetState(ViewImpl& viewImpl, ViewState statesToClear, ViewState statesToSet, InputEvent cause)
{
  Ui::Internal::ViewDataImpl::Get(viewImpl).SetState(statesToClear, statesToSet, cause);
}

bool UnsetNamedStateObserver(ViewImpl& viewImpl, const Dali::String& id)
{
  return Ui::Internal::ViewDataImpl::Get(viewImpl).UnsetNamedStateObserver(id);
}

bool UnsetNamedStateObserverIfNotExecuting(ViewImpl& viewImpl, const Dali::String& id)
{
  return Ui::Internal::ViewDataImpl::Get(viewImpl).UnsetNamedStateObserverIfNotExecuting(id);
}

void SetPositionX(Ui::View view, float x)
{
  static_cast<Dali::Actor&>(view).SetPositionX(x);
}

void SetPositionY(Ui::View view, float y)
{
  static_cast<Dali::Actor&>(view).SetPositionY(y);
}

void SetPositionZ(Ui::View view, float z)
{
  static_cast<Dali::Actor&>(view).SetPositionZ(z);
}

void SetSizeWidth(Ui::View view, float width)
{
  static_cast<Dali::Actor&>(view).SetSizeWidth(width);
}

void SetSizeHeight(Ui::View view, float height)
{
  static_cast<Dali::Actor&>(view).SetSizeHeight(height);
}

void SetSizeDepth(Ui::View view, float depth)
{
  static_cast<Dali::Actor&>(view).SetSizeDepth(depth);
}

void SetUiScalePolicy(Ui::View view, Extension::UiScalePolicy policy)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetUiScalePolicy(policy);
}

Extension::UiScalePolicy GetUiScalePolicy(Ui::View view)
{
  return Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).GetUiScalePolicy();
}

float GetEffectiveLayoutScale(const ViewImpl& viewImpl)
{
  return Ui::Internal::ViewDataImpl::GetEffectiveLayoutScaleOf(viewImpl);
}

void RaisePreservingLayout(Ui::View view)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).RaisePreservingLayout();
}

void LowerPreservingLayout(Ui::View view)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).LowerPreservingLayout();
}

void RaiseToTopPreservingLayout(Ui::View view)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).RaiseToTopPreservingLayout();
}

void LowerToBottomPreservingLayout(Ui::View view)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).LowerToBottomPreservingLayout();
}

void RaiseAbovePreservingLayout(Ui::View view, Ui::View target)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).RaiseAbovePreservingLayout(target);
}

void LowerBelowPreservingLayout(Ui::View view, Ui::View target)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).LowerBelowPreservingLayout(target);
}

void SetBorderlineGradient(Ui::View view, const Gradient::Base& gradient)
{
  Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).SetBorderlineGradient(gradient);
}

Gradient::Base GetBorderlineGradient(const Ui::View& view)
{
  return Ui::Internal::ViewDataImpl::Get(Ui::GetImpl(view)).GetBorderlineGradient();
}

void BorderlineGradientStartOffset(Ui::ViewAnimationSpec spec, float target, Duration duration, AlphaFunction alpha, Duration delay)
{
  Ui::Internal::GetImpl(spec).AddAnimateToEntry(Dali::Property::INVALID_INDEX, target, duration, alpha, delay, &ApplyBorderlineGradientStartOffsetTo);
}

void BorderlineGradientStartOffsetBy(Ui::ViewAnimationSpec spec, float relative, Duration duration, AlphaFunction alpha, Duration delay)
{
  Ui::Internal::GetImpl(spec).AddAnimateByEntry(Dali::Property::INVALID_INDEX, relative, duration, alpha, delay, &ApplyBorderlineGradientStartOffsetBy);
}

} // namespace View
} // namespace Extension
} // namespace Ui
} //namespace DALI_NAMESPACE
