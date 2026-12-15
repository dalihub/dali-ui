#ifndef DALI_UI_TEXT_ELLIPSIS_METRICS_H
#define DALI_UI_TEXT_ELLIPSIS_METRICS_H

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

// EXTERNAL INCLUDES
#include <dali/devel-api/text-abstraction/font-client.h>
#include <dali/devel-api/text-abstraction/glyph-info.h>

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/text/text-definitions.h>

namespace DALI_NAMESPACE::Ui::Text
{
inline bool IsValidEllipsisGlyph(const TextAbstraction::GlyphInfo& glyph)
{
  return glyph.fontId != 0u && glyph.index != 0u;
}

/**
 * @brief Resolves the same platform-default ellipsis policy for a request language.
 * @param[in] fontClient Font client owning the glyph.
 * @param[in] fontId Source font supplying the point size.
 * @param[in] allowDefaultFont Whether an absent source may use the default point size.
 * @param[out] metrics Resolved ellipsis metrics.
 * @param[in] language Canonical request language; empty means system defaults.
 * @return True if a usable ellipsis glyph was found.
 */
bool ResolveFontClientEllipsisMetrics(TextAbstraction::FontClient& fontClient,
                                      FontId                       fontId,
                                      bool                         allowDefaultFont,
                                      TextAbstraction::GlyphInfo&  metrics,
                                      const std::string&           language);

} //namespace DALI_NAMESPACE::Ui::Text

#endif // DALI_UI_TEXT_ELLIPSIS_METRICS_H
