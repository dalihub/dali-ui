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

#include <dali-ui-foundation/extension-api/web-view.h>
#include <dali-ui-foundation/integration-api/web-view-impl.h>
#include <dali/devel-api/adaptor-framework/web-engine/web-engine-profile.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Extension
{
namespace WebView
{
namespace
{
Integration::WebViewImpl& GetImpl(Ui::WebView& view)
{
  DALI_ASSERT_ALWAYS(view);
  return static_cast<Integration::WebViewImpl&>(view.GetImplementation());
}
} // namespace

void SetCertificateConfirmationCallback(Ui::WebView view, CertificateConfirmationCallback callback)
{
  GetImpl(view).SetCertificateConfirmationCallback(std::move(callback));
}

CloseRequestedSignalType& CloseRequestedSignal(Ui::WebView view)
{
  return GetImpl(view).CloseRequestedSignal();
}

ImeOpenedSignalType& ImeOpenedSignal(Ui::WebView view)
{
  return GetImpl(view).ImeOpenedSignal();
}

ImeClosedSignalType& ImeClosedSignal(Ui::WebView view)
{
  return GetImpl(view).ImeClosedSignal();
}

bool RequestPageVisibility(Ui::WebView view, PageVisibilityState state)
{
  return GetImpl(view).RequestPageVisibility(state);
}

void SetAtkUsageAllowed(Ui::WebView view, bool allowed)
{
  GetImpl(view).SetAtkUsageAllowed(allowed);
}

bool IsWebEngineReady()
{
  return Integration::WebViewImpl::EnsureEngineType() && Dali::WebEngineRuntime::IsReady();
}

bool WaitForWebEngineReady(uint32_t timeoutMs)
{
  return Integration::WebViewImpl::EnsureEngineType() && Dali::WebEngineRuntime::WaitForReady(timeoutMs);
}

void SetMediaPlaybackLoadStartedCallback(Ui::WebView view, MediaPlaybackCallback callback)
{
  GetImpl(view).SetMediaPlaybackLoadStartedCallback(std::move(callback));
}

void SetMediaPlaybackVideoReadyCallback(Ui::WebView view, MediaPlaybackCallback callback)
{
  GetImpl(view).SetMediaPlaybackVideoReadyCallback(std::move(callback));
}

void SetMediaPlaybackReadyCallback(Ui::WebView view, MediaPlaybackCallback callback)
{
  GetImpl(view).SetMediaPlaybackReadyCallback(std::move(callback));
}

void SetMediaPlaybackStartedCallback(Ui::WebView view, MediaPlaybackCallback callback)
{
  GetImpl(view).SetMediaPlaybackStartedCallback(std::move(callback));
}

void SetMediaPlaybackFinishedCallback(Ui::WebView view, MediaPlaybackCallback callback)
{
  GetImpl(view).SetMediaPlaybackFinishedCallback(std::move(callback));
}

void SetMediaPlaybackStoppedCallback(Ui::WebView view, MediaPlaybackCallback callback)
{
  GetImpl(view).SetMediaPlaybackStoppedCallback(std::move(callback));
}

AudioTracksChangedSignalType& AudioTracksChangedSignal(Ui::WebView view)
{
  return GetImpl(view).AudioTracksChangedSignal();
}

DrmInitDataReceivedSignalType& DrmInitDataReceivedSignal(Ui::WebView view)
{
  return GetImpl(view).DrmInitDataReceivedSignal();
}

void SetDrmInitCompletedCallback(Ui::WebView view, DrmInitCompletedCallback callback)
{
  GetImpl(view).SetDrmInitCompletedCallback(std::move(callback));
}

DrmErrorSignalType& DrmErrorSignal(Ui::WebView view)
{
  return GetImpl(view).DrmErrorSignal();
}

MediaPlayerMessageReceivedSignalType& MediaPlayerMessageReceivedSignal(Ui::WebView view)
{
  return GetImpl(view).MediaPlayerMessageReceivedSignal();
}

SubtitlePlaybackStartedSignalType& SubtitlePlaybackStartedSignal(Ui::WebView view)
{
  return GetImpl(view).SubtitlePlaybackStartedSignal();
}

SubtitlePlaybackPausedSignalType& SubtitlePlaybackPausedSignal(Ui::WebView view)
{
  return GetImpl(view).SubtitlePlaybackPausedSignal();
}

SubtitlePlaybackResumedSignalType& SubtitlePlaybackResumedSignal(Ui::WebView view)
{
  return GetImpl(view).SubtitlePlaybackResumedSignal();
}

SubtitlePlaybackStoppedSignalType& SubtitlePlaybackStoppedSignal(Ui::WebView view)
{
  return GetImpl(view).SubtitlePlaybackStoppedSignal();
}

SubtitleVisibilityChangedSignalType& SubtitleVisibilityChangedSignal(Ui::WebView view)
{
  return GetImpl(view).SubtitleVisibilityChangedSignal();
}

SubtitleSeekStartedSignalType& SubtitleSeekStartedSignal(Ui::WebView view)
{
  return GetImpl(view).SubtitleSeekStartedSignal();
}

SubtitleSeekCompletedSignalType& SubtitleSeekCompletedSignal(Ui::WebView view)
{
  return GetImpl(view).SubtitleSeekCompletedSignal();
}

SubtitleDataReceivedSignalType& SubtitleDataReceivedSignal(Ui::WebView view)
{
  return GetImpl(view).SubtitleDataReceivedSignal();
}

void SetSubtitleLanguages(Ui::WebView view, const Dali::String& languages)
{
  GetImpl(view).SetSubtitleLanguages(languages);
}

DownloadableFontDescriptorReceivedSignalType& DownloadableFontDescriptorReceivedSignal(Ui::WebView view)
{
  return GetImpl(view).DownloadableFontDescriptorReceivedSignal();
}

ParentalRatingCheckRequestedSignalType& ParentalRatingCheckRequestedSignal(Ui::WebView view)
{
  return GetImpl(view).ParentalRatingCheckRequestedSignal();
}

void SetParentalRatingCheckResult(Ui::WebView view, const Dali::String& mediaUrl, bool passed)
{
  GetImpl(view).SetParentalRatingCheckResult(mediaUrl, passed);
}

void SetBroadcastDecoder(Ui::WebView view, WebHardwareDecoder decoder)
{
  GetImpl(view).SetBroadcastDecoder(decoder);
}

WebHardwareDecoderCapability GetHardwareDecoderCapability(Ui::WebView view)
{
  return GetImpl(view).GetHardwareDecoderCapability();
}

void ReleaseMediaPlayers(Ui::WebView view)
{
  GetImpl(view).ReleaseMediaPlayers();
}

void SetNextMediaForMediaSwitch(Ui::WebView view, int32_t mediaId)
{
  GetImpl(view).SetNextMediaForMediaSwitch(mediaId);
}

void PlayMedia(Ui::WebView view, int32_t mediaId)
{
  GetImpl(view).PlayMedia(mediaId);
}

void PauseMedia(Ui::WebView view, int32_t mediaId)
{
  GetImpl(view).PauseMedia(mediaId);
}

void SetMediaVisibility(Ui::WebView view, int32_t mediaId, bool visible)
{
  GetImpl(view).SetMediaVisibility(mediaId, visible);
}

void SetMediaGeometry(Ui::WebView view, const Dali::Rect<int32_t>& geometry)
{
  GetImpl(view).SetMediaGeometry(geometry);
}

double GetMediaCurrentTime(Ui::WebView view)
{
  return GetImpl(view).GetMediaCurrentTime();
}

bool SetActiveDrmSystem(Ui::WebView view, const Dali::String& drmSystemId)
{
  return GetImpl(view).SetActiveDrmSystem(drmSystemId);
}

bool SetMediaTranslatedUrl(Ui::WebView view, const Dali::String& url)
{
  return GetImpl(view).SetMediaTranslatedUrl(url);
}
} // namespace WebView
} // namespace Extension
} // namespace Ui
} // namespace DALI_NAMESPACE
