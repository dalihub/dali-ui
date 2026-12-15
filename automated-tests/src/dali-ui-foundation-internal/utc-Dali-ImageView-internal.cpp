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

#include <dali-ui-foundation/extension-api/layout-scale-manager.h>
#include <dali-ui-foundation/integration-api/view-depth-index-ranges.h>
#include <dali-ui-foundation/integration-api/view-integ.h>
#include <dali-ui-foundation/integration-api/visual-factory/visual-factory.h>
#include <dali-ui-foundation/integration-api/visuals/image-visual-actions-integ.h>
#include <dali-ui-foundation/integration-api/visuals/image-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-transform.h>
#include <dali-ui-foundation/internal/views/view/view-data-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-base-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-factory-cache.h>
#include <dali-ui-foundation/internal/visuals/visual-factory-impl.h>
#include <dali-ui-foundation/public-api/configuration/ui-config.h>
#include <dali-ui-foundation/public-api/image-loader/image-url.h>
#include <dali-ui-foundation/public-api/layouts/layout-controller.h>
#include <dali-ui-foundation/public-api/views/image/image-view.h>
#include <dali-ui-foundation/public-api/views/image/animated-image-view.h>
#include <dali-ui-foundation/public-api/views/image/lottie-animation-view.h>
#include <dali-ui-foundation/public-api/views/view-impl.h>
#include <dali-ui-foundation/public-api/visuals/visual-types.h>
#include <dali-ui-test-suite-utils.h>
#include <dali.h>
#include <dali/integration-api/string-utils.h>
#include <ui-event-thread-callback.h>
#include <string>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>

#include "resources/image-span-resolution-png.h"

using namespace Dali;
using namespace Dali::Ui;
using Dali::Ui::Extension::LayoutScaleManager;

