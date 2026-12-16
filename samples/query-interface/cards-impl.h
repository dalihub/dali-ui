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
 */

#include <cstddef>
#include <dali-ui-foundation/public-api/views/interactive-view.h>
#include <dali-ui-foundation/public-api/views/text-controls/label.h>
#include <dali-ui-foundation/public-api/views/view-impl.h>
#include "interfaces/resettable.h"

namespace QueryInterfaceSample
{
/**
 * @brief A counter that returns to zero when reset.
 */
class CounterCardImpl : public Dali::Ui::ViewImpl, public IResettable
{
public:
  static Dali::IntrusivePtr<CounterCardImpl> New()
  {
    return Dali::IntrusivePtr<CounterCardImpl>(new CounterCardImpl());
  }

  /**
   * @copydoc IResettable::ResetContent
   */
  void ResetContent() override;

protected:
  CounterCardImpl() = default;
  ~CounterCardImpl() override = default;

  /**
   * @copydoc Dali::Ui::ViewImpl::OnInitialize
   */
  void OnInitialize() override;

private:
  Dali::Ui::Label mValue;
  unsigned int    mCount{0};
};

/**
 * @brief A palette that returns to its first color when reset.
 */
class ColorCardImpl : public Dali::Ui::ViewImpl, public IResettable
{
public:
  static Dali::IntrusivePtr<ColorCardImpl> New()
  {
    return Dali::IntrusivePtr<ColorCardImpl>(new ColorCardImpl());
  }

  /**
   * @copydoc IResettable::ResetContent
   */
  void ResetContent() override;

protected:
  ColorCardImpl() = default;
  ~ColorCardImpl() override = default;

  /**
   * @copydoc Dali::Ui::ViewImpl::OnInitialize
   */
  void OnInitialize() override;

private:
  void ShowColor();

  Dali::Ui::InteractiveView mSurface;
  Dali::Ui::Label           mValue;
  std::size_t               mIndex{0};
};

} // namespace QueryInterfaceSample
