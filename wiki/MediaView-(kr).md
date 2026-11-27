# DALi UI Foundation - MediaView

[→ English Documentation](MediaView.md)

`Dali::Ui::MediaView`는 앱이 소유한 Player 또는 Camera의 영상을 두 방식으로 표시합니다. 두 방식 모두 앱이 MMFW API로 재생·정지 또는 미리보기 시작·정지를 제어합니다.

| 출력 | 앱이 연결하는 대상 | MediaView의 역할 |
|---|---|---|
| WINDOW | Player 또는 Camera에 Tizen 네이티브 창과 출력 사각형(ROI)을 전달 | 외부 영상 평면이 보이는 영역과 둥근 모서리를 그립니다. |
| IMAGE | Player 또는 Camera에서 빌린 `media_frame_source_h`를 `view.SetSource()`에 전달 | 받은 프레임을 UI 안에 그리고 crop·반전을 적용합니다. |

`<dali-ui-foundation/public-api/views/media/media-view.h>`를 포함하고 Application 생성 후 main loop 진입 전에 `Dali::Ui::UiConfig::New().Apply()`를 호출합니다. IMAGE 연결에는 대상 플랫폼에 맞는 mediatool 및 `dali3-extension-media-frame-source-plugin`이 필요합니다.

## Tizen WINDOW 출력

1. 앱 창에 투명 출력을 켜고 `MediaView::New()`로 만든 뷰를 크기가 있는 상태로 씬에 추가합니다. `SetCornerRadius()`는 영상이 보이는 구멍의 모양을 정합니다. 모서리 바깥이 앱 배경색으로 보이도록 뷰 뒤에 불투명한 UI 배경을 둡니다.
2. 레이아웃이 끝나면 뷰가 속한 최상위 창의 네이티브 핸들과 뷰의 실제 화면 좌표를 얻습니다. 아래는 Tizen Wayland 샘플의 초기 설정입니다. `parent`는 이미 창에 추가한 레이아웃입니다.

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

3. 앱이 아래 순서로 MMFW를 설정합니다. 각 호출의 반환값을 확인하고 실패하면 다음 단계로 진행하기 전에 세션을 정리합니다.

| 단계 | MMPlayer | Camera |
|---|---|---|
| 준비 | `player_create`, `player_set_uri` 후 IDLE | `camera_create` 후 CREATED |
| 출력 영역 지정 | `player_set_display_mode(player, PLAYER_DISPLAY_MODE_DST_ROI)` → `player_set_display_roi_area(player, x, y, w, h)` | `camera_set_display_mode(camera, CAMERA_DISPLAY_MODE_CUSTOM_ROI)` → `camera_attr_set_display_roi_area(camera, x, y, w, h)` |
| 창 연결 | `player_set_display(player, PLAYER_DISPLAY_TYPE_OVERLAY2, target)` | `camera_set_display(camera, CAMERA_DISPLAY_TYPE_OVERLAY2, target)` |
| 시작 | `player_prepare` → `player_start` | `camera_start_preview` |
| 종료 | `player_stop` → `player_unprepare` → `player_destroy` | `camera_stop_preview` → `camera_destroy` |

**크기와 가시성.** 뷰를 이동하거나 리사이즈하면 앱에서 새 화면 좌표와 크기를 MMFW ROI에 반영합니다. 샘플은 `LayoutFinishedSignal()`에서 바뀐 사각형만 전달합니다. RPi4 더미 카메라는 미리보기 중 ROI가 바뀔 때 정지 → ROI 설정 → 재시작합니다. 창이 가려지거나 뷰를 씬에서 빼면 앱이 `player_set_display_visible()` 또는 `camera_set_display_visible()`로 영상 평면도 숨깁니다. 다시 표시할 때는 현재 ROI와 가시성을 맞춥니다.

**IMAGE와 전환.** WINDOW에서는 `SetSource()`를 호출하지 않습니다. 처음 호출하는 순간 해당 뷰가 IMAGE를 선택합니다. 첫 프레임 대기, 연결 실패, `ClearSource()` 후에는 영상 영역이 비어 있으며 뷰 자체의 배경·다른 visual은 각자의 설정을 따릅니다. WINDOW로 돌아갈 때는 새 MediaView를 만듭니다. 샘플은 모드를 바꿀 때 MMFW 세션도 다시 만듭니다. 프레임 소스를 이미 얻은 MMPlayer 세션에는 다른 display type을 설정할 수 없습니다(NONE 제외).

**실행 예제와 MMFW 참고 자료.** 샘플에서 `Output`을 눌러 두 출력을 비교할 수 있습니다. 창 연결, 영역 갱신, 가시성 처리의 전체 코드는 각각 `BindWindowOutput()`, `UpdateWindowRoi()`, `SetWindowVisible()`에 있습니다. [MediaView 샘플](../samples/media-view/README.md)

