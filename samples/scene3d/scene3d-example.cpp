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

#include <dali-ui-scene3d/dali-ui-scene3d.h>
#include <dali/devel-api/adaptor-framework/application.h>
#include <dali/public-api/adaptor-framework/key.h>
#include <dali/public-api/events/mouse-button.h>

#include <algorithm>
#include <iomanip>
#include <locale>
#include <sstream>

using namespace Dali;
using namespace Dali::Ui;
using namespace Dali::Ui::Scene3D;

namespace
{
constexpr const char* MODEL_FILE        = RESOURCES_DIR "pbr-spheres.glb";
constexpr const char* DIFFUSE_IBL_FILE  = RESOURCES_DIR "diffuse.webp";
constexpr const char* SPECULAR_IBL_FILE = RESOURCES_DIR "specular.webp";
constexpr float       MODEL_FIT_SIZE    = 360.0f;
constexpr float       CAMERA_DEFAULT_Z  = 650.0f;
constexpr float       PAN_LIMIT_XY      = 500.0f;
constexpr float       PAN_SENSITIVITY   = 1.0f;
} // namespace

class Scene3DExample : public ConnectionTracker
{
public:
  explicit Scene3DExample(Application& application)
  : mApplication(application)
  {
    mApplication.InitSignal().Connect(this, &Scene3DExample::OnInit);
  }

private:
  void OnInit(Application application)
  {
    Window window = application.GetWindow();
    window.SetBackgroundColor(UiColor(0x0E1522));
    window.KeyEventSignal().Connect(this, &Scene3DExample::OnKeyEvent);

    StackLayout root = StackLayout::New(StackOrientation::VERTICAL);
    root.SetRequestedWidth(MATCH_PARENT);
    root.SetRequestedHeight(MATCH_PARENT);
    root.SetSpacing(6.0f);
    root.SetPadding(Insets(12.0f, 12.0f, 12.0f, 12.0f));

    Label title = MakeLabel("Scene3D PBR + IBL Sample — Drag to Pan, I to Toggle IBL, R / Right-Click to Reset", 18.0f, 0xFFFFFF, 40.0f);
    title.SetBackgroundColor(UiColor(0x1F2E46));
    root.Add(title);

    mSceneView = SceneView::New();
    mSceneView.SetBackgroundColor(UiColor(0x162033));
    mSceneView.SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f).SetAlignment(LayoutAlignment::FILL));
    mSceneView.SetImageBasedLightSource(DIFFUSE_IBL_FILE, SPECULAR_IBL_FILE);
    mSceneView.TouchEventSignal().Connect(this, &Scene3DExample::OnSceneTouch);
    root.Add(mSceneView);

    mStatusLabel = MakeLabel("Loading model: pbr-spheres.glb ...", 14.0f, 0xCFE2F3, 38.0f);
    mStatusLabel.SetBackgroundColor(UiColor(0x151E2E));
    root.Add(mStatusLabel);

    mCamera = Camera3D::New();
    mCamera.SetFieldOfView(Radian(Degree(45.0f)));
    mCamera.SetNearClippingPlane(10.0f);
    mCamera.SetFarClippingPlane(4000.0f);
    ApplyCameraPan();
    mSceneView.SetCamera(mCamera);

    mModel = Model3D::New(MODEL_FILE);
    mModel.SetProperty(Actor::Property::SIZE, Vector3(MODEL_FIT_SIZE, MODEL_FIT_SIZE, MODEL_FIT_SIZE));
    mModel.ResourceReadySignal().Connect(this, &Scene3DExample::OnModelResourceReady);
    mSceneView.AddView3D(mModel);

    mPanDetector = PanGestureDetector::New();
    mPanDetector.Attach(mSceneView);
    mPanDetector.DetectedSignal().Connect(this, &Scene3DExample::OnPan);

    window.Add(root);
  }

  Label MakeLabel(const char* text, float fontSize, uint32_t rgbColor, float height)
  {
    Label label = Label::New(text);
    label.SetRequestedWidth(MATCH_PARENT);
    label.SetRequestedHeight(height);
    label.SetFontSize(fontSize);
    label.SetTextColor(UiColor(rgbColor));
    label.SetVerticalTextAlignment(Text::Alignment::CENTER);
    label.SetPadding(Insets(10.0f, 10.0f, 4.0f, 4.0f));
    return label;
  }

  void ApplyCameraPan()
  {
    const Vector3 cameraPosition(mCameraPanOffset.x, mCameraPanOffset.y, CAMERA_DEFAULT_Z);
    const Vector3 targetPosition(mCameraPanOffset.x, mCameraPanOffset.y, 0.0f);
    mCamera.SetPosition(cameraPosition);
    mCamera.SetTargetPosition(targetPosition);
  }

  void UpdateStatusText()
  {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::fixed << std::setprecision(1)
           << "Model ready: " << (mModelReady ? "yes" : "loading")
           << " | IBL: " << (mIblEnabled ? "forest" : "default")
           << " | Camera XY: (" << mCameraPanOffset.x << ", " << mCameraPanOffset.y << ")"
           << " | I: toggle IBL, R/Right-click: reset, Esc: quit";
    mStatusLabel.SetText(stream.str().c_str());
  }

  void OnModelResourceReady(Model3D model)
  {
    mModelReady = (model.GetResourceStatus() == Model3D::ResourceStatus::READY);
    UpdateStatusText();
  }

  bool OnSceneTouch(Actor, TouchEvent event)
  {
    if(event.GetPointCount() > 0u &&
       event.GetState(0u) == PointState::DOWN &&
       event.GetMouseButton(0u) == MouseButton::SECONDARY)
    {
      ResetCamera();
      return true;
    }
    return false;
  }

  void OnPan(Actor, PanGesture gesture)
  {
    if(gesture.GetState() == GestureState::STARTED || gesture.GetState() == GestureState::CONTINUING)
    {
      const Vector2 displacement = gesture.GetDisplacement();
      mCameraPanOffset.x         = std::clamp(mCameraPanOffset.x - displacement.x * PAN_SENSITIVITY, -PAN_LIMIT_XY, PAN_LIMIT_XY);
      mCameraPanOffset.y         = std::clamp(mCameraPanOffset.y - displacement.y * PAN_SENSITIVITY, -PAN_LIMIT_XY, PAN_LIMIT_XY);
      ApplyCameraPan();
      UpdateStatusText();
    }
  }

  void ResetCamera()
  {
    mCameraPanOffset = Vector2::ZERO;
    ApplyCameraPan();
    UpdateStatusText();
  }

  void ToggleIbl()
  {
    mIblEnabled = !mIblEnabled;
    if(mIblEnabled)
    {
      mSceneView.SetImageBasedLightSource(DIFFUSE_IBL_FILE, SPECULAR_IBL_FILE);
    }
    else
    {
      mSceneView.SetImageBasedLightSource("", "");
    }
    UpdateStatusText();
  }

  void OnKeyEvent(Window, KeyEvent event)
  {
    if(event.GetState() != KeyEvent::DOWN)
    {
      return;
    }

    if(IsKey(event, DALI_KEY_ESCAPE) || IsKey(event, DALI_KEY_BACK))
    {
      mApplication.Quit();
      return;
    }

    const Dali::String logicalKey = event.GetLogicalKey();
    const Dali::String keyName    = event.GetKeyName();
    if(logicalKey == "r" || logicalKey == "R" || keyName == "r" || keyName == "R")
    {
      ResetCamera();
    }
    else if(logicalKey == "i" || logicalKey == "I" || keyName == "i" || keyName == "I")
    {
      ToggleIbl();
    }
  }

private:
  Application&       mApplication;
  SceneView          mSceneView;
  Camera3D           mCamera;
  Model3D            mModel;
  Label              mStatusLabel;
  PanGestureDetector mPanDetector;
  Vector2            mCameraPanOffset{Vector2::ZERO};
  bool               mModelReady{false};
  bool               mIblEnabled{true};
};

int DALI_EXPORT_API main(int argc, char** argv)
{
  Application application = Application::New(&argc, &argv);
  UiConfig::New().Apply();
  Scene3DExample example(application);
  application.MainLoop();
  return 0;
}
