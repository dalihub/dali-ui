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

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/text/replacement/replacement-render-state.h>

namespace DALI_NAMESPACE::Ui::Text
{
void ReplacementRenderState::Clear(TextAbstraction::BidirectionalSupport& bidirectionalSupport)
{
  Clear(bidirectionalSupport, false);
}

void ReplacementRenderState::Clear(TextAbstraction::BidirectionalSupport& bidirectionalSupport, bool secure)
{
  if(secure)
  {
    projection.WipeProcessingText();
    if(processingModel)
    {
      processingModel->mLogicalModel->SecureClear(true);
    }
  }
  if(processingModel)
  {
    processingModel->mLogicalModel->ClearBidirectionalParagraphInfo(bidirectionalSupport);
    processingModel->mLogicalModel->mBidirectionalParagraphInfo.Clear();
  }
  processingModel = nullptr;
  finalElision.Clear();
  placements.Clear();
  projection       = ReplacementProjection{};
  layoutSize       = Size::ZERO;
  sourceRevision   = 0u;
  layoutGeneration = 0u;
  attempted        = false;
}

} //namespace DALI_NAMESPACE::Ui::Text
