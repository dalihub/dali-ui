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

#include <dali-ui-foundation/public-api/layouts/layout-controller.h>
#include <dali-ui-foundation/public-api/layouts/stack-layout-params.h>
#include <dali-ui-foundation/public-api/layouts/stack-layout.h>
#include <dali-ui-foundation/public-api/views/view-impl.h>
#include <dali-ui-foundation/public-api/views/view.h>
#include <dali-ui-scene3d/devel-api/model-components/model-node3d.h>
#include <dali-ui-scene3d/public-api/views/camera3d/camera3d.h>
#include <dali-ui-scene3d/public-api/views/model3d/model3d.h>
#include <dali-ui-scene3d/public-api/views/scene-view/scene-view.h>
#include <dali-ui-scene3d/public-api/views/view3d/view3d.h>
#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-event-thread-callback.h>
#include <dali/devel-api/actors/camera-actor-devel.h>
#include <dali/devel-api/object/type-registry.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/public-api/actors/actor.h>
#include <dali/public-api/actors/camera-actor.h>
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/math/vector2.h>
#include <dali/public-api/math/vector3.h>
#include <dali/public-api/render-tasks/render-task-list.h>
#include <dali/public-api/render-tasks/render-task.h>
#include <dali/public-api/rendering/renderer.h>
#include <dali/public-api/rendering/texture-set.h>
#include <dali/public-api/rendering/texture.h>

#include <cmath>
#include <cstdint>
#include <utility>

using namespace Dali;
using namespace Dali::Ui::Scene3D;

void utc_dali_scene_view_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_scene_view_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{

constexpr const char* TRIANGLE_GLB_URL  = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/minimal-triangle.glb";
constexpr const char* CUBEMAP_4X3_URL   = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-4x3.webp";
constexpr const char* CUBEMAP_6X1_URL   = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-6x1.webp";
constexpr const char* CUBEMAP_3X4_URL   = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-3x4.webp";
constexpr const char* CUBEMAP_1X6_URL   = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-cubemap-1x6.webp";
constexpr const char* EQUIRECT_2X1_URL  = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-equirect-2x1.webp";
constexpr const char* KTX_IRRADIANCE_RGB16F_URL = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-irradiance-rgb16f.ktx";
constexpr const char* KTX_RADIANCE_RGB16F_URL   = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/env-radiance-rgb16f-mips.ktx";
constexpr const char* NON_EXISTENT_ENV_URL      = DALI_UI_SCENE3D_TEST_RESOURCE_DIR "/non-existent-env.webp";

Actor FindSkyboxActor(SceneView sceneView)
{
  Ui::View asView    = sceneView;
  Actor    rootLayer = Ui::GetImpl(asView).GetOffScreenRenderableSourceActor();
  if(!rootLayer)
  {
    return Actor();
  }
  return rootLayer.FindChildByName("SkyBox");
}

Texture GetSkyboxTexture(Actor skybox)
{
  if(!skybox || skybox.GetRendererCount() == 0u)
  {
    return Texture();
  }
  TextureSet textures = skybox.GetRendererAt(0u).GetTextures();
  if(!textures || textures.GetTextureCount() == 0u)
  {
    return Texture();
  }
  return textures.GetTexture(0u);
}

bool PumpUntilSkyboxMatches(UiTestApplication& application, SceneView sceneView, uint32_t expectedWidth, uint32_t expectedHeight, int maxAttempts = 10)
{
  auto matches = [&]() -> bool
  {
    Actor   skybox = FindSkyboxActor(sceneView);
    Texture tex    = GetSkyboxTexture(skybox);
    return tex && tex.GetWidth() == expectedWidth && tex.GetHeight() == expectedHeight;
  };

  for(int attempt = 0; attempt < maxAttempts; ++attempt)
  {
    Dali::Adaptor::Get().ProcessIdle();
    application.SendNotification();
    application.Render();
    if(matches())
    {
      return true;
    }
    Test::WaitForEventThreadTrigger(1, 5);
    Dali::Adaptor::Get().ProcessIdle();
    application.SendNotification();
    application.Render();
    if(matches())
    {
      return true;
    }
  }
  return matches();
}

CameraActor GetUnderlyingCamera(Camera3D camera)
{
  return CameraActor::DownCast(camera.GetChildAt(0u));
}

Renderer FindFirstRenderer(Actor root)
{
  if(!root)
  {
    return Renderer();
  }
  if(root.GetRendererCount() > 0u)
  {
    return root.GetRendererAt(0u);
  }
  const uint32_t childCount = root.GetChildCount();
  for(uint32_t i = 0u; i < childCount; ++i)
  {
    Renderer found = FindFirstRenderer(root.GetChildAt(i));
    if(found)
    {
      return found;
    }
  }
  return Renderer();
}

float GetRendererMaxLod(Renderer renderer)
{
  if(!renderer)
  {
    return -1.0f;
  }
  const Property::Index index = renderer.GetPropertyIndex("uMaxLOD");
  if(index == Property::INVALID_INDEX)
  {
    return -1.0f;
  }
  return renderer.GetProperty<float>(index);
}

float GetRendererIblIntensity(Renderer renderer)
{
  if(!renderer)
  {
    return -1.0f;
  }
  const Property::Index index = renderer.GetPropertyIndex("uIblIntensity");
  return (index != Property::INVALID_INDEX) ? renderer.GetProperty<float>(index) : -1.0f;
}

Texture GetIblDiffuseTexture(Renderer renderer)
{
  if(!renderer)
  {
    return Texture();
  }
  TextureSet textureSet = renderer.GetTextures();
  if(!textureSet)
  {
    return Texture();
  }
  const uint32_t count = textureSet.GetTextureCount();
  // IBL slots are appended last: [base+0]=BRDF, [base+1]=diffuse, [base+2]=specular.
  return (count >= 3u) ? textureSet.GetTexture(count - 2u) : Texture();
}

Texture GetIblSpecularTexture(Renderer renderer)
{
  if(!renderer)
  {
    return Texture();
  }
  TextureSet textureSet = renderer.GetTextures();
  if(!textureSet)
  {
    return Texture();
  }
  const uint32_t count = textureSet.GetTextureCount();
  return (count >= 3u) ? textureSet.GetTexture(count - 1u) : Texture();
}

bool PumpUntilModelReady(UiTestApplication& application, Model3D model, int maxAttempts = 10)
{
  for(int attempt = 0; attempt < maxAttempts; ++attempt)
  {
    if(model.GetResourceStatus() == Model3D::ResourceStatus::READY)
    {
      application.SendNotification();
      application.Render();
      return true;
    }
    Dali::Adaptor::Get().ProcessIdle();
    application.SendNotification();
    application.Render();
    if(model.GetResourceStatus() == Model3D::ResourceStatus::READY)
    {
      return true;
    }
    Test::WaitForEventThreadTrigger(1, 5);
    Dali::Adaptor::Get().ProcessIdle();
    application.SendNotification();
    application.Render();
  }
  return model.GetResourceStatus() == Model3D::ResourceStatus::READY;
}

bool PumpUntilIblMatches(UiTestApplication& application, Renderer renderer, float expectedMaxLod, uint32_t expectedDiffuseSize, uint32_t expectedSpecularSize, int maxAttempts = 10)
{
  auto matches = [&]() -> bool
  {
    Texture diffuse  = GetIblDiffuseTexture(renderer);
    Texture specular = GetIblSpecularTexture(renderer);
    if(!diffuse || !specular)
    {
      return false;
    }
    const float maxLod = GetRendererMaxLod(renderer);
    return std::fabs(maxLod - expectedMaxLod) < 0.001f &&
           diffuse.GetWidth() == expectedDiffuseSize &&
           specular.GetWidth() == expectedSpecularSize;
  };

  for(int attempt = 0; attempt < maxAttempts; ++attempt)
  {
    Dali::Adaptor::Get().ProcessIdle();
    application.SendNotification();
    application.Render();
    if(matches())
    {
      return true;
    }
    Test::WaitForEventThreadTrigger(1, 5);
    Dali::Adaptor::Get().ProcessIdle();
    application.SendNotification();
    application.Render();
    if(matches())
    {
      return true;
    }
  }
  return matches();
}
} // namespace