namespace
{
Dali::Ui::Internal::ViewDataImpl& DataOf(ImageView view)
{
  return Dali::Ui::Internal::ViewDataImpl::Get(GetImpl(view));
}

// Distinct cache keys for the same fixture without growing paths linearly.
// Keep paths short enough for the Windows file loader as the matrix grows.
Dali::String MakeImageViewTestUrl(int id)
{
  std::string path(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/");
  while(id > 0)
  {
    path += (id & 1) ? "./" : "../resources/";
    id >>= 1;
  }
  path += "view-size.png";
  return Dali::String(path.c_str());
}

UiConfig CreatePlaceholderFailureConfig()
{
  UiConfig config = UiConfig::New();
  // Failure tests must not depend on installed theme images in DALI_IMAGE_DIR.
  for(auto type : {UiConfig::BrokenImageType::SMALL, UiConfig::BrokenImageType::NORMAL, UiConfig::BrokenImageType::LARGE})
  {
    config.SetBrokenImageUrl(type, DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  }
  return config;
}

// Keeps an unrelated visual pending until the test explicitly completes it.
class PendingImageViewTestVisual : public Ui::Internal::Visual::Base
{
public:
  static IntrusivePtr<PendingImageViewTestVisual> New(Ui::Internal::VisualFactoryCache& cache)
  {
    IntrusivePtr<PendingImageViewTestVisual> visual(new PendingImageViewTestVisual(cache));
    visual->Initialize();
    return visual;
  }

private:
  explicit PendingImageViewTestVisual(Ui::Internal::VisualFactoryCache& cache)
  : Ui::Internal::Visual::Base(cache, Ui::Integration::InternalVisualType::IMAGE, Ui::Internal::Visual::DecorationCapability::NONE)
  {
  }
  void OnInitialize() override
  {
  }
  void DoCreatePropertyMap(Property::Map&) const override
  {
  }
  void DoCreateInstancePropertyMap(Property::Map&) const override
  {
  }
  void DoSetProperties(const Property::Map&) override
  {
  }
  void OnSetTransform() override
  {
  }
  void DoSetOnScene(Actor&) override
  {
  }
};

/**
 * @brief Counts how often the layout system asks this view to measure.
 *
 * ViewDataImpl::Measure() returns the cached size without reaching the measure
 * step while the cache is valid, so an unchanged count across a re-measure with
 * identical constraints means the cache survived. The callback must be installed
 * before the first Measure, because installing one invalidates the cache.
 */
struct MeasureCounter
{
  MeasuredSize OnMeasure(Ui::View view, float, float)
  {
    ++count;
    return MeasuredSize(view.GetRequestedWidth(), view.GetRequestedHeight());
  }

  uint32_t count{0u};
};
} // namespace

void utc_dali_image_view_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_image_view_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

int UtcDaliImageViewFixedSizeSetUrlSkipsMeasureInvalidation(void)
{
  UiTestApplication application;

  // Installing a measure callback invalidates the cache, so it must be in place
  // before the first Measure() establishes the cached entry under test.
  MeasureCounter counter;

  ImageView view = ImageView::New();
  view.SetRequestedWidth(200.0f);
  view.SetRequestedHeight(100.0f);
  view.SetMeasureCallback(MeasureCallback::New(&counter, &MeasureCounter::OnMeasure));
  view.Measure(500.0f, 500.0f);
  DALI_TEST_EQUALS(counter.count, 1u, TEST_LOCATION);

  auto& viewData = DataOf(view);
  DALI_TEST_CHECK(!viewData.GetVisual(ImageView::Property::IMAGE));

  view.SetResourceUrl("image.png");

  // Both measured axes are independent of the image's natural size. The visual is
  // rebuilt immediately, without retracting the still-correct measure cache: the
  // repeated Measure() with identical constraints is served from the cache and
  // never reaches the measure step again.
  DALI_TEST_CHECK(viewData.GetVisual(ImageView::Property::IMAGE));
  view.Measure(500.0f, 500.0f);
  DALI_TEST_EQUALS(counter.count, 1u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliImageViewZeroRequestedSizeSetUrlInvalidatesMeasure(void)
{
  UiTestApplication application;

  // Installing a measure callback invalidates the cache, so it must be in place
  // before the first Measure() establishes the cached entry under test.
  MeasureCounter counter;

  ImageView view = ImageView::New();
  view.SetRequestedWidth(0.0f);
  view.SetRequestedHeight(100.0f);
  view.SetMeasureCallback(MeasureCallback::New(&counter, &MeasureCounter::OnMeasure));
  view.Measure(500.0f, 500.0f);
  DALI_TEST_EQUALS(counter.count, 1u, TEST_LOCATION);

  auto& viewData = DataOf(view);
  DALI_TEST_CHECK(!viewData.GetVisual(ImageView::Property::IMAGE));

  view.SetResourceUrl("image.png");

  // Preserve ImageView's existing strictly-positive fixed-size rule: zero does
  // not enter the SetUrl fast path.
  DALI_TEST_CHECK(!viewData.GetVisual(ImageView::Property::IMAGE));

  // A repeated Measure() with identical constraints is served from the cache
  // unless SetResourceUrl() retracted it, so reaching the measure step a second
  // time is proof that the cached measurement was invalidated.
  view.Measure(500.0f, 500.0f);
  DALI_TEST_EQUALS(counter.count, 2u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliImageViewMatchParentSetUrlInvalidatesMeasure(void)
{
  UiTestApplication application;

  // Installing a measure callback invalidates the cache, so it must be in place
  // before the first Measure() establishes the cached entry under test.
  MeasureCounter counter;

  ImageView view = ImageView::New();
  view.SetRequestedWidth(MATCH_PARENT);
  view.SetRequestedHeight(100.0f);
  view.SetMeasureCallback(MeasureCallback::New(&counter, &MeasureCounter::OnMeasure));
  view.Measure(500.0f, 500.0f);
  DALI_TEST_EQUALS(counter.count, 1u, TEST_LOCATION);

  auto& viewData = DataOf(view);
  DALI_TEST_CHECK(!viewData.GetVisual(ImageView::Property::IMAGE));

  view.SetResourceUrl("image.png");

  // Keep MATCH_PARENT out of the explicit-size optimization. Its final size is
  // supplied by the parent constraint, so preserve the existing deferred path.
  DALI_TEST_CHECK(!viewData.GetVisual(ImageView::Property::IMAGE));

  // A repeated Measure() with identical constraints is served from the cache
  // unless SetResourceUrl() retracted it, so reaching the measure step a second
  // time is proof that the cached measurement was invalidated.
  view.Measure(500.0f, 500.0f);
  DALI_TEST_EQUALS(counter.count, 2u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliImageViewWrapContentSetUrlInvalidatesMeasure(void)
{
  UiTestApplication application;

  // Installing a measure callback invalidates the cache, so it must be in place
  // before the first Measure() establishes the cached entry under test.
  MeasureCounter counter;

  ImageView view = ImageView::New();
  view.SetRequestedWidth(200.0f);
  view.SetRequestedHeight(WRAP_CONTENT);
  view.SetMeasureCallback(MeasureCallback::New(&counter, &MeasureCounter::OnMeasure));
  view.Measure(500.0f, 500.0f);
  DALI_TEST_EQUALS(counter.count, 1u, TEST_LOCATION);

  auto& viewData = DataOf(view);
  DALI_TEST_CHECK(!viewData.GetVisual(ImageView::Property::IMAGE));

  view.SetResourceUrl("image.png");

  // A WRAP_CONTENT axis can change from the image aspect ratio, so this path keeps
  // the existing deferred visual rebuild and measure invalidation.
  DALI_TEST_CHECK(!viewData.GetVisual(ImageView::Property::IMAGE));

  // A repeated Measure() with identical constraints is served from the cache
  // unless SetResourceUrl() retracted it, so reaching the measure step a second
  // time is proof that the cached measurement was invalidated.
  view.Measure(500.0f, 500.0f);
  DALI_TEST_EQUALS(counter.count, 2u, TEST_LOCATION);

  END_TEST;
}

int UtcDaliImageViewFixedSizeSetUrlPreservesLayoutFinishedFitting(void)
{
  UiTestApplication application;

  // Installing a measure callback invalidates the cache, so it must be in place
  // before the first Measure() establishes the cached entry under test.
  MeasureCounter counter;

  ImageView view = ImageView::New();
  view.SetRequestedWidth(200.0f);
  view.SetRequestedHeight(200.0f);
  view.SetDesiredWidth(100);
  view.SetDesiredHeight(50);
  view.SetFittingMode(Image::FittingMode::FIT_KEEP_ASPECT_RATIO);
  view.SetMeasureCallback(MeasureCallback::New(&counter, &MeasureCounter::OnMeasure));
  view.Measure(500.0f, 500.0f);

  auto& viewData = DataOf(view);
  DALI_TEST_EQUALS(counter.count, 1u, TEST_LOCATION);

  view.SetResourceUrl("image.png");

  auto visual = viewData.GetVisual(ImageView::Property::IMAGE);
  DALI_TEST_CHECK(visual);
  view.Measure(500.0f, 500.0f);
  DALI_TEST_EQUALS(counter.count, 1u, TEST_LOCATION);

  // The fast path does not request a layout itself. Fitting-required visuals must
  // still be connected to the View's LayoutFinished path at registration time, so
  // the final bounds are applied when the layout pass completes.
  viewData.EmitLayoutFinishedSignal(LayoutRect(0.0f, 0.0f, 200.0f, 200.0f));

  Property::Map visualMap;
  visual.CreatePropertyMap(visualMap);

  Property::Map transform;
  DALI_TEST_CHECK(visualMap.Find(Ui::Integration::Visual::Property::TRANSFORM)->Get(transform));

  Vector2 fittedSize;
  Vector2 fittedOffset;
  DALI_TEST_CHECK(transform.Find(Ui::Integration::Visual::Transform::Property::SIZE)->Get(fittedSize));
  DALI_TEST_CHECK(transform.Find(Ui::Integration::Visual::Transform::Property::OFFSET)->Get(fittedOffset));
  DALI_TEST_EQUALS(fittedSize, Vector2(200.0f, 100.0f), 0.01f, TEST_LOCATION);
  DALI_TEST_EQUALS(fittedOffset, Vector2(0.0f, 50.0f), 0.01f, TEST_LOCATION);

  END_TEST;
}

int UtcDaliImageViewAutoNPatchBorderOnlyReachesVisual(void)
{
  UiTestApplication application;

  ImageView view = ImageView::New();
  view.SetRequestedWidth(200.0f);
  view.SetRequestedHeight(100.0f);
  view.SetNPatchBorderOnly(true);
  view.SetResourceUrl("image.9.png");

  auto visual = DataOf(view).GetVisual(ImageView::Property::IMAGE);
  DALI_TEST_CHECK(visual);

  Property::Map visualMap;
  visual.CreatePropertyMap(visualMap);

  bool borderOnly      = false;
  auto borderOnlyValue = visualMap.Find(Ui::Integration::ImageVisual::Property::BORDER_ONLY);
  DALI_TEST_CHECK(borderOnlyValue);
  DALI_TEST_CHECK(borderOnlyValue->Get(borderOnly));
  DALI_TEST_EQUALS(borderOnly, true, TEST_LOCATION);
  END_TEST;
}

int UtcDaliImageViewRealNPatchRenderingModesP(void)
{
  UiTestApplication application;
  const char*       url = "../samples/image-view/res/button-up-1.9.png";

  for(bool borderOnly : {false, true})
  {
    ImageView view = ImageView::New();
    view.SetSynchronousLoading(true);
    view.SetRequestedWidth(160.0f);
    view.SetRequestedHeight(100.0f);
    view.SetNPatchBorderOnly(borderOnly);
    if(borderOnly)
    {
      view.SetNPatchBorder(Insets(2.0f, 2.0f, 2.0f, 2.0f));
    }
    view.SetResourceUrl(url);
    application.GetScene().Add(view);
    application.SendNotification();
    application.Render();

    DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
    DALI_TEST_CHECK(view.GetRendererCount() > 0u);
    DALI_TEST_CHECK(view.GetRendererAt(0u).GetTextures().GetTexture(0u));

    const Vector3 naturalSize = view.GetNaturalSize();
    DALI_TEST_CHECK(naturalSize.width > 0.0f);
    DALI_TEST_CHECK(naturalSize.height > 0.0f);

    view.Reload();
    application.SendNotification();
    application.Render();
    DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
    application.GetScene().Remove(view);
  }
  END_TEST;
}

namespace
{
struct ArrangeSvgPanel : ConnectionTracker
{
  ImageView    arrow;
  View         root;
  bool         delaySettlement{true};
  int          measures{0};
  int          finishes{0};
  int          finishesWhilePending{0};
  MeasuredSize Measure(View view, float, float)
  {
    ++measures;
    if(!arrow)
    {
      arrow = ImageView::New(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/initial-layout.svg");
      arrow.SetRequestedWidth(40.0f);
      arrow.SetRequestedHeight(40.0f);
      arrow.SetBackgroundColor(UiColor(0x303030));
      view.Add(arrow);
      arrow.LayoutFinishedSignal().Connect(this, &ArrangeSvgPanel::Finished);
    }
    arrow.Measure(40.0f, 40.0f);
    // Bound the unsettled interval without changing any image property.
    if(delaySettlement && measures < 12)
    {
      Dali::Ui::Internal::ViewDataImpl::Get(GetImpl(view)).InvalidateMeasure();
    }
    return MeasuredSize(100.0f, 100.0f);
  }
  LayoutRect Arrange(View, const LayoutRect& bounds)
  {
    arrow.Arrange(LayoutRect(4.0f, 4.0f, 40.0f, 40.0f));
    return bounds;
  }
  void Finished(View, LayoutRect)
  {
    ++finishes;
    if(Dali::Ui::Internal::ViewDataImpl::Get(GetImpl(root)).IsMeasureDirty())
    {
      ++finishesWhilePending;
    }
  }
};
} // namespace

// Every pass is reported while the producer keeps another pass pending; the
// LayoutFinished-driven fitting gives the SVG its size, so the resource becomes ready
// without layout ever settling. Event processing is driven explicitly, independently of
// whether a follow-up idle wake is requested.
int UtcDaliImageViewSvgReadyWhileLayoutPending(void)
{
  UiTestApplication application;
  ArrangeSvgPanel   panel;
  View              root = View::New();
  root.SetRequestedWidth(100.0f);
  root.SetRequestedHeight(100.0f);
  root.SetMeasureCallback(MeasureCallback::New(&panel, &ArrangeSvgPanel::Measure));
  root.SetArrangeCallback(ArrangeCallback::New(&panel, &ArrangeSvgPanel::Arrange));
  panel.root         = root;
  int windowFinishes = 0;
  LayoutController::Get(application.GetWindow()).LayoutFinishedSignal().Connect(&application, [&](Window)
  { ++windowFinishes; });
  application.GetWindow().Add(root);

  for(int i = 0; i < 8 && (!panel.arrow || !panel.arrow.IsResourceReady()); ++i)
  {
    application.SendNotification();
    application.Render();
    if(!panel.arrow.IsResourceReady())
    {
      Test::WaitForEventThreadTrigger(1, 1);
    }
  }

  DALI_TEST_CHECK(panel.arrow.IsResourceReady());
  DALI_TEST_CHECK(panel.finishes > 0);
  DALI_TEST_EQUALS(panel.finishes, windowFinishes, TEST_LOCATION);
  DALI_TEST_EQUALS(panel.finishesWhilePending, panel.finishes, TEST_LOCATION);
  DALI_TEST_CHECK(panel.measures < 12);
  DALI_TEST_CHECK(Dali::Ui::Internal::ViewDataImpl::Get(GetImpl(root)).IsMeasureDirty());
  DALI_TEST_EQUALS(panel.arrow.GetProperty<float>(Actor::Property::SIZE_WIDTH), 40.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(panel.arrow.GetProperty<float>(Actor::Property::SIZE_HEIGHT), 40.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(panel.arrow.GetRendererCount(), 2u, TEST_LOCATION);
  Texture texture = panel.arrow.GetRendererAt(1u).GetTextures().GetTexture(0u);

  const int finishesBefore = panel.finishes;
  const int measuresBefore = panel.measures;
  panel.delaySettlement    = false;
  Dali::Ui::Internal::ViewDataImpl::Get(GetImpl(root)).InvalidateMeasure();
  for(int i = 0; i < 5 && panel.finishes == finishesBefore; ++i)
  {
    application.SendNotification();
    application.Render();
  }

  DALI_TEST_CHECK(panel.finishes > finishesBefore);
  DALI_TEST_CHECK(panel.measures > measuresBefore);
  DALI_TEST_EQUALS(panel.finishes, windowFinishes, TEST_LOCATION);
  DALI_TEST_CHECK(!Dali::Ui::Internal::ViewDataImpl::Get(GetImpl(root)).IsMeasureDirty());
  DALI_TEST_CHECK(panel.arrow.IsResourceReady());
  DALI_TEST_EQUALS(panel.arrow.GetRendererCount(), 2u, TEST_LOCATION);
  DALI_TEST_CHECK(panel.arrow.GetRendererAt(1u).GetTextures().GetTexture(0u) == texture);
  END_TEST;
}

namespace
{
Dali::Ui::Internal::Visual::Base& VisualOf(ImageView view)
{
  auto visual = DataOf(view).GetVisual(ImageView::Property::IMAGE);
  return Ui::GetImplementation(visual);
}

ImageDimensions ReportedLoadSize(Ui::Integration::Visual::Base visual)
{
  Property::Map map;
  visual.CreatePropertyMap(map);
  return ImageDimensions(static_cast<uint32_t>(map.Find(Ui::Integration::ImageVisual::Property::DESIRED_WIDTH)->Get<int>()),
                         static_cast<uint32_t>(map.Find(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT)->Get<int>()));
}

ImageDimensions ReportedLoadSize(ImageView view)
{
  return ReportedLoadSize(DataOf(view).GetVisual(ImageView::Property::IMAGE));
}
} // namespace

int UtcDaliImageViewRebuildViewSizeAttachedFirstLoad(void)
{
  UiTestApplication application;
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(200.0f);
  view.SetRequestedHeight(100.0f);
  view.SetDesiredWidth(30);
  view.SetDesiredHeight(20);
  view.SetSynchronousLoading(true);
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  view.Arrange(LayoutRect(0, 0, 180, 90));

  view.SetImageLoadWithViewSizeEnabled(true);
  view.Measure(200, 100);
  auto& visual = VisualOf(view);
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(180, 90), TEST_LOCATION);
  // Supplying the hint must not start an ATTACHED load while off scene.
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
  DALI_TEST_CHECK(!visual.GetRenderer().GetTextures());
  DALI_TEST_EQUALS(view.GetDesiredWidth(), 30, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetDesiredHeight(), 20, TEST_LOCATION);

  application.GetWindow().Add(view);
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
  const auto firstTexture = visual.GetRenderer().GetTextures().GetTexture(0);
  DALI_TEST_EQUALS(firstTexture.GetWidth(), 180u, TEST_LOCATION);
  DALI_TEST_EQUALS(firstTexture.GetHeight(), 90u, TEST_LOCATION);
  DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, 180, 90));
  DALI_TEST_CHECK(visual.GetRenderer().GetTextures().GetTexture(0) == firstTexture);

  view.SetImageLoadWithViewSizeEnabled(false);
  view.Measure(200, 100);
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(30, 20), TEST_LOCATION);
  END_TEST;
}

int UtcDaliImageViewRebuildViewSizeOnScenePolicies(void)
{
  UiTestApplication application;
  for(auto policy : {Image::LoadPolicy::ATTACHED, Image::LoadPolicy::IMMEDIATE})
  {
    for(bool synchronous : {false, true})
    {
      ImageView view = ImageView::New();
      view.SetRequestedWidth(200);
      view.SetRequestedHeight(100);
      view.SetLoadPolicy(policy);
      view.SetSynchronousLoading(synchronous);
      view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
      application.GetWindow().Add(view);
      view.Arrange(LayoutRect(0, 0, 160, 80));
      view.SetImageLoadWithViewSizeEnabled(true);
      view.Measure(200, 100);
      // Inspect immediately, before LayoutFinished can conceal a wrong first load.
      DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(160, 80), TEST_LOCATION);
      if(synchronous)
      {
        const auto texture = VisualOf(view).GetRenderer().GetTextures().GetTexture(0);
        DALI_TEST_EQUALS(texture.GetWidth(), 160u, TEST_LOCATION);
        DALI_TEST_EQUALS(texture.GetHeight(), 80u, TEST_LOCATION);
      }
      application.GetWindow().Remove(view);
    }
  }
  END_TEST;
}

int UtcDaliImageViewRebuildViewSizeUrlAndResize(void)
{
  UiTestApplication application;
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(200);
  view.SetRequestedHeight(100);
  view.SetImageLoadWithViewSizeEnabled(true);
  view.SetResourceUrl("rebuild-first.png");
  application.GetWindow().Add(view);
  view.Arrange(LayoutRect(0, 0, 150, 75));
  view.SetResourceUrl("rebuild-second.png");
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(150, 75), TEST_LOCATION);

  view.Arrange(LayoutRect(0, 0, 120, 60));
  view.SetSamplingMode(Image::SamplingMode::NEAREST);
  view.Measure(200, 100);
  auto& visual = VisualOf(view);
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(120, 60), TEST_LOCATION);
  // LayoutFinished fits the visual to the View's latest arranged target, not to the
  // delivered payload, so an older payload cannot rewind the view-size load: the view
  // is still arranged at 120x60 here.
  DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, 100, 50));
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(120, 60), TEST_LOCATION);

  // A manual Arrange() publishes the new target but fits nothing by itself; the reload
  // to the finished size happens when LayoutFinished is delivered for that target.
  view.Arrange(LayoutRect(0, 0, 100, 50));
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(120, 60), TEST_LOCATION);
  DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, 100, 50));
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(100, 50), TEST_LOCATION);

  // A later desired-size property update must not reinstate the creation hint.
  Property::Map properties;
  properties.Insert(Ui::Integration::ImageVisual::Property::DESIRED_WIDTH, 20);
  properties.Insert(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT, 10);
  visual.SetProperties(properties);
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(100, 50), TEST_LOCATION);
  END_TEST;
}

