# MediaView 샘플

Tizen에서 앱이 소유한 MMPlayer 또는 Camera의 영상을 같은 MediaView 예제로 비교합니다. **WINDOW**에서는 앱이 MMFW에 네이티브 창과 영상의 출력 영역(ROI)을 전달합니다. **IMAGE**에서는 앱이 MMFW에서 프레임 소스를 얻어 뷰에 연결합니다. 두 방식 모두 재생·정지와 카메라 미리보기는 앱이 제어합니다.

## 빌드와 실행

- MediaView의 기본 WINDOW 출력을 지원하는 dali-ui, `tizen-core-wl`, `capi-media-player`, `capi-media-camera` 개발 패키지가 필요합니다. 빌드용 헤더와 기기의 MMFW 라이브러리 모두 `*_DISPLAY_TYPE_OVERLAY2`와 `*_get_media_frame_source()`를 제공해야 합니다. 해당 API가 아직 배포되지 않은 이미지에서는 호환되는 로컬 MMFW 빌드를 사용합니다. IMAGE 실행에는 mediatool과 `dali3-extension-media-frame-source-plugin`도 필요합니다.
- dali-ui 저장소 루트에서 대상에 맞게 설정한 GBS 프로필로 샘플 RPM을 빌드합니다. 아래 예는 RPi4(aarch64)용입니다. Ubuntu 호스트에 Tizen 멀티미디어·Wayland 개발 패키지가 없으면 CMake가 이 샘플을 건너뜁니다.

```sh
gbs build -P rpi4 -A aarch64 --include-all --packaging-dir samples/media-view/packaging
```

기기에 RPM을 설치하고 앱에서 읽을 수 있는 `/home/video-01.mp4`를 준비합니다. 기기에서 다음 명령으로 실행하면 Player + IMAGE로 시작합니다. Camera는 카메라 권한과 사용 가능한 미리보기 장치가 필요하며, RPi4에서는 설정된 더미 영상을 사용할 수 있습니다.

```sh
app_launcher -s com.samsung.dali.media-view
```

화면에서 **Output**을 한 번 누르면 WINDOW가 됩니다. **Camera**를 누르면 같은 출력 방식으로 미리보기를 시작합니다. Tizen 그래픽 세션과 필요한 권한이 있는 실행 환경에서는 인자로 초기 상태를 선택할 수도 있습니다. `--window`는 마지막 인자로 전달합니다.

```sh
/usr/apps/com.samsung.dali.media-view/bin/media-view.example player /home/video-01.mp4 --window
/usr/apps/com.samsung.dali.media-view/bin/media-view.example camera --window
```

## 화면에서 확인할 동작

| 조작 | 확인할 동작 |
|---|---|
| **Output** | IMAGE ↔ WINDOW. 샘플은 이전 세션을 정리하고 새 MediaView와 생산자를 만듭니다. |
| **Start / Resume**, **Stop** | 선택한 MMFW 세션으로 재생 또는 미리보기를 시작·정지합니다. **Pause**와 **Seek +5s**는 Player 전용입니다. |
| **Half size** | 영상이 가운데에서 절반 크기로 바뀝니다. WINDOW에서는 앱이 새 ROI를 MMFW에 전달합니다. |
| **Radius** | 영상의 둥근 모서리 밖으로 자홍색 배경이 보입니다. WINDOW에서는 MediaView가 투명 영역의 모양을 바꿉니다. |
| **Scene** | 영상 영역을 제거했다가 복귀합니다. WINDOW에서는 앱이 MMFW 평면의 가시성도 바꿉니다. |
| **Reset view**, **Restart source** | 뷰의 크기·모서리 등 표시 설정을 초기화하거나 현재 생산자와 출력을 다시 연결합니다. **Quit** 또는 뒤로 가기 키로 종료합니다. |
| **Crop**, **H flip**, **V flip**, **Source** | IMAGE에서 프레임 표시와 소스 연결·해제를 조작합니다. `ClearSource()` 후에도 뷰는 IMAGE로 유지됩니다. |

RPi4에서 WINDOW를 확인할 때는 실제 HDMI 화면도 함께 보세요. 이번 샘플 검증에서 MMPlayer의 하드웨어 영상 평면은 크기 변경·숨김·복귀를 따랐지만 compositor 캡처의 영상 영역은 검게 보였습니다. 더미 Camera의 컬러바는 IMAGE 캡처에서 확인했고, WINDOW 합성 화면의 컬러바는 확인하지 못했습니다.

## 앱 코드에서 참고할 부분

| 함수 | 앱 개발자가 가져갈 동작 |
|---|---|
| `BindWindowOutput()` | 씬에 올린 뷰의 레이아웃을 마친 뒤 `Window::Get(view).GetNativeHandle()`에서 `tizen_core_wl_window_h`를 얻습니다. MMFW의 destination ROI 모드와 실제 화면 사각형을 설정한 다음 Player 또는 Camera에 `OVERLAY2`로 창을 연결합니다. |
| `UpdateWindowRoi()`, `SetWindowVisible()` | 출력 사각형이 달라졌을 때만 MMFW를 갱신하고 뷰 또는 창을 숨길 때 외부 영상 평면도 숨깁니다. RPi4 카메라는 ROI를 바꾸려면 동작 중인 미리보기를 잠시 멈췄다가 재개합니다. |
| `ConnectFrameSource()`, `CloseProducer()` | IMAGE에서는 `media_frame_source_h`를 원래 타입 그대로 `Any`에 담아 `SetSource()`에 전달합니다. 종료 시 생산자를 정지하고 `ClearSource()`로 연결을 해제한 뒤 생산자를 파괴합니다. |

WINDOW에서 뷰에는 Player·Camera 핸들을 넘기지 않습니다. IMAGE로 전환한 뷰는 첫 연결 실패나 소스 해제 후에도 영상이 빈 상태로 남습니다. WINDOW로 돌아가려면 새 뷰를 생성합니다. 두 출력의 호출 순서는 위키와 실행 코드에서 확인할 수 있습니다. [한국어 위키](../../wiki/MediaView-(kr).md) · [English wiki](../../wiki/MediaView.md) · [실행 코드](media-view-example.cpp)

MMFW의 상태별 호출 순서, 지원 표시 모드, 필요한 권한과 오류 복구는 대상 SDK에 설치된 `<player.h>`, `<camera.h>` 및 Tizen MMFW API 문서를 확인하세요. [Player 가이드](https://samsungtizenos.com/docs/application/native/guides/multimedia/media-playback) · [Camera 가이드](https://samsungtizenos.com/docs/application/native/guides/multimedia/camera) · [Tizen Native API](https://samsungtizenos.com/docs/application/native/overview)
