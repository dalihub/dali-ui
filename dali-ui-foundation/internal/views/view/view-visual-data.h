#ifndef DALI_UI_VIEW_DATA_VISUAL_DATA_H
#define DALI_UI_VIEW_DATA_VISUAL_DATA_H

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
#include <unordered_map>

// INTERNAL INCLUDES
#include <dali-ui-foundation/integration-api/view-depth-index-ranges.h>
#include <dali-ui-foundation/integration-api/visual-factory/visual-base.h>
#include <dali-ui-foundation/integration-api/visuals/visuals-container.h>
#include <dali-ui-foundation/internal/builder/dictionary.h>
#include <dali-ui-foundation/internal/builder/style.h>
#include <dali-ui-foundation/internal/views/view/view-internal-depth-slots.h>
#include <dali-ui-foundation/internal/visuals/visual-constraint-observer.h>
#include <dali-ui-foundation/internal/visuals/visual-event-observer.h>
#include <dali-ui-foundation/public-api/visuals/visual-types.h>
#include <dali/devel-api/common/owner-container.h>

#include <dali-ui-foundation/internal/views/view/view-data-impl.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{
namespace Visual
{
class Base;
}

/**
 * @brief Struct used to store Visual within the view, index is a unique key for each visual.
 */
struct RegisteredVisual
{
  Property::Index               index;
  Ui::Integration::Visual::Base visual;

  bool enabled : 1;
  bool pending : 1;
  bool overrideReadyTransition : 1;
  bool overrideCornerProperties : 1;
  bool resourceReadyNotified : 1;

  RegisteredVisual(Property::Index aIndex, Ui::Integration::Visual::Base& aVisual, bool aEnabled, bool aPendingReplacement)
  : index(aIndex),
    visual(aVisual),
    enabled(aEnabled),
    pending(aPendingReplacement),
    overrideReadyTransition(false),
    overrideCornerProperties(false),
    resourceReadyNotified(false)
  {
  }
};

typedef Dali::OwnerContainer<RegisteredVisual*> RegisteredVisualContainer;

// private inner class
class ViewDataImpl::VisualData : public Visual::EventObserver, public Visual::ConstraintObserver
{
  friend std::string DumpView(const ::Dali::Ui::ViewImpl& view);

public:
  // Constructor
  VisualData(ViewDataImpl& outer);

  // Destructor
  ~VisualData();

public: // Visual::EventObserver
  /**
   * @brief Called when a resource is ready.
   * @param[in] object The visual whose resources are ready
   * @note Overriding method in Visual::EventObserver.
   */
  void ResourceReady(Visual::Base& object) override;

  /**
   * @brief Called when an event occurs.
   * @param[in] object The visual whose events occur
   * @param[in] signalId The signal to emit. See Visual to find supported signals
   * @note Overriding method in Visual::EventObserver.
   */
  void NotifyVisualEvent(Visual::Base& object, Property::Index signalId) override;

  /**
   * @brief Called when the visual needs relayout request.
   * @param[in] object The visual who requests relayout
   */
  void RelayoutRequest(Visual::Base& object) override;

public: // Visual::ConstraintObserver
  /**
   * @copydoc Dali::Ui::Internal::Visual::ConstraintObserver::IsAnyPropertyAnimate
   */
  bool IsAnyPropertyAnimate(const std::unordered_set<Property::Index>& properties) const override;

public:
  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::IsResourceReady()
   */
  bool IsResourceReady() const;

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::EnableReadyTransitionOverridden()
   */
  void EnableReadyTransitionOverridden(Ui::Integration::Visual::Base& visual, bool enable);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::EnableCornerPropertiesOverridden()
   */
  void EnableCornerPropertiesOverridden(Ui::Integration::Visual::Base& visual, bool enable, Dali::Constraint cornerRadiusConstraint);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::GetVisualResourceStatus()
   */
  Ui::Visual::ResourceStatus GetVisualResourceStatus(Property::Index index) const;

  /**
   * @brief Copies the visual properties that are specific to the view instance into the instancedProperties
   * container.
   * @param[in] visuals The view's visual container
   * @param[out] instancedProperties The instanced properties are added to this container
   */
  void CopyInstancedProperties(RegisteredVisualContainer& visuals, Dictionary<Property::Map>& instancedProperties);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::RegisterVisual()
   */
  void RegisterVisual(Property::Index index, Ui::Integration::Visual::Base& visual);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::RegisterVisual()
   */
  void RegisterVisual(Property::Index index, Ui::Integration::Visual::Base& visual, int depthIndex);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::RegisterVisual()
   */
  void RegisterVisual(Property::Index index, Ui::Integration::Visual::Base& visual, bool enabled);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::RegisterVisual()
   */
  void RegisterVisual(Property::Index index, Ui::Integration::Visual::Base& visual, bool enabled, int depthIndex);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::UnregisterVisual()
   */
  void UnregisterVisual(Property::Index index);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::GetVisual()
   */
  Ui::Integration::Visual::Base GetVisual(Property::Index index) const;