int UtcDaliSceneViewHandleOperationsAndTypeRegistryP(void)
{
  UiTestApplication application;
  SceneView         emptyView;
  DALI_TEST_CHECK(!emptyView);

  SceneView sceneView = SceneView::New();
  DALI_TEST_CHECK(sceneView);
  DALI_TEST_CHECK(!SceneView::DownCast(Actor::New()));
  DALI_TEST_CHECK(!SceneView::DownCast(BaseHandle()));

  SceneView copied(sceneView);
  DALI_TEST_CHECK(copied == sceneView);

  SceneView copyAssigned;
  copyAssigned = copied;
  DALI_TEST_CHECK(copyAssigned == sceneView);

  SceneView moved(std::move(copied));
  DALI_TEST_CHECK(moved == sceneView);

  SceneView moveAssigned;
  moveAssigned = std::move(copyAssigned);
  DALI_TEST_CHECK(moveAssigned == sceneView);

  TypeInfo typeInfo = TypeRegistry::Get().GetTypeInfo("SceneView");
  DALI_TEST_CHECK(typeInfo);
  SceneView created = SceneView::DownCast(typeInfo.CreateInstance());
  DALI_TEST_CHECK(created);
  END_TEST;
}

int UtcDaliSceneViewDefaultCamera(void)
{
  UiTestApplication application;

  SceneView sceneView = SceneView::New();
  DALI_TEST_CHECK(SceneView::DownCast(Actor(sceneView)) == sceneView);

  Camera3D defaultCamera = sceneView.GetCamera();
  DALI_TEST_CHECK(defaultCamera);
  DALI_TEST_CHECK(!sceneView.SetCamera(Camera3D()));
  DALI_TEST_CHECK(sceneView.GetCamera() == defaultCamera);
  END_TEST;
}

int UtcDaliSceneViewSetAndDisconnectCamera(void)
{
  UiTestApplication application;
  SceneView         sceneView     = SceneView::New();
  Camera3D          defaultCamera = sceneView.GetCamera();
  application.GetWindow().Add(sceneView);

  RenderTaskList taskList   = application.GetScene().GetRenderTaskList();
  RenderTask     renderTask = taskList.GetTask(taskList.GetTaskCount() - 1u);
  Camera3D       camera     = Camera3D::New();
  DALI_TEST_CHECK(sceneView.SetCamera(camera));
  DALI_TEST_CHECK(sceneView.GetCamera() == camera);
  DALI_TEST_CHECK(renderTask.GetCameraActor().GetParent() == camera);

  camera.Unparent();
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(!camera.GetParent());
  DALI_TEST_CHECK(sceneView.GetCamera() == defaultCamera);
  DALI_TEST_CHECK(renderTask.GetCameraActor().GetParent() == defaultCamera);
  END_TEST;
}

