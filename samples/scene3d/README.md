# Scene3D PBR + IBL `Model3D` Sample

## Purpose

This sample demonstrates loading and displaying a glTF 2.0 PBR metallic-roughness 3D scene (`pbr-spheres.glb`) illuminated by Image-Based Lighting (IBL) cubemaps (`Irradiance.ktx` / `Radiance.ktx` and `diffuse.webp` / `specular.webp`) inside a 2D UI layout using `dali-ui-scene3d`, with interactive X/Y camera panning and live IBL preset cycling.

### Demonstrated Public APIs

- `Dali::Ui::Scene3D::SceneView` — `SceneView::New()`, `SceneView::SetCamera()`, `SceneView::AddView3D()`, `SceneView::SetImageBasedLightSource()`
- `Dali::Ui::Scene3D::Camera3D` — `Camera3D::New()`, `SetFieldOfView()`, `SetNearClippingPlane()`, `SetFarClippingPlane()`, `SetPosition()`, `SetTargetPosition()`
- `Dali::Ui::Scene3D::Model3D` — `Model3D::New(modelUrl)`, `GetResourceStatus()`, `ResourceReadySignal()`, `GetAnimationCount()` / `GetAnimationName()` / `GetAnimation()`, and automatic bounding-box fit-to-size scaling when `Dali::Actor::Property::SIZE` is set
- Animation controls — `Play All`, `Stop All`, and per-sphere (`S0`–`S8`) toggle buttons to play/stop the 9 embedded glTF animations (`Bounce_0`–`Bounce_8`) in `pbr-spheres.glb`
- `Dali::PanGestureDetector` — attached to `SceneView` to translate pointer/touch drag displacements into smooth X/Y camera panning

> Note: Like other desktop samples in `samples/`, this sample uses `<dali/devel-api/adaptor-framework/application.h>` (`Dali::Application`) solely for application main-loop bootstrap. All 3D scene, camera, model, and gesture interactions use public APIs.

## Prerequisites & Resources

- `dali3-core`, `dali3-adaptor`, `dali3-ui-foundation`, `dali3-ui-components`, and `dali3-ui-scene3d` built and installed to `$DESKTOP_PREFIX` (with `PKG_CONFIG_PATH="$DESKTOP_PREFIX/lib/pkgconfig:$PKG_CONFIG_PATH"` and `LD_LIBRARY_PATH="$DESKTOP_PREFIX/lib:$LD_LIBRARY_PATH"` on Linux).
- Required sample assets under `samples/scene3d/res/` (automatically wired to `RESOURCES_DIR` by `DALI_ADD_SAMPLE`):
  - `pbr-spheres.glb` — self-contained glTF 2.0 PBR showcase with a 3x3 grid of smooth UV spheres (`POSITION`, `NORMAL`, `TANGENT`, `TEXCOORD_0`) spanning gold metal, brushed chrome (with tangent-space normal map, AO, and emissive center band), and crimson dielectric ceramic across roughness values `[0.08, 0.45, 0.90]`
  - `Irradiance.ktx` — Studio diffuse irradiance HDR cubemap (`RGB16F`, 6 faces, 1 mipmap level)
  - `Radiance.ktx` — Studio specular pre-filtered PMREM HDR cubemap (`RGB16F`, 6 faces, 5 mipmap levels)
  - `diffuse.webp` — Forest diffuse irradiance environment cubemap (horizontal cross WebP)
  - `specular.webp` — Forest specular pre-filtered environment cubemap (horizontal cross WebP)

## Build and Run

Run the following commands from the **repository root** (`dali-ui`):

```bash
cmake -S samples -B samples/_build \
  -DCMAKE_INSTALL_PREFIX="$DESKTOP_PREFIX" \
  -DDALI_UI_SAMPLE_LIST="scene3d"
cmake --build samples/_build -j$(nproc)
./samples/scene3d/bin/scene3d.example
```

Alternatively, `cd samples && ./build.sh Debug` builds and installs all samples, producing `./scene3d/bin/scene3d.example` (and `$DESKTOP_PREFIX/bin/scene3d.example`).

## Controls

| Input | Action | Observable Result |
| --- | --- | --- |
| Mouse left-drag / single-finger pan on `SceneView` | Pan `Camera3D` in X/Y | The 3D cube scene shifts smoothly with the cursor across the viewport (clamped to `[-500.0, 500.0]` on X/Y), and the bottom status bar updates `Camera XY: (x, y)` |
| Mouse right-click (`MouseButton::SECONDARY`) or `R` / `r` key | Reset camera | `Camera3D` returns immediately to `(0.0, 0.0, 650.0)` looking at `(0.0, 0.0, 0.0)`, recentering the model and updating `Camera XY: (0.0, 0.0)` |
| `Next IBL` button or `I` / `i` key | Cycle IBL preset | Cycles between `studio (ktx)` (`Irradiance.ktx` / `Radiance.ktx`), `forest (webp)` (`diffuse.webp` / `specular.webp`), and `default` white fallback cubemap (`SetImageBasedLightSource("", "")`) |
| `Escape` or `Back` key | Quit | Exits `scene3d.example` cleanly |

## Expected Verification Behavior

1. On startup, the window displays a header bar, a central `SceneView` viewport, and a bottom status bar.
2. Once asynchronous loading finishes, `Model3D::ResourceReadySignal()` fires with `Model3D::ResourceStatus::READY`, the status bar changes to `Model ready: yes | Anims: 0/9 | IBL: studio (ktx) | Camera XY: (0.0, 0.0) | ...`, and the 3x3 PBR sphere grid appears centered and uniformly scaled within its `360 x 360 x 360` bounding box under Studio KTX HDR IBL reflections:
   - Top row: gold metal (`metallic = 1.0`) from mirror-smooth (`roughness = 0.08`) to matte (`roughness = 0.90`).
   - Middle row: normal-mapped brushed chrome (`metallic = 0.85`) with ambient occlusion and a glowing cyan emissive band on the center sphere.
   - Bottom row: crimson dielectric ceramic (`metallic = 0.0`) from glossy clearcoat reflection to diffuse matte.
3. Clicking `Next IBL` or pressing `I` cycles smoothly through `studio (ktx)` -> `forest (webp)` -> `default` without recreating the scene, and dragging/right-clicking/`R` pans and resets the camera smoothly.