  /// @copydoc Dali::Ui::Internal::ViewDataImpl::GetPreviousVisual()
  Ui::Integration::Visual::Base GetPreviousVisual(Property::Index index) const;

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::GetVisualImplPtr()
   */
  Ui::Internal::Visual::Base* GetVisualImplPtr(Property::Index index) const;

  /**
   * @brief Get visual by its name
   * @param[in] name Name of visual
   */
  Ui::Integration::Visual::Base GetVisual(const std::string& name) const;

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::GetVisualProperty()
   */
  Dali::Property GetVisualProperty(Dali::Property::Index index, Dali::Property::Key visualPropertyKey);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::EnableVisual()
   */
  void EnableVisual(Property::Index index, bool enable);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::IsVisualEnabled()
   */
  bool IsVisualEnabled(Property::Index index) const;

  /**
   * @brief Removes a visual from the view's container.
   * @param[in] visuals The container of visuals
   * @param[in] visualName The name of the visual to remove
   */
  void RemoveVisual(RegisteredVisualContainer& visuals, const std::string& visualName);

  /**
   * @brief Removes several visuals from the view's container.
   * @param[in] visuals The container of visuals
   * @param[in] removeVisuals The visuals to remove
   */
  void RemoveVisuals(RegisteredVisualContainer& visuals, DictionaryKeys& removeVisuals);

  /**
   * @brief On state change, ensures visuals are moved or created appropriately.
   *
   * Go through the list of visuals that are common to both states.
   * If they are different types, or are both image types with different
   * URLs, then the existing visual needs moving and the new visual needs creating
   *
   * @param[in] stateVisualsToChange The visuals to change
   * @param[in] instancedProperties The instanced properties @see CopyInstancedProperties
   */
  void RecreateChangedVisuals(Dictionary<Property::Map>& stateVisualsToChange,
                              Dictionary<Property::Map>& instancedProperties);

  /**
   * @brief Replaces visuals and properties from the old state to the new state.
   * @param[in] oldState The old state
   * @param[in] newState The new state
   * @param[in] subState The current sub state
   */
  void ReplaceStateVisualsAndProperties(const StylePtr oldState, const StylePtr newState, const std::string& subState);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::DoAction()
   */
  void DoAction(Dali::Property::Index visualIndex, Dali::Property::Index actionId,
                const Dali::Property::Value& attributes);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::DoActionExtension()
   */
  void DoActionExtension(Dali::Property::Index visualIndex, Dali::Property::Index actionId,
                         const Dali::Any& attributes);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::VisualEventSignal()
   */
  Ui::View::VisualEventSignalType& VisualEventSignal();

  /**
   * @brief Notify to all registered visuals to be scene on.
   *
   * @param[in] parent Parent actor to scene added visuals to
   */
  void ConnectScene(Actor parent);

  /**
   * @brief Any visuals set for replacement but not yet ready should still be registered.
   * Reason: If a request was made to register a new visual but the view removed from scene before visual was ready
   * then when this view appears back on stage it should use that new visual.
   *
   * After all registered visuals are set off scene,
   * visuals pending replacement can be taken out of the removal list and set off scene.
   * Iterate through all replacement visuals and add to a move queue then set off scene.
   *
   * @param[in] parent Parent actor to remove visuals from
   */
  void ClearScene(Actor parent);

  /**
   * @brief Clear visuals.
   */
  void ClearVisuals();

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::ApplyFittingMode()
   */
  void ApplyFittingMode(const Vector2& size, FittingModeUpdate update);

  /**
   * @brief Stops observing the given visual.
   * @param[in] visual The visual to stop observing
   */
  void StopObservingVisual(Ui::Integration::Visual::Base& visual);

  /**
   * @brief Starts observing the given visual.
   * @param[in] visual The visual to start observing
   */
  void StartObservingVisual(Ui::Integration::Visual::Base& visual);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::CreateAnimationConstraints()
   */
  void CreateAnimationConstraints(const Dali::BaseObject& animationObject, Property::Index index);

  /**
   * @copydoc Dali::Ui::Internal::ViewDataImpl::ClearAnimationConstraints()
   */
  void ClearAnimationConstraints(const Dali::BaseObject& animationObject, Property::Index index);

  /**
   * @brief Notify to visual added constraint that view's animatable property updated.
   * @param[in] index Animatable property index from View
   * @param[in] notifyFromAnimation True if this API comes from Animation or Constraint started
   */
  void NotifyConstraintPropertyChanged(Property::Index index, bool notifyFromAnimation);

