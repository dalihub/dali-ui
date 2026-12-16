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

#include <dali-ui-components/public-api/text-button.h>
#include <dali-ui-scene3d/dali-ui-scene3d.h>
#include <dali/devel-api/adaptor-framework/application.h>
#include <dali/public-api/adaptor-framework/key.h>
#include <dali/public-api/events/mouse-button.h>

#include <algorithm>
#include <iomanip>
#include <locale>
#include <sstream>
#include <vector>

using namespace Dali;
using namespace Dali::Ui;
using namespace Dali::Ui::Scene3D;

namespace
{
constexpr const char* MODEL_FILE               = RESOURCES_DIR "pbr-spheres.glb";
constexpr const char* STUDIO_DIFFUSE_IBL_FILE  = RESOURCES_DIR "Irradiance.ktx";
constexpr const char* STUDIO_SPECULAR_IBL_FILE = RESOURCES_DIR "Radiance.ktx";
constexpr const char* FOREST_DIFFUSE_IBL_FILE  = RESOURCES_DIR "diffuse.webp";
constexpr const char* FOREST_SPECULAR_IBL_FILE = RESOURCES_DIR "specular.webp";
constexpr float       MODEL_FIT_SIZE           = 360.0f;
constexpr float       CAMERA_DEFAULT_Z         = 650.0f;
constexpr float       PAN_LIMIT_XY             = 500.0f;
constexpr float       PAN_SENSITIVITY          = 1.0f;

struct IblPreset
{
  const char* name;
  const char* diffuseUrl;
  const char* specularUrl;
};

constexpr IblPreset IBL_PRESETS[] = {
  {"studio (ktx)", STUDIO_DIFFUSE_IBL_FILE, STUDIO_SPECULAR_IBL_FILE},
  {"forest (webp)", FOREST_DIFFUSE_IBL_FILE, FOREST_SPECULAR_IBL_FILE},
  {"default", "", ""},
};
constexpr uint32_t IBL_PRESET_COUNT = sizeof(IBL_PRESETS) / sizeof(IBL_PRESETS[0]);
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

    Label title = MakeLabel("Scene3D PBR + IBL + Animation Sample — Drag to Pan, I: IBL, R/Right-Click: Reset", 18.0f, 0xFFFFFF, 40.0f);
    title.SetBackgroundColor(UiColor(0x1F2E46));
    root.Add(title);

    mSceneView = SceneView::New();
    mSceneView.SetBackgroundColor(UiColor(0x162033));
    mSceneView.SetLayoutParams(StackLayoutParams::New().SetWeight(1.0f).SetAlignment(LayoutAlignment::FILL));
    mSceneView.SetImageBasedLightSource(IBL_PRESETS[mIblPresetIndex].diffuseUrl, IBL_PRESETS[mIblPresetIndex].specularUrl);
    mSceneView.TouchEventSignal().Connect(this, &Scene3DExample::OnSceneTouch);
    root.Add(mSceneView);

    mControlRow = StackLayout::New(StackOrientation::HORIZONTAL);
    mControlRow.SetRequestedWidth(MATCH_PARENT);
    mControlRow.SetRequestedHeight(42.0f);
    mControlRow.SetSpacing(6.0f);
    mControlRow.SetPadding(Insets(6.0f, 6.0f, 4.0f, 4.0f));
    mControlRow.SetBackgroundColor(UiColor(0x192538));

    mPlayAllButton = MakeButton("Play All", 88.0f, 0x2A6F4E);
    mPlayAllButton.AsInteractive().ClickedSignal().Connect(this, [this](View, InputEvent)
    {
      PlayAllAnimations();
    });
    mControlRow.Add(mPlayAllButton);

    mStopAllButton = MakeButton("Stop All", 88.0f, 0x7A2E3A);
    mStopAllButton.AsInteractive().ClickedSignal().Connect(this, [this](View, InputEvent)
    {
      StopAllAnimations();
    });
    mControlRow.Add(mStopAllButton);

    mIblButton = MakeButton("Next IBL", 92.0f, 0x3D5A80);
    mIblButton.AsInteractive().ClickedSignal().Connect(this, [this](View, InputEvent)
    {
      CycleIbl();
    });
    mControlRow.Add(mIblButton);

    root.Add(mControlRow);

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

  TextButton MakeButton(const Dali::String& text, float width, uint32_t bgRgbColor)
  {
    TextButton button = TextButton::New(text);
    button.SetRequestedWidth(width);
    button.SetRequestedHeight(34.0f);
    button.SetBackgroundColor(UiColor(bgRgbColor));
    button.SetTextColor(UiColor(0xFFFFFF));
    button.SetFontSize(13.0f);
    button.SetHorizontalAlignment(LayoutAlignment::CENTER);
    button.SetVerticalAlignment(LayoutAlignment::CENTER);
    return button;
  }

