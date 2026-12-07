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
#include "view-data-impl.h"
#include <utility>
#include "view-accessibility-data.h"
#include "view-visual-data.h"
#include "visual-constraint-functions.h"

// EXTERNAL INCLUDES
#include <dali-ui-foundation/integration-api/view-integ.h>
#include <dali-ui-foundation/public-api/dali-ui-common.h>
#include <dali-ui-foundation/public-api/traits/trait-object.h>
#include <dali-ui-foundation/public-api/views/view-impl.h>
#include <dali-ui-foundation/public-api/views/view.h>
#include <dali/devel-api/actors/actor-devel.h>
#include <dali/devel-api/adaptor-framework/accessibility-devel.h> // LCOV_EXCL_LINE
#include <dali/devel-api/object/handle-devel.h>
#include <dali/devel-api/object/type-registry-helper.h>
#include <dali/devel-api/scripting/enum-helper.h>
#include <dali/devel-api/scripting/scripting.h>
#include <dali/devel-api/size-negotiation/relayout-container.h>
#include <dali/integration-api/adaptor-framework/accessibility/accessibility-bridge.h> // LCOV_EXCL_LINE
#include <dali/integration-api/adaptor-framework/accessibility/accessibility-integ.h>  // LCOV_EXCL_LINE
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/constraint-integ.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/rendering/decorated-visual-renderer.h>
#include <dali/integration-api/rendering/visual-renderer.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/adaptor-framework/window.h>
#include <dali/public-api/animation/constraints.h>
#include <dali/public-api/math/math-utils.h>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <typeinfo>
#include <unordered_set>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-foundation/extension-api/layout-scale-manager.h>
#include <dali-ui-foundation/extension-api/shadow.h>
#include <dali-ui-foundation/extension-api/view.h>
#include <dali-ui-foundation/integration-api/asset-manager/asset-manager.h>
#include <dali-ui-foundation/integration-api/reserved-trait-id.h>
#include <dali-ui-foundation/integration-api/size-negotiated-view-impl.h>
#include <dali-ui-foundation/integration-api/state-effect-impl.h>
#include <dali-ui-foundation/integration-api/ui-constraint-tag-ranges.h>
#include <dali-ui-foundation/integration-api/visual-factory/visual-factory.h>
#include <dali-ui-foundation/integration-api/visuals/color-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/image-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-actions-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-properties-integ.h>
#include <dali-ui-foundation/internal/common/attachment-container.h>
#include <dali-ui-foundation/internal/focus-manager/focus-manager-impl.h>
#include <dali-ui-foundation/internal/input-event-impl.h>
#include <dali-ui-foundation/internal/layout-scale-manager-impl.h>
#include <dali-ui-foundation/internal/layouts/absolute-layout-params-impl.h>
#include <dali-ui-foundation/internal/layouts/flex-layout-params-impl.h>
#include <dali-ui-foundation/internal/layouts/grid-layout-params-impl.h>
#include <dali-ui-foundation/internal/layouts/layout-callbacks-object.h>
#include <dali-ui-foundation/internal/layouts/layout-dependency-scope.h>
#include <dali-ui-foundation/internal/layouts/layout-direction-utils.h>
#include <dali-ui-foundation/internal/layouts/layout-invalidation-generation.h>
#include <dali-ui-foundation/internal/layouts/layout-manager-object.h>
#include <dali-ui-foundation/internal/layouts/layout-reflow-resolver.h>
#include <dali-ui-foundation/internal/layouts/layout-transition-impl.h>
#include <dali-ui-foundation/internal/layouts/stack-layout-params-impl.h>
#include <dali-ui-foundation/internal/layouts/standalone-bounds-utils.h>
#include <dali-ui-foundation/internal/ui-color-manager-impl.h>
#include <dali-ui-foundation/internal/ui-localization-manager-impl.h>
#include <dali-ui-foundation/internal/views/state-effect-target-trait.h>
#include <dali-ui-foundation/internal/views/state-handler-trait.h>
#include <dali-ui-foundation/internal/views/view-state-manager.h>
#include <dali-ui-foundation/internal/views/view/core-interaction-object.h>
#include <dali-ui-foundation/internal/views/view/inner-shadow.h>
#include <dali-ui-foundation/internal/views/view/view-gradient-color-binding.h>
#include <dali-ui-foundation/internal/views/view/view-internal-depth-slots.h>
#include <dali-ui-foundation/internal/visuals/visual-property-map-helper.h>
#include <dali-ui-foundation/public-api/configuration/ui-color-manager.h>
#include <dali-ui-foundation/public-api/configuration/ui-config.h>
#include <dali-ui-foundation/public-api/configuration/ui-localization-manager.h>
#include <dali-ui-foundation/public-api/focus-manager/focus-manager.h>
#include <dali-ui-foundation/public-api/layouts/absolute-layout-manager.h>
#include <dali-ui-foundation/public-api/layouts/absolute-layout-params.h>
#include <dali-ui-foundation/public-api/layouts/flex-layout-manager.h>
#include <dali-ui-foundation/public-api/layouts/flex-layout-params.h>
#include <dali-ui-foundation/public-api/layouts/grid-layout-manager.h>
#include <dali-ui-foundation/public-api/layouts/grid-layout-params.h>
#include <dali-ui-foundation/public-api/layouts/layout-controller.h>
#include <dali-ui-foundation/public-api/layouts/layout-manager.h>
#include <dali-ui-foundation/public-api/layouts/layout.h>
#include <dali-ui-foundation/public-api/layouts/scroll-view-layout-manager.h>
#include <dali-ui-foundation/public-api/layouts/stack-layout-manager.h>
#include <dali-ui-foundation/public-api/layouts/stack-layout-params.h>
#include <dali-ui-foundation/public-api/text/text-utils.h>
#include <dali-ui-foundation/public-api/types/ui-color.h>
#include <dali-ui-foundation/public-api/visuals/visual-types.h>
#include <algorithm>

using Dali::Integration::GetStdString;
using Dali::Integration::ToDaliString;
using Dali::Integration::ToPropertyValue;
using Dali::Integration::ToStdString;

namespace ExtensionView   = Dali::Ui::Extension::View;
namespace IntegrationView = Dali::Ui::Integration::View;

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{

// Keeps the parent View of a child from rebuilding its logical child order (mChildren) out of
// the ChildOrderChangedSignal that a sibling-order call on that child emits, so that call changes
// the actor order only. This is the whole of the ...PreservingLayout() behaviour behind
// Extension::View.
//
// It suppresses OnChildOrderChanged ONLY. A child that a ChildOrderChangedSignal callback adds
// to or removes from the parent while the guard is alive still goes through OnChildAdded /
// OnChildRemoved, so mChildren keeps the right membership; a fresh insert there that does not
// leave the child last even synchronises the whole order (see OnChildAdded). Nothing is
// suppressed when the child has no parent or its parent is not a Ui::View: the call is then the
// plain Actor call. The parent handle keeps the parent, and so its ViewDataImpl, alive while the
// guard is; the previous flag is restored, so guards nest.
class ViewDataImpl::ScopedSkipChildrenUpdate
{
public:
  explicit ScopedSkipChildrenUpdate(ViewDataImpl& childData)
  : mParent(Ui::View::DownCast(childData.mViewImpl.Self().GetParent())),
    mParentData(mParent ? &ViewDataImpl::Get(Ui::GetImpl(mParent)) : nullptr),
    mPrevious(mParentData ? mParentData->mSkipChildrenUpdate : false)
  {
    if(mParentData)
    {
      mParentData->mSkipChildrenUpdate = true;
    }
  }

  ~ScopedSkipChildrenUpdate()
  {
    if(mParentData)
    {
      mParentData->mSkipChildrenUpdate = mPrevious;
    }
  }

  ScopedSkipChildrenUpdate(const ScopedSkipChildrenUpdate&)            = delete;
  ScopedSkipChildrenUpdate& operator=(const ScopedSkipChildrenUpdate&) = delete;

private:
  Ui::View      mParent;     ///< Keeps the parent alive; empty when it is not a Ui::View.
  ViewDataImpl* mParentData; ///< The parent's data, or nullptr when nothing is suppressed.
  bool          mPrevious;   ///< The parent's flag before this guard, restored on exit.
};

namespace
{
#if defined(DEBUG_ENABLED)
Debug::Filter* gLogFilter = Debug::Filter::New(Debug::NoLogging, false, "LOG_VIEW_DATA");
#endif

constexpr char BACKGROUND_COLOR_BINDING_ID[]          = "BackgroundColor";
constexpr char BACKGROUND_GRADIENT_BINDING_ID[]       = "BackgroundGradient";
constexpr char BORDERLINE_GRADIENT_BINDING_ID[]       = "BorderlineGradient";
constexpr char COLOR_MULTIPLIER_BINDING_ID[]          = "ColorMultiplier";
constexpr char ACCESSIBILITY_NAME_BINDING_ID[]        = "Ui.View.AccessibilityName";
constexpr char ACCESSIBILITY_DESCRIPTION_BINDING_ID[] = "Ui.View.AccessibilityDescription";
constexpr char INITIAL_HIGHLIGHT_ATTRIBUTE[]          = "initial-a11y-highlight";
constexpr char COLLECTION_CONTAINER_ATTRIBUTE[]       = "collection_container";
constexpr char COLLECTION_INDEX_ATTRIBUTE[]           = "collection_index";

const TraitId ACCESSIBILITY_ACTIVATE_CALLBACK_TRAIT_ID                    = TraitId::Alloc();
const TraitId ACCESSIBILITY_ESCAPE_CALLBACK_TRAIT_ID                      = TraitId::Alloc();
const TraitId ACCESSIBILITY_PAN_CALLBACK_TRAIT_ID                         = TraitId::Alloc();
const TraitId ACCESSIBILITY_VALUE_CHANGE_CALLBACK_TRAIT_ID                = TraitId::Alloc();
const TraitId ACCESSIBILITY_SCROLL_TO_CHILD_CALLBACK_TRAIT_ID             = TraitId::Alloc();
const TraitId ACCESSIBILITY_ZOOM_CALLBACK_TRAIT_ID                        = TraitId::Alloc();
const TraitId ACCESSIBILITY_REQUEST_DEFAULT_NAME_CALLBACK_TRAIT_ID        = TraitId::Alloc();
const TraitId ACCESSIBILITY_REQUEST_DEFAULT_DESCRIPTION_CALLBACK_TRAIT_ID = TraitId::Alloc();
const TraitId ACCESSIBILITY_REQUEST_DEFAULT_VALUE_CALLBACK_TRAIT_ID       = TraitId::Alloc();

template<typename Signature>
class AccessibilityCallbackObject final : public TraitObject
{
public:
  /**
   * @brief Creates a reference-counted implementation.
   */
  static IntrusivePtr<AccessibilityCallbackObject> New(Callback<Signature> callback)
  {
    return IntrusivePtr<AccessibilityCallbackObject>(new AccessibilityCallbackObject(std::move(callback)));
  }

  template<typename... Args>
  bool Invoke(Args&&... args)
  {
    return mCallback.Invoke(std::forward<Args>(args)...);
  }

protected:
  explicit AccessibilityCallbackObject(Callback<Signature> callback)
  : mCallback(std::move(callback))
  {
  }

  ~AccessibilityCallbackObject() override = default;

private:
  Callback<Signature> mCallback;
};

template<typename Signature>
void SetAccessibilityCallback(ViewDataImpl& viewDataImpl, TraitId id, Callback<Signature> callback)
{
  if(!callback)
  {
    viewDataImpl.RemoveTrait(id);
    return;
  }

  IntrusivePtr<TraitObject> object(AccessibilityCallbackObject<Signature>::New(std::move(callback)));
  viewDataImpl.SetTrait(id, object);
}

/**
 * @brief Whether the visual type is one the visual factory creates from an image URL.
 */
bool IsImageVisualType(Ui::Integration::InternalVisualType type)
{
  switch(type)
  {
    case Ui::Integration::InternalVisualType::IMAGE:
    case Ui::Integration::InternalVisualType::ANIMATED_IMAGE:
    case Ui::Integration::InternalVisualType::LOTTIE_ANIMATION:
    case Ui::Integration::InternalVisualType::N_PATCH:
    case Ui::Integration::InternalVisualType::SVG:
    {
      return true;
    }
    default:
    {
      return false;
    }
  }
}

bool IsValidAccessibilityRole(Accessibility::Role role)
{
  const uint32_t value = static_cast<uint32_t>(role);
  return value >= Accessibility::ROLE_START_INDEX && value < static_cast<uint32_t>(Accessibility::Role::MAX_COUNT);
}

bool IsValidAccessibilityRelation(Accessibility::RelationType type)
{
  return static_cast<uint32_t>(type) < static_cast<uint32_t>(Accessibility::RelationType::MAX_COUNT);
}

bool IsValidAccessibilityReadingInfo(Accessibility::ReadingInfo info)
{
  return static_cast<uint32_t>(info) < static_cast<uint32_t>(Accessibility::ReadingInfo::MAX_COUNT);
}

Dali::Integration::Accessibility::ReadingInfoType ToIntegrationReadingInfoType(Accessibility::ReadingInfo info)
{
  using IntegrationReadingInfo = Dali::Integration::Accessibility::ReadingInfoType;
  switch(info)
  {
    case Accessibility::ReadingInfo::NAME:
      return IntegrationReadingInfo::NAME;
    case Accessibility::ReadingInfo::ROLE:
      return IntegrationReadingInfo::ROLE;
    case Accessibility::ReadingInfo::DESCRIPTION:
      return IntegrationReadingInfo::DESCRIPTION;
    case Accessibility::ReadingInfo::STATE:
      return IntegrationReadingInfo::STATE;
    case Accessibility::ReadingInfo::MAX_COUNT:
      break;
  }
  return IntegrationReadingInfo::NAME;
}

bool GetStringAttribute(const Property::Map& attributes, StringView key, std::string& value)
{
  const Property::Value* property = attributes.Find(key);
  return property && GetStdString(*property, value);
}

bool GetBooleanAttribute(const Property::Map& attributes, StringView key)
{
  std::string value;
  return GetStringAttribute(attributes, key, value) && value == "true";
}

Vector4 ToVector4(const Insets& insets)
{
  return Vector4(insets.start, insets.end, insets.top, insets.bottom);
}

LayoutCallbacksObject* GetLayoutCallbacksObject(ViewDataImpl& viewDataImpl)
{
  IntrusivePtr<TraitObject> object = viewDataImpl.GetTrait(Integration::ReservedTraitId::LAYOUT_SIGNALS);
  return dynamic_cast<LayoutCallbacksObject*>(object.Get());
}

LayoutCallbacksObject* EnsureLayoutCallbacksObject(ViewDataImpl& viewDataImpl)
{
  auto* object = GetLayoutCallbacksObject(viewDataImpl);
  if(!object)
  {
    IntrusivePtr<TraitObject> newObject(LayoutCallbacksObject::New());
    object = static_cast<LayoutCallbacksObject*>(newObject.Get());
    viewDataImpl.SetTrait(Integration::ReservedTraitId::LAYOUT_SIGNALS, newObject);
  }
  return object;
}

IntrusivePtr<TraitObject> AsTraitObject(BaseHandle traitHandle)
{
  if(!traitHandle)
  {
    return nullptr;
  }

  return IntrusivePtr<TraitObject>(static_cast<TraitObject*>(traitHandle.GetObjectPtr()));
}

template<typename HandleType>
HandleType GetKnownTraitHandle(const ViewDataImpl& viewDataImpl, TraitId id)
{
  IntrusivePtr<TraitObject> object = viewDataImpl.GetTrait(id);
  return object ? HandleType::DownCast(BaseHandle(static_cast<BaseObject*>(object.Get()))) : HandleType();
}

bool IsSelfOrDescendant(View owner, View target)
{
  if(!owner || !target)
  {
    return false;
  }

  const int32_t ownerId  = owner.GetProperty<int32_t>(Actor::Property::ID);
  const int32_t targetId = target.GetProperty<int32_t>(Actor::Property::ID);
  return ownerId == targetId || owner.FindChildById(targetId);
}

StateEffectTargetTrait GetOrCreateStateEffectTargetTrait(ViewDataImpl& viewDataImpl)
{
  StateEffectTargetTrait trait = GetKnownTraitHandle<StateEffectTargetTrait>(viewDataImpl, Integration::ReservedTraitId::STATE_EFFECT_TARGET);
  if(!trait)
  {
    trait = StateEffectTargetTrait::New();
    viewDataImpl.SetTrait(Integration::ReservedTraitId::STATE_EFFECT_TARGET, AsTraitObject(trait));
  }
  return trait;
}

bool GetInsetsFromPropertyValue(const Property::Value& value, Insets& insets)
{
  Vector4 vectorValue;
  if(value.Get(vectorValue))
  {
    insets = Insets(vectorValue.x, vectorValue.y, vectorValue.z, vectorValue.w);
    return true;
  }

  return value.Get(insets);
}

void ResetStateEffect(ViewDataImpl& viewDataImpl, StateEffect effect)
{
  viewDataImpl.RemoveTrait(Integration::ReservedTraitId::STATE_EFFECT);

  if(effect)
  {
    viewDataImpl.SetTrait(Integration::ReservedTraitId::STATE_EFFECT, AsTraitObject(effect));
  }

  viewDataImpl.RefreshDefaultFocusIndicatorSuppression();
}

View FindStateEffectTarget(View owner, int32_t targetId)
{
  if(!owner || targetId == StateEffectTargetTraitImpl::INVALID_TARGET_ID)
  {
    return View();
  }

  if(owner.GetProperty<int32_t>(Actor::Property::ID) == targetId)
  {
    return owner;
  }

  return View::DownCast(owner.FindChildById(targetId));
}

void ArrangeStandaloneChild(ViewImpl& owner, ViewImpl& childImpl, float parentFullWidth, float parentFullHeight)
{
  // Snapshotted BEFORE the Measure() below: the available extent, the measure
  // constraint and the slot derivation at the end must all be fed the same values,
  // even if the child's own measure producer mutates its scale, margin or requested
  // size mid-pass.
  const StandaloneSlotInputs inputs = SnapshotStandaloneSlotInputs(childImpl);

  // The extent this parent makes available to the child: its own layout target -- the
  // bounds this parent is being arranged at, handed in by ArrangeStandaloneChildren --
  // less the child's margin. A MATCH_PARENT axis is measured at and placed in exactly
  // this extent, a WRAP_CONTENT axis is measured against the window (the extent only
  // while the child is in no window), and an explicit size is measured as is
  // (DeriveStandaloneMeasureConstraint). Every pass derives the constraint through the
  // same two helpers: MeasureStandaloneChildren from this parent's provisional size and
  // LayoutController::ProcessLayoutRoot from this parent's arranged bounds -- the very
  // target handed in here. So, given the same snapshot, the same parent target and the
  // same window, the child's own layout-root pass after this placement is a measure
  // cache HIT, and so is this placement after the parent's own measure, except on an
  // axis that reads the parent extent while the provisional and final parent extents
  // differ: a MATCH_PARENT axis, or a WRAP_CONTENT axis of a child in no window.
  const StandaloneExtent available  = ResolveStandaloneAvailableExtent(inputs, parentFullWidth, parentFullHeight);
  const StandaloneExtent constraint = DeriveStandaloneMeasureConstraint(inputs, available);
  const MeasureModes     modes      = DeriveStandaloneMeasureModes(inputs);

  // ONE unconditional Measure(), and the slot is derived from ITS result. It is also
  // the correction for a slot that a Measure() this parent did not issue left behind
  // -- an out-of-band View::Measure(), or the child's own layout-root pass: such a
  // measure raises mMeasuredSlotUnconsumed, which refuses this parent's arrange cache
  // hit (HasUnconsumedStandaloneChild), so the next placement always runs and
  // re-measures here. In the steady state the key is unchanged and this is a cache
  // hit, costing only the hit predicate; for the first-party MATCH_PARENT x
  // MATCH_PARENT shape it is the very Measure() the placement always issued.
  //
  // The Measure() below is an arrange-time producer issued by this parent, so it
  // carries an owner scope like every other arrange-owned re-measure (owner == the
  // arranging parent, threaded in because this is a free function). For the
  // standalone child's OWN measure the owner frame is never the ancestor walk's stop:
  // the walk starts at the measured view's DIRECT parent -- which IS the owner
  // recorded here -- but reaching the owner test requires first getting past the
  // self-standalone early return, which only a standalone view takes, and only
  // standalone children ever get here; the two are contradictory. (Were a producer
  // here to reach out and measure some OTHER, non-standalone child of this parent,
  // that child's walk would meet the owner on its first node -- but the direct-parent
  // arrange-in-progress safety net stops at that very same node, so behaviour is
  // identical either way.) The scope is kept regardless: it keeps every arrange-owned
  // re-measure uniform (nothing has to special-case this site), and its identity is
  // pinned by a white-box owner test rather than by walk behaviour --
  // UtcDaliLayoutDependencyStandaloneArrangeOwnerIdentityP.
  MeasuredSize measured;
  {
    LayoutDependency::ArrangeOwnedMeasureScope ownerScope(&owner);
    measured = ViewDataImpl::Get(childImpl).Measure(constraint.width, constraint.height, modes.width, modes.height, MeasureModeCheck::MATCHES_DERIVATION);
  }

  // THE shared slot derivation, the same call LayoutController::ProcessLayoutRoot
  // makes for a boundary view driven as a layout root -- fed the same snapshot, the
  // same available extent (both read this parent's layout target) and a measured size
  // produced at the same constraint, which is what makes the two results identical. It
  // also applies the child's own min/max clamp.
  const LayoutRect bounds = DeriveStandaloneRootBounds(inputs, available.width, available.height, measured);
  childImpl.Arrange(bounds);
}

/**
 * Performs actions as requested using the action name.
 * @param[in] object The object on which to perform the action.
 * @param[in] actionName The action to perform.
 * @param[in] attributes The attributes with which to perfrom this action.
 * @return true if action has been accepted by this view
 */
constexpr const char* ACTION_ACCESSIBILITY_ACTIVATE  = "activate";
constexpr const char* ACTION_ACCESSIBILITY_ESCAPE    = "escape";
constexpr const char* ACTION_ACCESSIBILITY_INCREMENT = "increment";
constexpr const char* ACTION_ACCESSIBILITY_DECREMENT = "decrement";

// Legacy actions
constexpr const char* ACTION_ACCESSIBILITY_READING_STARTED   = "ReadingStarted";
constexpr const char* ACTION_ACCESSIBILITY_READING_CANCELLED = "ReadingCancelled";
constexpr const char* ACTION_ACCESSIBILITY_READING_PAUSED    = "ReadingPaused";
constexpr const char* ACTION_ACCESSIBILITY_READING_RESUMED   = "ReadingResumed";
constexpr const char* ACTION_ACCESSIBILITY_READING_SKIPPED   = "ReadingSkipped";
constexpr const char* ACTION_ACCESSIBILITY_READING_STOPPED   = "ReadingStopped";

inline bool FloatEqual(float a, float b, float epsilon = 0.001f)
{
  return std::abs(a - b) < epsilon;
}

// THE single read of the SYSTEM term: the global UI-scale master switch and the scale
// stored in LayoutScaleManager. Every scale that enters the layout system does so through
// ComputeEffectiveScale() -- every other Measure/Arrange site, every measure-cache scale
// key and the actor-side VIEW_EFFECTIVE_SCALE push obtain the scale via
// GetEffectiveLayoutScale(), which memoizes on scene what ComputeEffectiveScale() returns -- and that
// function reads this term only here: at a fast-path root, and through
// ResolveSystemScaleTerm() for a node that left the fast path. Collapsing the system
// scale to 1.0f here is one half of what makes the whole system behave as unscaled with
// no change at any call site; the other half is the same switch read for the per-window
// term, inside LayoutScaleManagerImpl::ResolveWindowScale(), behind the gate GetWindowScale()
// below tests. Both stored values are left untouched and are re-applied as soon as
// scaling is re-enabled.
//
// Reading the switch HERE rather than at the top of ComputeEffectiveScale() is what
// keeps the paths that never consult the system scale free of the handle's refcount
// touch, exactly as they were before the switch existed. The fast path -- INHERIT for
// both terms, with a parent -- keeps that unconditionally: it is a pass-through of its
// parent's value (memoized on scene) and calls neither this function nor the window one. A node
// whose system term is DISABLED keeps it too: its term is the constant 1.0f, and its
// window term costs one inline static load while no window scale is recorded anywhere
// in the process -- which is every application that does not use that feature. Once a
// window scale IS recorded, such a node pays a policy ascent and at most one
// manager-handle touch and one Window lookup per effective-scale cache MISS.
inline float GetSystemScale()
{
  Ui::Extension::LayoutScaleManager manager = Ui::Extension::LayoutScaleManager::Get();
  return manager.IsScalable() ? manager.GetUiScale() : 1.0f;
}

// The SECOND scale term: the per-window scale. A view's final scale is
//     windowScale * uiScale
// where the uiScale term is whichever of 1.0f / GetSystemScale() the view's
// UiScalePolicy selects, and the windowScale term whichever of 1.0f / this function its
// framework-internal WindowScalePolicy selects. For an application view that is this
// function -- application code cannot set its WindowScalePolicy, so it is INHERIT --
// unless the framework opted an ancestor out of the window term. That is why it is
// a term of its own and not folded into GetSystemScale(): a view that opts out of the
// system term (UiScalePolicy::DISABLED) must still receive this one.
//
// The master switch gates this term too: LayoutScaleManagerImpl::ResolveWindowScale()
// returns 1.0f while SetScalable(false) is in force, which is what makes the switch the
// complete kill switch its public documentation describes. That read lives there and
// not here because the resolver already holds the manager handle it needs; testing it
// here would cost a handle on every call.
//
// The gate is tested HERE, inline, ahead of the cross-TU call, so that while no
// application has ever set a window scale the whole term costs one static load and one
// branch: no singleton handle, no actor temporary and no Window lookup. Calling the
// resolver ungated would still be correct, just not free.
//
// INVARIANT (W1): the window scale enters a view's effective scale exactly ONCE. It is
// read only where a product is FORMED -- at a fast-path root, and at a node that leaves
// ComputeEffectiveScale()'s fast path (through ResolveWindowScaleTerm()) -- and NEVER on
// the fast path itself, which returns the parent's ALREADY-multiplied memoized value;
// multiplying there would compound the scale to scale^depth down an INHERIT chain. A
// node that leaves the fast path cannot compound it either: it reads its ancestors'
// POLICIES, never their products.
inline float GetWindowScale(const ViewImpl& viewImpl)
{
  if(!Internal::LayoutScaleManagerImpl::HasAnyWindowScale())
  {
    return 1.0f;
  }
  return Internal::LayoutScaleManagerImpl::ResolveWindowScale(viewImpl);
}

// The SYSTEM term of a node that left ComputeEffectiveScale()'s fast path: its own
// UiScalePolicy when that is not INHERIT, else the nearest ancestor's that is not, else
// the root's -- the system scale. DISABLED is 1.0f; ENABLED and the root read
// GetSystemScale(), the single read site of this term. The ascent stops at the first
// non-View parent, exactly as GetParentView() does for the fast path, and it reads
// POLICIES only, never an ancestor's memoized product: that product carries the window
// term too, and recovering one term from it would take a division the exactly-compared
// measure-cache scale key cannot afford.
//
// O(depth), and only on an effective-scale cache MISS. A node whose own UiScalePolicy is
// DISABLED or ENABLED -- every application view that leaves the fast path -- does not
// ascend at all: it returns before the ascent's View handle is even constructed, at the
// cost the DISABLED and ENABLED branches had before WindowScalePolicy existed.
float ResolveSystemScaleTerm(const ViewDataImpl& viewData)
{
  Ui::Extension::UiScalePolicy policy = viewData.GetUiScalePolicy();
  if(policy != Ui::Extension::UiScalePolicy::INHERIT)
  {
    return (policy == Ui::Extension::UiScalePolicy::ENABLED) ? GetSystemScale() : 1.0f;
  }

  const ViewDataImpl* node = &viewData;
  Ui::View            ancestor; // keeps the node being read alive across the ascent
  while(policy == Ui::Extension::UiScalePolicy::INHERIT)
  {
    ancestor = node->GetParentView();
    if(!ancestor)
    {
      return GetSystemScale();
    }
    node   = &ViewDataImpl::Get(GetImpl(ancestor));
    policy = node->GetUiScalePolicy();
  }
  return (policy == Ui::Extension::UiScalePolicy::ENABLED) ? GetSystemScale() : 1.0f;
}

// Whether the SYSTEM term of a node is fixed at 1.0f by a DISABLED policy -- its own
// UiScalePolicy when that is not INHERIT, else the nearest ancestor's that is not -- rather
// than being the UI scale (ENABLED, or INHERIT up to the root). The same policy ascent as
// ResolveSystemScaleTerm(), which cannot answer this because it returns the term's VALUE: the
// UI term is 1.0f too whenever the UI scale is 1.0 or SetScalable(false) is in force, so after
// SetUiScale(2.0f -> 1.0f), or under the switch, a fixed 1.0f and the UI term are equal values
// with different futures. Only the policy says which of them the next UI-scale change moves.
//
// Read by the off-scene measure-cache rule (the last term of Measure()'s hit predicate, and
// CanSkipArrangeRemeasure()) only off scene, only for a view with View children and only once
// every other term has matched. A node whose own policy decides returns before any handle is
// constructed; an INHERIT node ascends to the first non-INHERIT policy or to the root (the first
// non-View parent), O(depth).
bool SystemScaleTermIsConstant(const ViewDataImpl& viewData)
{
  Ui::Extension::UiScalePolicy policy = viewData.GetUiScalePolicy();
  if(policy != Ui::Extension::UiScalePolicy::INHERIT)
  {
    return policy == Ui::Extension::UiScalePolicy::DISABLED;
  }

  const ViewDataImpl* node = &viewData;
  Ui::View            ancestor; // keeps the node being read alive across the ascent
  while(policy == Ui::Extension::UiScalePolicy::INHERIT)
  {
    ancestor = node->GetParentView();
    if(!ancestor)
    {
      return false;
    }
    node   = &ViewDataImpl::Get(GetImpl(ancestor));
    policy = node->GetUiScalePolicy();
  }
  return policy == Ui::Extension::UiScalePolicy::DISABLED;
}

// The PER-WINDOW term of a node that left ComputeEffectiveScale()'s fast path: its own
// WindowScalePolicy when that is not INHERIT, else the nearest ancestor's that is not,
// else the root's -- the scale of the view's window. DISABLED is 1.0f; ENABLED and the
// root read GetWindowScale() of THIS view, the single read site of this term (a deciding
// ancestor is connected to this view, so it is in the same window). Same ascent rules as
// ResolveSystemScaleTerm(): it stops at the first non-View parent and reads policies,
// never products.
//
// Gated FIRST, ahead of the ascent: while no window scale is recorded anywhere in the
// process -- every application that does not use the feature -- the term is 1.0f
// whatever the policies say, so it costs one static load, as the plain `return 1.0f` the
// DISABLED branch had before the window scale existed. Once a window scale IS recorded, a
// node whose own policy decides -- DISABLED or ENABLED, the framework's opted-out views --
// returns before any handle is constructed, and an INHERIT node pays the O(depth) policy
// ascent on a cache MISS, with the Window lookup only when the deciding policy is ENABLED
// or the ascent reached the root. Misses are not rare: InvalidateMeasure() drops the
// memoized scale, so a view re-measured along a dirty path resolves again on every layout
// pass. Application code cannot set this policy, so an application view that leaves the
// fast path (its UiScalePolicy is ENABLED or DISABLED) is INHERIT here and its ascent
// reaches the root -- unless the framework opted an ancestor out of the window term,
// which is exactly the case the ascent exists for.
//
// The final GetWindowScale() re-tests the gate (one more static load) on purpose: it
// keeps that wrapper the ONLY window-term read in this file.
float ResolveWindowScaleTerm(const ViewDataImpl& viewData, const ViewImpl& viewImpl)
{
  if(!Internal::LayoutScaleManagerImpl::HasAnyWindowScale())
  {
    return 1.0f;
  }

  WindowScalePolicy policy = viewData.GetWindowScalePolicy();
  if(policy != WindowScalePolicy::INHERIT)
  {
    return (policy == WindowScalePolicy::DISABLED) ? 1.0f : GetWindowScale(viewImpl);
  }

  const ViewDataImpl* node = &viewData;
  Ui::View            ancestor; // keeps the node being read alive across the ascent
  while(policy == WindowScalePolicy::INHERIT)
  {
    ancestor = node->GetParentView();
    if(!ancestor)
    {
      break;
    }
    node   = &ViewDataImpl::Get(GetImpl(ancestor));
    policy = node->GetWindowScalePolicy();
  }
  return (policy == WindowScalePolicy::DISABLED) ? 1.0f : GetWindowScale(viewImpl);
}

// Sanitize size property inputs. RequestedWidth/Height accept any
// non-negative value plus the special values WRAP_CONTENT (-1.0f) and
// MATCH_PARENT (-2.0f). NaN/Inf and other negative values are rejected.
inline bool IsValidRequestedSize(float v)
{
  return std::isfinite(v) && (v >= 0.0f || FloatEqual(v, WRAP_CONTENT) || FloatEqual(v, MATCH_PARENT));
}

// Minimum/Maximum bounds must be finite and non-negative.
inline bool IsValidSizeBound(float v)
{
  return std::isfinite(v) && v >= 0.0f;
}

// A valid arrange input/return LayoutRect: finite x/y (negative allowed),
// finite non-negative width/height.
inline bool IsValidLayoutRect(const LayoutRect& b)
{
  return std::isfinite(b.x) && std::isfinite(b.y) && IsValidSizeBound(b.width) && IsValidSizeBound(b.height);
}

// Equality of two arrange rects, used as the arrange cache KEY comparison.
//
// EXACT, deliberately not an epsilon compare (LayoutRect has no operator==, so
// this is spelled out here). The arrange cache serves a stored rect in place of
// re-running a producer, and the same rect is then written to the actor by
// ApplySelfBoundsIfChanged, whose write suppression is itself an exact `!=`
// test. An epsilon key would let a sub-epsilon slot change hit the cache and
// then be silently applied as the OLD geometry, i.e. a wrong result rather than
// a missed optimisation. Exact matching keeps the two tests in agreement.
//
// NaN-safe by construction: a NaN field compares false against everything,
// including itself, so a NaN never produces a hit. (IsValidLayoutRect rejects
// NaN inputs anyway, but only in DEBUG.)
inline bool SameLayoutRect(const LayoutRect& a, const LayoutRect& b)
{
  return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

// The returned rect is a new trust boundary: a customization hook may return an
// invalid rect. Valid returns are adopted whole; invalid returns fall back to
// the full input rect (no per-field clamp, no min/max reapply).
inline LayoutRect ResolveReturnedBounds(const LayoutRect& inputBounds, const LayoutRect& returnedBounds)
{
  if(IsValidLayoutRect(returnedBounds))
  {
    return returnedBounds;
  }
  DALI_LOG_ERROR("Invalid LayoutRect returned from arrange customization; falling back to input bounds\n");
  DALI_ASSERT_DEBUG(IsValidLayoutRect(returnedBounds));
  return inputBounds;
}

// RAII: sets a flag true for the enclosing scope, restoring on exit (including
// exception/assertion unwind). Used to guard against same-view re-entrant key
// event dispatch. The layout passes use the richer MeasurePassGuard /
// ArrangePassGuard below, which additionally own the pass-local cache state.
struct ScopedTrueFlag
{
  bool& mFlag;
  explicit ScopedTrueFlag(bool& flag)
  : mFlag(flag)
  {
    mFlag = true;
  }
  ~ScopedTrueFlag()
  {
    mFlag = false;
  }
  ScopedTrueFlag(const ScopedTrueFlag&)            = delete;
  ScopedTrueFlag& operator=(const ScopedTrueFlag&) = delete;
};

class ScopedKeyEventDispatch
{
public:
  explicit ScopedKeyEventDispatch(CoreInteractionObject* coreInteractionObject)
  : mCoreInteractionObject(coreInteractionObject)
  {
  }

  ~ScopedKeyEventDispatch()
  {
    if(mCoreInteractionObject)
    {
      mCoreInteractionObject->CancelKeyEventDispatch();
    }
  }

  ScopedKeyEventDispatch(const ScopedKeyEventDispatch&)            = delete;
  ScopedKeyEventDispatch& operator=(const ScopedKeyEventDispatch&) = delete;

private:
  CoreInteractionObject* mCoreInteractionObject{nullptr};
};

static constexpr uint32_t INNER_SHADOW_CORNER_RADIUS_CONSTRAINT_TAG(
  Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 10);
static constexpr uint32_t BORDERLINE_CORNER_RADIUS_CONSTRAINT_TAG(
  Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 11);

static constexpr uint32_t BORDERLINE_WIDTH_CONSTRAINT_TAG(Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 12);
static constexpr uint32_t BORDERLINE_COLOR_CONSTRAINT_TAG(Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 13);
static constexpr uint32_t BORDERLINE_OFFSET_CONSTRAINT_TAG(Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 14);

bool PerformAccessibilityAction(Ui::View view, const Dali::String& actionName)
{
  DALI_ASSERT_DEBUG(view);

  auto& viewImpl = GetImpl(view);
  bool  success  = false;
  if(actionName == ACTION_ACCESSIBILITY_ACTIVATE)
  {
    success = ViewDataImpl::Get(viewImpl).DispatchAccessibilityActivate();
  }
  else if(actionName == ACTION_ACCESSIBILITY_ESCAPE)
  {
    success = ViewDataImpl::Get(viewImpl).DispatchAccessibilityEscape();
  }
  else if(actionName == ACTION_ACCESSIBILITY_INCREMENT)
  {
    success = ViewDataImpl::Get(viewImpl).DispatchAccessibilityValueChange(true);
  }
  else if(actionName == ACTION_ACCESSIBILITY_DECREMENT)
  {
    success = ViewDataImpl::Get(viewImpl).DispatchAccessibilityValueChange(false);
  }
  else
  {
    return false;
  }

  DALI_LOG_INFO(gLogFilter, Debug::Verbose, "Performed AccessibilityAction: %s, success : %d\n", actionName.CStr(), success);
  return success;
}

bool PerformAccessibilityReadingStatus(Ui::View view, const Dali::String& actionName)
{
  auto&                        viewDataImpl = Dali::Ui::Internal::ViewDataImpl::Get(GetImpl(view));
  Accessibility::ReadingStatus status;
  if(actionName == ACTION_ACCESSIBILITY_READING_STARTED)
  {
    status = Accessibility::ReadingStatus::STARTED;
  }
  else if(actionName == ACTION_ACCESSIBILITY_READING_SKIPPED)
  {
    status = Accessibility::ReadingStatus::SKIPPED;
  }
  else if(actionName == ACTION_ACCESSIBILITY_READING_PAUSED)
  {
    status = Accessibility::ReadingStatus::PAUSED;
  }
  else if(actionName == ACTION_ACCESSIBILITY_READING_RESUMED)
  {
    status = Accessibility::ReadingStatus::RESUMED;
  }
  else if(actionName == ACTION_ACCESSIBILITY_READING_CANCELLED)
  {
    status = Accessibility::ReadingStatus::CANCELLED;
  }
  else if(actionName == ACTION_ACCESSIBILITY_READING_STOPPED)
  {
    status = Accessibility::ReadingStatus::STOPPED;
  }
  else
  {
    DALI_LOG_RELEASE_INFO("[ReadingStartedTrace][DALiUI] action rejected: unknown action=%s\n", actionName.CStr());
    return false;
  }

  auto& readingStatusSignal = viewDataImpl.GetOrCreateAccessibilityData().mAccessibilityReadingStatusChangedSignal;
  DALI_LOG_RELEASE_INFO("[ReadingStartedTrace][DALiUI] emit begin: action=%s status=%u view=%p connections=%u\n",
                        actionName.CStr(),
                        static_cast<uint32_t>(status),
                        static_cast<void*>(view.GetObjectPtr()),
                        readingStatusSignal.GetConnectionCount());
  readingStatusSignal.Emit(view, status);
  DALI_LOG_RELEASE_INFO("[ReadingStartedTrace][DALiUI] emit end: action=%s status=%u\n",
                        actionName.CStr(),
                        static_cast<uint32_t>(status));
  DALI_LOG_INFO(gLogFilter, Debug::Verbose, "Changed accessibility reading status: %s\n", actionName.CStr());
  return true;
}

bool DoAccessibilityAction(BaseObject* object, const Dali::String& actionName, const Property::Map& attributes)
{
  Dali::BaseHandle handle(object);
  Ui::View         view = Ui::View::DownCast(handle);

  DALI_ASSERT_ALWAYS(view);
  return PerformAccessibilityAction(view, actionName);
}

bool DoAccessibilityReadingStatusAction(BaseObject* object, const Dali::String& actionName, const Property::Map& attributes)
{
  Dali::BaseHandle handle(object);
  Ui::View         view = Ui::View::DownCast(handle);

  DALI_LOG_RELEASE_INFO("[ReadingStartedTrace][DALiUI] TypeAction received: action=%s object=%p validView=%d\n",
                        actionName.CStr(),
                        static_cast<void*>(object),
                        view ? 1 : 0);
  DALI_ASSERT_ALWAYS(view);
  return PerformAccessibilityReadingStatus(view, actionName);
}

const char* SIGNAL_KEY_EVENT     = "keyEvent";
const char* SIGNAL_FOCUS_CHANGED = "focusChanged";
const char* SIGNAL_DO_GESTURE    = "doGesture";

/**
 * Connects a callback function with the object's signals.
 * @param[in] object The object providing the signal.
 * @param[in] tracker Used to disconnect the signal.
 * @param[in] signalName The signal to connect to.
 * @param[in] functor A newly allocated FunctorDelegate.
 * @return True if the signal was connected.
 * @post If a signal was connected, ownership of functor was passed to CallbackBase. Otherwise the caller is responsible
 * for deleting the unused functor.
 */
static bool DoConnectSignal(BaseObject* object, ConnectionTrackerInterface* tracker, const Dali::String& signalName,
                            FunctorDelegate* functor)
{
  Dali::BaseHandle handle(object);

  bool     connected(false);
  Ui::View view = Ui::View::DownCast(handle);
  if(view)
  {
    ViewImpl& viewImpl(GetImpl(view));
    auto&     viewDataImpl = Dali::Ui::Internal::ViewDataImpl::Get(viewImpl);
    connected              = true;

    if(0 == strcmp(signalName.CStr(), SIGNAL_KEY_EVENT))
    {
      viewImpl.KeyEventSignal().Connect(tracker, functor);
    }
    else if(0 == strcmp(signalName.CStr(), SIGNAL_FOCUS_CHANGED))
    {
      viewImpl.FocusChangedSignal().Connect(tracker, functor);
    }
    else if(0 == strcmp(signalName.CStr(), SIGNAL_DO_GESTURE))
    {
      viewDataImpl.GetOrCreateAccessibilityData().mAccessibilityDoGestureSignal.Connect(tracker, functor);
    }
  }
  return connected;
}

/**
 * Creates view through type registry
 */
BaseHandle Create()
{
  ViewImplPtr impl = ViewImpl::New();
  View        handle(*impl);
  return handle;
}
// Setup signals and actions using the type-registry.
DALI_TYPE_REGISTRATION_BEGIN_FULL(Ui::View, Ui::ViewImpl, Dali::CustomActor, Create);

// Note: Properties are registered separately below.

SignalConnectorType registerSignal1(typeRegistration, SIGNAL_KEY_EVENT, &DoConnectSignal);
SignalConnectorType registerSignal2(typeRegistration, SIGNAL_FOCUS_CHANGED, &DoConnectSignal);
SignalConnectorType registerSignal9(typeRegistration, SIGNAL_DO_GESTURE, &DoConnectSignal);

// === Accessibility Actions === START
TypeAction registerAction1(typeRegistration, ACTION_ACCESSIBILITY_ACTIVATE, &DoAccessibilityAction);
TypeAction registerAction2(typeRegistration, ACTION_ACCESSIBILITY_ESCAPE, &DoAccessibilityAction);
TypeAction registerAction3(typeRegistration, ACTION_ACCESSIBILITY_INCREMENT, &DoAccessibilityAction);
TypeAction registerAction4(typeRegistration, ACTION_ACCESSIBILITY_DECREMENT, &DoAccessibilityAction);
// === Accessibility Actions === END

// === Legacy Accessibility Actions === START
TypeAction registerAction5(typeRegistration, ACTION_ACCESSIBILITY_READING_SKIPPED, &DoAccessibilityReadingStatusAction);
TypeAction registerAction6(typeRegistration, ACTION_ACCESSIBILITY_READING_CANCELLED, &DoAccessibilityReadingStatusAction);
TypeAction registerAction7(typeRegistration, ACTION_ACCESSIBILITY_READING_STOPPED, &DoAccessibilityReadingStatusAction);
TypeAction registerAction8(typeRegistration, ACTION_ACCESSIBILITY_READING_PAUSED, &DoAccessibilityReadingStatusAction);
TypeAction registerAction9(typeRegistration, ACTION_ACCESSIBILITY_READING_RESUMED, &DoAccessibilityReadingStatusAction);
TypeAction registerAction10(typeRegistration, ACTION_ACCESSIBILITY_READING_STARTED, &DoAccessibilityReadingStatusAction);
// === Legacy Accessibility Actions === END

DALI_TYPE_REGISTRATION_END()

Internal::CoreInteractionObject* AsCoreInteractionObject(TraitObject* object)
{
  return object ? dynamic_cast<Internal::CoreInteractionObject*>(object) : nullptr;
}

uint32_t ViewAccessibilityStateToMask(Accessibility::State state)
{
  return 1u << static_cast<uint32_t>(state);
}

Dali::Integration::Accessibility::RelationType ToIntegrationRelationType(Dali::Ui::Accessibility::RelationType relation)
{
  return static_cast<Dali::Integration::Accessibility::RelationType>(relation);
}

/// Field-wise equality for the four per-child layout params value types, used by
/// ViewDataImpl::SetLayoutParams to drop a write that changes nothing.
///
/// Defined here rather than as a public operator== on the params types: those are
/// pimpl value types in the public API, and adding operators to them is an API
/// change this does not need. Every public field is compared, so an addition to
/// any params type has to be mirrored here.
///
/// Floats are compared EXACTLY (`==`), not through FloatEqual. These functions answer
/// "is the stored value the value being written?", which is a question about VALUE
/// IDENTITY, not about whether two numbers are close enough to behave the same. A
/// tolerance here silently drops a real state change:
///  - StackLayoutParams::SetWeight and FlexLayoutParams::SetFlexGrow document 0 as a
///    distinct MODE ("measured normally" vs "sized entirely from the weight/grow
///    proportion"), so 0 -> 0.0005 is a mode switch that a 0.001 epsilon would eat;
///  - AbsoluteLayoutParams bounds are PROPORTIONS of the parent under the
///    *_PROPORTIONAL flags, so their whole meaningful range is 0..1 and 0.001 is a
///    tenth of a percent of the parent -- pixels on any real surface.
/// The property setters further down this file do use FloatEqual, and correctly: they
/// compare pixel-space sizes against a stored pixel-space size. Nothing about their
/// choice transfers here.
bool IsSameLayoutParams(const AbsoluteLayoutParams& lhs, const AbsoluteLayoutParams& rhs)
{
  const LayoutRect lhsBounds = lhs.GetBounds();
  const LayoutRect rhsBounds = rhs.GetBounds();
  return lhsBounds.x == rhsBounds.x &&
         lhsBounds.y == rhsBounds.y &&
         lhsBounds.width == rhsBounds.width &&
         lhsBounds.height == rhsBounds.height &&
         lhs.GetFlags() == rhs.GetFlags();
}

bool IsSameLayoutParams(const FlexLayoutParams& lhs, const FlexLayoutParams& rhs)
{
  return lhs.GetFlexGrow() == rhs.GetFlexGrow() &&
         lhs.GetFlexShrink() == rhs.GetFlexShrink() &&
         lhs.GetFlexBasis() == rhs.GetFlexBasis() &&
         lhs.GetAlignSelf() == rhs.GetAlignSelf();
}

bool IsSameLayoutParams(const GridLayoutParams& lhs, const GridLayoutParams& rhs)
{
  return lhs.GetRow() == rhs.GetRow() &&
         lhs.GetColumn() == rhs.GetColumn() &&
         lhs.GetRowSpan() == rhs.GetRowSpan() &&
         lhs.GetColumnSpan() == rhs.GetColumnSpan() &&
         lhs.GetHorizontalAlignment() == rhs.GetHorizontalAlignment() &&
         lhs.GetVerticalAlignment() == rhs.GetVerticalAlignment();
}

bool IsSameLayoutParams(const StackLayoutParams& lhs, const StackLayoutParams& rhs)
{
  return lhs.GetWeight() == rhs.GetWeight() &&
         lhs.GetAlignment() == rhs.GetAlignment();
}

/// How many Measure()/Arrange() passes -- on ANY view -- are currently on the stack.
///
/// Maintained by MeasurePassGuard / ArrangePassGuard below, and read by
/// InvalidateMeasure() / InvalidateArrange() for one purpose: while it is non-zero,
/// the invalidation propagation generation short-circuit is DISABLED and every
/// invalidation walks its ancestor chain in full.
///
/// That is not conservatism, it is required. The generation says "the walk this call would
/// make has already been made and its registration is still pending", which is a
/// statement about the layout ROOT. It is not a statement about the intermediate
/// ancestors, and mid-pass the walk does more than register: it sets each ancestor's
/// dirty bit and POISONS any ancestor whose pass is currently running, which is what
/// stops that ancestor publishing a cache entry over a subtree that has just changed
/// underneath it. An ancestor can start its pass AFTER an earlier walk in the same
/// generation consumed that ancestor's dirty, so a later short-circuited invalidation would
/// leave it un-poisoned. Skipping the walk is only safe when no pass is running.
///
/// Thread-local, matching LayoutDependency's owner stack and for the same reason: a
/// layout pass and every nested Measure()/Arrange() it issues run synchronously on the
/// same (event) thread, so a per-thread counter is the accurate description of "is a
/// pass on MY stack". A shared counter would additionally fail in the dangerous
/// direction if a pass ever ran off-thread -- reading zero while a pass is live is
/// what re-enables the short-circuit mid-pass.
thread_local uint32_t gActiveLayoutPassDepth = 0u;

} // unnamed namespace

/**
 * RAII transaction guard for one Measure() pass on a single view.
 *
 * Entry establishes the pass-local state:
 *  - mMeasureInProgress marks this view's Measure() as being on the stack, so a
 *    re-entrant call on the SAME view is detected in release builds too.
 *  - mMeasurePassPoisoned is cleared here rather than at publish time, so poison
 *    is strictly PER-PASS instead of latching across passes. The cache-hit test
 *    runs before the guard is constructed, so a poison raised by the previous
 *    pass still forces this pass to miss.
 *  - mMeasureDirty is CONSUMED here: this pass exists precisely to service the
 *    invalidation that raised it. Consuming at entry (rather than clearing at
 *    publish) is what makes a re-invalidation raised DURING the pass survive it:
 *    the flag goes false(entry) -> true(re-invalidation) and the conditional
 *    publish then declines to cache, so the next Measure() misses and recomputes
 *    the post-invalidation value instead of pinning the pre-invalidation one.
 *  - mMeasureCacheValid is cleared so nothing can reuse a half-produced result
 *    while the pass is running.
 *  - mArrangeCacheValid is cleared because a full Measure can change this view's
 *    measured size, which is an input to its own arrangement; an arrange result
 *    produced against the previous measurement must not survive it
 *    (plan34 3.1, measure invariant 8).
 *
 * Entry sets mMeasureCacheValid = false, so a pass left without reaching its
 * publish point (exception, assertion unwind, early return) is never treated as
 * a valid cached result: the next Measure() simply misses and recomputes. That
 * abnormal exit also leaves mMeasureDirty consumed. No stale result can be
 * served (the invalid cache forces the recompute), and any later invalidation
 * still propagates and registers because InvalidateMeasure() has no
 * already-dirty short-circuit. Nothing that schedules work reads the consumed
 * bit either: a standalone view re-registers on every scene connection whatever
 * its dirty state (OnViewSceneConnection), is re-driven by its parent's
 * MeasureStandaloneChildren and is re-invalidated by any reparent, so the abort
 * recovers. Exit only
 * restores mMeasureInProgress; it must NOT re-arm mMeasureDirty, because the
 * guard cannot also register the view with the LayoutController, so a re-armed
 * view would sit dirty with no pass scheduled to consume it until some
 * unrelated invalidation happened to arrive. The destructor must stay
 * non-throwing: it can run during unwinding, so it must not call into
 * LayoutController (whose accessors assert).
 */
struct ViewDataImpl::MeasurePassGuard
{
  explicit MeasurePassGuard(ViewDataImpl& data)
  : mData(data)
  {
    ++gActiveLayoutPassDepth;
    mData.mMeasureInProgress   = true;
    mData.mMeasureDirty        = false;
    mData.mMeasurePassPoisoned = false;
    mData.DropMeasureCacheEntry();
    mData.DropArrangeCacheEntry();
  }

  ~MeasurePassGuard()
  {
    mData.mMeasureInProgress = false;

    // Leaving the OUTERMOST pass ends the invalidation propagation generation, exactly as
    // the controller's drain does. Load-bearing, not tidiness: a pass is the only
    // thing that consumes dirty bits, so a generation record written BEFORE a pass no
    // longer proves "the chain I walked is still marked" AFTER one -- a manual
    // Measure()/Arrange() on an ancestor (both are public API) can consume the whole
    // chain's dirty without any drain. Ending the generation here makes the next
    // invalidation walk in full.
    //
    // "Outermost" is decided by gActiveLayoutPassDepth, which an arrange cache-HIT
    // REPLAY also holds (ReplayPassScope). A replay consumes no dirty of its own, so it
    // never creates the staleness this ends -- but it can HOST a re-entered producer pass
    // that does, and that inner guard would see the depth fall to 1 rather than 0. Every
    // frame that can be outermost therefore ends the generation, and a settled steady
    // state pays at most one extra full ancestor walk on the next invalidation.
    if(--gActiveLayoutPassDepth == 0u)
    {
      LayoutInvalidation::AdvanceGeneration();
    }
  }

  MeasurePassGuard(const MeasurePassGuard&)            = delete;
  MeasurePassGuard& operator=(const MeasurePassGuard&) = delete;

  ViewDataImpl& mData;
};

/**
 * RAII transaction guard for one Arrange() pass on a single view.
 *
 * Mirrors MeasurePassGuard over the arrange axis and additionally clears
 * mEffectiveScaleInvalidatedDuringPass, which is likewise pass-local: it records
 * that a reparent / scale-context reset invalidated the cached effective scale WHILE
 * this pass was running, and mArrangeCacheBlockedDuringPass, the pass-local
 * record of a FRESHNESS-only invalidation (a cache-only ancestor drop, which
 * raises no dirty bit and schedules nothing). The latter blocks this pass's
 * cache publish but must stay invisible to the pure-poison follow-up branch:
 * a cache-only invalidation must never turn into a scheduled layout.
 *
 * As with the measure guard, mArrangeDirty is CONSUMED at entry, so an
 * InvalidateArrange() raised while this pass is running survives it and blocks
 * the conditional publish at the end. The destructor only restores
 * mArrangeInProgress and must not re-arm mArrangeDirty (same reason as
 * MeasurePassGuard) nor throw.
 *
 * The arrange cache-HIT test runs BEFORE this guard is constructed (again
 * mirroring the measure side): entry clears mArrangeCacheValid and consumes the
 * dirty / poison bits, so constructing the guard first would destroy the very
 * cache entry the hit is there to serve, and would hide a poison left by the
 * previous pass.
 */
struct ViewDataImpl::ArrangePassGuard
{
  explicit ArrangePassGuard(ViewDataImpl& data)
  : mData(data)
  {
    ++gActiveLayoutPassDepth;
    mData.mArrangeInProgress                   = true;
    mData.mArrangeDirty                        = false;
    mData.mArrangePassPoisoned                 = false;
    mData.mArrangeCacheBlockedDuringPass       = false;
    mData.mEffectiveScaleInvalidatedDuringPass = false;
    mData.DropArrangeCacheEntry();
  }

  ~ArrangePassGuard()
  {
    mData.mArrangeInProgress = false;

    // See MeasurePassGuard: leaving the outermost pass ends the propagation generation,
    // so no generation record can outlive the dirty bits its walk set.
    if(--gActiveLayoutPassDepth == 0u)
    {
      LayoutInvalidation::AdvanceGeneration();
    }
  }

  ArrangePassGuard(const ArrangePassGuard&)            = delete;
  ArrangePassGuard& operator=(const ArrangePassGuard&) = delete;

  ViewDataImpl& mData;
};

/**
 * RAII transaction scope for one arrange cache-HIT replay SUBTREE.
 *
 * Constructed exactly once, at the hit site in ArrangeImpl, and it owns nothing but the
 * thread-local layout-pass depth. Holding that depth open for the whole replay is what
 * puts a replay INSIDE the layout processing window:
 *
 *  - the replay WRITES actor properties (ApplySelfBoundsIfChanged), and every such write
 *    goes Actor::SetPositionX/SetWidth -> Object::SetProperty -> OnPropertySet plus a
 *    synchronous PropertySetSignal emit, so arbitrary application code runs inside it;
 *  - an invalidation raised by that code must therefore be PARKED, not allowed to arm an
 *    idle wake. LayoutController::RequestIdleWakeIfAllowed reads exactly this depth
 *    (ViewDataImpl::IsLayoutPassOnStack). Before this scope existed the hit path ran with
 *    depth 0 and such an invalidation woke the loop from inside layout processing;
 *  - the same depth disables the propagation-generation short-circuit in
 *    InvalidateMeasure/InvalidateArrange, so a mid-replay invalidation walks its ancestor
 *    chain IN FULL and poisons every in-progress ancestor rather than trusting a
 *    registration recorded before the replay began.
 *
 * NOT ArrangePassGuard: that guard's entry consumes mArrangeDirty and clears
 * mArrangeCacheValid -- the very entry this hit exists to serve. A replay must leave the
 * cache, the dirty bits and the poison bits exactly as it found them, so that an
 * invalidation raised mid-replay survives the unwind untouched.
 */
struct ViewDataImpl::ReplayPassScope
{
  ReplayPassScope()
  {
    ++gActiveLayoutPassDepth;
  }

  ~ReplayPassScope()
  {
    // The generation is ended by whichever frame is OUTERMOST, and a replay can be that
    // frame (the controller's arrange step reaches the hit with the measure guard already
    // unwound). A replay of its own consumes no dirty bit and would not need to end the
    // generation -- but a producer pass RE-ENTERED from a property-set observer inside the
    // replay does consume one, and its own guard sees the depth fall to 1, not 0. Ending
    // it here is what keeps "no generation record outlives the dirty bits its walk set"
    // true for that nesting. The cost is at most one extra full ancestor walk on the next
    // invalidation, which is idempotent; the alternative failure mode is a swallowed
    // registration.
    if(--gActiveLayoutPassDepth == 0u)
    {
      LayoutInvalidation::AdvanceGeneration();
    }
  }

  ReplayPassScope(const ReplayPassScope&)            = delete;
  ReplayPassScope& operator=(const ReplayPassScope&) = delete;
};

/**
 * RAII scope for ONE node visited by an arrange cache-HIT replay.
 *
 * Raises mArrangeInProgress for the whole of that node's replay -- its self apply, its
 * child recursion and its LayoutFinished registration -- so the release-mode re-entrancy
 * guard at the top of ArrangeImpl covers a replay exactly as it covers a producer pass.
 * Without it a PropertySetSignal observer woken by the self apply could call Arrange() on
 * the very view being replayed, re-run its producer underneath the replay and publish a
 * result the replay then writes over.
 *
 * mArrangeReplayInProgress rides alongside so the three OWNERSHIP tests that read
 * mArrangeInProgress can tell a replay from a producer; see that member's documentation.
 *
 * SAVE/RESTORE rather than set/clear, because the scope genuinely NESTS on itself. A
 * legal application pattern reaches that nesting:
 *
 *   1. a replay writes this node's POSITION_X;
 *   2. a PropertySetSignal observer wakes and calls Arrange(sameSlot) on this node's
 *      PARENT -- a public call on a view that is not itself in progress;
 *   3. the parent's hit gate cannot see the replay underneath it, because a replay leaves
 *      mArrangeCacheValid untouched, so the parent hits and starts its own replay;
 *   4. that replay descends into this node, whose mArrangeInProgress is still true.
 *
 * Save/restore is what makes the re-entry benign: the inner scope restores the outer
 * scope's flags instead of clearing them, so the outer replay's re-entrancy protection
 * survives its own inner one, and the writes themselves are same-value applies against
 * the same cached geometry -- idempotent by construction. This is also the shape
 * ManualProcessScope and ActiveLayoutFinishedScope use in LayoutController.
 */
struct ViewDataImpl::ReplayNodeScope
{
  explicit ReplayNodeScope(ViewDataImpl& data)
  : mData(data),
    mPreviousInProgress(data.mArrangeInProgress),
    mPreviousReplay(data.mArrangeReplayInProgress)
  {
    mData.mArrangeInProgress       = true;
    mData.mArrangeReplayInProgress = true;
  }

  ~ReplayNodeScope()
  {
    mData.mArrangeReplayInProgress = mPreviousReplay;
    mData.mArrangeInProgress       = mPreviousInProgress;
  }

  ReplayNodeScope(const ReplayNodeScope&)            = delete;
  ReplayNodeScope& operator=(const ReplayNodeScope&) = delete;

  ViewDataImpl& mData;
  bool          mPreviousInProgress;
  bool          mPreviousReplay;
};

// clang-format off
// Properties registered without macro to use specific member variables.
const PropertyRegistration ViewDataImpl::PROPERTY_5(typeRegistration,  "background",                     Ui::Integration::View::Property::BACKGROUND,                       Property::MAP,     &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_6(typeRegistration,  "margin",                         Ui::View::Property::MARGIN,                           Property::VECTOR4, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_7(typeRegistration,  "padding",                        Ui::View::Property::PADDING,                          Property::VECTOR4, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_11(typeRegistration, "leftFocusableViewId",           Ui::View::Property::LEFT_FOCUSABLE_VIEW_ID,          Property::INTEGER, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_12(typeRegistration, "rightFocusableViewId",          Ui::View::Property::RIGHT_FOCUSABLE_VIEW_ID,         Property::INTEGER, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_13(typeRegistration, "upFocusableViewId",             Ui::View::Property::UP_FOCUSABLE_VIEW_ID,            Property::INTEGER, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_14(typeRegistration, "downFocusableViewId",           Ui::View::Property::DOWN_FOCUSABLE_VIEW_ID,          Property::INTEGER, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_15(typeRegistration, "shadow",                         Ui::Integration::View::Property::SHADOW,                           Property::MAP,     &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_22(typeRegistration, "dispatchKeyEvents",              Ui::View::Property::DISPATCH_KEY_EVENTS,              Property::BOOLEAN, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_24(typeRegistration, "clockwiseFocusableViewId",      Ui::View::Property::CLOCKWISE_FOCUSABLE_VIEW_ID,     Property::INTEGER, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_25(typeRegistration, "counterClockwiseFocusableViewId", Ui::View::Property::COUNTER_CLOCKWISE_FOCUSABLE_VIEW_ID, Property::INTEGER, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_32(typeRegistration, "innerShadow",                    Ui::Integration::View::Property::INNER_SHADOW,                     Property::MAP,     &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_33(typeRegistration, "borderline",                     Ui::Integration::View::Property::BORDERLINE,                       Property::MAP,     &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_34(typeRegistration, "requestedWidth",                 Ui::View::Property::REQUESTED_WIDTH,                  Property::FLOAT,   &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_35(typeRegistration, "requestedHeight",                Ui::View::Property::REQUESTED_HEIGHT,                 Property::FLOAT,   &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_36(typeRegistration, "minimumWidth",                   Ui::View::Property::MINIMUM_WIDTH,                    Property::FLOAT,   &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_37(typeRegistration, "minimumHeight",                  Ui::View::Property::MINIMUM_HEIGHT,                   Property::FLOAT,   &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_38(typeRegistration, "maximumWidth",                   Ui::View::Property::MAXIMUM_WIDTH,                    Property::FLOAT,   &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_39(typeRegistration, "maximumHeight",                  Ui::View::Property::MAXIMUM_HEIGHT,                   Property::FLOAT,   &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_40(typeRegistration, "layoutMode",                     Ui::View::Property::LAYOUT_MODE,                      Property::INTEGER, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_42(typeRegistration, "focusGroup",             Ui::View::Property::FOCUS_GROUP,             Property::BOOLEAN, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_43(typeRegistration, "forwardFocusableViewId",  Ui::View::Property::FORWARD_FOCUSABLE_VIEW_ID,  Property::INTEGER, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);
const PropertyRegistration ViewDataImpl::PROPERTY_44(typeRegistration, "backwardFocusableViewId", Ui::View::Property::BACKWARD_FOCUSABLE_VIEW_ID, Property::INTEGER, &ViewDataImpl::SetProperty, &ViewDataImpl::GetProperty);

// Animatable without uniform
const AnimatablePropertyRegistration ViewDataImpl::ANIMATABLE_PROPERTY_1(typeRegistration, "viewCornerRadius",       Ui::View::Property::CORNER_RADIUS,        Property::VECTOR4, &ViewDataImpl::SetProperty, nullptr);
const AnimatablePropertyRegistration ViewDataImpl::ANIMATABLE_PROPERTY_2(typeRegistration, "viewCornerRadiusPolicy", Ui::View::Property::CORNER_RADIUS_POLICY, Property::Value(static_cast<int>(Ui::Integration::Visual::Transform::Policy::ABSOLUTE)), &ViewDataImpl::SetProperty, nullptr); ///< Make animatable, for constarint-input
const AnimatablePropertyRegistration ViewDataImpl::ANIMATABLE_PROPERTY_3(typeRegistration, "viewCornerSquareness",   Ui::View::Property::CORNER_SQUARENESS,    Property::VECTOR4, &ViewDataImpl::SetProperty, nullptr);
const AnimatablePropertyRegistration ViewDataImpl::ANIMATABLE_PROPERTY_4(typeRegistration, "viewBorderlineWidth",    Ui::View::Property::BORDERLINE_WIDTH,     Property::FLOAT,   &ViewDataImpl::SetProperty, nullptr);
const AnimatablePropertyRegistration ViewDataImpl::ANIMATABLE_PROPERTY_5(typeRegistration, "viewBorderlineColor",    Ui::View::Property::BORDERLINE_COLOR,     Property::Value(Color::BLACK), &ViewDataImpl::SetProperty, nullptr);
const AnimatablePropertyRegistration ViewDataImpl::ANIMATABLE_PROPERTY_6(typeRegistration, "viewBorderlineOffset",   Ui::View::Property::BORDERLINE_OFFSET,    Property::FLOAT,   &ViewDataImpl::SetProperty, nullptr);

// Animatable with uniform
const AnimatablePropertyRegistration ViewDataImpl::ANIMATABLE_PROPERTY_7(typeRegistration, "viewEffectiveScale", VIEW_EFFECTIVE_SCALE_PROPERTY_INDEX, Property::Value(1.0f), &ViewDataImpl::SetProperty, nullptr); ///< Make animatable, for use it as uniform

// clang-format on

ViewDataImpl::ViewDataImpl(ViewImpl& viewImpl)
: mViewImpl(viewImpl),
  // mLayoutMode and mRequestedWidth are initialised here, out of their logical
  // group, because -Wreorder requires declaration order and both are parked at the
  // top of the class for packing. See the PACKING notes in view-data-impl.h.
  mLayoutMode(Ui::LayoutMode::DEFAULT),
  mRequestedWidth(WRAP_CONTENT),
  mCoreInteractionObject(nullptr),
  mVisualData(nullptr),
  mAttachments(nullptr),
  mFocusNavigationData(nullptr),
  mRenderEffectData(nullptr),
  mResourceReadyData(nullptr),
  mRequestedX(0.0f),
  mRequestedY(0.0f),
  mMeasuredSize{0.0f, 0.0f},
  // Pure cache keys; their initial values are never consulted because
  // mMeasureCacheValid starts false. NaN is nevertheless the fail-safe choice for the
  // constraint: it compares unequal to everything, including itself, so a predicate
  // that somehow reached it without the validity bit would MISS rather than serve.
  // The scale and input KEYS get no such sentinel: they share their slots with the
  // propagation records (see the unions in the header), whose default construction
  // is 0 = "never propagated", which no live generation ever equals, so the first
  // invalidation on each axis always walks.
  mLastMeasureConstraint{std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::quiet_NaN()},
  mArrangedBounds{0.0f, 0.0f, 0.0f, 0.0f},
  mMargin(),
  mPadding(),
  mSize(0, 0),
  mLastArrangedRenderEffectSize(0, 0),
  mRequestedHeight(WRAP_CONTENT),
  mAccessibilityData(nullptr),
  mAccessibleObjectCreator(nullptr),
  mAccessibilityRole{static_cast<int32_t>(Accessibility::Role::NONE)},
  mSkipChildrenUpdate(false),
  mMeasureCacheValid(false),
  mMeasureDirty(false),
  mMeasureInProgress(false),
  mMeasurePassPoisoned(false),
  mMeasuredSlotUnconsumed(false),
  mArrangeCacheValid(false),
  mArrangeDirty(false),
  mArrangeInProgress(false),
  mArrangeReplayInProgress(false),
  mArrangePassPoisoned(false),
  mArrangeCacheBlockedDuringPass(false),
  mArrangeResultAvailable(false),
  // ArrangePolicy::IF_CHANGED is the default for OnArrange, callbacks and managers.
  // These bits record only the ArrangePolicy::ALWAYS opt-out; the active producer's bit is
  // derived whenever producer selection or policy changes.
  mArrangeOverrideAlways(false),
  mArrangeCallbackAlways(false),
  mArrangeProducerAlways(false),
  mEffectiveScaleValid(false),
  mEffectiveScaleActorSynced(false),
  mEffectiveScaleInvalidatedDuringPass(false),
  mInitialLayoutDone(false),
  mInitialEnterSettled(false),
  mIsFocusGroup(false),
  mBorderlineUsesGradient(false),
  mDispatchKeyEvents(true),
  mAccessibleCreatable(true),
  mProcessorRegistered(false),
  mFittingModeLayoutFinishedSignalConnected(false),
  mDefaultFocusIndicatorSuppressedByStateEffect(false),
  mLayoutDirectionSignalConnected(false),
  mInPassInvalidationWarned(false),
  mChildOrderSignalConnected(false),
  // Pure cache key; its initial value is never consulted because
  // mArrangeCacheValid starts false.
  mLastArrangeDirection(Dali::LayoutDirection::LEFT_TO_RIGHT),
  mLayoutTransitionMode(LayoutTransitionMode::AUTO),
  // AT_MOST is the zero value and the meaning every constraint had before modes existed.
  // Never consulted as a KEY before the first publish (mMeasureCacheValid starts false).
  mMeasureModeWidth(MeasureMode::AT_MOST),
  mMeasureModeHeight(MeasureMode::AT_MOST),
  mKeyEventDispatchInProgress(false),
  mFlags(ViewImpl::ViewBehaviour(ViewImpl::VIEW_BEHAVIOUR_DEFAULT))
{
  static const bool effectiveScalePropertyIndexRegistered = []
  {
    // Register effective scale property index to core side only once.
    // It will be used for partial update calculation.
    Dali::VisualRenderer::SetEffectiveScalePropertyIndex(VIEW_EFFECTIVE_SCALE_PROPERTY_INDEX, "viewEffectiveScale");
    return true;
  }();
  (void)effectiveScalePropertyIndexRegistered;
}

ViewDataImpl::~ViewDataImpl()
{
  if(mVisualData)
  {
    mVisualData->ClearVisuals();
  }

  if(mProcessorRegistered && Adaptor::IsAvailable())
  {
    // Unregister the processor from the adaptor
    Adaptor::Get().UnregisterProcessorOnce(*this, true);
  }

  if(mResourceReadyData && mResourceReadyData->idleCallback && Adaptor::IsAvailable())
  {
    // Removes the callback from the callback manager in case the view is destroyed before the callback is executed.
    Adaptor::Get().RemoveIdle(mResourceReadyData->idleCallback);
  }
}

void ViewDataImpl::SetBehaviourFlags(ViewImpl::ViewBehaviour behaviourFlags)
{
  mFlags = behaviourFlags;
}

bool ViewDataImpl::AreVisualsEnabled() const
{
  return !(mFlags & Ui::ViewImpl::ViewBehaviour::DISABLE_VISUALS);
}

bool ViewDataImpl::CanUseVisuals() const
{
  return AreVisualsEnabled() && (mViewImpl.GetOwner() != nullptr);
}

void ViewDataImpl::Destroy()
{
  auto colorManager = UiColorManager::Get();
  if(colorManager)
  {
    GetImpl(colorManager).ClearBindings(mViewImpl.GetOwner());
  }

  auto localizationManager = UiLocalizationManager::Get();
  if(localizationManager)
  {
    GetImpl(localizationManager).ClearBindings(mViewImpl.GetOwner());
  }

  NotifyTraitsViewDestroying();
  LayoutController::UnregisterFromAll(&mViewImpl);
  ClearRenderEffect();
}

ViewDataImpl::VisualData& ViewDataImpl::EnsureVisualData()
{
  if(!mVisualData)
  {
    mVisualData = std::make_unique<VisualData>(*this);
  }
  return *mVisualData;
}

MeasuredSize ViewDataImpl::MeasureDefault(float widthConstraint, float heightConstraint)
{
  float s    = GetEffectiveLayoutScale();
  float natW = (widthConstraint >= 0.f && s > 0.f) ? widthConstraint / s : widthConstraint;
  float natH = (heightConstraint >= 0.f && s > 0.f) ? heightConstraint / s : heightConstraint;

  float pw = static_cast<float>(mPadding.start + mPadding.end);
  float ph = static_cast<float>(mPadding.top + mPadding.bottom);

  // An explicit size is laid out clamped by this view's own minimum/maximum (Measure() clamps
  // the report, ArrangeImpl the slot), so the content is measured inside that clamped size --
  // the size ArrangeDefault lays the children out in when the parent places this view at its
  // measured size. The same expression as the provisional extent handed to STANDALONE children.
  float effectiveWidth  = (mRequestedWidth >= 0) ? std::min(std::max(mRequestedWidth, GetMinimumWidth()), GetMaximumWidth()) : natW;
  float effectiveHeight = (mRequestedHeight >= 0) ? std::min(std::max(mRequestedHeight, GetMinimumHeight()), GetMaximumHeight()) : natH;

  float contentWidth  = std::max(0.0f, effectiveWidth - pw);
  float contentHeight = std::max(0.0f, effectiveHeight - ph);

  // The branch key is "does this view have a child that CONTRIBUTES to its measured
  // size", not "does it have any child at all". Standalone children are excluded from
  // this accumulation -- the loop below skips them, and View's public contract
  // (view.h) says a standalone child does not affect its parent's measurement --
  // so a view whose ONLY children are standalone accumulates nothing. Keying the branch on
  // mChildren.Empty() sent such a view down the accumulation path with maxRight/maxBottom
  // still 0, skipping the background natural-size path below entirely and measuring
  // 0 x 0 where the same view with NO children measures its background.
  //
  // One O(direct children) pre-scan rather than a flag set by the loop: the branch has to
  // choose its formula BEFORE the loop runs. Each step is a layout-mode read with no
  // property access, and it stops at the first contributing child, so the ordinary case
  // costs one iteration.
  //
  // NOT fixed by adding a parent invalidation anywhere: the value is wrong on the very
  // first measurement, so there is nothing to invalidate.
  bool hasContributingChild = false;
  for(Dali::Vector<View>::ConstIterator it = mChildren.Begin(), end = mChildren.End(); it != end; ++it)
  {
    if(!IntegrationView::IsLayoutModeStandalone(GetImpl(*it)))
    {
      hasContributingChild = true;
      break;
    }
  }

  if(hasContributingChild)
  {
    // Measure modes. The default container is mode-aware only as exactly a plain ViewImpl
    // with no layout callback; a ViewImpl subclass reaching this function through
    // ViewImpl::OnMeasure (or a view with an arrange callback) passes its children the
    // custom-parent modes (DeriveChildModesAsCustomParent) in one step, as before. Evaluated
    // here only: the leaf branch below never measures a child, so a leaf pays no lookup.
    //
    // On an axis whose extent is DETERMINED (explicit, MATCH_PARENT, or measured EXACTLY), a
    // MATCH_PARENT child is measured EXACTLY at the content extent in one step -- today's
    // number. On an UNDETERMINED axis (WRAP_CONTENT measured AT_MOST) the extent is the aggregate
    // of the children, so a MATCH_PARENT child is first measured as before (a probe: it
    // reports what it always reported, so the aggregate is unchanged), and once the extent is
    // resolved it is re-measured EXACTLY at the slot ArrangeDefault will give it. A step-2
    // result feeds only the OTHER axis' aggregate.
    const MeasureModeParent parentKind       = GetMeasureModeParent();
    const bool              modeAware        = (parentKind == MeasureModeParent::DEFAULT);
    const bool              legacyDerivation = (parentKind == MeasureModeParent::NONE);
    const bool              widthDetermined  = !modeAware || IsWidthDetermined();
    const bool              heightDetermined = !modeAware || IsHeightDetermined();

    // Step 2 runs only for a MATCH_PARENT child on an axis this container cannot resolve before
    // its children are measured. Without one, the loop below is the one-step loop and records
    // nothing.
    bool needStepTwo = false;
    if(modeAware && (!widthDetermined || !heightDetermined))
    {
      for(Dali::Vector<View>::ConstIterator it = mChildren.Begin(), end = mChildren.End(); it != end; ++it)
      {
        const ViewImpl& childImpl = GetImpl(*it);
        if(IntegrationView::IsLayoutModeStandalone(childImpl))
        {
          continue;
        }
        if((!widthDetermined && childImpl.GetRequestedWidth() == MATCH_PARENT) ||
           (!heightDetermined && childImpl.GetRequestedHeight() == MATCH_PARENT))
        {
          needStepTwo = true;
          break;
        }
      }
    }
    const bool twoStep = modeAware && needStepTwo;

    // Per contributing child, recorded only on the two-step branch: what step 1 passed, and
    // the bottom contribution step 2 may replace.
    struct StepOneRecord
    {
      ViewImpl*   impl;
      float       childY;
      float       natMarginH;
      float       visMarginW; ///< ArrangeDefault's expression, so step 2 hands out its slot
      float       visMarginH;
      float       widthConstraint;
      float       heightConstraint;
      MeasureMode modeW;
      MeasureMode modeH;
      bool        matchW;
      bool        matchH;
      float       bottom;
    };
    std::vector<StepOneRecord> records;

    float                 maxRight    = 0.0f;
    float                 maxRightOwn = 0.0f; ///< maxRight over the children that are not MATCH_PARENT on the width
    float                 maxBottom   = 0.0f;
    std::vector<Ui::View> childSnapshot(mChildren.Begin(), mChildren.End());
    if(twoStep)
    {
      records.reserve(childSnapshot.size());
    }
    for(auto& childView : childSnapshot)
    {
      ViewImpl& childImpl = GetImpl(childView);
      if(IntegrationView::IsLayoutModeStandalone(childImpl))
      {
        continue;
      }

      float  childScale            = GetEffectiveLayoutScaleOf(childImpl);
      Insets margin                = childImpl.GetMargin();
      float  marginW               = static_cast<float>(margin.start + margin.end) * childScale;
      float  marginH               = static_cast<float>(margin.top + margin.bottom) * childScale;
      float  childWidthConstraint  = std::max(0.0f, contentWidth * s - marginW);
      float  childHeightConstraint = std::max(0.0f, contentHeight * s - marginH);

      MeasureMode      modeW  = MeasureMode::AT_MOST;
      MeasureMode      modeH  = MeasureMode::AT_MOST;
      MeasureModeCheck check  = MeasureModeCheck::NONE;
      bool             matchW = false;
      bool             matchH = false;
      if(modeAware)
      {
        matchW = (childImpl.GetRequestedWidth() == MATCH_PARENT);
        matchH = (childImpl.GetRequestedHeight() == MATCH_PARENT);
        modeW  = (matchW && widthDetermined) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
        modeH  = (matchH && heightDetermined) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
        // A MATCH_PARENT axis this container cannot resolve yet is a probe; its exact call
        // follows in step 2 (or in ArrangeDefault), which is the one the derivation describes.
        check = ((matchW && !widthDetermined) || (matchH && !heightDetermined)) ? MeasureModeCheck::NONE : MeasureModeCheck::MATCHES_DERIVATION;
      }
      else if(legacyDerivation)
      {
        const MeasureModes legacy = DeriveChildModesAsCustomParent(childImpl.GetRequestedWidth(), childImpl.GetRequestedHeight());
        modeW                     = legacy.width;
        modeH                     = legacy.height;
        check                     = MeasureModeCheck::MATCHES_DERIVATION;
      }
      MeasuredSize childSize = ViewDataImpl::Get(childImpl).Measure(childWidthConstraint, childHeightConstraint, modeW, modeH, check);

      // The requested position is in the CHILD's natural units: ArrangeDefault scales it by
      // childScale, like the child's margin. In this view's natural units that is childScale / s
      // of the value -- exactly 1 for a child that inherits both scale terms (UiScalePolicy and
      // WindowScalePolicy INHERIT), whose scale is this view's own.
      float childNatW  = (s > 0.0f) ? childSize.width / s : childSize.width;
      float childNatH  = (s > 0.0f) ? childSize.height / s : childSize.height;
      float childX     = (s > 0.0f) ? childImpl.GetRequestedX() * (childScale / s) : childImpl.GetRequestedX();
      float childY     = (s > 0.0f) ? childImpl.GetRequestedY() * (childScale / s) : childImpl.GetRequestedY();
      float natMarginW = (s > 0.0f) ? marginW / s : marginW;
      float natMarginH = (s > 0.0f) ? marginH / s : marginH;
      maxRight         = std::max(maxRight, childX + natMarginW + childNatW);
      maxBottom        = std::max(maxBottom, childY + natMarginH + childNatH);
      if(!matchW)
      {
        maxRightOwn = std::max(maxRightOwn, childX + natMarginW + childNatW);
      }

      if(twoStep)
      {
        const float visMarginW = static_cast<float>(margin.start) * childScale + static_cast<float>(margin.end) * childScale;
        const float visMarginH = static_cast<float>(margin.top) * childScale + static_cast<float>(margin.bottom) * childScale;
        records.push_back(StepOneRecord{&childImpl, childY, natMarginH, visMarginW, visMarginH, childWidthConstraint, childHeightConstraint, modeW, modeH, matchW, matchH, childY + natMarginH + childNatH});
      }
    }

    MeasuredSize size;
    if(mRequestedWidth >= 0)
    {
      size.width = mRequestedWidth;
    }
    else if(mRequestedWidth == MATCH_PARENT)
    {
      size.width = GetMinimumWidth();
    }
    else
    {
      size.width = maxRight + pw;
      if(natW >= 0.0f)
      {
        size.width = std::min(size.width, natW);
      }
    }

    // The width this container reports -- the clamp Measure() applies to the result -- and
    // therefore the bounds its parent lays it out at; the slots below are ArrangeDefault's
    // expression with those bounds. Only an undetermined axis needs it.
    float reportedW = 0.0f;
    if(twoStep && !widthDetermined)
    {
      reportedW = std::min(std::max(size.width * s, GetMinimumWidth() * s), GetMaximumWidth() * s);
    }
    const float visPadLeft   = static_cast<float>(mPadding.start) * s;
    const float visPadRight  = static_cast<float>(mPadding.end) * s;
    const float visPadTop    = static_cast<float>(mPadding.top) * s;
    const float visPadBottom = static_cast<float>(mPadding.bottom) * s;

    // Whether this view has a width of its own: what the children that are not MATCH_PARENT on the
    // width (their positions and margins included), the padding and the own minimum/maximum give it.
    // Without one, every MATCH_PARENT-width child keeps its step-1 probe, whatever its margins:
    // the size its MATCH_PARENT siblings' margins or reports would give is not a slot.
    bool hasOwnWidth = false;
    if(twoStep && !widthDetermined)
    {
      hasOwnWidth = SnapEmptySlot(std::min(std::max((maxRightOwn + pw) * s, GetMinimumWidth() * s), GetMaximumWidth() * s) - visPadLeft - visPadRight) > 0.0f;
    }

    // Step 2a: the width is resolved; re-measure the MATCH_PARENT-width children EXACTLY at
    // their slot (a MATCH_PARENT x MATCH_PARENT child on an undetermined height waits for 2b, so it
    // is re-measured once). Their new heights replace their bottom contributions; the width
    // aggregate above is final. An empty slot (SnapEmptySlot) means nothing gives this view a width
    // of its own: the child is not measured exactly at it, its step-1 probe (its at-most report)
    // stands.
    if(twoStep && !widthDetermined)
    {
      bool bottomChanged = false;
      for(auto& record : records)
      {
        if(!record.matchW || (record.matchH && !heightDetermined))
        {
          continue;
        }
        const float slotW = hasOwnWidth ? SnapEmptySlot(reportedW - visPadLeft - visPadRight - record.visMarginW) : 0.0f;
        if(slotW <= 0.0f)
        {
          continue;
        }
        MeasuredSize exact     = ViewDataImpl::Get(*record.impl).Measure(slotW, record.heightConstraint, MeasureMode::EXACTLY, record.modeH, MeasureModeCheck::MATCHES_DERIVATION);
        const float  exactNatH = (s > 0.0f) ? exact.height / s : exact.height;
        record.bottom          = record.childY + record.natMarginH + exactNatH;
        bottomChanged          = true;
      }
      if(bottomChanged)
      {
        maxBottom = 0.0f;
        for(const auto& record : records)
        {
          maxBottom = std::max(maxBottom, record.bottom);
        }
      }
    }

    if(mRequestedHeight >= 0)
    {
      size.height = mRequestedHeight;
    }
    else if(mRequestedHeight == MATCH_PARENT)
    {
      size.height = GetMinimumHeight();
    }
    else
    {
      size.height = maxBottom + ph;
      if(natH >= 0.0f)
      {
        size.height = std::min(size.height, natH);
      }
    }

    // Step 2b: the height is resolved; re-measure the MATCH_PARENT-height children EXACTLY at
    // their slot. A MATCH_PARENT width is exact here too (the content extent when determined, the
    // step-2a slot otherwise); any other width keeps its step-1 number and mode. Widths are
    // not re-aggregated. An empty slot is never measured exactly: at an empty height slot the
    // step-1 probe stands, and an empty width slot keeps the probe's width number and mode.
    if(twoStep && !heightDetermined)
    {
      const float reportedH = std::min(std::max(size.height * s, GetMinimumHeight() * s), GetMaximumHeight() * s);
      // The height of its own, as for the width: the bottoms of the children that are not
      // MATCH_PARENT on the height (step 2a's included), the padding and the own minimum/maximum.
      float maxBottomOwn = 0.0f;
      for(const auto& record : records)
      {
        if(!record.matchH)
        {
          maxBottomOwn = std::max(maxBottomOwn, record.bottom);
        }
      }
      const bool hasOwnHeight = SnapEmptySlot(std::min(std::max((maxBottomOwn + ph) * s, GetMinimumHeight() * s), GetMaximumHeight() * s) - visPadTop - visPadBottom) > 0.0f;
      for(const auto& record : records)
      {
        if(!record.matchH)
        {
          continue;
        }
        const float slotH = hasOwnHeight ? SnapEmptySlot(reportedH - visPadTop - visPadBottom - record.visMarginH) : 0.0f;
        if(slotH <= 0.0f)
        {
          continue;
        }
        float            width     = record.widthConstraint;
        MeasureMode      widthMode = record.matchW ? MeasureMode::EXACTLY : record.modeW;
        MeasureModeCheck check     = MeasureModeCheck::MATCHES_DERIVATION;
        if(record.matchW && !widthDetermined)
        {
          const float slotW = hasOwnWidth ? SnapEmptySlot(reportedW - visPadLeft - visPadRight - record.visMarginW) : 0.0f;
          if(slotW > 0.0f)
          {
            width = slotW;
          }
          else
          {
            // The probe's width (AT_MOST at the budget) while the derivation says EXACTLY.
            widthMode = record.modeW;
            check     = MeasureModeCheck::NONE;
          }
        }
        ViewDataImpl::Get(*record.impl).Measure(width, slotH, widthMode, MeasureMode::EXACTLY, check);
      }
    }
    return {size.width * s, size.height * s};
  }

  MeasuredSize size;
  if(mRequestedWidth >= 0)
  {
    size.width = mRequestedWidth;
  }
  else if(mRequestedWidth == MATCH_PARENT)
  {
    size.width = GetMinimumWidth();
  }
  else
  {
    Vector3 naturalSize     = GetBackgroundVisualNaturalSize();
    float   contentNaturalW = std::max(0.0f, naturalSize.width - pw);
    size.width              = contentNaturalW + pw;
    if(natW >= 0.0f)
    {
      size.width = std::min(size.width, natW);
    }
  }
  if(mRequestedHeight >= 0)
  {
    size.height = mRequestedHeight;
  }
  else if(mRequestedHeight == MATCH_PARENT)
  {
    size.height = GetMinimumHeight();
  }
  else
  {
    Vector3 naturalSize     = GetBackgroundVisualNaturalSize();
    float   contentNaturalH = std::max(0.0f, naturalSize.height - ph);
    size.height             = contentNaturalH + ph;
    if(natH >= 0.0f)
    {
      size.height = std::min(size.height, natH);
    }
  }
  return {size.width * s, size.height * s};
}

LayoutRect ViewDataImpl::ArrangeDefault(const LayoutRect& bounds)
{
  // Self geometry is applied centrally in Arrange() via ApplySelfBoundsIfChanged;
  // the default arrange only places regular children and echoes the input bounds.
  if(!mChildren.Empty())
  {
    float s            = GetEffectiveLayoutScale();
    float visPadLeft   = static_cast<float>(mPadding.start) * s;
    float visPadRight  = static_cast<float>(mPadding.end) * s;
    float visPadTop    = static_cast<float>(mPadding.top) * s;
    float visPadBottom = static_cast<float>(mPadding.bottom) * s;

    // Mode-aware only as exactly a plain ViewImpl (see MeasureDefault); ImageViewImpl and
    // every other subclass reaching this through ViewImpl::OnArrange re-measure every
    // MATCH_PARENT child with the custom-parent modes, never skipped.
    const MeasureModeParent parentKind = GetMeasureModeParent();
    const bool              modeAware  = (parentKind == MeasureModeParent::DEFAULT);

    std::vector<Ui::View> childSnapshot(mChildren.Begin(), mChildren.End());
    for(auto& childView : childSnapshot)
    {
      ViewImpl& childImpl = GetImpl(childView);
      if(IntegrationView::IsLayoutModeStandalone(childImpl))
      {
        continue;
      }

      float        childScale      = GetEffectiveLayoutScaleOf(childImpl);
      Insets       margin          = childImpl.GetMargin();
      float        visMarginStart  = static_cast<float>(margin.start) * childScale;
      float        visMarginEnd    = static_cast<float>(margin.end) * childScale;
      float        visMarginTop    = static_cast<float>(margin.top) * childScale;
      float        visMarginBottom = static_cast<float>(margin.bottom) * childScale;
      float        visMarginW      = visMarginStart + visMarginEnd;
      float        visMarginH      = visMarginTop + visMarginBottom;
      MeasuredSize childMeasured   = childImpl.GetMeasuredSize();
      float        childW          = childMeasured.width;
      float        childH          = childMeasured.height;

      if(childImpl.GetRequestedWidth() == MATCH_PARENT)
      {
        childW = std::max(0.0f, bounds.width - visPadLeft - visPadRight - visMarginW);
      }
      if(childImpl.GetRequestedHeight() == MATCH_PARENT)
      {
        childH = std::max(0.0f, bounds.height - visPadTop - visPadBottom - visMarginH);
      }
      // The requested position is the child's own, scaled like its margin.
      float childX = visPadLeft + visMarginStart + childImpl.GetRequestedX() * childScale;
      float childY = visPadTop + visMarginTop + childImpl.GetRequestedY() * childScale;

      if(childImpl.GetRequestedWidth() == MATCH_PARENT || childImpl.GetRequestedHeight() == MATCH_PARENT)
      {
        ViewDataImpl& childData = ViewDataImpl::Get(childImpl);
        if(modeAware)
        {
          // A MATCH_PARENT axis is assigned its slot (EXACTLY); any other axis carries the
          // child's own measured size back to it. Skipped when the child already holds a
          // measurement for exactly this slot (the measure pass's step 2 or one-step call).
          const MeasureMode modeW = (childImpl.GetRequestedWidth() == MATCH_PARENT) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
          const MeasureMode modeH = (childImpl.GetRequestedHeight() == MATCH_PARENT) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
          if(!childData.CanSkipArrangeRemeasure(childW, childH, modeW, modeH))
          {
            LayoutDependency::ArrangeOwnedMeasureScope ownerScope(&mViewImpl);
            childData.Measure(childW, childH, modeW, modeH, MeasureModeCheck::MATCHES_DERIVATION);
          }
        }
        else
        {
          const MeasureModes                         legacy = (parentKind == MeasureModeParent::NONE)
                                                                ? DeriveChildModesAsCustomParent(childImpl.GetRequestedWidth(), childImpl.GetRequestedHeight())
                                                                : MeasureModes{};
          LayoutDependency::ArrangeOwnedMeasureScope ownerScope(&mViewImpl);
          childData.Measure(childW, childH, legacy.width, legacy.height, (parentKind == MeasureModeParent::NONE) ? MeasureModeCheck::MATCHES_DERIVATION : MeasureModeCheck::NONE);
        }
      }

      childImpl.Arrange(LayoutRect(childX, childY, childW, childH));
    }
  }

  return bounds;
}

bool ViewDataImpl::HandleKeyEventDefault(const Dali::KeyEvent& event)
{
  if(auto* traitObject = GetCoreInteractionObject())
  {
    return traitObject->OnKeyEvent(View::DownCast(mViewImpl.Self()), event);
  }
  return false;
}

void ViewDataImpl::FinalizeKeyEventDispatchDefault()
{
  if(auto* traitObject = GetCoreInteractionObject())
  {
    traitObject->FinalizeKeyEventDispatch();
  }
}

bool ViewDataImpl::HasIntrinsicHoverHandlingDefault() const
{
  if(auto* traitObject = GetCoreInteractionObject())
  {
    return traitObject->HasIntrinsicHoverHandling();
  }
  return false;
}

bool ViewDataImpl::HasIntrinsicTouchHandlingDefault() const
{
  if(auto* traitObject = GetCoreInteractionObject())
  {
    return traitObject->HasIntrinsicTouchHandling();
  }
  return false;
}

bool ViewDataImpl::HandleHoverEventDefault(const Dali::HoverEvent& event)
{
  if(auto* traitObject = GetCoreInteractionObject())
  {
    return traitObject->OnHoverEvent(event);
  }
  return false;
}

bool ViewDataImpl::HandleTouchEventDefault(const Dali::TouchEvent& event)
{
  if(auto* traitObject = GetCoreInteractionObject())
  {
    return traitObject->OnTouchEvent(View::DownCast(mViewImpl.Self()), event);
  }
  return false;
}

void ViewDataImpl::FinalizeTouchEventDispatchDefault(const Dali::TouchEvent& event)
{
  if(auto* traitObject = GetCoreInteractionObject())
  {
    traitObject->FinalizeTouchEventDispatch(View::DownCast(mViewImpl.Self()), event);
  }
}

void ViewDataImpl::HandleFocusChangedDefault(bool focused)
{
  InputEvent cause;
  auto       focusManager = Ui::FocusManager::Get();
  if(focusManager)
  {
    cause = GetImpl(focusManager).FocusChangedContext(View::DownCast(mViewImpl.Self())).inputEvent;
  }

  const bool focusIndicated = focusManager && GetImpl(focusManager).FocusChangedContext(View::DownCast(mViewImpl.Self())).focusIndicated;
  SetState(ViewState::FOCUSED + (focusIndicated ? ViewState::FOCUS_INDICATED : ViewState::NORMAL), focused, cause);

  if(auto* traitObject = GetCoreInteractionObject())
  {
    if(auto* interactiveTraitImpl = traitObject->GetInteractiveTraitImpl())
    {
      interactiveTraitImpl->OnFocusedChanged(View::DownCast(mViewImpl.Self()), focused);
    }
  }

  EmitFocusChangedSignal(focused);
}

void ViewDataImpl::RelayoutDefault(const Vector2& size, RelayoutContainer& container)
{
  if(IntegrationView::HasLayoutCapability(mViewImpl) || GetParentView())
  {
    return;
  }

  if((mPadding.start != 0) || (mPadding.end != 0) || (mPadding.top != 0) ||
     (mPadding.bottom != 0) || (mMargin.start != 0) || (mMargin.end != 0) ||
     (mMargin.top != 0) || (mMargin.bottom != 0))
  {
    // Padding and margin are natural units; the relayout size is rendered.
    const float s = GetEffectiveLayoutScale();
    for(unsigned int i = 0, numChildren = mViewImpl.Self().GetChildCount(); i < numChildren; ++i)
    {
      Actor   child = mViewImpl.Self().GetChildAt(i);
      Vector2 newChildSize(size);

      Insets padding = mPadding;

      Dali::LayoutDirection::Type layoutDirection = mViewImpl.Self().GetEffectiveLayoutDirection();

      if(Dali::LayoutDirection::RIGHT_TO_LEFT == layoutDirection)
      {
        std::swap(padding.start, padding.end);
      }

      newChildSize.width  = size.width - (padding.start + padding.end) * s;
      newChildSize.height = size.height - (padding.top + padding.bottom) * s;

      Vector2 childOffset(0.f, 0.f);
      childOffset.x += (mMargin.start + padding.start) * s;
      childOffset.y += (mMargin.top + padding.top) * s;

      child.SetProperty(Actor::Property::POSITION, Vector2(childOffset.x, childOffset.y));

      container.Add(child, newChildSize);
    }
  }

  if(Dali::Integration::Accessibility::IsUp()) // LCOV_EXCL_LINE
  {
    auto accessible = GetAccessibleObject();
    if(DALI_LIKELY(accessible))
    {
      auto highlightFrame = accessible->GetHighlightActor();
      if(accessible->GetCurrentlyHighlightedActor() == mViewImpl.Self() &&
         highlightFrame.GetProperty<Vector3>(Dali::Actor::Property::SIZE).GetVectorXY() != size)
      {
        highlightFrame.SetProperty(Actor::Property::SIZE, size);
        container.Add(highlightFrame, size);
      }
    }
  }

  ApplyFittingMode(size);
}

const ViewState& ViewDataImpl::GetState() const
{
  return mState;
}

bool ViewDataImpl::IsEffectivelyFocused() const
{
  return ViewStateManager::Get().IsEffectivelyFocused(mViewImpl);
}

View::LayoutFinishedSignalType& ViewDataImpl::LayoutFinishedSignal()
{
  return mLayoutFinishedSignal;
}

View::StateChangedSignalType& ViewDataImpl::StateChangedSignal()
{
  return mStateChangedSignal;
}

Ui::View::ResourceReadySignalType& ViewDataImpl::ResourceReadySignal()
{
  return EnsureResourceReadyData().resourceReadySignal;
}

Ui::View::OffscreenRenderingFinishedSignalType& ViewDataImpl::OffscreenRenderingFinishedSignal()
{
  return EnsureRenderEffectData().offscreenRenderingFinishedSignal;
}

bool ViewDataImpl::HasLayoutFinishedSignalConnections() const
{
  return !mLayoutFinishedSignal.Empty();
}

void ViewDataImpl::EmitLayoutFinishedSignal(const LayoutRect& bounds)
{
  Dali::Ui::View handle(mViewImpl.GetOwner());
  if(handle && !mLayoutFinishedSignal.Empty())
  {
    mLayoutFinishedSignal.Emit(handle, bounds);
  }
}

PendingLayoutTransitionChanges ViewDataImpl::TakePendingLayoutTransitionChanges()
{
  PendingLayoutTransitionChanges changes;
  if(mLayoutTransitionData)
  {
    LayoutTransitionData& transitionData = *mLayoutTransitionData;
    std::swap(changes.enterChildren, transitionData.pendingEnterChildren);
    std::swap(changes.reorderedChildren, transitionData.pendingReorderedChildren);
    changes.hadChildRemoval               = transitionData.hasPendingChildRemoval;
    transitionData.hasPendingChildRemoval = false;
  }
  return changes;
}

Ui::InteractiveTrait ViewDataImpl::EnsureInteractiveTrait()
{
  auto* traitObject = GetCoreInteractionObject();

  if(!traitObject)
  {
    IntrusivePtr<CoreInteractionObject> newTraitObject = CoreInteractionObject::New();
    traitObject                                        = newTraitObject.Get();
    SetTrait(Integration::ReservedTraitId::CORE_INTERACTION_TRAITS, newTraitObject);
    AttachInteractiveStateEffect();
  }

  return Ui::InteractiveTrait::New(traitObject);
}

void ViewDataImpl::SetStateEffect(StateEffect effect)
{
  if(!effect)
  {
    effect = StateEffect::None();
  }
  ResetStateEffect(*this, effect);

  if(effect && !effect.IsNone() && IsInteractive())
  {
    GetImpl(effect).OnInteractiveAttached(View::DownCast(mViewImpl.Self()));
  }
  RefreshDefaultFocusIndicatorSuppression();
}

void ViewDataImpl::AttachInteractiveStateEffect()
{
  StateEffect existingEffect = GetKnownTraitHandle<StateEffect>(*this, Integration::ReservedTraitId::STATE_EFFECT);
  if(existingEffect)
  {
    GetImpl(existingEffect).OnInteractiveAttached(View::DownCast(mViewImpl.Self()));
    RefreshDefaultFocusIndicatorSuppression();
    return;
  }

  StateEffect defaultEffect = UiConfig::GetCurrent().GetDefaultStateEffectForInteractive();
  if(defaultEffect && !defaultEffect.IsNone())
  {
    ResetStateEffect(*this, defaultEffect);
    GetImpl(defaultEffect).OnInteractiveAttached(View::DownCast(mViewImpl.Self()));
    RefreshDefaultFocusIndicatorSuppression();
  }
}

bool ViewDataImpl::IsDefaultFocusIndicatorSuppressedByStateEffect() const
{
  return mDefaultFocusIndicatorSuppressedByStateEffect;
}

void ViewDataImpl::RefreshDefaultFocusIndicatorSuppression()
{
  bool        suppress = false;
  StateEffect effect   = GetKnownTraitHandle<StateEffect>(*this, Integration::ReservedTraitId::STATE_EFFECT);
  if(effect && !effect.IsNone())
  {
    suppress = GetImpl(effect).ShouldSuppressDefaultFocusIndicator(View::DownCast(mViewImpl.Self()));
  }

  if(mDefaultFocusIndicatorSuppressedByStateEffect == suppress)
  {
    return;
  }

  mDefaultFocusIndicatorSuppressedByStateEffect = suppress;

  Ui::FocusManager focusManager = Ui::FocusManager::Get();
  if(focusManager)
  {
    Dali::Ui::GetImpl(focusManager).RefreshFocusIndicator(Ui::View::DownCast(mViewImpl.Self()));
  }
}

void ViewDataImpl::InvalidateDefaultFocusIndicatorSuppression(const Integration::StateEffectImpl& effect)
{
  StateEffect current = GetKnownTraitHandle<StateEffect>(*this, Integration::ReservedTraitId::STATE_EFFECT);
  if(!current || current.IsNone() || (&GetImpl(current) != &effect))
  {
    return;
  }

  RefreshDefaultFocusIndicatorSuppression();
}

void ViewDataImpl::SetStateEffectTarget(View target)
{
  View owner = View::DownCast(mViewImpl.Self());
  if(target)
  {
    DALI_ASSERT_ALWAYS(IsSelfOrDescendant(owner, target) && "State effect target must be this View or a descendant");
  }

  StateEffectTargetTrait trait = GetOrCreateStateEffectTargetTrait(*this);
  trait.GetImpl().SetTargetId(target ? target.GetProperty<int32_t>(Actor::Property::ID) : StateEffectTargetTraitImpl::INVALID_TARGET_ID);

  StateEffect effect = GetKnownTraitHandle<StateEffect>(*this, Integration::ReservedTraitId::STATE_EFFECT);
  if(effect && !effect.IsNone())
  {
    GetImpl(effect).OnStateEffectTargetsChanged(owner);
  }
}

View ViewDataImpl::GetStateEffectTarget() const
{
  View                   owner = View::DownCast(mViewImpl.Self());
  StateEffectTargetTrait trait = GetKnownTraitHandle<StateEffectTargetTrait>(*this, Integration::ReservedTraitId::STATE_EFFECT_TARGET);
  if(!trait)
  {
    return owner;
  }

  View target = FindStateEffectTarget(owner, trait.GetImpl().GetTargetId());
  return target ? target : owner;
}

bool ViewDataImpl::IsInteractive() const
{
  auto* traitObject = GetCoreInteractionObject();
  return traitObject && traitObject->GetInteractiveTraitImpl();
}

Ui::SelectableTrait ViewDataImpl::EnsureSelectableTrait()
{
  auto* traitObject = GetCoreInteractionObject();

  if(!traitObject)
  {
    IntrusivePtr<CoreInteractionObject> newTraitObject = CoreInteractionObject::New();
    traitObject                                        = newTraitObject.Get();
    SetTrait(Integration::ReservedTraitId::CORE_INTERACTION_TRAITS, newTraitObject);
    AttachInteractiveStateEffect();
  }

  return Ui::SelectableTrait::New(traitObject);
}

bool ViewDataImpl::IsSelectable() const
{
  auto* traitObject = GetCoreInteractionObject();
  return traitObject && traitObject->GetSelectableTraitImpl();
}

Ui::GroupSelectableTrait ViewDataImpl::EnsureGroupSelectableTrait()
{
  auto* traitObject = GetCoreInteractionObject();

  if(!traitObject)
  {
    IntrusivePtr<CoreInteractionObject> newTraitObject = CoreInteractionObject::New();
    traitObject                                        = newTraitObject.Get();
    SetTrait(Integration::ReservedTraitId::CORE_INTERACTION_TRAITS, newTraitObject);
    AttachInteractiveStateEffect();
  }

  return Ui::GroupSelectableTrait::New(traitObject);
}

bool ViewDataImpl::IsGroupSelectable() const
{
  auto* traitObject = GetCoreInteractionObject();
  return traitObject && traitObject->GetGroupSelectableTraitImpl();
}

void ViewDataImpl::SetFocusNavigationCallback(FocusNavigationCallback callback)
{
  if(callback || mFocusNavigationData)
  {
    EnsureFocusNavigationData().callback = std::move(callback);
  }
}

void ViewDataImpl::RequestFocusNavigation(View currentFocusedView, FocusNavigationContext context, FocusNavigationResult& result)
{
  if(mFocusNavigationData && mFocusNavigationData->callback)
  {
    mFocusNavigationData->callback.Invoke(currentFocusedView, context, result);
    return;
  }
  mViewImpl.OnFocusNavigationRequested(currentFocusedView, context, result);
}

View ViewDataImpl::RequestFocus()
{
  if(mViewImpl.Self().HasAncestorBlockingFocus())
  {
    return View();
  }
  return mViewImpl.OnFocusRequested();
}

View ViewDataImpl::ResolveDefaultFocusRequest()
{
  Ui::View self = Ui::View::DownCast(mViewImpl.Self());
  if(IntegrationView::HasLayoutCapability(mViewImpl))
  {
    if(!self.IsAllowDescendantFocusEnabled())
    {
      return self.IsFocusable() && self.IsEnabled() && self.IsVisible() ? self : View();
    }

    for(auto& child : mChildren)
    {
      if(child && child.IsVisible())
      {
        View resolved = ViewDataImpl::Get(GetImpl(child)).RequestFocus();
        if(resolved)
        {
          return resolved;
        }
      }
    }
  }

  return self.IsFocusable() && self.IsEnabled() && self.IsVisible() ? self : View();
}

bool ViewDataImpl::IsFocusGroup() const
{
  return mIsFocusGroup;
}

void ViewDataImpl::SetAsFocusGroup(bool isFocusGroup)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::FOCUS_GROUP, isFocusGroup);
}

Ui::View::KeyEventSignalType& ViewDataImpl::KeyEventSignal()
{
  return mKeyEventSignal;
}

Ui::View::FocusChangedSignalType& ViewDataImpl::FocusChangedSignal()
{
  return mFocusChangedSignal;
}

bool ViewDataImpl::NotifyKeyEvent(const KeyEvent& event)
{
  Dali::Ui::View handle(mViewImpl.GetOwner());
  if(mViewImpl.FilterKeyEvent(event))
  {
    DALI_LOG_RELEASE_INFO("[KeyEvent] keyCode(%d), state(%s) consumed by View id(%d), name(%s) at View::FilterKeyEvent\n",
                          event.GetKeyCode(),
                          event.GetState() == KeyEvent::DOWN ? "DOWN" : "UP",
                          handle.GetProperty<int32_t>(Dali::Actor::Property::ID),
                          handle.GetProperty<Dali::String>(Dali::Actor::Property::NAME).CStr());
    return true;
  }

  DALI_ASSERT_DEBUG(!mKeyEventDispatchInProgress && "Nested key dispatch to the same view is unsupported");
  ScopedTrueFlag         dispatchFlagGuard(mKeyEventDispatchInProgress);
  ScopedKeyEventDispatch dispatchGuard(GetCoreInteractionObject());

  bool consumed = mViewImpl.OnKeyEvent(event);
  if(consumed)
  {
    DALI_LOG_RELEASE_INFO("[KeyEvent] keyCode(%d), state(%s) consumed by View id(%d), name(%s) at View::OnKeyEvent\n",
                          event.GetKeyCode(),
                          event.GetState() == KeyEvent::DOWN ? "DOWN" : "UP",
                          handle.GetProperty<int32_t>(Dali::Actor::Property::ID),
                          handle.GetProperty<Dali::String>(Dali::Actor::Property::NAME).CStr());
  }

  if(!mKeyEventSignal.Empty())
  {
    // Any connected callback consuming the event consumes it for all of them.
    const bool signalConsumed = mKeyEventSignal.EmitOr(handle, event);
    if(signalConsumed)
    {
      DALI_LOG_RELEASE_INFO("[KeyEvent] keyCode(%d), state(%s) consumed by View id(%d), name(%s) at View::KeyEventSignal\n",
                            event.GetKeyCode(),
                            event.GetState() == KeyEvent::DOWN ? "DOWN" : "UP",
                            handle.GetProperty<int32_t>(Dali::Actor::Property::ID),
                            handle.GetProperty<Dali::String>(Dali::Actor::Property::NAME).CStr());
    }
    consumed = consumed || signalConsumed;
  }

  mViewImpl.OnFinalizeKeyEventDispatch(event);

  return consumed;
}

bool ViewDataImpl::ActivateAccessibilityDefault()
{
  Ui::View   self = Ui::View::DownCast(mViewImpl.Self());
  InputEvent event(InputEventImpl::NewForBaseHandle(InputEventType::ACCESSIBILITY_ACTIVATION));

  Ui::FocusManager focusManager = Ui::FocusManager::Get();
  const bool       focused      = focusManager && GetImpl(focusManager).SetCurrentFocusView(self, event);

  bool clicked = false;
  if(mCoreInteractionObject)
  {
    clicked = mCoreInteractionObject->OnAccessibilityActivate(self, event);
  }

  return focused || clicked;
}

void ViewDataImpl::SetAccessibilityActivateCallback(Callback<bool(View)> callback)
{
  SetAccessibilityCallback(*this, ACCESSIBILITY_ACTIVATE_CALLBACK_TRAIT_ID, std::move(callback));
}

bool ViewDataImpl::DispatchAccessibilityActivate()
{
  IntrusivePtr<TraitObject> object = GetTrait(ACCESSIBILITY_ACTIVATE_CALLBACK_TRAIT_ID);
  if(object)
  {
    auto* callbackObject = static_cast<AccessibilityCallbackObject<bool(View)>*>(object.Get());
    return callbackObject->Invoke(Ui::View::DownCast(mViewImpl.Self()));
  }

  return mViewImpl.OnAccessibilityActivate();
}

void ViewDataImpl::SetAccessibilityEscapeCallback(Callback<bool(View)> callback)
{
  SetAccessibilityCallback(*this, ACCESSIBILITY_ESCAPE_CALLBACK_TRAIT_ID, std::move(callback));
}

bool ViewDataImpl::DispatchAccessibilityEscape()
{
  IntrusivePtr<TraitObject> object = GetTrait(ACCESSIBILITY_ESCAPE_CALLBACK_TRAIT_ID);
  if(object)
  {
    auto* callbackObject = static_cast<AccessibilityCallbackObject<bool(View)>*>(object.Get());
    return callbackObject->Invoke(Ui::View::DownCast(mViewImpl.Self()));
  }

  return mViewImpl.OnAccessibilityEscape();
}

void ViewDataImpl::SetAccessibilityPanCallback(Callback<bool(View, PanGesture)> callback)
{
  SetAccessibilityCallback(*this, ACCESSIBILITY_PAN_CALLBACK_TRAIT_ID, std::move(callback));
}

bool ViewDataImpl::DispatchAccessibilityPan(PanGesture gesture)
{
  IntrusivePtr<TraitObject> object = GetTrait(ACCESSIBILITY_PAN_CALLBACK_TRAIT_ID);
  if(object)
  {
    auto* callbackObject = static_cast<AccessibilityCallbackObject<bool(View, PanGesture)>*>(object.Get());
    return callbackObject->Invoke(Ui::View::DownCast(mViewImpl.Self()), std::move(gesture));
  }

  return mViewImpl.OnAccessibilityPan(std::move(gesture));
}

void ViewDataImpl::SetAccessibilityValueChangeCallback(Callback<bool(View, bool)> callback)
{
  SetAccessibilityCallback(*this, ACCESSIBILITY_VALUE_CHANGE_CALLBACK_TRAIT_ID, std::move(callback));
}

bool ViewDataImpl::DispatchAccessibilityValueChange(bool isIncreased)
{
  IntrusivePtr<TraitObject> object = GetTrait(ACCESSIBILITY_VALUE_CHANGE_CALLBACK_TRAIT_ID);
  if(object)
  {
    auto* callbackObject = static_cast<AccessibilityCallbackObject<bool(View, bool)>*>(object.Get());
    return callbackObject->Invoke(Ui::View::DownCast(mViewImpl.Self()), isIncreased);
  }

  return mViewImpl.OnAccessibilityValueChange(isIncreased);
}

void ViewDataImpl::SetAccessibilityScrollToChildCallback(Callback<bool(View, View)> callback)
{
  SetAccessibilityCallback(*this, ACCESSIBILITY_SCROLL_TO_CHILD_CALLBACK_TRAIT_ID, std::move(callback));
}

bool ViewDataImpl::DispatchAccessibilityScrollToChild(View child)
{
  IntrusivePtr<TraitObject> object = GetTrait(ACCESSIBILITY_SCROLL_TO_CHILD_CALLBACK_TRAIT_ID);
  if(object)
  {
    auto* callbackObject = static_cast<AccessibilityCallbackObject<bool(View, View)>*>(object.Get());
    return callbackObject->Invoke(Ui::View::DownCast(mViewImpl.Self()), std::move(child));
  }

  return mViewImpl.OnAccessibilityScrollToChild(std::move(child));
}

void ViewDataImpl::SetAccessibilityZoomCallback(Callback<bool(View)> callback)
{
  SetAccessibilityCallback(*this, ACCESSIBILITY_ZOOM_CALLBACK_TRAIT_ID, std::move(callback));
}

bool ViewDataImpl::DispatchAccessibilityZoom()
{
  IntrusivePtr<TraitObject> object = GetTrait(ACCESSIBILITY_ZOOM_CALLBACK_TRAIT_ID);
  if(object)
  {
    auto* callbackObject = static_cast<AccessibilityCallbackObject<bool(View)>*>(object.Get());
    return callbackObject->Invoke(Ui::View::DownCast(mViewImpl.Self()));
  }

  return mViewImpl.OnAccessibilityZoom();
}

void ViewDataImpl::SetAccessibilityRequestDefaultNameCallback(Callback<bool(View, Dali::String&)> callback)
{
  SetAccessibilityCallback(*this, ACCESSIBILITY_REQUEST_DEFAULT_NAME_CALLBACK_TRAIT_ID, std::move(callback));
}

bool ViewDataImpl::DispatchAccessibilityRequestDefaultName(Dali::String& value)
{
  IntrusivePtr<TraitObject> object = GetTrait(ACCESSIBILITY_REQUEST_DEFAULT_NAME_CALLBACK_TRAIT_ID);
  if(object)
  {
    auto* callbackObject = static_cast<AccessibilityCallbackObject<bool(View, Dali::String&)>*>(object.Get());
    return callbackObject->Invoke(Ui::View::DownCast(mViewImpl.Self()), value);
  }

  return mViewImpl.OnAccessibilityRequestDefaultName(value);
}

void ViewDataImpl::SetAccessibilityRequestDefaultDescriptionCallback(Callback<bool(View, Dali::String&)> callback)
{
  SetAccessibilityCallback(*this, ACCESSIBILITY_REQUEST_DEFAULT_DESCRIPTION_CALLBACK_TRAIT_ID, std::move(callback));
}

bool ViewDataImpl::DispatchAccessibilityRequestDefaultDescription(Dali::String& value)
{
  IntrusivePtr<TraitObject> object = GetTrait(ACCESSIBILITY_REQUEST_DEFAULT_DESCRIPTION_CALLBACK_TRAIT_ID);
  if(object)
  {
    auto* callbackObject = static_cast<AccessibilityCallbackObject<bool(View, Dali::String&)>*>(object.Get());
    return callbackObject->Invoke(Ui::View::DownCast(mViewImpl.Self()), value);
  }

  return mViewImpl.OnAccessibilityRequestDefaultDescription(value);
}

void ViewDataImpl::SetAccessibilityRequestDefaultValueCallback(Callback<bool(View, Dali::String&)> callback)
{
  SetAccessibilityCallback(*this, ACCESSIBILITY_REQUEST_DEFAULT_VALUE_CALLBACK_TRAIT_ID, std::move(callback));
}

bool ViewDataImpl::DispatchAccessibilityRequestDefaultValue(Dali::String& value)
{
  IntrusivePtr<TraitObject> object = GetTrait(ACCESSIBILITY_REQUEST_DEFAULT_VALUE_CALLBACK_TRAIT_ID);
  if(object)
  {
    auto* callbackObject = static_cast<AccessibilityCallbackObject<bool(View, Dali::String&)>*>(object.Get());
    return callbackObject->Invoke(Ui::View::DownCast(mViewImpl.Self()), value);
  }

  return mViewImpl.OnAccessibilityRequestDefaultValue(value);
}

ViewAccessible* ViewDataImpl::CreateAccessibleObject()
{
  Ui::View view(mViewImpl.GetOwner());
  if(mAccessibleObjectCreator)
  {
    return mAccessibleObjectCreator(view);
  }
  return new ViewAccessible(view);
}

void ViewDataImpl::SetRequestedX(float x)
{
  if(!Dali::Equals(mRequestedX, x))
  {
    mRequestedX = x;
    // InvalidateMeasure (not InvalidateArrange): a WRAP_CONTENT parent's
    // OnMeasure reads the child's RequestedX/Y into maxRight/maxBottom,
    // so a position change can affect the parent's measured size. Measure
    // invalidation also marks the chain dirty for Arrange.
    InvalidateMeasure();
  }
}

void ViewDataImpl::SetRequestedY(float y)
{
  if(!Dali::Equals(mRequestedY, y))
  {
    mRequestedY = y;
    InvalidateMeasure();
  }
}

float ViewDataImpl::GetRequestedX() const
{
  return mRequestedX;
}

float ViewDataImpl::GetRequestedY() const
{
  return mRequestedY;
}

void ViewDataImpl::SetUiScalePolicy(Ui::Extension::UiScalePolicy policy)
{
  if(mScalePolicy != policy)
  {
    mScalePolicy = policy;
    ResetSubtreeScaleAndLayoutCaches();
    InvalidateMeasure();
  }
}

Ui::Extension::UiScalePolicy ViewDataImpl::GetUiScalePolicy() const
{
  return mScalePolicy;
}

void ViewDataImpl::SetWindowScalePolicy(WindowScalePolicy policy)
{
  // SetUiScalePolicy()'s exact shape, for the same reason. The policy decides the window
  // term of this view AND of every INHERIT descendant -- a descendant on the INHERIT fast
  // path memoizes this view's product, and a descendant that left the fast path read this
  // view's policy on its ascent -- so the whole subtree's cached scale and every layout
  // result derived from it are dropped, and a measure pass is scheduled. Unchanged policy,
  // nothing to drop.
  if(mWindowScalePolicy != policy)
  {
    mWindowScalePolicy = policy;
    ResetSubtreeScaleAndLayoutCaches();
    InvalidateMeasure();
  }
}

WindowScalePolicy ViewDataImpl::GetWindowScalePolicy() const
{
  return mWindowScalePolicy;
}

float ViewDataImpl::GetEffectiveLayoutScale() const
{
  // mEffectiveScaleValid -- not a value sentinel on mEffectiveScale itself -- is
  // what says whether the cached scale is usable. Every scale-context
  // invalidation clears that bit; this is the only place that sets it, which is
  // exactly what makes "bit true" mean "mEffectiveScale is what
  // ComputeEffectiveScale() would return now".
  //
  // ON SCENE ONLY. That claim holds only while every change that can move the value
  // reaches this view as a scale-context invalidation, and a UI-scale, master-switch or
  // window-scale change reaches only the subtrees of the layout roots LayoutScaleManager
  // has registered -- a view that is not on a scene is in none of them. So off scene a
  // miss returns what it computed and writes nothing: a detached or never-added view
  // follows SetUiScale() and SetScalable() at once, at the price of recomputing on every
  // read (O(depth) on the INHERIT fast path, whose parent is off scene too). A scale root
  // that leaves the scene drops what its subtree memoized there
  // (OnViewSceneDisconnection), so no bit set here outlives the scene membership it relied
  // on -- with one exception, an in-flight EXIT ghost. Remove(child, RemovePolicy::ANIMATE_EXIT)
  // takes the child out of its host's mChildren but leaves it actor-parented to the host, so
  // the reset, which walks mChildren, does not reach it, and with a View parent it is no scale
  // root of its own. If the host leaves the scene mid-EXIT, the EXIT is cancelled
  // (LayoutTransitionDispatcher::OnViewDestroyed) but the ghost stays the host's child and
  // keeps what it memoized here until something invalidates it. The scene test is paid on a
  // miss only; the hit path is the bit test it always was.
  if(!mEffectiveScaleValid)
  {
    const float scale = ComputeEffectiveScale();
    if(!mViewImpl.Self().GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE))
    {
      return scale;
    }
    mEffectiveScale      = scale;
    mEffectiveScaleValid = true;
  }
  return mEffectiveScale;
}

float ViewDataImpl::GetEffectiveLayoutScaleOf(const ViewImpl& viewImpl)
{
  return viewImpl.GetViewDataImpl().GetEffectiveLayoutScale();
}

void ViewDataImpl::InvalidateMeasure()
{
  // Invalidation ALWAYS propagates to the layout root and registers there --
  // there is deliberately no "already dirty, so return early" short-circuit.
  //
  // The local dirty flag only records that THIS view has layout work that has
  // not been consumed yet. It is not evidence that the ancestor chain was
  // walked or that a layout root was registered, because:
  //   - Nothing clears a child's dirty except the child's own pass, so a custom
  //     parent that never arranges a dirty child leaves that dirty standing
  //     indefinitely. Short-circuiting on it would swallow every later
  //     invalidation of that child forever.
  //   - The ancestor chain can change under a standing dirty (reparenting), so
  //     the chain that was walked is not necessarily the chain that must be
  //     reached now.
  //   - A re-invalidation raised while a pass is running must still poison that
  //     pass and re-register the follow-up layout (see the in-progress writes
  //     below), which a short-circuit above them would skip.
  //
  // Repeating the walk on an already-dirty subtree is O(depth) work that is
  // idempotent: each level sets its own flags and calls its parent exactly
  // once, and LayoutController::RequestLayout inserts into a pending set, so
  // duplicate registrations coalesce. See plan34 27.5.
  //
  // Drop the cached effective scale: whatever changed may have moved this view's
  // effective scale (a reparent re-roots the INHERIT chain), so the next
  // GetEffectiveLayoutScale() must recompute rather than serve the cached value.
  DropCachedEffectiveScale();

  // Both caches go with it: a cached measured size or arranged bounds produced
  // under the previous context is not a result this call may leave standing.
  InvalidateLayoutCaches();

  // ...and, unlike a pure freshness drop, this call also records that there is
  // now unconsumed layout work here. That is exactly the part
  // InvalidateLayoutCaches() must not do on its own.
  mMeasureDirty = true;
  mArrangeDirty = true;

  // Everything ABOVE this point is the local half and always runs. Everything BELOW
  // is the walk to the layout root, which is idempotent and can therefore be skipped
  // while the registration it would make is already pending -- see
  // LayoutInvalidation and the measure propagation record. This is what keeps a batch of
  // invalidations before one layout pass at O(1) each instead of O(depth) each, with
  // two handle DownCasts per level and a Window lookup at the root.
  //
  // Disabled outright while any layout pass is on the stack (gActiveLayoutPassDepth),
  // because mid-pass the walk also poisons in-progress ancestors, which is not
  // something the root's registration stands in for.
  //
  // Every step of the walk below recurses into this internal primitive
  // (ViewDataImpl::Get(...).Invalidate*()) rather than into the public
  // ViewImpl::Invalidate*() entry point, so the walk never re-enters the public
  // API on the framework's own behalf.
  const uint32_t generation = LayoutInvalidation::CurrentGeneration();
  if(gActiveLayoutPassDepth == 0u && mMeasureKeyOrPropagation.propagationGeneration == generation)
  {
    return;
  }
  mMeasureKeyOrPropagation.propagationGeneration = generation;

  // Layout boundary: a standalone view is excluded from its parent's
  // OnMeasure/OnArrange accumulation, so its measure result cannot change
  // the parent's measured size. Stop propagation here and register this view
  // as its own layout root.
  //
  // When the parent has a LayoutTransition attached, also invalidate the
  // parent so its CaptureBeforeLayout / StartTransitionsAfterLayout pass
  // runs in the same layout batch. Combined with the controller's
  // depth-sorted iteration, this lets the parent capture pre-change
  // bounds before the standalone child's own arrange updates them, so
  // a standalone child's RequestedWidth / RequestedHeight change
  // surfaces as the parent's CHANGE slot. Both invalidation entries carry this
  // hook -- this branch for every path that re-derives the parent, and
  // InvalidateMeasureFromParentAdd's mirror of it for the add -- which is why
  // OnChildAdded itself never repeats it.
  if(IntegrationView::IsLayoutModeStandalone(mViewImpl))
  {
    Ui::View parentView = GetParentView();
    if(parentView && GetImpl(parentView).GetLayoutTransition())
    {
      ViewDataImpl::Get(GetImpl(parentView)).InvalidateMeasure();
    }
    RegisterWithLayoutController();
    return;
  }

  // ONE parent lookup, not two. Ui::Layout derives from Ui::View and LayoutImpl from
  // ViewImpl, so Ui::View::DownCast also matches a Layout parent and
  // ViewDataImpl::Get(GetImpl(parentView)) reaches the very same ViewDataImpl that the
  // Layout branch used to reach. The removed Layout branch cost an extra
  // Actor::GetParent() plus a Layout::DownCast that FAILS for a plain-View parent --
  // the overwhelmingly common case, and the expensive direction for a dynamic_cast.
  Ui::View parentView = GetParentView();
  if(parentView)
  {
    ViewDataImpl::Get(GetImpl(parentView)).InvalidateMeasure();
    return;
  }

  RegisterWithLayoutController();
}

void ViewDataImpl::InvalidateMeasureFromParentAdd(ViewDataImpl& parentData)
{
  // A literal mirror of InvalidateMeasure() above, with one substitution: the parent is
  // handed in rather than looked up. (The generic entry's parentless fallthrough to
  // RegisterWithLayoutController() drops out with it -- a caller-supplied parent can
  // never be absent, so that tail is unreachable here.) OnChildAdded is the single caller that already holds
  // it, and dali-core parents the child BEFORE OnChildAdd runs (Actor::SetParent precedes
  // the notification), so the GetParentView() the generic entry would do there provably
  // resolves to the very view that is calling -- an Actor::GetParent plus two handle
  // DownCasts per add, spent re-deriving something the caller has in hand.
  //
  // Everything else is repeated verbatim rather than delegated. The local half must run
  // ahead of the generation short-circuit, and the standalone branch carries the
  // standalone+transition hook for the add -- a standalone child whose parent has a
  // LayoutTransition invalidates that parent's measure so the dispatcher's
  // CaptureBeforeLayout / StartTransitionsAfterLayout runs in the same layout batch --
  // which is why OnChildAdded itself never repeats it.
  //
  // The local drops are repeated on purpose too, even though OnChildAdded has just run
  // ResetSubtreeScaleAndLayoutCaches() over this subtree. The reset deliberately raises
  // no dirty bits, so the local half is not covered by it in any case; and keeping the
  // body a verbatim mirror keeps this entry correct on its own terms instead of leaning
  // on OnChildAdded's exact statement order (the dispatcher's re-entrant window sits
  // BEFORE the reset today, and nothing here should depend on that).
  //
  // UtcDaliViewAddConfiguredOffSceneChildReMeasuresParentP,
  // UtcDaliViewReparentChildInSameBatchReMeasuresNewParentChainP and
  // UtcDaliLayoutTransitionAddStandaloneChildToTransitionParentDispatchesEnterP pin it.
  DropCachedEffectiveScale();

  InvalidateLayoutCaches();

  mMeasureDirty = true;
  mArrangeDirty = true;

  const uint32_t generation = LayoutInvalidation::CurrentGeneration();
  if(gActiveLayoutPassDepth == 0u && mMeasureKeyOrPropagation.propagationGeneration == generation)
  {
    return;
  }
  mMeasureKeyOrPropagation.propagationGeneration = generation;

  if(IntegrationView::IsLayoutModeStandalone(mViewImpl))
  {
    if(parentData.GetLayoutTransition())
    {
      parentData.InvalidateMeasure();
    }
    RegisterWithLayoutController();
    return;
  }

  parentData.InvalidateMeasure();
}

void ViewDataImpl::InvalidateArrange()
{
  // Mirrors InvalidateMeasure: invalidation ALWAYS propagates to the layout
  // root and registers there, with no "already dirty, so return early"
  // short-circuit. mArrangeDirty is cleared only by this view's own arrange
  // pass, so a custom parent that never arranges a dirty child would otherwise
  // pin that dirty forever and swallow every subsequent invalidation.
  //
  // The repeated walk is O(depth) and idempotent -- each level sets its flags
  // and calls its parent once -- and LayoutController::RequestLayout coalesces
  // duplicate registrations in its pending set. See plan34 27.5.
  mArrangeDirty = true;
  DropArrangeCacheEntry();

  if(mArrangeInProgress)
  {
    mArrangePassPoisoned = true;
  }

  // Propagation coalescing, exactly as in InvalidateMeasure and with the same two
  // conditions -- see the comment there, and the KEY/record union docs for why the
  // measure and arrange records must stay separate.
  const uint32_t generation = LayoutInvalidation::CurrentGeneration();
  if(gActiveLayoutPassDepth == 0u && mArrangeKeyOrPropagation.propagationGeneration == generation)
  {
    return;
  }
  mArrangeKeyOrPropagation.propagationGeneration = generation;

  // Layout boundary: standalone child's arrange result does not feed back
  // into the parent's arrangement — stop here and self-register.
  if(IntegrationView::IsLayoutModeStandalone(mViewImpl))
  {
    RegisterWithLayoutController();
    return;
  }

  // One parent lookup; see the identical collapse in InvalidateMeasure above.
  Ui::View parentView = GetParentView();
  if(parentView)
  {
    ViewDataImpl::Get(GetImpl(parentView)).InvalidateArrange();
    return;
  }

  // Reached top of View tree → register with LayoutController
  RegisterWithLayoutController();
}

bool ViewDataImpl::IsLayoutPassOnStack()
{
  return gActiveLayoutPassDepth != 0u;
}

void ViewDataImpl::InvalidateMeasureFromPublicApi()
{
  InvalidateMeasureFromPublicApi("View::InvalidateMeasure");
}

void ViewDataImpl::InvalidateMeasureFromPublicApi(const char* apiName)
{
  if(gActiveLayoutPassDepth != 0u || LayoutInvalidation::IsLayoutFinishedEmitInProgress())
  {
    LogInPassInvalidation(apiName);
  }

  // Always execute the complete invalidation transaction. During layout
  // processing the controller retains the propagated root as pending but
  // suppresses only the idle wake, matching dali-core's relayout policy.
  InvalidateMeasure();
}

void ViewDataImpl::InvalidateArrangeFromPublicApi()
{
  InvalidateArrangeFromPublicApi("View::InvalidateArrange");
}

void ViewDataImpl::InvalidateArrangeFromPublicApi(const char* apiName)
{
  if(gActiveLayoutPassDepth != 0u || LayoutInvalidation::IsLayoutFinishedEmitInProgress())
  {
    LogInPassInvalidation(apiName);
  }

  // See InvalidateMeasureFromPublicApi(): dirtying, cache invalidation,
  // pass-poisoning, ancestor propagation, and root registration all remain
  // intact; only the controller's self-wake is suppressed.
  InvalidateArrange();
}

void ViewDataImpl::RearmLayoutDirtyForAbortedPass()
{
  mMeasureDirty = true;
  mArrangeDirty = true;
}

void ViewDataImpl::LogInPassInvalidation(const char* apiName)
{
  // Per-view latch, deliberately never cleared. A call from inside layout processing is
  // a code defect at a fixed call site, not a runtime condition, so one diagnostic per
  // View says everything the developer needs; repeating it every frame would bury the
  // rest of the log. There is no global cap on top of the latch: a global cap would
  // leave a later offending View undiagnosed, which is the worse failure.
  if(mInPassInvalidationWarned)
  {
    return;
  }
  mInPassInvalidationWarned = true;

  // Identify the view as helpfully as the handle allows. The latch means this runs at
  // most once per View, so neither property read is on any hot path. Self() can still
  // hand back an EMPTY handle (a derived constructor invalidating before the
  // CustomActor exists), and reading a property off an empty handle aborts, so the
  // handle test comes first and "View" is the last-resort label.
  Dali::CustomActor self = mViewImpl.Self();
  Dali::String      viewName;
  if(self)
  {
    viewName = self.GetProperty<Dali::String>(Dali::Actor::Property::NAME);
    if(viewName.Empty())
    {
      viewName = self.GetTypeName();
    }
  }
  const char* name = viewName.Empty() ? "View" : viewName.CStr();

  // Which half of the layout processing window was open. A pass on the stack shadows
  // the emit half: an emit that re-entered a pass is reported as the pass it is in.
  const char* context = gActiveLayoutPassDepth != 0u
                          ? "while a Measure/Arrange pass is running"
                          : "from a LayoutFinished signal handler";

  DALI_LOG_ERROR(
    "%s() called on '%s' %s. The requested layout work was retained rather than "
    "discarded, but layout processing does not request another idle ProcessEvents cycle "
    "for work it produces itself. The work remains pending until a later independently "
    "triggered ProcessEvents cycle services it; LayoutFinished for the pass already "
    "running is not withheld, and the retained work is reported by the pass that "
    "services it. Avoid unconditional invalidation from layout callbacks.\n",
    apiName,
    name,
    context);
}

MeasuredSize ViewDataImpl::GetMeasuredSize() const
{
  return mMeasuredSize;
}

UiColor ViewDataImpl::GetBackgroundColor() const
{
  UiColor outColor;
  if(UiColorManager::Get().GetBindingColor(mViewImpl.Self(), BACKGROUND_COLOR_BINDING_ID, outColor))
  {
    return outColor;
  }

  Property::Map    backgroundMap = mViewImpl.Self().GetProperty<Property::Map>(Ui::Integration::View::Property::BACKGROUND);
  Property::Value* typeValue     = backgroundMap.Find(Ui::Integration::Visual::Property::TYPE);
  int              type          = static_cast<int>(Ui::Integration::InternalVisualType::COLOR);
  if(typeValue && typeValue->Get(type) && type != static_cast<int>(Ui::Integration::InternalVisualType::COLOR))
  {
    return UiColor();
  }

  Property::Value* colorValue = backgroundMap.Find(Ui::Integration::Visual::Property::MIX_COLOR);
  Vector4          color;
  return colorValue && colorValue->Get(color) ? UiColor(color) : UiColor();
}

void ViewDataImpl::SetBackgroundColor(const UiColor& color)
{
  ClearGradientColorBinding(BACKGROUND_GRADIENT_BINDING_ID);
  if(!UpdateColorBindingInternal(BACKGROUND_COLOR_BINDING_ID, color))
  {
    SetColorBindingInternal(BACKGROUND_COLOR_BINDING_ID, color, ColorCallback::New(this, &ViewDataImpl::SetBackgroundColorInternal));
  }
  SetBackgroundColorInternal(color.GetRgba());
}

Dali::String ViewDataImpl::GetBackgroundImage() const
{
  const Ui::Internal::Visual::Base* visualImplPtr = GetVisualImplPtr(Ui::Integration::View::Property::BACKGROUND);
  if(!visualImplPtr || !IsImageVisualType(visualImplPtr->GetType()))
  {
    return Dali::String();
  }

  Property::Map map;
  visualImplPtr->CreatePropertyMap(map);
  return map[Ui::Integration::ImageVisual::Property::URL].Get<Dali::String>();
}

void ViewDataImpl::SetBackgroundImage(const Dali::String& url)
{
  if(url.Empty())
  {
    ClearBackground();
    return;
  }

  ClearBackgroundBinding();
  SetBackground(Internal::CreateImageVisualPropertyMap(url));
}

Gradient::Base ViewDataImpl::GetBackgroundGradient() const
{
  const Ui::Internal::Visual::Base* visualImplPtr = GetVisualImplPtr(Ui::Integration::View::Property::BACKGROUND);
  if(!visualImplPtr || visualImplPtr->GetType() != Ui::Integration::InternalVisualType::GRADIENT)
  {
    return Gradient::Base();
  }

  Property::Map map;
  visualImplPtr->CreatePropertyMap(map);
  Gradient::Base gradient = Internal::CreateGradientFromVisualPropertyMap(map);

  // The visual only holds resolved colors, so the token colors come from the binding.
  if(const Gradient::Base* authoredGradient = Internal::ViewGradientColorBinding::Find(mViewImpl, BACKGROUND_GRADIENT_BINDING_ID))
  {
    gradient.SetStopNodes(authoredGradient->GetStopNodes());
  }
  return gradient;
}

void ViewDataImpl::SetBackgroundGradient(const Gradient::Base& gradient)
{
  if(gradient.GetType() == Gradient::Type::NONE || gradient.GetStopNodes().Count() < 2u)
  {
    ClearBackground();
    return;
  }

  UiColorManager::Get().ClearBinding(mViewImpl.Self(), BACKGROUND_COLOR_BINDING_ID);
  if(!UpdateColorBindingInternal(BACKGROUND_GRADIENT_BINDING_ID, gradient))
  {
    SetColorBindingInternal(BACKGROUND_GRADIENT_BINDING_ID, gradient,
                            Callback<void(const Gradient::Base&)>::New(this, &ViewDataImpl::SetBackgroundGradientInternal));
  }
  SetBackgroundGradientInternal(gradient);
}

Gradient::Base ViewDataImpl::GetBorderlineGradient() const
{
  const Ui::Internal::Visual::Base* visualImplPtr = GetVisualImplPtr(Ui::Integration::View::Property::BORDERLINE);
  if(!mBorderlineUsesGradient || !visualImplPtr || visualImplPtr->GetType() != Ui::Integration::InternalVisualType::GRADIENT)
  {
    return Gradient::Base();
  }

  Property::Map map;
  visualImplPtr->CreatePropertyMap(map);
  Gradient::Base gradient = Internal::CreateGradientFromVisualPropertyMap(map);

  // The visual holds resolved colors; the binding retains authored token colors.
  if(const Gradient::Base* authoredGradient = Internal::ViewGradientColorBinding::Find(mViewImpl, BORDERLINE_GRADIENT_BINDING_ID))
  {
    gradient.SetStopNodes(authoredGradient->GetStopNodes());
  }
  return gradient;
}

void ViewDataImpl::SetBorderlineGradient(const Gradient::Base& gradient)
{
  if(gradient.GetType() == Gradient::Type::NONE || gradient.GetStopNodes().Count() < 2u)
  {
    ClearGradientColorBinding(BORDERLINE_GRADIENT_BINDING_ID);
    SetBorderlineGradientInternal(Gradient::Base());
    return;
  }

  if(!UpdateColorBindingInternal(BORDERLINE_GRADIENT_BINDING_ID, gradient))
  {
    SetColorBindingInternal(BORDERLINE_GRADIENT_BINDING_ID, gradient,
                            Callback<void(const Gradient::Base&)>::New(this, &ViewDataImpl::SetBorderlineGradientInternal));
  }
  SetBorderlineGradientInternal(gradient);
}

UiColor ViewDataImpl::GetColorMultiplier() const
{
  UiColor outColor;
  if(UiColorManager::Get().GetBindingColor(mViewImpl.Self(), COLOR_MULTIPLIER_BINDING_ID, outColor))
  {
    return outColor;
  }
  return UiColor(mViewImpl.Self().GetProperty<Vector4>(Actor::Property::COLOR_MULTIPLIER));
}

void ViewDataImpl::SetColorMultiplier(const UiColor& multiplier)
{
  if(!UpdateColorBindingInternal(COLOR_MULTIPLIER_BINDING_ID, multiplier))
  {
    SetColorBindingInternal(COLOR_MULTIPLIER_BINDING_ID, multiplier, ColorCallback::New(this, &ViewDataImpl::SetColorMultiplierInternal));
  }
  SetColorMultiplierInternal(multiplier.GetRgba());
}

UiColor ViewDataImpl::GetCurrentColorMultiplier() const
{
  return UiColor(mViewImpl.Self().GetCurrentProperty<Vector4>(Actor::Property::COLOR_MULTIPLIER));
}

Vector4 ViewDataImpl::GetCornerRadius() const
{
  return mViewImpl.Self().GetProperty<Vector4>(Ui::View::Property::CORNER_RADIUS);
}

void ViewDataImpl::SetCornerRadius(const Vector4& radius)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::CORNER_RADIUS, radius);
}

CornerRadiusPolicy ViewDataImpl::GetCornerRadiusPolicy() const
{
  return static_cast<CornerRadiusPolicy>(mViewImpl.Self().GetProperty<int>(Ui::View::Property::CORNER_RADIUS_POLICY));
}

void ViewDataImpl::SetCornerRadiusPolicy(CornerRadiusPolicy policy)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::CORNER_RADIUS_POLICY, static_cast<int>(policy));
}

Vector4 ViewDataImpl::GetCornerSquareness() const
{
  return mViewImpl.Self().GetProperty<Vector4>(Ui::View::Property::CORNER_SQUARENESS);
}

void ViewDataImpl::SetCornerSquareness(const Vector4& squareness)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::CORNER_SQUARENESS, squareness);
}

float ViewDataImpl::GetBorderlineWidth() const
{
  return mViewImpl.Self().GetProperty<float>(Ui::View::Property::BORDERLINE_WIDTH);
}

void ViewDataImpl::SetBorderlineWidth(float width)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::BORDERLINE_WIDTH, width);
}

UiColor ViewDataImpl::GetBorderlineColor() const
{
  UiColor outColor;
  if(UiColorManager::Get().GetBindingColor(mViewImpl.Self(), "BorderlineColor", outColor))
  {
    return outColor;
  }
  return mViewImpl.Self().GetProperty<Vector4>(Ui::View::Property::BORDERLINE_COLOR);
}

void ViewDataImpl::SetBorderlineColor(const UiColor& color)
{
  ClearGradientColorBinding(BORDERLINE_GRADIENT_BINDING_ID);
  mBorderlineUsesGradient = false;
  mBorderlineGradient     = Gradient::Base();
  if(!UpdateColorBindingInternal("BorderlineColor", color))
  {
    SetColorBindingInternal("BorderlineColor", color, ColorCallback::New(this, &ViewDataImpl::SetBorderlineColorInternal));
  }
  SetBorderlineColorInternal(color.GetRgba());
}

float ViewDataImpl::GetBorderlineOffset() const
{
  return mViewImpl.Self().GetProperty<float>(Ui::View::Property::BORDERLINE_OFFSET);
}

void ViewDataImpl::SetBorderlineOffset(float offset)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::BORDERLINE_OFFSET, offset);
}

void ViewDataImpl::ClearBackground()
{
  UnregisterVisual(Ui::Integration::View::Property::BACKGROUND);
  ClearBackgroundBinding();

  // Trigger a size negotiation request that may be needed when unregistering a visual.
  if(Integration::SizeNegotiatedViewImpl* sizeNegotiatedViewImpl = dynamic_cast<Integration::SizeNegotiatedViewImpl*>(&mViewImpl))
  {
    sizeNegotiatedViewImpl->RelayoutRequest();
  }
}

void ViewDataImpl::SetShadow(const Shadow& shadow)
{
  if(shadow == Shadow::None())
  {
    ClearShadow();
    return;
  }

  SetShadow(Dali::Ui::Extension::Shadow::CreatePropertyMap(shadow));
}

void ViewDataImpl::SetShadow(const ShadowStack& shadowStack)
{
  ClearShadow();
  const uint32_t shadowCount = shadowStack.GetShadowCount();
  for(uint32_t index = 0u; index < shadowCount; ++index)
  {
    AppendShadow(shadowStack.GetShadowAt(index));
  }
}

void ViewDataImpl::ApplyRequestedWidth(float width)
{
  if(!IsValidRequestedSize(width))
  {
    return;
  }
  // Snap a near-sentinel input to the exact sentinel so downstream
  // exact comparisons (== WRAP_CONTENT / == MATCH_PARENT) are correct.
  if(FloatEqual(width, WRAP_CONTENT))
  {
    width = WRAP_CONTENT;
  }
  else if(FloatEqual(width, MATCH_PARENT))
  {
    width = MATCH_PARENT;
  }
  if(!FloatEqual(mRequestedWidth, width))
  {
    mRequestedWidth = width;
    InvalidateMeasure();
    // !GetParentView() alone: Layout derives from View, so a null View parent
    // already implies a null Layout parent. The dropped GetParentLayout() call
    // was a second Actor::GetParent() plus a DownCast that can never succeed
    // when this one failed.
    if(width >= 0 && !GetParentView() &&
       !IntegrationView::HasLayoutCapability(mViewImpl) && mViewImpl.GetChildViewCount() == 0)
    {
      // What a layout pass gives this view as a root (DeriveStandaloneRootBounds): the requested
      // width clamped by its own minimum/maximum, times its effective scale. The scale is computed,
      // not memoized: InvalidateMeasure() above dropped the cached one, and a setter leaves it to the
      // next on-scene measure, arrange or GetEffectiveLayoutScale() to establish again. Off scene the view has
      // no window yet, so the window term of that scale is 1.0; its first pass in a window applies
      // the window term.
      mViewImpl.Self().SetSizeWidth(std::min(std::max(width, GetMinimumWidth()), GetMaximumWidth()) * ComputeEffectiveScale());
    }
  }
}

void ViewDataImpl::ApplyRequestedHeight(float height)
{
  if(!IsValidRequestedSize(height))
  {
    return;
  }
  // Snap a near-sentinel input to the exact sentinel so downstream
  // exact comparisons (== WRAP_CONTENT / == MATCH_PARENT) are correct.
  if(FloatEqual(height, WRAP_CONTENT))
  {
    height = WRAP_CONTENT;
  }
  else if(FloatEqual(height, MATCH_PARENT))
  {
    height = MATCH_PARENT;
  }
  if(!FloatEqual(mRequestedHeight, height))
  {
    mRequestedHeight = height;
    InvalidateMeasure();
    // Same collapse as ApplyRequestedWidth above.
    if(height >= 0 && !GetParentView() &&
       !IntegrationView::HasLayoutCapability(mViewImpl) && mViewImpl.GetChildViewCount() == 0)
    {
      // Same derivation as ApplyRequestedWidth above.
      mViewImpl.Self().SetSizeHeight(std::min(std::max(height, GetMinimumHeight()), GetMaximumHeight()) * ComputeEffectiveScale());
    }
  }
}

void ViewDataImpl::NotifyPropertySet(Dali::Handle& self, Property::Index index, const Property::Value& value)
{
  // Reproduce, in order, the two OBSERVABLE tails dali-core runs after a registered
  // property's set function: the OnPropertySet virtual and then the guarded
  // PropertySetSignal emit (Object::SetProperty, dali-core object-impl.cpp). Everything
  // BETWEEN a C++ setter and its property case -- the Actor handle copy, the second
  // Handle construction, the TypeInfo lookup, the registered callback's own handle
  // DownCast and the switch -- is routing with no observable effect, and is exactly
  // what calling the case body directly skips.
  //
  // The event-thread assert on that path is NOT in that list: on a worker thread the
  // old route aborted deterministically with a message, which is observable behaviour.
  // The setters replay it explicitly (see SetRequestedWidth), so the diagnostic
  // contract is unchanged and this route does not assert twice.
  //
  // The OnPropertySet call is NOT optional: it is a protected virtual that a deriving
  // ViewImpl may override (InputEditorImpl and InputFieldImpl already do), so dropping
  // it would be a silent contract change. Neither is the emit:
  // UtcDaliViewSetRequestedWidthFiresPropertySetSignalP pins it, and the accessibility
  // bridge connects to the same signal.
  //
  // KNOWN LIMITATION, accepted by design: this replays THIS registration's tails.
  // dali-core's TypeInfo::SetProperty prefers a same-index setter registered on a MORE
  // DERIVED TypeInfo, and its duplicate-index check only covers one TypeInfo at a time,
  // so a deriving type could mechanically shadow-register REQUESTED_WIDTH /
  // REQUESTED_HEIGHT. Such a type would see the property route reach its shadow setter
  // while this C++ setter still reaches ApplyRequested*. Shadow-registering a View
  // property is an UNSUPPORTED pattern and predates this route: the C++ getters read
  // the member directly, and SetRequestedX / SetRequestedY write it directly, so the
  // whole C++ accessor layer has always assumed no shadowing.
  mViewImpl.OnPropertySet(index, value);

  auto& signal = self.PropertySetSignal();
  if(!signal.Empty())
  {
    signal.Emit(self, index, value);
  }
}

void ViewDataImpl::SetRequestedWidth(float width)
{
  // Pin FIRST, exactly as dali-core does (Dali::Handle handle(this) is the second line
  // of Object::SetProperty). The tail below re-enters application code --
  // NotifyPropertySet calls the OnPropertySet virtual and then emits -- and a caller
  // that reached this impl without a handle of its own would otherwise leave nothing
  // holding the object across that re-entry.
  // The handle is created once and carried through, so it is a MOVE of the Self() call
  // NotifyPropertySet already made, not an addition. The assert IS an addition: it
  // deliberately replays the diagnostic the old property route gave for free (see
  // NotifyPropertySet), and sits after the pin because Self() runs no application code.
  Dali::Handle self = mViewImpl.Self();

  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread() && "Must be called from the event thread!");

  ApplyRequestedWidth(width);
  NotifyPropertySet(self, Ui::View::Property::REQUESTED_WIDTH, width);
}

float ViewDataImpl::GetRequestedWidth() const
{
  return mRequestedWidth;
}

void ViewDataImpl::SetRequestedHeight(float height)
{
  // Same pin-then-assert prologue as SetRequestedWidth above.
  Dali::Handle self = mViewImpl.Self();

  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread() && "Must be called from the event thread!");

  ApplyRequestedHeight(height);
  NotifyPropertySet(self, Ui::View::Property::REQUESTED_HEIGHT, height);
}

float ViewDataImpl::GetRequestedHeight() const
{
  return mRequestedHeight;
}

void ViewDataImpl::SetMinimumWidth(float width)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::MINIMUM_WIDTH, width);
}

float ViewDataImpl::GetMinimumWidth() const
{
  return mSizeConstraints ? mSizeConstraints->minWidth : 0.0f;
}

void ViewDataImpl::SetMinimumHeight(float height)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::MINIMUM_HEIGHT, height);
}

float ViewDataImpl::GetMinimumHeight() const
{
  return mSizeConstraints ? mSizeConstraints->minHeight : 0.0f;
}

void ViewDataImpl::SetMaximumWidth(float width)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::MAXIMUM_WIDTH, width);
}

float ViewDataImpl::GetMaximumWidth() const
{
  return mSizeConstraints ? mSizeConstraints->maxWidth : std::numeric_limits<float>::max();
}

void ViewDataImpl::SetMaximumHeight(float height)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::MAXIMUM_HEIGHT, height);
}

float ViewDataImpl::GetMaximumHeight() const
{
  return mSizeConstraints ? mSizeConstraints->maxHeight : std::numeric_limits<float>::max();
}

void ViewDataImpl::SetMargin(const Insets& margin)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::MARGIN, ToVector4(margin));
}

Insets ViewDataImpl::GetMargin() const
{
  return mMargin;
}

void ViewDataImpl::SetPadding(const Insets& padding)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::PADDING, ToVector4(padding));
}

Insets ViewDataImpl::GetPadding() const
{
  return mPadding;
}

void ViewDataImpl::SetLayoutMode(Ui::LayoutMode mode)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::LAYOUT_MODE, static_cast<int>(mode));
}

Ui::LayoutMode ViewDataImpl::GetLayoutMode() const
{
  return mLayoutMode;
}

void ViewDataImpl::SetLayoutTransition(LayoutTransition transition)
{
  // Detach: drop any pending ENTER / REORDER / REMOVE markers. Records
  // are only produced while a transition is attached (see OnChildAdd /
  // SyncChildrenWithActorOrder / Remove); a previously attached
  // transition could have left entries that we want to discard now so
  // a later re-attach does not surface them as a stale cause on the
  // next pass. In particular hasPendingChildRemoval is
  // consumed only when StartTransitionsForView runs (which requires an
  // attached transition), so without this clear the marker would
  // survive a detach -> layout pass -> reattach cycle and tag the next
  // unrelated CHANGE as SIBLING_REMOVED.
  if(!transition)
  {
    if(mLayoutTransitionData)
    {
      mLayoutTransitionData->transition.Reset();
      mLayoutTransitionData->pendingEnterChildren.clear();
      mLayoutTransitionData->pendingReorderedChildren.clear();
      mLayoutTransitionData->hasPendingChildRemoval = false;
      // The block is shared with the self role; free it only when both roles are
      // empty. Every marker above belongs to the children role and has just been
      // dropped, so an empty children handle leaves nothing else to keep.
      if(!mLayoutTransitionData->selfTransition)
      {
        mLayoutTransitionData.reset();
      }
    }
    // Symmetric with the direct markers above: drop any inherited-ENTER
    // candidates this view owns in the dispatcher, so a detach -> reattach
    // cycle does not surface a stale ENTER for a grand-child added under the
    // old transition. The records live in the per-window dispatcher; an
    // off-window view's records were already dropped by its scene-disconnect
    // cleanup (OnViewDestroyed).
    Window window = Window::Get(mViewImpl.Self());
    if(window)
    {
      LayoutController::Get(window).ClearPendingInheritedEnters(&mViewImpl);
    }
    return;
  }

  LayoutTransitionData& transitionData = EnsureLayoutTransitionData();
  transitionData.transition            = transition;

  // Attach: seed any pre-existing children as pending ENTER candidates,
  // but only when this view has not yet completed its initial layout
  // pass. OnChildAdd only inserts into pendingEnterChildren when a
  // transition is already attached, so the order
  //   parent.Add(child); parent.SetLayoutTransition(transition);
  // would otherwise leave the child out of the pending set entirely.
  // Without this seed, the dispatcher's first pass would neither
  // dispatch ENTER nor settle a declarative ENTER spec onto the child,
  // leaving e.g. a child pre-set to opacity = 0 permanently invisible.
  //
  // Restricted to !mInitialLayoutDone so re-attaching a transition on a
  // view that has already been on screen does not retroactively classify
  // its already-visible children as initial-mount candidates.
  if(!mInitialLayoutDone)
  {
    for(auto& childView : mChildren)
    {
      transitionData.pendingEnterChildren.insert(&GetImpl(childView));
    }
  }
}

LayoutTransition ViewDataImpl::GetLayoutTransition() const
{
  return mLayoutTransitionData ? mLayoutTransitionData->transition : LayoutTransition();
}

void ViewDataImpl::SetSelfLayoutTransition(LayoutTransition transition)
{
  if(!transition)
  {
    // Detach: return to the parent / ancestor rules. In-flight transitions are NOT
    // cancelled (handle replacement is not cancellation), but the self-role records
    // this view owns in the dispatcher must go: the add-time ENTER candidate,
    // mirroring the children role dropping its own pending markers on detach, and
    // the snapshot of the pass in flight. Otherwise a detach -> reattach cycle would
    // surface a stale self ENTER, or replay a CHANGE from bounds captured before the
    // detach. An off-window view's records were already dropped by its
    // scene-disconnect cleanup (OnViewDestroyed), which is why the window guard
    // below costs nothing.
    if(mLayoutTransitionData)
    {
      mLayoutTransitionData->selfTransition.Reset();
      if(!mLayoutTransitionData->transition)
      {
        mLayoutTransitionData.reset();
      }
    }
    Window window = Window::Get(mViewImpl.Self());
    if(window)
    {
      LayoutController::Get(window).ClearDetachedSelfState(&mViewImpl);
    }
    return;
  }

  EnsureLayoutTransitionData().selfTransition = transition;

  // Seed the ENTER candidate for the natural call order
  //   parent.Add(child); child.SetSelfLayoutTransition(t);
  // where OnChildAdded ran before this view carried a self transition and so
  // recorded nothing. Restricted to !mInitialLayoutDone for the same reason the
  // children-role seed is: a view that has already been arranged is part of its
  // parent's visual state and must not fire ENTER now.
  Actor  self   = mViewImpl.Self();
  Window window = self ? Window::Get(self) : Window();
  if(window && !mInitialLayoutDone)
  {
    Ui::View parentView = Ui::View::DownCast(self.GetParent());
    Ui::View selfView   = Ui::View::DownCast(self);
    if(parentView && selfView)
    {
      LayoutController::Get(window).NotifyChildAdded(&GetImpl(parentView), selfView);
    }
  }
}

LayoutTransition ViewDataImpl::GetSelfLayoutTransition() const
{
  return mLayoutTransitionData ? mLayoutTransitionData->selfTransition : LayoutTransition();
}

bool ViewDataImpl::HasSelfLayoutTransition() const
{
  return mLayoutTransitionData && mLayoutTransitionData->selfTransition;
}

void ViewDataImpl::SetLayoutTransitionMode(LayoutTransitionMode mode)
{
  if(mLayoutTransitionMode == mode)
  {
    return; // Idempotent: a redundant set must not scrub live per-pass state below.
  }
  mLayoutTransitionMode = mode;

  if(mode == LayoutTransitionMode::AUTO)
  {
    // Returning to AUTO seeds nothing. The next per-(view, slot) event picks this
    // view up again; an add that happened while the view was gated recorded no
    // candidate and must not fire ENTER retroactively.
    return;
  }

  // Gating applies from the next event (a mode change is not a cancellation), but
  // the self-role records already standing in the dispatcher must go, exactly as
  // SetSelfLayoutTransition's detach drops them: the add-time pending ENTER, which
  // would surface on a later flip back to AUTO, and this pass's self snapshot,
  // which would then replay ancient bounds as one CHANGE. The attached handles
  // themselves are deliberately left alone -- policy gates the value, it does not
  // destroy it. An off-window view's records were already dropped by its
  // scene-disconnect cleanup (OnViewDestroyed), which is why the window guard
  // below costs nothing.
  Actor  self   = mViewImpl.Self();
  Window window = self ? Window::Get(self) : Window();
  if(window)
  {
    LayoutController::Get(window).ClearDetachedSelfState(&mViewImpl);
  }
}

LayoutTransitionMode ViewDataImpl::GetLayoutTransitionMode() const
{
  return mLayoutTransitionMode;
}

LayoutRect ViewDataImpl::GetArrangedBounds() const
{
  return mArrangedBounds;
}

bool ViewDataImpl::HasArrangeResult() const
{
  return mArrangeResultAvailable;
}

bool ViewDataImpl::IsInitialLayoutDone() const
{
  return mInitialLayoutDone;
}

bool ViewDataImpl::IsInitialEnterSettled() const
{
  return mInitialEnterSettled;
}

void ViewDataImpl::MarkInitialEnterSettled()
{
  mInitialEnterSettled = true;
}

uint32_t ViewDataImpl::GetChildViewCount() const
{
  return static_cast<uint32_t>(mChildren.Count());
}

Ui::View ViewDataImpl::GetChildViewAt(uint32_t index) const
{
  if(index < mChildren.Count())
  {
    return mChildren[index];
  }
  return Ui::View();
}

Dali::Vector<Ui::View>& ViewDataImpl::GetChildren()
{
  return mChildren;
}

const Dali::Vector<Ui::View>& ViewDataImpl::GetChildren() const
{
  return mChildren;
}

int32_t ViewDataImpl::IndexOfChildView(Ui::View view) const
{
  if(!view)
  {
    return -1;
  }
  for(size_t i = 0; i < mChildren.Count(); ++i)
  {
    if(mChildren[i] == view)
    {
      return static_cast<int32_t>(i);
    }
  }
  return -1;
}

void ViewDataImpl::RemoveAll(Ui::RemovePolicy policy)
{
  // Operate on the actor children (consistent with the inherited
  // GetChildCount / GetChildAt). Snapshot up front: with ANIMATE_EXIT the
  // EXIT-ing View children stay attached as ghosts, so iterating the live
  // actor list would revisit them and never terminate. Each removal is routed
  // through the per-child Remove, which already handles the child's own self
  // transition, this view's own EXIT slot, an inherited SUBTREE-scope EXIT owner,
  // and the in-flight-ghost guard; OnChildRemove keeps mChildren in sync for the
  // immediate paths.
  Actor              self = mViewImpl.Self();
  std::vector<Actor> snapshot;
  const uint32_t     count = self.GetChildCount();
  snapshot.reserve(count);
  for(uint32_t i = 0u; i < count; ++i)
  {
    snapshot.push_back(self.GetChildAt(i));
  }

  for(auto& childActor : snapshot)
  {
    Ui::View childView = Ui::View::DownCast(childActor);
    if(childView)
    {
      // View child: EXIT-aware removal honouring @p policy.
      Remove(childView, policy);
    }
    else
    {
      // Non-View actor child: no EXIT transition applies, unparent now.
      self.Remove(childActor);
    }
  }
}

void ViewDataImpl::Remove(Ui::View child, Ui::RemovePolicy policy)
{
  if(!child)
  {
    return;
  }

  const bool animateExit = (policy == Ui::RemovePolicy::ANIMATE_EXIT);
  ViewImpl&  childImpl   = GetImpl(child);
  Actor      selfActor   = mViewImpl.Self();

  // The remove-side mirror of the OnChildAdded gate. With no LayoutTransition alive
  // anywhere in the process, everything between here and the unparent below is
  // provably a no-op, and none of it is cheap: Window::Get resolves the actor's
  // Scene and scans the adaptor's window list, and the child find is a linear walk
  // of mChildren.
  //
  // Provable in both directions, like the add-side gate:
  //  - Every level of ResolveGoverningTransition reports a transition only through
  //    some view's non-empty handle, and a non-empty handle IS a live impl (a
  //    non-AUTO LayoutTransitionMode only makes the resolution reach NONE sooner).
  //    With none alive the deferred-EXIT branch is unreachable, so an ANIMATE_EXIT
  //    remove is the immediate unparent either way.
  //  - The SIBLING_REMOVED marker is written only under this view's own
  //    children-role handle -- provably empty while the gate is closed.
  //
  // The ghost re-remove guard stays inside this fast path (with its own find): it
  // keys on mChildren bookkeeping -- the actor still parented here while the
  // logical child is already erased -- not on transition liveness, and that desync
  // outlives the transition that created it: a ghost whose transition died
  // mid-flight must still take the early return rather than fall through and
  // synchronously unparent.
  if(!Internal::LayoutTransitionImpl::HasAnyInstance())
  {
    if(child.GetParent() == selfActor &&
       std::find(mChildren.begin(), mChildren.end(), child) == mChildren.end())
    {
      return;
    }
    selfActor.Remove(child);
    return;
  }

  Window window = Window::Get(selfActor);

  auto       it             = std::find(mChildren.begin(), mChildren.end(), child);
  const bool isCurrentChild = (it != mChildren.end());

  // ONE resolution for this (child, EXIT) event: the child's own transition wins
  // wholesale, else this view's, else the closest SUBTREE-scope ancestor's. Each
  // level terminates on attachment, so a child whose own transition carries no
  // EXIT effect is unparented immediately even when this view or an ancestor has
  // one -- that is the documented opt-out. A view whose LayoutTransitionMode is not
  // AUTO resolves to NONE at level 0, so it is likewise unparented immediately.
  Internal::GoverningTransition governing;
  if(animateExit)
  {
    governing = Internal::ResolveGoverningTransition(&childImpl, &mViewImpl, Internal::ReflowSlot::EXIT);
  }
  const bool hasExitFx =
    governing.transition && Internal::GetImpl(governing.transition).HasExitFx();

  if(animateExit && hasExitFx && window && isCurrentChild)
  {
    // Deferred EXIT. The child leaves the layout-tracking list now so siblings
    // reflow into the freed slot; its Actor stays under THIS view (the ghost host
    // and unparent target, INV-GHOST-UNDER-DIRECT-PARENT) while the resolved
    // transition drives the effect.
    mChildren.Erase(it);
    if(mLayoutTransitionData)
    {
      mLayoutTransitionData->pendingEnterChildren.erase(&childImpl);
      // Same rationale as the immediate-remove path's OnChildRemove: a stale raw
      // ViewImpl* in the reorder set could outlive its child after deferred-remove
      // EXIT and cause a future heap-reused address to be misclassified as
      // REORDERED. Erase per-child so siblings still pending reorder keep their
      // cause.
      mLayoutTransitionData->pendingReorderedChildren.erase(&childImpl);
      // Tag the remaining siblings' CHANGE as SIBLING_REMOVED, but only when THIS
      // view owns a transition to consume the marker: for a self-governed or an
      // inherited EXIT this view may have none, and an unconsumed marker would
      // mis-tag a future CHANGE if it later gains one.
      if(mLayoutTransitionData->transition)
      {
        mLayoutTransitionData->hasPendingChildRemoval = true;
      }
    }
    InvalidateMeasure();
    LayoutController::Get(window).ScheduleLayoutExit(
      &mViewImpl,
      child,
      governing.role == Internal::LayoutTransitionRole::INHERITED_SUBTREE ? governing.owner : nullptr);
    return;
  }

  // Guard against re-removing a child that is currently an EXIT ghost
  // under this view. Ghost detection: actor parent is still Self() (the
  // deferred-remove keeps the actor attached) AND the child has already
  // been removed from the logical children list (mChildren). Without
  // this guard, the second Remove bypasses the dispatcher
  // duplicate-EXIT guard and synchronously unparents the ghost, which
  // triggers OnSceneDisconnection -> CancelPendingExit/CancelActiveAnimator
  // and silently cancels the in-flight EXIT (no OnFinished, no fade).
  // The same applies when the parent's LayoutTransition has been replaced
  // or cleared between the first and second Remove -- the second
  // call cannot enter the deferred branch but the ghost is still in
  // flight under its original transition.
  if(child.GetParent() == selfActor && !isCurrentChild)
  {
    return;
  }

  // Mark sibling removal for the next CHANGE pass when a transition is
  // attached (without an EXIT slot) AND we have a window. The
  // remaining children may reflow and should be tagged with
  // SIBLING_REMOVED. Skip the marker when no transition is attached,
  // or when no window is available -- without a window the marker
  // cannot be consumed by the dispatcher in this pass (no layout
  // pass runs), so it would leak across a later add-to-window event
  // and mis-tag the first layout pass's CHANGE as SIBLING_REMOVED.
  if(mLayoutTransitionData && mLayoutTransitionData->transition && window && isCurrentChild)
  {
    mLayoutTransitionData->hasPendingChildRemoval = true;
  }
  selfActor.Remove(child);
}

uint32_t ViewDataImpl::ComputeLogicalChildIndex(const Actor& child, bool& isLastActorChild) const
{
  Actor          self            = mViewImpl.Self();
  const uint32_t actorChildCount = self.GetChildCount();

  // Fast path: Actor::Add appends, so the new child is the last actor child
  // and every logical sibling precedes it -- the logical index is simply the
  // current logical child count. This is the overwhelmingly common add path
  // and stays O(1). OnChildAdded does not synchronise the order for this case
  // either: an insert that leaves the child last cannot be told apart from
  // Actor::Add.
  isLastActorChild = (actorChildCount > 0u && self.GetChildAt(actorChildCount - 1u) == child);
  if(isLastActorChild)
  {
    return static_cast<uint32_t>(mChildren.Count());
  }

  // General path (a fresh Actor::InsertAbove / InsertBelow): dali-core has
  // already placed the child at its FINAL actor position before notifying us,
  // so the logical index is the number of actor children before it that are
  // logical children of this view. The predicate mirrors
  // SyncChildrenWithActorOrder()'s rebuild filter -- a View that is present in
  // mChildren -- so it skips non-View actor children (never tracked) and
  // in-flight EXIT ghosts (actor-parented but erased from mChildren).
  uint32_t logicalIndex = 0u;
  for(uint32_t i = 0u; i < actorChildCount; ++i)
  {
    Actor actorChild = self.GetChildAt(i);
    if(actorChild == child)
    {
      break;
    }

    Ui::View siblingView = Ui::View::DownCast(actorChild);
    if(siblingView && std::find(mChildren.begin(), mChildren.end(), siblingView) != mChildren.end())
    {
      ++logicalIndex;
    }
  }

  // OnChildAdded returns before calling this when @p child is no longer an
  // actor child of this view, so the loop always meets @p child.
  return logicalIndex;
}

// The ...PreservingLayout() family behind Extension::View: the inherited Actor call, made while ScopedSkipChildrenUpdate keeps a parent View from
// following the actor order for that one call.
void ViewDataImpl::RaisePreservingLayout()
{
  ScopedSkipChildrenUpdate guard(*this);
  mViewImpl.Self().Raise();
}

void ViewDataImpl::LowerPreservingLayout()
{
  ScopedSkipChildrenUpdate guard(*this);
  mViewImpl.Self().Lower();
}

void ViewDataImpl::RaiseToTopPreservingLayout()
{
  ScopedSkipChildrenUpdate guard(*this);
  mViewImpl.Self().RaiseToTop();
}

void ViewDataImpl::LowerToBottomPreservingLayout()
{
  ScopedSkipChildrenUpdate guard(*this);
  mViewImpl.Self().LowerToBottom();
}

void ViewDataImpl::RaiseAbovePreservingLayout(Ui::View target)
{
  // An empty target is ignored; Dali::Actor::RaiseAbove()
  // asserts on it.
  if(!target)
  {
    return;
  }
  ScopedSkipChildrenUpdate guard(*this);
  mViewImpl.Self().RaiseAbove(target);
}

void ViewDataImpl::LowerBelowPreservingLayout(Ui::View target)
{
  // An empty target is ignored; Dali::Actor::LowerBelow()
  // asserts on it.
  if(!target)
  {
    return;
  }
  ScopedSkipChildrenUpdate guard(*this);
  mViewImpl.Self().LowerBelow(target);
}

void ViewDataImpl::OnChildAdded(Actor& child, bool allowNonViewChild)
{
  Ui::View view = Ui::View::DownCast(child);
  if(view)
  {
    // dali-core reports the add even when a callback run from Actor::SetParent() -- the
    // child's OnSceneConnection() or its SceneConnectedSignal(), for example -- has already
    // removed the child again: ActorParentImpl::AddChild calls OnChildAdd after SetParent()
    // without re-checking the parent. Such a child is not ours any more, and tracking it would
    // leave a view in mChildren that is no actor child. Returning before the bookkeeping below
    // also skips the reparent notification (NotifyChildReparented), which is right for the same
    // reason: an EXIT the child still runs under a previous parent is not cancelled and finishes
    // on its own, and the dispatcher unparents a ghost only while it is still a child of that
    // parent.
    if(child.GetParent() != mViewImpl.Self())
    {
      return;
    }

    // Place the child at the logical position matching its actor position.
    // A fresh Actor::InsertAbove / InsertBelow emits no ChildOrderChangedSignal
    // (the child had no previous order), so this hook is the only chance to
    // keep both orders in sync; Actor::Add takes the O(1) append fast path.
    // A fresh insert that is not the last actor child is followed by a full
    // order sync at the end of this block.
    bool           isLastActorChild = false;
    const uint32_t logicalIndex     = ComputeLogicalChildIndex(child, isLastActorChild);
    if(logicalIndex >= mChildren.Count())
    {
      mChildren.PushBack(view);
    }
    else
    {
      mChildren.Insert(mChildren.Begin() + logicalIndex, view);
    }

    // Connect the actor child-order signal HERE rather than in ViewImpl::Initialize:
    // a leaf View that never gains a child paid a heap callback, the signal's first
    // connection-pool block and a ConnectionTracker entry for an event that could
    // never concern it. This is the earliest moment a reorder of a TRACKED child can
    // happen: every ChildOrderChangedSignal emit site in dali-core
    // (ActorParentImpl::RaiseChild .. InsertChild) moves an actor that is already a
    // child, and a fresh Actor::Add / InsertAbove emits nothing at all -- which is why
    // the logical-index sync above exists in the first place.
    //
    // Nothing is lost before the connection either: mChildren grows ONLY at the insert
    // above, and SyncChildrenWithActorOrder() keeps only views already in mChildren, so
    // with mChildren empty its order check passes at once and the handler returns
    // without touching anything. A reorder among non-View actor children is exactly that case.
    if(!mChildOrderSignalConnected)
    {
      DevelActor::ChildOrderChangedSignal(mViewImpl.Self()).Connect(this, &ViewDataImpl::OnChildOrderChanged);
      mChildOrderSignalConnected = true;
    }

    ViewImpl& childImpl = GetImpl(view);

    // If this child still has an in-flight transition under an old parent
    // (reparent during EXIT), cancel it before we mark the child for
    // ENTER under this view. Otherwise the orphan callback / animation
    // would keep driving the actor against the old parent's coord system.
    //
    // Gated on the process having ANY live LayoutTransition, because with none the
    // whole block is provably a no-op and it is not cheap: Window::Get resolves the
    // actor's Scene and scans the adaptor's window list, LayoutController::Get hashes
    // the window pointer, and the two notifications below are five more map lookups
    // and an ancestor walk. Every add in a transition-free application paid all of it.
    //
    // The gate is conservative, in both directions:
    //  - NotifyChildReparented cancels entries in mActiveAnimations / mActiveAnimators /
    //    mPendingExits. EVERY entry in those three maps holds a strong
    //    Ui::LayoutTransition (see the entry structs in layout-transition-dispatcher.h),
    //    so a non-empty map implies a live impl and the gate is open. Detaching a
    //    transition from its view mid-EXIT does not close it -- the ghost's own handle
    //    keeps the impl alive.
    //  - NotifyChildAdded records nothing unless ResolveGoverningTransition resolves to
    //    the SELF role (the CHILD carries its own self transition) or to the
    //    INHERITED_SUBTREE role (an ancestor's SUBTREE transition claims the add). Both
    //    require a non-empty GetSelfLayoutTransition() / GetLayoutTransition() on some
    //    view, which again implies a live impl. The DIRECT_PARENT and NONE roles record
    //    nothing at all.
    //  - A LayoutTransitionMode other than AUTO only makes that resolution reach NONE
    //    SOONER (level 0, the level-2 direct-parent cut, or the level-4 walk stop); it
    //    can never open a recording path this gate closes, so the gate stays valid
    //    without reading the mode.
    // So "no live impl" implies "both calls do nothing", which is exactly what makes
    // skipping them behaviour-preserving rather than merely usually-harmless.
    //
    // Skipping LayoutController::Get's incidental create-if-absent / ReplaceCurrentWindow
    // side effect is safe too: it is routing, not contract. The child's own
    // InvalidateMeasure() below reaches a layout root's RegisterWithLayoutController,
    // which performs the same Window::Get + LayoutController::Get whenever a
    // registration is actually needed; and when the walk short-circuits on the
    // propagation generation instead, that generation was stamped by an earlier walk in
    // this same generation that DID reach a root and DID resolve the controller.
    if(Internal::LayoutTransitionImpl::HasAnyInstance())
    {
      Actor  self   = mViewImpl.Self();
      Window window = Window::Get(self);
      if(window)
      {
        auto& controller = LayoutController::Get(window);
        controller.NotifyChildReparented(&childImpl);

        // Route the ENTER of this add through the dispatcher's single governing-
        // transition resolution: a child carrying its own (self-role) transition
        // records a pending self ENTER whatever this view declares; a child claimed
        // by THIS view's transition is left to the direct marker below (a no-op
        // inside the dispatcher); otherwise the closest ancestor SUBTREE owner with
        // an ENTER effect records an inherited candidate. Called unconditionally so
        // the self role is not gated on this view's own state.
        controller.NotifyChildAdded(&mViewImpl, view);
      }
    }

    // Mark this child for ENTER-slot dispatch only when this view has a
    // LayoutTransition attached at the time of the add. Recording
    // unconditionally would (a) accumulate stale entries while no
    // transition is attached, ready to mis-fire as ENTER once a future
    // SetLayoutTransition + unrelated layout pass runs, and (b) keep
    // raw ViewImpl* pointers alive in the set after the child is
    // destroyed (no global cleanup hook today). Recording at the event
    // time matches the semantic that ENTER is for "child added under a
    // transition-bearing parent".
    if(HasLayoutTransition())
    {
      mLayoutTransitionData->pendingEnterChildren.insert(&childImpl);
    }

    // Standalone children do not contribute to this view's OnMeasure/OnArrange
    // accumulation, so adding one does not invalidate this view's cached
    // measured size or arranged bounds. Skip self-invalidation in that case.
    const bool childAffectsSelf = !IntegrationView::IsLayoutModeStandalone(childImpl);

    // Reset the effective scale cache for the entire subtree being added.
    // The child may be arriving from a parent with a different UiScalePolicy
    // context (e.g. reparented from DISABLED to INHERIT), so every descendant's
    // cached mEffectiveScale is potentially stale and must be recomputed.
    //
    // InvalidateMeasure() alone is not sufficient: it only resets
    // mEffectiveScale on the direct child and propagates *upward*. Descendants
    // retain their old cached values and use them in the next Measure() call,
    // producing incorrect font sizes, paddings, and decorations even though
    // the layout container size updates correctly.
    //
    // ResetSubtreeScaleAndLayoutCaches() clears the effective-scale sync bit
    // (mEffectiveScaleValid) and both layout caches (mMeasureCacheValid and
    // mArrangeCacheValid) for every node in the subtree, guaranteeing:
    //   (a) scale is recomputed from the new parent chain on next GetEffectiveLayoutScale(), and
    //   (b) the invalid measure cache forces a cache miss in Measure() so all
    //       nodes fully re-measure with the new scale.
    //
    // After this, InvalidateMeasure() marks the direct child dirty and
    // propagates up to the new layout root. Invalidation always propagates and
    // registers now (there is no dirty short-circuit), so this reaches the new
    // root regardless of the child's prior dirty state.
    ViewDataImpl::Get(childImpl).ResetSubtreeScaleAndLayoutCaches();

    // Retract the moved child's arrange RESULT record, not only its caches.
    // mArrangedBounds is a parent-local rect, so under a NEW parent the record
    // describes nothing; yet mArrangeResultAvailable would otherwise stay true
    // forever, and it is the bit three consumers key on:
    //  - the arrange cache-HIT gate treats any result-holding child as part of
    //    the replay set and requires its cache to be valid -- a child this
    //    parent's producer never arranges can never revalidate, so ONE
    //    reparented-in child would keep a producer that ignores its children
    //    (a Label, a leaf-style OnArrange) out of the hit PERMANENTLY;
    //  - the replay itself would re-apply the OLD parent's rect;
    //  - the RTL resolver would mirror the OLD parent's logical x against the
    //    NEW parent's width.
    // Clearing it makes the child "never arranged" again, which is exactly what
    // it is in this parent's coordinate space: the gate and the replay skip it,
    // and the first pass in which any producer arranges it re-establishes the
    // record. Direct child only, NOT recursive -- descendants' rects are
    // relative to the child and stay meaningful -- and deliberately NOT inside
    // ResetSubtreeScaleAndLayoutCaches(), whose other callers (scale changes,
    // scene reconnection) move no view between parents.
    ViewDataImpl::Get(childImpl).mArrangeResultAvailable = false;

    // And retract the one-shot ENTER settle latch, for the same reason and in the same
    // breath. A reparent is the ONLY way the transition that governs this child -- and
    // therefore the ENTER spec SettleInitialEnter baked onto it -- can change, so a
    // latch set under the old parent must not suppress the settle the NEW parent's spec
    // needs. Scoped to the direct child exactly like the retraction above, and for the
    // same reason: this is the node whose governing transition this call moves.
    ViewDataImpl::Get(childImpl).mInitialEnterSettled = false;

    // Invalidate the child's measure cache -- its previous cache was computed
    // under a different parent's constraints and is no longer reliable.
    // Through the internal primitive, not ViewImpl::InvalidateMeasure(): this is
    // a framework-internal consistency invalidation, not an application call.
    // And via the known-parent entry -- one parent lookup fewer, everything else
    // identical: dali-core has already parented the child, so the lookup the generic
    // entry would perform can only resolve to this very view.
    ViewDataImpl::Get(childImpl).InvalidateMeasureFromParentAdd(*this);

    // No self-invalidation here for a CONTRIBUTING child, and none is needed: the child's
    // own InvalidateMeasureFromParentAdd() above reaches this view and does the whole job.
    //
    // That is a guarantee, not a likelihood. The generation short-circuit
    // (the propagation-record generation return, identical in both invalidation entries) is
    // the only thing that could stop the walk short, and ResetSubtreeScaleAndLayoutCaches()
    // above zeroed the whole added subtree's propagation records -- 0 is the "never
    // propagated" sentinel that no live generation ever equals (the counter starts at 1
    // and skips 0 on wrap). The child's walk therefore always runs in full, and this view
    // IS the parent it is handed (dali-core has already parented the child --
    // Actor::SetParent precedes OnChildAdd). When the walk arrives here it drops this
    // view's cached scale, retracts BOTH layout caches, poisons an in-progress pass and
    // raises both dirty bits before any short-circuit is even consulted -- everything the
    // removed call did.
    //
    // UtcDaliViewAddConfiguredOffSceneChildReMeasuresParentP and
    // UtcDaliViewReparentChildInSameBatchReMeasuresNewParentChainP pin it.
    if(!childAffectsSelf)
    {
      // Adding a standalone child changes neither this view's measured size nor its
      // arranged bounds -- but it DOES add work to this view's ARRANGE pass:
      // ArrangeStandaloneChildren must place the new child, and that placement lives
      // on the arrange path only. Without a signal here, an arrange cache entry
      // published for a child set that did not include this child stays live, and
      // the arrange cache HIT would serve it and skip the placement entirely.
      //
      // The predicate's !HasUnconsumedStandaloneChild() term does NOT cover this
      // case: mMeasuredSlotUnconsumed is false until the child's first measure
      // publish, so a freshly added, never-measured standalone child does not raise
      // it. The add-side invalidation is what closes the gap.
      //
      // InvalidateArrange() rather than InvalidateMeasure() is the exact signal: the
      // measured size genuinely is unaffected (see the comment above), while
      // InvalidateArrange retracts the arrange cache entry, marks the arrange dirty
      // and registers a pass -- respecting the standalone boundary rule on the way
      // up. It is idempotent, and the transition branch below is strictly stronger,
      // so the two compose.
      InvalidateArrange();

      // No parent InvalidateMeasure() for the standalone+transition combination either.
      // The child's InvalidateMeasureFromParentAdd() above reaches its own boundary branch,
      // which carries exactly this hook: a standalone view whose parent has a
      // LayoutTransition attached invalidates that parent's measure before self-registering,
      // so the dispatcher's CaptureBeforeLayout / StartTransitionsAfterLayout pass runs in
      // the same layout batch as the child's. Same predicate (GetLayoutTransition() and
      // HasLayoutTransition() read the same member) and same action (the internal
      // primitive on this very view -- the known-parent entry reads it off the parent it
      // was handed instead of looking it up), and it is reachable for the same reason as
      // the contributing case above: the propagation record was zeroed a few lines up, so
      // the walk cannot be short-circuited before it gets there.
      // UtcDaliLayoutTransitionAddStandaloneChildToTransitionParentDispatchesEnterP
      // pins it.
    }

    // A fresh Actor::InsertAbove / InsertBelow that left the child in the MIDDLE of the actor
    // children makes the whole logical order follow the actor order, as a reorder of an existing
    // child does. The child already sits at its counted index, so for a parent whose two orders
    // agreed SyncChildrenWithActorOrder() only confirms that in one pass over the actor children,
    // without rebuilding or allocating, and nothing is reordered, tagged or
    // invalidated. Only when a ...PreservingLayout() call (or a reorder dali-core could not
    // report) left the orders apart do pre-existing children move; they are then tagged
    // REORDERED and this view re-measures, like any other reorder. This is not suppressed while
    // a ...PreservingLayout() call is running: mSkipChildrenUpdate covers OnChildOrderChanged
    // only. An append (Actor::Add, or an insert that left the child last) does not synchronise.
    // "Last" is what this hook finds, after the callbacks of Actor::SetParent() have run: one
    // that adds, removes or moves a sibling here can make the child stop or start being the last
    // one, so that an Actor::Add() synchronises or a mid insert appends instead.
    if(!isLastActorChild)
    {
      SyncChildrenWithActorOrder();
    }
  }
  else
  {
    if(allowNonViewChild)
    {
      // Permitted via IntegrationView::AddActorChild: skip the View-only check
      // and do not record this child in mChildren (it is excluded from layout).
      return;
    }
    DALI_ASSERT_ALWAYS(false && "View could only have child as View class!");
  }
}

void ViewDataImpl::OnChildRemoved(Actor& child)
{
  Ui::View view = Ui::View::DownCast(child);
  if(view)
  {
    auto it = std::find(mChildren.begin(), mChildren.end(), view);
    if(it != mChildren.end())
    {
      ViewImpl& childImpl = GetImpl(view);

      // Standalone children are excluded from this view's OnMeasure/OnArrange
      // accumulation, so removing one does not change this view's measured
      // size or arranged bounds. Skip self-invalidation in that case to avoid
      // an unnecessary parent chain walk.
      const bool childWasAffectingSelf = !IntegrationView::IsLayoutModeStandalone(childImpl);

      // If the child was added and removed within the same frame (before
      // any layout pass consumed the pending-enter set), drop the ENTER
      // marker so the dispatcher does not fire on a no-longer-present view.
      // Same for the reorder marker: SyncChildrenWithActorOrder() keeps
      // raw ViewImpl* pointers in pendingReorderedChildren which must
      // not survive the child's removal -- otherwise a heap-reused address
      // could mis-classify a future child as REORDERED.
      if(mLayoutTransitionData)
      {
        mLayoutTransitionData->pendingEnterChildren.erase(&childImpl);
        mLayoutTransitionData->pendingReorderedChildren.erase(&childImpl);
      }

      // Record sibling removal so the next CHANGE pass tags remaining
      // siblings as SIBLING_REMOVED. This covers paths that reach
      // OnChildRemove without going through View::Remove's marker-
      // setting branch (e.g. inherited Actor::Remove called directly on
      // the view actor). Same window guard as View::Remove -- without
      // a window the marker cannot be consumed in this pass and would
      // leak across a later add-to-window event. Setting the marker
      // here is idempotent with View::Remove's own setter.
      if(HasLayoutTransition() && Window::Get(mViewImpl.Self()))
      {
        mLayoutTransitionData->hasPendingChildRemoval = true;
      }

      // Removal re-roots the removed subtree's effective-scale chain: an INHERIT
      // node's ComputeEffectiveScale walks its parent chain, and severing this
      // link re-roots that chain (ultimately at LayoutScaleManager's global scale).
      // So the whole removed subtree's cached effective scale is now stale. The
      // InvalidateMeasure() below drops it on the direct child ONLY and
      // propagates upward, never into the subtree -- the mirror of OnChildAdded's
      // recursive reset. Without this, a subtree removed from a scale-DISABLED
      // parent and re-added under a plain Actor / Window (which fires no
      // ViewDataImpl::OnChildAdded) renders torn: the root at the new scale, its
      // descendants at the old one.
      ViewDataImpl::Get(childImpl).ResetSubtreeScaleAndLayoutCaches();

      // Invalidate the removed child's measure cache so that it gets
      // re-measured when re-parented to a different container.
      // Note: Actor parent-child relationship is already severed at this
      // point, so child's InvalidateMeasure cannot propagate to us.
      // Through the internal primitive, not ViewImpl::InvalidateMeasure(): this
      // is a framework-internal consistency invalidation, not an application call.
      ViewDataImpl::Get(childImpl).InvalidateMeasure();
      mChildren.Erase(it);

      if(childWasAffectingSelf)
      {
        InvalidateMeasure();
      }
    }
  }
}

void ViewDataImpl::OnViewSceneConnection()
{
  OnSceneConnection();

  Actor self(mViewImpl.Self());
  if(!self.GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE))
  {
    return;
  }

  if(auto* traitObject = GetCoreInteractionObject())
  {
    if(auto* interactiveTraitImpl = traitObject->GetInteractiveTraitImpl())
    {
      interactiveTraitImpl->OnSceneConnection(View::DownCast(mViewImpl.Self()));
    }
  }

  int clippingMode = ClippingMode::DISABLED;
  if(self.GetProperty(Actor::Property::CLIPPING_MODE).Get(clippingMode) &&
     clippingMode == ClippingMode::CLIP_CHILDREN &&
     (DALI_UNLIKELY(!mVisualData) || mVisualData->mVisuals.Empty()) &&
     self.GetRendererCount() == 0u)
  {
    mViewImpl.SetBackgroundColor(Color::TRANSPARENT);
  }

  // Register as a layout root if this view is:
  //   (a) the top of the view tree (no parent view), OR
  //   (b) a standalone (boundary) view, dirty or clean.
  //
  // A standalone view's invalidation does not propagate to its parent, so it must
  // self-register for its pending layout work to be processed by the LayoutController
  // on the current window. That matters when it became dirty while off-scene
  // (RegisterWithLayoutController silently no-ops without a window).
  //
  // A CLEAN one registers too. A scene disconnection untracks every view
  // (UnregisterFromAll), and a reconnecting root's ResetSubtreeScaleAndLayoutCaches()
  // drops the subtree's caches WITHOUT raising dirty, so no pass is guaranteed to
  // reach the view: a standalone view whose parent is never arranged -- one inside a
  // regular child of a producer that never arranges its children (a Label:
  // LabelImpl::OnArrange returns its bounds), or under a parent whose own parent
  // ignores it -- is placed by no parent pass, and LayoutScaleManager's root registration
  // is only a map insert that schedules nothing. Its own self pass is therefore the
  // only route that brings it to the current scale and window, and keeps a window
  // resize reaching it (the controller invalidates its tracked roots and nothing
  // else). In a normal tree the
  // self pass after the parent's pass is a measure + arrange cache hit:
  // ArrangeStandaloneChild and LayoutController::ProcessLayoutRoot derive the same
  // constraint and slot from the same parent layout target.
  // RegisterWithLayoutController() also registers the view with LayoutScaleManager, so
  // future scale changes reach it.
  const bool isLayoutRoot = !GetParentView();

  // Off-scene scale gap. While this view is a detached layout root it is not in
  // LayoutScaleManager's root set, so a global SetUiScale() or SetScalable() cannot
  // reach it. Its effective scale does not go stale for that: off scene
  // GetEffectiveLayoutScale() memoizes nothing, and a scale root that leaves the scene
  // drops what its subtree memoized there (OnViewSceneDisconnection). What off-scene
  // work did record is still the subtree's: measure entries published at the off-scene
  // scale, which has no window term, and invalidation propagation records written
  // against the detached chain. On (re)connection drop the subtree's scale and layout
  // caches so the layout pass registered below measures and arranges at the CURRENT
  // scale, the window term of the window it joins included. On a first-ever connection
  // this is a cheap no-op (the caches are empty and nothing is memoized). This is the
  // mirror, for the Window/Actor remove-then-add path, of OnChildRemoved's recursive
  // invalidation for the View reparent path.
  if(isLayoutRoot)
  {
    ResetSubtreeScaleAndLayoutCaches();
  }

  if(isLayoutRoot || IntegrationView::IsLayoutModeStandalone(mViewImpl))
  {
    RegisterWithLayoutController();
  }
}

void ViewDataImpl::OnViewSceneDisconnection()
{
  // When a view leaves the scene (including being removed from a parent or
  // when its window is destroyed), remove any pending LayoutController
  // registration. Otherwise the controller would carry a stale entry whose
  // parent-chain is no longer in this window, and the next layout pass
  // would process a view that is effectively orphaned. The view's destructor
  // already calls UnregisterFromAll as a last resort, but doing it here
  // avoids stale pending work between disconnect and destruction.
  LayoutController::UnregisterFromAll(&mViewImpl);

  // A WRAP_CONTENT axis was measured against the window this view is leaving
  // (Internal::DeriveStandaloneMeasureConstraint). Cache-only, like every other freshness
  // drop: dirty is untouched (there is no new work, only no window), nothing is registered
  // and no ancestor record is retracted. An existing arrange chain's next full pass
  // recomputes the view: CanReplayArrangeSubtreeFromCache refuses a child that holds an
  // arrange result with an invalid arrange cache, so the parent's producer re-runs and
  // ArrangeStandaloneChild re-measures it at the parent extent. Measure()-only callers keep
  // the last published GetMeasuredSize().
  if(IsStandaloneWindowBounded(mViewImpl))
  {
    InvalidateLayoutCaches();
  }

  // The scale leaves with the scene. A view in no Window has no window scale
  // (LayoutScaleManagerImpl::ResolveWindowScale() returns 1.0f for it), and off scene no
  // view memoizes its effective scale at all (GetEffectiveLayoutScale()): no layout root
  // LayoutScaleManager has registered covers it there, so nothing would clear a memoized
  // value when SetUiScale(), SetScalable() or a window scale move it. This reset makes that
  // true for what the subtree memoized ON scene too: a SCALE ROOT -- a view with no View
  // parent -- that leaves still holds the product it memoized there, and so does every node
  // beneath it that inherits it. Without the reset GetEffectiveLayoutScale() would keep
  // reporting the window's scale and the UI term in force when the view left, a Measure()
  // on the detached view would measure at that scale, and an Arrange() could serve an
  // arrange entry -- which carries no scale term -- published at it. Drop the subtree's
  // scale and every layout result derived from it, as reconnection does in
  // OnViewSceneConnection. Cache-only: no dirty bit is raised and nothing is registered, so
  // no layout work is scheduled off-scene.
  //
  // Scale roots only. dali-core clears the parent BEFORE it notifies the disconnection
  // (Actor::SetParent), so the view that was just removed -- from the window, from a plain
  // Actor or from a View -- is a scale root here. A descendant its View parent still lays
  // out (one in that parent's mChildren) is reached by its root's recursion; one under a plain
  // Actor is a scale root of its own and is notified itself; an in-flight EXIT ghost is
  // neither (see GetEffectiveLayoutScale()). A view removed from a View parent is reset once
  // more by that parent's OnChildRemoved right after this; the second walk is idempotent.
  //
  // Unconditional: every scale root pays one walk of its subtree when it leaves -- the walk
  // OnViewSceneConnection makes when it comes back, so the re-layout a re-add causes is
  // unchanged. dali-core marks the whole subtree off scene before it notifies any of it,
  // and notifies children before their parents, so a descendant's own disconnection hook
  // runs before this reset: it can still read the value memoized on scene, but it memoizes
  // nothing there, and no layout result it caches outlives the reset.
  if(!GetParentView())
  {
    ResetSubtreeScaleAndLayoutCaches();
  }

  if(auto* traitObject = GetCoreInteractionObject())
  {
    if(auto* interactiveTraitImpl = traitObject->GetInteractiveTraitImpl())
    {
      interactiveTraitImpl->OnSceneDisconnection(View::DownCast(mViewImpl.Self()));
    }
  }

  OnSceneDisconnection();

  // Remove from LayoutScaleManager if this view was registered as a layout root.
  // Two cases match the registration paths in RegisterWithLayoutController:
  //   (a) tree root: no parent view -- which also means no parent LAYOUT, since
  //       Ui::Layout derives from Ui::View and View::DownCast matches both
  //   (b) standalone: boundary views self-register regardless of their parent
  if(!GetParentView() || IntegrationView::IsLayoutModeStandalone(mViewImpl))
  {
    Ui::Extension::LayoutScaleManager layoutScaleManager = Ui::Extension::LayoutScaleManager::Get();
    GetImpl(layoutScaleManager).UnregisterLayoutRoot(View::DownCast(mViewImpl.Self()));
  }
}

void ViewDataImpl::OnPropertySet(Property::Index index, const Property::Value& propertyValue)
{
  // If the clipping mode has been set, we may need to create a renderer.
  // Only do this if we are already on-stage as the OnSceneConnection will handle the off-stage clipping controls.
  switch(index)
  {
    case Actor::Property::CLIPPING_MODE:
    {
      if(mViewImpl.Self().GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE))
      {
        Actor self(mViewImpl.Self());
        int   clippingMode = ClippingMode::DISABLED;
        if(self.GetProperty(Actor::Property::CLIPPING_MODE).Get(clippingMode) &&
           clippingMode == ClippingMode::CLIP_CHILDREN &&
           (DALI_UNLIKELY(!mVisualData) || mVisualData->mVisuals.Empty()) &&
           self.GetRendererCount() == 0u)
        {
          mViewImpl.SetBackgroundColor(Color::TRANSPARENT);
        }
      }
      break;
    }
    case Actor::Property::ENABLED:
    {
      const bool enabled = propertyValue.Get<bool>();
      View       self    = View::DownCast(mViewImpl.Self());

      if(!enabled)
      {
        // Disabling retained A is not an application's request to cancel a
        // different deferred B. Invalidate only this View and its own record.
        auto focusManager = Dali::Ui::FocusManager::Get();
        GetImpl(focusManager).InvalidateFocusView(self);
      }

      ExtensionView::SetState(mViewImpl, ViewState::DISABLED, !enabled);

      if(auto* traitObject = GetCoreInteractionObject())
      {
        if(auto* interactiveTraitImpl = traitObject->GetInteractiveTraitImpl())
        {
          interactiveTraitImpl->OnEnabledChanged(self, enabled);
        }
      }
      break;
    }
    // The layout-direction WRITE interception: this is what covers a mid-tree View
    // that is not a layout root and therefore holds no signal hook of its own.
    // LAYOUT_DIRECTION does reach here even though it is a core DEFAULT property --
    // Object::SetProperty invokes this virtual for those too -- and every documented
    // way of moving the direction lands on one of these three indices
    // (Actor::SetLayoutDirection routes through SetProperty on the first).
    // DevelActor::Property::LAYOUT_DIRECTION is an alias of the same index, so it is
    // deliberately not listed a second time.
    case Dali::Actor::Property::LAYOUT_DIRECTION:
    case Dali::DevelActor::Property::LAYOUT_DIRECTION_LEGACY:
    case Dali::DevelActor::Property::INHERIT_LAYOUT_DIRECTION_LEGACY:
    {
      // A hooked layout root has already been covered: the signal fires inside the
      // core inherit walk, BEFORE OnPropertySet, whenever the resolved direction
      // actually moved. Skip the second walk.
      if(mLayoutDirectionSignalConnected)
      {
        break;
      }

      // Redundant-write guard. mLastArrangeDirection is the direction the last
      // published arrange used; at this point the resolved value is already the
      // new one, so equality means nothing moved -- and if THIS view's resolved
      // direction did not move, no inheriting descendant's did either.
      if(mArrangeCacheValid &&
         mLastArrangeDirection == mViewImpl.Self().GetEffectiveLayoutDirection())
      {
        break;
      }

      InvalidateSubtreeLayoutForDirectionChange();
      InvalidateMeasure();
      break;
    }
  }
}

void ViewDataImpl::OnSizeSet(const Vector3& targetSize)
{
  mSize = Vector2(targetSize);

  // Notify that size or UiScale changed
  SizeOrUiScaleChanged();
}

void ViewDataImpl::OnSizeAnimation(Animation& animation)
{
  // @todo size negotiate background to new size, animate as well?

  // TODO : Could we clear animation constraint when size animation stopped?
  CreateAnimationConstraints(animation.GetBaseObject(), Dali::Actor::Property::SIZE);
}

void ViewDataImpl::OnAnimateAnimatableProperty(Animation& animation, Property::Index index, Animation::State state)
{
  if(state == Animation::State::PLAYING)
  {
    CreateAnimationConstraints(animation.GetBaseObject(), index);
  }
  else if(state == Animation::State::STOPPED)
  {
    ClearAnimationConstraints(animation.GetBaseObject(), index);
  }
}

void ViewDataImpl::OnConstraintAnimatableProperty(Constraint& constraint, Property::Index index, bool applied)
{
  if(applied)
  {
    CreateAnimationConstraints(constraint.GetBaseObject(), index);
  }
  else
  {
    ClearAnimationConstraints(constraint.GetBaseObject(), index);
  }
}

void ViewDataImpl::GetOffScreenRenderTasks(Dali::Vector<Dali::RenderTask>& tasks, bool isForward)
{
  if(!mRenderEffectData)
  {
    return;
  }

  if(mRenderEffectData->renderEffect)
  {
    mRenderEffectData->renderEffect->GetOffScreenRenderTasks(tasks, isForward);
  }
  if(mRenderEffectData->offscreenRendering)
  {
    mRenderEffectData->offscreenRendering->GetOffScreenRenderTasks(tasks, isForward);
  }
}

Dali::Texture ViewDataImpl::GetOffscreenRenderingOutput() const
{
  if(!mRenderEffectData ||
     !mRenderEffectData->offscreenRendering ||
     mRenderEffectData->offscreenRefreshRate != Ui::View::OffscreenRefreshRate::REFRESH_ONCE)
  {
    DALI_LOG_ERROR(
      "Precondition unsatisfied: Enable offscreen rendering and set OffscreenRefreshRate::REFRESH_ONCE\n");
    return Dali::Texture();
  }
  return mRenderEffectData->offscreenRendering->GetTexture();
}

Vector3 ViewDataImpl::GetBackgroundVisualNaturalSize()
{
  DALI_LOG_INFO(gLogFilter, Debug::Verbose, "ViewDataImpl::GetBackgroundVisualNaturalSize for %s\n",
                mViewImpl.Self().GetProperty<Dali::String>(Dali::Actor::Property::NAME).CStr());
  Ui::Internal::Visual::Base* visualImplPtr = GetVisualImplPtr(Ui::Integration::View::Property::BACKGROUND);
  if(visualImplPtr)
  {
    Vector2 naturalSize;
    visualImplPtr->GetNaturalSize(naturalSize);
    naturalSize.width += (mPadding.start + mPadding.end);
    naturalSize.height += (mPadding.top + mPadding.bottom);
    return Vector3(naturalSize);
  }
  return Vector3::ZERO;
}

void ViewDataImpl::SetMeasureCallback(MeasureCallback callback)
{
  EnsureLayoutCallbacksObject(*this)->SetMeasureCallback(std::move(callback));
  InvalidateMeasure();
}

void ViewDataImpl::SetArrangeCallback(ArrangeCallback callback)
{
  // The one-argument API uses the framework default policy.
  SetArrangeCallback(std::move(callback), ArrangePolicy::IF_CHANGED);
}

void ViewDataImpl::SetArrangeCallback(ArrangeCallback callback, ArrangePolicy policy)
{
  // Recorded before the swap: an ArrangeCallback turns a mode-aware first-party container
  // into a custom parent (GetMeasureModeParent), and clearing the callbacks turns it back. That changes how it MEASURES its children, so the swap is then a
  // measure input, not an arrange-only one.
  const MeasureModeParent modeParentBefore = GetMeasureModeParent();

  EnsureLayoutCallbacksObject(*this)->SetArrangeCallback(std::move(callback));

  mArrangeCallbackAlways = (policy == ArrangePolicy::ALWAYS);
  RefreshArrangeProducerPolicy();

  // Pair the policy change with invalidation so a view that has already
  // published a cache entry cannot be served from it under the new policy. When the swap
  // also moved this view in or out of the mode-aware producers, its measure goes too
  // (InvalidateMeasure() supersedes InvalidateArrange(): it clears both cache bits and
  // raises both dirty bits).
  if(GetMeasureModeParent() != modeParentBefore)
  {
    InvalidateMeasure();
  }
  else
  {
    InvalidateArrange();
  }
}

void ViewDataImpl::SetArrangePolicy(ArrangePolicy policy)
{
  // Value guard, matching the manager side, which already refuses to notify its owner for
  // a policy that does not move (LayoutManager::SetArrangePolicy ->
  // LayoutManager::Impl::SetArrangePolicy returns false). Re-selecting the policy a view
  // already has retracts nothing and schedules nothing. Safe to return early: the derived
  // bit is refreshed by every path that can change WHICH producer is active -- the two
  // mutators and the public trait swap funnel (OnTraitChanged) -- so it is never stale in
  // a way a redundant policy write would have repaired.
  const bool overrideAlways = (policy == ArrangePolicy::ALWAYS);
  if(overrideAlways == mArrangeOverrideAlways)
  {
    return;
  }
  mArrangeOverrideAlways = overrideAlways;

  // The cache predicate reads only the EFFECTIVE producer policy, and this override is
  // the third-ranked input to it (callback > LayoutManager > OnArrange). While a callback
  // or a manager is installed, changing the override moves nothing the predicate can see,
  // so compare the derived bit across the refresh and invalidate only on a real move.
  const bool producerAlwaysBefore = mArrangeProducerAlways;

  // Safe with no handle: both lookups it performs are plain trait-table reads
  // (ViewDataImpl::GetTrait walks mTraits), so a derived implementation may select
  // its policy from its constructor.
  RefreshArrangeProducerPolicy();

  // Invalidate only when there is a published entry that the new policy could make
  // unsafe to serve. Before the CustomActor handle exists, InvalidateArrange() cannot
  // walk to a layout root; at that point mArrangeCacheValid is necessarily false.
  // InvalidateArrange() walks to the layout root, and the FIRST thing that walk does
  // on a handle-less view is GetParentView() -> mViewImpl.Self().GetParent(), where
  // Self() hands back an empty Actor and dali-core's GetImplementation(Actor&) aborts
  // on `DALI_ASSERT_ALWAYS(actor && "Actor handle is empty")`. (The later
  // RegisterWithLayoutController() -> Window::Get(self) would abort for the same
  // reason, but the walk never reaches it.)
  //
  // Skipping it there is sound, not merely convenient: mArrangeCacheValid is false
  // until a pass publishes, so at construction there is provably nothing to serve.
  // A later policy change on a settled view still invalidates, which is the case
  // the guard exists to keep.
  if(mArrangeProducerAlways != producerAlwaysBefore && mArrangeCacheValid)
  {
    InvalidateArrange();
  }
}

ArrangePolicy ViewDataImpl::GetArrangePolicy() const
{
  return mArrangeOverrideAlways ? ArrangePolicy::ALWAYS : ArrangePolicy::IF_CHANGED;
}

void ViewDataImpl::OnLayoutManagerArrangePolicyChanged()
{
  // The manager owns the policy, while the hot cache predicate keeps a derived bit
  // on its View. Keep those two pieces of state synchronized for policy changes made
  // after the manager has been attached.
  //
  // The manager side has already dropped a same-value write, so what reaches here is
  // always a real change to the MANAGER's policy -- but not necessarily to the EFFECTIVE
  // one: an installed ArrangeCallback outranks the manager, so a policy change on an
  // INACTIVE manager must retract nothing.
  const bool producerAlwaysBefore = mArrangeProducerAlways;

  RefreshArrangeProducerPolicy();

  // Gated exactly as in SetArrangePolicy(), and for the same two reasons: with no
  // published entry there is provably nothing the new policy could make unsafe to
  // serve, and a manager attached before the CustomActor handle exists must be able
  // to change its policy without InvalidateArrange() walking off an empty Self().
  if(mArrangeProducerAlways != producerAlwaysBefore && mArrangeCacheValid)
  {
    InvalidateArrange();
  }
}

void ViewDataImpl::RefreshArrangeProducerPolicy()
{
  // Mirrors the producer dispatch order in Arrange(): callback > LayoutManager >
  // OnArrange. The trait lookups below (GetArrangeCallback / GetLayoutManager) are
  // why this is computed HERE, at the rare mutation points, and not inside the
  // per-pass hit predicate.
  if(GetArrangeCallback() != nullptr)
  {
    mArrangeProducerAlways = mArrangeCallbackAlways;
  }
  else if(LayoutManager* manager = mViewImpl.GetLayoutManager())
  {
    // The manager is the active producer, so its own policy replaces the view's
    // OnArrange policy. Manager policy is stored outside the frozen virtual API.
    mArrangeProducerAlways = (manager->GetArrangePolicy() == ArrangePolicy::ALWAYS);
  }
  else
  {
    mArrangeProducerAlways = mArrangeOverrideAlways;
  }
}

MeasureCallback* ViewDataImpl::GetMeasureCallback()
{
  auto* object = GetLayoutCallbacksObject(*this);
  return object ? object->GetMeasureCallback() : nullptr;
}

ArrangeCallback* ViewDataImpl::GetArrangeCallback()
{
  auto* object = GetLayoutCallbacksObject(*this);
  return object ? object->GetArrangeCallback() : nullptr;
}

void ViewDataImpl::AttachLayoutManager(Dali::UniquePtr<LayoutManager> manager)
{
  DALI_ASSERT_ALWAYS(manager && "AttachLayoutManager requires a non-null LayoutManager.");
  DALI_ASSERT_ALWAYS(!HasLayoutManager() && "LayoutManager already set. Cannot replace an existing LayoutManager.");

  IntrusivePtr<TraitObject> object(LayoutManagerObject::New(std::move(manager)));
  IntegrationView::SetTrait(mViewImpl, Integration::ReservedTraitId::LAYOUT_MANAGER, object);

  // Wire the back-pointer that lets the manager invalidate US from its own setters
  // (LayoutManager::InvalidateOwnerMeasure / InvalidateOwnerArrange). Without it a
  // manager's private state -- a stack orientation, a grid's row definitions --
  // could change with nothing to retract the measure/arrange result computed against
  // the old value, and the arrange cache would keep serving that result. Read back
  // through GetLayoutManager() rather than kept from the argument, which was moved
  // into the trait object above.
  //
  // One-shot: the assert above makes attach a single transition, so there is no
  // detach to clear this on. The pointee also strictly outlives the pointer -- this
  // view owns the manager through the trait -- so the raw pointer cannot dangle.
  if(LayoutManager* attached = mViewImpl.GetLayoutManager())
  {
    attached->SetOwnerView(&mViewImpl);
  }

  // The producer may have just changed from OnArrange to the manager (it does unless
  // an ArrangeCallback outranks both), so the derived bit has to follow. The assert
  // above makes this a one-shot transition: a manager can never be replaced or
  // detached, so there is no reverse edge to mirror.
  RefreshArrangeProducerPolicy();

  InvalidateMeasure();
}

LayoutManager* ViewDataImpl::GetLayoutManager() const
{
  IntrusivePtr<TraitObject> object        = IntegrationView::GetTrait(mViewImpl, Integration::ReservedTraitId::LAYOUT_MANAGER);
  auto*                     managerObject = object ? static_cast<LayoutManagerObject*>(object.Get()) : nullptr;
  return managerObject ? managerObject->GetLayoutManager() : nullptr;
}

bool ViewDataImpl::HasLayoutManager() const
{
  return GetLayoutManager() != nullptr;
}

bool ViewDataImpl::HasLayoutCallback() const
{
  auto* object = GetLayoutCallbacksObject(const_cast<ViewDataImpl&>(*this));
  return object && (object->GetMeasureCallback() || object->GetArrangeCallback());
}

void ViewDataImpl::SetLayoutParams(const AbsoluteLayoutParams& params)
{
  // Value guard, as on the property setters: a re-write of the params already in
  // place has nothing to retract and nothing to schedule. Motivating recurrence:
  // ScrollBarImpl::SetVBarBounds re-writes its bar's AbsoluteLayoutParams on every
  // bar position/size update, and today only that function's own hand-rolled 0.01f
  // epsilon test -- commented "avoid infinite relayout loop" -- stops the write from
  // re-arming layout every pass. That check belongs on this side too.
  AbsoluteLayoutParams current;
  if(TryGetLayoutParams(current) && IsSameLayoutParams(current, params))
  {
    return;
  }

  IntrusivePtr<TraitObject> object(AbsoluteLayoutParamsImpl::New(params));
  SetTrait(Integration::ReservedTraitId::ABSOLUTE_LAYOUT_PARAMS, object);
  InvalidateMeasure();
}

void ViewDataImpl::SetLayoutParams(const FlexLayoutParams& params)
{
  FlexLayoutParams current;
  if(TryGetLayoutParams(current) && IsSameLayoutParams(current, params))
  {
    return;
  }

  IntrusivePtr<TraitObject> object(FlexLayoutParamsImpl::New(params));
  SetTrait(Integration::ReservedTraitId::FLEX_LAYOUT_PARAMS, object);
  InvalidateMeasure();
}

void ViewDataImpl::SetLayoutParams(const GridLayoutParams& params)
{
  GridLayoutParams current;
  if(TryGetLayoutParams(current) && IsSameLayoutParams(current, params))
  {
    return;
  }

  IntrusivePtr<TraitObject> object(GridLayoutParamsImpl::New(params));
  SetTrait(Integration::ReservedTraitId::GRID_LAYOUT_PARAMS, object);
  InvalidateMeasure();
}

void ViewDataImpl::SetLayoutParams(const StackLayoutParams& params)
{
  StackLayoutParams current;
  if(TryGetLayoutParams(current) && IsSameLayoutParams(current, params))
  {
    return;
  }

  IntrusivePtr<TraitObject> object(StackLayoutParamsImpl::New(params));
  SetTrait(Integration::ReservedTraitId::STACK_LAYOUT_PARAMS, object);
  InvalidateMeasure();
}

bool ViewDataImpl::TryGetLayoutParams(AbsoluteLayoutParams& params) const
{
  IntrusivePtr<TraitObject> object = GetTrait(Integration::ReservedTraitId::ABSOLUTE_LAYOUT_PARAMS);
  if(!object)
  {
    return false;
  }
  auto* impl = dynamic_cast<AbsoluteLayoutParamsImpl*>(object.Get());
  DALI_ASSERT_ALWAYS(impl && "ABSOLUTE_LAYOUT_PARAMS trait must be an AbsoluteLayoutParamsImpl");
  params.SetBounds(impl->GetBounds()).SetFlags(impl->GetFlags());
  return true;
}

bool ViewDataImpl::TryGetLayoutParams(FlexLayoutParams& params) const
{
  IntrusivePtr<TraitObject> object = GetTrait(Integration::ReservedTraitId::FLEX_LAYOUT_PARAMS);
  if(!object)
  {
    return false;
  }
  auto* impl = dynamic_cast<FlexLayoutParamsImpl*>(object.Get());
  DALI_ASSERT_ALWAYS(impl && "FLEX_LAYOUT_PARAMS trait must be a FlexLayoutParamsImpl");
  params.SetFlexGrow(impl->GetFlexGrow()).SetFlexShrink(impl->GetFlexShrink()).SetFlexBasis(impl->GetFlexBasis()).SetAlignSelf(impl->GetAlignSelf());
  return true;
}

bool ViewDataImpl::TryGetLayoutParams(GridLayoutParams& params) const
{
  IntrusivePtr<TraitObject> object = GetTrait(Integration::ReservedTraitId::GRID_LAYOUT_PARAMS);
  if(!object)
  {
    return false;
  }
  auto* impl = dynamic_cast<GridLayoutParamsImpl*>(object.Get());
  DALI_ASSERT_ALWAYS(impl && "GRID_LAYOUT_PARAMS trait must be a GridLayoutParamsImpl");
  params.SetRow(impl->GetRow()).SetColumn(impl->GetColumn()).SetRowSpan(impl->GetRowSpan()).SetColumnSpan(impl->GetColumnSpan()).SetHorizontalAlignment(impl->GetHorizontalAlignment()).SetVerticalAlignment(impl->GetVerticalAlignment());
  return true;
}

bool ViewDataImpl::TryGetLayoutParams(StackLayoutParams& params) const
{
  IntrusivePtr<TraitObject> object = GetTrait(Integration::ReservedTraitId::STACK_LAYOUT_PARAMS);
  if(!object)
  {
    return false;
  }
  auto* impl = dynamic_cast<StackLayoutParamsImpl*>(object.Get());
  DALI_ASSERT_ALWAYS(impl && "STACK_LAYOUT_PARAMS trait must be a StackLayoutParamsImpl");
  params.SetWeight(impl->GetWeight()).SetAlignment(impl->GetAlignment());
  return true;
}

void ViewDataImpl::SetRenderEffect(Ui::RenderEffect effect)
{
  ClearRenderEffect();

  if(effect)
  {
    RenderEffectImpl* object = dynamic_cast<RenderEffectImpl*>(effect.GetObjectPtr());
    DALI_ASSERT_ALWAYS(object && "Given render effect is not valid.");

    Dali::Ui::View ownerView(mViewImpl.GetOwner());
    object->SetOwnerView(ownerView);

    EnsureRenderEffectData().renderEffect = object;
  }
}

RenderEffect ViewDataImpl::GetRenderEffect() const
{
  return RenderEffect(mRenderEffectData ? mRenderEffectData->renderEffect.Get() : nullptr);
}

void ViewDataImpl::ClearRenderEffect()
{
  if(mRenderEffectData && mRenderEffectData->renderEffect)
  {
    RenderEffectImplPtr effectImpl = std::move(mRenderEffectData->renderEffect);

    // Reset handle first to avoid circular reference
    mRenderEffectData->renderEffect.Reset();

    effectImpl->ClearOwnerView();
  }
}

void ViewDataImpl::BlockArrangeCachePublishDuringPass()
{
  // Setting this outside a pass would latch a block that nothing clears until the
  // NEXT arrange entry (ArrangePassGuard clears it there), silently declining that
  // unrelated pass's publish. The only caller is the ancestor-invalidation walk,
  // which tests mArrangeInProgress first.
  DALI_ASSERT_DEBUG(mArrangeInProgress &&
                    "mArrangeCacheBlockedDuringPass is pass-local; only set it while arranging");
  mArrangeCacheBlockedDuringPass = true;
}

/**
 * Drop the ANCESTOR measure/arrange cache entries after a confirmed full
 * Measure() miss on this view.
 *
 * Why it is needed: a completed Measure() republishes this view's measured
 * slot UNCONDITIONALLY (see the "RESULT is published unconditionally" block in
 * Measure()), and every ancestor consumes that stored slot while arranging
 * (ArrangeDefault reads childImpl.GetMeasuredSize(), as do all five layout
 * managers). No producer on the MEASURE side reads a stored slot -- each
 * consumes the value Measure() returns -- so an ancestor's measured result is a
 * deterministic function of its own constraint, and re-running it reproduces
 * the same value. What is NOT reproducible is the slot: if an ancestor serves a
 * measure cache HIT it never re-measures this view, and then arranges it from
 * whatever the out-of-band Measure() left behind. Invalidating only the
 * ancestor ARRANGE cache would not help; the arrange would re-run and re-read
 * the same corrupted slot.
 *
 * This is therefore a CACHE-ONLY invalidation: it clears cache-valid bits and
 * nothing else. It deliberately does NOT touch mMeasureDirty / mArrangeDirty,
 * does not call InvalidateMeasure()/InvalidateArrange(), and does not
 * RegisterWithLayoutController(), so it cannot schedule a layout pass and
 * therefore cannot spin. It also does not touch mMeasurePassPoisoned /
 * mArrangePassPoisoned (which would trip the one-shot follow-up registration at
 * the end of a pass), mEffectiveScaleValid, or mEffectiveScale.
 *
 * Ownership is tested two ways, and the ascent stops at whichever applies
 * first: an explicit owner scope (LayoutDependency::Top(), pushed around every
 * arrange-time re-measure and around the RecyclerView/ItemsLayouter boundary),
 * plus the (a) measure-in-progress bit, which covers the plain top-down measure
 * recursion -- that recursion pushes no scope, so the bit is its only stop.
 * Iterative, never recursive; the actor tree is finite and acyclic and each
 * node is visited at most once, so this is O(depth) with no re-entry.
 */
void ViewDataImpl::InvalidateAncestorLayoutCachesForMeasureMiss()
{
  // Self is a standalone view: it is excluded from every ancestor's
  // OnMeasure/OnArrange ACCUMULATION (MeasureDefault and ArrangeDefault both skip
  // standalone children), so re-measuring it changes no ancestor's measured value
  // and its ancestors need no invalidation from here. The boundary stop in
  // InvalidateMeasure() / InvalidateArrange() is analogous, though those also do
  // transition / controller-registration work this cache-only walk omits.
  //
  // COMPLETE, not a partial stop. The one ancestor that does consume this view's
  // stored slot is ArrangeStandaloneChild(), and it does not depend on an ancestor
  // cache clear to be correct: every placement re-measures this view at its derived
  // standalone constraint (Internal::DeriveStandaloneMeasureConstraint) before
  // deriving the slot, so a slot left behind by an out-of-band Measure() is
  // overwritten by the very next placement. That placement sits on the ARRANGE side,
  // where it is reached even on a pass whose parent measure cache hits and
  // MeasureStandaloneChildren never runs -- exactly the case an ancestor cache clear
  // could not have fixed here anyway. The arrange cache-HIT path does not open a hole
  // in this: the measure publish marks the slot unconsumed (mMeasuredSlotUnconsumed)
  // and the parent's hit predicate tests !HasUnconsumedStandaloneChild(), so a parent
  // holding such a child always misses and always reaches ArrangeStandaloneChildren.
  if(IntegrationView::IsLayoutModeStandalone(mViewImpl))
  {
    return;
  }

  // (c) The explicit owner boundary. A producer that deliberately issues a
  // Measure() on a descendant while running its own pass pushes an owner frame
  // around exactly that call (LayoutDependency::ArrangeOwnedMeasureScope /
  // RecyclerLayoutOwnerScope), so it already accounts for the result and needs
  // no invalidation -- and neither does anything above it.
  //
  // Only the INNERMOST frame is consulted: every nested owner pushes its own
  // frame, and a producer only ever owns the measurements it issues directly, so
  // an enclosing frame can never be the right stop for a measurement issued
  // under an inner one. A null frame (or a null owner in it) simply means "no
  // owner", which leaves the other stops to do their work.
  const LayoutDependency::Frame* const frame = LayoutDependency::Top();
  const ViewImpl* const                owner = frame ? frame->owner : nullptr;

  // Only the DIRECT parent can be the owner of an arrange-time re-measure (every
  // owned arrange site re-measures one of its own children), which is what makes
  // the safety-net stop below precise: it fires for the re-measuring parent but not
  // for a distant arrange-in-progress ancestor (that distant node is the Δ1 case,
  // and must be cleared).
  bool isDirectParent = true;

  // GetParentView() DownCasts the actor parent, which also covers Ui::Layout
  // (Layout derives from View). A non-View parent (e.g. the window's root
  // layer) yields an empty handle and ends the ascent.
  Ui::View node = GetParentView();
  while(node)
  {
    ViewImpl&     nodeImpl = GetImpl(node);
    ViewDataImpl& nodeData = ViewDataImpl::Get(nodeImpl);

    // The owner test precedes (a), the safety-net stop and the clears on purpose:
    // the explicit owner must never be cleared. It is load-bearing for the RECYCLER
    // scope, whose owner (the recycler) is NOT arrange-in-progress and so would not
    // be caught by the direct-parent safety-net stop below.
    if(&nodeImpl == owner)
    {
      break;
    }

    // (a) The ancestor is running its own MEASURE pass, so it owns this
    // measurement -- typically this Measure() is a step of that pass's own
    // top-down recursion, and the ancestor's conditional publish decides its own
    // cache when its pass ends. Stop here.
    //
    // This stop stays load-bearing even now that owner scopes exist: the plain
    // top-down measure recursion pushes NO scope (a parent measuring its own
    // children inside OnMeasure is not an out-of-band measure), so removing this
    // would strand every node of every ordinary measure pass.
    //
    // Read no more into it than "the owner is mid-measure": an ancestor that has
    // ALREADY finished an earlier sibling has published that sibling's subtree,
    // so this stop does not cover a producer that reaches out of its own subtree
    // to measure such a node. No first-party code does that (producers measure
    // only their own direct children).
    if(nodeData.mMeasureInProgress)
    {
      break;
    }

    // Safety net for arrange-time re-measures. An ARRANGING DIRECT parent owns the
    // re-measure of its own child whether or not it pushed an ArrangeOwnedMeasureScope,
    // so the walk stops here exactly as it stops at an explicit owner. First-party
    // arrange sites also push a scope (the owner break above fires first for them);
    // this stop is what protects THIRD-PARTY LayoutManager / View subclasses, which
    // cannot push a scope because the scope header is internal -- they get the same
    // protection with no opt-in. Kept DIRECT-parent-only on purpose: a DISTANT
    // arrange-in-progress ancestor is the legitimate out-of-band case this walk exists
    // to clear (Δ1), so it must fall through to the clears below rather than stop here.
    //
    // A REPLAYING parent is excluded: a cache-hit replay runs no producer and issues no
    // Measure(), so it can never be the owner of one. Its own subtree gate has already
    // certified the descendants, and the cache-clear below is what retracts that
    // certification when an unowned measure rewrites a slot underneath it.
    if(isDirectParent && nodeData.mArrangeInProgress && !nodeData.mArrangeReplayInProgress)
    {
      break;
    }
    isDirectParent = false;

    nodeData.DropMeasureCacheEntry();
    nodeData.DropArrangeCacheEntry();

    // The ancestor is mid-ARRANGE and unowned, so it has already consumed this
    // view's previous slot: the cache clear just above must survive to the end of
    // that pass instead of being overwritten by its own publish. Declining the
    // publish is all that is needed -- this is a cache-only invalidation, so it
    // must not poison the pass and must not register a follow-up layout.
    //
    // ...and a REPLAYING ancestor has no publish to block: the replay leaves
    // mArrangeCacheValid exactly as it found it. Setting the bit there would latch a
    // block that only the NEXT real ArrangePassGuard entry clears, silently declining
    // that unrelated pass's publish.
    if(nodeData.mArrangeInProgress && !nodeData.mArrangeReplayInProgress)
    {
      nodeData.BlockArrangeCachePublishDuringPass();
    }

    // The ancestor is itself a standalone view: its measured size does not feed
    // its own parent's accumulation, so nothing ABOVE it can go stale because of
    // this view; stop. (Its cache was cleared just above; that clear is consumed by
    // its own parent's next MeasureStandaloneChildren, on that parent's measure MISS,
    // or by that parent's ArrangeStandaloneChild, which re-measures it at its derived
    // constraint on every placement -- see the self-standalone early return at the top
    // of this function.)
    if(IntegrationView::IsLayoutModeStandalone(nodeImpl))
    {
      break;
    }

    node = nodeData.GetParentView();
  }
}

/**
 * Drop the DIRECT PARENT's arrange cache entry before an UNOWNED arrange pass
 * rewrites this view's arrange records.
 *
 * Why it is needed: Arrange() publishes mArrangedBounds and (on a clean pass)
 * the arrange input key unconditionally, and an ancestor's cache HIT replays this
 * view FROM those records -- CanReplayArrangeSubtreeFromCache deliberately skips
 * the cache-KEY comparison for descendants on the premise that each descendant's
 * recorded slot is the one the ancestor's own producer chain handed it. A public
 * out-of-band Arrange() breaks that premise: after it, the parent's HIT would
 * keep replaying the foreign bounds while a forced MISS would re-run the
 * producer and restore the parent-derived slot -- the hit/miss divergence
 * View::Arrange()'s contract rules out. This is the arrange-side twin of
 * InvalidateAncestorLayoutCachesForMeasureMiss(), with two deliberate
 * asymmetries:
 *
 *  - ARRANGE caches only. An arrange rewrites no measured slot, so every
 *    ancestor's MEASURE entry stays exactly as reproducible as it was.
 *  - ONE node, not a chain. The measure hit predicate is node-local, so the
 *    measure walk must clear every level itself; the arrange hit gate is
 *    RECURSIVE (it re-tests mArrangeCacheValid at every descendant it would
 *    elide), so one cleared parent already refuses every ancestor's hit, and
 *    the misses that follow re-publish level by level.
 *
 * Cache-only, like the measure walk: no dirty, no poison, no registration --
 * this must never schedule (or spin) a layout pass. The next pass that reaches
 * the parent simply misses once and re-hands every child its parent-derived
 * slot, which is exactly the pre-cache behaviour.
 */
void ViewDataImpl::InvalidateParentArrangeCacheForOutOfBandArrange(bool frameworkLayoutRootPass)
{
  // A standalone view is its own layout root, but that alone does NOT make every
  // Arrange() owned: an application can call the public View::Arrange() with
  // arbitrary bounds, and the parent's next MISS would replace them with the slot
  // ArrangeStandaloneChild derives. Only LayoutController's root entry point proves
  // that this pass used the framework derivation.
  //
  // And that derivation agreeing with the parent's is a CALL-GRAPH fact rather than a
  // coincidence of two hand-written expressions: ProcessLayoutRoot and
  // ArrangeStandaloneChild both measure the view at
  // Internal::DeriveStandaloneMeasureConstraint() and both end on
  // Internal::DeriveStandaloneRootBounds(), fed from the same parent LAYOUT TARGET (the
  // bounds the parent was last arranged at). Given the same snapshot, the same parent
  // target and the same window, the framework root pass therefore hands the view exactly
  // the bounds the parent's next miss would. An application calling the public
  // View::Arrange() carries no such ownership, which is why the exemption is gated on
  // the root entry point and not on the layout mode alone.
  if(frameworkLayoutRootPass && IntegrationView::IsLayoutModeStandalone(mViewImpl))
  {
    return;
  }

  // Only a RECYCLER frame owns Arrange calls. An ARRANGE frame is deliberately a
  // Measure-only scope (ArrangeOwnedMeasureScope): treating its mere presence as
  // arrange ownership would let a nested, unrelated public Arrange() retain a stale
  // parent entry.
  const LayoutDependency::Frame* const frame = LayoutDependency::Top();
  if(frame != nullptr && frame->owner != nullptr && frame->kind == LayoutDependency::OwnerKind::RECYCLER)
  {
    return;
  }

  Ui::View parentView = GetParentView();
  if(!parentView)
  {
    return; // A layout root: there is no parent entry to go stale.
  }

  ViewDataImpl& parentData = ViewDataImpl::Get(GetImpl(parentView));

  // The direct parent is mid-arrange: this call came from its own producer
  // chain (the normal recursion, every layout manager, or a third-party
  // producer arranging its own child). Whatever a producer does inside its own
  // pass IS its output -- a re-run would reproduce it -- so the parent's
  // about-to-publish entry stays a faithful replay premise.
  //
  // A REPLAYING parent does NOT qualify. "Whatever a producer does inside its own pass IS
  // its output" is a statement about a producer; a replay runs none, so a foreign
  // Arrange() reaching a descendant mid-replay really does invalidate the premise the
  // replay is built on -- CanReplayArrangeSubtreeFromCache assumes every descendant's
  // recorded slot was written by THIS chain.
  if(parentData.mArrangeInProgress && !parentData.mArrangeReplayInProgress)
  {
    return;
  }

  parentData.DropArrangeCacheEntry();
}

MeasuredSize ViewDataImpl::Measure(float visualW, float visualH)
{
  // The mode-less entry (ViewImpl::Measure, hence every application call, custom producer and
  // component internal). The derivation reproduces the modes the parent's layout passes this
  // view in its last call of a pass, so an application call after the pass keys on the same
  // entry. No first-party layout path comes through here: they all call the mode-carrying
  // overload with explicit modes.
  const MeasureModes modes = DeriveMeasureModes();
  return Measure(visualW, visualH, modes.width, modes.height, MeasureModeCheck::NONE);
}

MeasuredSize ViewDataImpl::Measure(float visualW, float visualH, MeasureMode modeWidth, MeasureMode modeHeight, MeasureModeCheck check)
{
  // Same-view re-entrancy is guarded in RELEASE, not just DEBUG: Measure() is
  // reachable from untrusted customization (MeasureCallback / OnMeasure /
  // LayoutManager) and from the public, nestable LayoutController::ProcessLayouts(),
  // so an app can re-enter a view that is mid-pass. Running the producer again
  // here would recurse without bound and would let the inner pass publish a
  // result the outer pass then overwrites. Instead: poison the outer pass (so it
  // cannot serve a cache hit afterwards) and hand back the last COMPLETED result.
  // This check precedes the actor read and the cache-hit test on purpose - a hit
  // served to a re-entrant call would hide the poison.
  if(mMeasureInProgress)
  {
    mMeasurePassPoisoned = true;
    DALI_LOG_ERROR("Re-entrant Measure() on the same View; returning last completed result\n");
    return mMeasuredSize; // {0,0} until a pass completes
  }

  float s = GetEffectiveLayoutScale();

  // Push effective scale to the actor animatable property: visual shaders read it as the uniform
  // viewEffectiveScale, and the RELATIVE branches of the borderline and inner-shadow corner-radius
  // constraints read it as a source.
  //
  // GATED by mEffectiveScaleActorSynced, the sync bit for that ACTOR-side copy --
  // the second half of the pair whose first half, mEffectiveScaleValid, is the sync
  // bit for mEffectiveScale itself. While the bit is true the property is known to
  // hold `s`, so the read-back below is skipped. That read sits ABOVE the cache-hit
  // test (it has to: `s` is an input to the KEY computed just after it), so before
  // the gate it ran on every HIT as well -- the one actor property access left on
  // the settled measure path.
  //
  // The gate is BEHAVIOUR-NEUTRAL rather than merely cheaper, because every way the
  // property can stop matching `s` from the event side clears the bit:
  //   - the cached scale moving: DropCachedEffectiveScale() clears BOTH bits in one
  //     breath, which is also why this bit stores no value of its own. Every
  //     on-scene scale-context change routes through it (InvalidateMeasure,
  //     ResetSubtreeScaleAndLayoutCaches), so the same subtree-wide invalidation
  //     the arrange cache relies on for Corollary C covers this bit too.
  //   - anyone writing the property: it is a REGISTERED animatable property with a
  //     set function (ANIMATABLE_PROPERTY_7 at the top of this file), so every
  //     event-side write -- the push below included -- is routed by dali-core
  //     through ViewDataImpl::SetProperty, which clears the bit. An external clobber
  //     is therefore still corrected by the very next Measure(), cache HIT or MISS,
  //     exactly as it was before the gate.
  // The bit is set AFTER the write for precisely that reason: the push re-enters
  // ViewDataImpl::SetProperty and clears it first.
  //
  // Known gap, deliberately left open: an Animation targeting this property updates
  // the event-side cached value through Object::NotifyPropertyAnimation, which does
  // NOT run the registered setter, so the bit survives. Animating a framework-owned
  // property was never supported (the push below has always fought it).
  //
  // Off scene the first bullet does not hold: a view that is not on a scene is in no
  // registered layout root, so SetUiScale() and SetScalable() move `s` without any drop.
  // GetEffectiveLayoutScale() memoizes nothing there -- mEffectiveScaleValid is set on
  // scene only -- so the gate also opens while that bit is false: off scene every Measure()
  // reads the property back and writes it only on a mismatch, whatever
  // mEffectiveScaleActorSynced says. On scene the GetEffectiveLayoutScale() above has just
  // set the bit, so the extra term is one bit test that never opens the gate.
  if(!mEffectiveScaleActorSynced || !mEffectiveScaleValid)
  {
    // Read back the current actor property value to skip redundant scene-graph writes.
    // This also naturally corrects any value set externally on EFFECTIVE_SCALE.
    if(!Dali::Equals(s, mViewImpl.Self().GetProperty<float>(Internal::VIEW_EFFECTIVE_SCALE_PROPERTY_INDEX)))
    {
      // SetProperty triggers ViewDataImpl::SetProperty(VIEW_EFFECTIVE_SCALE_PROPERTY_INDEX), which:
      //   - re-runs the decoration constraints that read the scale, and
      //   - calls SizeOrUiScaleChanged(): the fitting mode is applied again and the render effects are refreshed.
      mViewImpl.Self().SetProperty(Internal::VIEW_EFFECTIVE_SCALE_PROPERTY_INDEX, s);
    }
    mEffectiveScaleActorSynced = true;
  }

  // The measure modes are KEY terms like the constraint. Canonicalised first, so an explicit
  // call and a derived one agree: an explicitly sized axis resolves to its requested size in
  // every first-party producer whatever the mode, and EXACTLY needs a size the view can be laid
  // out at (an unbounded budget is demoted to AT_MOST).
  const MeasureModes modes = NormaliseMeasureModes(visualW, visualH, modeWidth, modeHeight);

  // Ensure constraints respect this view's min/max bounds so that
  // OnMeasure (and therefore child measurements) see the effective
  // available space. Without this, children would be measured against
  // the original (smaller) constraint, then ApplyConstraints would
  // enlarge the result — leaving children incorrectly sized.
  // Every mode, EXACTLY included: the view is laid out at its slot clamped by the same
  // bounds (ArrangeImpl), so its content is measured for that clamped size.
  // NormaliseMeasureConstraint is THE expression; CanSkipArrangeRemeasure keys on the very
  // same function.
  const float effNatW = NormaliseMeasureConstraint(visualW, s, true);
  const float effNatH = NormaliseMeasureConstraint(visualH, s, false);

#if defined(DEBUG_ENABLED)
  if(check == MeasureModeCheck::MATCHES_DERIVATION)
  {
    // The derivation is normalised with the same numbers, so an EXACTLY that the numbers
    // cannot carry (an unbounded budget) falls back identically on both sides.
    const MeasureModes derived = DeriveMeasureModes();
    DALI_ASSERT_DEBUG(NormaliseMeasureModes(visualW, visualH, derived.width, derived.height) == modes &&
                      "A first-party parent passed measure modes its derivation does not produce");
  }
#endif

  // The effective scale is a KEY term here, where the ARRANGE cache instead relies on
  // invalidation plus a DEBUG assert (Corollary C). The asymmetry is deliberate:
  //
  //  - As a KEY, a missed invalidation degrades to a MISS -- one recomputed
  //    measurement -- and can never produce a measured size computed for a different
  //    scale. That is the same reasoning mLastArrangeDirection applies to
  //    arrange x direction, and `s` is already in hand here (it is read above the
  //    predicate because the constraint normalisation needs it), so the term costs one
  //    float compare and no extra property access.
  //  - On scene this term cannot fire under the current invariant: every path that moves
  //    the cached scale pairs DropCachedEffectiveScale() with InvalidateLayoutCaches(),
  //    which clears mMeasureCacheValid first. There it is defence in depth, and it exists
  //    so that a future unpaired caller degrades to a miss instead of serving a result
  //    produced at the old scale. Off scene it is the mechanism: no invalidation reaches a
  //    view in no registered layout root when SetUiScale() or SetScalable() move its
  //    scale, and the scale recomputed above (nothing is memoized off scene) misses this
  //    key instead. That covers the view's OWN scale only, so a container whose own term a
  //    DISABLED policy fixes cannot rely on it off scene -- see the last term below.
  //
  // Compared EXACTLY rather than with FloatEqual: this is a copy of the very
  // computation the producer was run under, with no arithmetic in between, so an
  // epsilon compare would only widen the key -- it would let a sub-epsilon scale change
  // serve a result computed for a different producer input. The constraint terms below
  // do need the tolerance: they arrive through a /s normalisation and a min/max clamp.
  // NaN (the constructed value) equals nothing, so the never-measured state fails safe.
  //
  // Cost order: after the three bit tests, which are cheaper and reject more often;
  // before the FloatEqual calls, which are not.
  //
  // The width term is a plain FloatEqual: the published key is the clamped
  // effective natural constraint, which min/max clamping (both validated non-negative)
  // keeps >= 0, and the NaN the constructor plants is unreachable behind
  // mMeasureCacheValid. The old `>= 0.0f` pre-test could therefore never reject anything
  // FloatEqual would have accepted.
  //
  // The two mode terms are exact compares of 2-bit copies (no arithmetic), right after the
  // three bit tests. Every mode keys on the min/max-clamped constraint
  // (NormaliseMeasureConstraint): two exact sizes that clamp to the same value share the entry,
  // which is sound because the producer ran at that value and the report is the same clamp of
  // either.
  //
  // The LAST term is the off-scene rule for a view WITH View children. Off a scene the window
  // term of every view is 1.0f (no Window resolves for it), so every effective scale is either
  // the UI term, G = IsScalable() ? GetUiScale() : 1.0f, or the 1.0f a DISABLED policy fixes;
  // and G is the only input that moves without an invalidation reaching a view in no registered
  // layout root (a policy change or a reparent resets and invalidates the subtree). A view whose
  // own term is G keys on G, so any change of G is a miss through the scale key above, and while
  // G is unchanged no view's scale has moved. A view whose own term is fixed keys on 1.0f
  // whatever G does, while a descendant whose term is G -- a UiScalePolicy::ENABLED view under
  // it -- moves with G. So off a scene such a container never serves its entry and re-runs its
  // producer, whose child Measure() calls decide on their own keys. SystemScaleTermIsConstant()
  // names it from the policies; whether such a descendant exists is not looked for, which would
  // take a subtree walk. A childless view depends on no other view's scale, so its own key is
  // enough; children added through Integration::View::AddActorChild() are not in mChildren and
  // take no part in this view's layout. Cost: the policy walk runs only off scene, only for a
  // view with View children and only when every other term has matched, and it stops at the
  // first non-INHERIT policy or at the root. On a scene the term is one bit test that is always
  // true when it is reached: the GetEffectiveLayoutScale() above has just set
  // mEffectiveScaleValid, and every path that can clear it before this point (a callback run
  // by the property push above, a removal from the scene) drops mMeasureCacheValid with it --
  // each caller of DropCachedEffectiveScale() pairs it with InvalidateLayoutCaches() -- so the
  // first term has already failed. Last, so a miss never pays it.
  if(mMeasureCacheValid && !mMeasureDirty && !mMeasurePassPoisoned &&
     mMeasureModeWidth == modes.width && mMeasureModeHeight == modes.height &&
     mMeasureKeyOrPropagation.scaleKey == s &&
     FloatEqual(mLastMeasureConstraint.width, effNatW) &&
     FloatEqual(mLastMeasureConstraint.height, effNatH) &&
     (mEffectiveScaleValid || mChildren.Empty() || !SystemScaleTermIsConstant(*this)))
  {
    return mMeasuredSize;
  }

  // Miss: open the measure transaction. The guard owns mMeasureInProgress /
  // mMeasurePassPoisoned / mMeasureCacheValid for this scope; leaving it with
  // mMeasureCacheValid still false (no publish reached) makes the next Measure
  // miss and recompute.
  MeasurePassGuard pass(*this);

  // The modes of THIS call, written before the ancestor walk and the producer: a first-party
  // producer reads them through GetMeasureModes() (whether its own extent is determined), and they
  // double as the KEY the publish below makes valid. A same-view re-entrant call returned above
  // and never reaches this write, so it cannot disturb the modes the outer producer is reading.
  mMeasureModeWidth  = modes.width;
  mMeasureModeHeight = modes.height;

  // This pass will rewrite the measured slot that every ancestor arranges from,
  // so any ancestor cache entry that was produced against the previous slot has
  // to stop being servable. Runs only on a confirmed full miss (after the
  // re-entrancy return and after the cache-hit return) and only once the guard
  // is open, so an ancestor that owns this measurement is recognised by its own
  // in-progress flag and the walk stops there.
  InvalidateAncestorLayoutCachesForMeasureMiss();

  // OnMeasure receives and returns visual (scale-applied) sizes, consistent with OnArrange.
  float        effVisW = (effNatW >= 0.f) ? effNatW * s : effNatW;
  float        effVisH = (effNatH >= 0.f) ? effNatH * s : effNatH;
  MeasuredSize visual;
  if(auto* callback = GetMeasureCallback())
  {
    Ui::View view = Ui::View::DownCast(mViewImpl.Self());
    visual        = callback->Invoke(view, effVisW, effVisH);
  }
  else if(auto* manager = mViewImpl.GetLayoutManager())
  {
    visual = DispatchMeasureWithLayoutManager(manager, effVisW, effVisH);
  }
  else
  {
    visual = mViewImpl.OnMeasure(effVisW, effVisH);
  }
  visual = ApplyConstraints(visual);

  // An EXACTLY axis reports the size its parent assigned, clamped by this view's own minimum/maximum
  // with ApplyConstraints (minimum first, then maximum: max wins) -- the very clamp ArrangeImpl applies
  // to the slot (ClampToOwnSizeBounds), so the measured size is the size the view is laid out at,
  // whatever the producer returned. AT_MOST / UNSPECIFIED keep the producer's report (MATCH_PARENT:
  // the minimum).
  if(modes.width == MeasureMode::EXACTLY || modes.height == MeasureMode::EXACTLY)
  {
    const MeasuredSize assigned = ApplyConstraints(MeasuredSize(visualW, visualH));
    if(modes.width == MeasureMode::EXACTLY)
    {
      visual.width = assigned.width;
    }
    if(modes.height == MeasureMode::EXACTLY)
    {
      visual.height = assigned.height;
    }
  }

  // The RESULT is published unconditionally: mMeasuredSize is "the last
  // completed measurement" and is read outside the cache path (GetMeasuredSize(),
  // and every layout manager placing a non-MATCH_PARENT child during Arrange),
  // so it must reflect the work this pass just did regardless of cache state.
  mMeasuredSize.width  = visual.width;
  mMeasuredSize.height = visual.height;

  // The freshly written slot has not been consumed by this view's parent yet.
  // Set unconditionally, exactly like the publish above: only
  // HasUnconsumedStandaloneChild() reads it, and only for standalone children, and
  // testing the layout mode here would cost more than the store it would save.
  mMeasuredSlotUnconsumed = true;

  // The cache KEY is published CONDITIONALLY. mMeasureDirty was consumed at pass
  // entry, so seeing it true here means an InvalidateMeasure() arrived while the
  // producer was running: the value just computed is already known to be stale,
  // and caching it would pin it until some later, unrelated invalidation. Same
  // for a poisoned pass (re-entrancy / scale-context reset). Declining to
  // publish leaves mMeasureCacheValid false, so the next Measure() misses and
  // recomputes with the new state.
  if(!mMeasureDirty && !mMeasurePassPoisoned)
  {
    mLastMeasureConstraint.width      = effNatW;
    mLastMeasureConstraint.height     = effNatH;
    mMeasureKeyOrPropagation.scaleKey = s;
    mMeasureCacheValid                = true;
  }
  else if(mMeasurePassPoisoned && !mMeasureDirty)
  {
    // Pure poison: the pass was invalidated by something that did not go
    // through InvalidateMeasure() on this view (re-entrancy, scale-context
    // reset), so nothing propagated to the layout root or registered a
    // follow-up. Schedule exactly one. A declarative mid-pass re-dirty
    // (mMeasureDirty true) already propagated and registered inside
    // InvalidateMeasure(), so it must NOT be registered a second time here.
    //
    // Caveat: a producer that re-enters its own on-scene Measure() on every
    // pass turns this one-shot follow-up into a per-frame layout loop. As with
    // the LayoutFinished-slot re-invalidation case (see LayoutController), this
    // app-level non-convergence is deliberately not capped here; the re-entry is
    // logged above on every occurrence. No first-party producer does this.
    InvalidateMeasure();
  }

  // Ensure standalone children are measured even when OnMeasure (e.g. in
  // leaf views like Label) does not iterate children. The extent handed down is
  // this view's PROVISIONAL size: its own requested size when it has one, clamped
  // by its own min/max exactly as ApplyConstraints clamps the size it reports,
  // otherwise the incoming constraint after the same clamp. That is the source a
  // DEFAULT child's content constraint uses (an explicit requested size outranks
  // the incoming constraint, see MeasureDefault / DispatchMeasureWithLayoutManager),
  // with no padding subtracted because a standalone child ignores it. Only a
  // child's MATCH_PARENT axes -- and the WRAP_CONTENT axes of a child in no window --
  // read it; a WRAP_CONTENT axis is otherwise bounded by the window and an explicit
  // size is measured as is (Internal::DeriveStandaloneMeasureConstraint), and the
  // placement re-derives the MATCH_PARENT axes from the final size.
  const float standaloneExtentW = (mRequestedWidth >= 0.0f) ? std::min(std::max(mRequestedWidth, GetMinimumWidth()), GetMaximumWidth()) * s : effVisW;
  const float standaloneExtentH = (mRequestedHeight >= 0.0f) ? std::min(std::max(mRequestedHeight, GetMinimumHeight()), GetMaximumHeight()) * s : effVisH;
  MeasureStandaloneChildren(standaloneExtentW, standaloneExtentH);

  return mMeasuredSize;
}

bool ViewDataImpl::HasUnconsumedStandaloneChild() const
{
  // Const iteration: this is a pure query on the arrange cache-hit path and must
  // not touch any child state. Dali::Vector<View>::ConstIterator yields a
  // const View&, which resolves to the const GetImpl / const ViewDataImpl::Get
  // overloads, so constness is carried all the way to the two reads below.
  for(Dali::Vector<View>::ConstIterator it = mChildren.Begin(), end = mChildren.End(); it != end; ++it)
  {
    const ViewImpl&     childImpl = GetImpl(*it);
    const ViewDataImpl& childData = ViewDataImpl::Get(childImpl);

    // Selective term first. mMeasuredSlotUnconsumed is set unconditionally at every
    // measure publish and cleared only by the parent's own MeasureStandaloneChildren
    // / ArrangeStandaloneChildren, both of which skip non-standalone children -- so
    // it is TRUE for every regular child in the steady state and rejects nothing.
    // IsLayoutModeStandalone is the term that actually decides, so it runs first and
    // the bit only qualifies the few standalone children. Both operands are
    // side-effect-free reads, so the order is a pure cost choice.
    if(IntegrationView::IsLayoutModeStandalone(childImpl) && childData.mMeasuredSlotUnconsumed)
    {
      return true;
    }
  }
  return false;
}

bool ViewDataImpl::CanServeArrangeFromCache(const LayoutRect& bounds) const
{
  // The NODE-LOCAL half of the arrange cache-HIT predicate; see the term list in
  // Arrange(), which is the only caller that supplies a candidate `bounds`. Factored
  // out so the subtree gate below can re-state the same terms for a descendant
  // without duplicating them, and so the one line a future increment might edit is
  // in one place.
  //
  // Cost-ordered, and HasUnconsumedStandaloneChild() is deliberately LAST: it is the
  // only O(direct children) term here, every other one being a bit test, a four-float
  // compare or a single cached-member read on the actor. Every cheaper term therefore
  // gets its chance to reject before the scan runs.
  return mArrangeCacheValid &&
         !mArrangeProducerAlways &&
         !mArrangeDirty &&
         !mArrangePassPoisoned &&
         !mArrangeCacheBlockedDuringPass &&
         SameLayoutRect(mArrangeKeyOrPropagation.inputKey, bounds) &&
         mLastArrangeDirection == mViewImpl.Self().GetEffectiveLayoutDirection() &&
         !HasUnconsumedStandaloneChild();
}

bool ViewDataImpl::CanReplayArrangeSubtreeFromCache() const
{
  // Read-only, and it visits exactly the nodes ReplayArrangeSubtreeFromCache would:
  // the two walks must agree, or the gate would clear a node the replay then writes
  // (or refuse on a node the replay never touches).
  for(Dali::Vector<View>::ConstIterator it = mChildren.Begin(), end = mChildren.End(); it != end; ++it)
  {
    const ViewImpl&     childImpl = GetImpl(*it);
    const ViewDataImpl& childData = ViewDataImpl::Get(childImpl);

    // Not arranged by this view's producer in the pass that published the entry, so
    // the replay does not touch it and it constrains nothing. This is the shape of a
    // Label's children: LabelImpl::OnArrange returns its bounds and never delegates,
    // so its children hold no arrange result and a MISS leaves them alone too.
    //
    // This is sound only because no child can JOIN the set after the entry was
    // published: adding a contributing child invalidates this view's measure, and
    // adding a standalone child invalidates this view's arrange (OnChildAdded). So a
    // live entry implies the child set is the one the producer last arranged.
    if(!childData.mArrangeResultAvailable)
    {
      continue;
    }

    // The node-local terms of CanServeArrangeFromCache, minus two:
    //
    //  - the cache KEY (SameLayoutRect). A descendant has no candidate `bounds` to
    //    key against, and it does not need one: with this view's own key matched and
    //    its producer ArrangePolicy::IF_CHANGED, the producer would hand each child the same slot it
    //    handed it last time -- the slot that child recorded as its arrange input key and
    //    resolved into the mArrangedBounds the replay is about to apply. The key
    //    match is implied by the parent's key match plus policy, which is why policy
    //    is required at every node and not only at the top.
    //
    //    That "recorded by THIS chain's producers" premise is ENFORCED, not
    //    assumed: an unowned out-of-band Arrange() on any descendant rewrites
    //    those records and, in the same breath, retracts its direct parent's
    //    entry (InvalidateParentArrangeCacheForOutOfBandArrange) -- which this
    //    recursive walk then sees as an invalid node and refuses the whole hit.
    //    So a hit can never replay a record this chain did not write.
    //  - mChildren.Empty(), which is what this increment removes.
    //
    // !mArrangeProducerAlways is the term that carries the implication above.
    // mArrangeCacheValid is what catches a STANDALONE descendant whose invalidation
    // stopped at its own boundary and never reached this view; the dirty / poison /
    // blocked bits beside it are defence in depth in exactly the sense the node-local
    // list describes -- every writer that raises one clears mArrangeCacheValid in the
    // same breath, so they are implied today and are tested so that the hit stays
    // correct if that pairing is ever broken.
    // !HasUnconsumedStandaloneChild() is I4 restored for descendants: it is
    // O(direct children), so only a per-node evaluation covers a subtree. It is the
    // one term here that decides on its own -- a standalone view is its own layout
    // root, so it can end a pass with a live entry AND a slot its parent has not
    // consumed.
    // The direction read is Actor::GetEffectiveLayoutDirection() on the child's own
    // actor -- the single resolved-direction read the framework uses everywhere.
    //
    // Ordered as in CanServeArrangeFromCache, and for the same reason: the
    // O(direct children) scan goes last so every bit test gets to reject first.
    if(!(childData.mArrangeCacheValid &&
         !childData.mArrangeProducerAlways &&
         !childData.mArrangeDirty &&
         !childData.mArrangePassPoisoned &&
         !childData.mArrangeCacheBlockedDuringPass &&
         childData.mLastArrangeDirection == childData.mViewImpl.Self().GetEffectiveLayoutDirection() &&
         !childData.HasUnconsumedStandaloneChild()))
    {
      return false;
    }

    if(!childData.CanReplayArrangeSubtreeFromCache())
    {
      return false;
    }
  }

  return true;
}

void ViewDataImpl::ReplayArrangeSubtreeFromCache(bool mirrorUnderParentRtl, float parentArrangedWidth)
{
  // Corollary C, checked live and per node: a valid arrange cache implies a valid
  // cached effective scale, because every scale-context reset clears both for the WHOLE
  // subtree (ResetSubtreeScaleAndLayoutCaches) -- a scale root leaving the scene included --
  // and an off-scene pass never publishes (the bit is set on scene only). The replay skips the
  // GetEffectiveLayoutScale() the MISS path performs at every level, so this assert is
  // what makes the reliance visible. DEBUG-only, like every other first-party layout
  // invariant on this hot path. It runs BEFORE the node scope below on purpose: it
  // reads nothing the scope owns, and throwing out of it leaves no flag to restore.
  DALI_ASSERT_DEBUG(mEffectiveScaleValid);

  // A valid cache is published only at the end of a pass that also published
  // mArrangedBounds, so a result must exist to serve. For a descendant this is the
  // gate's own filter, restated as an invariant.
  DALI_ASSERT_DEBUG(mArrangeResultAvailable);

  // Open this node's slice of the replay transaction BEFORE the first actor write. Every
  // write below can reach application code through OnPropertySet / PropertySetSignal, and
  // this is what makes that code see the same same-view re-entrancy guard a producer pass
  // would give it. Scoped to the end of the function so it also covers the recursion and
  // the LayoutFinished registration; unwound by RAII, so a DEBUG assert thrown deeper in
  // the subtree restores every level on the way out.
  ReplayNodeScope node(*this);

  // Snapshot before applying: ApplySelfBoundsIfChanged takes its argument by const
  // reference, so passing mArrangedBounds directly would hand it an alias of the very
  // member it reconciles against. The copy is also what keeps mArrangedBounds LOGICAL
  // while the value applied below may be its physical resolution.
  const LayoutRect cached = mArrangedBounds;

  // 1. Self reconciliation -- the SAME call the MISS path ends on, and the ONE actor
  //    write this node performs. NOT skippable: it is an UNCONDITIONAL per-pass
  //    reconciliation, not a one-time apply, and it is what restores geometry clobbered
  //    outside layout (Extension::SetPositionX, a transition frame). Its exact `!=` write
  //    suppression makes the settled case free -- four property reads and no scene-graph
  //    write -- and that is now true for a right-to-left subtree too, because the mirror
  //    is folded in here instead of being re-applied afterwards by the parent.
  //
  //    mArrangedBounds itself stays LOGICAL (invariant: the arranged rect and Arrange()'s
  //    return value are parent-local logical, and the transition dispatcher's
  //    VisualBoundsOf re-derives the physical x from it through the same MirrorX). Only
  //    `applied` carries the physical x, and only as far as the actor.
  //
  //    The MISS path also applies the INPUT bounds provisionally before running the
  //    producer. That write is observable only to the producer, which is elided, so
  //    the single apply of the final bounds is equivalent.
  LayoutRect applied = cached;
  if(mirrorUnderParentRtl)
  {
    applied.x = MirrorX(parentArrangedWidth, cached.x, cached.width);
  }
  ApplySelfBoundsIfChanged(applied);

  // 2. Descendants, in mChildren order -- the order ArrangeDefault's snapshot preserves,
  //    and the order every layout manager iterates.
  //
  //    A SNAPSHOT, like every other child traversal in this file. The apply above is an
  //    actor property write, which reaches OnPropertySet and a synchronous
  //    PropertySetSignal emit and hence application code that may unparent a child --
  //    dali-core erases from its container BEFORE notifying (ActorParentImpl::Remove), so
  //    an index loop that re-read Count() would shift every following sibling down by one
  //    and silently skip the last one. The snapshot also keeps each child alive across the
  //    recursive call. Guarded by Empty() so a leaf, which is the common hit shape, pays
  //    no allocation.
  //
  //    A child removed DURING the walk is still visited from the snapshot, exactly as
  //    ArrangeDefault's and ArrangeStandaloneChildren's snapshots visit theirs. A REPARENT
  //    is fully covered: OnChildAdded clears the moved child's mArrangeResultAvailable, so
  //    the test below skips it and no old-parent rect is applied under a new parent. A
  //    plain removal leaves one write on a detached actor, which its next add re-derives.
  //
  //    Standalone children are NOT filtered out of the walk: the MISS path reaches them
  //    through ArrangeStandaloneChildren -> ArrangeStandaloneChild -> childImpl.Arrange(),
  //    which likewise ends at the child's own mArrangedBounds. They are excluded only from
  //    the MIRROR, exactly as ApplyLayoutDirection excludes them.
  if(!mChildren.Empty())
  {
    // THIS node's own resolved direction decides the mirror for its direct children --
    // the same read, on the same actor, that ApplyLayoutDirection performs on the MISS
    // path. Read once per node rather than once per child.
    const bool selfIsRightToLeft =
      (mViewImpl.Self().GetEffectiveLayoutDirection() == Dali::LayoutDirection::RIGHT_TO_LEFT);

    std::vector<Ui::View> childSnapshot(mChildren.Begin(), mChildren.End());
    for(auto& childView : childSnapshot)
    {
      ViewImpl&     childImpl = GetImpl(childView);
      ViewDataImpl& childData = ViewDataImpl::Get(childImpl);

      // Not arranged by this view's producer in the pass that published the entry, so
      // there is no parent-owned logical result to re-apply and none to mirror. The MISS
      // path leaves such a child untouched for the same reason (ApplyLayoutDirection's
      // mArrangeResultAvailable skip).
      if(!childData.mArrangeResultAvailable)
      {
        continue;
      }

      // The MISS path's mirror-eligibility rule, evaluated by the parent because only the
      // parent knows the direction and the width it mirrors about.
      const bool mirrorChild =
        selfIsRightToLeft && !IntegrationView::IsLayoutModeStandalone(childImpl);

      childData.ReplayArrangeSubtreeFromCache(mirrorChild, cached.width);
    }
  }

  // Already true on any path that could reach a hit (the cache was published by a
  // completed pass, which sets this). Kept unconditional so the flag's meaning stays
  // "at least one arrange pass has completed", independent of hit/miss.
  mInitialLayoutDone = true;

  // LayoutFinished semantics are pass-based, not work-based: a subscriber is told its
  // view was arranged in this pass, and being replayed from cache IS an arrange of
  // that view. Emitting it per visited node is what keeps the controller's
  // arrangedViews set identical to the one a MISS would produce.
  if(HasLayoutFinishedSignalConnections())
  {
    LayoutController::NotifyViewArranged(&mViewImpl);
  }
}

LayoutRect ViewDataImpl::Arrange(const LayoutRect& bounds)
{
  return ArrangeImpl(bounds, false);
}

LayoutRect ViewDataImpl::ArrangeAsLayoutRoot(const LayoutRect& bounds)
{
  return ArrangeImpl(bounds, true);
}

LayoutRect ViewDataImpl::ArrangeImpl(const LayoutRect& bounds, bool frameworkLayoutRootPass)
{
  // Validate first-party layout invariants in DEBUG only: this runs on the
  // per-frame, per-view layout hot path (including deep child recursion), so a
  // release-active assert/throw here would turn a manager/measure glitch into an
  // app-terminating exception. The untrusted customization RETURN is still
  // guarded in release by ResolveReturnedBounds (log + fall back to input).
  DALI_ASSERT_DEBUG(IsValidLayoutRect(bounds));

  // Same-view re-entrancy is guarded in RELEASE, not just DEBUG (this used to be
  // a debug-only assertion, i.e. undefined behaviour in release). An arrange
  // customization can call Arrange() on its own view, directly or through the
  // public, nestable LayoutController::ProcessLayouts(). Re-running the producer
  // would recurse without bound and corrupt the outer pass's self geometry, so:
  // poison the outer pass and return the last COMPLETED bounds, falling back to
  // the caller's input while no pass has completed yet.
  if(mArrangeInProgress)
  {
    mArrangePassPoisoned = true;
    DALI_LOG_ERROR("Re-entrant Arrange() on the same View\n");
    return mArrangeResultAvailable ? mArrangedBounds : bounds;
  }

  // ---------------------------------------------------------------------------
  // Arrange cache HIT.
  //
  // Placed here, ABOVE ArrangePassGuard, for the same reason the measure hit sits
  // above MeasurePassGuard: the guard clears mArrangeCacheValid (and consumes
  // mArrangeDirty / the poison bits) at entry, so this is the last point at which
  // the previous pass's cache state can still be read. Constructing the guard and
  // then returning would also destroy the very cache entry being served.
  //
  // A HIT IS NOT A PRUNE. Skipping this view's producer also skips the child
  // recursion it would have driven, and that recursion does more than recompute:
  // every level ends in ApplySelfBoundsIfChanged, an UNCONDITIONAL per-pass
  // reconciliation that silently REPAIRS any external actor-geometry write below it
  // (the sanctioned Extension::SetPositionX escape hatch used by ScrollView /
  // RecyclerView, and the layout transition dispatcher). It also mirrors under RTL
  // and registers every arranged view for LayoutFinished. Dropping all of that for a
  // subtree would break the promise View::Arrange documents -- "the arranged geometry
  // is reconciled either way, so the outcome is the same" -- and the clobber channel
  // cannot be closed by bookkeeping, because Ui::View publicly derives from
  // Dali::Actor and any holder can write POSITION_X without going through
  // Extension::.
  //
  // So the hit REPLAYS the settled subtree from cache instead of pruning it:
  // ReplayArrangeSubtreeFromCache walks the same nodes the producer recursion would
  // have reached and performs, per node, exactly the observable work the MISS path
  // performs -- self reconciliation (with the right-to-left mirror folded into that
  // single apply), the LayoutFinished registration -- while eliding only the PRODUCER (and with it two
  // heap allocations, the producer dispatch, ResolveReturnedBounds and the publish
  // gate). What is skipped is recomputation; what is kept is every write and every
  // notification.
  //
  // Eliding a producer is result-identical to the miss it replaces only when its
  // result depends on the input bounds, effective layout direction, effective scale,
  // and state tracked by layout invalidation. The first two are cache-key terms, the
  // third is carried by Corollary C, and the fourth by mArrangeCacheValid.
  // ArrangePolicy::IF_CHANGED assumes that contract by default. A producer outside the
  // envelope -- one that reads ancestor/world geometry or pushes state outside the
  // actor tree -- must explicitly select ArrangePolicy::ALWAYS. See the term list.
  //
  // TWO GATES, in this order:
  //  1. CanServeArrangeFromCache(bounds) -- the NODE-LOCAL predicate below: may THIS
  //     view's producer be elided for THIS input?
  //  2. CanReplayArrangeSubtreeFromCache() -- the recursive SUBTREE gate: may every
  //     descendant the replay would touch have ITS producer elided too? It re-tests
  //     the same node-local terms (minus the key, which is implied -- see the
  //     function) at every node, so policy, dirtiness and the unconsumed-standalone
  //     correction are checked per node rather than only at the top. Skipped
  //     entirely for a childless view, which keeps a leaf's hit exactly as cheap as
  //     it was when the hit was childless-only.
  //
  // Validate-then-replay, not a fused bail-out walk: a walk that gave up half way
  // would already have written cached bounds into part of the subtree, and the MISS
  // that follows does not necessarily revisit every node it wrote (a Label's
  // children, for instance), so a partial replay would not be provably neutral. Two
  // phases keep "hit" atomic.
  //
  // Predicate terms, cost-ordered (cheapest / most selective first):
  //  - mArrangeCacheValid: the entry exists. Cleared by every layout invalidation
  //    and by a full Measure pass on this view, so it carries all the freshness the
  //    hit relies on for its own inputs.
  //  - !mArrangeProducerAlways: the active producer permits unchanged-result reuse.
  //    Producers that read untracked geometry or update an external surface use
  //    ArrangePolicy::ALWAYS and therefore reject this cache hit at every subtree level.
  //  - !mArrangeDirty / !mArrangePassPoisoned / !mArrangeCacheBlockedDuringPass:
  //    defence in depth. Each of these is raised by a writer that also clears
  //    mArrangeCacheValid in the same breath, so they are implied today; testing
  //    them keeps the hit correct if that pairing is ever broken.
  //  - SameLayoutRect(inputKey, bounds): the cache KEY. Exact compare,
  //    see SameLayoutRect.
  //  - !HasUnconsumedStandaloneChild(): the placement of a standalone child --
  //    ArrangeStandaloneChildren, further down this function, which re-measures it
  //    at its derived constraint -- must not be skipped while the child's slot was
  //    written by a Measure() this view did not issue. It is O(direct children)
  //    only, which is why the subtree gate re-evaluates it at every node it would
  //    elide -- a DESCENDANT holding an unconsumed slot is invisible from here. The
  //    other half of the standalone story, a child ADDED after the entry was
  //    published, is closed on the add side: OnChildAdded invalidates this view's
  //    arrange for a standalone child (the measured slot of a never-measured child
  //    does not raise this term).
  //  - mLastArrangeDirection == GetEffectiveLayoutDirection(): belt and braces for
  //    the direction key. The direction lives in dali-core and can move through
  //    actors dali-ui does not own, so a missed invalidating subtree walk must
  //    degrade to a MISS here, never to a wrongly mirrored arrangement.
  //
  // Deliberately NOT terms:
  //  - the effective scale. A scale change goes through
  //    ResetSubtreeScaleAndLayoutCaches / DropCachedEffectiveScale, both of which
  //    clear the layout caches, so mArrangeCacheValid already implies "scale in
  //    sync" (Corollary C). The DEBUG assert in the body is that implication's
  //    live check rather than a re-test.
  //
  //    The four (axis, input) pairs are handled three different ways, and the choice
  //    is per pair rather than per axis or per input:
  //      measure x scale     -- KEY (the scale key). `s` is already read above
  //                             that predicate for the constraint normalisation, so
  //                             the term is one float compare.
  //      arrange x scale     -- invalidation + DEBUG assert (this bullet). Reading it
  //                             here would be a fresh call on a path that needs it for
  //                             nothing else.
  //      arrange x direction -- KEY (mLastArrangeDirection). The direction lives in
  //                             dali-core and can move through actors dali-ui does not
  //                             own, so a missed hook must not mirror the wrong way.
  //      measure x direction -- invalidation (the direction-change subtree walk
  //                             invalidates the MEASURE axis). A key term would put a
  //                             layout-direction read into the per-view, per-pass
  //                             measure predicate to cover a producer shape no
  //                             first-party view has.
  //    The rule behind the split: a KEY where the value is already in hand or the
  //    failure mode is a wrong RESULT; invalidation where reading it would cost a
  //    property access on a hot path and the failure mode is only a stale one.
  //  - mMeasureCacheValid. A full Measure pass clears mArrangeCacheValid from
  //    MeasurePassGuard, so the two are cleared as a pair.
  if(CanServeArrangeFromCache(bounds) &&
     (mChildren.Empty() || CanReplayArrangeSubtreeFromCache()))
  {
    // Snapshot the entry before anything is applied. The replay below reconciles
    // this view's actor against mArrangedBounds, and nothing on this path writes
    // that member -- the copy is what keeps that a local fact instead of a
    // precondition the return value silently depends on.
    const LayoutRect cached = mArrangedBounds;

    // Open the replay TRANSACTION for the whole subtree. See ReplayPassScope: the replay
    // writes actor properties and therefore runs application code, so it has to be inside
    // the layout processing window (park an invalidation raised from it, and make the
    // per-node re-entrancy guard reachable). It is NOT ArrangePassGuard, whose entry would
    // consume mArrangeDirty and clear the very mArrangeCacheValid this hit is serving.
    ReplayPassScope replayPass;

    // The whole hit: this view and every descendant the elided producers would have
    // reached, reconciled in the MISS path's own order. Per-node Corollary C and
    // result-availability asserts live inside it.
    //
    // LOGICAL at the top: this view's own right-to-left mirror is owned by its PARENT,
    // which is not running here -- exactly as on the MISS path, where the producer applies
    // logical bounds and the parent's ApplyLayoutDirection mirrors afterwards. Folding a
    // mirror in here would apply it twice.
    // UtcDaliViewArrangeCacheHitReAppliesLogicalBoundsUnderRtlP pins it.
    ReplayArrangeSubtreeFromCache(false, 0.0f);

    // The cached rect, NOT `bounds`. The publishing pass returned its
    // ResolveReturnedBounds() result, which an arrange customization may have
    // moved away from its input; mArrangedBounds is exactly that value, so
    // returning it makes the hit indistinguishable from re-running the producer.
    return cached;
  }
  // ---------------------------------------------------------------------------

  // Open the arrange transaction. The guard owns mArrangeInProgress /
  // mArrangePassPoisoned / mEffectiveScaleInvalidatedDuringPass / mArrangeCacheValid
  // for this scope.
  ArrangePassGuard pass(*this);

  // This pass will rewrite the arrange records every ancestor's cache HIT
  // replays this view from (mArrangedBounds is published unconditionally
  // below). If no producer above owns this pass -- an out-of-band public
  // Arrange() -- the direct parent's cache entry must stop being servable, or
  // its next HIT would replay the foreign result where a MISS would restore the
  // parent-derived slot. Owned passes (parent mid-arrange, recycler scope, and a
  // framework-owned standalone root pass) return without touching anything.
  InvalidateParentArrangeCacheForOutOfBandArrange(frameworkLayoutRootPass);

  // Establish this view's cached effective scale for the pass, exactly as
  // Measure() does at its own entry. Every arrange producer that touches
  // children reads the effective scale anyway, but the DEFAULT arrange of a
  // CHILDLESS view never does (ArrangeDefault's scale read sits behind its
  // child loop), so without this read the sync bit would still be false at the
  // publish gate below and a settled leaf could never cache. On scene only: off
  // scene GetEffectiveLayoutScale() memoizes nothing, so the bit stays false and the
  // publish gate below declines, deliberately (see there). Amortised O(1) on scene:
  // the walk stops at the first ancestor whose bit is already live. Return value
  // intentionally discarded -- called for its side effect of establishing the bit.
  (void)GetEffectiveLayoutScale();

  // This view is never laid out outside its own minimum/maximum: the size of the slot is clamped
  // here (ClampToOwnSizeBounds, max wins) and its start edge -- the logical x/y -- is kept. The
  // provisional apply, the arrange implementation and the invalid-return fallback all see the
  // clamped bounds; the cache KEY and the hit test above keep the raw input.
  const LayoutRect ownBounds = ClampToOwnSizeBounds(bounds);

  // ApplySelfBoundsIfChanged is an UNCONDITIONAL per-pass reconciliation of the
  // actor's geometry against the arranged bounds, not a one-time apply: it
  // silently repairs any external clobber of POSITION/SIZE -- including the
  // sanctioned first-party scroll writes (ScrollViewImpl/RecyclerViewImpl move the
  // content actor directly via Extension::SetPositionX to bypass layout). The
  // cache HIT above performs this reconciliation itself, with the LOGICAL
  // mArrangedBounds and never a mirrored value (C4-B1 / C4-B2: mirroring stays the
  // parent's job in ApplyLayoutDirection), which is why it returns from the middle
  // of this function instead of the top.
  // UtcDaliViewArrangeRestoresExternallyMovedSelfGeometry{,Rtl}P pin this, and
  // UtcDaliViewArrangeCacheHitStillReconcilesSelfGeometryP pins it for the hit.
  //
  // Phase 1: apply the input bounds, clamped by this view's own minimum/maximum
  // (ClampToOwnSizeBounds), as provisional self geometry, so a customization hook
  // that reads back self event-side geometry observes the input (as before this
  // refactor), not stale prior-pass geometry.
  ApplySelfBoundsIfChanged(ownBounds);

  LayoutRect returnedBounds = ownBounds;
  if(auto* callback = GetArrangeCallback())
  {
    returnedBounds = DispatchArrangeWithCallback(callback, ownBounds);
  }
  else if(auto* manager = mViewImpl.GetLayoutManager())
  {
    DispatchArrangeWithLayoutManager(manager, ownBounds);
    returnedBounds = ownBounds; // Managers arrange children only; owner final == input.
  }
  else
  {
    returnedBounds = mViewImpl.OnArrange(ownBounds);
  }

  // Phase 2: adopt the validated returned rect (all four axes) as the
  // authoritative final self geometry -- even outside the minimum/maximum, an
  // explicit choice of the arrange implementation. Invalid returns fall back to
  // the clamped input.
  const LayoutRect finalBounds = ResolveReturnedBounds(ownBounds, returnedBounds);
  ApplySelfBoundsIfChanged(finalBounds);

  // The RESULT is published unconditionally: mArrangedBounds is "the last
  // completed arrangement", read outside the cache path (GetArrangedBounds(),
  // the transition dispatcher, the re-entrancy fallback), so it must reflect the
  // work this pass just did. mArrangeDirty was consumed at pass ENTRY, so it is
  // NOT cleared here; see the conditional cache publish after the direction
  // resolver below.
  mArrangedBounds         = finalBounds;
  mArrangeResultAvailable = true; // A completed rect now exists for the re-entrancy fallback.

  // Ensure standalone children are arranged even when OnArrange (e.g. in
  // leaf views like Label) does not iterate children.
  ArrangeStandaloneChildren(finalBounds);

  // Mirror direct children when the effective layout direction resolves to
  // RIGHT_TO_LEFT. Runs once per arrange MISS, after every producer variant
  // (LayoutManager / ArrangeCallback / default OnArrange), keeping layout managers
  // direction-agnostic. A cache HIT returns above and reaches the mirror by a different
  // route: ReplayArrangeSubtreeFromCache does NOT call this function at all. It FUSES the
  // mirror into each visited node's single self apply, resolving that node's mirrored x
  // from its parent's cached width and writing it in the same store as the rest of the
  // node's geometry. The result is the same mirrored placement in one write per node
  // rather than a write followed by a corrective rewrite. Children that have no arranged
  // result are ignored on both paths because no logical position belongs to this parent,
  // and both paths exclude standalone children.
  ApplyLayoutDirection(finalBounds.width);

  // Conditional cache publish, mirroring Measure.
  //
  // The input KEY is published only when every premise of this pass still
  // holds at its end: no re-invalidation (mArrangeDirty was consumed at entry,
  // so seeing it true means one arrived mid-pass), no poison, a valid logical
  // context, and a valid measure cache -- an arrange run before this view was
  // ever measured used default/stale measured sizes for its children and must
  // not be frozen into the cache (plan34 11).
  //
  // The cached effective scale is READ here, never written: mEffectiveScaleValid is the
  // effective-scale sync bit, owned solely by GetEffectiveLayoutScale() and the
  // invalidation paths. Both logical terms are required and neither implies the
  // other. mEffectiveScaleValid alone would accept a pass whose context was
  // reset mid-flight and then re-validated by a later GetEffectiveLayoutScale() -- the
  // work done before that reset used the OLD scale. mEffectiveScaleInvalidatedDuringPass
  // alone would accept a pass that simply never established a context (the bit
  // still false at entry), which is what the GetEffectiveLayoutScale() at pass entry
  // rules out for the childless-default case.
  //
  // Off scene the bit is never set (GetEffectiveLayoutScale() memoizes on scene only), so
  // an off-scene pass never publishes, and that is deliberate: the arrange key carries no
  // scale term, and no invalidation reaches a view in no registered layout root when
  // SetUiScale() or SetScalable() move its scale, so an entry published there could be
  // served after its scale moved.
  //
  // What this block writes is LIVE: mArrangeCacheValid / the arrange input key /
  // mLastArrangeDirection are exactly what the cache-HIT test at the top of this
  // function reads on the next pass. Declining the publish here is therefore how a
  // pass whose premises did not survive forces the next Arrange() to recompute. It
  // is also what the subtree gate reads on every DESCENDANT it would elide, so
  // declining the publish here withdraws this view from any ancestor's hit too.
  //
  // mArrangeCacheBlockedDuringPass is the freshness-only member of this
  // predicate: a cache-only invalidation that arrived mid-pass declines the
  // publish but, unlike a poison, registers NO follow-up (the follow-up branch
  // below deliberately does not test it -- a cache-only invalidation must never
  // turn into a scheduled layout). The ancestor-invalidation walk sets it on an
  // unowned arrange-in-progress ancestor it clears, so this view's arrange cache
  // cannot be re-published over that clear before the pass ends.
  if(!mArrangeDirty && !mArrangePassPoisoned && !mArrangeCacheBlockedDuringPass && mEffectiveScaleValid && !mEffectiveScaleInvalidatedDuringPass && mMeasureCacheValid)
  {
    mArrangeKeyOrPropagation.inputKey = bounds;
    mLastArrangeDirection             = mViewImpl.Self().GetEffectiveLayoutDirection();
    mArrangeCacheValid                = true;
  }
  else if(mArrangePassPoisoned && !mArrangeDirty)
  {
    // Pure poison (re-entrancy / scale-context reset): nothing propagated an
    // invalidation of its own, so no follow-up layout is registered yet.
    // Register exactly one. A mid-pass InvalidateArrange() (mArrangeDirty true)
    // already registered inside that call, so it must not be registered twice.
    //
    // Caveat: an on-scene producer that re-enters its own Arrange() every pass
    // turns this one-shot follow-up into a per-frame loop; like the analogous
    // measure case and the LayoutFinished-slot case (see LayoutController), this
    // app-level non-convergence is deliberately not capped here. No first-party
    // producer does this.
    InvalidateArrange();
  }

  // Mark this view as having completed an arrange pass. Read by the layout
  // transition dispatcher to suppress ENTER on initial mount: the dispatcher
  // records views that were captured before this flag became true and
  // settles their declarative ENTER specs to final values without firing
  // OnStart / OnFinished.
  mInitialLayoutDone = true;

  // Register as a layout-finished candidate with the controller currently
  // running this pass (file-static resolved), only when subscribed. Snapshot
  // and emission happen later on the controller side (RTL correctness + before
  // StartTransitionsAfterLayout overwrites actor props).
  if(HasLayoutFinishedSignalConnections())
  {
    LayoutController::NotifyViewArranged(&mViewImpl);
  }

  return finalBounds;
}

void ViewDataImpl::MeasureStandaloneChildren(float parentExtentWidth, float parentExtentHeight)
{
  // Snapshot: a child's Measure() may mutate mImpl->mChildren.
  std::vector<Ui::View> childSnapshot(mChildren.Begin(), mChildren.End());
  for(auto& childView : childSnapshot)
  {
    ViewImpl& childImpl = GetImpl(childView);
    if(!IntegrationView::IsLayoutModeStandalone(childImpl))
    {
      continue;
    }
    const StandaloneSlotInputs inputs     = SnapshotStandaloneSlotInputs(childImpl);
    const StandaloneExtent     available  = ResolveStandaloneAvailableExtent(inputs, parentExtentWidth, parentExtentHeight);
    const StandaloneExtent     constraint = DeriveStandaloneMeasureConstraint(inputs, available);
    const MeasureModes         modes      = DeriveStandaloneMeasureModes(inputs);
    ViewDataImpl::Get(childImpl).Measure(constraint.width, constraint.height, modes.width, modes.height, MeasureModeCheck::MATCHES_DERIVATION);

    // This measurement IS the parent's consumption of the child's slot, so clear the
    // bit: HasUnconsumedStandaloneChild() must keep reporting only slots written by a
    // Measure() this parent did not issue. This is bookkeeping rather than a
    // correctness requirement now -- ArrangeStandaloneChild re-measures every
    // standalone child at its derived constraint on every placement, and this
    // view's own measure miss has already dropped its arrange entry, so its next
    // arrange misses and clears the bit anyway -- kept so that the bit means exactly
    // 'written by a Measure() the parent did not issue' at every instant.
    ViewDataImpl::Get(childImpl).mMeasuredSlotUnconsumed = false;
  }
}

// Every placement of a standalone child re-measures it at its derived constraint
// (ArrangeStandaloneChild), and that placement lives on the arrange path, so an
// Arrange() that returned early on a cache HIT would skip it. That is why
// !HasUnconsumedStandaloneChild() is a term of the arrange cache-hit predicate: a
// slot written by a Measure() this view did not issue -- an out-of-band
// View::Measure(), or the child's own layout-root pass when its measure missed --
// always makes this view MISS and therefore reach here. The bit is cleared below, so
// this costs at most one declined hit per such Measure().
//
// The term is O(direct children), so it is re-evaluated at every node of
// CanReplayArrangeSubtreeFromCache: a DESCENDANT holding an unconsumed slot refuses
// the ancestor's hit, which is what keeps this reachable under a subtree replay.
// The other way a standalone child can be missed -- being ADDED after the entry was
// published, when its slot bit is still false because it has never been measured --
// is closed on the add side, by the InvalidateArrange() in OnChildAdded.
void ViewDataImpl::ArrangeStandaloneChildren(const LayoutRect& bounds)
{
  // Snapshot: a child's Arrange() may mutate mImpl->mChildren.
  std::vector<Ui::View> childSnapshot(mChildren.Begin(), mChildren.End());
  for(auto& childView : childSnapshot)
  {
    ViewImpl& childImpl = GetImpl(childView);
    if(!IntegrationView::IsLayoutModeStandalone(childImpl))
    {
      continue;
    }
    ViewDataImpl& childData = ViewDataImpl::Get(childImpl);
    ArrangeStandaloneChild(mViewImpl, childImpl, bounds.width, bounds.height);

    // Consumed: ArrangeStandaloneChild has just measured the child at its derived
    // constraint and placed it from that result. Cleared unconditionally, so a hit is
    // declined at most once per Measure() this view did not issue and the steady
    // state costs nothing.
    childData.mMeasuredSlotUnconsumed = false;
  }
}

void ViewDataImpl::ApplyLayoutDirection(float parentWidth)
{
  if(mViewImpl.Self().GetEffectiveLayoutDirection() != Dali::LayoutDirection::RIGHT_TO_LEFT)
  {
    return;
  }

  // A SNAPSHOT, like every other child traversal in this file (ArrangeDefault,
  // MeasureStandaloneChildren, ArrangeStandaloneChildren, the cache-hit replay). The
  // SetPositionX below is an actor write that reaches OnPropertySet and a synchronous
  // PropertySetSignal emit, and hence application code that may add or remove children.
  // dali-core erases the child from its container BEFORE notifying
  // (ActorParentImpl::Remove), and ViewDataImpl::OnChildRemoved then erases it from
  // mChildren, so an index loop that re-read Count() would shift every following sibling
  // down one position and skip the last one entirely. Re-reading Count() keeps the index
  // in bounds; it does NOT keep the traversal complete, which is what this needs.
  //
  // This is the MISS path only: a cache-hit replay folds the mirror into each child's own
  // self apply and never calls here.
  std::vector<Ui::View> childSnapshot(mChildren.Begin(), mChildren.End());
  for(auto& childView : childSnapshot)
  {
    ViewImpl& childImpl = GetImpl(childView);
    if(IntegrationView::IsLayoutModeStandalone(childImpl))
    {
      continue;
    }

    Actor         child     = childImpl.Self();
    ViewDataImpl& childData = ViewDataImpl::Get(childImpl);

    // A producer that does not arrange this child has supplied no logical bounds
    // for the framework to mirror. Reading the actor's current (already physical)
    // position as if it were logical makes repeated identical passes alternate
    // between x and MirrorX(x). Leave the actor untouched until some producer
    // actually arranges the child and publishes a parent-local logical result.
    if(!childData.mArrangeResultAvailable)
    {
      continue;
    }

    // Mirror from the child's LOGICAL arranged bounds, never from the actor. This
    // is a pure function of the result the child published and is therefore
    // idempotent and immune to external actor-position writes.
    const LayoutRect logical  = childData.GetArrangedBounds();
    const float      mirrored = MirrorX(parentWidth, logical.x, logical.width);

    // Read-compare-write, exactly as ApplySelfBoundsIfChanged does it and with the same
    // exact `!=`. The value above is a pure function of the child's published logical
    // bounds and of this parent's arranged width, so a pass that changes nothing about
    // this child computes the value the actor already holds and the write is suppressed.
    // Reconciliation is unaffected: an external clobber still differs from the computed
    // value and is still repaired.
    if(child.GetProperty<float>(Actor::Property::POSITION_X) != mirrored)
    {
      child.SetPositionX(mirrored);
    }
  }
}

float ViewDataImpl::ComputeEffectiveScale() const
{
  // FAST PATH: INHERIT for BOTH terms -- the branch nearly every view takes, every
  // application view whose UiScalePolicy is INHERIT -- at exactly the cost the INHERIT
  // branch had before WindowScalePolicy existed: two one-byte compares and ONE parent
  // lookup. ONE parent lookup, the same collapse InvalidateMeasure makes: Ui::Layout
  // derives from Ui::View and LayoutImpl from ViewImpl, so Ui::View::DownCast also matches
  // a Layout parent and GetImpl reaches the very same ViewImpl -- and GetEffectiveLayoutScaleOf()
  // is a non-virtual static read, so the Layout branch resolved to this exact call. The
  // dropped branch cost a second Actor::GetParent() plus a Layout::DownCast that FAILS for
  // the common plain-View parent, once per node on every effective-scale cache miss.
  //
  // Returning the parent's memoized PRODUCT is exact, not an approximation: a node that
  // inherits both terms has, term for term, its parent's terms, so it has its parent's
  // product -- bit for bit, because nothing is recombined. That is also why no other node
  // may take this shortcut: a node that overrides either term cannot recover the OTHER
  // term from the parent's product without a division, and the measure cache compares its
  // scale key exactly (MeasureKeyOrPropagation::scaleKey).
  if(mScalePolicy == Ui::Extension::UiScalePolicy::INHERIT && mWindowScalePolicy == WindowScalePolicy::INHERIT)
  {
    Ui::View parentView = GetParentView();
    if(parentView)
    {
      return GetEffectiveLayoutScaleOf(GetImpl(parentView));
    }

    // Root: both terms are taken here, each through its single read site, so the master
    // switch -- read by both -- reaches every node in the tree exactly as a gate at the
    // top of this function would: an inheriting node just resolves to 1.0f through its
    // ancestor's already-memoized scale instead of returning it directly. Invariant W1:
    // see GetWindowScale().
    return GetWindowScale(mViewImpl) * GetSystemScale();
  }

  // A node that sets either policy away from INHERIT -- an application view whose
  // UiScalePolicy is ENABLED or DISABLED, or a framework view that opts out of the window
  // term. Each term is resolved on its own, from the POLICIES on the ancestor chain, and
  // the product is formed once, here.
  return ResolveWindowScaleTerm(*this, mViewImpl) * ResolveSystemScaleTerm(*this);
}

void ViewDataImpl::DropCachedEffectiveScale()
{
  // Clearing mEffectiveScaleValid IS the scale drop: it is the sync bit for
  // mEffectiveScale, so the next GetEffectiveLayoutScale() on this node recomputes
  // from the (possibly re-rooted) parent chain.
  mEffectiveScaleValid = false;

  // The ACTOR-side copy goes with it. That bit's claim is "the animatable
  // VIEW_EFFECTIVE_SCALE property holds mEffectiveScale", and mEffectiveScale is
  // exactly what has just been retracted -- the recompute may land on a different
  // value, which Measure() must then push. Clearing the two together is what makes
  // the bit mean "in sync with the CURRENT effective scale" rather than "in sync
  // with whatever scale was current when it was set", and it is why this bit needs
  // no invalidation path of its own: every scale-context change on scene already
  // comes through here. Off scene none does -- no registered layout root covers the
  // view -- which is why Measure() also re-reads the property whenever
  // mEffectiveScaleValid is false, and that bit is never set off scene.
  //
  // What this clear is still REQUIRED for, and what it no longer is:
  //  - the ARRANGE cache: required. Its hit predicate carries no scale term at all,
  //    so Corollary C -- "a valid arrange entry implies the scale has not moved" --
  //    is only true because every caller pairs this with InvalidateLayoutCaches().
  //  - the actor push: required. The bit cleared just above is the ONLY record that
  //    the animatable VIEW_EFFECTIVE_SCALE property is behind, so without this clear
  //    the next Measure() would skip the push and leave the visual shaders and the
  //    decoration constraints on the old scale.
  //  - the MEASURE cache: no longer required for CORRECTNESS. That cache keys on the
  //    effective scale (the scale key), so a caller that forgot the pairing would
  //    take a miss rather than serve a size computed at the old scale. The pairing is
  //    still the contract; the key is the second line of defence, not a licence.
  mEffectiveScaleActorSynced = false;

  if(mArrangeInProgress)
  {
    // The running pass has already arranged part of this view against the OLD
    // scale, so its result must not be published even if a later
    // GetEffectiveLayoutScale() re-validates the bit before the pass ends.
    mEffectiveScaleInvalidatedDuringPass = true;
  }
}

void ViewDataImpl::InvalidateLayoutCaches()
{
  DropMeasureCacheEntry();
  DropArrangeCacheEntry();

  // mMeasureDirty is deliberately NOT touched here.
  //
  // Dirty and cache-valid are different bits with different owners. "Cache
  // valid" is a FRESHNESS claim about a stored result and is exactly what an
  // invalidation must retract. "Dirty" is a record that this view has layout
  // work which has not been consumed yet; it is consumed at pass entry
  // (MeasurePassGuard) and re-armed only by InvalidateMeasure(). Clearing it
  // from an invalidation does not invalidate anything -- it DISCARDS pending
  // work.
  //
  // This function used to clear it (a leftover from the era when this reset
  // restored the "never measured" state wholesale). On the recursive path that
  // was wrong: the callers follow the reset with InvalidateMeasure(), which
  // re-arms the node it is called on and propagates UPWARD only, so a
  // DESCENDANT that was dirty before the reset lost that dirty with nothing to
  // give it back: its pending work was silently discarded.
  if(mMeasureInProgress)
  {
    mMeasurePassPoisoned = true;
  }
  if(mArrangeInProgress)
  {
    mArrangePassPoisoned = true;
  }
}

void ViewDataImpl::ResetSubtreeScaleAndLayoutCaches()
{
  // The two concerns of a scale-context reset, applied in order: the cached
  // scale itself, then every cached layout result that was derived from it.
  DropCachedEffectiveScale();
  InvalidateLayoutCaches();

  // Retract the invalidation propagation records for the whole subtree.
  //
  // This is THE reparent hook for them, and it has to be here rather than in
  // DropCachedEffectiveScale (which InvalidateMeasure calls on every invalidation and
  // where retracting them would defeat the coalescing entirely). Every path that can
  // move a View's ancestor chain runs through here -- OnChildAdded and OnChildRemoved
  // on the moved child, OnViewSceneConnection on a (re)connecting root and
  // OnViewSceneDisconnection on a departing scale root -- and a record written against
  // the OLD chain must not authorise skipping a walk that now has a DIFFERENT root to
  // reach.
  //
  // Recursive because the chain change is subtree-wide: a descendant's record names
  // the same old root as the moved node's.
  mMeasureKeyOrPropagation.propagationGeneration = 0u;
  mArrangeKeyOrPropagation.propagationGeneration = 0u;

  for(auto& childView : mChildren)
  {
    ViewDataImpl::Get(GetImpl(childView)).ResetSubtreeScaleAndLayoutCaches();
  }
}

void ViewDataImpl::InvalidateSubtreeLayoutForDirectionChange()
{
  // Same recursion SHAPE as ResetSubtreeScaleAndLayoutCaches above, three
  // deliberate differences: no cached effective scale is dropped (a direction
  // change moves no scale), no propagation generation is retracted (an unwritten
  // generation can only cost an extra later ancestor walk, never a missed
  // registration), and the dirty bits are SET here rather than left alone -- the
  // caller of that one follows it with an InvalidateMeasure() that re-arms only the
  // node it is called on, whereas here every affected DESCENDANT genuinely has
  // unconsumed layout work.
  if(IntegrationView::IsLayoutModeStandalone(mViewImpl))
  {
    // Scheduling boundary: a standalone view's invalidation does not propagate
    // to its parent, so raise the same full InvalidateMeasure the old per-View
    // handler raised -- it self-registers and nudges a transition-bearing parent.
    InvalidateMeasure();
  }
  else
  {
    InvalidateLayoutCaches();
    mMeasureDirty = true; // SET, never clear: dirty is pending work, and the
    mArrangeDirty = true; // white-box direction tests assert it on the child.
  }

  for(uint32_t i = 0; i < mChildren.Count(); ++i)
  {
    Ui::View child = mChildren[i]; // keep the handle alive across app re-entry
    if(child.GetLayoutDirection() != Dali::LayoutDirection::INHERIT)
    {
      continue; // mirror of the core inherit-walk prune: a locally-set child's
                // resolved direction did not move, nor did its subtree's
    }
    ViewDataImpl::Get(GetImpl(child)).InvalidateSubtreeLayoutForDirectionChange();
  }
}

bool ViewDataImpl::UpdateColorBindingInternal(StringView bindingId, const UiColor& color)
{
  auto manager = UiColorManager::Get();
  if(!color.HasColorId())
  {
    manager.ClearBinding(mViewImpl.Self(), bindingId);
    return true;
  }

  if(manager.HasBinding(mViewImpl.Self(), bindingId))
  {
    manager.SetBindingColor(mViewImpl.Self(), bindingId, color);
    return true;
  }
  return false;
}

void ViewDataImpl::SetColorBindingInternal(StringView bindingId, const UiColor& color, ColorCallback callback)
{
  auto manager = UiColorManager::Get();
  manager.RegisterBinding(mViewImpl.Self(), bindingId, std::move(callback));
  manager.SetBindingColor(mViewImpl.Self(), bindingId, color);
}

bool ViewDataImpl::UpdateColorBindingInternal(StringView bindingId, const Gradient::Base& gradient)
{
  if(!Internal::ViewGradientColorBinding::HasTokenColor(gradient))
  {
    ClearGradientColorBinding(bindingId);
    return true;
  }
  return Internal::ViewGradientColorBinding::Update(mViewImpl, bindingId, gradient);
}

void ViewDataImpl::SetColorBindingInternal(StringView bindingId, const Gradient::Base& gradient, Callback<void(const Gradient::Base&)> callback)
{
  if(Internal::ViewGradientColorBinding::Add(mViewImpl, bindingId, gradient, std::move(callback)))
  {
    UiColorManager::Get().ColorTableChangedSignal().Connect(this, &ViewDataImpl::OnColorTableChanged);
  }
}

void ViewDataImpl::OnColorTableChanged()
{
  Internal::ViewGradientColorBinding::ApplyAll(mViewImpl);
}

void ViewDataImpl::ClearGradientColorBinding(StringView bindingId)
{
  if(Internal::ViewGradientColorBinding::Clear(mViewImpl, bindingId))
  {
    UiColorManager::Get().ColorTableChangedSignal().Disconnect(this, &ViewDataImpl::OnColorTableChanged);
  }
}

void ViewDataImpl::ClearBackgroundBinding()
{
  UiColorManager::Get().ClearBinding(mViewImpl.Self(), BACKGROUND_COLOR_BINDING_ID);
  ClearGradientColorBinding(BACKGROUND_GRADIENT_BINDING_ID);
}

void ViewDataImpl::RegisterWithLayoutController()
{
  Actor  self   = mViewImpl.Self();
  Window window = Window::Get(self);

  if(window)
  {
    // Lazy, once, and only for a view that registers with a LIVE window: an
    // on-scene layout root, or an on-scene standalone boundary. Such a view pays
    // the signal-connection cost (the callback, the signal's first pool block and
    // the BaseSignal itself); nothing else in the tree does, which is most of the
    // per-View memory this series once cost.
    //
    // INSIDE the window check, not above it. InvalidateMeasure falls through to
    // this function for ANY parentless view, so connecting before the check would
    // hook nearly every view in a build-then-add tree -- configure a view, and its
    // first layout property write invalidates it while it still has no parent --
    // and would forfeit the saving entirely.
    //
    // A live window is the EXACT predicate rather than a convenient
    // approximation: it is also the precondition for any layout pass to run at all
    // (LayoutController::Get takes a Window), so a view that cannot be hooked here
    // is a view no pass can reach either.
    //
    // Nothing is lost off-scene. The OnPropertySet interception is
    // window-independent and covers a direction WRITE on any View wherever it
    // happens; and a direction that moved while this subtree was detached cannot
    // outlive reconnection, because OnViewSceneConnection's layout-root path runs
    // ResetSubtreeScaleAndLayoutCaches() -- dropping every cached measure and
    // arrange result in the subtree -- before it registers here. Never
    // disconnected either; see mLayoutDirectionSignalConnected.
    if(!mLayoutDirectionSignalConnected)
    {
      self.LayoutDirectionChangedSignal().Connect(this, &ViewDataImpl::OnLayoutDirectionChanged);
      mLayoutDirectionSignalConnected = true;
    }

    LayoutController& controller = LayoutController::Get(window);
    // The internal registration path: this is the invalidation walk reaching its
    // layout root, not an application asking for a layout.
    controller.RequestLayoutInternal(&mViewImpl);

    // Register as a layout root in LayoutScaleManager so it gets invalidated when
    // the system scale changes. Duplicate registration is silently ignored.
    Ui::Extension::LayoutScaleManager layoutScaleManager = Ui::Extension::LayoutScaleManager::Get();
    GetImpl(layoutScaleManager).RegisterLayoutRoot(Ui::View::DownCast(self));
  }
}

MeasuredSize ViewDataImpl::ApplyConstraints(const MeasuredSize& size) const
{
  // size is in visual (scale-applied) units; scale min/max (natural) accordingly.
  float        s           = GetEffectiveLayoutScale();
  MeasuredSize constrained = size;
  constrained.width        = std::max(constrained.width, GetMinimumWidth() * s);
  constrained.height       = std::max(constrained.height, GetMinimumHeight() * s);
  constrained.width        = std::min(constrained.width, GetMaximumWidth() * s);
  constrained.height       = std::min(constrained.height, GetMaximumHeight() * s);
  return constrained;
}

LayoutRect ViewDataImpl::ClampToOwnSizeBounds(const LayoutRect& bounds) const
{
  // No minimum/maximum was ever set (the storage is lazy): one pointer test.
  if(!mSizeConstraints)
  {
    return bounds;
  }
  // The same clamp, in the same order, Measure() reports an EXACTLY axis with; the bounds are
  // read straight from mSizeConstraints through the getters, never through the property system.
  const MeasuredSize size = ApplyConstraints(MeasuredSize(bounds.width, bounds.height));
  return LayoutRect(bounds.x, bounds.y, size.width, size.height);
}

Ui::View ViewDataImpl::GetParentView() const
{
  Actor parent = mViewImpl.Self().GetParent();
  if(parent)
  {
    return Ui::View::DownCast(parent);
  }
  return Ui::View();
}

bool ViewDataImpl::HasMeasureCallback() const
{
  auto* object = GetLayoutCallbacksObject(const_cast<ViewDataImpl&>(*this));
  return object && object->GetMeasureCallback();
}

float ViewDataImpl::NormaliseMeasureConstraint(float visual, float scale, bool widthAxis) const
{
  const float natural = (visual > 0.f) ? visual / scale : visual;
  return widthAxis ? std::min(std::max(natural, GetMinimumWidth()), GetMaximumWidth())
                   : std::min(std::max(natural, GetMinimumHeight()), GetMaximumHeight());
}

MeasureModes ViewDataImpl::NormaliseMeasureModes(float visualW, float visualH, MeasureMode modeWidth, MeasureMode modeHeight) const
{
  // An explicitly sized axis resolves to its requested size in every first-party producer
  // whatever the mode, so its mode is canonicalised: an explicit and a derived call then
  // agree on the KEY. EXACTLY needs a size the view can be laid out at: an exact constraint at
  // or above MAX_EXACT_MEASURE_SIZE is an unbounded budget, not a size, and is demoted to AT_MOST
  // -- what every such call meant before modes existed -- so no view ever reports it. The
  // comparison also rejects a negative constraint, NaN and infinity.
  MeasureModes modes{modeWidth, modeHeight};
  if(mRequestedWidth >= 0.0f || (modes.width == MeasureMode::EXACTLY && !(visualW >= 0.0f && visualW < MAX_EXACT_MEASURE_SIZE)))
  {
    modes.width = MeasureMode::AT_MOST;
  }
  if(mRequestedHeight >= 0.0f || (modes.height == MeasureMode::EXACTLY && !(visualH >= 0.0f && visualH < MAX_EXACT_MEASURE_SIZE)))
  {
    modes.height = MeasureMode::AT_MOST;
  }
  return modes;
}

MeasureModes ViewDataImpl::GetMeasureModes() const
{
  return MeasureModes{mMeasureModeWidth, mMeasureModeHeight};
}

bool ViewDataImpl::IsWidthDetermined() const
{
  // Explicit -> determined. MATCH_PARENT -> determined: EXACTLY gives the size, and under AT_MOST the
  // follower contract measures the content at the incoming constraint, exactly as before.
  // WRAP_CONTENT -> determined only when the parent decided the size (EXACTLY).
  return !(mRequestedWidth < 0.0f && mRequestedWidth != MATCH_PARENT && mMeasureModeWidth != MeasureMode::EXACTLY);
}

bool ViewDataImpl::IsHeightDetermined() const
{
  return !(mRequestedHeight < 0.0f && mRequestedHeight != MATCH_PARENT && mMeasureModeHeight != MeasureMode::EXACTLY);
}

MeasureModeParent ViewDataImpl::GetMeasureModeParent() const
{
  // The dispatch order makes this sound: Measure runs MeasureCallback > LayoutManager >
  // OnMeasure and Arrange runs ArrangeCallback > LayoutManager > OnArrange. Either callback
  // therefore replaces a first-party producer on at least one axis, and the callback, not the
  // first-party code, then decides how the children are measured or placed.
  return HasLayoutCallback() ? MeasureModeParent::NONE : ClassifyProducerAsParent();
}

MeasureModeParent ViewDataImpl::ClassifyProducerAsParent() const
{
  if(LayoutManager* manager = GetLayoutManager())
  {
    // EXACT type: a subclass (MarkdownStackLayoutManager, an application's own) may override
    // Measure/Arrange, so it is a custom parent.
    const std::type_info& type = typeid(*manager);
    if(type == typeid(StackLayoutManager))
    {
      return MeasureModeParent::STACK;
    }
    if(type == typeid(GridLayoutManager))
    {
      return MeasureModeParent::GRID;
    }
    if(type == typeid(FlexLayoutManager))
    {
      // A wrapping flex re-breaks its lines from the measured sizes in Arrange, so only the
      // single-line flex is mode-aware; a wrapping one keeps every child AT_MOST (an exact
      // MATCH_PARENT report would inflate every line it is in).
      return (static_cast<FlexLayoutManager*>(manager)->GetWrap() == FlexWrap::NO_WRAP) ? MeasureModeParent::FLEX : MeasureModeParent::FLEX_WRAP;
    }
    if(type == typeid(AbsoluteLayoutManager))
    {
      return MeasureModeParent::ABSOLUTE;
    }
    if(type == typeid(ScrollViewLayoutManager))
    {
      return MeasureModeParent::SCROLL;
    }
    return MeasureModeParent::NONE;
  }
  return (typeid(mViewImpl) == typeid(ViewImpl)) ? MeasureModeParent::DEFAULT : MeasureModeParent::NONE;
}

namespace
{
enum class GridTrackKind
{
  ABSOLUTE, ///< Every spanned track is ABSOLUTE: the cell is determined before any child is measured
  STAR,     ///< No spanned track is AUTO-like and at least one is STAR
  AUTO      ///< At least one spanned track is AUTO-like (sized from the children)
};

// The classification GridLayoutManager uses (file-local copy, same rules): an axis with no
// definitions is one implicit AUTO-like track.
GridTrackKind ClassifyGridSpan(const Dali::Vector<GridLength>& definitions, uint32_t start, uint32_t span)
{
  bool allAbsolute = true;
  bool anyAutoLike = false;
  bool anyStar     = false;
  for(uint32_t i = start; i < start + span; ++i)
  {
    const bool defined = i < definitions.Size();
    if(definitions.Size() == 0u || (defined && definitions[i].GetType() == GridLengthType::AUTO))
    {
      anyAutoLike = true;
    }
    if(!defined || definitions[i].GetType() != GridLengthType::ABSOLUTE)
    {
      allAbsolute = false;
    }
    if(defined && definitions[i].GetType() == GridLengthType::STAR)
    {
      anyStar = true;
    }
  }
  if(allAbsolute && span > 0u)
  {
    return GridTrackKind::ABSOLUTE;
  }
  if(!anyAutoLike && anyStar)
  {
    return GridTrackKind::STAR;
  }
  return GridTrackKind::AUTO;
}
} // namespace

MeasureModes ViewDataImpl::DeriveMeasureModes() const
{
  // The modes a first-party parent passes this view in its LAST call of a full measure +
  // arrange pass: what an application call made after the pass must match to share its cache
  // entry. Intermediate calls that differ (probes before a parent's extent is resolved,
  // re-measures of stretched containers) are documented exceptions of the DEBUG check.
  MeasureModes modes;
  const bool   fixedW = mRequestedWidth >= 0.0f;
  const bool   fixedH = mRequestedHeight >= 0.0f;
  if(fixedW && fixedH)
  {
    return modes; // canonical: no lookups at all
  }

  // A STANDALONE view, and a view without a View parent (a layout root, a detached view): only
  // the caller assigns its size, so a MATCH_PARENT axis is exact at the constraint and every
  // other axis is AT_MOST -- the rule the framework's own passes over such a view use
  // (DeriveStandaloneMeasureModes()), so an application's call after a pass keys on the pass's
  // entry.
  const auto ownRule = [this]()
  {
    return MeasureModes{(mRequestedWidth == MATCH_PARENT) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST,
                        (mRequestedHeight == MATCH_PARENT) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST};
  };
  if(IntegrationView::IsLayoutModeStandalone(mViewImpl))
  {
    return ownRule();
  }
  Ui::View parent = GetParentView();
  if(!parent)
  {
    return ownRule();
  }

  const ViewDataImpl& parentData = Get(GetImpl(parent));
  const bool          matchW     = (mRequestedWidth == MATCH_PARENT);
  const bool          matchH     = (mRequestedHeight == MATCH_PARENT);
  const bool          wrapW      = (mRequestedWidth == WRAP_CONTENT);
  const bool          wrapH      = (mRequestedHeight == WRAP_CONTENT);

  switch(parentData.GetMeasureModeParent())
  {
    case MeasureModeParent::NONE:
    {
      return parentData.DeriveChildModesAsCustomParent(mRequestedWidth, mRequestedHeight);
    }
    case MeasureModeParent::FLEX_WRAP:
    {
      return modes; // AT_MOST on every axis: the lines are built from the measured sizes
    }
    case MeasureModeParent::DEFAULT:
    {
      modes.width  = matchW ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
      modes.height = matchH ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
      break;
    }
    case MeasureModeParent::SCROLL:
    {
      modes.width  = matchW ? MeasureMode::EXACTLY : MeasureMode::UNSPECIFIED;
      modes.height = matchH ? MeasureMode::EXACTLY : MeasureMode::UNSPECIFIED;
      break;
    }
    case MeasureModeParent::STACK:
    {
      const auto* manager   = static_cast<const StackLayoutManager*>(parentData.GetLayoutManager());
      const bool  vertical  = (manager->GetOrientation() == StackOrientation::VERTICAL);
      const auto* params    = StackLayoutParamsImpl::Get(mViewImpl);
      const float weight    = params ? params->GetWeight() : 0.0f;
      const auto  alignment = params ? params->GetAlignment() : LayoutAlignment::START;

      // Cross axis: MATCH_PARENT is assigned; a FILL WRAP_CONTENT child is stretched to the
      // cross extent once that extent is determined. Main axis: a weight share is assigned; a
      // MATCH_PARENT main axis without weight stays AT_MOST, because the stack sums the main
      // extents it measured.
      const bool        crossDetermined = vertical ? parentData.IsWidthDetermined() : parentData.IsHeightDetermined();
      const bool        matchCross      = vertical ? matchW : matchH;
      const bool        wrapCross       = vertical ? wrapW : wrapH;
      const MeasureMode crossMode       = (matchCross || (wrapCross && alignment == LayoutAlignment::FILL && crossDetermined)) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
      const MeasureMode mainMode        = (weight > 0.0f) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
      modes.width                       = vertical ? crossMode : mainMode;
      modes.height                      = vertical ? mainMode : crossMode;
      break;
    }
    case MeasureModeParent::FLEX:
    {
      const auto* manager    = static_cast<const FlexLayoutManager*>(parentData.GetLayoutManager());
      const bool  horizontal = manager->IsMainAxisHorizontal();
      const auto* params     = FlexLayoutParamsImpl::Get(mViewImpl);
      const float grow       = params ? params->GetFlexGrow() : 0.0f;
      FlexAlign   align      = params ? params->GetAlignSelf() : FlexAlign::AUTO;
      if(align == FlexAlign::AUTO)
      {
        align = manager->GetAlignItems();
      }

      // Main axis: only a MATCH_PARENT child that takes part in grow is assigned its share; the
      // line sums the other main extents. Cross axis: MATCH_PARENT is assigned; a STRETCH
      // WRAP_CONTENT child is stretched once the cross extent is determined.
      const bool        crossDetermined = horizontal ? parentData.IsHeightDetermined() : parentData.IsWidthDetermined();
      const bool        matchMain       = horizontal ? matchW : matchH;
      const bool        matchCross      = horizontal ? matchH : matchW;
      const bool        wrapCross       = horizontal ? wrapH : wrapW;
      const MeasureMode mainMode        = (matchMain && grow > 0.0f) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
      const MeasureMode crossMode       = (matchCross || (wrapCross && align == FlexAlign::STRETCH && crossDetermined)) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
      modes.width                       = horizontal ? mainMode : crossMode;
      modes.height                      = horizontal ? crossMode : mainMode;
      break;
    }
    case MeasureModeParent::GRID:
    {
      const auto*                     manager  = static_cast<const GridLayoutManager*>(parentData.GetLayoutManager());
      const Dali::Vector<GridLength>& rowDefs  = manager->GetRowDefinitions();
      const Dali::Vector<GridLength>& colDefs  = manager->GetColumnDefinitions();
      const uint32_t                  rowCount = std::max(1u, static_cast<uint32_t>(rowDefs.Size()));
      const uint32_t                  colCount = std::max(1u, static_cast<uint32_t>(colDefs.Size()));
      const auto*                     params   = GridLayoutParamsImpl::Get(mViewImpl);
      // Clamped exactly as GridLayoutManager clamps them.
      const uint32_t row     = std::min(params ? params->GetRow() : 0u, rowCount - 1);
      const uint32_t col     = std::min(params ? params->GetColumn() : 0u, colCount - 1);
      const uint32_t rowSpan = std::min(params ? params->GetRowSpan() : 1u, rowCount - row);
      const uint32_t colSpan = std::min(params ? params->GetColumnSpan() : 1u, colCount - col);
      const auto     hAlign  = params ? params->GetHorizontalAlignment() : LayoutAlignment::FILL;
      const auto     vAlign  = params ? params->GetVerticalAlignment() : LayoutAlignment::FILL;

      // MATCH_PARENT is assigned its cell. A FILL WRAP_CONTENT child is stretched EXACTLY only
      // when its cell is determined before the children are measured: ABSOLUTE tracks, or STAR
      // columns of a grid whose width is determined (rows: ABSOLUTE tracks only).
      const GridTrackKind colKind = ClassifyGridSpan(colDefs, col, colSpan);
      const GridTrackKind rowKind = ClassifyGridSpan(rowDefs, row, rowSpan);
      const bool          colCell = (colKind == GridTrackKind::ABSOLUTE) || (colKind == GridTrackKind::STAR && parentData.IsWidthDetermined());
      const bool          rowCell = (rowKind == GridTrackKind::ABSOLUTE);
      modes.width                 = (matchW || (wrapW && hAlign == LayoutAlignment::FILL && colCell)) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
      modes.height                = (matchH || (wrapH && vAlign == LayoutAlignment::FILL && rowCell)) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
      break;
    }
    case MeasureModeParent::ABSOLUTE:
    {
      const auto*      params = AbsoluteLayoutParamsImpl::Get(mViewImpl);
      const LayoutRect bounds = params ? params->GetBounds() : LayoutRect(0.0f, 0.0f, -1.0f, -1.0f);

      // MATCH_PARENT is assigned the content extent; an explicit or proportional bounds extent
      // (bounds >= 0) is assigned as is.
      modes.width  = (matchW || bounds.width >= 0.0f) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
      modes.height = (matchH || bounds.height >= 0.0f) ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
      break;
    }
  }

  if(fixedW)
  {
    modes.width = MeasureMode::AT_MOST;
  }
  if(fixedH)
  {
    modes.height = MeasureMode::AT_MOST;
  }
  return modes;
}

MeasureModes ViewDataImpl::DeriveChildModesAsCustomParent(float childRequestedWidth, float childRequestedHeight) const
{
  const auto axis = [](float child, float parentRequested, MeasureMode parentMode)
  {
    if(child >= 0.0f)
    {
      return MeasureMode::AT_MOST; // an explicit child size: canonical
    }
    const bool match = (child == MATCH_PARENT);
    if(parentRequested >= 0.0f)
    {
      // An explicitly sized parent: its own modes are the canonical AT_MOST, so its requested
      // size, not its modes, says that its size is determined.
      return match ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
    }
    if(parentMode == MeasureMode::EXACTLY)
    {
      return match ? MeasureMode::EXACTLY : MeasureMode::AT_MOST;
    }
    if(parentMode == MeasureMode::UNSPECIFIED)
    {
      return MeasureMode::UNSPECIFIED; // a scroll axis is passed on; MATCH_PARENT reports its minimum
    }
    return MeasureMode::AT_MOST; // a budget: MATCH_PARENT reports its minimum, as before
  };
  return MeasureModes{axis(childRequestedWidth, mRequestedWidth, mMeasureModeWidth),
                      axis(childRequestedHeight, mRequestedHeight, mMeasureModeHeight)};
}

MeasuredSize ViewDataImpl::GetMatchFollowerSize() const
{
  // The same product the producers return, through the same clamp Measure() applies, hence
  // bit-identical to what a measurement would report.
  const float s = GetEffectiveLayoutScale();
  return ApplyConstraints(MeasuredSize(GetMinimumWidth() * s, GetMinimumHeight() * s));
}

bool ViewDataImpl::HasSizeDependentContent(bool widthAxis) const
{
  // Only a WRAP_CONTENT other axis reports content: an explicit one reports its request, a
  // MATCH_PARENT one its minimum or its slot, whatever this view's size on widthAxis is.
  if((widthAxis ? mRequestedHeight : mRequestedWidth) != WRAP_CONTENT)
  {
    return false;
  }
  // The producer is classified first and the layout callbacks are tested only where the answer
  // would be true (a callback makes this view a custom parent: false), so the common negative
  // answer needs no callback lookup.
  const MeasureModeParent kind = ClassifyProducerAsParent();
  if(kind == MeasureModeParent::NONE)
  {
    return false; // not a first-party container: nothing here measures its children exactly
  }
  bool                            onMainAxis = false; // STACK / FLEX / FLEX_WRAP: is widthAxis this container's main axis?
  FlexAlign                       alignItems = FlexAlign::STRETCH;
  const Dali::Vector<GridLength>* colDefs    = nullptr;
  if(kind == MeasureModeParent::STACK)
  {
    onMainAxis = ((static_cast<const StackLayoutManager*>(GetLayoutManager())->GetOrientation() == StackOrientation::HORIZONTAL) == widthAxis);
  }
  else if(kind == MeasureModeParent::FLEX || kind == MeasureModeParent::FLEX_WRAP)
  {
    const auto* manager = static_cast<const FlexLayoutManager*>(GetLayoutManager());
    onMainAxis          = (manager->IsMainAxisHorizontal() == widthAxis);
    alignItems          = manager->GetAlignItems();
  }
  else if(kind == MeasureModeParent::GRID)
  {
    colDefs = &static_cast<const GridLayoutManager*>(GetLayoutManager())->GetColumnDefinitions();
  }
  for(Dali::Vector<View>::ConstIterator it = mChildren.Begin(), end = mChildren.End(); it != end; ++it)
  {
    const ViewImpl& childImpl = GetImpl(*it);
    if(IntegrationView::IsLayoutModeStandalone(childImpl))
    {
      continue;
    }
    if(kind == MeasureModeParent::FLEX_WRAP)
    {
      if(onMainAxis)
      {
        return !HasLayoutCallback(); // the number of lines follows the main size, whatever the children request
      }
      continue; // a wrapped line stretches to its own cross size, not to this view's
    }
    const ViewDataImpl& child          = Get(childImpl);
    const float         requested      = widthAxis ? child.mRequestedWidth : child.mRequestedHeight;
    const float         otherRequested = widthAxis ? child.mRequestedHeight : child.mRequestedWidth;
    if(requested >= 0.0f || otherRequested != WRAP_CONTENT)
    {
      continue; // an explicit size ignores this view's size; a non-WRAP_CONTENT other axis cannot change with it
    }
    if(requested == MATCH_PARENT)
    {
      return !HasLayoutCallback();
    }
    switch(kind) // WRAP_CONTENT on the axis: sized from this view's size only by its own layout
    {
      case MeasureModeParent::STACK:
      {
        const auto* params = StackLayoutParamsImpl::Get(child.mViewImpl);
        if(onMainAxis)
        {
          // A weight share can narrow the child, so its other axis can change.
          if(params && params->GetWeight() > 0.0f)
          {
            return !HasLayoutCallback();
          }
        }
        else if(params && params->GetAlignment() == LayoutAlignment::FILL && child.HasSizeDependentContent(widthAxis))
        {
          return !HasLayoutCallback();
        }
        break;
      }
      case MeasureModeParent::FLEX:
      {
        const auto* params = FlexLayoutParamsImpl::Get(child.mViewImpl);
        bool        sized  = false;
        if(onMainAxis)
        {
          sized = params && params->GetFlexGrow() > 0.0f;
        }
        else
        {
          const FlexAlign align = params ? params->GetAlignSelf() : FlexAlign::AUTO;
          sized                 = ((align == FlexAlign::AUTO) ? alignItems : align) == FlexAlign::STRETCH;
        }
        if(sized && child.HasSizeDependentContent(widthAxis))
        {
          return !HasLayoutCallback();
        }
        break;
      }
      case MeasureModeParent::GRID:
      {
        if(widthAxis) // only STAR columns follow the grid's size before the children are measured (rows: no)
        {
          const uint32_t colCount = std::max(1u, static_cast<uint32_t>(colDefs->Size()));
          const auto*    params   = GridLayoutParamsImpl::Get(child.mViewImpl);
          const uint32_t col      = std::min(params ? params->GetColumn() : 0u, colCount - 1);
          const uint32_t colSpan  = std::min(params ? params->GetColumnSpan() : 1u, colCount - col);
          if(ClassifyGridSpan(*colDefs, col, colSpan) == GridTrackKind::STAR)
          {
            return !HasLayoutCallback();
          }
        }
        break;
      }
      case MeasureModeParent::ABSOLUTE:
      {
        const auto*   params = AbsoluteLayoutParamsImpl::Get(child.mViewImpl);
        const uint8_t flags  = params ? static_cast<uint8_t>(params->GetFlags()) : 0u;
        const uint8_t flag   = static_cast<uint8_t>(widthAxis ? AbsoluteLayoutFlags::WIDTH_PROPORTIONAL : AbsoluteLayoutFlags::HEIGHT_PROPORTIONAL);
        if((flags & flag) != 0u)
        {
          return !HasLayoutCallback();
        }
        break;
      }
      default: // DEFAULT, SCROLL: a WRAP_CONTENT child never follows the container's size
        break;
    }
  }
  return false;
}

bool ViewDataImpl::CanSkipArrangeRemeasure(float visualW, float visualH, MeasureMode modeWidth, MeasureMode modeHeight) const
{
  // The hit predicate's bits, plus the actor-side scale sync a Measure() hit would still
  // perform: skipping is only sound where a real call would be a pure cache hit.
  if(!mMeasureCacheValid || mMeasureDirty || mMeasurePassPoisoned || !mEffectiveScaleActorSynced)
  {
    return false;
  }
  const MeasureModes modes = NormaliseMeasureModes(visualW, visualH, modeWidth, modeHeight);
  if(mMeasureModeWidth != modes.width || mMeasureModeHeight != modes.height)
  {
    return false;
  }
  const float s = GetEffectiveLayoutScale();
  if(mMeasureKeyOrPropagation.scaleKey != s)
  {
    return false;
  }

  // Axes the parent ASSIGNS (MATCH_PARENT or EXACTLY) must match the KEY. The other axes carry
  // the child's own measured size back to it (the arrange passes the measured size on those
  // axes), which a WRAP_CONTENT producer resolves to the same value and an explicit size ignores,
  // so they are not compared. That premise holds for every first-party producer; it is
  // documented for custom ones.
  if((mRequestedWidth == MATCH_PARENT || modes.width == MeasureMode::EXACTLY) &&
     !FloatEqual(mLastMeasureConstraint.width, NormaliseMeasureConstraint(visualW, s, true)))
  {
    return false;
  }
  if((mRequestedHeight == MATCH_PARENT || modes.height == MeasureMode::EXACTLY) &&
     !FloatEqual(mLastMeasureConstraint.height, NormaliseMeasureConstraint(visualH, s, false)))
  {
    return false;
  }
  // The last term of Measure()'s hit predicate, the same condition in full (this refuses
  // exactly where that term fails), so that a skip stays exactly "a real Measure() would be a
  // pure cache hit": every caller -- ArrangeDefault and the Absolute, Flex, Grid, ScrollView and
  // Stack layout managers -- reads the child's measured size instead of calling Measure() when
  // this returns true. Last, so the policy walk runs only when every other term allows the
  // skip; on a scene the bit is true here (the GetEffectiveLayoutScale() above set it), so it
  // is one bit test.
  if(!mEffectiveScaleValid && !mChildren.Empty() && SystemScaleTermIsConstant(*this))
  {
    return false;
  }
  return true;
}

void ViewDataImpl::SetBackgroundGradientInternal(const Gradient::Base& gradient)
{
  SetBackground(Internal::CreateGradientVisualPropertyMap(gradient));
}

void ViewDataImpl::SetColorMultiplierInternal(const Vector4& multiplier)
{
  mViewImpl.Self().SetProperty(Actor::Property::COLOR_MULTIPLIER, multiplier);
}

void ViewDataImpl::SetBorderlineColorInternal(const Vector4& color)
{
  mViewImpl.Self().SetProperty(Ui::View::Property::BORDERLINE_COLOR, color);
}

void ViewDataImpl::SetBackgroundColorInternal(const Vector4& color)
{
  Property::Map map = Internal::CreateColorVisualPropertyMap(color);

  Ui::Internal::Visual::Base* visualImplPtr = GetVisualImplPtr(Ui::Integration::View::Property::BACKGROUND);
  if(visualImplPtr && visualImplPtr->GetType() == Ui::Integration::InternalVisualType::COLOR)
  {
    // Update background color only
    visualImplPtr->DoAction(Dali::Ui::Integration::Visual::Action::UPDATE_PROPERTY, map);
    return;
  }

  SetBackground(map);
}

void ViewDataImpl::SetBorderlineGradientInternal(const Gradient::Base& gradient)
{
  mBorderlineUsesGradient = gradient.GetType() != Gradient::Type::NONE && gradient.GetStopNodes().Count() >= 2u;
  mBorderlineGradient     = mBorderlineUsesGradient ? gradient : Gradient::Base();
  UpdateBorderline();
}

MeasuredSize ViewDataImpl::DispatchMeasureWithLayoutManager(LayoutManager* manager, float widthConstraint, float heightConstraint)
{
  float s = GetEffectiveLayoutScale();

  Insets padding = mViewImpl.GetPadding();
  float  visPadW = static_cast<float>(padding.start + padding.end) * s;
  float  visPadH = static_cast<float>(padding.top + padding.bottom) * s;

  float requestedWidth  = mViewImpl.GetRequestedWidth();
  float requestedHeight = mViewImpl.GetRequestedHeight();

  float requestedVisW = (requestedWidth >= 0.f) ? requestedWidth * s : requestedWidth;
  float requestedVisH = (requestedHeight >= 0.f) ? requestedHeight * s : requestedHeight;
  // An explicit size is laid out clamped by this view's own minimum/maximum (Measure() clamps the
  // report, ArrangeImpl the slot), so the content is measured inside that clamped size -- the size
  // the manager is arranged at when the parent places this view at its measured size.
  float effectiveVisW = (requestedVisW >= 0.f) ? std::min(std::max(requestedVisW, GetMinimumWidth() * s), GetMaximumWidth() * s) : widthConstraint;
  float effectiveVisH = (requestedVisH >= 0.f) ? std::min(std::max(requestedVisH, GetMinimumHeight() * s), GetMaximumHeight() * s) : heightConstraint;
  float contentVisW   = std::max(0.0f, effectiveVisW - visPadW);
  float contentVisH   = std::max(0.0f, effectiveVisH - visPadH);

  MeasuredSize visContent = manager->Measure(&mViewImpl, contentVisW, contentVisH);

  float resultVisW;
  if(requestedVisW >= 0.f)
    resultVisW = requestedVisW;
  else if(requestedWidth == MATCH_PARENT)
    resultVisW = mViewImpl.GetMinimumWidth() * s;
  else
    resultVisW = visContent.width + visPadW;

  float resultVisH;
  if(requestedVisH >= 0.f)
    resultVisH = requestedVisH;
  else if(requestedHeight == MATCH_PARENT)
    resultVisH = mViewImpl.GetMinimumHeight() * s;
  else
    resultVisH = visContent.height + visPadH;

  return MeasuredSize(resultVisW, resultVisH);
}

void ViewDataImpl::DispatchArrangeWithLayoutManager(LayoutManager* manager, const LayoutRect& visualBounds)
{
  // Self geometry is applied centrally in Arrange(); the manager arranges
  // children only within the padding-adjusted content bounds. Owner final == input.
  float  s       = GetEffectiveLayoutScale();
  Insets padding = mViewImpl.GetPadding();

  LayoutRect visContentBounds;
  visContentBounds.x      = static_cast<float>(padding.start) * s;
  visContentBounds.y      = static_cast<float>(padding.top) * s;
  visContentBounds.width  = std::max(0.0f, visualBounds.width - static_cast<float>(padding.start + padding.end) * s);
  visContentBounds.height = std::max(0.0f, visualBounds.height - static_cast<float>(padding.top + padding.bottom) * s);

  manager->Arrange(&mViewImpl, visContentBounds);
}

LayoutRect ViewDataImpl::DispatchArrangeWithCallback(ArrangeCallback* callback, const LayoutRect& visualBounds)
{
  // Self geometry is applied centrally in Arrange(); the callback returns the
  // view's final self bounds.
  Ui::View view = Ui::View::DownCast(mViewImpl.Self());
  return callback->Invoke(view, visualBounds);
}

void ViewDataImpl::ApplySelfBoundsIfChanged(const LayoutRect& bounds)
{
  Actor self = mViewImpl.Self();

  // Read the event-side target property and write only axes that actually
  // differ. Exact comparison (not epsilon): the rect handed in is authoritative
  // geometry -- the MISS path's final bounds, or a cache-hit replay's physical
  // resolution of them (the same rect with x mirrored about the parent width) -- and the
  // actor target must equal it exactly.
  if(self.GetProperty<float>(Actor::Property::POSITION_X) != bounds.x)
  {
    self.SetPositionX(bounds.x);
  }
  if(self.GetProperty<float>(Actor::Property::POSITION_Y) != bounds.y)
  {
    self.SetPositionY(bounds.y);
  }
  if(self.GetProperty<float>(Actor::Property::SIZE_WIDTH) != bounds.width)
  {
    self.SetSizeWidth(bounds.width);
  }
  if(self.GetProperty<float>(Actor::Property::SIZE_HEIGHT) != bounds.height)
  {
    self.SetSizeHeight(bounds.height);
  }

  // The layout engine applies self size via SetSizeWidth/SetSizeHeight, which
  // does not route through Actor::OnSizeSet (only Actor::SetSize does). Drive
  // the same render-effect refresh OnSizeSet would, so render effects (e.g.
  // blur) that read the final layout size refresh for layout-sized views that never
  // receive an explicit SetSize. Fitting-mode visuals (SVG included) are fitted from
  // the LayoutFinished handler with the final arranged size; applying fitting here
  // could use provisional bounds.
  // Track against a dedicated field rather than mSize: Arrange() can run with
  // provisional/degenerate bounds for views outside real layout measurement
  // (e.g. a plain View given an explicit Actor size but never measured by a
  // layout container), and mSize is load-bearing for Process()/ApplyFittingMode
  // via the OnSizeSet path - clobbering it here desyncs fitting mode sizing.
  const Vector2 newSize(bounds.width, bounds.height);
  if(mLastArrangedRenderEffectSize != newSize)
  {
    mLastArrangedRenderEffectSize = newSize;
    RefreshRenderEffects();
  }
}

void ViewDataImpl::EmitFocusChangedSignal(bool focusGained)
{
  Dali::Ui::View handle = Ui::View::DownCast(mViewImpl.Self());

  const bool bridgeUp = Dali::Integration::Accessibility::IsUp();
  if(!bridgeUp || !focusGained)
  {
    if(auto manager = Ui::FocusManager::Get())
    {
      GetImpl(manager).UpdatePendingAccessibilityFocus(handle, focusGained);
    }
  }

  if(bridgeUp)
  {
    auto accessible = GetAccessibleObject();
    if(DALI_LIKELY(accessible))
    {
      accessible->EmitFocused(focusGained);
    }
  }

  // signals are allocated dynamically when someone connects
  if(!mFocusChangedSignal.Empty())
  {
    mFocusChangedSignal.Emit(handle, focusGained);
  }
}

void ViewDataImpl::OnChildOrderChanged(Actor parent, Actor orderChangedChild)
{
  // A ...PreservingLayout() call on one of this view's children is running
  // (ScopedSkipChildrenUpdate): keep the logical order as it is.
  if(mSkipChildrenUpdate)
  {
    return;
  }

  SyncChildrenWithActorOrder();
}

void ViewDataImpl::SyncChildrenWithActorOrder()
{
  Actor          self            = mViewImpl.Self();
  const uint32_t actorChildCount = self.GetChildCount();
  const uint32_t logicalCount    = static_cast<uint32_t>(mChildren.Count());

  // Order check first, in one pass and without allocating. The rebuild below would give back
  // mChildren unchanged exactly when mChildren is a subsequence of the actor children, in order:
  // an actor is a child only once, so the rebuild then keeps exactly those children, in that
  // order, and drops every other actor child (non-View actors, EXIT ghosts, a view not added to
  // mChildren yet). A walk that moves on to the next logical child at every match finds such a
  // subsequence whenever there is one. A different order, a view in mChildren that is no longer
  // an actor child, or a view held twice (re-added from a callback of its own removal, before
  // OnChildRemove) leaves it short. It stops once every logical child is matched: no later actor
  // child can be one.
  //
  // dali-core does NOT suppress every reorder signal that moves nothing. RaiseToTop /
  // LowerToBottom do gate their emit on an actual move, but RaiseChildAbove and
  // LowerChildBelow set their `raised` / `lowered` flag OUTSIDE the guard that performs
  // the move (ActorParentImpl::RaiseChildAbove / LowerChildBelow), so asking to raise a
  // child above one it is already above emits all the same. Convergence for the
  // repeat-every-pass callers (RecyclerViewImpl::OnArrange raises its scroll bar to the
  // top on every arrange) therefore rests on THIS check, not on an external invariant.
  //
  // The check also catches what dali-core could not suppress in any case: a reorder among
  // the NON-View actor children, which really does move an actor while leaving the
  // order of the tracked Views identical to mChildren.
  //
  // Skipping the reorder tagging as well as the invalidation is intentional: no
  // View moved, so no View's dispatch should be tagged REORDERED.
  //
  // From OnChildAdded (a fresh insert that is not the last actor child) the same check leaves a
  // parent whose two orders already agree untouched: the newcomer already sits at its counted
  // index. So the sync of such an insert, a fresh InsertBelow() in front of the first child
  // included, costs this one pass and nothing more.
  uint32_t matchedCount = 0u;
  for(uint32_t i = 0u; i < actorChildCount && matchedCount < logicalCount; ++i)
  {
    if(self.GetChildAt(i) == mChildren[matchedCount])
    {
      ++matchedCount;
    }
  }
  if(matchedCount == logicalCount)
  {
    return;
  }

  // Rebuild the logical order from the actor order, keeping only views already in mChildren (so
  // non-View actors and EXIT ghosts stay out). Membership is a hash lookup rather than a search of
  // mChildren, which keeps the rebuild linear too; the keys are only compared, never dereferenced.
  std::unordered_set<const ViewImpl*> logicalChildren;
  logicalChildren.reserve(logicalCount);
  for(const auto& childView : mChildren)
  {
    logicalChildren.insert(&GetImpl(childView));
  }

  IntegrationView::ChildContainer newChildren;
  newChildren.Reserve(actorChildCount);
  for(uint32_t i = 0; i < actorChildCount; ++i)
  {
    Ui::View view = Ui::View::DownCast(self.GetChildAt(i));
    if(view && logicalChildren.count(&GetImpl(view)) != 0u)
    {
      newChildren.PushBack(view);
    }
  }

  // The order check returned for every case in which this sequence equals mChildren, so it
  // differs here: no comparison is needed before taking it.
  mChildren = std::move(newChildren);

  // Tag every child as reordered so the layout transition dispatcher can
  // tag CHANGE-slot dispatches with @c LayoutChangeCause::REORDERED. The
  // dispatcher consumes this set once per layout pass. Skip when no
  // transition is attached so stale records cannot leak across an
  // unrelated SetLayoutTransition + layout pass later, and so raw
  // ViewImpl* pointers do not outlive their owning views without a
  // central cleanup hook.
  if(HasLayoutTransition())
  {
    for(auto& childView : mChildren)
    {
      mLayoutTransitionData->pendingReorderedChildren.insert(&GetImpl(childView));
    }
  }

  // A logical child-order change can alter the measured size (e.g. a wrap
  // layout where line-breaking depends on child order), so invalidate measure
  // — not just arrange — for the whole reorder path.
  // This view's own internal primitive, not mViewImpl.InvalidateMeasure(): an
  // actor-side reorder is a framework-internal event, not an application call.
  InvalidateMeasure();
}

void ViewDataImpl::OnLayoutDirectionChanged(Dali::Actor /* actor */, Dali::LayoutDirection::Type /* type */)
{
  // BOTH axes, via InvalidateMeasure (which raises the arrange dirty too).
  //
  // Arrange alone would be enough for every FIRST-PARTY producer -- the direction is
  // consumed by ApplyLayoutDirection, which mirrors the x of this view's
  // non-standalone children, and no in-library measure producer sizes on it. But
  // GetEffectiveLayoutDirection() is public and OnMeasure() is virtual, so an
  // application's measure producer CAN size on the direction, and the measure cache
  // key has no direction term: invalidating arrange alone would leave such a producer
  // pinned at its pre-change measured size until some unrelated invalidation arrived.
  //
  // Closing that here rather than by contract costs nothing that matters. The
  // alternative -- a direction term in the measure cache KEY -- was rejected because
  // it would put a layout-direction read into the measure HIT predicate, which runs
  // per view per pass; this call is on the direction-CHANGE path, which runs on a
  // locale or explicit direction switch and is idle otherwise. The extra work is one
  // re-measure of the affected subtree per such switch, and in exchange no
  // application has to know that measure and arrange key on different inputs.
  //
  // Core has already filtered this signal down to the actors whose RESOLVED direction
  // actually changed, so there is no value-change guard to repeat here.
  //
  // The subtree walk is this handler's own job now: only a LAYOUT ROOT holds this
  // connection (RegisterWithLayoutController), so the per-View connections that used
  // to deliver the signal to every affected descendant individually are gone.
  // InvalidateSubtreeLayoutForDirectionChange drops the caches and raises the dirty
  // bits down the inherit chain; the InvalidateMeasure() after it is what propagates
  // upward from this node and schedules the pass.
  InvalidateSubtreeLayoutForDirectionChange();
  InvalidateMeasure();
}

// =============================================================================
// Trait Management
// =============================================================================

void ViewDataImpl::NotifyTraitsViewDestroying()
{
  for(auto& iter : mTraits)
  {
    if(iter.second)
    {
      iter.second->OnViewDestroying(&mViewImpl);
    }
  }
}

void ViewDataImpl::SetTrait(TraitId id, IntrusivePtr<TraitObject> object)
{
  Ui::View self = Ui::View::DownCast(mViewImpl.Self());

  if(id == Integration::ReservedTraitId::CORE_INTERACTION_TRAITS)
  {
    if(mCoreInteractionObject)
    {
      DALI_ASSERT_ALWAYS(false && "Core interaction trait object cannot be replaced once set");
      return;
    }
    auto* traitObject = AsCoreInteractionObject(object.Get());
    DALI_ASSERT_ALWAYS(traitObject &&
                       "Trait for ReservedTraitId::CORE_INTERACTION_TRAITS must be a CoreInteractionObject");
    mCoreInteractionObject = traitObject;
  }

  for(auto& entry : mTraits)
  {
    if(entry.first == id)
    {
      if(entry.second == object)
      {
        return;
      }
      if(entry.second)
      {
        entry.second->OnDetaching(id, self);
      }
      entry.second = object;
      if(entry.second)
      {
        entry.second->OnAttached(id, self);
      }
      OnLayoutProducerTraitChanged(id);
      return;
    }
  }

  mTraits.emplace_back(id, object);
  if(mTraits.back().second)
  {
    mTraits.back().second->OnAttached(id, self);
  }
  OnLayoutProducerTraitChanged(id);
}

void ViewDataImpl::OnLayoutProducerTraitChanged(TraitId id)
{
  // Two reserved traits carry a view's layout producers: LAYOUT_SIGNALS holds the
  // ArrangeCallback and LAYOUT_MANAGER the LayoutManager, the first two rungs of the
  // dispatch order in Arrange() (ArrangeCallback > LayoutManager > OnArrange).
  // Swapping either changes WHICH producer runs, so the derived policy bit must not
  // be left describing the one that just went away.
  //
  // The in-library mutators (SetArrangeCallback / AttachLayoutManager) already do this
  // for themselves; this covers the public Integration::View::SetTrait/RemoveTrait
  // surface, which can reach the same trait ids with no other bookkeeping. Nothing in
  // the library relies on it today -- it is here so the derived bit cannot describe
  // a producer that has just been replaced.
  //
  // The in-library mutators do also LAND here once: the first SetArrangeCallback /
  // SetMeasureCallback creates the LAYOUT_SIGNALS trait through
  // EnsureLayoutCallbacksObject -> SetTrait, and AttachLayoutManager installs
  // LAYOUT_MANAGER the same way. On that first-install path the invalidation below is
  // redundant with the mutator's own (and broader: measure, not just arrange) --
  // deliberate over-invalidation on a cold path, accepted for one funnel instead of
  // two exemption lists.
  if(id != Integration::ReservedTraitId::LAYOUT_SIGNALS &&
     id != Integration::ReservedTraitId::LAYOUT_MANAGER)
  {
    return;
  }

  // A LAYOUT_SIGNALS swap replaces the callback and its policy. Reset the policy
  // to ArrangePolicy::IF_CHANGED before deriving the active producer again.
  if(id == Integration::ReservedTraitId::LAYOUT_SIGNALS)
  {
    mArrangeCallbackAlways = false;
  }

  RefreshArrangeProducerPolicy();

  // Pair the change with an invalidation so a view that has already published an entry
  // cannot be served from it under the new producer.
  //
  // The MEASURE axis has to go too, and that is why this is InvalidateMeasure() rather
  // than InvalidateArrange(): both trait ids carry a measure producer as well as an
  // arrange one. LAYOUT_MANAGER supplies LayoutManager::Measure(), and LAYOUT_SIGNALS
  // holds the MeasureCallback and the ArrangeCallback in ONE LayoutCallbacksObject, so
  // removing it removes both. Leaving the measured slot cached is worse than leaving the
  // arranged one: the slot is what every ancestor arranges FROM, so a stale slot
  // survives as geometry after the view's own arrange has been recomputed.
  // InvalidateMeasure() supersedes InvalidateArrange() here -- it clears both cache bits
  // and raises both dirty bits.
  //
  // Gated exactly as in SetArrangePolicy(), and for the same reason: this can run before
  // the CustomActor handle exists (the first SetMeasureCallback/SetArrangeCallback
  // creates the LAYOUT_SIGNALS trait) and the invalidation walk dereferences Self().
  // Neither cache bit can be true without a handle, because only a completed pass sets
  // them, so the gate cannot suppress a needed invalidation.
  if(mMeasureCacheValid || mArrangeCacheValid)
  {
    InvalidateMeasure();
  }
}

IntrusivePtr<TraitObject> ViewDataImpl::GetTrait(TraitId id) const
{
  for(auto& entry : mTraits)
  {
    if(entry.first == id)
    {
      return entry.second;
    }
  }
  return IntrusivePtr<TraitObject>();
}

bool ViewDataImpl::RemoveTrait(TraitId id)
{
  if(id == Integration::ReservedTraitId::CORE_INTERACTION_TRAITS)
  {
    DALI_ASSERT_ALWAYS(false && "Core interaction trait object cannot be removed once set");
    return false;
  }

  for(auto it = mTraits.begin(); it != mTraits.end(); ++it)
  {
    if(it->first == id)
    {
      Ui::View self = Ui::View::DownCast(mViewImpl.Self());
      if(it->second)
      {
        it->second->OnDetaching(id, self);
      }
      mTraits.erase(it);
      OnLayoutProducerTraitChanged(id);
      return true;
    }
  }
  return false;
}

void ViewDataImpl::SetAttachment(AttachmentId id, UniqueAny attachment)
{
  if(!mAttachments)
  {
    mAttachments = std::make_unique<AttachmentContainer>();
  }
  mAttachments->SetAttachment(id, Dali::Move(attachment));
}

bool ViewDataImpl::RemoveAttachment(AttachmentId id)
{
  return mAttachments ? mAttachments->RemoveAttachment(id) : false;
}

UniqueAny ViewDataImpl::DetachAttachment(AttachmentId id)
{
  return mAttachments ? mAttachments->DetachAttachment(id) : UniqueAny();
}

UniqueAny* ViewDataImpl::GetAttachment(AttachmentId id)
{
  return mAttachments ? mAttachments->GetAttachment(id) : nullptr;
}

const UniqueAny* ViewDataImpl::GetAttachment(AttachmentId id) const
{
  return mAttachments ? mAttachments->GetAttachment(id) : nullptr;
}

void ViewDataImpl::SetState(ViewState stateToChange, bool on, InputEvent cause)
{
  SetState(on ? ViewState::NORMAL : stateToChange,
           on ? stateToChange : ViewState::NORMAL,
           cause);
}

void ViewDataImpl::SetState(ViewState statesToClear, ViewState statesToSet, InputEvent cause)
{
  // NOTE Orthogonal state constraint: Disabled is mutually exclusive with Focused and Pressed.
  // Clear them immediately rather than waiting for potentially late system events.

  // NOTE that when the view is focused and user sets `view.SetEnabled(false)`,
  // the event squence will be: "Focused out" -> "Enabled changed".

  ViewState prev = mState;

  mState = mState - statesToClear + statesToSet;

  // NOTE Handle orthogonal state constraint
  // When DISABLED added,
  // - PRESSED needs to be cleaned immediately
  // - FOCUSED should have gone already (ASSERT(!mState.Contains(FOCUSED)))
  // When PSEUDO_DISABLED added,
  // - PRESSED needs to be cleaned immediately
  // - FOCUSED can exist
  if(statesToSet.IsAnyDisabled())
  {
    mState = mState - ViewState::PRESSED - ViewState::HOVERED;
  }

  // NOTE Handle orthogonal state constraint
  // This is the case that the focus has gone because it turned disabled.
  // (but disabled state hasn't dispatched yet)
  // -> Immediately update states at once.
  if(statesToClear.Contains(ViewState::FOCUSED))
  {
    mState = mState - ViewState::FOCUS_INDICATED;

    if(!mViewImpl.Self().IsEnabled())
    {
      mState = mState - ViewState::PRESSED + ViewState::DISABLED;
    }
  }

  if(mState != prev)
  {
    const bool pressedClearedByDisabled = prev.Contains(ViewState::PRESSED) && !mState.Contains(ViewState::PRESSED) && mState.IsAnyDisabled();
    const bool hoveredClearedByDisabled = prev.Contains(ViewState::HOVERED) && !mState.Contains(ViewState::HOVERED) && mState.IsAnyDisabled();

    if(pressedClearedByDisabled || hoveredClearedByDisabled)
    {
      cause = cause ? cause.WithCancellation() : InputEvent::Programmatic().WithCancellation();
    }

    View self = View::DownCast(mViewImpl.Self());
    ViewStateManager::Get().NotifyStateChanged(self, prev, mState, cause);

    if(pressedClearedByDisabled || hoveredClearedByDisabled)
    {
      if(auto* traitObject = GetCoreInteractionObject())
      {
        if(pressedClearedByDisabled)
        {
          traitObject->OnPressedClearedByViewState(self, cause);
        }

        if(hoveredClearedByDisabled)
        {
          traitObject->OnHoveredClearedByViewState(self, cause);
        }
      }
    }
  }
}

void ViewDataImpl::SetNamedStateObserver(const Dali::String& id, Dali::ConnectionTrackerInterface* tracker, CallbackBase* callback)
{
  auto* existing = dynamic_cast<StateHandlerTrait*>(GetTrait(Integration::ReservedTraitId::STATE_HANDLER_TRAIT).Get());

  if(!existing)
  {
    IntrusivePtr<TraitObject> stateHandlerTrait(StateHandlerTrait::New());
    existing = static_cast<StateHandlerTrait*>(stateHandlerTrait.Get());
    SetTrait(Integration::ReservedTraitId::STATE_HANDLER_TRAIT, stateHandlerTrait);
  }

  existing->Set(id.CStr(), tracker, callback);
}

bool ViewDataImpl::UnsetNamedStateObserver(const Dali::String& id)
{
  auto* existing = dynamic_cast<StateHandlerTrait*>(GetTrait(Integration::ReservedTraitId::STATE_HANDLER_TRAIT).Get());
  if(!existing)
  {
    return false;
  }

  return existing->Unset(id.CStr());
}

bool ViewDataImpl::UnsetNamedStateObserverIfNotExecuting(const Dali::String& id)
{
  auto* existing = dynamic_cast<StateHandlerTrait*>(GetTrait(Integration::ReservedTraitId::STATE_HANDLER_TRAIT).Get());
  if(!existing)
  {
    return false;
  }

  return existing->UnsetIfNotExecuting(id.CStr());
}

Internal::CoreInteractionObject* ViewDataImpl::GetCoreInteractionObject() const
{
  return mCoreInteractionObject;
}

ViewDataImpl& ViewDataImpl::Get(ViewImpl& viewImpl)
{
  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread() && "Must be called from the event thread!");

  return viewImpl.GetViewDataImpl();
}

const ViewDataImpl& ViewDataImpl::Get(const ViewImpl& viewImpl)
{
  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread() && "Must be called from the event thread!");

  return viewImpl.GetViewDataImpl();
}

ViewDataImpl::VisualResourceReadySignalType& ViewDataImpl::VisualResourceReadySignal()
{
  return EnsureResourceReadyData().visualResourceReadySignal;
}

void ViewDataImpl::VisualResourceReady(Property::Index index)
{
  if(mResourceReadyData)
  {
    mResourceReadyData->visualResourceReadySignal.Emit(index);
  }
}

void ViewDataImpl::ResourceReady()
{
  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread() && "Must be called from the event thread!");

  // Emit signal if all enabled visuals registered by the view are ready or there are no visuals.
  if(DALI_LIKELY(mVisualData) && mVisualData->IsResourceReady())
  {
    EmitResourceReadySignal();
  }
}

void ViewDataImpl::RegisterVisual(Property::Index index, Ui::Integration::Visual::Base& visual)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    EnsureVisualData().RegisterVisual(index, visual);
  }
}

void ViewDataImpl::RegisterVisual(Property::Index index, Ui::Integration::Visual::Base& visual, int depthIndex)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    EnsureVisualData().RegisterVisual(index, visual, depthIndex);
  }
}

void ViewDataImpl::RegisterVisual(Property::Index index, Ui::Integration::Visual::Base& visual, bool enabled)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    EnsureVisualData().RegisterVisual(index, visual, enabled);
  }
}

void ViewDataImpl::RegisterVisual(Property::Index index, Ui::Integration::Visual::Base& visual, bool enabled, int depthIndex)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    EnsureVisualData().RegisterVisual(index, visual, enabled, depthIndex);
  }
}

void ViewDataImpl::UnregisterVisual(Property::Index index)
{
  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->UnregisterVisual(index);
  }
}

Ui::Integration::Visual::Base ViewDataImpl::GetVisual(Property::Index index) const
{
  return Ui::Integration::Visual::Base(GetVisualImplPtr(index));
}

Ui::Integration::Visual::Base ViewDataImpl::GetPreviousVisual(Property::Index index) const
{
  return mVisualData ? mVisualData->GetPreviousVisual(index) : Ui::Integration::Visual::Base();
}

Ui::Internal::Visual::Base* ViewDataImpl::GetVisualImplPtr(Property::Index index) const
{
  if(DALI_LIKELY(mVisualData))
  {
    return mVisualData->GetVisualImplPtr(index);
  }
  return nullptr;
}

bool ViewDataImpl::IsResourceReady() const
{
  if(DALI_LIKELY(mVisualData))
  {
    return mVisualData->IsResourceReady();
  }
  return true;
}

void ViewDataImpl::OnSceneConnection()
{
  Actor self = mViewImpl.Self();
  DALI_LOG_INFO(gLogFilter, Debug::Verbose, "View::OnSceneConnection number of registered visuals(%d)\n",
                mVisualData ? mVisualData->mVisuals.Size() : 0u);

  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->ConnectScene(self);
  }

  if(self.GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE) && mRenderEffectData && mRenderEffectData->offscreenRendering)
  {
    mRenderEffectData->offscreenRendering->SetOwnerView(Ui::View(mViewImpl.GetOwner()));
  }
}

void ViewDataImpl::OnSceneDisconnection()
{
  DALI_LOG_INFO(gLogFilter, Debug::Verbose, "View::OnSceneDisconnection number of registered visuals(%d)\n",
                mVisualData ? mVisualData->mVisuals.Size() : 0u);

  if(DALI_LIKELY(mVisualData))
  {
    Actor self = mViewImpl.Self();
    mVisualData->ClearScene(self);
  }

  if(mRenderEffectData && mRenderEffectData->offscreenRendering)
  {
    mRenderEffectData->offscreenRendering->ClearOwnerView();
  }
}

void ViewDataImpl::EnableCornerPropertiesOverridden(Ui::Integration::Visual::Base& visual, bool enable,
                                                    Dali::Constraint cornerRadiusConstraint)
{
  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->EnableCornerPropertiesOverridden(visual, enable, cornerRadiusConstraint);
  }
}

void ViewDataImpl::EnableVisual(Property::Index index, bool enable)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    EnsureVisualData().EnableVisual(index, enable);
  }
}

bool ViewDataImpl::IsVisualEnabled(Property::Index index) const
{
  if(DALI_LIKELY(mVisualData))
  {
    return mVisualData->IsVisualEnabled(index);
  }
  return false;
}

Ui::Visual::ResourceStatus ViewDataImpl::GetVisualResourceStatus(Property::Index index) const
{
  if(DALI_LIKELY(mVisualData))
  {
    return mVisualData->GetVisualResourceStatus(index);
  }
  // Null now also means "enabled, but no visual has been touched yet", and for THAT view
  // the allocated-but-empty context this replaces answered PREPARING -- VisualData's own
  // FindVisual-miss fallback. Only a DISABLE_VISUALS view -- or a query made before the
  // owner handle exists, when the pre-lazy code had no context either -- keeps the READY
  // answer.
  return CanUseVisuals() ? Ui::Visual::ResourceStatus::PREPARING : Ui::Visual::ResourceStatus::READY;
}

void ViewDataImpl::DoAction(Dali::Property::Index visualIndex, Dali::Property::Index actionId,
                            const Dali::Property::Value& attributes)
{
  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->DoAction(visualIndex, actionId, attributes);
  }
}

void ViewDataImpl::DoActionExtension(Dali::Property::Index visualIndex, Dali::Property::Index actionId,
                                     const Dali::Any& attributes)
{
  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->DoActionExtension(visualIndex, actionId, attributes);
  }
}

bool ViewDataImpl::AddVisualObject(Dali::Ui::VisualBase visualBase, Dali::Ui::Visual::DepthLayer internalDepthLayer)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    return EnsureVisualData().AddVisualObject(visualBase, internalDepthLayer);
  }
  return false;
}

bool ViewDataImpl::AddShadowVisualObject(Dali::Ui::VisualBase visualBase, Dali::Ui::Visual::DepthLayer internalDepthLayer)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    return EnsureVisualData().AddShadowVisualObject(visualBase, internalDepthLayer);
  }
  return false;
}

void ViewDataImpl::RemoveVisualObject(Dali::Ui::VisualBase visualBase)
{
  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->RemoveVisualObject(visualBase);
  }
}

uint32_t ViewDataImpl::GetVisualObjectCount(Dali::Ui::Visual::DepthLayer internalDepthLayer) const
{
  if(DALI_LIKELY(mVisualData))
  {
    return mVisualData->GetVisualObjectCount(internalDepthLayer);
  }
  return 0u;
}

Dali::Ui::VisualBase ViewDataImpl::GetVisualObjectAt(Dali::Ui::Visual::DepthLayer internalDepthLayer, uint32_t siblingOrder) const
{
  if(DALI_LIKELY(mVisualData))
  {
    return mVisualData->GetVisualObjectAt(internalDepthLayer, siblingOrder);
  }
  return Dali::Ui::VisualBase();
}

void ViewDataImpl::SetProperty(BaseObject* object, Property::Index index, const Property::Value& value)
{
  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread() && "Must be called from the event thread!");

  // Two casts, and each one earns its place.
  //
  // The HANDLE cast stops at CustomActor rather than going on to Ui::View: it is
  // unavoidable (Dali::Internal::CustomActor is not a complete type outside dali-core),
  // but the View handle the old code built on top of it was not -- that was a second
  // handle and a reference-count round trip on every event-side property write, and
  // `custom` is all the CORNER_RADIUS / CORNER_SQUARENESS re-entries below need.
  //
  // The IMPL cast stays a dynamic_cast in EVERY build. The resolution rules make it
  // near-certain to succeed -- these callbacks are registered only on the View type
  // (DALI_TYPE_REGISTRATION_BEGIN_FULL above), and dali-core resolves a CustomActor's
  // TypeInfo from the RTTI of its own CustomActorImpl: an impl that is neither a
  // registered View descendant nor an unregistered ViewImpl subclass (those resolve
  // as Ui::View through ViewImpl's GetTypeRegistrationFallback override) falls back to
  // the plain CustomActor type whose base chain never reaches here. But the type
  // registry does NOT verify that a registered inheritance chain matches the actual
  // C++ one, so an impl falsely registered as a View descendant is reachable. Under
  // the old Ui::View::DownCast that was a silent no-op; a static_cast would make it
  // release-build undefined behaviour. Failing silently, as before, is worth one
  // dynamic_cast on the scripting / styling route.
  Dali::CustomActor custom      = Dali::CustomActor::DownCast(BaseHandle(object));
  ViewImpl*         viewImplPtr = custom ? dynamic_cast<ViewImpl*>(&custom.GetImplementation()) : nullptr;

  if(viewImplPtr)
  {
    ViewImpl& viewImpl(*viewImplPtr);

    switch(index)
    {
      case Ui::View::Property::LEFT_FOCUSABLE_VIEW_ID:
      {
        int focusId;
        if(value.Get(focusId))
        {
          viewImpl.GetViewDataImpl().EnsureFocusNavigationData().leftId = focusId;
        }
      }
      break;

      case Ui::View::Property::RIGHT_FOCUSABLE_VIEW_ID:
      {
        int focusId;
        if(value.Get(focusId))
        {
          viewImpl.GetViewDataImpl().EnsureFocusNavigationData().rightId = focusId;
        }
      }
      break;

      case Ui::View::Property::UP_FOCUSABLE_VIEW_ID:
      {
        int focusId;
        if(value.Get(focusId))
        {
          viewImpl.GetViewDataImpl().EnsureFocusNavigationData().upId = focusId;
        }
      }
      break;

      case Ui::View::Property::DOWN_FOCUSABLE_VIEW_ID:
      {
        int focusId;
        if(value.Get(focusId))
        {
          viewImpl.GetViewDataImpl().EnsureFocusNavigationData().downId = focusId;
        }
      }
      break;

      case Ui::Integration::View::Property::BACKGROUND:
      {
        std::string          url;
        Vector4              color;
        const Property::Map* map = value.GetMap();
        ViewDataImpl::Get(viewImpl).ClearBackgroundBinding();
        if(map && !map->Empty())
        {
          viewImpl.GetViewDataImpl().SetBackground(*map);
        }
        else if(GetStdString(value, url))
        {
          viewImpl.GetViewDataImpl().SetBackground(CreateImageVisualPropertyMap(Dali::String(url.c_str())));
        }
        else if(value.Get(color))
        {
          viewImpl.GetViewDataImpl().SetBackground(CreateColorVisualPropertyMap(color));
        }
        else
        {
          // The background is an empty property map, so unregister the background visual.
          viewImpl.GetViewDataImpl().UnregisterVisual(Ui::Integration::View::Property::BACKGROUND);
        }
        break;
      }

      case Ui::View::Property::MARGIN:
      {
        Insets marginInsets;
        if(GetInsetsFromPropertyValue(value, marginInsets))
        {
          ViewDataImpl& dataImpl = viewImpl.GetViewDataImpl();
          if(dataImpl.mMargin != marginInsets)
          {
            dataImpl.mMargin = marginInsets;
            dataImpl.InvalidateMeasure();
          }
        }
        break;
      }

      case Ui::View::Property::PADDING:
      {
        Insets paddingInsets;
        if(GetInsetsFromPropertyValue(value, paddingInsets))
        {
          ViewDataImpl& dataImpl = viewImpl.GetViewDataImpl();
          if(dataImpl.mPadding != paddingInsets)
          {
            dataImpl.mPadding = paddingInsets;
            dataImpl.InvalidateMeasure();
          }
        }
        break;
      }

      case Ui::Integration::View::Property::SHADOW:
      {
        const Property::Map* map = value.GetMap();
        if(map && !map->Empty())
        {
          viewImpl.GetViewDataImpl().SetShadow(*map);
        }
        else
        {
          // The shadow is an empty property map, so clear the whole shadow stack.
          viewImpl.GetViewDataImpl().ClearShadow();
        }
        break;
      }

      case Ui::View::Property::DISPATCH_KEY_EVENTS:
      {
        bool dispatch;
        if(value.Get(dispatch))
        {
          viewImpl.GetViewDataImpl().mDispatchKeyEvents = dispatch;
        }
        break;
      }

      case Ui::View::Property::CLOCKWISE_FOCUSABLE_VIEW_ID:
      {
        int focusId;
        if(value.Get(focusId))
        {
          viewImpl.GetViewDataImpl().EnsureFocusNavigationData().clockwiseId = focusId;
        }
        break;
      }
      case Ui::View::Property::COUNTER_CLOCKWISE_FOCUSABLE_VIEW_ID:
      {
        int focusId;
        if(value.Get(focusId))
        {
          viewImpl.GetViewDataImpl().EnsureFocusNavigationData().counterClockwiseId = focusId;
        }
        break;
      }
      case Ui::View::Property::FORWARD_FOCUSABLE_VIEW_ID:
      {
        int focusId;
        if(value.Get(focusId))
        {
          viewImpl.GetViewDataImpl().EnsureFocusNavigationData().forwardId = focusId;
        }
        break;
      }
      case Ui::View::Property::BACKWARD_FOCUSABLE_VIEW_ID:
      {
        int focusId;
        if(value.Get(focusId))
        {
          viewImpl.GetViewDataImpl().EnsureFocusNavigationData().backwardId = focusId;
        }
        break;
      }

      case Ui::Integration::View::Property::INNER_SHADOW:
      {
        const Property::Map* map = value.GetMap();
        if(map && !map->Empty())
        {
          viewImpl.GetViewDataImpl().SetInnerShadow(*map);
        }
        else
        {
          // The shadow is an empty property map, so we should clear the inner shadow
          viewImpl.GetViewDataImpl().ClearInnerShadow();
        }
        break;
      }

      case Ui::Integration::View::Property::BORDERLINE:
      {
        viewImpl.GetViewDataImpl().ClearGradientColorBinding(BORDERLINE_GRADIENT_BINDING_ID);
        viewImpl.GetViewDataImpl().mBorderlineUsesGradient = false;
        viewImpl.GetViewDataImpl().mBorderlineGradient     = Gradient::Base();
        const Property::Map* map                           = value.GetMap();
        if(map && !map->Empty())
        {
          viewImpl.GetViewDataImpl().SetBorderline(*map, true, false);
        }
        else
        {
          // The shadow is an empty property map, so we should clear the inner shadow
          viewImpl.GetViewDataImpl().ClearBorderline();
        }
        break;
      }
      case Ui::View::Property::CORNER_RADIUS:
      {
        float radiusFloat = 0.0f;
        if(value.Get(radiusFloat))
        {
          // Re-enter through the handle we already hold. Handle::SetProperty is not
          // hidden or overridden by Ui::View, so this is the same Object::SetProperty
          // the Ui::View handle used to reach -- one fewer handle, same dispatch.
          custom.SetProperty(Ui::View::Property::CORNER_RADIUS,
                             Vector4(radiusFloat, radiusFloat, radiusFloat, radiusFloat));
          break;
        }

        Vector4 radius;
        if(value.Get(radius))
        {
          // Gated on CanUseVisuals(), not on the context already existing:
          // NotifyConstraintPropertyChanged flips the corner first-time latches even with
          // zero visuals registered, so a corner write made BEFORE any background must keep
          // today's latch timeline rather than be dropped until the first visual arrives.
          if(DALI_LIKELY(viewImpl.GetViewDataImpl().CanUseVisuals()))
          {
            viewImpl.GetViewDataImpl().EnsureVisualData().NotifyConstraintPropertyChanged(Ui::View::Property::CORNER_RADIUS,
                                                                                          false);
          }
          viewImpl.GetViewDataImpl().UpdateCornerRadius();
        }
        break;
      }

      case Ui::View::Property::CORNER_RADIUS_POLICY:
      {
        int policy;
        if(value.Get(policy))
        {
          // Gated on CanUseVisuals(), not on the context already existing:
          // NotifyConstraintPropertyChanged flips the corner first-time latches even with
          // zero visuals registered, so a corner write made BEFORE any background must keep
          // today's latch timeline rather than be dropped until the first visual arrives.
          if(DALI_LIKELY(viewImpl.GetViewDataImpl().CanUseVisuals()))
          {
            viewImpl.GetViewDataImpl().EnsureVisualData().NotifyConstraintPropertyChanged(Ui::View::Property::CORNER_RADIUS_POLICY,
                                                                                          false);
          }
          viewImpl.GetViewDataImpl().UpdateCornerRadius();
        }
        break;
      }

      case Ui::View::Property::CORNER_SQUARENESS:
      {
        float squarenessFloat = 0.0f;
        if(value.Get(squarenessFloat))
        {
          // Same re-entry as CORNER_RADIUS above.
          custom.SetProperty(Ui::View::Property::CORNER_SQUARENESS,
                             Vector4(squarenessFloat, squarenessFloat, squarenessFloat, squarenessFloat));
          break;
        }

        Vector4 squareness;
        if(value.Get(squareness))
        {
          // Gated on CanUseVisuals(), not on the context already existing:
          // NotifyConstraintPropertyChanged flips the corner first-time latches even with
          // zero visuals registered, so a corner write made BEFORE any background must keep
          // today's latch timeline rather than be dropped until the first visual arrives.
          if(DALI_LIKELY(viewImpl.GetViewDataImpl().CanUseVisuals()))
          {
            viewImpl.GetViewDataImpl().EnsureVisualData().NotifyConstraintPropertyChanged(Ui::View::Property::CORNER_SQUARENESS,
                                                                                          false);
          }
          viewImpl.GetViewDataImpl().UpdateCornerRadius();
        }
        break;
      }

      case Ui::View::Property::BORDERLINE_WIDTH:
      {
        float width;
        if(value.Get(width))
        {
          viewImpl.GetViewDataImpl().UpdateBorderline();
        }
        break;
      }

      case Ui::View::Property::BORDERLINE_COLOR:
      {
        Vector4 color;
        if(value.Get(color))
        {
          viewImpl.GetViewDataImpl().UpdateBorderline();
        }
        break;
      }

      case Ui::View::Property::BORDERLINE_OFFSET:
      {
        float offset;
        if(value.Get(offset))
        {
          viewImpl.GetViewDataImpl().UpdateBorderline();
        }
        break;
      }

      case VIEW_EFFECTIVE_SCALE_PROPERTY_INDEX:
      {
        ViewDataImpl& dataImpl = viewImpl.GetViewDataImpl();

        // This is the single funnel for EVERY event-side write of the property --
        // the framework's own push from Measure() and any external clobber alike,
        // because dali-core routes a registered animatable property's writes
        // through its set function. So it is the one place that can retract the
        // actor-side sync bit, and retracting it is what keeps Measure()'s
        // corrective push reachable on a cache HIT (see the gate there). Measure()
        // sets the bit AFTER its own SetProperty, so this clear does not fight it.
        dataImpl.mEffectiveScaleActorSynced = false;

        // Re-run the APPLY_ONCE corner-radius constraints of the borderline and the inner shadows,
        // whose RELATIVE branch reads this property. No visual context means no such constraint.
        if(dataImpl.mVisualData)
        {
          dataImpl.mVisualData->NotifyConstraintPropertyChanged(VIEW_EFFECTIVE_SCALE_PROPERTY_INDEX, false);
        }

        // We don't need to hold data for it. But need to apply fitting mode now.
        dataImpl.SizeOrUiScaleChanged();
        break;
      }

      // The two REQUESTED_* cases keep ONLY the type-coercion half here -- the part a
      // C++ setter, which already holds a float, does not need. Everything after it
      // (validation, sentinel snap, change guard, invalidation, parentless-leaf apply)
      // lives in ViewDataImpl::ApplyRequested*, the single implementation both routes
      // share, so the scripting route and Ui::GetImpl(view).SetRequested*() cannot
      // drift. IsValidRequestedSize moved INSIDE Apply*, so the composed predicate
      // `value.Get(w) && IsValidRequestedSize(w)` is preserved exactly.
      case Ui::View::Property::REQUESTED_WIDTH:
      {
        float width;
        if(value.Get(width))
        {
          viewImpl.GetViewDataImpl().ApplyRequestedWidth(width);
        }
        break;
      }

      case Ui::View::Property::REQUESTED_HEIGHT:
      {
        float height;
        if(value.Get(height))
        {
          viewImpl.GetViewDataImpl().ApplyRequestedHeight(height);
        }
        break;
      }

      case Ui::View::Property::MINIMUM_WIDTH:
      {
        float width;
        if(value.Get(width) && IsValidSizeBound(width))
        {
          ViewDataImpl& dataImpl = viewImpl.GetViewDataImpl();
          if(!FloatEqual(dataImpl.GetMinimumWidth(), width))
          {
            dataImpl.EnsureSizeConstraints().minWidth = width;
            dataImpl.InvalidateMeasure();
          }
        }
        break;
      }

      case Ui::View::Property::MINIMUM_HEIGHT:
      {
        float height;
        if(value.Get(height) && IsValidSizeBound(height))
        {
          ViewDataImpl& dataImpl = viewImpl.GetViewDataImpl();
          if(!FloatEqual(dataImpl.GetMinimumHeight(), height))
          {
            dataImpl.EnsureSizeConstraints().minHeight = height;
            dataImpl.InvalidateMeasure();
          }
        }
        break;
      }

      case Ui::View::Property::MAXIMUM_WIDTH:
      {
        float width;
        if(value.Get(width) && IsValidSizeBound(width))
        {
          ViewDataImpl& dataImpl = viewImpl.GetViewDataImpl();
          if(!FloatEqual(dataImpl.GetMaximumWidth(), width))
          {
            dataImpl.EnsureSizeConstraints().maxWidth = width;
            dataImpl.InvalidateMeasure();
          }
        }
        break;
      }

      case Ui::View::Property::MAXIMUM_HEIGHT:
      {
        float height;
        if(value.Get(height) && IsValidSizeBound(height))
        {
          ViewDataImpl& dataImpl = viewImpl.GetViewDataImpl();
          if(!FloatEqual(dataImpl.GetMaximumHeight(), height))
          {
            dataImpl.EnsureSizeConstraints().maxHeight = height;
            dataImpl.InvalidateMeasure();
          }
        }
        break;
      }

      case Ui::View::Property::LAYOUT_MODE:
      {
        int modeValue;
        if(value.Get(modeValue))
        {
          ViewDataImpl&  dataImpl = viewImpl.GetViewDataImpl();
          Ui::LayoutMode mode     = static_cast<Ui::LayoutMode>(modeValue);
          if(dataImpl.mLayoutMode != mode)
          {
            const bool wasStandalone = (dataImpl.mLayoutMode == Ui::LayoutMode::STANDALONE);
            dataImpl.mLayoutMode     = mode;
            Ui::View parentView      = dataImpl.GetParentView();

            if(wasStandalone && parentView)
            {
              // STANDALONE -> DEFAULT under a View parent: the view is no longer its own
              // layout root. Narrow cancellation of the automatic self-registration only
              // (no generation advance, no completion tombstones, no collector scrub, no
              // dispatcher notification): the view stays alive and on scene, and the
              // parent InvalidateMeasure() below supplies the new owner chain. A pending
              // self turn that a batch already collected is skipped at its tracked check.
              // A view with no View parent stays a root and keeps both registrations.
              LayoutController::ReleaseLayoutRootInternal(&viewImpl);
              Ui::Extension::LayoutScaleManager layoutScaleManager = Ui::Extension::LayoutScaleManager::Get();
              GetImpl(layoutScaleManager).UnregisterLayoutRoot(Ui::View::DownCast(viewImpl.Self()));
            }

            // Both directions: a propagation record written while the view had its
            // previous root identity must not short-circuit the walk below (the record
            // check in InvalidateMeasure). DEFAULT -> STANDALONE would otherwise never
            // reach the self-registration branch after an on-scene Add in the same
            // generation, and STANDALONE -> DEFAULT would skip a walk whose
            // self-registration was just cancelled. Only records are retired; a live
            // cache KEY is never overwritten.
            dataImpl.RetirePropagationRecords();
            dataImpl.InvalidateMeasure();

            // A layout-mode transition (DEFAULT <-> STANDALONE) changes
            // whether this view contributes to the parent's measure/arrange.
            // The parent's cached result is now stale in either direction,
            // so explicitly invalidate the parent. This is needed because
            // the self.InvalidateMeasure() above may no longer propagate
            // (e.g. after transitioning to STANDALONE this view becomes a
            // layout boundary and stops propagation).
            if(parentView)
            {
              ViewDataImpl::Get(GetImpl(parentView)).InvalidateMeasure();
            }
          }
        }
        break;
      }

      case Ui::View::Property::FOCUS_GROUP:
      {
        bool isFocusGroup;
        if(value.Get(isFocusGroup))
        {
          viewImpl.GetViewDataImpl().mIsFocusGroup = isFocusGroup;
        }
        break;
      }
    }
  }
}

Property::Value ViewDataImpl::GetProperty(BaseObject* object, Property::Index index)
{
  DALI_ASSERT_ALWAYS(Dali::Adaptor::IsEventThread() && "Must be called from the event thread!");

  Property::Value value;

  // See the equivalent note in SetProperty above.
  Dali::CustomActor custom      = Dali::CustomActor::DownCast(BaseHandle(object));
  ViewImpl*         viewImplPtr = custom ? dynamic_cast<ViewImpl*>(&custom.GetImplementation()) : nullptr;

  if(viewImplPtr)
  {
    ViewImpl& viewImpl(*viewImplPtr);

    switch(index)
    {
      case Ui::View::Property::LEFT_FOCUSABLE_VIEW_ID:
      {
        value = viewImpl.GetViewDataImpl().GetFocusNavigationId(&FocusNavigationData::leftId);
        break;
      }

      case Ui::View::Property::RIGHT_FOCUSABLE_VIEW_ID:
      {
        value = viewImpl.GetViewDataImpl().GetFocusNavigationId(&FocusNavigationData::rightId);
        break;
      }

      case Ui::View::Property::UP_FOCUSABLE_VIEW_ID:
      {
        value = viewImpl.GetViewDataImpl().GetFocusNavigationId(&FocusNavigationData::upId);
        break;
      }

      case Ui::View::Property::DOWN_FOCUSABLE_VIEW_ID:
      {
        value = viewImpl.GetViewDataImpl().GetFocusNavigationId(&FocusNavigationData::downId);
        break;
      }

      case Ui::Integration::View::Property::BACKGROUND:
      {
        Property::Map map;

        if(DALI_LIKELY(viewImpl.GetViewDataImpl().mVisualData))
        {
          const Ui::Internal::Visual::Base* visualImplPtr =
            viewImpl.GetViewDataImpl().mVisualData->GetVisualImplPtr(Ui::Integration::View::Property::BACKGROUND);
          if(visualImplPtr)
          {
            visualImplPtr->CreatePropertyMap(map);
          }
        }

        value = map;
        break;
      }

      case Ui::View::Property::MARGIN:
      {
        value = ToVector4(viewImpl.GetMargin());
        break;
      }

      case Ui::View::Property::PADDING:
      {
        value = ToVector4(viewImpl.GetPadding());
        break;
      }

      case Ui::Integration::View::Property::SHADOW:
      {
        Property::Map map;

        if(DALI_LIKELY(viewImpl.GetViewDataImpl().mVisualData))
        {
          Ui::Integration::Visual::Base visual = viewImpl.GetViewDataImpl().mVisualData->GetVisual(Ui::Integration::View::Property::SHADOW);
          if(visual)
          {
            visual.CreatePropertyMap(map);
          }
        }

        value = map;
        break;
      }

      case Ui::View::Property::DISPATCH_KEY_EVENTS:
      {
        value = viewImpl.GetViewDataImpl().mDispatchKeyEvents;
        break;
      }

      case Ui::View::Property::CLOCKWISE_FOCUSABLE_VIEW_ID:
      {
        value = viewImpl.GetViewDataImpl().GetFocusNavigationId(&FocusNavigationData::clockwiseId);
        break;
      }

      case Ui::View::Property::COUNTER_CLOCKWISE_FOCUSABLE_VIEW_ID:
      {
        value = viewImpl.GetViewDataImpl().GetFocusNavigationId(&FocusNavigationData::counterClockwiseId);
        break;
      }

      case Ui::View::Property::FORWARD_FOCUSABLE_VIEW_ID:
      {
        value = viewImpl.GetViewDataImpl().GetFocusNavigationId(&FocusNavigationData::forwardId);
        break;
      }

      case Ui::View::Property::BACKWARD_FOCUSABLE_VIEW_ID:
      {
        value = viewImpl.GetViewDataImpl().GetFocusNavigationId(&FocusNavigationData::backwardId);
        break;
      }

      case Ui::Integration::View::Property::INNER_SHADOW:
      {
        Property::Map map;

        if(DALI_LIKELY(viewImpl.GetViewDataImpl().mVisualData))
        {
          Ui::Integration::Visual::Base visual = viewImpl.GetViewDataImpl().mVisualData->GetVisual(Ui::Integration::View::Property::INNER_SHADOW);
          if(visual)
          {
            visual.CreatePropertyMap(map);
          }
        }

        value = map;
        break;
      }

      case Ui::Integration::View::Property::BORDERLINE:
      {
        Property::Map map;

        if(DALI_LIKELY(viewImpl.GetViewDataImpl().mVisualData))
        {
          Ui::Integration::Visual::Base visual = viewImpl.GetViewDataImpl().mVisualData->GetVisual(Ui::Integration::View::Property::BORDERLINE);
          if(visual)
          {
            visual.CreatePropertyMap(map);
          }
        }

        value = map;
        break;
      }

      case Ui::View::Property::REQUESTED_WIDTH:
      {
        value = viewImpl.GetViewDataImpl().mRequestedWidth;
        break;
      }

      case Ui::View::Property::REQUESTED_HEIGHT:
      {
        value = viewImpl.GetViewDataImpl().mRequestedHeight;
        break;
      }

      case Ui::View::Property::MINIMUM_WIDTH:
      {
        value = viewImpl.GetViewDataImpl().GetMinimumWidth();
        break;
      }

      case Ui::View::Property::MINIMUM_HEIGHT:
      {
        value = viewImpl.GetViewDataImpl().GetMinimumHeight();
        break;
      }

      case Ui::View::Property::MAXIMUM_WIDTH:
      {
        value = viewImpl.GetViewDataImpl().GetMaximumWidth();
        break;
      }

      case Ui::View::Property::MAXIMUM_HEIGHT:
      {
        value = viewImpl.GetViewDataImpl().GetMaximumHeight();
        break;
      }

      case Ui::View::Property::LAYOUT_MODE:
      {
        value = static_cast<int>(viewImpl.GetViewDataImpl().mLayoutMode);
        break;
      }

      case Ui::View::Property::FOCUS_GROUP:
      {
        value = viewImpl.GetViewDataImpl().mIsFocusGroup;
        break;
      }

      case Ui::View::Property::CORNER_RADIUS:
      case Ui::View::Property::CORNER_RADIUS_POLICY:
      case Ui::View::Property::CORNER_SQUARENESS:
      case Ui::View::Property::BORDERLINE_WIDTH:
      case Ui::View::Property::BORDERLINE_COLOR:
      case Ui::View::Property::BORDERLINE_OFFSET:
      {
        // Do not return property for animatable custom properties.
        // Actual variables of each property will be registered at custom area.
        break;
      }
    }
  }

  return value;
}

Ui::View::VisualEventSignalType& ViewDataImpl::VisualEventSignal()
{
  DALI_ASSERT_ALWAYS(CanUseVisuals() && "VisualEventSignal needs visuals enabled and an owned view (after handle construction)!!");
  return EnsureVisualData().VisualEventSignal();
}

ViewDataImpl::AccessibilityData& ViewDataImpl::GetOrCreateAccessibilityData()
{
  if(DALI_UNLIKELY(!mAccessibilityData))
  {
    // Create only 1 times.
    mAccessibilityData = std::make_unique<AccessibilityData>(mViewImpl);
  }
  DALI_ASSERT_DEBUG(mAccessibilityData && "AccessibilityData not created!");
  return *mAccessibilityData;
}

ViewDataImpl::AccessibilityData* ViewDataImpl::GetAccessibilityData() const
{
  return mAccessibilityData.get();
}

void ViewDataImpl::SetResolvedAccessibilityName(const Dali::String& name)
{
  const std::string value = ToStdString(name);
  if(DALI_UNLIKELY(!GetAccessibilityData()) && value.empty())
  {
    return;
  }

  auto& data = GetOrCreateAccessibilityData();
  if(data.mAccessibilityProps.name != value)
  {
    data.mAccessibilityProps.name = value;
    data.EmitPropertyChanged(Dali::Devel::Accessibility::ObjectPropertyChangeEvent::NAME);
  }
}

void ViewDataImpl::SetAccessibilityName(StringView name)
{
  auto manager = UiLocalizationManager::Get();
  if(manager)
  {
    manager.ClearBinding(mViewImpl.Self(), ACCESSIBILITY_NAME_BINDING_ID);
  }

  if(auto* data = GetAccessibilityData())
  {
    data->mAccessibilityProps.translatableName.clear();
    data->mAccessibilityProps.nameLanguageSpans.clear();
    data->UpdateLanguageSpanAttribute(true);
  }
  SetResolvedAccessibilityName(ToDaliString(ToStdString(name)));
}

Dali::String ViewDataImpl::GetAccessibilityName() const
{
  const auto* data = GetAccessibilityData();
  return ToDaliString(DALI_LIKELY(data) ? data->mAccessibilityProps.name : std::string{});
}

void ViewDataImpl::SetResolvedAccessibilityDescription(const Dali::String& description)
{
  const std::string value = ToStdString(description);
  if(DALI_UNLIKELY(!GetAccessibilityData()) && value.empty())
  {
    return;
  }

  auto& data = GetOrCreateAccessibilityData();
  if(data.mAccessibilityProps.description != value)
  {
    data.mAccessibilityProps.description = value;
    data.EmitPropertyChanged(Dali::Devel::Accessibility::ObjectPropertyChangeEvent::DESCRIPTION);
  }
}

void ViewDataImpl::SetAccessibilityDescription(StringView description)
{
  auto manager = UiLocalizationManager::Get();
  if(manager)
  {
    manager.ClearBinding(mViewImpl.Self(), ACCESSIBILITY_DESCRIPTION_BINDING_ID);
  }

  if(auto* data = GetAccessibilityData())
  {
    data->mAccessibilityProps.translatableDescription.clear();
    data->mAccessibilityProps.descriptionLanguageSpans.clear();
    data->UpdateLanguageSpanAttribute(false);
  }
  SetResolvedAccessibilityDescription(ToDaliString(ToStdString(description)));
}

Dali::String ViewDataImpl::GetAccessibilityDescription() const
{
  const auto* data = GetAccessibilityData();
  return ToDaliString(DALI_LIKELY(data) ? data->mAccessibilityProps.description : std::string{});
}

void ViewDataImpl::SetAccessibilityValue(StringView value)
{
  const std::string stringValue = ToStdString(value);
  if(DALI_UNLIKELY(!GetAccessibilityData()) && stringValue.empty())
  {
    return;
  }

  auto& data = GetOrCreateAccessibilityData();
  if(data.mAccessibilityProps.value != stringValue)
  {
    data.mAccessibilityProps.value = stringValue;
    data.EmitPropertyChanged(Dali::Devel::Accessibility::ObjectPropertyChangeEvent::VALUE);
  }
}

Dali::String ViewDataImpl::GetAccessibilityValue() const
{
  const auto* data = GetAccessibilityData();
  return ToDaliString(DALI_LIKELY(data) ? data->mAccessibilityProps.value : std::string{});
}

void ViewDataImpl::SetAccessibilityRole(Accessibility::Role role)
{
  if(IsValidAccessibilityRole(role))
  {
    mAccessibilityRole = static_cast<int32_t>(role);
  }
}

Accessibility::Role ViewDataImpl::GetAccessibilityRole() const
{
  return static_cast<Accessibility::Role>(mAccessibilityRole);
}

void ViewDataImpl::SetAccessibilityHidden(bool hidden)
{
  const auto* data           = GetAccessibilityData();
  const bool  originalHidden = DALI_LIKELY(data) ? data->mAccessibilityProps.isHidden : false;
  if(originalHidden == hidden)
  {
    return;
  }

  GetOrCreateAccessibilityData().mAccessibilityProps.isHidden = hidden;
  auto accessible                                             = GetOrCreateAccessibilityData().GetAccessibleObject();
  if(DALI_LIKELY(accessible))
  {
    auto* parent = dynamic_cast<Dali::Accessibility::ActorAccessible*>(accessible->GetParent());
    if(parent)
    {
      parent->OnChildrenChanged();
    }
  }
}

bool ViewDataImpl::IsAccessibilityHidden() const
{
  const auto* data = GetAccessibilityData();
  return DALI_LIKELY(data) && data->mAccessibilityProps.isHidden;
}

void ViewDataImpl::SetAccessibilityHighlightable(bool highlightable)
{
  GetOrCreateAccessibilityData().mAccessibilityProps.isHighlightable =
    highlightable ? TriStateProperty::TRUE : TriStateProperty::FALSE;
}

void ViewDataImpl::ResetAccessibilityHighlightable()
{
  if(auto* data = GetAccessibilityData())
  {
    data->mAccessibilityProps.isHighlightable = TriStateProperty::AUTO;
  }
}

bool ViewDataImpl::IsAccessibilityHighlightable() const
{
  const auto* data  = GetAccessibilityData();
  const auto  value = DALI_LIKELY(data) ? data->mAccessibilityProps.isHighlightable : TriStateProperty::AUTO;
  if(value == TriStateProperty::TRUE)
  {
    return true;
  }
  if(value == TriStateProperty::FALSE)
  {
    return false;
  }
  return GetAccessibilityRole() != Accessibility::Role::NONE;
}

void ViewDataImpl::SetAccessibilityScrollable(bool scrollable)
{
  if(DALI_LIKELY(GetAccessibilityData()) || scrollable)
  {
    GetOrCreateAccessibilityData().mAccessibilityProps.isScrollable = scrollable;
  }
}

bool ViewDataImpl::IsAccessibilityScrollable() const
{
  const auto* data = GetAccessibilityData();
  return DALI_LIKELY(data) && data->mAccessibilityProps.isScrollable;
}

void ViewDataImpl::SetAccessibilityModal(bool modal)
{
  if(DALI_LIKELY(GetAccessibilityData()) || modal)
  {
    GetOrCreateAccessibilityData().mAccessibilityProps.isModal = modal;
  }
}

bool ViewDataImpl::IsAccessibilityModal() const
{
  const auto* data = GetAccessibilityData();
  return DALI_LIKELY(data) && data->mAccessibilityProps.isModal;
}

void ViewDataImpl::SetAutomationId(StringView automationId)
{
  const std::string value = ToStdString(automationId);
  if(DALI_LIKELY(GetAccessibilityData()) || !value.empty())
  {
    GetOrCreateAccessibilityData().mAccessibilityProps.automationId = value;
  }
}

Dali::String ViewDataImpl::GetAutomationId() const
{
  const auto* data = GetAccessibilityData();
  return ToDaliString(DALI_LIKELY(data) ? data->mAccessibilityProps.automationId : std::string{});
}

void ViewDataImpl::ApplyLocalizedAccessibilityName(BaseHandle, const Dali::String& name)
{
  SetResolvedAccessibilityName(name);
}

void ViewDataImpl::SetTranslatableAccessibilityName(StringView resourceId, StringView domain)
{
  if(resourceId.Empty())
  {
    ClearTranslatableAccessibilityName();
    return;
  }

  auto& data                                = GetOrCreateAccessibilityData();
  data.mAccessibilityProps.translatableName = ToStdString(resourceId);
  data.mAccessibilityProps.nameLanguageSpans.clear();
  data.UpdateLanguageSpanAttribute(true);

  auto manager = UiLocalizationManager::Get();
  if(manager)
  {
    manager.SetBindingResource(mViewImpl.Self(),
                               ACCESSIBILITY_NAME_BINDING_ID,
                               resourceId,
                               domain,
                               LocalizedStringCallback::New(this, &ViewDataImpl::ApplyLocalizedAccessibilityName));
  }
  else
  {
    SetResolvedAccessibilityName(ToDaliString(ToStdString(resourceId)));
  }
}

Dali::String ViewDataImpl::GetTranslatableAccessibilityName() const
{
  const auto* data = GetAccessibilityData();
  return ToDaliString(DALI_LIKELY(data) ? data->mAccessibilityProps.translatableName : std::string{});
}

void ViewDataImpl::ClearTranslatableAccessibilityName()
{
  if(auto* data = GetAccessibilityData())
  {
    data->mAccessibilityProps.translatableName.clear();
  }
  auto manager = UiLocalizationManager::Get();
  if(manager)
  {
    manager.ClearBinding(mViewImpl.Self(), ACCESSIBILITY_NAME_BINDING_ID);
  }
}

void ViewDataImpl::ApplyLocalizedAccessibilityDescription(BaseHandle, const Dali::String& description)
{
  SetResolvedAccessibilityDescription(description);
}

void ViewDataImpl::SetTranslatableAccessibilityDescription(StringView resourceId, StringView domain)
{
  if(resourceId.Empty())
  {
    ClearTranslatableAccessibilityDescription();
    return;
  }

  auto& data                                       = GetOrCreateAccessibilityData();
  data.mAccessibilityProps.translatableDescription = ToStdString(resourceId);
  data.mAccessibilityProps.descriptionLanguageSpans.clear();
  data.UpdateLanguageSpanAttribute(false);

  auto manager = UiLocalizationManager::Get();
  if(manager)
  {
    manager.SetBindingResource(mViewImpl.Self(),
                               ACCESSIBILITY_DESCRIPTION_BINDING_ID,
                               resourceId,
                               domain,
                               LocalizedStringCallback::New(this, &ViewDataImpl::ApplyLocalizedAccessibilityDescription));
  }
  else
  {
    SetResolvedAccessibilityDescription(ToDaliString(ToStdString(resourceId)));
  }
}

Dali::String ViewDataImpl::GetTranslatableAccessibilityDescription() const
{
  const auto* data = GetAccessibilityData();
  return ToDaliString(DALI_LIKELY(data) ? data->mAccessibilityProps.translatableDescription : std::string{});
}

void ViewDataImpl::ClearTranslatableAccessibilityDescription()
{
  if(auto* data = GetAccessibilityData())
  {
    data->mAccessibilityProps.translatableDescription.clear();
  }
  auto manager = UiLocalizationManager::Get();
  if(manager)
  {
    manager.ClearBinding(mViewImpl.Self(), ACCESSIBILITY_DESCRIPTION_BINDING_ID);
  }
}

void ViewDataImpl::AddAccessibilityRelation(Accessibility::RelationType type, View target)
{
  if(!IsValidAccessibilityRelation(type) || !target)
  {
    return;
  }

  auto& targets = GetOrCreateAccessibilityData().mAccessibilityProps.relations[type];
  for(auto iterator = targets.begin(); iterator != targets.end();)
  {
    View current = iterator->GetHandle();
    if(!current)
    {
      iterator = targets.erase(iterator);
    }
    else
    {
      if(current == target)
      {
        return;
      }
      ++iterator;
    }
  }
  targets.emplace_back(target);
}

void ViewDataImpl::RemoveAccessibilityRelation(Accessibility::RelationType type, View target)
{
  auto* data = GetAccessibilityData();
  if(DALI_UNLIKELY(!data) || !IsValidAccessibilityRelation(type) || !target)
  {
    return;
  }

  auto relation = data->mAccessibilityProps.relations.find(type);
  if(relation == data->mAccessibilityProps.relations.end())
  {
    return;
  }
  auto& targets = relation->second;
  targets.erase(std::remove_if(targets.begin(), targets.end(), [&target](const WeakHandle<View>& weakTarget)
  {
    const View current = weakTarget.GetHandle();
    return !current || current == target;
  }),
                targets.end());
  if(targets.empty())
  {
    data->mAccessibilityProps.relations.erase(relation);
  }
}

void ViewDataImpl::ClearAccessibilityRelations()
{
  if(auto* data = GetAccessibilityData())
  {
    data->mAccessibilityProps.relations.clear();
  }
}

bool ViewDataImpl::HasAccessibilityRelation(Accessibility::RelationType type, View target) const
{
  const auto* data = GetAccessibilityData();
  if(DALI_UNLIKELY(!data) || !IsValidAccessibilityRelation(type) || !target)
  {
    return false;
  }
  auto relation = data->mAccessibilityProps.relations.find(type);
  if(relation == data->mAccessibilityProps.relations.end())
  {
    return false;
  }
  return std::any_of(relation->second.begin(), relation->second.end(), [&target](const WeakHandle<View>& weakTarget)
  {
    return weakTarget.GetHandle() == target;
  });
}

void ViewDataImpl::AddAccessibilityReadingInfo(Accessibility::ReadingInfo info)
{
  if(!IsValidAccessibilityReadingInfo(info))
  {
    return;
  }
  auto types                                = GetAccessibilityReadingInfoType();
  types[ToIntegrationReadingInfoType(info)] = true;
  SetAccessibilityReadingInfoType(types);
}

void ViewDataImpl::RemoveAccessibilityReadingInfo(Accessibility::ReadingInfo info)
{
  if(!IsValidAccessibilityReadingInfo(info))
  {
    return;
  }
  auto types                                = GetAccessibilityReadingInfoType();
  types[ToIntegrationReadingInfoType(info)] = false;
  SetAccessibilityReadingInfoType(types);
}

void ViewDataImpl::ClearAccessibilityReadingInfo()
{
  SetAccessibilityReadingInfoType({});
}

bool ViewDataImpl::HasAccessibilityReadingInfo(Accessibility::ReadingInfo info) const
{
  return IsValidAccessibilityReadingInfo(info) && GetAccessibilityReadingInfoType()[ToIntegrationReadingInfoType(info)];
}

bool ViewDataImpl::AddAccessibilityNameLanguageSpan(uint32_t start, uint32_t length, StringView locale)
{
  const std::string localeValue = ToStdString(locale);
  auto*             data        = GetAccessibilityData();
  if(DALI_UNLIKELY(!data) || length == 0u || localeValue.empty() || start > std::numeric_limits<uint32_t>::max() - length)
  {
    return false;
  }

  const uint32_t end = start + length;
  if(end > Text::Utf8ToUtf32Length(ToDaliString(data->mAccessibilityProps.name)))
  {
    return false;
  }
  auto& spans = data->mAccessibilityProps.nameLanguageSpans;
  if(std::any_of(spans.begin(), spans.end(), [start, end](const auto& span)
  {
    return start < span.start + span.length && span.start < end;
  }))
  {
    return false;
  }
  spans.push_back({start, length, localeValue});
  std::sort(spans.begin(), spans.end(), [](const auto& lhs, const auto& rhs)
  { return lhs.start < rhs.start; });
  data->UpdateLanguageSpanAttribute(true);
  return true;
}

void ViewDataImpl::ClearAccessibilityNameLanguageSpans()
{
  if(auto* data = GetAccessibilityData())
  {
    data->mAccessibilityProps.nameLanguageSpans.clear();
    data->UpdateLanguageSpanAttribute(true);
  }
}

bool ViewDataImpl::AddAccessibilityDescriptionLanguageSpan(uint32_t start, uint32_t length, StringView locale)
{
  const std::string localeValue = ToStdString(locale);
  auto*             data        = GetAccessibilityData();
  if(DALI_UNLIKELY(!data) || length == 0u || localeValue.empty() || start > std::numeric_limits<uint32_t>::max() - length)
  {
    return false;
  }

  const uint32_t end = start + length;
  if(end > Text::Utf8ToUtf32Length(ToDaliString(data->mAccessibilityProps.description)))
  {
    return false;
  }
  auto& spans = data->mAccessibilityProps.descriptionLanguageSpans;
  if(std::any_of(spans.begin(), spans.end(), [start, end](const auto& span)
  {
    return start < span.start + span.length && span.start < end;
  }))
  {
    return false;
  }
  spans.push_back({start, length, localeValue});
  std::sort(spans.begin(), spans.end(), [](const auto& lhs, const auto& rhs)
  { return lhs.start < rhs.start; });
  data->UpdateLanguageSpanAttribute(false);
  return true;
}

void ViewDataImpl::ClearAccessibilityDescriptionLanguageSpans()
{
  if(auto* data = GetAccessibilityData())
  {
    data->mAccessibilityProps.descriptionLanguageSpans.clear();
    data->UpdateLanguageSpanAttribute(false);
  }
}

void ViewDataImpl::SetRequestInitialAccessibilityHighlight(bool request)
{
  if(request)
  {
    AppendAccessibilityAttribute(INITIAL_HIGHLIGHT_ATTRIBUTE, "true");
  }
  else
  {
    RemoveAccessibilityAttribute(INITIAL_HIGHLIGHT_ATTRIBUTE);
  }
}

bool ViewDataImpl::IsInitialAccessibilityHighlightRequested() const
{
  const auto* data = GetAccessibilityData();
  return DALI_LIKELY(data) && GetBooleanAttribute(data->mAccessibilityProps.extraAttributes, INITIAL_HIGHLIGHT_ATTRIBUTE);
}

void ViewDataImpl::SetAccessibilityCollectionContainer(bool container)
{
  if(container)
  {
    AppendAccessibilityAttribute(COLLECTION_CONTAINER_ATTRIBUTE, "true");
  }
  else
  {
    RemoveAccessibilityAttribute(COLLECTION_CONTAINER_ATTRIBUTE);
  }
}

bool ViewDataImpl::IsAccessibilityCollectionContainer() const
{
  const auto* data = GetAccessibilityData();
  return DALI_LIKELY(data) && GetBooleanAttribute(data->mAccessibilityProps.extraAttributes, COLLECTION_CONTAINER_ATTRIBUTE);
}

void ViewDataImpl::SetAccessibilityCollectionIndex(int32_t index)
{
  if(index < 0)
  {
    ClearAccessibilityCollectionIndex();
  }
  else
  {
    AppendAccessibilityAttribute(COLLECTION_INDEX_ATTRIBUTE, ToDaliString(std::to_string(index)));
  }
}

int32_t ViewDataImpl::GetAccessibilityCollectionIndex() const
{
  const auto* data = GetAccessibilityData();
  std::string value;
  if(DALI_UNLIKELY(!data) || !GetStringAttribute(data->mAccessibilityProps.extraAttributes, COLLECTION_INDEX_ATTRIBUTE, value))
  {
    return -1;
  }
  char* parsedEnd = nullptr;
  long  parsed    = std::strtol(value.c_str(), &parsedEnd, 10);
  if(parsedEnd != value.c_str() + value.size() || parsed < 0 || parsed > std::numeric_limits<int32_t>::max())
  {
    return -1;
  }
  return static_cast<int32_t>(parsed);
}

void ViewDataImpl::ClearAccessibilityCollectionIndex()
{
  RemoveAccessibilityAttribute(COLLECTION_INDEX_ATTRIBUTE);
}

View::AccessibilityReadingStatusChangedSignalType& ViewDataImpl::AccessibilityReadingStatusChangedSignal()
{
  return GetOrCreateAccessibilityData().mAccessibilityReadingStatusChangedSignal;
}

View::AccessibilityHighlightedSignalType& ViewDataImpl::AccessibilityHighlightedSignal()
{
  return GetOrCreateAccessibilityData().mAccessibilityHighlightedSignal;
}

void ViewDataImpl::AppendAccessibilityAttribute(const Dali::String& key, const Dali::String& value)
{
  GetOrCreateAccessibilityData().AppendAccessibilityAttribute(key, value);
}

void ViewDataImpl::RemoveAccessibilityAttribute(const Dali::String& key)
{
  auto* accessibilityData = GetAccessibilityData();
  if(DALI_LIKELY(accessibilityData))
  {
    accessibilityData->RemoveAccessibilityAttribute(key);
  }
}

void ViewDataImpl::ClearAccessibilityAttributes()
{
  auto* accessibilityData = GetAccessibilityData();
  if(DALI_LIKELY(accessibilityData))
  {
    accessibilityData->ClearAccessibilityAttributes();
  }
}

void ViewDataImpl::SetAccessibilityReadingInfoType(const Dali::Integration::Accessibility::ReadingInfoTypes types)
{
  GetOrCreateAccessibilityData().SetAccessibilityReadingInfoType(types);
}

Dali::Integration::Accessibility::ReadingInfoTypes ViewDataImpl::GetAccessibilityReadingInfoType() const
{
  const auto* accessibilityData = GetAccessibilityData();
  if(DALI_LIKELY(accessibilityData))
  {
    return accessibilityData->GetAccessibilityReadingInfoType();
  }
  else
  {
    // Return default ReadingInfoTypes
    return AccessibilityData::GetDefaultReadingInfoTypes();
  }
}

bool ViewDataImpl::IsAccessibleCreated() const
{
  auto bridge = Dali::Integration::Accessibility::Bridge::GetCurrentBridge(); // LCOV_EXCL_LINE
  return DALI_LIKELY(bridge) ? !!bridge->GetAccessible(mViewImpl.Self()) : false;
}

void ViewDataImpl::SetAccessibilityStates(uint32_t states)
{
  const bool oldExpanded = HasAccessibilityState(Accessibility::State::EXPANDED);
  const bool newExpanded = (states & ViewAccessibilityStateToMask(Accessibility::State::EXPANDED)) != 0u;
  if(oldExpanded != newExpanded)
  {
    EmitAccessibilityStateChanged(Dali::Integration::Accessibility::State::EXPANDED, newExpanded);
  }

  const auto defaultStates = AccessibilityData::GetDefaultViewAccessibilityStates();
  if(DALI_LIKELY(GetAccessibilityData()) || states != defaultStates)
  {
    GetOrCreateAccessibilityData().mAccessibilityProps.states = states;
  }

  auto accessible = GetAccessibleObject();
  if(DALI_LIKELY(accessible))
  {
    accessible->OnStatePropertySet(states);
  }
}

uint32_t ViewDataImpl::GetAccessibilityStates() const
{
  const auto* accessibilityData = GetAccessibilityData();
  return DALI_LIKELY(accessibilityData) ? accessibilityData->mAccessibilityProps.states : AccessibilityData::GetDefaultViewAccessibilityStates();
}

void ViewDataImpl::AddAccessibilityState(Accessibility::State state)
{
  if(static_cast<uint32_t>(state) < static_cast<uint32_t>(Accessibility::State::MAX_COUNT))
  {
    SetAccessibilityStates(GetAccessibilityStates() | ViewAccessibilityStateToMask(state));
  }
}

void ViewDataImpl::RemoveAccessibilityState(Accessibility::State state)
{
  if(static_cast<uint32_t>(state) < static_cast<uint32_t>(Accessibility::State::MAX_COUNT))
  {
    SetAccessibilityStates(GetAccessibilityStates() & ~ViewAccessibilityStateToMask(state));
  }
}

void ViewDataImpl::ClearAccessibilityStates()
{
  SetAccessibilityStates(0u);
}

bool ViewDataImpl::HasAccessibilityState(Accessibility::State state) const
{
  return static_cast<uint32_t>(state) < static_cast<uint32_t>(Accessibility::State::MAX_COUNT) &&
         (GetAccessibilityStates() & ViewAccessibilityStateToMask(state)) != 0u;
}

void ViewDataImpl::EnableCreateAccessible(bool enable)
{
  mAccessibleCreatable = enable;
}

bool ViewDataImpl::IsCreateAccessibleEnabled() const
{
  return mAccessibleCreatable;
}

void ViewDataImpl::SetAccessibleObjectCreator(AccessibleObjectCreator creator)
{
  mAccessibleObjectCreator = creator;
}

void ViewDataImpl::EmitAccessibilityStateChanged(Dali::Integration::Accessibility::State state, int newValue)
{
  Dali::CustomActor handle(mViewImpl.GetOwner());
  auto              bridge = Dali::Integration::Accessibility::Bridge::GetCurrentBridge(); // LCOV_EXCL_LINE
  if(DALI_LIKELY(bridge))
  {
    if(state == Dali::Integration::Accessibility::State::SHOWING) // LCOV_EXCL_LINE
    {
      bool isModal = ViewAccessible::IsModal(handle);
      if(isModal)
      {
        if(newValue == 1)
        {
          bridge->RegisterDefaultLabel(handle);
        }
        else
        {
          bridge->UnregisterDefaultLabel(handle);
        }
      }
    }
  }

  if(bridge && bridge->IsUp())
  {
    auto accessible = dynamic_cast<Dali::Accessibility::ActorAccessible*>(Dali::Accessibility::Accessible::Get(handle)); // LCOV_EXCL_LINE
    if(DALI_LIKELY(accessible))
    {
      accessible->EmitStateChanged(state, newValue, 0);
    }
  }
}

void ViewDataImpl::ApplyFittingMode(const Vector2& size, FittingModeUpdate update)
{
  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->ApplyFittingMode(size, update);
  }
}

void ViewDataImpl::EnsureFittingModeLayoutFinishedSignalConnected()
{
  if(!mFittingModeLayoutFinishedSignalConnected)
  {
    Ui::View handle = Ui::View::DownCast(mViewImpl.Self());
    if(handle)
    {
      handle.LayoutFinishedSignal().Connect(this, &ViewDataImpl::OnLayoutFinished);
      mFittingModeLayoutFinishedSignalConnected = true;
    }
  }
}

void ViewDataImpl::OnLayoutFinished(Ui::View view, LayoutRect bounds)
{
  // The delivered snapshot can be older than this View's latest arranged target: a delivery
  // never skips an item because a newer pass already exists (that pass is delivered next
  // cycle), and an earlier slot of this same signal may have re-run layout before this
  // internal slot runs. Fit to the latest target so an older payload cannot rewind a
  // fitting-mode visual. Only the size is used; the right-to-left mirror does not change it
  // and it is the transition target, like the snapshot.
  const LayoutRect& target = mArrangeResultAvailable ? mArrangedBounds : bounds;
  ApplyFittingMode(Vector2(target.width, target.height), FittingModeUpdate::LAYOUT_FINISHED);
}

void ViewDataImpl::SetBackground(const Property::Map& map)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    Ui::Integration::Visual::Base visual = Ui::Integration::VisualFactory::Get().CreateVisual(map);
    visual.SetName("background");

    if(visual)
    {
      // Ignore corner radius for offscreen case.
      Ui::GetImplementation(visual).CornerRadiusIgnoredAtOffscreenRendering(true);
      EnsureVisualData().RegisterVisual(Ui::Integration::View::Property::BACKGROUND, visual, Dali::Ui::Integration::DepthIndex::BACKGROUND);
      EnableCornerPropertiesOverridden(visual, true);

      if(Integration::SizeNegotiatedViewImpl* sizeNegotiatedViewImpl = dynamic_cast<Integration::SizeNegotiatedViewImpl*>(&mViewImpl))
      {
        sizeNegotiatedViewImpl->RelayoutRequest();
      }
    }
  }
}

void ViewDataImpl::SetShadow(const Property::Map& map)
{
  ClearShadow();
  SetFirstShadow(map);
}

void ViewDataImpl::SetFirstShadow(const Property::Map& map)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    Ui::Integration::Visual::Base visual = Ui::Integration::VisualFactory::Get().CreateVisual(map);
    visual.SetName("shadow");

    if(visual)
    {
      EnsureVisualData().RegisterVisual(Ui::Integration::View::Property::SHADOW, visual, Dali::Ui::Integration::DepthIndex::BACKGROUND_EFFECT);
      EnableCornerPropertiesOverridden(visual, true);

      if(Integration::SizeNegotiatedViewImpl* sizeNegotiatedViewImpl = dynamic_cast<Integration::SizeNegotiatedViewImpl*>(&mViewImpl))
      {
        sizeNegotiatedViewImpl->RelayoutRequest();
      }
    }
  }
}

void ViewDataImpl::AppendShadow(const Dali::Ui::Shadow& shadow)
{
  if(!GetVisualImplPtr(Ui::Integration::View::Property::SHADOW))
  {
    // Keep the first shadow as the Dali::Ui::Integration::View::Property::SHADOW visual. That makes
    // property lookup and shadow blur/opacity animations target the primary
    // shadow directly, while later shadows can live in the visual container.
    SetFirstShadow(Extension::Shadow::CreatePropertyMap(shadow));
    return;
  }

  ColorVisual visual = Extension::Shadow::CreateVisual(shadow);
  visual.SetName("shadow");
  if(AddShadowVisualObject(visual, Dali::Ui::Visual::DepthLayer::BACKGROUND_EFFECT))
  {
    if(Integration::SizeNegotiatedViewImpl* sizeNegotiatedViewImpl = dynamic_cast<Integration::SizeNegotiatedViewImpl*>(&mViewImpl))
    {
      sizeNegotiatedViewImpl->RelayoutRequest();
    }
  }
}

void ViewDataImpl::ClearShadow()
{
  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->UnregisterVisual(Ui::Integration::View::Property::SHADOW);
    mVisualData->RemoveBoxShadowVisualObjects();
  }

  if(Integration::SizeNegotiatedViewImpl* sizeNegotiatedViewImpl = dynamic_cast<Integration::SizeNegotiatedViewImpl*>(&mViewImpl))
  {
    sizeNegotiatedViewImpl->RelayoutRequest();
  }
}

void ViewDataImpl::SetInnerShadow(const Property::Map& map)
{
  RegisterInnerShadowVisual(Ui::Integration::VisualFactory::Get().CreateVisual(map));
}

void ViewDataImpl::SetInnerShadow(const Ui::InnerShadow& innerShadow)
{
  if(innerShadow == Ui::InnerShadow::None())
  {
    ClearInnerShadow();
    return;
  }

  SetInnerShadow(Dali::Ui::Internal::InnerShadow::CreatePropertyMap(innerShadow));
}

void ViewDataImpl::RegisterInnerShadowVisual(Ui::Integration::Visual::Base visual)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    visual.SetName("innerShadow");

    if(visual)
    {
      EnsureVisualData().RegisterVisual(Ui::Integration::View::Property::INNER_SHADOW, visual, Ui::Internal::ViewInternalDepthIndex::INNER_SHADOW);

      Ui::Internal::Visual::Base& visualImpl = Ui::GetImplementation(visual);

      auto visualCornerRadiusProperty = visualImpl.GetPropertyObject(Dali::Ui::Integration::Visual::Property::CORNER_RADIUS, false);
      auto visualBorderlineProperty   = visualImpl.GetPropertyObject(Dali::Ui::Integration::Visual::Property::BORDERLINE_WIDTH);

      if(DALI_LIKELY(visualCornerRadiusProperty.propertyIndex != Property::INVALID_INDEX &&
                     visualCornerRadiusProperty.object) &&
         DALI_LIKELY(visualBorderlineProperty.propertyIndex != Property::INVALID_INDEX &&
                     visualBorderlineProperty.object))
      {
        Dali::CustomActor handle(mViewImpl.GetOwner());

        auto innerShadowCornerRadiusConstraint =
          Constraint::New<Vector4>(visualCornerRadiusProperty.object, visualCornerRadiusProperty.propertyIndex,
                                   InnerShadowCornerRadiusConstraint);
        innerShadowCornerRadiusConstraint.AddSource(Source(handle, Ui::View::Property::CORNER_RADIUS));
        innerShadowCornerRadiusConstraint.AddSource(Source(handle, Ui::View::Property::CORNER_RADIUS_POLICY));
        innerShadowCornerRadiusConstraint.AddSource(Source(handle, Dali::Actor::Property::SIZE));
        innerShadowCornerRadiusConstraint.AddSource(LocalSource(Dali::VisualRenderer::Property::EXTRA_SIZE));
        innerShadowCornerRadiusConstraint.AddSource(
          LocalSource(Dali::DecoratedVisualRenderer::Property::BORDERLINE_WIDTH));
        innerShadowCornerRadiusConstraint.AddSource(Source(handle, VIEW_EFFECTIVE_SCALE_PROPERTY_INDEX));

        Dali::Integration::ConstraintSetInternalTag(innerShadowCornerRadiusConstraint,
                                                    INNER_SHADOW_CORNER_RADIUS_CONSTRAINT_TAG);

        EnableCornerPropertiesOverridden(visual, true, innerShadowCornerRadiusConstraint);
      }

      if(Integration::SizeNegotiatedViewImpl* sizeNegotiatedViewImpl = dynamic_cast<Integration::SizeNegotiatedViewImpl*>(&mViewImpl))
      {
        sizeNegotiatedViewImpl->RelayoutRequest();
      }
    }
  }
}

void ViewDataImpl::ClearInnerShadow()
{
  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->UnregisterVisual(Ui::Integration::View::Property::INNER_SHADOW);
  }

  // Trigger a size negotiation request that may be needed when unregistering a visual.
  // Gated on CanUseVisuals(), not on the lazy context: before the context became lazy
  // every enabled view had one from Initialize() on, so an owned, enabled view ALWAYS
  // issued this request here even with nothing registered -- and a visuals-disabled
  // view, or a call from the impl constructor, never did.
  if(CanUseVisuals())
  {
    if(Integration::SizeNegotiatedViewImpl* sizeNegotiatedViewImpl = dynamic_cast<Integration::SizeNegotiatedViewImpl*>(&mViewImpl))
    {
      sizeNegotiatedViewImpl->RelayoutRequest();
    }
  }
}

void ViewDataImpl::SetBorderline(const Property::Map& map, bool forciblyCreate, bool useViewProperties)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    VisualData& visualData = EnsureVisualData();

    if(!forciblyCreate)
    {
      Ui::Internal::Visual::Base* previousVisualImplPtr =
        visualData.GetVisualImplPtr(Ui::Integration::View::Property::BORDERLINE);
      if(previousVisualImplPtr)
      {
        previousVisualImplPtr->DoAction(Ui::Integration::Visual::Action::UPDATE_PROPERTY, map);

        // Trigger borderline relative constraints once
        visualData.NotifyConstraintPropertyChanged(Ui::View::Property::BORDERLINE_WIDTH, false);
        visualData.NotifyConstraintPropertyChanged(Ui::View::Property::BORDERLINE_COLOR, false);
        visualData.NotifyConstraintPropertyChanged(Ui::View::Property::BORDERLINE_OFFSET, false);
        return;
      }
    }
    Ui::Integration::Visual::Base visual = Ui::Integration::VisualFactory::Get().CreateVisual(map);
    visual.SetName("borderline");

    if(visual)
    {
      visualData.RegisterVisual(Ui::Integration::View::Property::BORDERLINE, visual, Ui::Internal::ViewInternalDepthIndex::BORDERLINE);

      // Keep View property constraints when changing between color and gradient visuals.
      if(useViewProperties)
      {
        Ui::Internal::Visual::Base& visualImpl = Ui::GetImplementation(visual);

        auto visualCornerRadiusProperty    = visualImpl.GetPropertyObject(Dali::Ui::Integration::Visual::Property::CORNER_RADIUS, false);
        auto visualBorderlineWidthProperty = visualImpl.GetPropertyObject(Dali::Ui::Integration::Visual::Property::BORDERLINE_WIDTH);

        if(DALI_LIKELY(visualCornerRadiusProperty.propertyIndex != Property::INVALID_INDEX &&
                       visualCornerRadiusProperty.object) &&
           DALI_LIKELY(visualBorderlineWidthProperty.propertyIndex != Property::INVALID_INDEX &&
                       visualBorderlineWidthProperty.object))
        {
          Dali::CustomActor handle(mViewImpl.GetOwner());

          auto borderlineCornerRadiusConstraint =
            Constraint::New<Vector4>(visualCornerRadiusProperty.object, visualCornerRadiusProperty.propertyIndex,
                                     BorderlineCornerRadiusConstraint);
          borderlineCornerRadiusConstraint.AddSource(Source(handle, Ui::View::Property::CORNER_RADIUS));
          borderlineCornerRadiusConstraint.AddSource(Source(handle, Ui::View::Property::CORNER_RADIUS_POLICY));
          borderlineCornerRadiusConstraint.AddSource(Source(handle, Dali::Actor::Property::SIZE));
          borderlineCornerRadiusConstraint.AddSource(Source(handle, Ui::View::Property::BORDERLINE_WIDTH));
          borderlineCornerRadiusConstraint.AddSource(Source(handle, Ui::View::Property::BORDERLINE_OFFSET));
          borderlineCornerRadiusConstraint.AddSource(Source(handle, VIEW_EFFECTIVE_SCALE_PROPERTY_INDEX));

          Dali::Integration::ConstraintSetInternalTag(borderlineCornerRadiusConstraint,
                                                      BORDERLINE_CORNER_RADIUS_CONSTRAINT_TAG);

          auto visualBorderlineColorProperty  = visualImpl.GetPropertyObject(Dali::Ui::Integration::Visual::Property::BORDERLINE_COLOR);
          auto visualBorderlineOffsetProperty = visualImpl.GetPropertyObject(Dali::Ui::Integration::Visual::Property::BORDERLINE_OFFSET);

          if(DALI_LIKELY(visualBorderlineColorProperty.propertyIndex != Property::INVALID_INDEX &&
                         visualBorderlineColorProperty.object) &&
             DALI_LIKELY(visualBorderlineOffsetProperty.propertyIndex != Property::INVALID_INDEX &&
                         visualBorderlineOffsetProperty.object))
          {
            auto borderlineWidthConstraint = Constraint::New<float>(
              visualBorderlineWidthProperty.object, visualBorderlineWidthProperty.propertyIndex, Dali::EqualToConstraint());
            borderlineWidthConstraint.AddSource(Source(handle, Ui::View::Property::BORDERLINE_WIDTH));
            auto borderlineOffsetConstraint =
              Constraint::New<float>(visualBorderlineOffsetProperty.object,
                                     visualBorderlineOffsetProperty.propertyIndex, Dali::EqualToConstraint());
            borderlineOffsetConstraint.AddSource(Source(handle, Ui::View::Property::BORDERLINE_OFFSET));

            Dali::Integration::ConstraintSetInternalTag(borderlineWidthConstraint, BORDERLINE_WIDTH_CONSTRAINT_TAG);
            Dali::Integration::ConstraintSetInternalTag(borderlineOffsetConstraint, BORDERLINE_OFFSET_CONSTRAINT_TAG);

            borderlineWidthConstraint.Apply();
            borderlineOffsetConstraint.Apply();

            visualImpl.AddConstraintFeature(borderlineWidthConstraint,
                                            {Ui::View::Property::BORDERLINE_WIDTH, VIEW_EFFECTIVE_SCALE_PROPERTY_INDEX});
            if(!mBorderlineUsesGradient)
            {
              auto borderlineColorConstraint = Constraint::New<Vector4>(
                visualBorderlineColorProperty.object, visualBorderlineColorProperty.propertyIndex, Dali::EqualToConstraint());
              borderlineColorConstraint.AddSource(Source(handle, Ui::View::Property::BORDERLINE_COLOR));
              Dali::Integration::ConstraintSetInternalTag(borderlineColorConstraint, BORDERLINE_COLOR_CONSTRAINT_TAG);
              borderlineColorConstraint.Apply();
              visualImpl.AddConstraintFeature(borderlineColorConstraint, {Ui::View::Property::BORDERLINE_COLOR});
            }
            visualImpl.AddConstraintFeature(borderlineOffsetConstraint, {Ui::View::Property::BORDERLINE_OFFSET});
          }

          EnableCornerPropertiesOverridden(visual, true, borderlineCornerRadiusConstraint);
        }
      }

      if(Integration::SizeNegotiatedViewImpl* sizeNegotiatedViewImpl = dynamic_cast<Integration::SizeNegotiatedViewImpl*>(&mViewImpl))
      {
        sizeNegotiatedViewImpl->RelayoutRequest();
      }
    }
  }
}

void ViewDataImpl::ClearBorderline()
{
  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->UnregisterVisual(Ui::Integration::View::Property::BORDERLINE);
  }

  // Trigger a size negotiation request that may be needed when unregistering a visual.
  // Gated on CanUseVisuals(), not on the lazy context: before the context became lazy
  // every enabled view had one from Initialize() on, so an owned, enabled view ALWAYS
  // issued this request here even with nothing registered -- and a visuals-disabled
  // view, or a call from the impl constructor, never did.
  if(CanUseVisuals())
  {
    if(Integration::SizeNegotiatedViewImpl* sizeNegotiatedViewImpl = dynamic_cast<Integration::SizeNegotiatedViewImpl*>(&mViewImpl))
    {
      sizeNegotiatedViewImpl->RelayoutRequest();
    }
  }
}

Dali::Property ViewDataImpl::GetVisualProperty(Dali::Property::Index index, Dali::Property::Key visualPropertyKey)
{
  if(DALI_LIKELY(mVisualData))
  {
    return mVisualData->GetVisualProperty(index, visualPropertyKey);
  }
  Dali::Handle handle;
  return Dali::Property(handle, Property::INVALID_INDEX);
}

void ViewDataImpl::EmitResourceReadySignal()
{
  if(!mResourceReadyData || !Dali::Adaptor::IsAvailable()) ///< Avoid resource ready callback during shutting down
  {
    return;
  }

  ResourceReadyData& resourceReadyData = *mResourceReadyData;
  if(!resourceReadyData.isEmittingResourceReadySignal)
  {
    // Guard against calls to emit the signal during the callback
    resourceReadyData.isEmittingResourceReadySignal = true;

    // If the signal handler changes visual, it may become ready during this call & therefore this method will
    // get called again recursively. If so, idleCallbackRegistered is set below, and we act on it after that
    // secondary invocation has completed by notifying in an Idle callback to prevent further recursion.
    Dali::Ui::View handle(mViewImpl.GetOwner());
    resourceReadyData.resourceReadySignal.Emit(handle);

    resourceReadyData.isEmittingResourceReadySignal = false;
  }
  else if(!resourceReadyData.idleCallbackRegistered)
  {
    resourceReadyData.idleCallbackRegistered = true;

    // Add idler to emit the signal again
    if(!resourceReadyData.idleCallback)
    {
      // The callback manager takes the ownership of the callback object.
      resourceReadyData.idleCallback = MakeCallback(this, &ViewDataImpl::OnIdleCallback);
      if(DALI_UNLIKELY(!Adaptor::Get().AddIdle(resourceReadyData.idleCallback, true)))
      {
        DALI_LOG_ERROR("Fail to add idle callback for view resource ready. Skip this callback.\n");
        resourceReadyData.idleCallback           = nullptr;
        resourceReadyData.idleCallbackRegistered = false;
      }
    }
  }
}

bool ViewDataImpl::OnIdleCallback()
{
  if(!mResourceReadyData)
  {
    return false;
  }

  ResourceReadyData& resourceReadyData = *mResourceReadyData;

  // Reset the flag
  resourceReadyData.idleCallbackRegistered = false;

  // A visual is ready so view may need relayouting if staged
  if(mViewImpl.Self().GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE))
  {
    if(Integration::SizeNegotiatedViewImpl* sizeNegotiatedViewImpl = dynamic_cast<Integration::SizeNegotiatedViewImpl*>(&mViewImpl))
    {
      sizeNegotiatedViewImpl->RelayoutRequest();
    }
  }

  EmitResourceReadySignal();

  if(!resourceReadyData.idleCallbackRegistered)
  {
    // Set the pointer to null as the callback manager deletes the callback after execute it.
    resourceReadyData.idleCallback = nullptr;
  }

  // Repeat idle if idleCallbackRegistered becomes true one more time.
  return resourceReadyData.idleCallbackRegistered;
}

SharedPtr<Ui::ViewAccessible> ViewDataImpl::GetAccessibleObject()
{
  return GetOrCreateAccessibilityData().GetAccessibleObject();
}

void ViewDataImpl::NotifyAccessibilityActiveDescendantChanged(View descendant)
{
  const bool bridgeUp = Dali::Integration::Accessibility::IsUp();
  if(auto manager = Ui::FocusManager::Get())
  {
    auto owner = View::DownCast(mViewImpl.Self());
    GetImpl(manager).UpdatePendingAccessibilityActiveDescendant(owner, bridgeUp ? View() : descendant);
  }
  if(!bridgeUp || !descendant)
  {
    return;
  }

  auto source = GetAccessibleObject();
  auto target = ViewDataImpl::Get(Ui::GetImpl(descendant)).GetAccessibleObject();
  if(source && target)
  {
    source->EmitActiveDescendantChanged(target.Get());
  }
}

Dali::Vector<Dali::Devel::Accessibility::Relation> ViewDataImpl::GetAccessibilityRelations()
{
  Dali::Vector<Dali::Devel::Accessibility::Relation> result;

  const auto* accessibilityData = GetAccessibilityData();
  if(DALI_LIKELY(accessibilityData))
  {
    const auto& relations = accessibilityData->mAccessibilityProps.relations;
    for(const auto& relation : relations)
    {
      Dali::Devel::Accessibility::Relation rel{ToIntegrationRelationType(relation.first), {}}; // LCOV_EXCL_LINE
      for(const auto& weakTarget : relation.second)
      {
        View target = weakTarget.GetHandle();
        if(target)
        {
          if(auto* targetAccessible = Dali::Accessibility::Accessible::Get(target))
          {
            rel.mTargets.push_back(targetAccessible);
          }
        }
      }
      if(!rel.mTargets.empty())
      {
        result.PushBack(std::move(rel));
      }
    }
  }

  return result;
}

void ViewDataImpl::RegisterProcessorOnce()
{
  // CanUseVisuals(), NOT mVisualData, and deliberately no EnsureVisualData() here:
  // registering must not allocate. The predicate keeps the pre-lazy registration TIMING
  // exactly -- owned and enabled implies registered on the first size/scale change,
  // whether or not a visual exists yet -- because before lazy creation an enabled view
  // always had a context once its handle existed and so always registered here.
  //
  // That timing is load-bearing, not incidental. The registration opens a same-event-cycle
  // window: a visual registered AFTER the resize but before the processor runs still gets
  // its fitting applied on that frame. Gating registration on the context existing would
  // close the window for the first visual a view ever gets, and its fitting would slip to
  // whatever later size or scale change happened to re-register.
  //
  // Process() tolerates the context still being null when it runs (it null-guards
  // ApplyFittingMode), so registering ahead of any allocation costs a no-op pass at worst.
  if(DALI_LIKELY(CanUseVisuals()))
  {
    if(!mProcessorRegistered)
    {
      Adaptor::Get().RegisterProcessorOnce(*this, true);
      mProcessorRegistered = true;
    }
  }
}

void ViewDataImpl::SizeOrUiScaleChanged()
{
  // Apply fitting mode at post process.r
  RegisterProcessorOnce();

  RefreshRenderEffects();
}

void ViewDataImpl::RefreshRenderEffects()
{
  if(mRenderEffectData && mRenderEffectData->renderEffect)
  {
    mRenderEffectData->renderEffect->Refresh();
  }

  if(mRenderEffectData && mRenderEffectData->offscreenRendering)
  {
    mRenderEffectData->offscreenRendering->Refresh();
  }
}

void ViewDataImpl::SetOffscreenRenderingEnabled(bool enabled)
{
  if(enabled == IsOffscreenRenderingEnabled())
  {
    return;
  }

  if(!enabled)
  {
    auto tempOffscreenRenderingImpl = std::move(mRenderEffectData->offscreenRendering);
    tempOffscreenRenderingImpl->ClearOwnerView();

    if(DALI_LIKELY(mVisualData))
    {
      mVisualData->OffscreenRenderingEnabled(false);
    }
    return;
  }

  RenderEffectData& renderEffectData  = EnsureRenderEffectData();
  renderEffectData.offscreenRendering = OffscreenRenderingImpl::New(renderEffectData.offscreenRefreshRate);
  renderEffectData.offscreenRendering->SetOwnerView(Dali::Ui::View(mViewImpl.GetOwner()));

  if(DALI_LIKELY(CanUseVisuals()))
  {
    EnsureVisualData().OffscreenRenderingEnabled(true);
  }
}

bool ViewDataImpl::IsOffscreenRenderingEnabled() const
{
  return mRenderEffectData && mRenderEffectData->offscreenRendering;
}

void ViewDataImpl::SetOffscreenRenderingRefreshRate(Ui::View::OffscreenRefreshRate refreshRate)
{
  if(refreshRate != Ui::View::OffscreenRefreshRate::REFRESH_ONCE &&
     refreshRate != Ui::View::OffscreenRefreshRate::REFRESH_ALWAYS)
  {
    DALI_LOG_ERROR("Failed to set offscreen refresh rate. Value is invalid.\n");
    return;
  }

  RenderEffectData& renderEffectData = EnsureRenderEffectData();
  if(renderEffectData.offscreenRefreshRate == refreshRate)
  {
    return;
  }

  renderEffectData.offscreenRefreshRate = refreshRate;
  if(renderEffectData.offscreenRendering)
  {
    renderEffectData.offscreenRendering->SetRefreshRate(refreshRate);
  }
}

Ui::View::OffscreenRefreshRate ViewDataImpl::GetOffscreenRenderingRefreshRate() const
{
  return mRenderEffectData ? mRenderEffectData->offscreenRefreshRate : Ui::View::OffscreenRefreshRate::REFRESH_ALWAYS;
}

void ViewDataImpl::UpdateCornerRadius()
{
  if(mRenderEffectData && (mRenderEffectData->renderEffect || mRenderEffectData->offscreenRendering))
  {
    Actor     self   = mViewImpl.Self();
    const int policy = self.GetProperty<int>(Ui::View::Property::CORNER_RADIUS_POLICY);

    Vector4 cornerRadius = self.GetProperty<Vector4>(Ui::View::Property::CORNER_RADIUS);

    Property::Map map;
    map.Insert(Ui::Integration::Visual::Property::CORNER_RADIUS, cornerRadius);
    map.Insert(Ui::Integration::Visual::Property::CORNER_RADIUS_POLICY, policy);
    map.Insert(Ui::Integration::Visual::Property::CORNER_SQUARENESS,
               self.GetProperty<Vector4>(Ui::View::Property::CORNER_SQUARENESS));

    if(mRenderEffectData->renderEffect)
    {
      mRenderEffectData->renderEffect->SetCornerConstants(map);
    }

    if(mRenderEffectData->offscreenRendering)
    {
      mRenderEffectData->offscreenRendering->SetCornerConstants(map);
    }
  }
}

void ViewDataImpl::UpdateBorderline()
{
  Actor self = mViewImpl.Self();

  Property::Map                       map;
  Ui::Integration::InternalVisualType visualType = Ui::Integration::InternalVisualType::COLOR;
  if(mBorderlineUsesGradient)
  {
    map = Internal::CreateGradientVisualPropertyMap(mBorderlineGradient);
    map.Insert(Ui::Integration::Visual::Property::BORDERLINE_TEXTURE_POLICY,
               Ui::Integration::Visual::BorderlineTexturePolicy::BORDERLINE_COLOR_MIX_TEXTURE_TRANSPARENT_INTERIOR);
    map.Insert(Ui::Integration::Visual::Property::BORDERLINE_COLOR, Color::WHITE);
    visualType = Ui::Integration::InternalVisualType::GRADIENT;
  }
  else
  {
    map.Insert(Ui::Integration::Visual::Property::TYPE, visualType);
    map.Insert(Ui::Integration::Visual::Property::MIX_COLOR, Color::TRANSPARENT);
    map.Insert(Ui::Integration::Visual::Property::BORDERLINE_COLOR,
               self.GetProperty<Vector4>(Ui::View::Property::BORDERLINE_COLOR));
  }
  // Natural-pixel width: the shader multiplies it by viewEffectiveScale.
  map.Insert(Ui::Integration::Visual::Property::BORDERLINE_WIDTH,
             self.GetProperty<float>(Ui::View::Property::BORDERLINE_WIDTH));
  map.Insert(Ui::Integration::Visual::Property::BORDERLINE_OFFSET,
             self.GetProperty<float>(Ui::View::Property::BORDERLINE_OFFSET));

  bool forciblyCreate = false;
  if(mVisualData)
  {
    Ui::Internal::Visual::Base* previousVisualImplPtr =
      mVisualData->GetVisualImplPtr(Ui::Integration::View::Property::BORDERLINE);
    forciblyCreate = previousVisualImplPtr && previousVisualImplPtr->GetType() != visualType;
  }

  SetBorderline(map, forciblyCreate, true);
}

void ViewDataImpl::CreateAnimationConstraints(const Dali::BaseObject& animationObject, Property::Index index)
{
  if(DALI_LIKELY(CanUseVisuals()))
  {
    // Ensured up front, not inside the borderline branch: the context is needed by the
    // unconditional call at the bottom either way, and taking the reference before
    // UpdateBorderline() keeps it valid across that re-entry (EnsureVisualData hands back
    // the same object once it exists, so the nested SetBorderline cannot replace it).
    VisualData& visualData = EnsureVisualData();

    if(index == Ui::View::Property::BORDERLINE_WIDTH || index == Ui::View::Property::BORDERLINE_COLOR ||
       index == Ui::View::Property::BORDERLINE_OFFSET)
    {
      Ui::Internal::Visual::Base* previousVisualImplPtr =
        visualData.GetVisualImplPtr(Ui::Integration::View::Property::BORDERLINE);
      if(!previousVisualImplPtr)
      {
        // Create visual and constraint for borderline first.
        UpdateBorderline();
      }
    }
    visualData.CreateAnimationConstraints(animationObject, index);
  }
}

void ViewDataImpl::ClearAnimationConstraints(const Dali::BaseObject& animationObject, Property::Index index)
{
  if(DALI_LIKELY(mVisualData))
  {
    mVisualData->ClearAnimationConstraints(animationObject, index);
  }
}

void ViewDataImpl::Process(bool postProcessor)
{
  // Consume the registration BEFORE doing the work, never after.
  //
  // RegisterProcessorOnce() is guarded by this very flag, so as long as it stays
  // set the guard swallows every new request. ApplyFittingMode() runs arbitrary
  // visual code and can itself raise one (a fitting apply that resizes a visual
  // whose readiness or size feeds back into this view), and with the flag cleared
  // afterwards that request was silently dropped: nothing re-registered, and the
  // fitting stayed one step behind until some unrelated size or scale change came
  // along. Clearing first makes the re-request re-register for the next pass.
  //
  // There is deliberately no persistent "pending logical size" to go with it: the
  // re-registered run reads mSize at the time it runs, so it uses the CURRENT size
  // rather than replaying whatever size was current when the request was raised.
  mProcessorRegistered = false;

  if(DALI_LIKELY(mVisualData))
  {
    // Call ApplyFittingMode
    mVisualData->ApplyFittingMode(mSize, FittingModeUpdate::SIZE_OR_SCALE);
  }
}

} // namespace Internal

} // namespace Ui

} //namespace DALI_NAMESPACE