  /**
   * @brief Notify to visual that offscreen rendering is enabled or not.
   * @param[in] enabled true if offscreen rendering is enabled, false otherwise
   */
  void OffscreenRenderingEnabled(bool enabled);

public:
  /**
   * @copydoc Ui::View::AddVisual()
   */
  bool AddVisualObject(Dali::Ui::VisualBase visualBase, Dali::Ui::Visual::DepthLayer internalDepthLayer);

  /**
   * @brief Adds a shadow visual object to this view.
   *
   * @param[in] visualBase The shadow visual to add
   * @param[in] internalDepthLayer The layer to add the visual to
   * @return True if the visual was added successfully, false otherwise
   */
  bool AddShadowVisualObject(Dali::Ui::VisualBase visualBase, Dali::Ui::Visual::DepthLayer internalDepthLayer);

  /**
   * @brief Removes all box shadow visuals from the background effect container.
   */
  void RemoveBoxShadowVisualObjects();

  /**
   * @copydoc Ui::View::RemoveVisual()
   */
  void RemoveVisualObject(Dali::Ui::VisualBase visualBase);

  /**
   * @copydoc Ui::View::GetVisualCount()
   */
  uint32_t GetVisualObjectCount(Dali::Ui::Visual::DepthLayer internalDepthLayer) const;

  /**
   * @copydoc Ui::View::GetVisualAt()
   */
  Dali::Ui::VisualBase GetVisualObjectAt(Dali::Ui::Visual::DepthLayer internalDepthLayer, uint32_t index) const;

private:
  /**
   * Used as an alternative to boolean so that it is obvious whether a visual is enabled/disabled.
   */
  struct VisualState
  {
    enum Type
    {
      DISABLED = 0, ///< Visual disabled.
      ENABLED  = 1  ///< Visual enabled.
    };
  };

  /**
   * Used as an alternative to boolean so that it is obvious whether a visual's depth value has been set or not by the
   * caller.
   */
  struct DepthIndexValue
  {
    enum Type
    {
      NOT_SET = 0, ///< Visual depth value not set by caller.
      SET     = 1  ///< Visual depth value set by caller.
    };
  };

  /**
   * @brief Adds the visual to the list of registered visuals.
   * @param[in] index The Property index of the visual, used to reference visual
   * @param[in,out] visual The visual to register, which can be altered in this function
   * @param[in] enabled false if derived class wants to view when visual is set on stage
   * @param[in] depthIndexValueSet Set to true if the depthIndex has actually been set manually
   * @param[in] depthIndex The visual's depth-index is set to this. If the depth-index is set to
   * Dali::Ui::Integration::DepthIndex::Ranges::AUTO_INDEX, the actual depth-index of visual will be determind automatically (Use previous
   * visuals depth-index, or placed on top of all other visuals.) Otherwise, the visual's depth-index is set to clamped
   * value, between Dali::Ui::Integration::DepthIndex::Ranges::MINIMUM_DEPTH_INDEX and Dali::Ui::Integration::DepthIndex::Ranges::MAXIMUM_DEPTH_INDEX.
   *
   * @note Registering a visual with an index that already has a registered visual will replace it. The replacement will
   *       occur once the replacement visual is ready (loaded).
   */
  void RegisterVisual(Property::Index index, Ui::Integration::Visual::Base& visual, VisualState::Type enabled,
                      DepthIndexValue::Type depthIndexValueSet,
                      int                   depthIndex = static_cast<int>(Ui::Integration::DepthIndex::AUTO_INDEX));

public:
  RegisteredVisualContainer mVisuals; ///< Stores visuals needed by the view, non trivial type so
                                      ///< std::vectoDevelViewvelViewvelView::VisualEventSignalType mVisualEventSignal;
  Ui::View::VisualEventSignalType mVisualEventSignal;
  RegisteredVisualContainer       mRemoveVisuals; ///< List of visuals that are being replaced by another visual once ready

public:
  Ui::Integration::VisualsContainer mVisualObjectsContainer[VISUAL_DEPTH_LAYER_COUNT]; ///< The containers for VisualBase class.

private:
  ViewDataImpl& mOuter;

  // Key : PropertyIndex. Value map's Key : Animation.GetObjectPtr(), Value map's Value: count of animate called
  using PropertyOnAnimationContainer =
    std::unordered_map<Property::Index, std::unordered_map<const Dali::RefObject*, uint32_t>>;
  PropertyOnAnimationContainer
    mPropertyOnAnimation; ///< Properties that are currently on animation or constraint applied

  bool mOffscreenRenderingEnabled : 1;  ///< True if offscreen rendering is enabled.
  bool mCornerRadiusValueAdded : 1;     ///< True if corner radius value setted at least 1 time. Could not be reset to false.
  bool mCornerSquarenessValueAdded : 1; ///< True if corner squareness value setted at least 1 time. Could not be reset
                                        ///< to false.
};
} // namespace Internal
} // namespace Ui
} //namespace DALI_NAMESPACE
#endif // DALI_UI_VIEW_DATA_VISUAL_DATA_H