int UtcDaliSceneViewNestedCamera(void)
{
  UiTestApplication application;
  SceneView         sceneView     = SceneView::New();
  Camera3D          defaultCamera = sceneView.GetCamera();
  Camera3D          parent        = Camera3D::New();
  Camera3D          child         = Camera3D::New();
  View3D            view          = View3D::DownCast(parent);
  DALI_TEST_CHECK(view);
  view.Add(child);
  DALI_TEST_CHECK(sceneView.SetCamera(parent));
  application.GetWindow().Add(sceneView);

  DALI_TEST_CHECK(child.GetParent() == view);
  DALI_TEST_CHECK(sceneView.SetCamera(child));
  DALI_TEST_CHECK(child.GetParent() == view);
  DALI_TEST_CHECK(sceneView.GetCamera() == child);

  view.Remove(child);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(!child.GetParent());
  DALI_TEST_CHECK(sceneView.GetCamera() == defaultCamera);
  END_TEST;
}

int UtcDaliSceneViewCameraTransition(void)
{
  UiTestApplication application;
  SceneView         sceneView   = SceneView::New();
  Camera3D          destination = Camera3D::New();
  destination.SetPosition(Vector3(10.0f, 20.0f, 100.0f));
  application.GetWindow().Add(sceneView);
  application.SendNotification();
  application.Render();

  RenderTaskList taskList      = application.GetScene().GetRenderTaskList();
  RenderTask     renderTask    = taskList.GetTask(taskList.GetTaskCount() - 1u);
  CameraActor    initialCamera = renderTask.GetCameraActor();

  sceneView.StartCameraTransition(destination, 0.2f);
  application.SendNotification();
  application.Render(16);
  application.SendNotification();

  DALI_TEST_CHECK(sceneView.GetCamera() == destination);
  DALI_TEST_CHECK(!sceneView.SetCamera(Camera3D::New()));
  CameraActor transitionCamera = renderTask.GetCameraActor();
  DALI_TEST_CHECK(transitionCamera != initialCamera);
  DALI_TEST_CHECK(transitionCamera.GetParent() != destination);

  application.Render(250);
  application.SendNotification();

  DALI_TEST_CHECK(sceneView.GetCamera() == destination);
  DALI_TEST_CHECK(renderTask.GetCameraActor().GetParent() == destination);
  END_TEST;
}

int UtcDaliSceneViewAddAndRemoveView3D(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  Camera3D camera = Camera3D::New();
  sceneView.AddView3D(View3D());
  sceneView.RemoveView3D(View3D());

  sceneView.AddView3D(camera);
  Actor rootLayer = camera.GetParent();
  DALI_TEST_CHECK(rootLayer);
  DALI_TEST_CHECK(rootLayer != sceneView);
  DALI_TEST_CHECK(rootLayer.GetParent() == sceneView);
  DALI_TEST_CHECK(camera.GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE));
  DALI_TEST_EQUALS(sceneView.GetChildViewCount(), 0u, TEST_LOCATION);

  sceneView.RemoveView3D(camera);
  DALI_TEST_CHECK(!camera.GetParent());
  END_TEST;
}