Player·Camera의 상태 제약, 표시 모드, 권한, 오류 코드는 사용 중인 Tizen SDK의 `<player.h>`, `<camera.h>`와 MMFW API 레퍼런스에서 확인하세요. 특히 `OVERLAY2`와 프레임 소스 getter의 제공 여부는 대상 이미지 및 SDK 버전에 따라 달라집니다. [Player 가이드](https://samsungtizenos.com/docs/application/native/guides/multimedia/media-playback) · [Camera 가이드](https://samsungtizenos.com/docs/application/native/guides/multimedia/camera) · [Tizen Native API](https://samsungtizenos.com/docs/application/native/overview)

## Tizen IMAGE 소스 연결

player가 IDLE이고 display NONE, gapless 비활성 상태일 때 소스를 얻습니다.
player를 prepare하기 전에 view를 연결합니다. `Dali::Any`에는 원래
`media_frame_source_h` 타입 그대로 넣습니다.

```cpp
// player 생성과 URI 설정이 완료된 상태입니다. 각 CAPI 반환값을 확인합니다.
media_frame_source_h source = nullptr;
if(player_get_media_frame_source(player, &source) != PLAYER_ERROR_NONE)
{
  return;
}

auto view = Dali::Ui::MediaView::New(Dali::Any(source));
if(!view)
{
  return; // 플러그인 없음, 미지원 소스 또는 이미 연결된 소스입니다.
}

view.SetRequestedWidth(640.0f);
view.SetRequestedHeight(360.0f);
window.Add(view);
// 이후 player_prepare(player), player_start(player)를 호출합니다.
```

camera는 CREATED 상태에서 display NONE을 설정하고
`camera_get_media_frame_source()`로 소스를 얻습니다. view를 연결하고
window에 추가한 뒤 `camera_start_preview()`를 호출합니다. 소스 연결과
public media-packet preview callback은 동시에 사용할 수 없습니다.

## 생성 API와 IMAGE 수명

| API | 동작 |
|---|---|
| `New()` | 앱이 관리하는 WINDOW 출력용 view 생성 |
| `New(Any)` | 연결 성공 시 view, 실패 시 빈 handle 반환 |
| `SetSource(Any)` | 이전 연결 해제 후 새 연결 시도; 실패 시 연결 없는 상태 |
| `GetSource()` | 빌린 소스 반환; 연결 없으면 빈 Any |
| `ClearSource()` | callback 해제와 보유 packet 반환; 반복 호출 가능 |
| `SetSourceCrop(Rect<float>)` | 회전 전 source의 정규화 crop 설정; 잘못된 값이면 이전 crop 유지 |
| `SetHorizontalFlipEnabled(bool)` / `SetVerticalFlipEnabled(bool)` | source 회전 이후 화면 축 기준 반전 |

기본 crop은 `(0, 0, 1, 1)`이고 두 flip은 꺼져 있습니다. crop은 유한한
값으로 source 내부에 있어야 하며 width/height는 양수여야 합니다.
crop과 회전을 적용한 이미지의 비율을 유지하면서 view 크기에 맞춥니다.

모든 MediaView API는 DALi 이벤트 스레드에서 호출합니다. 한 소스에는
하나의 MediaView를 연결합니다. 씬에서 view를 제거하면 packet과 texture를
비우며, 다시 추가하면 새 프레임부터 표시를 재개합니다.

종료 순서는 producer 정지 → `view.ClearSource()` → view unparent/reset
→ player unprepare/destroy 또는 camera destroy입니다. 소스는 producer가
소유하고, MediaView가 producer의 수명을 연장하지 않습니다.

백엔드는 pending 프레임 하나와 최근 표시 packet 3개를 보유합니다.
RETURN_BUFFER에서는 모두 즉시 반환합니다. 이 정책은 GPU 완료를
추적하지 않습니다. gapless와 keep_screen은 지원하지 않습니다.

## Tizen 검증 실행 파일

GBS에서 player/camera를 `--define 'media_view_tests 1'`로 빌드합니다.
`XDG_RUNTIME_DIR=/run WAYLAND_DISPLAY=wayland-0` 환경에서
`player_test_media_view_ui 30` 또는 `camera_test_media_view_ui 30`을
실행합니다. player는 `/home/video-01.mp4`, camera는 설정된 preview
소스를 사용합니다. crop, flip, resize, 씬 제거·복귀, stop/start 10회와
종료를 실행하며, `RESULT PASS`와 실제 화면을 함께 확인합니다.

## 렌더링과 자연 크기

IMAGE 모드에서는 MediaView가 내부 StreamedImageVisual에 프레임을 전달한다. 이 Visual은 corner radius와
borderline 지원을 capability로 선언하고 이미지 vertex·fragment shader를 재사용한다.
일반 ImageVisual에는 상태를 추가하지 않으며 crop·반전은 signed pixelArea로,
90/270도 계열은 IS_REQUIRED_SWAP_UV shader 변형으로 처리한다. MediaView 연결부에서
백엔드의 표시 크기를 crop·회전 전 콘텐츠 크기로 변환하므로 texture padding은 레이아웃에 포함되지 않는다.
crop·회전 후 프레임 크기가 wrap-content 측정과 aspect fitting의 기준이다.
256×64 crop은 200×200 뷰에서 200×50으로 표시한다. requested 크기가 우선하며,
한 축만 지정하면 다른 축은 콘텐츠 종횡비로 정한다. Texture 핸들이 같아도
프레임의 표시 정보가 바뀌면 측정을 무효화한다. 프레임이 없으면 콘텐츠 자연 크기는 0이다.