int UtcDaliImageViewRebuildViewSizeFallbackAndOtherVisuals(void)
{
  UiTestApplication application;
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(200);
  view.SetRequestedHeight(100);
  view.SetDesiredWidth(30);
  view.SetDesiredHeight(20);
  view.SetImageLoadWithViewSizeEnabled(true);
  view.SetResourceUrl("not-arranged.png");
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(30, 20), TEST_LOCATION);

  view.Arrange(LayoutRect(0, 0, 200, 100));
  view.SetImageLoadWithViewSizeEnabled(false);
  view.Measure(200, 100);
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(30, 20), TEST_LOCATION);

  view.SetImageLoadWithViewSizeEnabled(true);
  view.SetResourceUrl("preserve.svg");
  {
    Property::Map map;
    DataOf(view).GetVisual(ImageView::Property::IMAGE).CreatePropertyMap(map);
    DALI_TEST_CHECK(map.Find(Ui::Integration::ImageVisual::Property::DESIRED_WIDTH));
    DALI_TEST_CHECK(map.Find(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT));
    DALI_TEST_EQUALS(map.Find(Ui::Integration::ImageVisual::Property::DESIRED_WIDTH)->Get<int>(), 30, TEST_LOCATION);
    DALI_TEST_EQUALS(map.Find(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT)->Get<int>(), 20, TEST_LOCATION);
  }
  view.SetResourceUrl("preserve.9.png");
  DALI_TEST_EQUALS(Ui::GetImplementation(DataOf(view).GetVisual(ImageView::Property::IMAGE)).GetType(),
                   Ui::Integration::InternalVisualType::N_PATCH, TEST_LOCATION);

  // Desired size also seeds direct visual creation, without a factory option.
  // Put the flag before the size entries to verify property order independence.
  Property::Map map;
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::IMAGE);
  map.Insert(Ui::Integration::ImageVisual::Property::URL, "ordinary-visual.png");
  map.Insert(Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE, true);
  map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_WIDTH, 30);
  map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT, 20);
  auto visual = Ui::Integration::VisualFactory::Get().CreateVisual(map);
  DALI_TEST_EQUALS(ReportedLoadSize(visual), ImageDimensions(30, 20), TEST_LOCATION);
  END_TEST;
}

int UtcDaliImageViewRebuildViewSizePreservesFitting(void)
{
  UiTestApplication application;
  const float       originalScale = LayoutScaleManager::Get().GetUiScale();
  LayoutScaleManager::Get().SetUiScale(1.5f);
  for(auto fitting : {Image::FittingMode::FILL, Image::FittingMode::FIT_KEEP_ASPECT_RATIO,
                      Image::FittingMode::OVER_FIT_KEEP_ASPECT_RATIO, Image::FittingMode::CENTER})
  {
    ImageView view = ImageView::New();
    view.SetRequestedWidth(200);
    view.SetRequestedHeight(120);
    view.SetPadding(10, 10, 10, 10);
    view.SetFittingMode(fitting);
    view.SetSynchronousLoading(true);
    view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
    application.GetWindow().Add(view);
    view.Arrange(LayoutRect(0, 0, 300, 180));
    view.SetImageLoadWithViewSizeEnabled(true);
    view.Measure(300, 180);
    auto& visual = VisualOf(view);
    DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(300, 180), TEST_LOCATION);
    DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
    const auto texture = visual.GetRenderer().GetTextures().GetTexture(0);
    // The loader preserves the source aspect ratio while covering the requested
    // 300x180 area: its decoded texture is 360x180, not a stretched 300x180.
    DALI_TEST_EQUALS(texture.GetWidth(), 360u, TEST_LOCATION);
    DALI_TEST_EQUALS(texture.GetHeight(), 180u, TEST_LOCATION);

    DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, 300, 180));
    Property::Map map;
    DataOf(view).GetVisual(ImageView::Property::IMAGE).CreatePropertyMap(map);
    Property::Map transform;
    DALI_TEST_CHECK(map.Find(Ui::Integration::Visual::Property::TRANSFORM)->Get(transform));
    const bool fitInside = fitting == Image::FittingMode::FIT_KEEP_ASPECT_RATIO || fitting == Image::FittingMode::CENTER;
    // The decoded fixture has a 2:1 aspect ratio; padding is scaled exactly once.
    DALI_TEST_EQUALS(transform.Find(Ui::Integration::Visual::Transform::Property::SIZE)->Get<Vector2>(),
                     fitInside ? Vector2(270, 135) : Vector2(270, 150), 0.01f, TEST_LOCATION);
    DALI_TEST_EQUALS(transform.Find(Ui::Integration::Visual::Transform::Property::OFFSET)->Get<Vector2>(),
                     fitInside ? Vector2(15, 22.5f) : Vector2(15, 15), 0.01f, TEST_LOCATION);
    DALI_TEST_EQUALS(ReportedLoadSize(view), fitInside ? ImageDimensions(270, 135) : ImageDimensions(270, 150), TEST_LOCATION);
    application.GetWindow().Remove(view);
  }
  LayoutScaleManager::Get().SetUiScale(originalScale);
  END_TEST;
}

int UtcDaliImageViewRebuildViewSizeCreationHint(void)
{
  UiTestApplication application;
  auto              factory     = Ui::Integration::VisualFactory::Get();
  auto&             factoryImpl = Ui::GetImplementation(factory);
  for(auto policy : {Image::LoadPolicy::ATTACHED, Image::LoadPolicy::IMMEDIATE})
  {
    Property::Map map;
    map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::IMAGE);
    map.Insert(Ui::Integration::ImageVisual::Property::URL, DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
    map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_WIDTH, 30);
    map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT, 20);
    map.Insert(Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE, true);
    map.Insert(Ui::Integration::ImageVisual::Property::LOAD_POLICY, static_cast<int>(policy));
    map.Insert(Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING, true);

    auto visual = factoryImpl.CreateVisual(map, Ui::Integration::VisualFactory::NONE, Vector2(160.4f, 79.6f));
    DALI_TEST_EQUALS(ReportedLoadSize(visual), ImageDimensions(160, 80), TEST_LOCATION);
    Actor actor = Actor::New();
    application.GetWindow().Add(actor);
    auto& impl = Ui::GetImplementation(visual);
    impl.SetOnScene(actor);
    const auto texture = impl.GetRenderer().GetTextures().GetTexture(0);
    DALI_TEST_EQUALS(texture.GetWidth(), 160u, TEST_LOCATION);
    DALI_TEST_EQUALS(texture.GetHeight(), 80u, TEST_LOCATION);

    // Initial view size never replaces the stored desired-size properties.
    Property::Map disable;
    disable.Insert(Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE, false);
    impl.SetProperties(disable);
    DALI_TEST_EQUALS(ReportedLoadSize(visual), ImageDimensions(30, 20), TEST_LOCATION);
    impl.SetOffScene(actor);
    application.GetWindow().Remove(actor);

    map[Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE] = false;
    visual                                                                 = factoryImpl.CreateVisual(map, Ui::Integration::VisualFactory::NONE, Vector2(160.4f, 79.6f));
    DALI_TEST_EQUALS(ReportedLoadSize(visual), ImageDimensions(30, 20), TEST_LOCATION);

    map[Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE] = true;
    visual                                                                 = factoryImpl.CreateVisual(map, Ui::Integration::VisualFactory::NONE, Vector2::ZERO);
    DALI_TEST_EQUALS(ReportedLoadSize(visual), ImageDimensions(30, 20), TEST_LOCATION);
  }
  END_TEST;
}

int UtcDaliImageViewRebuildViewSizeDesiredDefaults(void)
{
  UiTestApplication application;
  auto              factory     = Ui::Integration::VisualFactory::Get();
  auto&             factoryImpl = Ui::GetImplementation(factory);
  for(auto policy : {Image::LoadPolicy::ATTACHED, Image::LoadPolicy::IMMEDIATE})
  {
    for(bool loadWithViewSize : {false, true})
    {
      for(bool hasDesiredWidth : {false, true})
      {
        Property::Map map;
        map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::IMAGE);
        map.Insert(Ui::Integration::ImageVisual::Property::URL, DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
        map.Insert(Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE, loadWithViewSize);
        map.Insert(Ui::Integration::ImageVisual::Property::LOAD_POLICY, static_cast<int>(policy));
        map.Insert(Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING, true);
        if(hasDesiredWidth)
        {
          // String keys must be preserved as well as numeric property keys.
          map.Insert("desiredWidth", 30);
        }
        const ImageDimensions desiredSize(hasDesiredWidth ? 30 : 0, 0);
        auto                  visual = factoryImpl.CreateVisual(map, Ui::Integration::VisualFactory::NONE, Vector2(160, 80));
        DALI_TEST_EQUALS(ReportedLoadSize(visual), loadWithViewSize ? ImageDimensions(160, 80) : desiredSize, TEST_LOCATION);

        Property::Map disable;
        disable.Insert(Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE, false);
        Ui::GetImplementation(visual).SetProperties(disable);
        DALI_TEST_EQUALS(ReportedLoadSize(visual), desiredSize, TEST_LOCATION);
        DALI_TEST_CHECK(!map.Find(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT));
      }
    }
  }

  // The existing URL-and-size creation path still uses size as Desired Size.
  auto visual = factory.CreateVisual(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png", ImageDimensions(30, 20));
  DALI_TEST_EQUALS(ReportedLoadSize(visual), ImageDimensions(30, 20), TEST_LOCATION);
  END_TEST;
}

int UtcDaliImageViewPlaceholderEmptyUrlLifecycle(void)
{
  UiTestApplication  application;
  const Dali::String url(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  for(bool fixedSize : {false, true})
  {
    ImageView view = ImageView::New();
    view.SetSynchronousLoading(true);
    if(fixedSize)
    {
      view.SetRequestedWidth(160.0f);
      view.SetRequestedHeight(100.0f);
    }
    view.SetPlaceholderUrl(url);
    application.GetScene().Add(view);
    application.SendNotification();
    application.Render();
    DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
    DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::IMAGE));
    DALI_TEST_CHECK(view.GetNaturalSize().width > 0.0f);
    view.SetResourceUrl(url);
    application.SendNotification();
    application.Render();
    DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
    DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
    view.SetResourceUrl(ImageUrl());
    DALI_TEST_EQUALS(view.GetResourceUrl(), Dali::String(), TEST_LOCATION);
    DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::IMAGE));
    DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
    application.SendNotification();
    application.Render();
    DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
    view.SetResourceUrl(Dali::String());
    DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
    view.SetPlaceholderUrl(Dali::String());
    DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
    DALI_TEST_EQUALS(view.GetNaturalSize(), Vector3::ZERO, TEST_LOCATION);
  }
  END_TEST;
}

