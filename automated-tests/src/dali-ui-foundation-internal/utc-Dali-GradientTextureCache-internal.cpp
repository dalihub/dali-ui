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

// EXTERNAL INCLUDES
#include <dali-ui-foundation/extension-api/view.h>
#include <dali-ui-foundation/internal/visuals/gradient/gradient-texture-cache.h>
#include <dali-ui-test-suite-utils.h>
#include <dali.h>
#include <dali/devel-api/object/base-object-observer.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/pixel-data-integ.h>
#include <ui-adaptor-impl.h>
#include <functional>
#include <limits>
#include <memory>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-foundation/extension-api/layout-scale-manager.h>
#include <dali-ui-foundation/internal/visuals/gradient/gradient-visual.h>
#include <dali-ui-foundation/internal/visuals/gradient/linear-gradient.h>
#include <dali-ui-foundation/internal/visuals/visual-factory-cache.h>
#include <dali-ui-foundation/internal/visuals/visual-factory-impl.h>
#include <dali-ui-foundation/public-api/configuration/ui-color-manager.h>
#include <dali-ui-foundation/public-api/gradient/linear-gradient.h>
#include <dali-ui-foundation/public-api/views/view.h>

using namespace Dali;
namespace
{
namespace Impl = Dali::Ui::Internal;
using Cache    = Impl::GradientTextureCache;

/**
 * @brief Captures lookup pixels in this UTC without changing the shared graphics mock.
 */
class LookupTextureGraphicsController : public TestGraphicsController
{
public:
  struct Upload
  {
    uint32_t                   width;
    uint32_t                   height;
    Pixel::Format              format;
    std::vector<unsigned char> pixels;
  };

  /**
   * @copydoc Dali::Graphics::Controller::UpdateTextures()
   */
  void UpdateTextures(const std::vector<Graphics::TextureUpdateInfo>&       updateInfoList,
                      const std::vector<Graphics::TextureUpdateSourceInfo>& sourceList) override
  {
    for(const auto& source : sourceList)
    {
      if(source.sourceType == Graphics::TextureUpdateSourceInfo::Type::PIXEL_DATA)
      {
        const auto data   = source.pixelDataSource.pixelData;
        const auto buffer = Integration::GetPixelDataBuffer(data);
        DALI_TEST_CHECK(buffer.buffer);
        mUploads.push_back({data.GetWidth(), data.GetHeight(), data.GetPixelFormat(),
                            std::vector<unsigned char>(buffer.buffer, buffer.buffer + buffer.bufferSize)});
      }
    }
    TestGraphicsController::UpdateTextures(updateInfoList, sourceList);
  }

  std::vector<Upload> mUploads;
};

/**
 * @brief Uses the existing Core graphics interface to inject a UTC-local mock.
 */
class LookupTextureApplication : public TestApplication
{
public:
  /**
   * @brief Creates a synchronous Core fixture for lookup texture uploads.
   * @param[in] graphicsController The graphics mock, which must outlive this application
   */
  explicit LookupTextureApplication(LookupTextureGraphicsController& graphicsController)
  : TestApplication(DEFAULT_SURFACE_WIDTH, DEFAULT_SURFACE_HEIGHT, DEFAULT_HORIZONTAL_DPI, DEFAULT_VERTICAL_DPI, false)
  {
    mStatus.keepUpdating = Integration::KeepUpdating::KEEP_RENDERING;
    mCore                = Integration::Core::New(mRenderController, mPlatformAbstraction, graphicsController, Integration::CorePolicyFlags::DEFAULT);
    mCore->ContextCreated();
    CreateScene();
    InitializeCore();
  }
};

/** Restores the mock adaptor flag even when a test assertion returns early. */
struct AdaptorUnavailableScope
{
  AdaptorUnavailableScope()
  {
    Test::UiAdaptor::SetAdaptorAvailableForce(false);
  }
  ~AdaptorUnavailableScope()
  {
    Test::UiAdaptor::SetAdaptorAvailableForce(true);
  }
};

IntrusivePtr<Impl::Gradient> MakeGradient(float first = 0.f, float last = 1.f, Vector4 color = Color::RED)
{
  IntrusivePtr<Impl::Gradient> gradient = Impl::LinearGradient::New(Vector2::ZERO, Vector2::ONE, nullptr);
  Vector<float>                offsets;
  offsets.PushBack(first);
  offsets.PushBack(last);
  Vector<Vector4> colors;
  colors.PushBack(color);
  colors.PushBack(Color::BLUE);
  gradient->ApplyStops(offsets, colors);
  return gradient;
}
Property::Map MakeProperties()
{
  Property::Map map;
  map.Insert(Ui::Integration::GradientVisual::Property::START_POSITION, Vector2::ZERO);
  map.Insert(Ui::Integration::GradientVisual::Property::END_POSITION, Vector2::ONE);
  Property::Array offsets;
  offsets.PushBack(0.f);
  offsets.PushBack(1.f);
  Property::Array colors;
  colors.PushBack(Color::RED);
  colors.PushBack(Color::BLUE);
  map.Insert(Ui::Integration::GradientVisual::Property::STOP_OFFSET, offsets);
  map.Insert(Ui::Integration::GradientVisual::Property::STOP_COLOR, colors);
  return map;
}
} //namespace

