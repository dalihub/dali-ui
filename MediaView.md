# DALi UI Foundation - MediaView

[→ 한국어 문서](MediaView-(kr).md)

`Dali::Ui::MediaView` presents video from an application-owned player or camera in two ways. In both modes the application uses MMFW APIs to control playback or preview.

| Output | What the app connects | What MediaView presents |
|---|---|---|
| WINDOW | A Tizen native window and a destination rectangle (ROI) on the player or camera | A cutout onto the external video plane, with optional rounded corners |
| IMAGE | A borrowed `media_frame_source_h` from the player or camera to `view.SetSource()` | Frames rendered inside the UI, with crop and flip controls |

Include `<dali-ui-foundation/public-api/views/media/media-view.h>` and apply `Dali::Ui::UiConfig::New().Apply()` after creating the Application and before entering its main loop. IMAGE connections require the matching mediatool implementation and `dali3-extension-media-frame-source-plugin`.

## Window output on Tizen

1. Enable window transparency and add a sized `MediaView::New()` to the scene. `SetCornerRadius()` shapes the cutout. Put an opaque UI background behind the view to cover the area outside the rounded corners.
2. Once layout has run, get the native handle of the view's top-level window and the view's screen bounds. In this Tizen Wayland example, `parent` is a layout already attached to the window.

```cpp
#include <cmath>
#include <tizen_core_wl.h>
#include <dali-ui-foundation/public-api/layouts/layout-controller.h>

window.SetTransparency(true);
auto view = Dali::Ui::MediaView::New();
view.SetRequestedWidth(640.0f);
view.SetRequestedHeight(360.0f);
view.SetCornerRadius(Dali::Vector4(24.0f, 24.0f, 24.0f, 24.0f));
parent.Add(view);

auto host = Dali::Window::Get(view);
if(!host)
{
  return;
}
Dali::Ui::LayoutController::Get(host).ProcessLayouts();
auto native = host.GetNativeHandle();
if(!native.IsType<tizen_core_wl_window_h>())
{
  return;
}
auto target = native.Get<tizen_core_wl_window_h>();
auto bounds = view.CalculateScreenBounds();
int x = static_cast<int>(std::lround(bounds.x));
int y = static_cast<int>(std::lround(bounds.y));
int w = static_cast<int>(std::lround(bounds.width));
int h = static_cast<int>(std::lround(bounds.height));
if(!target || w <= 0 || h <= 0)
{
  return;
}
```

3. Configure the MMFW session in the following order. Check the result of each call and clean up the session if a step fails.

| Step | MMPlayer | Camera |
|---|---|---|
| Create | `player_create`, then `player_set_uri` while IDLE | `camera_create` leaves the camera in CREATED |
| Set destination | `player_set_display_mode(player, PLAYER_DISPLAY_MODE_DST_ROI)` → `player_set_display_roi_area(player, x, y, w, h)` | `camera_set_display_mode(camera, CAMERA_DISPLAY_MODE_CUSTOM_ROI)` → `camera_attr_set_display_roi_area(camera, x, y, w, h)` |
| Bind the window | `player_set_display(player, PLAYER_DISPLAY_TYPE_OVERLAY2, target)` | `camera_set_display(camera, CAMERA_DISPLAY_TYPE_OVERLAY2, target)` |
| Start | `player_prepare` → `player_start` | `camera_start_preview` |
| Shut down | `player_stop` → `player_unprepare` → `player_destroy` | `camera_stop_preview` → `camera_destroy` |

**Size and visibility.** When the view moves or resizes, send its new screen coordinates and size to MMFW. The sample checks for a changed rectangle in `LayoutFinishedSignal()`. On the RPi4 dummy camera backend it stops an active preview, applies the ROI and restarts preview. When hiding the window or removing the view from the scene, hide the plane with `player_set_display_visible()` or `camera_set_display_visible()`. Synchronize ROI and visibility when showing the view again.

**Switching to IMAGE and back.** Leave `SetSource()` unused in WINDOW mode. Its first call selects IMAGE for that view, even if the connection fails. While waiting for a frame, after failure, or after `ClearSource()`, the view shows no media. Its own background and other visuals retain their normal behavior. Create a new MediaView to return to WINDOW. The sample also recreates the MMFW session when switching modes. After obtaining a frame source, MMPlayer only permits display type NONE for that session.