int UtcDaliImageViewBrokenImageBlendFollowsTextureP(void)
{
  tet_infoline("A failed image shows the broken image, and blends it the way its texture holds the pixels");

  UiTestApplication application(CreatePlaceholderFailureConfig());

  // The broken image of this configuration is uploaded as it is loaded, so it is not pre-multiplied.
  // An image and an n-patch take different paths to it.
  for(const char* url : {DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-broken-blend.png",
                         DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-broken-blend.9.png"})
  {
    for(const bool synchronous : {true, false})
    {
      ImageView view = ImageView::New();
      view.SetRequestedWidth(160.0f);
      view.SetRequestedHeight(100.0f);
      view.SetSynchronousLoading(synchronous);
      application.GetScene().Add(view);
      view.SetResourceUrl(url);
      application.SendNotification();
      application.Render();
      for(int i = 0; i < 8 && view.GetLoadingStatus() != Ui::Visual::ResourceStatus::FAILED; ++i)
      {
        Test::WaitForEventThreadTrigger(1, 1);
        application.SendNotification();
        application.Render();
      }
      tet_printf("url:%s synchronous:%d\n", url, synchronous);
      DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::FAILED, TEST_LOCATION);
      DALI_TEST_CHECK(view.GetRendererCount() > 0u);

      Renderer   renderer = view.GetRendererAt(0u);
      TextureSet textures = renderer.GetTextures();
      DALI_TEST_CHECK(textures && textures.GetTexture(0u));
      DALI_TEST_CHECK(!textures.GetTexture(0u).IsAlphaPreMultiplied());
      DALI_TEST_EQUALS(renderer.GetProperty<bool>(Renderer::Property::BLEND_PRE_MULTIPLIED_ALPHA), false, TEST_LOCATION);

      view.Unparent();
      application.SendNotification();
      application.Render();
    }
  }
  END_TEST;
}

int UtcDaliVectorViewsBrokenImageBlendFollowsTextureP(void)
{
  tet_infoline("A failed SVG or Lottie shows the broken image, and blends it the way its texture holds the pixels");

  UiTestApplication application;

  // The build system always spells this path with forward slashes; __FILE__ has back slashes on Windows.
  const std::string resourceDir(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR);
  const std::size_t marker = resourceDir.find("/automated-tests/");
  DALI_TEST_CHECK(marker != std::string::npos);
  const std::string root       = resourceDir.substr(0u, marker);
  std::string       defaultUrl = root + "/samples/text/res/cursor_handle.png";
  const std::string patchUrl   = root + "/samples/image-view/res/button-up-1.9.png";

  auto  visualFactory = Ui::Integration::VisualFactory::Get();
  auto& factoryCache  = Dali::Ui::GetImplementation(visualFactory).GetFactoryCache();

  // A plain broken image is uploaded as it is loaded, so it is not pre-multiplied.
  // An n-patch broken image is loaded the way the visual factory pre-multiplies, so it is.
  for(const bool nPatchBrokenImage : {false, true})
  {
    if(nPatchBrokenImage)
    {
      factoryCache.SetBrokenImageUrl(defaultUrl, {Dali::Integration::ToDaliString(patchUrl)});
    }
    else
    {
      factoryCache.SetBrokenImageUrl(defaultUrl, {});
    }

    ImageView svgView = ImageView::New();
    svgView.SetResourceUrl(nPatchBrokenImage ? DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-broken-blend-1.svg"
                                             : DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-broken-blend-0.svg");
    LottieAnimationView lottieView = LottieAnimationView::New("invalid.json");

    auto checkBrokenImage = [&](auto view, bool isLottie)
    {
      view.SetRequestedWidth(400.0f);
      view.SetRequestedHeight(400.0f);
      view.SetSynchronousLoading(true);
      application.GetScene().Add(view);
      application.SendNotification();
      application.Render();
      for(int i = 0; i < 8 && view.GetLoadingStatus() != Ui::Visual::ResourceStatus::FAILED; ++i)
      {
        Test::WaitForEventThreadTrigger(1, 1);
        application.SendNotification();
        application.Render();
      }
      tet_printf("nPatchBrokenImage:%d lottie:%d\n", nPatchBrokenImage, isLottie);
      DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::FAILED, TEST_LOCATION);
      DALI_TEST_CHECK(view.GetRendererCount() > 0u);

      Renderer   renderer = view.GetRendererAt(0u);
      TextureSet textures = renderer.GetTextures();
      DALI_TEST_CHECK(textures && textures.GetTexture(0u));
      DALI_TEST_EQUALS(textures.GetTexture(0u).IsAlphaPreMultiplied(), nPatchBrokenImage, TEST_LOCATION);
      DALI_TEST_EQUALS(renderer.GetProperty<bool>(Renderer::Property::BLEND_PRE_MULTIPLIED_ALPHA), nPatchBrokenImage, TEST_LOCATION);

      // The shader takes the texture as pre-multiplied unless the renderer says otherwise.
      const Property::Index uniformIndex = renderer.GetPropertyIndex("premultipliedAlpha");
      DALI_TEST_CHECK(uniformIndex != Property::INVALID_INDEX);
      DALI_TEST_EQUALS(renderer.GetProperty<float>(uniformIndex), nPatchBrokenImage ? 1.0f : 0.0f, TEST_LOCATION);

      view.Unparent();
      application.SendNotification();
      application.Render();
    };
    checkBrokenImage(svgView, false);
    checkBrokenImage(lottieView, true);
  }
  END_TEST;
}

int UtcDaliAnimatedImageViewReloadAfterFailureP(void)
{
  tet_infoline("An animated image that failed to load is shown when the file is there and the view is reloaded");

  UiTestApplication application(CreatePlaceholderFailureConfig());

  // A file that does not exist yet.
  const std::filesystem::path path = std::filesystem::temp_directory_path() / "dali-ui-animated-view-reload-after-failure.gif";
  std::filesystem::remove(path);

  AnimatedImageView view = AnimatedImageView::New(path.string().c_str());
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  application.GetScene().Add(view);
  application.SendNotification();
  application.Render();
  for(int i = 0; i < 8 && view.GetLoadingStatus() != Ui::Visual::ResourceStatus::FAILED; ++i)
  {
    Test::WaitForEventThreadTrigger(1, 1);
    application.SendNotification();
    application.Render();
  }
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::FAILED, TEST_LOCATION);

  // The file appears, and the application tries again.
  std::filesystem::copy_file("../samples/image-view/res/dali-logo-anim.gif", path);
  view.Reload();
  for(int i = 0; i < 8 && view.GetLoadingStatus() != Ui::Visual::ResourceStatus::READY; ++i)
  {
    Test::WaitForEventThreadTrigger(1, 1);
    application.SendNotification();
    application.Render();
  }
  std::filesystem::remove(path);
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_CHECK(view.GetRendererCount() > 0u);

  // It is blended the way it is loaded.
  Renderer   renderer = view.GetRendererAt(0u);
  TextureSet textures = renderer.GetTextures();
  DALI_TEST_CHECK(textures && textures.GetTexture(0u));
  DALI_TEST_EQUALS(renderer.GetProperty<bool>(Renderer::Property::BLEND_PRE_MULTIPLIED_ALPHA), textures.GetTexture(0u).IsAlphaPreMultiplied(), TEST_LOCATION);
  END_TEST;
}

int UtcDaliImageViewPlaceholderDoesNotCoverFailure(void)
{
  UiTestApplication application(CreatePlaceholderFailureConfig());
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  view.SetSynchronousLoading(true);
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  application.GetScene().Add(view);
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-placeholder-test.png");
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::FAILED, TEST_LOCATION);
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  DALI_TEST_CHECK(view.GetRendererCount() > 0u);
  view.SetPlaceholderUrl("another-placeholder.png");
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  view.SetResourceUrl(Dali::String());
  DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::IMAGE));
  END_TEST;
}

int UtcDaliImageViewPlaceholderReplacementKeepsPreviousImage(void)
{
  UiTestApplication application;
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  view.SetSynchronousLoading(true);
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  application.GetScene().Add(view);
  application.SendNotification();
  application.Render();
  for(int i = 0; i < 8 && DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE); ++i)
  {
    Test::WaitForEventThreadTrigger(1, 1);
    application.SendNotification();
    application.Render();
  }
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  view.SetSynchronousLoading(false);
  view.Measure(160.0f, 100.0f);
  application.SendNotification();
  application.Render();
  const auto previousRenderer = view.GetRendererAt(0u);
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-replacement-test.png");
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  bool previousStillVisible = false;
  for(uint32_t i = 0; i < view.GetRendererCount(); ++i)
  {
    previousStillVisible |= view.GetRendererAt(i) == previousRenderer;
  }
  DALI_TEST_CHECK(previousStillVisible);
  view.SetResourceUrl(Dali::String());
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::IMAGE));
  DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  END_TEST;
}

int UtcDaliImageViewPlaceholderAsyncFailureRecovery(void)
{
  UiTestApplication application(CreatePlaceholderFailureConfig());
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  application.GetScene().Add(view);
  application.SendNotification();
  application.Render();
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-async-placeholder-test.png");
  for(int i = 0; i < 8 && (view.GetLoadingStatus() != Ui::Visual::ResourceStatus::FAILED ||
                           DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
      ++i)
  {
    Test::WaitForEventThreadTrigger(1, 1);
    application.SendNotification();
    application.Render();
  }
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::FAILED, TEST_LOCATION);
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  DALI_TEST_CHECK(view.GetRendererCount() > 0u);
  view.SetResourceUrl(Dali::String());
  application.SendNotification();
  application.Render();
  DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::IMAGE));
  END_TEST;
}

int UtcDaliImageViewPlaceholderCompletionEmitsResourceReady(void)
{
  UiTestApplication application;
  for(bool attachBeforeUrl : {true, false})
  {
    for(bool synchronous : {true, false})
    {
      const Dali::String mainUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
      ImageView          cachedImage;
      if(!synchronous)
      {
        cachedImage = ImageView::New();
        cachedImage.SetRequestedWidth(80.0f);
        cachedImage.SetRequestedHeight(40.0f);
        cachedImage.SetSynchronousLoading(true);
        cachedImage.SetResourceUrl(mainUrl);
        application.GetScene().Add(cachedImage);
        DALI_TEST_EQUALS(cachedImage.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
      }

      ImageView view = ImageView::New();
      view.SetRequestedWidth(160.0f);
      view.SetRequestedHeight(100.0f);
      view.SetSynchronousLoading(synchronous);
      view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/initial-layout.svg");
      int readyCount = 0;
      view.ResourceReadySignal().Connect(&application, [&](View)
      { ++readyCount; });
      if(attachBeforeUrl)
      {
        application.GetScene().Add(view);
      }
      DALI_TEST_EQUALS(DataOf(view).GetVisualResourceStatus(ImageView::Property::PLACEHOLDER_IMAGE),
                       Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
      view.SetResourceUrl(mainUrl);
      if(!attachBeforeUrl)
      {
        application.GetScene().Add(view);
      }
      DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
      DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
      DALI_TEST_EQUALS(readyCount, 1, TEST_LOCATION);
      Test::WaitForEventThreadTrigger(1, 1);
      application.SendNotification();
      application.Render();
      DALI_TEST_EQUALS(readyCount, 1, TEST_LOCATION);
      application.GetScene().Remove(view);
      if(cachedImage)
      {
        application.GetScene().Remove(cachedImage);
      }
    }
  }
  END_TEST;
}

int UtcDaliImageViewPlaceholderChainedReplacementKeepsPreviousImage(void)
{
  UiTestApplication application;
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  view.SetSynchronousLoading(true);
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  application.GetScene().Add(view);
  application.SendNotification();
  application.Render();
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/initial-layout.svg");
  view.SetSynchronousLoading(false);
  view.Measure(160.0f, 100.0f);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
  const auto previousRenderer = view.GetRendererAt(0u);

  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-chain-b.png");
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-chain-c.png");
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  bool previousStillVisible = false;
  for(uint32_t i = 0; i < view.GetRendererCount(); ++i)
  {
    previousStillVisible |= view.GetRendererAt(i) == previousRenderer;
  }
  DALI_TEST_CHECK(previousStillVisible);
  view.SetResourceUrl(Dali::String());
  DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  END_TEST;
}

int UtcDaliImageViewPlaceholderFailureWithPendingBackground(void)
{
  UiTestApplication application(CreatePlaceholderFailureConfig());
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  application.GetScene().Add(view);
  for(int i = 0; i < 8 && DataOf(view).GetVisualResourceStatus(ImageView::Property::PLACEHOLDER_IMAGE) != Ui::Visual::ResourceStatus::READY; ++i)
  {
    Test::WaitForEventThreadTrigger(1, 1);
    application.SendNotification();
    application.Render();
  }
  DALI_TEST_EQUALS(DataOf(view).GetVisualResourceStatus(ImageView::Property::PLACEHOLDER_IMAGE),
                   Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
  auto                          factory    = Ui::Integration::VisualFactory::Get();
  auto                          background = PendingImageViewTestVisual::New(Ui::GetImplementation(factory).GetFactoryCache());
  Ui::Integration::Visual::Base backgroundHandle(background.Get());
  DataOf(view).RegisterVisual(Ui::Integration::View::Property::BACKGROUND, backgroundHandle);
  int readyCount = 0;
  view.ResourceReadySignal().Connect(&application, [&](View)
  { ++readyCount; });
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-pending-background.png");
  for(int i = 0; i < 8 && view.GetLoadingStatus() != Ui::Visual::ResourceStatus::FAILED; ++i)
  {
    Test::WaitForEventThreadTrigger(1, 1);
    application.SendNotification();
    application.Render();
  }
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::FAILED, TEST_LOCATION);
  DALI_TEST_EQUALS(background->GetResourceStatus(), Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  DALI_TEST_CHECK(view.GetRendererCount() > 0u);
  DALI_TEST_EQUALS(readyCount, 0, TEST_LOCATION);
  background->ResourceReady(Ui::Visual::ResourceStatus::READY);
  DALI_TEST_EQUALS(readyCount, 1, TEST_LOCATION);
  END_TEST;
}

int UtcDaliImageViewPlaceholderChainedInitialLoadsKeepPlaceholder(void)
{
  UiTestApplication application;
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  application.GetScene().Add(view);
  for(const char* url : {"/missing-initial-a.png", "/missing-initial-b.png", "/missing-initial-c.png"})
  {
    view.SetResourceUrl(Dali::String(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR) + Dali::String(url));
    DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
    DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  }
  END_TEST;
}

// Preserve enabled registrations when a visual is also registered at another,
// disabled property index before the view connects to the scene.
int UtcDaliImageViewSharedVisualSceneConnection(void)
{
  UiTestApplication             application;
  ImageView                     view       = ImageView::New();
  auto                          factory    = Ui::Integration::VisualFactory::Get();
  auto                          testVisual = PendingImageViewTestVisual::New(Ui::GetImplementation(factory).GetFactoryCache());
  Ui::Integration::Visual::Base visual(testVisual.Get());
  constexpr Property::Index     disabledIndex = 10001;
  constexpr Property::Index     enabledIndex  = 10002;
  DataOf(view).RegisterVisual(disabledIndex, visual, false);
  DataOf(view).RegisterVisual(enabledIndex, visual, true);
  DALI_TEST_CHECK(!testVisual->IsOnScene());
  application.GetScene().Add(view);
  DALI_TEST_CHECK(testVisual->IsOnScene());
  END_TEST;
}

namespace
{
int CheckPlaceholderReadyCallbackChangesUrl(bool replaceUrl, bool onScene = false)
{
  UiTestApplication  application(CreatePlaceholderFailureConfig());
  const Dali::String mainUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  const Dali::String nextUrl(replaceUrl ? (onScene ? DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/./view-size.png" : DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/missing-ready-callback.png") : "");
  ImageView          cachedImage = ImageView::New();
  cachedImage.SetRequestedWidth(80.0f);
  cachedImage.SetRequestedHeight(40.0f);
  cachedImage.SetSynchronousLoading(true);
  cachedImage.SetResourceUrl(mainUrl);
  application.GetScene().Add(cachedImage);
  DALI_TEST_EQUALS(cachedImage.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);

  ImageView view = ImageView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  view.SetLoadPolicy(onScene ? Image::LoadPolicy::ATTACHED : Image::LoadPolicy::IMMEDIATE);
  view.SetSynchronousLoading(onScene);
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/initial-layout.svg");
  if(onScene)
  {
    application.GetScene().Add(view);
    DALI_TEST_EQUALS(DataOf(view).GetVisualResourceStatus(ImageView::Property::PLACEHOLDER_IMAGE),
                     Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
  }
  Renderer                      completedRenderer;
  int                           readyCount           = 0;
  bool                          requestReturned      = false;
  bool                          callbackBeforeReturn = false;
  Ui::Integration::Visual::Base completedVisual;
  Ui::Integration::Visual::Base replacementVisual;
  view.ResourceReadySignal().Connect(&application, [&](View)
  {
    ++readyCount;
    if(readyCount == 1)
    {
      callbackBeforeReturn = !requestReturned;
      completedVisual      = DataOf(view).GetVisual(ImageView::Property::IMAGE);
      if(onScene)
      {
        completedRenderer = Ui::GetImplementation(completedVisual).GetRenderer();
      }
      view.SetResourceUrl(nextUrl);
      replacementVisual = DataOf(view).GetVisual(ImageView::Property::IMAGE);
    }
  });
  view.SetResourceUrl(mainUrl);
  requestReturned = true;
  DALI_TEST_CHECK(callbackBeforeReturn);
  DALI_TEST_EQUALS(readyCount, 1, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetResourceUrl(), nextUrl, TEST_LOCATION);
  DALI_TEST_CHECK(completedVisual);
  DALI_TEST_CHECK(completedVisual != replacementVisual);
  DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::IMAGE) == replacementVisual);
  DALI_TEST_EQUALS(view.GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE), onScene, TEST_LOCATION);
  if(onScene)
  {
    DALI_TEST_CHECK(completedRenderer);
    for(uint32_t i = 0; i < view.GetRendererCount(); ++i)
    {
      DALI_TEST_CHECK(view.GetRendererAt(i) != completedRenderer);
    }
    view.SetPlaceholderUrl(Dali::String());
    application.SendNotification();
    application.Render();
    DALI_TEST_EQUALS(view.GetRendererCount(), replaceUrl ? 1u : 0u, TEST_LOCATION);
    for(uint32_t i = 0; i < view.GetRendererCount(); ++i)
    {
      DALI_TEST_CHECK(view.GetRendererAt(i) != completedRenderer);
    }
    END_TEST;
  }
  if(replaceUrl)
  {
    DALI_TEST_CHECK(replacementVisual);
    DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
    application.GetScene().Add(view);
    for(int i = 0; i < 8 && view.GetLoadingStatus() != Ui::Visual::ResourceStatus::FAILED; ++i)
    {
      Test::WaitForEventThreadTrigger(1, 1);
      application.SendNotification();
      application.Render();
    }
    DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::FAILED, TEST_LOCATION);
    DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
    DALI_TEST_EQUALS(readyCount, 2, TEST_LOCATION);
  }
  else
  {
    DALI_TEST_CHECK(!replacementVisual);
    DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
    application.GetScene().Add(view);
    application.SendNotification();
    application.Render();
    DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::IMAGE));
    DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  }
  END_TEST;
}
} // namespace

