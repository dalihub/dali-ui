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

#include <dali-ui-foundation/public-api/views/view.h>

namespace QueryInterfaceSample
{
/**
 * @brief A card that increments its counter on each tap.
 */
class CounterCard : public Dali::Ui::View
{
public:
  static CounterCard New();

private:
  explicit CounterCard(Dali::Ui::ViewImpl& impl)
  : View(impl)
  {
  }
};

/**
 * @brief A card that advances through a palette on each tap.
 */
class ColorCard : public Dali::Ui::View
{
public:
  static ColorCard New();

private:
  explicit ColorCard(Dali::Ui::ViewImpl& impl)
  : View(impl)
  {
  }
};
} // namespace QueryInterfaceSample