int UtcDaliGradientTextureSingleTexelSegments(void)
{
  UiTestApplication application;
  Cache             cache;
  auto&             textureTrace = application.GetGlAbstraction().GetTextureTrace();
  textureTrace.Enable(true);
  for(auto spread : {Ui::Gradient::SpreadMethod::PAD, Ui::Gradient::SpreadMethod::REPEAT, Ui::Gradient::SpreadMethod::REFLECT})
  {
    for(float alpha : {1.0f, 0.5f})
    {
      auto gradient = MakeGradient();
      gradient->ClearStop();
      Vector<float>   offsets;
      Vector<Vector4> colors;
      // First, middle and last one-texel segments, plus a zero-width segment.
      for(float offset : {0.f, 1.f / 512.f, 0.5f, 0.5f, 257.f / 512.f, 511.f / 512.f, 1.f})
      {
        offsets.PushBack(offset);
        colors.PushBack(Vector4(offset, 1.f - offset, 0.25f, alpha));
      }
      gradient->ApplyStops(offsets, colors);
      gradient->SetSpreadMethod(spread);
      textureTrace.Reset();
      Texture uncached = gradient->GenerateLookupTexture();
      DALI_TEST_CHECK(uncached);
      const auto id     = cache.Acquire(*gradient);
      Texture    cached = cache.GetTexture(id);
      DALI_TEST_CHECK(cached);
      DALI_TEST_EQUALS(cached.GetWidth(), 512u, TEST_LOCATION);
      DALI_TEST_EQUALS(cached.GetHeight(), 1u, TEST_LOCATION);
      DALI_TEST_EQUALS(cached.GetPixelFormat(), alpha < 1.0f ? Pixel::RGBA8888 : Pixel::RGB888, TEST_LOCATION);
      DALI_TEST_CHECK(cached.IsAlphaPreMultiplied()); // The lookup colors are pre-multiplied.
      application.SendNotification();
      application.Render();
      // TexImage2D also allocates storage; count generated textures separately.
      DALI_TEST_EQUALS(textureTrace.CountMethod("GenTextures"), 2u, TEST_LOCATION);
      DALI_TEST_CHECK(textureTrace.FindMethod("TexImage2D"));
      textureTrace.Reset();
      DALI_TEST_EQUALS(id, cache.Acquire(*gradient), TEST_LOCATION);
      DALI_TEST_CHECK(cached == cache.GetTexture(id));
      application.SendNotification();
      application.Render();
      DALI_TEST_EQUALS(textureTrace.CountMethod("GenTextures"), 0u, TEST_LOCATION);
      DALI_TEST_EQUALS(textureTrace.CountMethod("TexImage2D"), 0u, TEST_LOCATION);
      DALI_TEST_EQUALS(textureTrace.CountMethod("TexSubImage2D"), 0u, TEST_LOCATION);
      cache.RequestRelease(id);
      cache.RequestRelease(id);
      application.SendNotification();
    }
  }
  END_TEST;
}

int UtcDaliGradientTextureCacheReferences(void)
{
  UiTestApplication application;
  Cache             cache;
  auto              first  = MakeGradient();
  auto              second = MakeGradient();
  const auto        id     = cache.Acquire(*first);
  DALI_TEST_EQUALS(id, cache.Acquire(*second), TEST_LOCATION);
  Texture original = cache.GetTexture(id);
  DALI_TEST_CHECK(original);
  DALI_TEST_EQUALS(original.GetWidth(), 512u, TEST_LOCATION);
  DALI_TEST_EQUALS(original.GetHeight(), 1u, TEST_LOCATION);
  cache.RequestRelease(id);
  DALI_TEST_CHECK(cache.GetTexture(id) == original);
  cache.RequestRelease(id);
  DALI_TEST_CHECK(cache.GetTexture(id));
  application.SendNotification();
  DALI_TEST_CHECK(!cache.GetTexture(id));
  cache.RequestRelease(id);
  cache.RequestRelease(Cache::INVALID_ID);
  const auto newId = cache.Acquire(*first);
  DALI_TEST_EQUALS(newId, id, TEST_LOCATION);
  DALI_TEST_CHECK(cache.GetTexture(newId) != original);
  cache.RequestRelease(newId);
  IntrusivePtr<Impl::Gradient> empty = Impl::LinearGradient::New(Vector2::ZERO, Vector2::ONE, nullptr);
  DALI_TEST_EQUALS(cache.Acquire(*empty), Cache::INVALID_ID, TEST_LOCATION);
  DALI_TEST_CHECK(!empty->GenerateLookupTexture());
  END_TEST;
}