  void PopulateAnimationButtons()
  {
    const uint32_t animCount = mModel.GetAnimationCount();
    mAnimations.clear();
    mAnimationPlaying.assign(animCount, false);
    mAnimationButtons.clear();
    mAnimations.reserve(animCount);
    mAnimationButtons.reserve(animCount);

    for(uint32_t i = 0u; i < animCount; ++i)
    {
      const Dali::String animName = mModel.GetAnimationName(i);
      Animation          anim     = animName.Empty() ? mModel.GetAnimation(i) : mModel.GetAnimation(animName);
      if(anim)
      {
        anim.SetLoopCount(0);
      }
      mAnimations.push_back(anim);

      std::ostringstream labelStream;
      labelStream << "S" << i;
      TextButton btn = MakeButton(labelStream.str().c_str(), 44.0f, 0x2B3B55);
      btn.AsInteractive().ClickedSignal().Connect(this, [this, i](View, InputEvent)
      {
        ToggleAnimation(i);
      });
      mControlRow.Add(btn);
      mAnimationButtons.push_back(btn);
    }
  }

  void UpdateAnimationButtonColors()
  {
    for(size_t i = 0u; i < mAnimationButtons.size(); ++i)
    {
      const bool playing = (i < mAnimationPlaying.size()) && mAnimationPlaying[i];
      mAnimationButtons[i].SetBackgroundColor(UiColor(playing ? 0x2E7D9E : 0x2B3B55));
    }
  }

  void PlayAllAnimations()
  {
    for(size_t i = 0u; i < mAnimations.size(); ++i)
    {
      if(mAnimations[i])
      {
        mAnimations[i].SetLoopCount(0);
        mAnimations[i].Play();
        mAnimationPlaying[i] = true;
      }
    }
    UpdateAnimationButtonColors();
    UpdateStatusText();
  }

  void StopAllAnimations()
  {
    for(size_t i = 0u; i < mAnimations.size(); ++i)
    {
      if(mAnimations[i])
      {
        mAnimations[i].Stop();
      }
      mAnimationPlaying[i] = false;
    }
    UpdateAnimationButtonColors();
    UpdateStatusText();
  }

  void ToggleAnimation(uint32_t index)
  {
    if(index >= mAnimations.size() || !mAnimations[index])
    {
      return;
    }

    if(mAnimationPlaying[index])
    {
      mAnimations[index].Stop();
      mAnimationPlaying[index] = false;
    }
    else
    {
      mAnimations[index].SetLoopCount(0);
      mAnimations[index].Play();
      mAnimationPlaying[index] = true;
    }
    UpdateAnimationButtonColors();
    UpdateStatusText();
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
    uint32_t playingCount = 0u;
    for(bool playing : mAnimationPlaying)
    {
      if(playing)
      {
        ++playingCount;
      }
    }

    const char* statusText = "loading";
    if(mModelStatus == Model3D::ResourceStatus::READY)
    {
      statusText = "yes";
    }
    else if(mModelStatus == Model3D::ResourceStatus::FAILED)
    {
      statusText = "failed";
    }

    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::fixed << std::setprecision(1)
           << "Model ready: " << statusText
           << " | Anims: " << playingCount << "/" << mAnimations.size()
           << " | IBL: " << IBL_PRESETS[mIblPresetIndex].name
           << " | Camera XY: (" << mCameraPanOffset.x << ", " << mCameraPanOffset.y << ")"
           << " | I: IBL, R/Right-click: reset, Esc: quit";
    mStatusLabel.SetText(stream.str().c_str());
  }

  void OnModelResourceReady(Model3D /*model*/, Model3D::ResourceStatus status)
  {
    mModelStatus = status;
    if(mModelStatus == Model3D::ResourceStatus::READY)
    {
      PopulateAnimationButtons();
    }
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

  void CycleIbl()
  {
    mIblPresetIndex = (mIblPresetIndex + 1u) % IBL_PRESET_COUNT;
    const IblPreset& preset = IBL_PRESETS[mIblPresetIndex];
    mSceneView.SetImageBasedLightSource(preset.diffuseUrl, preset.specularUrl);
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
      CycleIbl();
    }
  }

private:
  Application&            mApplication;
  SceneView               mSceneView;
  Camera3D                mCamera;
  Model3D                 mModel;
  StackLayout             mControlRow;
  TextButton              mPlayAllButton;
  TextButton              mStopAllButton;
  TextButton              mIblButton;
  std::vector<TextButton> mAnimationButtons;
  std::vector<Animation>  mAnimations;
  std::vector<bool>       mAnimationPlaying;
  Label                   mStatusLabel;
  PanGestureDetector      mPanDetector;
  Vector2                 mCameraPanOffset{Vector2::ZERO};
  Model3D::ResourceStatus mModelStatus{Model3D::ResourceStatus::PREPARING};
  uint32_t                mIblPresetIndex{0u};
};

int DALI_EXPORT_API main(int argc, char** argv)
{
  Application application = Application::New(&argc, &argv);
  UiConfig::New().Apply();
  Scene3DExample example(application);
  application.MainLoop();
  return 0;
}