**Runnable example and MMFW reference.** Use the sample's `Output` button to compare both modes. See `BindWindowOutput()`, `UpdateWindowRoi()` and `SetWindowVisible()` for the full implementation. [MediaView sample](../samples/media-view/README.md)

Consult your target SDK's `<player.h>`, `<camera.h>` and the MMFW reference for valid states, display modes, privileges and error codes. Availability of `OVERLAY2` and the frame-source getters depends on the SDK and device image. [Player guide](https://samsungtizenos.com/docs/application/native/guides/multimedia/media-playback) · [Camera guide](https://samsungtizenos.com/docs/application/native/guides/multimedia/camera) · [Tizen Native API](https://samsungtizenos.com/docs/application/native/overview)

## Connecting an IMAGE source on Tizen

Obtain the player source while the player is IDLE, with display NONE and
gapless disabled. Connect the view before preparing the player. Wrap the
source in `Dali::Any` with its original `media_frame_source_h` type.

```cpp
// player already exists and has its URI configured; check each CAPI result.
media_frame_source_h source = nullptr;
if(player_get_media_frame_source(player, &source) != PLAYER_ERROR_NONE)
{
  return;
}

auto view = Dali::Ui::MediaView::New(Dali::Any(source));
if(!view)
{
  return; // Plugin unavailable, source unsupported, or already connected.
}

view.SetRequestedWidth(640.0f);
view.SetRequestedHeight(360.0f);
window.Add(view);
// Now call player_prepare(player), then player_start(player).
```

For camera, set display NONE and obtain the source with
`camera_get_media_frame_source()` in the CREATED state. Connect and add the
view before `camera_start_preview()`. A source connection and a public
media-packet preview callback are mutually exclusive.

## Construction and IMAGE lifecycle

| API | Behavior |
|---|---|
| `New()` | Creates a view for an app-managed window underlay |
| `New(Any)` | Returns a connected view, or an empty handle on failure |
| `SetSource(Any)` | Releases the previous connection; failure leaves the view disconnected |
| `GetSource()` | Returns the borrowed source, or an empty Any |
| `ClearSource()` | Disconnects callbacks and returns retained packets; repeated calls are safe |
| `SetSourceCrop(Rect<float>)` | Sets a normalized crop before source rotation; invalid values preserve the previous crop |
| `SetHorizontalFlipEnabled(bool)` / `SetVerticalFlipEnabled(bool)` | Reflects the image along the display axes after source rotation |

The default crop is `(0, 0, 1, 1)` and both flips are disabled. Crop values
must be finite, remain inside the source, and have positive width and height.
The cropped, rotated image preserves its aspect ratio within the view.

Use all MediaView APIs on the DALi event thread. One source supports one
MediaView. Removing the view from the scene returns its packets and clears
its texture; adding it again resumes presentation when new frames arrive.

For shutdown, stop the producer, call `view.ClearSource()`, unparent/reset
the view, then unprepare/destroy the player or destroy the camera. The
producer owns the source; MediaView does not extend the producer's lifetime.

The backend keeps one pending frame and the three most recently presented
packets. RETURN_BUFFER returns all packets immediately. This policy does
not track GPU completion. Gapless playback and keep_screen are unsupported.

## Tizen validation executables

Build player/camera with `--define 'media_view_tests 1'` in GBS. Run
`player_test_media_view_ui 30` or `camera_test_media_view_ui 30` with
`XDG_RUNTIME_DIR=/run WAYLAND_DISPLAY=wayland-0`. Player uses
`/home/video-01.mp4`; camera needs a configured preview source. These tests
exercise crop, flips, resize, scene removal/reconnection, ten stop/start
cycles, and teardown. Confirm actual screen contents as well as `RESULT PASS`.

## Rendering and natural size

In IMAGE mode, MediaView supplies frames to the internal StreamedImageVisual, which declares
corner radius and borderline capabilities. It shares the image vertex and
fragment shaders without adding state to ImageVisual. Crop and flips use
signed pixelArea; quarter turns enable the IS_REQUIRED_SWAP_UV shader variant.
MediaView converts the backend's displayed size to the uncropped, unrotated
content size expected by the visual, keeping texture padding out of layout.
The cropped and rotated frame dimensions determine wrap-content measurement
and aspect fitting. A 256×64 crop fits a 200×200 view as 200×50. Requested
dimensions take precedence; with one requested dimension, the other follows
the frame aspect ratio. Frame geometry changes invalidate measurement even
when the Texture handle is unchanged. No frame means zero content natural size.