int UtcDaliSceneViewAdd2DViewChild(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  Ui::View          childView = Ui::View::New();
  application.GetWindow().Add(sceneView);

  sceneView.Add(childView);
  DALI_TEST_CHECK(childView.GetParent() == sceneView);
  DALI_TEST_EQUALS(sceneView.GetChildViewCount(), 1u, TEST_LOCATION);

  sceneView.Remove(childView);
  DALI_TEST_CHECK(!childView.GetParent());
  DALI_TEST_EQUALS(sceneView.GetChildViewCount(), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliSceneViewSizeWindowResizeAndDisconnectionP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  Ui::View          asView    = sceneView;
  Ui::ViewImpl&     viewImpl  = Ui::GetImpl(asView);

  DALI_TEST_CHECK(viewImpl.GetOffScreenRenderableSourceActor());
  DALI_TEST_CHECK(!viewImpl.IsOffScreenRenderTaskExclusive());

  Window window = application.GetWindow();
  window.Add(sceneView);
  DALI_TEST_CHECK(viewImpl.IsOffScreenRenderTaskExclusive());

  Dali::Vector<RenderTask> tasks;
  CustomActorImpl&         customImpl = sceneView.GetImplementation();
  customImpl.GetOffScreenRenderTasks(tasks, false);
  DALI_TEST_EQUALS(tasks.Count(), 0u, TEST_LOCATION);
  customImpl.GetOffScreenRenderTasks(tasks, true);
  DALI_TEST_EQUALS(tasks.Count(), 1u, TEST_LOCATION);

  Actor(sceneView).SetProperty(Actor::Property::SIZE, Vector2(400.0f, 200.0f));
  application.SendNotification();
  application.Render();

  CameraActor nativeCamera = GetUnderlyingCamera(sceneView.GetCamera());
  DALI_TEST_EQUALS(nativeCamera.GetAspectRatio(), 2.0f, TEST_LOCATION);

  window.SetPositionSize(PositionSize(0, 0, 640, 480));
  application.SendNotification();
  application.Render();

  window.Remove(sceneView);
  DALI_TEST_CHECK(!viewImpl.IsOffScreenRenderTaskExclusive());
  END_TEST;
}

int UtcDaliSceneViewLayoutResizeUpdatesCameraAspectRatioP(void)
{
  UiTestApplication application;
  Window            window    = application.GetWindow();
  Ui::StackLayout   root      = Ui::StackLayout::New(Ui::StackOrientation::VERTICAL);
  SceneView         sceneView = SceneView::New();
  Camera3D          camera    = Camera3D::New();
  sceneView.SetCamera(camera);
  sceneView.SetLayoutParams(Ui::StackLayoutParams::New().SetWeight(1.0f).SetAlignment(Ui::LayoutAlignment::FILL));
  root.SetRequestedWidth(300.0f);
  root.SetRequestedHeight(200.0f);
  root.Add(sceneView);
  window.Add(root);

  Ui::LayoutController::Get(window).ProcessLayouts();
  DALI_TEST_EQUALS(sceneView.GetProperty<float>(Actor::Property::SIZE_WIDTH), 300.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(sceneView.GetProperty<float>(Actor::Property::SIZE_HEIGHT), 200.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(camera.GetAspectRatio(), 1.5f, TEST_LOCATION);

  root.SetRequestedWidth(400.0f);
  Ui::LayoutController::Get(window).ProcessLayouts();
  DALI_TEST_EQUALS(sceneView.GetProperty<float>(Actor::Property::SIZE_WIDTH), 400.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(sceneView.GetProperty<float>(Actor::Property::SIZE_HEIGHT), 200.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(camera.GetAspectRatio(), 2.0f, TEST_LOCATION);

  root.SetRequestedHeight(100.0f);
  Ui::LayoutController::Get(window).ProcessLayouts();
  DALI_TEST_EQUALS(sceneView.GetProperty<float>(Actor::Property::SIZE_HEIGHT), 100.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(camera.GetAspectRatio(), 4.0f, TEST_LOCATION);
  Ui::View asView    = sceneView;
  Actor    rootLayer = Ui::GetImpl(asView).GetOffScreenRenderableSourceActor();
  DALI_TEST_EQUALS(rootLayer.GetProperty<Vector3>(Actor::Property::SIZE).x, 400.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(rootLayer.GetProperty<Vector3>(Actor::Property::SIZE).y, 100.0f, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneViewTransitionEdgeCasesP(void)
{
  UiTestApplication application;
  Window            window    = application.GetWindow();
  SceneView         sceneView = SceneView::New();
  window.Add(sceneView);
  application.SendNotification();
  application.Render();

  Camera3D defaultCamera = sceneView.GetCamera();
  sceneView.StartCameraTransition(Camera3D(), 0.2f);
  DALI_TEST_CHECK(sceneView.GetCamera() == defaultCamera);

  // Transition to the already active camera resets immediately in Process().
  sceneView.StartCameraTransition(defaultCamera, 0.2f);
  application.SendNotification();
  application.Render(16);
  DALI_TEST_CHECK(sceneView.SetCamera(defaultCamera));

  // Overlapping transition request is ignored; unparented destination is re-added on Process().
  Camera3D destination1 = Camera3D::New();
  Camera3D destination2 = Camera3D::New();
  destination1.SetPosition(Vector3(10.0f, 20.0f, 30.0f));
  sceneView.StartCameraTransition(destination1, 0.5f);
  sceneView.StartCameraTransition(destination2, 0.5f);
  DALI_TEST_CHECK(sceneView.GetCamera() == destination1);

  destination1.Unparent();
  DALI_TEST_CHECK(!destination1.GetParent());
  application.SendNotification();
  application.Render(16);
  DALI_TEST_CHECK(destination1.GetParent());

  // Disconnecting from scene while a transition is active stops and resets it.
  window.Remove(sceneView);
  DALI_TEST_CHECK(sceneView.SetCamera(destination2));

  // Destroying a SceneView while a transition animation is active cleans up safely.
  {
    SceneView transientView = SceneView::New();
    Camera3D  transientDest = Camera3D::New();
    transientDest.SetPosition(Vector3(5.0f, 15.0f, 25.0f));
    transientView.StartCameraTransition(transientDest, 0.5f);
    application.SendNotification();
    application.Render(16);
  }
  END_TEST;
}

int UtcDaliSceneViewTransitionOrthographicAndProjectionDirectionP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);
  application.SendNotification();
  application.Render();

  Camera3D perspHorizontal = Camera3D::New();
  Camera3D perspVertical   = Camera3D::New();
  GetUnderlyingCamera(perspHorizontal).SetProperty(DevelCameraActor::Property::PROJECTION_DIRECTION, DevelCameraActor::ProjectionDirection::HORIZONTAL);
  GetUnderlyingCamera(perspVertical).SetProperty(DevelCameraActor::Property::PROJECTION_DIRECTION, DevelCameraActor::ProjectionDirection::VERTICAL);

  DALI_TEST_CHECK(sceneView.SetCamera(perspHorizontal));
  sceneView.StartCameraTransition(perspVertical, 0.05f);
  application.SendNotification();
  application.Render(16);
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(sceneView.GetCamera() == perspVertical);

  Camera3D perspHorizontal2 = Camera3D::New();
  GetUnderlyingCamera(perspHorizontal2).SetProperty(DevelCameraActor::Property::PROJECTION_DIRECTION, DevelCameraActor::ProjectionDirection::HORIZONTAL);
  sceneView.StartCameraTransition(perspHorizontal2, 0.05f);
  application.SendNotification();
  application.Render(16);
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(sceneView.GetCamera() == perspHorizontal2);

  Camera3D orthoVertical = Camera3D::New();
  orthoVertical.SetProjectionMode(Camera3D::ProjectionMode::ORTHOGRAPHIC);
  GetUnderlyingCamera(orthoVertical).SetProperty(DevelCameraActor::Property::PROJECTION_DIRECTION, DevelCameraActor::ProjectionDirection::VERTICAL);
  sceneView.StartCameraTransition(orthoVertical, 0.05f);
  application.SendNotification();
  application.Render(16);
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(sceneView.GetCamera() == orthoVertical);

  Camera3D orthoHorizontal = Camera3D::New();
  orthoHorizontal.SetProjectionMode(Camera3D::ProjectionMode::ORTHOGRAPHIC);
  GetUnderlyingCamera(orthoHorizontal).SetProperty(DevelCameraActor::Property::PROJECTION_DIRECTION, DevelCameraActor::ProjectionDirection::HORIZONTAL);
  sceneView.StartCameraTransition(orthoHorizontal, 0.05f);
  application.SendNotification();
  application.Render(16);
  application.Render(100);
  application.SendNotification();
  DALI_TEST_CHECK(sceneView.GetCamera() == orthoHorizontal);
  END_TEST;
}

int UtcDaliSceneViewSetImageBasedLightSourceOnSceneP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  int                     readyCount = 0;
  Model3D::ResourceStatus lastStatus = Model3D::ResourceStatus::PREPARING;
  Model3D                 model      = Model3D::New(TRIANGLE_GLB_URL);
  model.ResourceReadySignal().Connect(&application, [&readyCount, &lastStatus](Model3D, Model3D::ResourceStatus status)
  {
    ++readyCount;
    lastStatus = status;
  });
  sceneView.AddView3D(model);

  DALI_TEST_CHECK(PumpUntilModelReady(application, model));
  DALI_TEST_EQUALS(readyCount, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(lastStatus, Model3D::ResourceStatus::READY, TEST_LOCATION);

  Renderer renderer = FindFirstRenderer(model);
  DALI_TEST_CHECK(renderer);

  // Initially uses 1x1x6 white dummy cubemap fallback (uMaxLOD == 1.0f).
  DALI_TEST_EQUALS(GetRendererMaxLod(renderer), 1.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblDiffuseTexture(renderer).GetWidth(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblSpecularTexture(renderer).GetWidth(), 1u, TEST_LOCATION);

  // Load 4x3 cubemap (4x4 faces) as diffuse and 2:1 equirectangular (8x8 faces, 4 mip levels) as specular.
  sceneView.SetImageBasedLightSource(CUBEMAP_4X3_URL, EQUIRECT_2X1_URL);
  DALI_TEST_CHECK(PumpUntilIblMatches(application, renderer, 4.0f, 4u, 8u));

  // Applying IBL must not re-emit Model3D::ResourceReadySignal.
  DALI_TEST_EQUALS(readyCount, 1, TEST_LOCATION);
  END_TEST;
}

int UtcDaliSceneViewSetImageBasedLightIntensityP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  DALI_TEST_EQUALS(sceneView.GetImageBasedLightIntensity(), 1.0f, 0.001f, TEST_LOCATION);
  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(TRIANGLE_GLB_URL);
  sceneView.AddView3D(model);
  DALI_TEST_CHECK(PumpUntilModelReady(application, model));

  Renderer renderer = FindFirstRenderer(model);
  DALI_TEST_CHECK(renderer);
  DALI_TEST_EQUALS(GetRendererIblIntensity(renderer), 1.0f, 0.001f, TEST_LOCATION);

  sceneView.SetImageBasedLightIntensity(0.25f);
  DALI_TEST_EQUALS(sceneView.GetImageBasedLightIntensity(), 0.25f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetRendererIblIntensity(renderer), 0.25f, 0.001f, TEST_LOCATION);
  sceneView.SetImageBasedLightSource(CUBEMAP_4X3_URL, EQUIRECT_2X1_URL);
  DALI_TEST_CHECK(PumpUntilIblMatches(application, renderer, 4.0f, 4u, 8u));
  DALI_TEST_EQUALS(sceneView.GetImageBasedLightIntensity(), 0.25f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetRendererIblIntensity(renderer), 0.25f, 0.001f, TEST_LOCATION);

  Texture diffuseTexture  = GetIblDiffuseTexture(renderer);
  Texture specularTexture = GetIblSpecularTexture(renderer);
  sceneView.SetImageBasedLightIntensity(0.6f);
  DALI_TEST_EQUALS(GetRendererIblIntensity(renderer), 0.6f, 0.001f, TEST_LOCATION);
  DALI_TEST_CHECK(GetIblDiffuseTexture(renderer) == diffuseTexture);
  DALI_TEST_CHECK(GetIblSpecularTexture(renderer) == specularTexture);

  Model3D laterModel = Model3D::New(TRIANGLE_GLB_URL);
  sceneView.AddView3D(laterModel);
  DALI_TEST_CHECK(PumpUntilModelReady(application, laterModel));
  Renderer laterRenderer = FindFirstRenderer(laterModel);
  DALI_TEST_CHECK(laterRenderer);
  DALI_TEST_EQUALS(GetRendererIblIntensity(laterRenderer), 0.6f, 0.001f, TEST_LOCATION);

  sceneView.SetImageBasedLightSource("", "");
  DALI_TEST_EQUALS(sceneView.GetImageBasedLightIntensity(), 0.6f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetRendererIblIntensity(renderer), 0.6f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetRendererIblIntensity(laterRenderer), 0.6f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblDiffuseTexture(renderer).GetWidth(), 1u, TEST_LOCATION);

  sceneView.SetImageBasedLightIntensity(0.4f);
  DALI_TEST_EQUALS(sceneView.GetImageBasedLightIntensity(), 0.4f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetRendererIblIntensity(renderer), 0.4f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetRendererIblIntensity(laterRenderer), 0.4f, 0.001f, TEST_LOCATION);

  sceneView.SetImageBasedLightIntensity(0.0f);
  DALI_TEST_EQUALS(sceneView.GetImageBasedLightIntensity(), 0.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetRendererIblIntensity(renderer), 0.0f, 0.001f, TEST_LOCATION);
  sceneView.SetImageBasedLightIntensity(1.0f);
  DALI_TEST_EQUALS(sceneView.GetImageBasedLightIntensity(), 1.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetRendererIblIntensity(renderer), 1.0f, 0.001f, TEST_LOCATION);
  sceneView.SetImageBasedLightIntensity(1.5f);
  DALI_TEST_EQUALS(sceneView.GetImageBasedLightIntensity(), 1.5f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetRendererIblIntensity(renderer), 1.5f, 0.001f, TEST_LOCATION);
  sceneView.SetImageBasedLightIntensity(-0.5f);
  DALI_TEST_EQUALS(sceneView.GetImageBasedLightIntensity(), -0.5f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetRendererIblIntensity(renderer), -0.5f, 0.001f, TEST_LOCATION);
  END_TEST;
}

int UtcDaliSceneViewSetImageBasedLightSourceEmptyResetP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(TRIANGLE_GLB_URL);
  sceneView.AddView3D(model);
  DALI_TEST_CHECK(PumpUntilModelReady(application, model));

  Renderer renderer = FindFirstRenderer(model);
  DALI_TEST_CHECK(renderer);

  // Load valid IBL maps first.
  sceneView.SetImageBasedLightSource(CUBEMAP_4X3_URL, EQUIRECT_2X1_URL);
  DALI_TEST_CHECK(PumpUntilIblMatches(application, renderer, 4.0f, 4u, 8u));

  // Reset with ("", "") -> fallback 1x1x6 dummy cubemap, uMaxLOD == 1.0f.
  sceneView.SetImageBasedLightSource("", "");
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(GetRendererMaxLod(renderer), 1.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblDiffuseTexture(renderer).GetWidth(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblSpecularTexture(renderer).GetWidth(), 1u, TEST_LOCATION);

  // Reload and reset with (diffuseUrl, "").
  sceneView.SetImageBasedLightSource(CUBEMAP_4X3_URL, EQUIRECT_2X1_URL);
  DALI_TEST_CHECK(PumpUntilIblMatches(application, renderer, 4.0f, 4u, 8u));

  sceneView.SetImageBasedLightSource(CUBEMAP_4X3_URL, "");
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(GetRendererMaxLod(renderer), 1.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblDiffuseTexture(renderer).GetWidth(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblSpecularTexture(renderer).GetWidth(), 1u, TEST_LOCATION);

  // Reload and reset with ("", specularUrl).
  sceneView.SetImageBasedLightSource(CUBEMAP_4X3_URL, EQUIRECT_2X1_URL);
  DALI_TEST_CHECK(PumpUntilIblMatches(application, renderer, 4.0f, 4u, 8u));

  sceneView.SetImageBasedLightSource("", EQUIRECT_2X1_URL);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(GetRendererMaxLod(renderer), 1.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblDiffuseTexture(renderer).GetWidth(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblSpecularTexture(renderer).GetWidth(), 1u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliSceneViewSetImageBasedLightSourceOffSceneDeferP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();

  // Set IBL while SceneView is OffScene -> URLs stored, loading deferred until OnSceneConnection().
  sceneView.SetImageBasedLightSource(CUBEMAP_4X3_URL, EQUIRECT_2X1_URL);

  Model3D model = Model3D::New(TRIANGLE_GLB_URL);
  sceneView.AddView3D(model);
  DALI_TEST_CHECK(PumpUntilModelReady(application, model));

  // Connect SceneView to the window -> triggers deferred IBL load and propagation.
  application.GetWindow().Add(sceneView);
  application.SendNotification();
  application.Render();

  Renderer renderer = FindFirstRenderer(model);
  DALI_TEST_CHECK(renderer);
  DALI_TEST_CHECK(PumpUntilIblMatches(application, renderer, 4.0f, 4u, 8u));
  END_TEST;
}

int UtcDaliSceneViewSetImageBasedLightSourcePropagationOrderP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  // 1. AddView3D BEFORE SetImageBasedLightSource.
  Model3D modelBefore = Model3D::New(TRIANGLE_GLB_URL);
  sceneView.AddView3D(modelBefore);
  DALI_TEST_CHECK(PumpUntilModelReady(application, modelBefore));

  Renderer rendererBefore = FindFirstRenderer(modelBefore);
  DALI_TEST_CHECK(rendererBefore);

  sceneView.SetImageBasedLightSource(CUBEMAP_4X3_URL, EQUIRECT_2X1_URL);
  DALI_TEST_CHECK(PumpUntilIblMatches(application, rendererBefore, 4.0f, 4u, 8u));

  // 2. AddView3D AFTER SetImageBasedLightSource has completed.
  Model3D modelAfter = Model3D::New(TRIANGLE_GLB_URL);
  sceneView.AddView3D(modelAfter);
  DALI_TEST_CHECK(PumpUntilModelReady(application, modelAfter));

  Renderer rendererAfter = FindFirstRenderer(modelAfter);
  DALI_TEST_CHECK(rendererAfter);
  DALI_TEST_EQUALS(GetRendererMaxLod(rendererAfter), 4.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblDiffuseTexture(rendererAfter).GetWidth(), 4u, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblSpecularTexture(rendererAfter).GetWidth(), 8u, TEST_LOCATION);

  // 3. Nested View3D subtree containing a Model3D.
  View3D  outerView   = Camera3D::New();
  View3D  innerView   = Camera3D::New();
  Model3D nestedModel = Model3D::New(TRIANGLE_GLB_URL);
  innerView.Add(nestedModel);
  outerView.Add(innerView);
  sceneView.AddView3D(outerView);
  DALI_TEST_CHECK(PumpUntilModelReady(application, nestedModel));

  Renderer rendererNested = FindFirstRenderer(nestedModel);
  DALI_TEST_CHECK(rendererNested);
  DALI_TEST_EQUALS(GetRendererMaxLod(rendererNested), 4.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblDiffuseTexture(rendererNested).GetWidth(), 4u, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblSpecularTexture(rendererNested).GetWidth(), 8u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliSceneViewSetImageBasedLightSourceRapidReinvocationP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(TRIANGLE_GLB_URL);
  sceneView.AddView3D(model);
  DALI_TEST_CHECK(PumpUntilModelReady(application, model));

  Renderer renderer = FindFirstRenderer(model);
  DALI_TEST_CHECK(renderer);

  // Rapidly re-invoke SetImageBasedLightSource back-to-back; final request (4x4 specular -> uMaxLOD 3.0f) must win.
  sceneView.SetImageBasedLightSource(CUBEMAP_4X3_URL, EQUIRECT_2X1_URL);
  sceneView.SetImageBasedLightSource(CUBEMAP_3X4_URL, EQUIRECT_2X1_URL);
  sceneView.SetImageBasedLightSource(CUBEMAP_1X6_URL, CUBEMAP_6X1_URL);

  DALI_TEST_CHECK(PumpUntilIblMatches(application, renderer, 3.0f, 4u, 4u));

  // Rapidly start another async load and immediately reset with empty strings -> must stay reset without stale overwrite.
  sceneView.SetImageBasedLightSource(CUBEMAP_4X3_URL, EQUIRECT_2X1_URL);
  sceneView.SetImageBasedLightSource("", "");

  Dali::Adaptor::Get().ProcessIdle();
  application.SendNotification();
  application.Render();

  DALI_TEST_EQUALS(GetRendererMaxLod(renderer), 1.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblDiffuseTexture(renderer).GetWidth(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(GetIblSpecularTexture(renderer).GetWidth(), 1u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliSceneViewSetImageBasedLightSourceKtxP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);

  Model3D model = Model3D::New(TRIANGLE_GLB_URL);
  sceneView.AddView3D(model);
  DALI_TEST_CHECK(PumpUntilModelReady(application, model));

  Renderer renderer = FindFirstRenderer(model);
  DALI_TEST_CHECK(renderer);

  // Load 4x4 1-mip RGB16F KTX irradiance + 8x8 3-mip RGB16F KTX radiance -> uMaxLOD == 3.0f.
  sceneView.SetImageBasedLightSource(KTX_IRRADIANCE_RGB16F_URL, KTX_RADIANCE_RGB16F_URL);
  DALI_TEST_CHECK(PumpUntilIblMatches(application, renderer, 3.0f, 4u, 8u));
  END_TEST;
}

int UtcDaliSceneViewSetSkyboxCubemapP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(!FindSkyboxActor(sceneView));

  // Load 4x3 cubemap webp (4x4 per face) with default AUTO type.
  sceneView.SetSkybox(CUBEMAP_4X3_URL);
  DALI_TEST_CHECK(PumpUntilSkyboxMatches(application, sceneView, 4u, 4u));

  // Switch to KTX HDR cubemap (8x8 per face).
  sceneView.SetSkybox(KTX_RADIANCE_RGB16F_URL);
  DALI_TEST_CHECK(PumpUntilSkyboxMatches(application, sceneView, 8u, 8u));

  END_TEST;
}

int UtcDaliSceneViewSetSkyboxEquirectangularP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);
  application.SendNotification();
  application.Render();

  DALI_TEST_CHECK(sceneView.GetSkyboxEnvironmentMapType() == EnvironmentMapType::AUTO);

  // AUTO detects 2:1 image as direct 2D equirectangular (32x16).
  sceneView.SetSkybox(EQUIRECT_2X1_URL);
  DALI_TEST_CHECK(PumpUntilSkyboxMatches(application, sceneView, 32u, 16u));

  // Explicit CUBEMAP forces cubemap cropping on 4x3 image (4x4 faces).
  sceneView.SetSkyboxEnvironmentMapType(EnvironmentMapType::CUBEMAP);
  DALI_TEST_CHECK(sceneView.GetSkyboxEnvironmentMapType() == EnvironmentMapType::CUBEMAP);
  sceneView.SetSkybox(CUBEMAP_4X3_URL);
  DALI_TEST_CHECK(PumpUntilSkyboxMatches(application, sceneView, 4u, 4u));

  // Changing type on the already-set 4x3 image to EQUIRECTANGULAR reloads as 2D texture (16x12).
  sceneView.SetSkyboxEnvironmentMapType(EnvironmentMapType::EQUIRECTANGULAR);
  DALI_TEST_CHECK(sceneView.GetSkyboxEnvironmentMapType() == EnvironmentMapType::EQUIRECTANGULAR);
  DALI_TEST_CHECK(PumpUntilSkyboxMatches(application, sceneView, 16u, 12u));

  END_TEST;
}

int UtcDaliSceneViewSetSkyboxEmptyAndClearP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();
  application.GetWindow().Add(sceneView);
  application.SendNotification();
  application.Render();

  // Setting empty skybox when none exists is a safe no-op.
  sceneView.SetSkybox("");
  DALI_TEST_CHECK(!FindSkyboxActor(sceneView));

  // Load a skybox, then clear it with "".
  sceneView.SetSkybox(EQUIRECT_2X1_URL);
  DALI_TEST_CHECK(PumpUntilSkyboxMatches(application, sceneView, 32u, 16u));
  DALI_TEST_CHECK(FindSkyboxActor(sceneView));

  sceneView.SetSkybox("");
  DALI_TEST_CHECK(!FindSkyboxActor(sceneView));

  END_TEST;
}

int UtcDaliSceneViewSetSkyboxIntensityAndOrientationP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();

  // Defaults
  DALI_TEST_EQUALS(sceneView.GetSkyboxIntensity(), 1.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(sceneView.GetSkyboxOrientation(), Quaternion::IDENTITY, TEST_LOCATION);

  // Set intensity and orientation before loading skybox.
  const Quaternion initialOrientation(Radian(0.5f), Vector3::YAXIS);
  sceneView.SetSkyboxIntensity(0.75f);
  sceneView.SetSkyboxOrientation(initialOrientation);
  DALI_TEST_EQUALS(sceneView.GetSkyboxIntensity(), 0.75f, TEST_LOCATION);
  DALI_TEST_EQUALS(sceneView.GetSkyboxOrientation(), initialOrientation, TEST_LOCATION);

  // Negative intensity clamps to 0.0f.
  sceneView.SetSkyboxIntensity(-2.5f);
  DALI_TEST_EQUALS(sceneView.GetSkyboxIntensity(), 0.0f, TEST_LOCATION);

  sceneView.SetSkyboxIntensity(1.5f);
  application.GetWindow().Add(sceneView);
  sceneView.SetSkybox(CUBEMAP_4X3_URL);
  DALI_TEST_CHECK(PumpUntilSkyboxMatches(application, sceneView, 4u, 4u));

  Actor skybox = FindSkyboxActor(sceneView);
  DALI_TEST_CHECK(skybox);
  Property::Index intensityIndex = skybox.GetPropertyIndex("uIntensity");
  DALI_TEST_CHECK(intensityIndex != Property::INVALID_INDEX);
  DALI_TEST_EQUALS(skybox.GetProperty<float>(intensityIndex), 1.5f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(skybox.GetProperty<Quaternion>(Actor::Property::ORIENTATION), initialOrientation, TEST_LOCATION);

  // Update intensity and orientation after skybox actor exists.
  const Quaternion updatedOrientation(Radian(1.25f), Vector3::YAXIS);
  sceneView.SetSkyboxIntensity(0.25f);
  sceneView.SetSkyboxOrientation(updatedOrientation);
  DALI_TEST_EQUALS(skybox.GetProperty<float>(intensityIndex), 0.25f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(skybox.GetProperty<Quaternion>(Actor::Property::ORIENTATION), updatedOrientation, TEST_LOCATION);

  END_TEST;
}

int UtcDaliSceneViewSetSkyboxOffSceneDeferAndErrorP(void)
{
  UiTestApplication application;
  SceneView         sceneView = SceneView::New();

  // Set skybox while off-scene -> deferred until OnSceneConnection().
  sceneView.SetSkybox(CUBEMAP_4X3_URL);
  DALI_TEST_CHECK(!FindSkyboxActor(sceneView));

  application.GetWindow().Add(sceneView);
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(PumpUntilSkyboxMatches(application, sceneView, 4u, 4u));

  // Rapidly switch skybox URLs; final valid URL wins.
  sceneView.SetSkybox(EQUIRECT_2X1_URL);
  sceneView.SetSkybox(KTX_RADIANCE_RGB16F_URL);
  DALI_TEST_CHECK(PumpUntilSkyboxMatches(application, sceneView, 8u, 8u));

  // Loading an invalid URL cleans up the skybox safely.
  sceneView.SetSkybox(NON_EXISTENT_ENV_URL);
  for(int i = 0; i < 6 && FindSkyboxActor(sceneView); ++i)
  {
    Dali::Adaptor::Get().ProcessIdle();
    application.SendNotification();
    application.Render();
    Test::WaitForEventThreadTrigger(1, 5);
    Dali::Adaptor::Get().ProcessIdle();
    application.SendNotification();
    application.Render();
  }
  DALI_TEST_CHECK(!FindSkyboxActor(sceneView));

  END_TEST;
}

int UtcDaliSceneViewUninitializedHandleN(void)
{
  UiTestApplication application;
  SceneView         emptyView;

  try
  {
    emptyView.AddView3D(View3D());
    DALI_TEST_CHECK(false);
  }
  catch(Dali::DaliException&)
  {
    DALI_TEST_CHECK(true);
  }
  END_TEST;
}