int UtcDaliImageViewPlaceholderReadyCallbackClearsUrl(void)
{
  return CheckPlaceholderReadyCallbackChangesUrl(false);
}

int UtcDaliImageViewPlaceholderReadyCallbackReplacesUrl(void)
{
  return CheckPlaceholderReadyCallbackChangesUrl(true);
}

int UtcDaliImageViewPlaceholderOnSceneReadyCallbackClearsUrl(void)
{
  return CheckPlaceholderReadyCallbackChangesUrl(false, true);
}

int UtcDaliImageViewPlaceholderOnSceneReadyCallbackReplacesUrl(void)
{
  return CheckPlaceholderReadyCallbackChangesUrl(true, true);
}

// Exercise completion callbacks while both loading state and scene ownership
// change. Renderer identity and final ownership matter as well as URL state.
int UtcDaliImageViewPlaceholderCompletionLifecycleMatrix(void)
{
  UiTestApplication application;
  enum Action
  {
    CLEAR,
    REPLACE_READY,
    REPLACE_PENDING,
    DETACH,
    RECONNECT
  };
  int caseNumber = 0;
  for(int loading = 0; loading < 3; ++loading) // synchronous, cached, asynchronous
  {
    for(auto policy : {Image::LoadPolicy::ATTACHED, Image::LoadPolicy::IMMEDIATE})
    {
      for(bool offscreen : {false, true})
      {
        for(bool placeholderReady : {false, true})
        {
          for(auto action : {CLEAR, REPLACE_READY, REPLACE_PENDING, DETACH, RECONNECT})
          {
            ++caseNumber;
            const std::string label = "Completion lifecycle case " + std::to_string(caseNumber) +
                                      ": loading=" + std::to_string(loading) + ", policy=" + std::to_string(static_cast<int>(policy)) + ", offscreen=" + std::to_string(offscreen) +
                                      ", placeholderReady=" + std::to_string(placeholderReady) + ", action=" + std::to_string(action);
            tet_infoline(label.c_str());
            const auto mainUrl = MakeImageViewTestUrl(caseNumber * 3);
            const auto nextUrl = MakeImageViewTestUrl(caseNumber * 3 + 1);
            ImageView  cachedImage;
            if(loading == 1)
            {
              cachedImage = ImageView::New();
              cachedImage.SetRequestedWidth(160.0f);
              cachedImage.SetRequestedHeight(100.0f);
              cachedImage.SetSynchronousLoading(true);
              cachedImage.SetResourceUrl(mainUrl);
              application.GetScene().Add(cachedImage);
              DALI_TEST_EQUALS(cachedImage.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
            }
            ImageView view = ImageView::New();
            view.SetRequestedWidth(160.0f);
            view.SetRequestedHeight(100.0f);
            view.SetLoadPolicy(policy);
            view.SetSynchronousLoading(loading == 0);
            view.SetOffscreenRenderingEnabled(offscreen);
            view.SetPlaceholderUrl(MakeImageViewTestUrl(caseNumber * 3 + 2));
            application.GetScene().Add(view);
            if(placeholderReady)
            {
              for(int i = 0; i < 8 && DataOf(view).GetVisualResourceStatus(ImageView::Property::PLACEHOLDER_IMAGE) != Ui::Visual::ResourceStatus::READY; ++i)
              {
                Test::WaitForEventThreadTrigger(1, 1);
                application.SendNotification();
                application.Render();
              }
            }
            DALI_TEST_EQUALS(DataOf(view).GetVisualResourceStatus(ImageView::Property::PLACEHOLDER_IMAGE),
                             placeholderReady ? Ui::Visual::ResourceStatus::READY : Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
            bool                          callbackRan = false;
            Ui::Integration::Visual::Base completedVisual;
            Renderer                      completedRenderer;
            ConnectionTracker             callbackTracker;
            view.ResourceReadySignal().Connect(&callbackTracker, [&](View)
            {
              auto image = DataOf(view).GetVisual(ImageView::Property::IMAGE);
              if(callbackRan || !image || !Ui::GetImplementation(image).IsResourceReady())
              {
                return;
              }
              callbackRan       = true;
              completedVisual   = image;
              completedRenderer = Ui::GetImplementation(completedVisual).GetRenderer();
              switch(action)
              {
                case CLEAR:
                  view.SetResourceUrl(Dali::String());
                  break;
                case REPLACE_READY:
                case REPLACE_PENDING:
                  view.SetSynchronousLoading(action == REPLACE_READY);
                  view.SetResourceUrl(nextUrl);
                  break;
                case DETACH:
                  view.Unparent();
                  break;
                case RECONNECT:
                  view.Unparent();
                  application.GetScene().Add(view);
                  break;
              }
            });
            view.SetResourceUrl(mainUrl);
            if(loading == 2)
            {
              DALI_TEST_CHECK(!callbackRan);
            }
            for(int i = 0; i < 8 && !callbackRan; ++i)
            {
              Test::WaitForEventThreadTrigger(1, 1);
              application.SendNotification();
              application.Render();
            }
            DALI_TEST_CHECK(callbackRan);
            DALI_TEST_CHECK(completedVisual);
            DALI_TEST_CHECK(completedRenderer);
            if(action == REPLACE_PENDING || action == RECONNECT)
            {
              for(int i = 0; i < 8 && view.GetLoadingStatus() != Ui::Visual::ResourceStatus::READY; ++i)
              {
                Test::WaitForEventThreadTrigger(1, 1);
                application.SendNotification();
                application.Render();
              }
              DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
            }
            if(action == CLEAR)
            {
              DALI_TEST_EQUALS(view.GetResourceUrl(), Dali::String(), TEST_LOCATION);
              DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::IMAGE));
              DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
            }
            if(action == REPLACE_READY || action == REPLACE_PENDING)
            {
              DALI_TEST_EQUALS(view.GetResourceUrl(), nextUrl, TEST_LOCATION);
              DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::IMAGE) != completedVisual);
              DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
            }
            DALI_TEST_EQUALS(view.GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE), action != DETACH, TEST_LOCATION);
            DALI_TEST_EQUALS(Ui::GetImplementation(completedVisual).IsOnScene(), action == RECONNECT, TEST_LOCATION);
            view.SetPlaceholderUrl(Dali::String());
            view.SetOffscreenRenderingEnabled(false);
            application.SendNotification();
            application.Render();
            DALI_TEST_EQUALS(view.GetRendererCount(), action == CLEAR || action == DETACH ? 0u : 1u, TEST_LOCATION);
            DALI_TEST_EQUALS(view.GetCacheRendererCount(), 0u, TEST_LOCATION);
            if(action != RECONNECT)
            {
              for(uint32_t i = 0; i < view.GetRendererCount(); ++i)
              {
                DALI_TEST_CHECK(view.GetRendererAt(i) != completedRenderer);
              }
            }
            view.SetResourceUrl(Dali::String());
            view.Unparent();
            DALI_TEST_EQUALS(view.GetRendererCount(), 0u, TEST_LOCATION);
            DALI_TEST_EQUALS(view.GetCacheRendererCount(), 0u, TEST_LOCATION);
            if(cachedImage)
            {
              application.GetScene().Remove(cachedImage);
            }
          }
        }
      }
    }
  }
  DALI_TEST_EQUALS(caseNumber, 120, TEST_LOCATION);
  END_TEST;
}