int UtcDaliGradientTextureCacheCollisions(void)
{
  UiTestApplication application;
  Cache             cache;
  auto              first           = MakeGradient(0.25f, 0.75f, Vector4(0.5f, 0.f, 0.f, 1.f));
  auto              offsetCollision = MakeGradient(0.250001f, 0.75f, Vector4(0.5f, 0.f, 0.f, 1.f));
  auto              colorCollision  = MakeGradient(0.25f, 0.75f, Vector4(0.50001f, 0.f, 0.f, 1.f));
  const auto        a               = cache.Acquire(*first);
  const auto        b               = cache.Acquire(*offsetCollision);
  const auto        c               = cache.Acquire(*colorCollision);
  DALI_TEST_CHECK(a != b && a != c && b != c);
  DALI_TEST_EQUALS(cache.Acquire(*first), a, TEST_LOCATION);
  DALI_TEST_EQUALS(cache.Acquire(*offsetCollision), b, TEST_LOCATION);
  DALI_TEST_EQUALS(cache.Acquire(*colorCollision), c, TEST_LOCATION);
  DALI_TEST_CHECK(cache.GetTexture(a) != cache.GetTexture(b));
  cache.RequestRelease(a);
  cache.RequestRelease(b);
  cache.RequestRelease(c);
  cache.RequestRelease(b);
  application.SendNotification();
  DALI_TEST_CHECK(!cache.GetTexture(b));
  DALI_TEST_CHECK(cache.GetTexture(a));
  DALI_TEST_CHECK(cache.GetTexture(c));
  cache.RequestRelease(a);
  cache.RequestRelease(c);
  END_TEST;
}

int UtcDaliGradientTextureCacheSpread(void)
{
  UiTestApplication application;
  Cache             cache;
  auto              gradient = MakeGradient(0.2f, 0.8f, Vector4(1.f, 0.f, 0.f, 0.5f));
  const auto        pad      = cache.Acquire(*gradient);
  gradient->SetSpreadMethod(Ui::Gradient::SpreadMethod::REFLECT);
  DALI_TEST_EQUALS(cache.Acquire(*gradient), pad, TEST_LOCATION);
  gradient->SetSpreadMethod(Ui::Gradient::SpreadMethod::REPEAT);
  const auto repeat = cache.Acquire(*gradient);
  DALI_TEST_CHECK(repeat != pad);
  DALI_TEST_EQUALS(cache.GetTexture(repeat).GetPixelFormat(), Pixel::RGBA8888, TEST_LOCATION);
  cache.RequestRelease(pad);
  cache.RequestRelease(pad);
  cache.RequestRelease(repeat);
  gradient            = MakeGradient();
  const auto complete = cache.Acquire(*gradient);
  gradient->SetSpreadMethod(Ui::Gradient::SpreadMethod::REPEAT);
  DALI_TEST_EQUALS(cache.Acquire(*gradient), complete, TEST_LOCATION);
  cache.RequestRelease(complete);
  cache.RequestRelease(complete);
  END_TEST;
}

int UtcDaliGradientTextureCacheVisualUpdates(void)
{
  UiTestApplication        application;
  Impl::VisualFactoryCache factory(false);
  auto                     properties = MakeProperties();
  auto                     first      = Impl::GradientVisual::New(factory, properties);
  auto                     second     = Impl::GradientVisual::New(factory, properties);
  Texture                  original   = first->GetRenderer().GetTextures().GetTexture(0u);
  DALI_TEST_CHECK(original == second->GetRenderer().GetTextures().GetTexture(0u));
  Property::Array colors;
  colors.PushBack(Color::GREEN);
  colors.PushBack(Color::BLUE);
  Property::Map update;
  update.Insert(Ui::Integration::GradientVisual::Property::STOP_COLOR, colors);
  first->SetProperties(update);
  DALI_TEST_CHECK(first->GetRenderer().GetTextures().GetTexture(0u) != original);
  DALI_TEST_CHECK(second->GetRenderer().GetTextures().GetTexture(0u) == original);
  first->SetProperties(properties);
  DALI_TEST_CHECK(first->GetRenderer().GetTextures().GetTexture(0u) == original);
  second.Reset();
  DALI_TEST_CHECK(first->GetRenderer().GetTextures().GetTexture(0u) == original);
  first.Reset();
  auto third = Impl::GradientVisual::New(factory, properties);
  DALI_TEST_CHECK(third->GetRenderer().GetTextures().GetTexture(0u) == original);
  application.SendNotification();
  third.Reset();
  application.SendNotification();
  third = Impl::GradientVisual::New(factory, properties);
  DALI_TEST_CHECK(third->GetRenderer().GetTextures().GetTexture(0u) != original);
  END_TEST;
}

int UtcDaliGradientTextureCacheAutomaticAndPartialStops(void)
{
  UiTestApplication            application;
  Cache                        cache;
  IntrusivePtr<Impl::Gradient> gradient = Impl::LinearGradient::New(Vector2::ZERO, Vector2::ONE, nullptr);
  Vector<float>                offsets;
  Vector<Vector4>              colors;
  colors.PushBack(Color::RED);
  colors.PushBack(Color::GREEN);
  colors.PushBack(Color::YELLOW);
  colors.PushBack(Color::BLUE);
  gradient->ApplyStops(offsets, colors);
  auto id = cache.Acquire(*gradient);
  DALI_TEST_CHECK(cache.GetTexture(id));
  DALI_TEST_EQUALS(gradient->GetStops()[1].mOffset, 1.f / 3.f, 0.00001f, TEST_LOCATION);
  DALI_TEST_EQUALS(gradient->GetStops()[2].mOffset, 2.f / 3.f, 0.00001f, TEST_LOCATION);
  cache.RequestRelease(id);
  offsets.PushBack(0.f);
  offsets.PushBack(2.f / 512.f);
  offsets.PushBack(2.f / 512.f);
  offsets.PushBack(1.f);
  gradient->ApplyStops(offsets, colors);
  id = cache.Acquire(*gradient);
  DALI_TEST_EQUALS(cache.GetTexture(id).GetPixelFormat(), Pixel::RGB888, TEST_LOCATION);
  cache.RequestRelease(id);
  for(auto pair : {Vector2(0.f, 0.8f), Vector2(0.2f, 1.f), Vector2(0.5f, 0.5f)})
  {
    gradient = MakeGradient(pair.x, pair.y);
    gradient->SetSpreadMethod(Ui::Gradient::SpreadMethod::REPEAT);
    id = cache.Acquire(*gradient);
    DALI_TEST_CHECK(cache.GetTexture(id));
    cache.RequestRelease(id);
  }
  END_TEST;
}

