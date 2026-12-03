#pragma once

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

#include <dali-ui-scene3d/public-api/dali-ui-scene3d-common.h>
#include <dali/public-api/actors/custom-actor-impl.h>
#include <dali/public-api/actors/custom-actor.h>
#include <dali/public-api/signals/dali-signal.h>

namespace DALI_NAMESPACE::Ui::Scene3D
{
namespace Internal
{
class View3D;
}

/**
 * @brief Base class for 3D scene objects.
 *
 * Detached 3D trees are allowed, but displaying a View3D tree requires a
 * SceneView ancestor. Coordinates and sizes are 3D values and do not
 * participate in Ui::View 2D layout.
 *
 * @note Actor upcasts cannot be prohibited; the SceneView ancestor requirement
 *       is validated when the View3D is connected to the scene.
 * @SINCE_3_0.4
 */
class DALI_UI_SCENE3D_API View3D : public Dali::CustomActor
{
public:
  /**
   * @brief Signal type emitted when the View3D's resources are ready.
   * @SINCE_3_0.4
   */
  using ResourceReadySignalType = Signal<void(View3D)>;

  /**
   * @brief End index for View3D property registration range.
   * @SINCE_3_0.4
   */
  static constexpr Dali::Property::Index SCENE_ACTOR_PROPERTY_END_INDEX = Dali::PROPERTY_REGISTRATION_START_INDEX + 1000;

public: // Creation & Destruction
  /**
   * @brief Creates an uninitialized View3D handle.
   *
   * Calling member functions with an uninitialized handle is not allowed.
   * @SINCE_3_0.4
   */
  View3D();

  /**
   * @brief Non-virtual destructor.
   *
   * View3D is a handle type and must not contain data or virtual methods.
   * @SINCE_3_0.4
   */
  ~View3D();

  /**
   * @brief Copy constructor.
   *
   * Creates another handle that points to the same real object.
   *
   * @SINCE_3_0.4
   * @param[in] view3d Handle to copy
   */
  View3D(const View3D& view3d);

  /**
   * @brief Move constructor.
   *
   * @SINCE_3_0.4
   * @param[in] rhs Handle to move
   */
  View3D(View3D&& rhs) noexcept;

public: // Operators
  /**
   * @brief Copy assignment operator.
   *
   * Changes this handle to point to another real object.
   *
   * @SINCE_3_0.4
   * @param[in] view3d Object to assign this to
   * @return Reference to this
   */
  View3D& operator=(const View3D& view3d);

  /**
   * @brief Move assignment operator.
   *
   * @SINCE_3_0.4
   * @param[in] rhs Object to assign this to
   * @return Reference to this
   */
  View3D& operator=(View3D&& rhs) noexcept;

public: // Static Methods
  /**
   * @brief Downcasts a handle to a View3D handle.
   *
   * If @p handle points to a View3D, the downcast produces a valid handle.
   * If not, the returned handle is left uninitialized.
   *
   * @SINCE_3_0.4
   * @param[in] handle Handle to an object
   * @return A handle to a View3D or an uninitialized handle
   */
  static View3D DownCast(BaseHandle handle);

public: // Hierarchy & Resources
  /**
   * @brief Adds a child View3D to this View3D.
   *
   * @SINCE_3_0.4
   * @param[in] child The child View3D to add
   */
  void Add(View3D child);

  /**
   * @brief Removes a child View3D from this View3D.
   *
   * @SINCE_3_0.4
   * @param[in] child The child View3D to remove
   */
  void Remove(View3D child);

  /**
   * @brief Queries whether all resources required by this View3D are ready.
   *
   * @SINCE_3_0.4
   * @return True if resources are ready, false otherwise
   */
  bool IsResourceReady() const;

  /**
   * @brief Returns the signal emitted when this View3D's resources are ready.
   *
   * @SINCE_3_0.4
   * @return A reference to the ResourceReady signal
   */
  ResourceReadySignalType& ResourceReadySignal();

public: // Not intended for application developers
  /// @cond internal
  /**
   * @brief Creates a handle using the Internal implementation.
   *
   * @param[in] implementation The View3D implementation
   */
  explicit DALI_INTERNAL View3D(Internal::View3D& implementation);

  /**
   * @brief Allows the creation of this View3D from an Internal::CustomActor pointer.
   *
   * @param[in] internal A pointer to the internal CustomActor
   */
  explicit DALI_INTERNAL View3D(Dali::Internal::CustomActor* internal);

  template<typename T, typename I>
  DALI_INTERNAL static T DownCast(BaseHandle handle)
  {
    auto custom = CustomActor::DownCast(handle);
    if(custom && dynamic_cast<I*>(&custom.GetImplementation()))
    {
      return T(custom.GetImplementation().GetOwner());
    }
    return T();
  }

  template<typename I>
  DALI_INTERNAL void VerifyCustomActorPointer(Dali::Internal::CustomActor* internal)
  {
    DALI_ASSERT_ALWAYS(!internal || dynamic_cast<I*>(&CustomActor(internal).GetImplementation()));
  }
  /// @endcond
};
} // namespace DALI_NAMESPACE::Ui::Scene3D
