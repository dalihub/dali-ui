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

#include <dali-ui-foundation/extension-api/web-settings.h>
#include <dali-ui-foundation/integration-api/web-settings-impl.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Extension
{
namespace WebSettings
{
void SetSubtitleNotificationsEnabled(Ui::WebSettings settings, bool enabled)
{
  Integration::GetImpl(settings).SetSubtitleNotificationsEnabled(enabled);
}

void SetMediaPlaybackNotificationsEnabled(Ui::WebSettings settings, bool enabled)
{
  Integration::GetImpl(settings).SetMediaPlaybackNotificationsEnabled(enabled);
}

void SetSoftwareAudioDecodingEnabled(Ui::WebSettings settings, bool enabled)
{
  Integration::GetImpl(settings).SetSoftwareAudioDecodingEnabled(enabled);
}

void SetMousePointerSupportEnabled(Ui::WebSettings settings, bool enabled)
{
  Integration::GetImpl(settings).SetMousePointerSupportEnabled(enabled);
}

void SetAutomaticJavaScriptPopupsAllowed(Ui::WebSettings settings, bool allowed)
{
  Integration::GetImpl(settings).SetAutomaticJavaScriptPopupsAllowed(allowed);
}

void SetDragDropEnabled(Ui::WebSettings settings, bool enabled)
{
  Integration::GetImpl(settings).SetDragDropEnabled(enabled);
}

void SetDoNotTrackEnabled(Ui::WebSettings settings, bool enabled)
{
  Integration::GetImpl(settings).SetDoNotTrackEnabled(enabled);
}
} // namespace WebSettings
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