int UtcDaliGradientTextureCacheDestruction(void)
{
  UiTestApplication application;
  Texture           texture;
  {
    Cache      cache;
    auto       gradient = MakeGradient();
    const auto id       = cache.Acquire(*gradient);
    texture             = cache.GetTexture(id);
    cache.RequestRelease(id);
  }
  // Destroying the cache cancels its pending post-processor. A Texture handle
  // independently retains its GPU resource; the cache itself is not retained.
  application.SendNotification();
  DALI_TEST_EQUALS(texture.GetWidth(), 512u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliGradientTextureCacheDeferredRelease(void)
{
  UiTestApplication application;
  Cache             cache;
  auto              gradient = MakeGradient();
  const auto        id       = cache.Acquire(*gradient);
  const Texture     original = cache.GetTexture(id);
  cache.RequestRelease(id);
  DALI_TEST_CHECK(cache.GetTexture(id) == original);
  DALI_TEST_EQUALS(cache.Acquire(*gradient), id, TEST_LOCATION);
  application.SendNotification();
  DALI_TEST_CHECK(cache.GetTexture(id) == original);
  cache.RequestRelease(id);
  application.SendNotification();
  DALI_TEST_CHECK(!cache.GetTexture(id));
  // Stale and invalid IDs must not register another removal processor.
  cache.RequestRelease(id);
  cache.RequestRelease(Cache::INVALID_ID);
  application.SendNotification();
  END_TEST;
}

int UtcDaliGradientTextureCacheViewBackground(void)
{
  UiTestApplication              application;
  auto                           view = Ui::View::New();
  Ui::Gradient::Linear           gradient(Vector2::ZERO, Vector2::ONE);
  Vector<Ui::Gradient::StopNode> stops;
  stops.PushBack(Ui::Gradient::StopNode(0.f, Ui::UiColor(Color::RED)));
  stops.PushBack(Ui::Gradient::StopNode(1.f, Ui::UiColor(Color::BLUE)));
  gradient.SetStopNodes(stops);
  view.SetProperty(Actor::Property::SIZE, Vector2(100.f, 100.f));
  application.GetScene().Add(view);
  view.SetBackgroundGradient(gradient);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(view.GetRendererCount(), 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetRendererAt(0u).GetTextures().GetTexture(0u).GetWidth(), 512u, TEST_LOCATION);
  view.SetBackgroundGradient(Ui::Gradient::Base::None());
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(view.GetRendererCount(), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliGradientNormalizeStopsInvalidation(void)
{
  UiTestApplication application;
  auto              gradient = MakeGradient(0.8f, 0.2f);
  gradient->NormalizeStops();
  DALI_TEST_EQUALS(gradient->GetStops()[0].mOffset, 0.2f, TEST_LOCATION);
  gradient->NormalizeStops();
  DALI_TEST_EQUALS(gradient->GetStops()[0].mStopColor, Color::BLUE, TEST_LOCATION);

  Vector<float> offsets;
  offsets.PushBack(1.f);
  offsets.PushBack(0.f);
  Vector<Vector4> colors;
  gradient->ApplyStops(offsets, colors);
  gradient->NormalizeStops();
  DALI_TEST_EQUALS(gradient->GetStops()[0].mOffset, 0.f, TEST_LOCATION);
  DALI_TEST_EQUALS(gradient->GetStops()[0].mStopColor, Color::RED, TEST_LOCATION);

  IntrusivePtr<Impl::Gradient> copy = Impl::LinearGradient::New(Vector2::ZERO, Vector2::ONE, gradient);
  copy->NormalizeStops();
  DALI_TEST_EQUALS(copy->GetStops()[0].mStopColor, Color::RED, TEST_LOCATION);
  copy->ClearStop();
  copy->NormalizeStops();
  copy->NormalizeStops();
  DALI_TEST_EQUALS(copy->GetStops().Count(), 0u, TEST_LOCATION);
  colors.PushBack(Color::GREEN);
  colors.PushBack(Color::BLUE);
  colors.PushBack(Color::WHITE);
  copy->ApplyStops(Vector<float>(), colors);
  copy->NormalizeStops();
  DALI_TEST_EQUALS(copy->GetStops()[1].mOffset, 0.5f, TEST_LOCATION);
  DALI_TEST_EQUALS(copy->GetStops()[1].mStopColor, Color::BLUE, TEST_LOCATION);
  END_TEST;
}

int UtcDaliGradientTextureCacheDenseRemoval(void)
{
  UiTestApplication application;
  Cache             cache;
  auto              first         = MakeGradient(0.f, 1.f, Color::RED);
  auto              middle        = MakeGradient(0.f, 1.f, Color::GREEN);
  auto              last          = MakeGradient(0.f, 1.f, Color::WHITE);
  auto              replacement   = MakeGradient(0.f, 1.f, Color::YELLOW);
  const auto        firstId       = cache.Acquire(*first);
  const auto        middleId      = cache.Acquire(*middle);
  const auto        lastId        = cache.Acquire(*last);
  Texture           middleTexture = cache.GetTexture(middleId);
  Texture           lastTexture   = cache.GetTexture(lastId);
  DALI_TEST_EQUALS(cache.Acquire(*middle), middleId, TEST_LOCATION);

  cache.RequestRelease(firstId);
  application.SendNotification();
  DALI_TEST_CHECK(!cache.GetTexture(firstId));
  DALI_TEST_CHECK(cache.GetTexture(lastId) == lastTexture);
  DALI_TEST_CHECK(cache.GetTexture(middleId) == middleTexture);
  DALI_TEST_EQUALS(cache.Acquire(*last), lastId, TEST_LOCATION);
  DALI_TEST_EQUALS(cache.Acquire(*last), lastId, TEST_LOCATION);

  cache.RequestRelease(middleId);
  cache.RequestRelease(middleId);
  application.SendNotification();
  DALI_TEST_CHECK(!cache.GetTexture(middleId));
  DALI_TEST_CHECK(cache.GetTexture(lastId) == lastTexture);
  cache.RequestRelease(middleId);
  DALI_TEST_CHECK(!cache.GetTexture(123456));
  cache.RequestRelease(123456);

  const auto replacementId = cache.Acquire(*replacement);
  DALI_TEST_EQUALS(replacementId, middleId, TEST_LOCATION);
  Texture replacementTexture = cache.GetTexture(replacementId);
  DALI_TEST_CHECK(replacementTexture != middleTexture);
  // Removing the moved entry moves the replacement again, during one queue drain.
  cache.RequestRelease(lastId);
  cache.RequestRelease(lastId);
  cache.RequestRelease(lastId);
  cache.RequestRelease(replacementId);
  application.SendNotification();
  DALI_TEST_CHECK(!cache.GetTexture(lastId));
  DALI_TEST_CHECK(!cache.GetTexture(replacementId));
  const auto reusedId = cache.Acquire(*first);
  DALI_TEST_CHECK(cache.GetTexture(reusedId));
  DALI_TEST_EQUALS(cache.Acquire(*first), reusedId, TEST_LOCATION);
  cache.RequestRelease(reusedId);
  cache.RequestRelease(reusedId);
  application.SendNotification();
  DALI_TEST_CHECK(!cache.GetTexture(reusedId));
  END_TEST;
}

int UtcDaliGradientTextureCacheAdaptorUnavailable(void)
{
  UiTestApplication application;
  Cache             cache;
  auto              first        = MakeGradient();
  auto              second       = MakeGradient(0.f, 1.f, Color::GREEN);
  const auto        firstId      = cache.Acquire(*first);
  const auto        secondId     = cache.Acquire(*second);
  Texture           firstTexture = cache.GetTexture(firstId);
  {
    AdaptorUnavailableScope unavailable;
    DALI_TEST_CHECK(DALI_UNLIKELY(!Dali::Adaptor::IsAvailable()));
    DALI_TEST_EQUALS(cache.Acquire(*first), Cache::INVALID_ID, TEST_LOCATION);
    DALI_TEST_CHECK(!cache.GetTexture(firstId));
    cache.RequestRelease(secondId);
  }
  application.SendNotification();
  DALI_TEST_CHECK(cache.GetTexture(firstId) == firstTexture);
  DALI_TEST_CHECK(cache.GetTexture(secondId));
  cache.RequestRelease(firstId);
  cache.RequestRelease(secondId);
  application.SendNotification();
  DALI_TEST_CHECK(!cache.GetTexture(firstId));
  DALI_TEST_CHECK(!cache.GetTexture(secondId));
  cache.RequestRelease(secondId);
  application.SendNotification();
  DALI_TEST_CHECK(!cache.GetTexture(secondId));
  END_TEST;
}

int UtcDaliGradientVisualAdaptorUnavailable(void)
{
  UiTestApplication application;
  auto              factory    = std::make_unique<Impl::VisualFactoryCache>(false);
  auto              properties = MakeProperties();
  auto              visual     = Impl::GradientVisual::New(*factory, properties);
  {
    AdaptorUnavailableScope unavailable;
    // A cached reference must not be dereferenced after its factory is destroyed.
    factory.reset();
    visual.Reset();
    DALI_TEST_CHECK(!visual);
  }
  END_TEST;
}

namespace
{
class TextureDestructionObserver : public BaseObjectObserver
{
public:
  TextureDestructionObserver(Texture texture, std::function<void()> callback)
  : BaseObjectObserver(texture),
    mCallback(std::move(callback))
  {
    StartObservingDestruction();
  }
  void ObjectDestroyed() override
  {
    mCallback();
  }

private:
  std::function<void()> mCallback;
};
} //namespace

int UtcDaliGradientTextureCacheReleaseReentry(void)
{
  UiTestApplication          application;
  Cache                      cache;
  auto                       first       = MakeGradient();
  auto                       second      = MakeGradient(0.f, 1.f, Color::GREEN);
  const auto                 firstId     = cache.Acquire(*first);
  const auto                 secondId    = cache.Acquire(*second);
  Cache::Id                  replacement = Cache::INVALID_ID;
  bool                       called      = false;
  TextureDestructionObserver observer(cache.GetTexture(firstId), [&]()
  {
    called = true;
    // The retired ID is reusable before this callback; no old queued release
    // may remove this replacement. Appending also exercises queue reallocation.
    replacement = cache.Acquire(*first);
    cache.RequestRelease(secondId);
    for(unsigned int i = 0; i < 100; ++i)
    {
      cache.RequestRelease(cache.Acquire(*second));
    }
  });
  cache.RequestRelease(firstId);
  application.SendNotification();
  DALI_TEST_CHECK(called);
  DALI_TEST_EQUALS(replacement, firstId, TEST_LOCATION);
  DALI_TEST_CHECK(cache.GetTexture(replacement));
  DALI_TEST_CHECK(!cache.GetTexture(secondId));
  cache.RequestRelease(replacement);
  application.SendNotification();
  DALI_TEST_CHECK(!cache.GetTexture(replacement));
  END_TEST;
}

int UtcDaliGradientTextureCacheDestroyDuringRelease(void)
{
  UiTestApplication          application;
  auto                       cache    = std::make_unique<Cache>();
  auto                       gradient = MakeGradient();
  const auto                 id       = cache->Acquire(*gradient);
  bool                       called   = false;
  TextureDestructionObserver observer(cache->GetTexture(id), [&]()
  {
    called = true;
    cache.reset();
  });
  cache->RequestRelease(id);
  application.SendNotification();
  DALI_TEST_CHECK(called);
  DALI_TEST_CHECK(!cache);
  application.SendNotification();
  END_TEST;
}

int UtcDaliGradientTextureCacheShutdownRelease(void)
{
  UiTestApplication          application;
  auto                       cache     = std::make_unique<Cache>();
  auto                       gradient  = MakeGradient();
  const auto                 id        = cache->Acquire(*gradient);
  bool                       destroyed = false;
  TextureDestructionObserver observer(cache->GetTexture(id), [&]()
  { destroyed = true; });
  {
    AdaptorUnavailableScope unavailable;
    cache->RequestRelease(id);
    DALI_TEST_CHECK(!destroyed);
    cache.reset();
    DALI_TEST_CHECK(destroyed);
  }
  application.SendNotification();
  END_TEST;
}

int UtcDaliGradientVisualFactoryBeforeVisual(void)
{
  UiTestApplication application;
  auto              factory   = std::make_unique<Impl::VisualFactoryCache>(false);
  auto              visual    = Impl::GradientVisual::New(*factory, MakeProperties());
  const auto        weakCache = factory->GetGradientTextureCache();
  Texture           texture   = visual->GetRenderer().GetTextures().GetTexture(0u);
  auto              gradient  = MakeGradient(0.f, 1.f, Color::GREEN);
  // Ensure destruction unregisters a pending processor too.
  {
    auto cache = weakCache.lock();
    cache->RequestRelease(cache->Acquire(*gradient));
  }
  factory.reset();
  DALI_TEST_CHECK(Dali::Adaptor::IsAvailable());
  DALI_TEST_CHECK(weakCache.expired());
  DALI_TEST_EQUALS(texture.GetWidth(), 512u, TEST_LOCATION);
  visual.Reset();
  application.SendNotification();
  END_TEST;
}

int UtcDaliGradientTextureCacheNonFiniteStops(void)
{
  UiTestApplication application;
  Cache             cache;
  const auto        nan = std::numeric_limits<float>::quiet_NaN();
  const auto        inf = std::numeric_limits<float>::infinity();
  for(float value : {nan, inf, -inf})
  {
    for(unsigned int component = 0; component < 4; ++component)
    {
      Vector4 color       = Color::RED;
      color[component]    = value;
      auto       gradient = MakeGradient(0.f, 1.f, color);
      const auto id       = cache.Acquire(*gradient);
      DALI_TEST_CHECK(cache.GetTexture(id));
      cache.RequestRelease(id);
    }
  }
  // ApplyStops already clamps a NaN offset to one; preserve that input policy.
  auto gradient = MakeGradient(nan);
  DALI_TEST_EQUALS(gradient->GetStops()[0].mOffset, 1.f, TEST_LOCATION);
  cache.RequestRelease(cache.Acquire(*gradient));
  // Infinite authored offsets are already clamped by the existing ApplyStops.
  gradient      = MakeGradient(-inf, inf);
  const auto id = cache.Acquire(*gradient);
  DALI_TEST_CHECK(cache.GetTexture(id));
  cache.RequestRelease(id);
  END_TEST;
}

int UtcDaliGradientVisualFactoryDestroyDuringRelease(void)
{
  UiTestApplication          application;
  auto                       factory   = std::make_unique<Impl::VisualFactoryCache>(false);
  auto                       visual    = Impl::GradientVisual::New(*factory, MakeProperties());
  auto                       weakCache = factory->GetGradientTextureCache();
  auto                       cache     = weakCache.lock();
  auto                       gradient  = MakeGradient(0.f, 1.f, Color::GREEN);
  const auto                 id        = cache->Acquire(*gradient);
  bool                       expired   = false;
  TextureDestructionObserver observer(cache->GetTexture(id), [&]()
  {
    factory.reset();
    expired = weakCache.expired();
    visual.Reset();
  });
  cache->RequestRelease(id);
  cache.reset();
  application.SendNotification();
  DALI_TEST_CHECK(expired);
  DALI_TEST_CHECK(!visual);
  application.SendNotification();
  END_TEST;
}

int UtcDaliGradientTextureCacheNonKeyProperties(void)
{
  UiTestApplication        application;
  Impl::VisualFactoryCache factory(false);
  const auto               properties = MakeProperties();
  auto                     first      = Impl::GradientVisual::New(factory, properties);
  Texture                  original   = first->GetRenderer().GetTextures().GetTexture(0u);
  for(int type = 0; type < 3; ++type)
  {
    for(int units = 0; units < 2; ++units)
    {
      auto map = MakeProperties();
      if(type != 0)
      {
        map.Remove(Ui::Integration::GradientVisual::Property::START_POSITION);
        map.Remove(Ui::Integration::GradientVisual::Property::END_POSITION);
        map.Insert(Ui::Integration::GradientVisual::Property::CENTER, Vector2(0.25f, 0.75f));
        if(type == 1)
          map.Insert(Ui::Integration::GradientVisual::Property::RADIUS, 80.f);
        else
          map.Insert(Ui::Integration::GradientVisual::Property::START_ANGLE, 40.f);
      }
      map.Insert(Ui::Integration::GradientVisual::Property::UNITS, units);
      for(unsigned int i = 0; i < 100; ++i)
      {
        auto visual = Impl::GradientVisual::New(factory, map);
        visual->UpdateUiScale(i % 2 ? 2.f : 0.5f);
        DALI_TEST_CHECK(visual->GetRenderer().GetTextures().GetTexture(0u) == original);
      }
    }
  }
  application.SendNotification();
  DALI_TEST_CHECK(first->GetRenderer().GetTextures().GetTexture(0u) == original);
  END_TEST;
}

int UtcDaliGradientTextureCacheViewScaleLifecycle(void)
{
  UiTestApplication application;
  auto              scale = Ui::Extension::LayoutScaleManager::Get();
  scale.SetScalable(true);
  scale.SetUiScale(1.f);
  auto enabled  = Ui::View::New();
  auto disabled = Ui::View::New();
  Ui::Extension::View::SetUiScalePolicy(enabled, Ui::Extension::UiScalePolicy::ENABLED);
  Ui::Extension::View::SetUiScalePolicy(disabled, Ui::Extension::UiScalePolicy::DISABLED);
  application.GetScene().Add(enabled);
  application.GetScene().Add(disabled);
  auto                 view = Ui::View::New();
  Ui::Gradient::Linear gradient(Vector2::ZERO, Vector2(100.f, 0.f));
  gradient.SetUnits(Ui::Gradient::Units::USER_SPACE);
  gradient.SetStopNodes({{0.f, Ui::UiColor(Color::RED)}, {1.f, Ui::UiColor(Color::BLUE)}});
  view.SetRequestedWidth(100.f);
  view.SetRequestedHeight(50.f);
  view.SetBackgroundGradient(gradient);
  enabled.Add(view);
  auto frame = [&]()
  { application.SendNotification(); application.Render(); };
  frame();
  Texture original = view.GetRendererAt(0).GetTextures().GetTexture(0);
  for(float value : {0.5f, 1.f, 1.25f, 2.f})
  {
    scale.SetUiScale(value);
    view.SetRequestedWidth(100.f / value);
    view.SetRequestedHeight(50.f / value);
    frame();
    DALI_TEST_CHECK(view.GetRendererAt(0).GetTextures().GetTexture(0) == original);
    view.Unparent();
    disabled.Add(view);
    frame();
    DALI_TEST_CHECK(view.GetRendererAt(0).GetTextures().GetTexture(0) == original);
    Ui::Extension::View::SetUiScalePolicy(view, Ui::Extension::UiScalePolicy::ENABLED);
    frame();
    Ui::Extension::View::SetUiScalePolicy(view, Ui::Extension::UiScalePolicy::DISABLED);
    frame();
    Ui::Extension::View::SetUiScalePolicy(view, Ui::Extension::UiScalePolicy::INHERIT);
    view.Unparent();
    frame();
    enabled.Add(view);
    frame();
    DALI_TEST_CHECK(view.GetRendererAt(0).GetTextures().GetTexture(0) == original);
  }
  scale.SetUiScale(1.f);
  END_TEST;
}

int UtcDaliGradientTextureCacheThemeColor(void)
{
  UiTestApplication application;
  auto              manager = Ui::UiColorManager::Get();
  manager.SetColorOverride([](StringView, Vector4& color)
  { color = Color::RED; return true; });
  Ui::Gradient::Linear gradient(Vector2::ZERO, Vector2::ONE);
  gradient.SetStopNodes({{0.f, Ui::UiColor("cache-test-color")}, {1.f, Ui::UiColor(Color::BLUE)}});
  auto first  = Ui::View::New();
  auto second = Ui::View::New();
  for(auto view : {first, second})
  {
    view.SetRequestedWidth(100.f);
    view.SetRequestedHeight(50.f);
    view.SetBackgroundGradient(gradient);
    application.GetScene().Add(view);
  }
  application.SendNotification();
  application.Render();
  Texture original = first.GetRendererAt(0).GetTextures().GetTexture(0);
  DALI_TEST_CHECK(second.GetRendererAt(0).GetTextures().GetTexture(0) == original);
  manager.SetColorOverride([](StringView, Vector4& color)
  { color = Color::GREEN; return true; });
  application.SendNotification();
  application.Render();
  Texture changed = first.GetRendererAt(0).GetTextures().GetTexture(0);
  DALI_TEST_CHECK(changed != original);
  DALI_TEST_CHECK(second.GetRendererAt(0).GetTextures().GetTexture(0) == changed);
  manager.ClearColorOverride();
  END_TEST;
}

int UtcDaliGradientTextureCachePendingShutdown(void)
{
  UiTestApplication application;
  auto              factory   = std::make_unique<Impl::VisualFactoryCache>(false);
  auto              visual    = Impl::GradientVisual::New(*factory, MakeProperties());
  auto              weakCache = factory->GetGradientTextureCache();
  auto              gradient  = MakeGradient(0.f, 1.f, Color::GREEN);
  {
    auto cache = weakCache.lock();
    cache->RequestRelease(cache->Acquire(*gradient));
  }
  // The real Adaptor::Stop clears Core processors before IsAvailable becomes false.
  application.GetCore().SceneDestroyed();
  {
    AdaptorUnavailableScope unavailable;
    factory.reset();
    visual.Reset();
  }
  DALI_TEST_CHECK(weakCache.expired());
  application.SendNotification();
  END_TEST;
}

int UtcDaliGradientTextureSingleTexelEndpoints(void)
{
  // The controller outlives Core, including queued texture cleanup on failure.
  LookupTextureGraphicsController graphicsController;
  LookupTextureApplication        application(graphicsController);
  for(auto spread : {Ui::Gradient::SpreadMethod::PAD, Ui::Gradient::SpreadMethod::REPEAT, Ui::Gradient::SpreadMethod::REFLECT})
  {
    for(float alpha : {0.0f, 0.5f, 1.0f})
    {
      for(float segmentWidth : {1.0f, 2.0f})
      {
        auto gradient = MakeGradient();
        gradient->ClearStop();
        Vector<float> offsets;
        for(float offset : {0.0f, segmentWidth / 512.0f, 0.5f, 0.5f,
                            (256.0f + segmentWidth) / 512.0f, (512.0f - segmentWidth) / 512.0f, 1.0f})
        {
          offsets.PushBack(offset);
        }
        Vector<Vector4> colors;
        for(const auto& color : {Color::RED, Color::GREEN, Color::GREEN, Color::GREEN, Color::BLUE, Color::BLUE, Color::RED})
        {
          colors.PushBack(Vector4(color.r, color.g, color.b, alpha));
        }
        gradient->ApplyStops(offsets, colors);
        gradient->SetSpreadMethod(spread);
        graphicsController.mUploads.clear();
        auto texture = gradient->GenerateLookupTexture();
        DALI_TEST_CHECK(texture);
        application.SendNotification();
        application.Render();
        DALI_TEST_EQUALS(graphicsController.mUploads.size(), 1u, TEST_LOCATION);
        const auto& upload = graphicsController.mUploads.at(0u);
        const auto  format = alpha < 1.0f ? Pixel::RGBA8888 : Pixel::RGB888;
        const auto  bpp    = alpha < 1.0f ? 4u : 3u;
        DALI_TEST_EQUALS(upload.width, 512u, TEST_LOCATION);
        DALI_TEST_EQUALS(upload.height, 1u, TEST_LOCATION);
        DALI_TEST_EQUALS(upload.format, format, TEST_LOCATION);
        DALI_TEST_EQUALS(upload.pixels.size(), 512u * bpp, TEST_LOCATION);

        // Independent golden bands: first/final red, green through texel 256,
        // then blue. One- and two-texel transitions have the same endpoints.
        // Equal-color duplicate stops avoid unspecified equal-key sort order.
        const unsigned char value = alpha == 1.0f ? 255u : (alpha == 0.5f ? 127u : 0u);
        for(unsigned int texel = 0u; texel < 512u; ++texel)
        {
          const bool red   = texel == 0u || texel == 511u;
          const bool green = !red && texel <= 256u;
          const bool blue  = !red && !green;
          DALI_TEST_EQUALS(upload.pixels.at(texel * bpp), red ? value : 0u, TEST_LOCATION);
          DALI_TEST_EQUALS(upload.pixels.at(texel * bpp + 1u), green ? value : 0u, TEST_LOCATION);
          DALI_TEST_EQUALS(upload.pixels.at(texel * bpp + 2u), blue ? value : 0u, TEST_LOCATION);
          if(bpp == 4u)
          {
            DALI_TEST_EQUALS(upload.pixels.at(texel * bpp + 3u), value, TEST_LOCATION);
          }
        }
      }
    }
  }
  END_TEST;
}
