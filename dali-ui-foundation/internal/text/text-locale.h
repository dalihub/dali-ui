#ifndef DALI_UI_TEXT_LOCALE_H
#define DALI_UI_TEXT_LOCALE_H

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
#include <dali/integration-api/adaptor-framework/locale-context.h>
#include <string>
#include <string_view>

namespace DALI_NAMESPACE::Ui::Text
{
// The legacy language getter retains the encoding of a language-only locale.
// Otherwise the full name contains the region needed by font selection.
// Copy this event-thread reference before retaining it or passing it to a worker.
inline const std::string& GetSystemTextLocale()
{
  const auto& language = Dali::Integration::LocaleContext::GetLanguageCode();
  return language.find('.') != std::string::npos ? language : Dali::Integration::LocaleContext::GetLocaleName();
}

// Compare both legacy getter values, not normalized language tags: ko_KR.UTF-8
// and ko_KR are equivalent, but en.UTF-8 and en have different language getters.
inline bool IsSameTextLocale(std::string_view previous, std::string_view next)
{
  return previous.substr(0u, previous.find('.')) == next.substr(0u, next.find('.')) &&
         previous.substr(0u, previous.find('_')) == next.substr(0u, next.find('_'));
}
} // namespace DALI_NAMESPACE::Ui::Text

#endif // DALI_UI_TEXT_LOCALE_H