// A visual removed by its synchronous ready callback must not subsequently be
// inserted into an offscreen renderer cache by the returning connection call.
int UtcDaliImageViewPlaceholderReadyCallbackRemovesOffscreenVisual(void)
{
  UiTestApplication application;
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  view.SetOffscreenRenderingEnabled(true);
  application.GetScene().Add(view);
  const auto    initialCacheRendererCount = view.GetCacheRendererCount();
  Property::Map map;
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::IMAGE);
  map.Insert(Ui::Integration::ImageVisual::Property::URL, DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  map.Insert(Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING, true);
  map.Insert(Ui::Integration::ImageVisual::Property::RELEASE_POLICY, static_cast<int>(Image::ReleasePolicy::NEVER));
  auto                      visual      = Ui::Integration::VisualFactory::Get().CreateVisual(map);
  constexpr Property::Index visualIndex = 10003;
  bool                      removed     = false;
  view.ResourceReadySignal().Connect(&application, [&](View)
  {
    if(!removed)
    {
      removed = true;
      DataOf(view).UnregisterVisual(visualIndex);
    }
  });
  DataOf(view).RegisterVisual(visualIndex, visual, Ui::Integration::DepthIndex::FOREGROUND_EFFECT);
  DALI_TEST_CHECK(removed);
  DALI_TEST_CHECK(!Ui::GetImplementation(visual).IsOnScene());
  DALI_TEST_EQUALS(view.GetRendererCount(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetCacheRendererCount(), initialCacheRendererCount, TEST_LOCATION);
  DataOf(view).RegisterVisual(visualIndex, visual, Ui::Integration::DepthIndex::FOREGROUND_EFFECT);
  DALI_TEST_CHECK(Ui::GetImplementation(visual).IsOnScene());
  DALI_TEST_EQUALS(view.GetCacheRendererCount(), initialCacheRendererCount + 1u, TEST_LOCATION);
  DataOf(view).UnregisterVisual(visualIndex);
  DALI_TEST_CHECK(!Ui::GetImplementation(visual).IsOnScene());
  DALI_TEST_EQUALS(view.GetRendererCount(), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetCacheRendererCount(), initialCacheRendererCount, TEST_LOCATION);
  END_TEST;
}

// SVG resolves during scene connection through a separate loading path. Keep
// its natural-size/rasterization contract while honouring reentrant removal.
int UtcDaliImageViewPlaceholderSvgReadyCallbackClearsUrl(void)
{
  UiTestApplication application;
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(64.0f);
  view.SetRequestedHeight(64.0f);
  view.SetDesiredWidth(64);
  view.SetDesiredHeight(64);
  view.SetSynchronousLoading(true);
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  application.GetScene().Add(view);
  bool                          cleared = false;
  Ui::Integration::Visual::Base completedVisual;
  view.ResourceReadySignal().Connect(&application, [&](View)
  {
    auto image = DataOf(view).GetVisual(ImageView::Property::IMAGE);
    if(!cleared && image && Ui::GetImplementation(image).IsResourceReady())
    {
      cleared         = true;
      completedVisual = image;
      view.SetResourceUrl(Dali::String());
    }
  });
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/initial-layout.svg");
  for(int i = 0; i < 8 && !cleared; ++i)
  {
    Test::WaitForEventThreadTrigger(1, 1);
    application.SendNotification();
    application.Render();
  }
  DALI_TEST_CHECK(cleared);
  DALI_TEST_EQUALS(view.GetResourceUrl(), Dali::String(), TEST_LOCATION);
  DALI_TEST_CHECK(!Ui::GetImplementation(completedVisual).IsOnScene());
  DALI_TEST_CHECK(!DataOf(view).GetVisual(ImageView::Property::IMAGE));
  DALI_TEST_CHECK(DataOf(view).GetVisual(ImageView::Property::PLACEHOLDER_IMAGE));
  view.SetPlaceholderUrl(Dali::String());
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(view.GetRendererCount(), 0u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliImageViewPlaceholderCachedImmediateReplacement(void)
{
  UiTestApplication  application;
  const Dali::String firstUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  const Dali::String secondUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/./view-size.png");
  ImageView          cached = ImageView::New();
  cached.SetRequestedWidth(160.0f);
  cached.SetRequestedHeight(100.0f);
  cached.SetSynchronousLoading(true);
  cached.SetResourceUrl(secondUrl);
  application.GetScene().Add(cached);
  DALI_TEST_EQUALS(cached.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
  ImageView view = ImageView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  view.SetLoadPolicy(Image::LoadPolicy::IMMEDIATE);
  view.SetSynchronousLoading(true);
  view.SetResourceUrl(firstUrl);
  application.GetScene().Add(view);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(view.GetRendererCount(), 1u, TEST_LOCATION);
  const auto oldRenderer = view.GetRendererAt(0u);
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/initial-layout.svg");
  view.SetSynchronousLoading(false);
  int readyCount = 0;
  view.ResourceReadySignal().Connect(&application, [&](View)
  { ++readyCount; });
  view.SetResourceUrl(secondUrl);
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(view.GetRendererCount(), 1u, TEST_LOCATION);
  DALI_TEST_CHECK(view.GetRendererAt(0u) != oldRenderer);
  DALI_TEST_CHECK(!DataOf(view).GetPreviousVisual(ImageView::Property::IMAGE));
  DALI_TEST_EQUALS(readyCount, 1, TEST_LOCATION);

  END_TEST;
}

int UtcDaliImageViewPlaceholderDetachWithFollowingBackground(void)
{
  UiTestApplication application;
  ImageView         view = ImageView::New();
  view.SetRequestedWidth(160.0f);
  view.SetRequestedHeight(100.0f);
  view.SetSynchronousLoading(true);
  view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/./view-size.png");
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  view.SetBackgroundColor(UiColor(0xFF0000));
  auto background = DataOf(view).GetVisual(Ui::Integration::View::Property::BACKGROUND);
  bool detached   = false;
  view.ResourceReadySignal().Connect(&application, [&](View)
  {
    if(!detached)
    {
      detached = true;
      view.Unparent();
    }
  });
  application.GetScene().Add(view);
  for(int i = 0; i < 8 && !detached; ++i)
  {
    Test::WaitForEventThreadTrigger(1, 1);
    application.SendNotification();
    application.Render();
  }
  DALI_TEST_CHECK(detached);
  DALI_TEST_EQUALS(view.GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE), false, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetRendererCount(), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(!Ui::GetImplementation(background).IsOnScene());
  END_TEST;
}

// Multiple ready visuals can publish completion at different points in the
// connection snapshot. Cover both registration orders and reentrant ownership.
int UtcDaliImageViewPlaceholderMultiVisualSceneCallbacks(void)
{
  UiTestApplication application;
  int               caseNumber = 0;
  for(auto policy : {Image::LoadPolicy::ATTACHED, Image::LoadPolicy::IMMEDIATE})
  {
    for(bool cached : {false, true})
    {
      for(bool backgroundFirst : {false, true})
      {
        for(bool offscreen : {false, true})
        {
          for(bool reconnect : {false, true})
          {
            for(bool usePlaceholder : {false, true})
            {
              ++caseNumber;
              tet_infoline(("Multi-visual scene case " + std::to_string(caseNumber)).c_str());
              const auto url = MakeImageViewTestUrl(caseNumber + 400);
              ImageView  cacheOwner;
              if(cached)
              {
                cacheOwner = ImageView::New();
                cacheOwner.SetRequestedWidth(160.0f);
                cacheOwner.SetRequestedHeight(100.0f);
                cacheOwner.SetSynchronousLoading(true);
                cacheOwner.SetResourceUrl(url);
                application.GetScene().Add(cacheOwner);
                DALI_TEST_EQUALS(cacheOwner.GetLoadingStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
              }
              ImageView view = ImageView::New();
              view.SetRequestedWidth(160.0f);
              view.SetRequestedHeight(100.0f);
              view.SetLoadPolicy(policy);
              view.SetSynchronousLoading(!cached);
              view.SetOffscreenRenderingEnabled(offscreen);
              if(usePlaceholder)
              {
                view.SetPlaceholderUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/initial-layout.svg");
              }
              if(backgroundFirst)
              {
                view.SetBackgroundColor(UiColor(0xFF0000));
              }
              bool              callbackRan = false;
              ConnectionTracker tracker;
              view.ResourceReadySignal().Connect(&tracker, [&](View)
              {
                auto image = DataOf(view).GetVisual(ImageView::Property::IMAGE);
                if(!callbackRan && image && Ui::GetImplementation(image).IsResourceReady())
                {
                  callbackRan = true;
                  view.Unparent();
                  if(reconnect)
                  {
                    application.GetScene().Add(view);
                  }
                }
              });
              view.SetResourceUrl(url);
              if(!backgroundFirst)
              {
                view.SetBackgroundColor(UiColor(0xFF0000));
              }
              auto background = DataOf(view).GetVisual(Ui::Integration::View::Property::BACKGROUND);
              if(!callbackRan)
              {
                application.GetScene().Add(view);
              }
              for(int i = 0; i < 8 && !callbackRan; ++i)
              {
                Test::WaitForEventThreadTrigger(1, 1);
                application.SendNotification();
                application.Render();
              }
              DALI_TEST_CHECK(callbackRan);
              DALI_TEST_EQUALS(view.GetProperty<bool>(Actor::Property::CONNECTED_TO_SCENE), reconnect, TEST_LOCATION);
              DALI_TEST_EQUALS(Ui::GetImplementation(background).IsOnScene(), reconnect, TEST_LOCATION);
              auto image = DataOf(view).GetVisual(ImageView::Property::IMAGE);
              DALI_TEST_CHECK(image);
              DALI_TEST_EQUALS(Ui::GetImplementation(image).IsOnScene(), reconnect, TEST_LOCATION);
              view.SetOffscreenRenderingEnabled(false);
              application.SendNotification();
              application.Render();
              DALI_TEST_EQUALS(view.GetRendererCount(), reconnect ? 2u : 0u, TEST_LOCATION);
              DALI_TEST_EQUALS(view.GetCacheRendererCount(), 0u, TEST_LOCATION);
              view.SetPlaceholderUrl(Dali::String());
              view.SetResourceUrl(Dali::String());
              view.Unparent();
              DALI_TEST_EQUALS(view.GetRendererCount(), 0u, TEST_LOCATION);
              DALI_TEST_EQUALS(view.GetCacheRendererCount(), 0u, TEST_LOCATION);
              if(cacheOwner)
              {
                application.GetScene().Remove(cacheOwner);
              }
            }
          }
        }
      }
    }
  }
  DALI_TEST_EQUALS(caseNumber, 64, TEST_LOCATION);
  END_TEST;
}

namespace
{
struct SizingPngFixture
{
  SizingPngFixture()
  : path(std::filesystem::temp_directory_path() /
         ("dali-ui-sizing-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".png"))
  {
    std::ofstream stream(path, std::ios::binary);
    stream.write(reinterpret_cast<const char*>(IMAGE_SPAN_RESOLUTION_PNG), sizeof(IMAGE_SPAN_RESOLUTION_PNG));
  }
  ~SizingPngFixture()
  {
    std::error_code error;
    std::filesystem::remove(path, error);
  }
  std::filesystem::path path;
};

Texture ImageTexture(ImageView view)
{
  auto visual = DataOf(view).GetVisual(ImageView::Property::IMAGE);
  return Ui::GetImplementation(visual).GetRenderer().GetTextures().GetTexture(0);
}
} // namespace

int UtcDaliImageViewExplicitSizeFirstUpload(void)
{
  UiTestApplication        application;
  SizingPngFixture         fixture;
  std::vector<std::string> urls{fixture.path.string()};
#if defined(_MSC_VER)
  char* remote = nullptr;
  _dupenv_s(&remote, nullptr, "DALI_TEST_SIZING_REMOTE_URL");
#else
  const char* remote = std::getenv("DALI_TEST_SIZING_REMOTE_URL");
#endif
  if(remote)
  {
    urls.emplace_back(remote); // Optional loopback HTTP fixture for integration runs.
  }
#if defined(_MSC_VER)
  std::free(remote);
#endif
  struct ScaleRestorer
  {
    float original = LayoutScaleManager::Get().GetUiScale();
    ~ScaleRestorer()
    {
      LayoutScaleManager::Get().SetUiScale(original);
    }
  } restoreScale;
  for(float scale : {1.0f, 1.5f})
  {
    LayoutScaleManager::Get().SetUiScale(scale);
    for(const auto& url : urls)
    {
      for(bool synchronous : {false, true})
      {
        auto view = ImageView::New();
        view.SetImageLoadWithViewSizeEnabled(true);
        view.SetSynchronousLoading(synchronous);
        view.SetDesiredWidth(16);
        view.SetDesiredHeight(16);
        view.SetResourceUrl(url.c_str());
        // Read the current explicit size at scene attachment, including constraints.
        view.SetRequestedWidth(synchronous ? 100.0f : 40.0f);
        view.SetRequestedHeight(synchronous ? 100.0f : 40.0f);
        view.SetMinimumWidth(80);
        view.SetMinimumHeight(80);
        view.SetMaximumWidth(80);
        view.SetMaximumHeight(80);
        view.SetPadding(8, 8, 8, 8);
        // With URL assigned first, ImageView creates its deferred visual during measure.
        view.Measure(80 * scale, 80 * scale);
        DALI_TEST_CHECK(!DataOf(view).HasArrangeResult());
        DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::PREPARING, TEST_LOCATION);
        application.GetWindow().Add(view);
        if(!synchronous || url.find("http") == 0)
        {
          DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
        }
        // No Arrange/Render has run: the first texture must already be reduced.
        DALI_TEST_CHECK(!DataOf(view).HasArrangeResult());
        auto texture = ImageTexture(view);
        DALI_TEST_EQUALS(texture.GetWidth(), static_cast<uint32_t>(64 * scale), TEST_LOCATION);
        DALI_TEST_EQUALS(texture.GetHeight(), static_cast<uint32_t>(64 * scale), TEST_LOCATION);
        DALI_TEST_EQUALS(view.GetDesiredWidth(), 16, TEST_LOCATION);
        DALI_TEST_EQUALS(view.GetDesiredHeight(), 16, TEST_LOCATION);
        view.Arrange(LayoutRect(0, 0, 80 * scale, 80 * scale));
        DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, 80 * scale, 80 * scale));
        application.SendNotification();
        application.Render();
        DALI_TEST_EQUALS(Test::WaitForEventThreadTrigger(1, 1), false, TEST_LOCATION);
        DALI_TEST_CHECK(ImageTexture(view) == texture);
        // Both loading modes must apply later size changes.
        view.SetMinimumWidth(0);
        view.SetMinimumHeight(0);
        view.SetRequestedWidth(64);
        view.SetRequestedHeight(64);
        view.Arrange(LayoutRect(0, 0, 64 * scale, 64 * scale));
        DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, 64 * scale, 64 * scale));
        if(!synchronous || url.find("http") == 0)
        {
          DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
        }
        application.SendNotification();
        application.Render();
        texture = ImageTexture(view);
        DALI_TEST_EQUALS(texture.GetWidth(), static_cast<uint32_t>(48 * scale), TEST_LOCATION);
        DALI_TEST_EQUALS(texture.GetHeight(), static_cast<uint32_t>(48 * scale), TEST_LOCATION);
        application.GetWindow().Remove(view);
        application.SendNotification();
        application.Render();
      }
    }
  }
  END_TEST;
}

int UtcDaliImageViewExplicitSizeFallbacks(void)
{
  UiTestApplication application;
  SizingPngFixture  fixture;
  for(int scenario = 0; scenario < 6; ++scenario)
  {
    auto view = ImageView::New();
    view.SetRequestedWidth(scenario == 3 ? MATCH_PARENT : scenario == 4 ? 0
                                                                        : 64);
    view.SetRequestedHeight(64);
    view.SetSynchronousLoading(true);
    view.SetImageLoadWithViewSizeEnabled(scenario != 0);
    if(scenario == 0)
    {
      view.SetDesiredWidth(32);
      view.SetDesiredHeight(32);
    }
    if(scenario == 1)
    {
      view.SetLoadPolicy(Image::LoadPolicy::IMMEDIATE);
    }
    if(scenario == 2)
    {
      view.SetFittingMode(Image::FittingMode::CENTER);
    }
    view.SetResourceUrl(fixture.path.string().c_str());
    view.Measure(64, 64);
    if(scenario == 5)
    {
      Property::Map transform;
      transform.Add(Ui::Integration::Visual::Transform::Property::SIZE, Vector2(0.5f, 0.5f));
      Property::Map properties;
      properties.Add(Ui::Integration::Visual::Property::TRANSFORM, transform);
      auto visual = DataOf(view).GetVisual(ImageView::Property::IMAGE);
      Ui::GetImplementation(visual).SetProperties(properties);
    }
    application.GetWindow().Add(view);
    auto texture = ImageTexture(view);
    DALI_TEST_EQUALS(texture.GetWidth(), scenario == 0 ? 32u : 192u, TEST_LOCATION);
    DALI_TEST_EQUALS(texture.GetHeight(), scenario == 0 ? 32u : 192u, TEST_LOCATION);
    application.GetWindow().Remove(view);
  }
  END_TEST;
}

int UtcDaliImageViewExplicitSizeShaderAndMask(void)
{
  UiTestApplication application;
  SizingPngFixture  fixture;
  for(int scenario = 0; scenario < 3; ++scenario)
  {
    for(bool synchronous : {false, true})
    {
      auto view = ImageView::New();
      view.SetRequestedWidth(64);
      view.SetRequestedHeight(64);
      view.SetImageLoadWithViewSizeEnabled(true);
      view.SetSynchronousLoading(synchronous);
      if(scenario != 0)
      {
        view.SetAlphaMaskUrl(fixture.path.string().c_str());
        view.SetCropToMask(true);
        view.SetMaskingPolicy(scenario == 1 ? Image::MaskingPolicy::ON_LOADING : Image::MaskingPolicy::ON_RENDERING);
      }
      view.SetResourceUrl(fixture.path.string().c_str());
      if(scenario == 0)
      {
        Property::Map shader;
        shader.Add(Ui::Integration::Visual::Shader::Property::FRAGMENT_SHADER, "Foobar");
        Property::Map properties;
        properties.Add(Ui::Integration::Visual::Property::SHADER, shader);
        auto visual = DataOf(view).GetVisual(ImageView::Property::IMAGE);
        Ui::GetImplementation(visual).SetProperties(properties);
      }
      application.GetWindow().Add(view);
      if(!synchronous)
      {
        DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(scenario == 0 ? 1 : scenario == 1 ? 3
                                                                                          : 2));
      }
      auto texture = ImageTexture(view);
      DALI_TEST_EQUALS(texture.GetWidth(), 64u, TEST_LOCATION);
      DALI_TEST_EQUALS(texture.GetHeight(), 64u, TEST_LOCATION);
      auto textures = Ui::GetImplementation(DataOf(view).GetVisual(ImageView::Property::IMAGE)).GetRenderer().GetTextures();
      DALI_TEST_EQUALS(textures.GetTextureCount(), scenario == 2 ? 2u : 1u, TEST_LOCATION);
      view.Arrange(LayoutRect(0, 0, 64, 64));
      DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, 64, 64));
      application.SendNotification();
      application.Render();
      DALI_TEST_EQUALS(Test::WaitForEventThreadTrigger(1, 1), false, TEST_LOCATION);
      DALI_TEST_CHECK(ImageTexture(view) == texture);
      if(synchronous)
      {
        for(uint32_t size : {32u, 96u, 48u})
        {
          const float viewSize = static_cast<float>(size);
          view.SetRequestedWidth(viewSize);
          view.SetRequestedHeight(viewSize);
          view.Arrange(LayoutRect(0, 0, viewSize, viewSize));
          DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, viewSize, viewSize));
          texture = ImageTexture(view);
          DALI_TEST_EQUALS(texture.GetWidth(), size, TEST_LOCATION);
          DALI_TEST_EQUALS(texture.GetHeight(), size, TEST_LOCATION);
          textures = Ui::GetImplementation(DataOf(view).GetVisual(ImageView::Property::IMAGE)).GetRenderer().GetTextures();
          DALI_TEST_EQUALS(textures.GetTextureCount(), scenario == 2 ? 2u : 1u, TEST_LOCATION);
          application.SendNotification();
          application.Render();
        }
      }
      application.GetWindow().Remove(view);
      application.SendNotification();
      application.Render();
    }
  }
  END_TEST;
}

