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

#include <dali-ui-foundation/extension-api/web-audio-tracks-info.h>
#include <dali-ui-foundation/extension-api/web-downloadable-font-descriptor.h>
#include <dali-ui-foundation/extension-api/web-drm-error.h>
#include <dali-ui-foundation/extension-api/web-drm-init-completion-info.h>
#include <dali-ui-foundation/extension-api/web-drm-init-data.h>
#include <dali-ui-foundation/extension-api/web-media-playback-info.h>
#include <dali-ui-foundation/extension-api/web-parental-rating-info.h>
#include <dali-ui-foundation/extension-api/web-subtitle-data.h>
#include <dali-ui-foundation/extension-api/web-subtitle-track-info.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-browser-media.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Extension
{
// Decision objects refer to the engine object that is valid only during the callback.
struct WebMediaPlaybackInfo::Impl
{
  Dali::WebEngineMediaPlaybackInfo& info;
};

struct WebDrmInitCompletionInfo::Impl
{
  Dali::WebEngineDrmInitCompletionInfo& info;
};

// Value objects own a deep copy of the engine data.
struct WebAudioTracksInfo::Impl
{
  Dali::WebEngineAudioTracksInfo data;
};

struct WebDrmInitData::Impl
{
  Dali::WebEngineDrmInitData data;
};

struct WebDrmError::Impl
{
  Dali::WebEngineDrmError data;
};

struct WebSubtitleData::Impl
{
  Dali::WebEngineSubtitleData data;
};

struct WebSubtitleTrackInfo::Impl
{
  Dali::WebEngineSubtitleTrackInfo data;
};

struct WebDownloadableFontDescriptor::Impl
{
  Dali::WebEngineDownloadableFontDescriptor data;
};

struct WebParentalRatingInfo::Impl
{
  Dali::WebEngineParentalRatingInfo data;
};
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
