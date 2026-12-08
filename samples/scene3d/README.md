# Scene3D `Model3D` Sample

## Purpose

This sample demonstrates loading and displaying a multi-node glTF 2.0 3D scene (`textured-cube-scene.gltf`) inside a 2D UI layout using `dali-ui-scene3d`, with interactive X/Y camera panning driven by pointer or touch drag gestures.

### Demonstrated Public APIs

- `Dali::Ui::Scene3D::SceneView` — `SceneView::New()`, `SceneView::SetCamera()`, `SceneView::AddView3D()`
- `Dali::Ui::Scene3D::Camera3D` — `Camera3D::New()`, `SetFieldOfView()`, `SetNearClippingPlane()`, `SetFarClippingPlane()`, `SetPosition()`, `SetTargetPosition()`
- `Dali::Ui::Scene3D::Model3D` — `Model3D::New(modelUrl)`, `IsResourceReady()`, `ResourceReadySignal()`, and automatic bounding-box fit-to-size scaling when `Dali::Actor::Property::SIZE` is set
- `Dali::PanGestureDetector` — attached to `SceneView` to translate pointer/touch drag displacements into smooth X/Y camera panning

> Note: Like other desktop samples in `samples/`, this sample uses `<dali/devel-api/adaptor-framework/application.h>` (`Dali::Application`) solely for application main-loop bootstrap. All 3D scene, camera, model, and gesture interactions use public APIs.

## Prerequisites & Resources

- `dali3-core`, `dali3-adaptor`, `dali3-ui-foundation`, `dali3-ui-components`, and `dali3-ui-scene3d` built and installed to `$DESKTOP_PREFIX` (with `PKG_CONFIG_PATH="$DESKTOP_PREFIX/lib/pkgconfig:$PKG_CONFIG_PATH"` and `LD_LIBRARY_PATH="$DESKTOP_PREFIX/lib:$LD_LIBRARY_PATH"` on Linux).
- Required sample assets under `samples/scene3d/res/` (automatically wired to `RESOURCES_DIR` by `DALI_ADD_SAMPLE`):
  - `textured-cube-scene.gltf` — glTF 2.0 scene with a rotated root node, a central textured cube, two child satellite cubes (one textured + coral-tinted, one solid cyan), and a slate pedestal plinth
  - `textured-cube-scene.bin` — external binary vertex/index buffer
  - `checker.png` — 64x64 RGBA checkerboard BaseColor texture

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
| `Escape` or `Back` key | Quit | Exits `scene3d.example` cleanly |

## Expected Verification Behavior

1. On startup, the window displays a header bar, a central `SceneView` viewport, and a bottom status bar.
2. Once asynchronous loading finishes, `Model3D::ResourceReadySignal()` fires, the status bar changes to `Model ready: yes | Camera XY: (0.0, 0.0) | ...`, and the multi-node 3D turntable scene appears centered and uniformly scaled within its `320 x 320 x 320` bounding box:
   - A central 3D cube with the multi-color `checker.png` BaseColor texture.
   - A coral-tinted textured satellite cube on the upper left, a solid cyan satellite cube on the upper right, and a dark slate plinth underneath.
3. Dragging inside the `SceneView` pans the camera smoothly without distorting perspective, and right-clicking inside `SceneView` or pressing `R` recenters the scene.