int UtcDaliImageViewSynchronousSizingResizeReleasesTextures(void)
{
  UiTestApplication application;
  SizingPngFixture  fixture;
  auto&             gl   = application.GetGlAbstraction();
  auto              view = ImageView::New();
  view.SetRequestedWidth(64);
  view.SetRequestedHeight(64);
  view.SetImageLoadWithViewSizeEnabled(true);
  view.SetSynchronousLoading(true);
  view.SetResourceUrl(fixture.path.string().c_str());
  application.GetWindow().Add(view);
  view.Arrange(LayoutRect(0, 0, 64, 64));
  DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, 64, 64));
  application.SendNotification();
  application.Render();
  const auto liveTextures = gl.GetNumGeneratedTextures();

  for(uint32_t size : {48u, 32u, 80u, 48u})
  {
    auto           texture = ImageTexture(view);
    WeakHandleBase previous(texture);
    texture.Reset(); // The test must not keep the old texture alive.
    const auto previousId = gl.GetLastGenTextureId();
    gl.ClearDeletedTextures();

    const float viewSize = static_cast<float>(size);
    view.SetRequestedWidth(viewSize);
    view.SetRequestedHeight(viewSize);
    view.Arrange(LayoutRect(0, 0, viewSize, viewSize));
    DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, viewSize, viewSize));
    texture = ImageTexture(view);
    DALI_TEST_EQUALS(texture.GetWidth(), size, TEST_LOCATION);
    DALI_TEST_EQUALS(texture.GetHeight(), size, TEST_LOCATION);
    DALI_TEST_CHECK(texture != previous.GetBaseHandle());
    texture.Reset();

    // Flush queued cache removal and render-side resource destruction.
    for(int frame = 0; frame < 3; ++frame)
    {
      application.SendNotification();
      application.Render();
    }
    DALI_TEST_CHECK(!previous.GetBaseHandle());
    DALI_TEST_CHECK(gl.CheckTextureDeleted(previousId));
    DALI_TEST_EQUALS(gl.GetNumGeneratedTextures(), liveTextures, TEST_LOCATION);
  }
  END_TEST;
}

int UtcDaliImageViewExplicitSizeFittingAndBuffer(void)
{
  UiTestApplication                       application;
  SizingPngFixture                        fixture;
  Dali::EncodedImageBuffer::RawBufferType bytes;
  bytes.Resize(sizeof(IMAGE_SPAN_RESOLUTION_PNG));
  std::copy(std::begin(IMAGE_SPAN_RESOLUTION_PNG), std::end(IMAGE_SPAN_RESOLUTION_PNG), bytes.Begin());
  auto              bufferUrl = Dali::Ui::ImageUrl::New(Dali::EncodedImageBuffer::New(std::move(bytes)));
  const std::string localUrl  = fixture.path.string();
  for(const auto& url : {localUrl, std::string(bufferUrl.GetUrl().CStr())})
  {
    for(auto mode : {Image::FittingMode::FILL, Image::FittingMode::FIT_KEEP_ASPECT_RATIO, Image::FittingMode::OVER_FIT_KEEP_ASPECT_RATIO})
    {
      for(bool synchronous : {false, true})
      {
        auto view = ImageView::New();
        view.SetRequestedWidth(80);
        view.SetRequestedHeight(40);
        view.SetSynchronousLoading(synchronous);
        view.SetImageLoadWithViewSizeEnabled(true);
        view.SetFittingMode(mode);
        view.SetResourceUrl(url.c_str());
        application.GetWindow().Add(view);
        if(!synchronous)
        {
          DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
        }
        // The square source covers the rectangular request without losing its aspect ratio.
        auto texture = ImageTexture(view);
        DALI_TEST_EQUALS(texture.GetWidth(), 80u, TEST_LOCATION);
        DALI_TEST_EQUALS(texture.GetHeight(), 80u, TEST_LOCATION);
        view.Arrange(LayoutRect(0, 0, 80, 40));
        DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, 80, 40));
        if(!synchronous && mode == Image::FittingMode::FIT_KEEP_ASPECT_RATIO)
        {
          DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
        }
        application.SendNotification();
        application.Render();
        texture                 = ImageTexture(view);
        const uint32_t expected = mode == Image::FittingMode::FIT_KEEP_ASPECT_RATIO ? 40u : 80u;
        DALI_TEST_EQUALS(texture.GetWidth(), expected, TEST_LOCATION);
        DALI_TEST_EQUALS(texture.GetHeight(), expected, TEST_LOCATION);
        application.GetWindow().Remove(view);
        application.SendNotification();
        application.Render();
      }
    }
  }
  END_TEST;
}

int UtcDaliImageViewInitialSizeOnEnableAndReplacement(void)
{
  UiTestApplication application;
  SizingPngFixture  fixture;
  for(bool synchronous : {false, true})
  {
    // The first scene attachment is delayed until after the size changes.
    auto view = ImageView::New();
    view.SetRequestedWidth(64);
    view.SetRequestedHeight(64);
    view.SetImageLoadWithViewSizeEnabled(true);
    view.SetSynchronousLoading(synchronous);
    view.SetResourceUrl(fixture.path.string().c_str());
    DataOf(view).EnableVisual(ImageView::Property::IMAGE, false);
    application.GetWindow().Add(view);
    view.SetRequestedWidth(40);
    view.SetRequestedHeight(40);
    DataOf(view).EnableVisual(ImageView::Property::IMAGE, true);
    if(!synchronous)
    {
      DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
    }
    auto texture = ImageTexture(view);
    DALI_TEST_EQUALS(texture.GetWidth(), 40u, TEST_LOCATION);
    DALI_TEST_EQUALS(texture.GetHeight(), 40u, TEST_LOCATION);

    // Replacing a visual on scene must also use the latest size before relayout.
    view.SetRequestedWidth(80);
    view.SetRequestedHeight(80);
    view.SetDesiredWidth(16);
    view.SetDesiredHeight(16);
    view.Measure(80, 80);
    if(!synchronous)
    {
      DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
    }
    texture = ImageTexture(view);
    DALI_TEST_EQUALS(texture.GetWidth(), 80u, TEST_LOCATION);
    DALI_TEST_EQUALS(texture.GetHeight(), 80u, TEST_LOCATION);
    application.GetWindow().Remove(view);
    application.SendNotification();
    application.Render();
  }
  END_TEST;
}

int UtcDaliImageViewImmediateAsyncSizing(void)
{
  UiTestApplication application;
  SizingPngFixture  fixture;
  auto              view = ImageView::New();
  view.SetRequestedWidth(64);
  view.SetRequestedHeight(64);
  view.SetImageLoadWithViewSizeEnabled(true);
  view.SetSynchronousLoading(false);
  view.SetLoadPolicy(Image::LoadPolicy::IMMEDIATE);
  view.SetResourceUrl(fixture.path.string().c_str());
  application.GetWindow().Add(view);
  DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
  // IMMEDIATE starts before scene attachment; retain its original request size.
  DALI_TEST_EQUALS(ImageTexture(view).GetWidth(), 192u, TEST_LOCATION);
  view.Arrange(LayoutRect(0, 0, 64, 64));
  DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, 64, 64));
  // Layout must request a new texture using the actual view size.
  DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(ImageTexture(view).GetWidth(), 64u, TEST_LOCATION);
  DALI_TEST_EQUALS(ImageTexture(view).GetHeight(), 64u, TEST_LOCATION);
  END_TEST;
}

namespace
{
int TestSynchronousImageRecovery(bool reload, bool brokenImage = true, bool viewSized = true)
{
  UiTestApplication application(CreatePlaceholderFailureConfig());
  SizingPngFixture  fixture;
  {
    std::ofstream clear(fixture.path, std::ios::binary | std::ios::trunc);
  }
  auto view = ImageView::New();
  view.SetRequestedWidth(64);
  view.SetRequestedHeight(64);
  view.SetSynchronousLoading(true);
  view.SetImageLoadWithViewSizeEnabled(viewSized);
  view.SetResourceUrl(fixture.path.string().c_str());
  Property::Map options;
  options.Insert(Ui::Integration::ImageVisual::Property::ENABLE_BROKEN_IMAGE, brokenImage);
  VisualOf(view).SetProperties(options);
  int readyCount = 0;
  view.ResourceReadySignal().Connect(&application, [&](View)
  { ++readyCount; });
  application.GetScene().Add(view);
  application.SendNotification();
  application.Render();
  DALI_TEST_EQUALS(view.GetLoadingStatus(), Ui::Visual::ResourceStatus::FAILED, TEST_LOCATION);

  for(uint32_t size : {48u, 32u, 16u})
  {
    const bool success = size != 32u;
    {
      std::ofstream stream(fixture.path, std::ios::binary | std::ios::trunc);
      if(success)
      {
        stream.write(reinterpret_cast<const char*>(IMAGE_SPAN_RESOLUTION_PNG), sizeof(IMAGE_SPAN_RESOLUTION_PNG));
      }
      DALI_TEST_CHECK(stream.good());
    }
    readyCount = 0;
    if(reload)
    {
      view.Reload();
    }
    else
    {
      const float viewSize = static_cast<float>(size);
      view.SetRequestedWidth(viewSize);
      view.SetRequestedHeight(viewSize);
      view.Arrange(LayoutRect(0, 0, viewSize, viewSize));
      DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0, 0, viewSize, viewSize));
    }
    application.SendNotification();
    application.Render();
    DALI_TEST_EQUALS(view.GetLoadingStatus(), success ? Ui::Visual::ResourceStatus::READY : Ui::Visual::ResourceStatus::FAILED, TEST_LOCATION);
    DALI_TEST_EQUALS(readyCount, 1, TEST_LOCATION);
    if(success)
    {
      const auto     texture  = ImageTexture(view);
      const uint32_t expected = viewSized ? (reload ? 64u : size) : 192u;
      DALI_TEST_EQUALS(texture.GetWidth(), expected, TEST_LOCATION);
      DALI_TEST_EQUALS(texture.GetHeight(), expected, TEST_LOCATION);
    }
    application.SendNotification();
    application.Render();
    DALI_TEST_EQUALS(readyCount, 1, TEST_LOCATION);
  }
  END_TEST;
}

int TestReloadBeforeImageSize(bool zeroSizeLayout)
{
  UiTestApplication application;
  SizingPngFixture  fixture;
  auto              factory     = Ui::Integration::VisualFactory::Get();
  auto&             factoryImpl = Ui::GetImplementation(factory);
  for(bool synchronous : {false, true})
  {
    Property::Map map;
    map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::IMAGE);
    map.Insert(Ui::Integration::ImageVisual::Property::URL, fixture.path.string().c_str());
    map.Insert(Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE, true);
    map.Insert(Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING, synchronous);
    map.Insert(Ui::Integration::ImageVisual::Property::RELEASE_POLICY, static_cast<int>(Image::ReleasePolicy::NEVER));
    Actor actor = Actor::New();
    application.GetScene().Add(actor);
    auto  other     = factoryImpl.CreateVisual(map, Ui::Integration::VisualFactory::NONE, Vector2(100, 100));
    auto& otherImpl = Ui::GetImplementation(other);
    otherImpl.SetOnScene(actor);
    if(!synchronous)
    {
      DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
    }
    const auto otherTexture = otherImpl.GetRenderer().GetTextures().GetTexture(0);
    auto       previous     = factoryImpl.CreateVisual(map, Ui::Integration::VisualFactory::NONE, Vector2(64, 84));
    auto&      previousImpl = Ui::GetImplementation(previous);
    previousImpl.SetOnScene(actor);
    if(!synchronous)
    {
      DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
    }
    const auto oldTexture = previousImpl.GetRenderer().GetTextures().GetTexture(0);
    previousImpl.SetOffScene(actor);

    // No creation-size hint or provider: Reload must reach the later display-size request.
    auto  visual = factoryImpl.CreateVisual(map, Ui::Integration::VisualFactory::NONE, Vector2::ZERO);
    auto& impl   = Ui::GetImplementation(visual);
    impl.SetOnScene(actor);
    impl.DoAction(Ui::Integration::ImageVisual::Action::RELOAD, Property::Map());
    if(!synchronous)
    {
      DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
    }
    if(zeroSizeLayout)
    {
      impl.SetTransformAndSize(Property::Map(), Vector2::ZERO, 1.0f);
    }
    impl.SetTransformAndSize(Property::Map(), Vector2(64, 84), 1.0f);
    if(!synchronous)
    {
      DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1));
    }
    auto texture = impl.GetRenderer().GetTextures().GetTexture(0);
    DALI_TEST_CHECK(texture != oldTexture);
    DALI_TEST_EQUALS(texture.GetWidth(), oldTexture.GetWidth(), TEST_LOCATION);
    DALI_TEST_EQUALS(texture.GetHeight(), oldTexture.GetHeight(), TEST_LOCATION);
    DALI_TEST_EQUALS(impl.GetResourceStatus(), Ui::Visual::ResourceStatus::READY, TEST_LOCATION);
    DALI_TEST_CHECK(otherImpl.GetRenderer().GetTextures().GetTexture(0) == otherTexture);

    // The forced policy is one-shot; ordinary resizing must reuse the other size's cache.
    impl.SetTransformAndSize(Property::Map(), Vector2(100, 100), 1.0f);
    DALI_TEST_CHECK(impl.GetRenderer().GetTextures().GetTexture(0) == otherTexture);
    impl.SetOffScene(actor);
    otherImpl.SetOffScene(actor);
    application.GetScene().Remove(actor);
  }
  END_TEST;
}
} // namespace

int UtcDaliImageViewSynchronousResizeRecovery(void)
{
  return TestSynchronousImageRecovery(false);
}

int UtcDaliImageViewSynchronousReloadRecovery(void)
{
  return TestSynchronousImageRecovery(true);
}

int UtcDaliImageViewSynchronousResizeRecoveryWithoutBrokenImage(void)
{
  return TestSynchronousImageRecovery(false, false);
}

int UtcDaliImageViewSynchronousReloadRecoveryWithoutBrokenImage(void)
{
  return TestSynchronousImageRecovery(true, false);
}

int UtcDaliImageViewSynchronousReloadRecoveryWithoutViewSize(void)
{
  return TestSynchronousImageRecovery(true, true, false);
}

int UtcDaliImageViewReloadBeforeLayout(void)
{
  return TestReloadBeforeImageSize(false);
}

int UtcDaliImageViewReloadBeforeZeroSizeLayout(void)
{
  return TestReloadBeforeImageSize(true);
}

int UtcDaliImageViewViewSizeNaturalSizeFollowsScaleP(void)
{
  UiTestApplication application;
  LayoutScaleManager::Get().SetUiScale(0.5f);

  ImageView view = ImageView::New();
  view.SetSynchronousLoading(true);
  view.SetImageLoadWithViewSizeEnabled(true);
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  application.GetWindow().Add(view);

  // Nothing arranged yet: the natural size is the 400x200 image, measured at scale 0.5.
  MeasuredSize measured = view.Measure(480.0f, 800.0f);
  DALI_TEST_EQUALS(measured.GetWidth(), 200.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(measured.GetHeight(), 100.0f, TEST_LOCATION);

  // Arranged at 200x100 pixels: the image reloads at that size, as a 200x100 texture.
  view.Arrange(LayoutRect(0.0f, 0.0f, 200.0f, 100.0f));
  DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0.0f, 0.0f, 200.0f, 100.0f));
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(200, 100), TEST_LOCATION);
  const auto texture = VisualOf(view).GetRenderer().GetTextures().GetTexture(0);
  DALI_TEST_EQUALS(texture.GetWidth(), 200u, TEST_LOCATION);
  DALI_TEST_EQUALS(texture.GetHeight(), 100u, TEST_LOCATION);

  // The natural size is that view size in natural units, and the view measures to it again.
  DALI_TEST_EQUALS(view.GetNaturalSize(), Vector3(400.0f, 200.0f, 0.0f), TEST_LOCATION);
  view.InvalidateMeasure();
  measured = view.Measure(480.0f, 800.0f);
  DALI_TEST_EQUALS(measured.GetWidth(), 200.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(measured.GetHeight(), 100.0f, TEST_LOCATION);

  // A new URL rebuilds the visual from the arranged 200x100 pixels, at the scale they were arranged at.
  view.SetResourceUrl(MakeImageViewTestUrl(5));
  measured = view.Measure(480.0f, 800.0f);
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(200, 100), TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetNaturalSize(), Vector3(400.0f, 200.0f, 0.0f), TEST_LOCATION);
  DALI_TEST_EQUALS(measured.GetWidth(), 200.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(measured.GetHeight(), 100.0f, TEST_LOCATION);

  LayoutScaleManager::Get().SetUiScale(1.0f);
  END_TEST;
}

int UtcDaliImageViewViewSizeSourceSmallerThanViewP(void)
{
  UiTestApplication application;
  LayoutScaleManager::Get().SetUiScale(2.0f);

  ImageView view = ImageView::New();
  view.SetSynchronousLoading(true);
  view.SetImageLoadWithViewSizeEnabled(true);
  view.SetResourceUrl(DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR "/view-size.png");
  application.GetWindow().Add(view);

  MeasuredSize measured = view.Measure(1000.0f, 1000.0f);
  DALI_TEST_EQUALS(measured.GetWidth(), 800.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(measured.GetHeight(), 400.0f, TEST_LOCATION);
  view.Arrange(LayoutRect(0.0f, 0.0f, 800.0f, 400.0f));
  DataOf(view).EmitLayoutFinishedSignal(LayoutRect(0.0f, 0.0f, 800.0f, 400.0f));

  // Loading never enlarges the 400x200 source: the texture is the source, already in natural units.
  DALI_TEST_EQUALS(ReportedLoadSize(view), ImageDimensions(800, 400), TEST_LOCATION);
  const auto texture = VisualOf(view).GetRenderer().GetTextures().GetTexture(0);
  DALI_TEST_EQUALS(texture.GetWidth(), 400u, TEST_LOCATION);
  DALI_TEST_EQUALS(view.GetNaturalSize(), Vector3(400.0f, 200.0f, 0.0f), TEST_LOCATION);
  view.InvalidateMeasure();
  measured = view.Measure(1000.0f, 1000.0f);
  DALI_TEST_EQUALS(measured.GetWidth(), 800.0f, TEST_LOCATION);
  DALI_TEST_EQUALS(measured.GetHeight(), 400.0f, TEST_LOCATION);

  LayoutScaleManager::Get().SetUiScale(1.0f);
  END_TEST;
}
