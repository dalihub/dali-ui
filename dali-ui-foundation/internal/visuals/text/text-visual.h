#ifndef DALI_UI_INTERNAL_TEXT_VISUAL_H
#define DALI_UI_INTERNAL_TEXT_VISUAL_H

/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd.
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
#include <dali-ui-foundation/integration-api/text/reveal-integ.h>
#include <dali/integration-api/rendering/visual-renderer.h>
#include <dali/public-api/animation/constraint.h>
#include <dali/public-api/object/base-object.h>
#include <dali/public-api/object/weak-handle.h>

#include <cstdint>
#include <utility>

// INTERNAL INCLUDES
#include <dali-ui-foundation/integration-api/text/async-text-interface.h>
#include <dali-ui-foundation/integration-api/ui-constraint-tag-ranges.h>
#include <dali-ui-foundation/internal/text/async-text/async-text-manager.h>
#include <dali-ui-foundation/internal/text/controller/text-controller.h>
#include <dali-ui-foundation/internal/text/rendering/text-typesetter.h>
#include <dali-ui-foundation/internal/text/reveal/text-reveal-blur-preparation.h>
#include <dali-ui-foundation/internal/text/text-gradient-style.h>
#include <dali-ui-foundation/internal/visuals/text/text-visual-gradient-data.h>
#include <dali-ui-foundation/internal/visuals/text/text-visual-reveal-data.h>
#include <dali-ui-foundation/internal/visuals/text/text-visual-shader-factory.h>
#include <dali-ui-foundation/internal/visuals/visual-base-impl.h>
#include <dali-ui-foundation/public-api/text/text-enumerations.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Text
{
namespace Internal
{
namespace Gradient
{
struct RenderData;
}
} //namespace Internal
} //namespace Text
namespace Internal
{
class TextVisual;
typedef IntrusivePtr<TextVisual> TextVisualPtr;

/**
 * The visual which renders text
 *
 * The following properties are optional:
 *
 * | %Property Name      | Type    |
 * |---------------------|---------|
 * | text                | STRING  |
 * | fontFamily          | STRING  |
 * | fontStyle           | STRING  |
 * | pointSize           | FLOAT   |
 * | multiLine           | BOOLEAN |
 * | horizontalAlignment | STRING  |
 * | verticalAlignment   | STRING  |
 * | textColor           | VECTOR4 |
 * | shadow              | STRING  |
 * | underline           | STRING  |
 * | outline             | STRING  |
 * | lineThrough         | STRING  |
 * | background          | STRING  |
 *
 */
class TextVisual : public Visual::Base, public TextLoadObserver
{
  friend struct TextVisualTestAccessor;

public:
  /**
   * @brief Refreshes image capture after placement or resource-ready publication.
   *
   * No text relayout, rasterization or blur target allocation is requested.
   */
  static void RefreshRevealBlurImages(Ui::Integration::Visual::Base visual);

  /**
   * @brief Create a new text visual.
   *
   * @param[in] factoryCache A pointer pointing to the VisualFactoryCache object
   * @param[in] shaderFactory The TextVisualShaderFactory object
   * @param[in] properties A Property::Map containing settings for this visual
   * @return A smart-pointer to the newly allocated visual.
   */
  static TextVisualPtr New(VisualFactoryCache& factoryCache, TextVisualShaderFactory& shaderFactory,
                           const Property::Map& properties);

  /**
   * @brief Retrieve the text's controller.
   * @param[in] visual The text visual.
   * @return The text controller
   */
  static Ui::Text::ControllerPtr GetController(Ui::Integration::Visual::Base visual)
  {
    return GetVisualObject(visual).mController;
  };

  /**
   * @brief Set the index of the animatable text color property.
   * @param[in] visual The text visual.
   * @param[in] animatablePropertyIndex The index of the animatable property
   */
  static void SetAnimatableTextColorProperty(Ui::Integration::Visual::Base visual, Property::Index animatablePropertyIndex)
  {
    GetVisualObject(visual).mAnimatableTextColorPropertyIndex = animatablePropertyIndex;
  };

  /**
   * @brief Sets the TextGradient start-offset source property index registered by the control.
   *
   * @param[in] visual The text visual.
   * @param[in] startOffsetPropertyIndex The source property index for uTextGradientStartOffset.
   */
  static void SetGradientAnimProperties(Ui::Integration::Visual::Base visual,
                                        Property::Index               startOffsetPropertyIndex)
  {
    GetVisualObject(visual).SetGradientAnimProperties(startOffsetPropertyIndex);
  };

  /**
   * @brief Sets the TextGradientOverlay start-offset source property index registered by the control.
   *
   * @param[in] visual The text visual.
   * @param[in] startOffsetPropertyIndex The source property index for uTextGradientOverlayStartOffset.
   */
  static void SetGradientOverlayAnimProperties(Ui::Integration::Visual::Base visual,
                                               Property::Index               startOffsetPropertyIndex)
  {
    GetVisualObject(visual).SetGradientOverlayAnimProperties(startOffsetPropertyIndex);
  };

  /**
   * @brief Configures finite reveal for synchronous and asynchronous Label paths.
   *
   * @param[in] visual The text visual to configure.
   * @param[in] unit The internal reveal unit, or DISABLED to remove reveal rendering.
   * @param[in] fadeDurationRatio The authored automatic sentinel or normalized fade duration.
   * @param[in] progressPropertyIndex The stable Label scene property used as progress.
   * @param[in] revision The revision used to reject stale asynchronous results.
   * @param[in] sequence The internal reveal sequence grouping.
   * @param[in] sequenceStaggerRatio The sequence stagger ratio.
   * @param[in] blurRadius The authored blur radius; zero disables blur.
   * @param[in] blurDurationRatio The common sequence-relative blur duration.
   * @param[in] blurMode The runtime blur sampling quality.
   */
  static void ConfigureTextReveal(
    Ui::Integration::Visual::Base           visual,
    Ui::Text::Internal::Reveal::Unit        unit,
    float                                   fadeDurationRatio,
    Property::Index                         progressPropertyIndex,
    uint64_t                                revision,
    Ui::Text::Internal::Reveal::Sequence    sequence             = Ui::Text::Internal::Reveal::Sequence::WHOLE_TEXT,
    float                                   sequenceStaggerRatio = 0.0f,
    float                                   blurRadius           = 0.0f,
    float                                   blurDurationRatio    = 1.0f,
    Ui::Integration::Text::Reveal::BlurMode blurMode             = Ui::Integration::Text::Reveal::BlurMode::PERFORMANCE)
  {
    GetVisualObject(visual).ConfigureTextReveal(unit,
                                                fadeDurationRatio,
                                                progressPropertyIndex,
                                                revision,
                                                sequence,
                                                sequenceStaggerRatio,
                                                blurRadius,
                                                blurDurationRatio,
                                                blurMode);
  }

  /**
   * @brief Set the flag to trigger the textures to be initialized and renderer to be added to the control.
   * @param[in] visual The text visual.
   */
  static void EnableRendererUpdate(Ui::Integration::Visual::Base visual)
  {
    GetVisualObject(visual).mRendererUpdateNeeded = true;
  };

  /**
   * @brief Set the text to be always rendered
   * @param[in] visual The text visual.
   * @param[in] requireRender Whether to text always rendered.
   */
  static void SetRequireRender(Ui::Integration::Visual::Base visual, bool requireRender)
  {
    GetVisualObject(visual).SetRequireRender(requireRender);
  };

  /**
   * @brief Instantly updates the renderer
   * @param[in] visual The text visual.
   */
  static void UpdateRenderer(Ui::Integration::Visual::Base visual)
  {
    GetVisualObject(visual).UpdateRenderer();
  };

  /**
   * @brief Instantly updates the async renderer
   * @param[in] visual The text visual.
   * @param[in,out] parameters The async text parameters. Existing request adjustments
   * remain visible to the caller.
   * @return true if the async text render request was successful, false otherwise.
   */
  static bool UpdateAsyncRenderer(Ui::Integration::Visual::Base visual, Ui::Text::AsyncTextParameters& parameters)
  {
    return GetVisualObject(visual).UpdateAsyncRenderer(parameters);
  };

  /**
   * @brief Instantly updates the async renderer and consumes the parameters.
   * @param[in] visual The text visual.
   * @param[in] parameters The async text parameters. Valid only for destruction or reassignment after this call.
   * @return true if the async text render request was successful, false otherwise.
   */
  static bool UpdateAsyncRendererOwned(Ui::Integration::Visual::Base visual, Ui::Text::AsyncTextParameters&& parameters)
  {
    return GetVisualObject(visual).UpdateAsyncRendererOwned(std::move(parameters));
  };

  /**
   * @brief Checks whether an async render task is awaiting completion.
   *
   * @param[in] visual The text visual.
   * @return True if an async render task is pending, false otherwise.
   */
  static bool IsAsyncRenderPending(Ui::Integration::Visual::Base visual)
  {
    return GetVisualObject(visual).mIsTextLoadingTaskRunning;
  }

  /**
   * @brief Cancels pending async render publication without changing the current renderer.
   *
   * Does not cancel natural-size or height-for-width requests.
   * The owner is responsible for requesting a replacement render when needed.
   *
   * @param[in] visual The text visual.
   */
  static void CancelAsyncRender(Ui::Integration::Visual::Base visual);

  /**
   * @brief Cancels render and measurement requests while retaining the published renderer.
   */
  static void CancelAsyncRequests(Ui::Integration::Visual::Base visual);

  /**
   * @brief Instantly requests the async size computation.
   * @param[in] visual The text visual.
   * @param[in] parameters The async text parameters.
   */
  static void RequestAsyncSizeComputation(Ui::Integration::Visual::Base visual, Ui::Text::AsyncTextParameters& parameters)
  {
    GetVisualObject(visual).RequestAsyncSizeComputation(parameters);
  };

  /**
   * @brief Instantly requests async size computation and consumes the parameters.
   * @param[in] visual The text visual.
   * @param[in] parameters The async text parameters. Valid only for destruction or reassignment after this call.
   */
  static void RequestAsyncSizeComputationOwned(Ui::Integration::Visual::Base visual, Ui::Text::AsyncTextParameters&& parameters)
  {
    GetVisualObject(visual).RequestAsyncSizeComputationOwned(std::move(parameters));
  };

  /**
   * @brief Set the control's async text interface.
   * @param[in] visual The text visual.
   * @param[in] asyncTextInterface The async text interface.
   */
  static void SetAsyncTextInterface(Ui::Integration::Visual::Base visual, Ui::Integration::Text::AsyncTextInterface* asyncTextInterface)
  {
    GetVisualObject(visual).SetAsyncTextInterface(asyncTextInterface);
  };

  /**
   * @brief Set the visual constraints need to be applied always or not.
   * @param[in] visual The text visual.
   * @param[in] applyAlways True if constraint need to be applied always. False if we need once only.
   * @param[in] notifyToConstraint True to update existing constraints even if the state did not change.
   */
  static void SetConstraintApplyAlways(Ui::Integration::Visual::Base visual, bool applyAlways, bool notifyToConstraint = false)
  {
    GetVisualObject(visual).SetConstraintApplyAlways(applyAlways, notifyToConstraint);
  };

  /**
   * @brief Sets whether TextGradient animation constraints should be applied every frame.
   *
   * @param[in] visual The text visual.
   * @param[in] applyAlways True to use APPLY_ALWAYS, false to use APPLY_ONCE.
   * @param[in] notifyToConstraint True to update existing constraints even if the state did not change.
   */
  static void SetGradientAnimApplyAlways(Ui::Integration::Visual::Base visual, bool applyAlways, bool notifyToConstraint = false)
  {
    GetVisualObject(visual).SetGradientAnimApplyAlways(applyAlways, notifyToConstraint);
  };

  /**
   * @brief Sets whether TextGradientOverlay animation constraints should be applied every frame.
   *
   * @param[in] visual The text visual.
   * @param[in] applyAlways True to use APPLY_ALWAYS, false to use APPLY_ONCE.
   * @param[in] notifyToConstraint True to update existing constraints even if the state did not change.
   */
  static void SetGradientOverlayAnimApplyAlways(Ui::Integration::Visual::Base visual, bool applyAlways, bool notifyToConstraint = false)
  {
    GetVisualObject(visual).SetGradientOverlayAnimApplyAlways(applyAlways, notifyToConstraint);
  };

  /**
   * @brief Checks whether current styles or the last async render use logical UI coordinates.
   *
   * @param[in] visual The text visual owning the prepared style snapshots.
   * @return True if a current global, overlay, span or last async request uses USER_SPACE.
   */
  static bool UsesUserSpaceGradient(const Ui::Integration::Visual::Base& visual)
  {
    const auto& visualObject = GetVisualObject(visual);
    return visualObject.mAsyncRenderUsesUserSpaceGradient || visualObject.UsesUserSpaceGradient();
  }

  /**
   * @brief Store the TextGradient style snapshot for a future gradient-enabled render path.
   * @param[in] visual The text visual.
   * @param[in] style The TextGradient style snapshot.
   */
  static void SetTextGradientStyle(Ui::Integration::Visual::Base visual, const Ui::Text::Internal::Gradient::Style& style)
  {
    GetVisualObject(visual).SetTextGradientStyle(style);
  };

  /**
   * @brief Store the TextGradient bounds mode used by Label rendering.
   * @param[in] visual The text visual.
   * @param[in] mode The TextGradient bounds mode.
   */
  static void SetTextGradientBoundsMode(Ui::Integration::Visual::Base visual, Ui::Text::GradientBoundsMode mode)
  {
    GetVisualObject(visual).SetTextGradientBoundsMode(mode);
  };

  /**
   * @brief Store the TextGradientOverlay style snapshot used by Label rendering.
   * @param[in] visual The text visual.
   * @param[in] style The TextGradientOverlay style snapshot.
   */
  static void SetTextGradientOverlayStyle(Ui::Integration::Visual::Base visual, const Ui::Text::Internal::Gradient::Style& style)
  {
    GetVisualObject(visual).SetTextGradientOverlayStyle(style);
  };

  /**
   * @brief Store the TextGradientOverlay bounds mode used by Label rendering.
   * @param[in] visual The text visual.
   * @param[in] mode The TextGradientOverlay bounds mode.
   */
  static void SetTextGradientOverlayBoundsMode(Ui::Integration::Visual::Base visual, Ui::Text::GradientBoundsMode mode)
  {
    GetVisualObject(visual).SetTextGradientOverlayBoundsMode(mode);
  };

  /**
   * @brief Store the TextGradientOverlay mode used by Label rendering.
   * @param[in] visual The text visual.
   * @param[in] mode The TextGradientOverlay mode.
   */
  static void SetTextGradientOverlayMode(Ui::Integration::Visual::Base visual, Ui::Text::GradientOverlayMode mode)
  {
    GetVisualObject(visual).SetTextGradientOverlayMode(mode);
  };

  /**
   * @brief Calculates VIEW_BOUND gradient bounds in a caller-supplied coordinate space.
   *
   * @param[in] visual The text visual.
   * @param[in] coordinateSize The coordinate space size used by the target shader.
   * @return Bounds that map the Label view into the target coordinate space.
   */
  static Vector4 CalculateGradientViewBounds(Ui::Integration::Visual::Base visual, const Vector2& coordinateSize);

  /**
   * @brief Returns the coordinate size used for VIEW_BOUND gradient mapping.
   *
   * @param[in] visual The text visual.
   * @return The visual size in Label coordinates after transform constraints.
   */
  static Vector2 GetGradientViewCoordinateSize(Ui::Integration::Visual::Base visual);

  /**
   * @brief Binds the solid background to the current renderer's cutout uniform.
   *
   * The binding retains its source until removal and bakes evaluated colors so
   * partial update detects transitions to transparent. Repeated calls for the
   * same source reuse the binding, including during pending async publication.
   *
   * @param[in] visual The text visual whose current renderer receives the color.
   * @param[in] background The background visual, or an empty handle to clear it.
   */
  static void SetCutoutBackground(Ui::Integration::Visual::Base visual, Ui::Integration::Visual::Base background);

  /**
   * @brief Synchronizes the owner's background with the published cutout renderer.
   * @param[in] visual The text visual.
   * @param[in] owner The view, including an off-scene Label.
   */
  static void UpdateCutoutBackgroundVisibility(Ui::Integration::Visual::Base& visual, Ui::View owner)
  {
    GetVisualObject(visual).UpdateCutoutBackgroundVisibility(owner);
  }

  /**
   * @brief Checks whether the published renderer uses shader cutout.
   * @param[in] visual The text visual to inspect.
   * @return True if the current renderer consumes cropped cutout planes.
   */
  static bool HasCutoutRenderer(const Ui::Integration::Visual::Base& visual)
  {
    return GetVisualObject(visual).mIsCutoutRenderer;
  }

  /**
   * @brief Resolves the requested cutout mode for the current features and owner background.
   * @param[in] visual The text visual to inspect.
   * @return True if the next render can use shader cutout; independent of the published result.
   */
  static bool IsCutoutRenderingEnabled(const Ui::Integration::Visual::Base& visual)
  {
    return GetVisualObject(visual).IsCutoutRenderingEnabled();
  }

  /**
   * @brief Checks whether cutout text color can change without rasterization.
   * @param[in] visual The text visual to inspect.
   * @return True if the current payload can be reused and no render task is pending.
   */
  static bool CanUpdateCutoutTextColor(Ui::Integration::Visual::Base visual);

  /**
   * @brief Render marquee text PixelData with the TextVisual-owned Typesetter.
   *
   * This is for Label's sync marquee preparation only. It reuses TextVisual's
   * Typesetter without exposing it outside TextVisual.
   *
   * @param[in] visual The text visual.
   * @param[in] size The marquee texture size.
   * @param[in] textDirection The direction of the text.
   * @param[in] behaviour The behaviour of how to render the text.
   * @param[in] ignoreHorizontalAlignment Whether to ignore horizontal alignment.
   * @param[in] pixelFormat The pixel format of the rendered PixelData.
   * @param[in] originSize The origin size for calculating vertical alignment.
   * @param[in] marqueeStartAnchor Retained source anchor to resolve in the rendered texture.
   * @param[out] marqueeTextureAnchor Optional resolved texture-space anchor.
   * @return A pixel data with the requested marquee text content rendered.
   */
  static PixelData RenderMarqueeText(Ui::Integration::Visual::Base         visual,
                                     const Vector2&                        size,
                                     Ui::Text::Direction                   textDirection,
                                     Ui::Text::Typesetter::RenderBehaviour behaviour,
                                     bool                                  ignoreHorizontalAlignment,
                                     Pixel::Format                         pixelFormat,
                                     const Vector2&                        originSize,
                                     const Ui::Text::MarqueeStartAnchor&   marqueeStartAnchor,
                                     Ui::Text::MarqueeTextureAnchor*       marqueeTextureAnchor = nullptr);

  /**
   * @brief Render preserved-color marquee PixelData with the TextVisual-owned Typesetter.
   */
  static PixelData RenderMarqueeTextGradientPreserved(Ui::Integration::Visual::Base visual,
                                                      const Vector2&                size,
                                                      Ui::Text::Direction           textDirection,
                                                      bool                          ignoreHorizontalAlignment,
                                                      Pixel::Format                 pixelFormat,
                                                      const Vector2&                originSize);

  /**
   * @brief Render TextGradient mask marquee PixelData with the TextVisual-owned Typesetter.
   */
  static PixelData RenderMarqueeTextGradientMask(Ui::Integration::Visual::Base visual,
                                                 const Vector2&                size,
                                                 Ui::Text::Direction           textDirection,
                                                 bool                          ignoreHorizontalAlignment,
                                                 Pixel::Format                 pixelFormat,
                                                 const Vector2&                originSize);

  /**
   * @brief Checks whether marquee foreground rendering uses the default text color.
   *
   * @param[in] visual The text visual.
   * @param[in] alphaChanged Whether TextColor alpha changed.
   * @return True if the marquee raster may depend on the changed text color.
   */
  static bool UsesDefaultMarqueeTextColor(Ui::Integration::Visual::Base visual, bool alphaChanged)
  {
    auto& textVisual = GetVisualObject(visual);
    return textVisual.UsesDefaultMarqueeTextColor(textVisual.mTextShaderFeatureCache.IsEnabledEmoji(), alphaChanged);
  }

  /**
   * @brief Retrieve the stored TextGradient mask PixelData for internal rendering/tests.
   * @param[in] visual The text visual.
   * @return The stored TextGradient mask PixelData.
   */
  static PixelData GetTextGradientMaskPixelData(Ui::Integration::Visual::Base visual)
  {
    return GetVisualObject(visual).GetTextGradientMaskPixelData();
  };

public: // from Visual::Base
  /**
   * @copydoc Visual::Base::GetHeightForWidth()
   */
  float GetHeightForWidth(float width) override;

  /**
   * @copydoc Visual::Base::GetNaturalSize()
   */
  void GetNaturalSize(Vector2& naturalSize) override;

  /**
   * @copydoc Visual::Base::CreatePropertyMap()
   */
  void DoCreatePropertyMap(Property::Map& map) const override;

  /**
   * @copydoc Visual::Base::CreateInstancePropertyMap
   */
  void DoCreateInstancePropertyMap(Property::Map& map) const override;

  /**
   * @copydoc Visual::Base::SetFittingMode
   */
  void SetFittingMode(Ui::Image::FittingMode fittingMode) override;

  /**
   * @copydoc Visual::Base::OnApplyFittingMode
   */
  void OnApplyFittingMode(const Vector2& controlSize, const Insets& padding, float effectiveScale) override;

protected:
  /**
   * @brief Constructor.
   *
   * @param[in] factoryCache The VisualFactoryCache object
   * @param[in] shaderFactory The TextVisualShaderFactory object
   */
  TextVisual(VisualFactoryCache& factoryCache, TextVisualShaderFactory& shaderFactory);

  /**
   * @brief A reference counted object may only be deleted by calling Unreference().
   */
  virtual ~TextVisual();

  /**
   * @copydoc Visual::Base::OnInitialize
   */
  void OnInitialize() override;

  // from Visual::Base

  /**
   * @copydoc Visual::Base::DoSetProperties()
   */
  void DoSetProperties(const Property::Map& propertyMap) override;

  /**
   * @copydoc Visual::Base::DoSetOnScene()
   */
  void DoSetOnScene(Actor& actor) override;

  /**
   * @copydoc Visual::Base::DoSetOffScene()
   */
  void DoSetOffScene(Actor& actor) override;

  /**
   * @copydoc Visual::Base::OnSetTransform
   */
  void OnSetTransform() override;

private:
  struct TilingInfo
  {
    PixelData textPixelData;
    PixelData stylePixelData;
    PixelData overlayStylePixelData;
    PixelData maskPixelData;
    PixelData revealPixelData;
    int32_t   width;
    int32_t   height;
    uint32_t  offsetHeight;

    TilingInfo(int32_t initWidth, int32_t initHeight)
    : textPixelData(),
      stylePixelData(),
      overlayStylePixelData(),
      maskPixelData(),
      revealPixelData(),
      width(initWidth),
      height(initHeight),
      offsetHeight(0u)
    {
    }

    ~TilingInfo()
    {
    }
  };

  /**
   * @brief Set the individual property to the given value.
   *
   * @param[in] index The index key used to reference this value within the initial property map.
   *
   * @param[in] propertyValue The value to set.
   */
  void DoSetProperty(Dali::Property::Index index, const Dali::Property::Value& propertyValue);

  /**
   * @brief Updates the effective line height based on the current LineHeightMode.
   */
  void UpdateLineHeight();

  /**
   * @brief Updates the text's renderer.
   */
  void UpdateRenderer();

  /**
   * @brief Updates the text's async renderer.
   * @param[in,out] parameters The async text parameters.
   * @return true if the async text render request was successful, false otherwise.
   */
  bool UpdateAsyncRenderer(Ui::Text::AsyncTextParameters& parameters);

  /**
   * @brief Updates the text's async renderer and consumes the parameters.
   *
   * @param[in] parameters The async text parameters.
   * @return true if the async text render request was successful, false otherwise.
   */
  bool UpdateAsyncRendererOwned(Ui::Text::AsyncTextParameters&& parameters);

  /**
   * @brief Prepares an async renderer request.
   *
   * @param[in] control The control that owns the renderer.
   * @param[in,out] parameters The async text parameters to prepare.
   * @return true if the request should be submitted, false otherwise.
   */
  bool PrepareAsyncRendererRequest(Actor& control, Ui::Text::AsyncTextParameters& parameters);

  /**
   * @brief Requests the async size computation.
   * @param[in] parameters The async text parameters.
   */
  void RequestAsyncSizeComputation(Ui::Text::AsyncTextParameters& parameters);

  /**
   * @brief Requests async size computation and consumes the parameters.
   *
   * @param[in] parameters The async text parameters.
   */
  void RequestAsyncSizeComputationOwned(Ui::Text::AsyncTextParameters&& parameters);

  /**
   * @brief Prepares an async size computation request.
   *
   * @param[in] parameters The async text parameters to prepare.
   * @return true if the request should be submitted, false otherwise.
   */
  bool PrepareAsyncSizeComputationRequest(Ui::Text::AsyncTextParameters& parameters);

  /**
   * @brief Stores an async size computation task ID.
   *
   * @param[in] requestType The request type used to select the task ID member.
   * @param[in] taskId The task ID to store.
   */
  void StoreAsyncSizeTaskId(Ui::Integration::Text::Async::RequestType requestType, uint32_t taskId);

  /**
   * @brief Set the control's async text interface.
   * @param[in] asyncTextInterface The async text interface.
   */
  void SetAsyncTextInterface(Ui::Integration::Text::AsyncTextInterface* asyncTextInterface);

  void SetTextGradientStyle(const Ui::Text::Internal::Gradient::Style& style);

  void SetTextGradientBoundsMode(Ui::Text::GradientBoundsMode mode);

  void SetTextGradientOverlayStyle(const Ui::Text::Internal::Gradient::Style& style);

  void SetTextGradientOverlayBoundsMode(Ui::Text::GradientBoundsMode mode);

  void SetTextGradientOverlayMode(Ui::Text::GradientOverlayMode mode);

  PixelData GetTextGradientMaskPixelData() const;

  /**
   * @brief Checks whether current marquee foreground sources use TextColor.
   *
   * @param[in] containsColorGlyph Whether the published or incoming raster contains color glyphs.
   * @param[in] alphaChanged Whether TextColor alpha changed.
   * @return True if default-color source characters can reach the marquee texture.
   */
  bool UsesDefaultMarqueeTextColor(bool containsColorGlyph, bool alphaChanged) const;

  /**
   * @brief Sets the TextGradient start-offset source property index registered by the control.
   */
  void SetGradientAnimProperties(Property::Index startOffsetPropertyIndex);

  /**
   * @brief Sets the TextGradientOverlay start-offset source property index registered by the control.
   */
  void SetGradientOverlayAnimProperties(Property::Index startOffsetPropertyIndex);

  /**
   * @brief Set the visual constraints need to be applied always or not.
   * @param[in] applyAlways True if constraint need to be applied always. False if we need once only.
   * @param[in] notifyToConstraint True to update existing constraints even if the state did not change.
   */
  void SetConstraintApplyAlways(bool applyAlways, bool notifyToConstraint);

  /**
   * @brief Sets whether TextGradient animation constraints should be applied every frame.
   *
   * @param[in] applyAlways True to use APPLY_ALWAYS, false to use APPLY_ONCE.
   * @param[in] notifyToConstraint True to update existing constraints even if the state did not change.
   */
  void SetGradientAnimApplyAlways(bool applyAlways, bool notifyToConstraint);

  /**
   * @brief Sets whether TextGradientOverlay animation constraints should be applied every frame.
   *
   * @param[in] applyAlways True to use APPLY_ALWAYS, false to use APPLY_ONCE.
   * @param[in] notifyToConstraint True to update existing constraints even if the state did not change.
   */
  void SetGradientOverlayAnimApplyAlways(bool applyAlways, bool notifyToConstraint);

  /**
   * @brief Removes TextGradient animation constraints.
   */
  void RemoveGradientAnimConstraints();

  /**
   * @brief Removes TextGradientOverlay animation constraints.
   */
  void RemoveGradientOverlayAnimConstraints();

  /**
   * @brief Rebinds TextGradient animation constraints to the current renderer uniforms.
   */
  void RebindGradientAnimConstraints();

  /**
   * @brief Rebinds TextGradientOverlay animation constraints to the current renderer uniforms.
   */
  void RebindGradientOverlayAnimConstraints();

  /**
   * @brief Binds TextGradient animation constraints to registered renderer uniform properties.
   */
  void BindGradientAnimConstraints(VisualRenderer& renderer,
                                   Property::Index startOffsetIndex);

  /**
   * @brief Binds TextGradientOverlay animation constraints to registered renderer uniform properties.
   */
  void BindGradientOverlayAnimConstraints(VisualRenderer& renderer,
                                          Property::Index startOffsetIndex);

  /**
   * @brief Applies reveal configuration to this visual.
   *
   * A changed configuration invalidates renderer output but retains the
   * caller-owned progress property. DISABLED removes active renderer
   * constraints immediately.
   *
   * @param[in] unit The reveal unit, or DISABLED.
   * @param[in] fadeDurationRatio The authored automatic sentinel or normalized fade duration.
   * @param[in] progressPropertyIndex The Label scene progress property index.
   * @param[in] revision The current reveal configuration revision.
   * @param[in] sequence The internal reveal sequence grouping.
   * @param[in] sequenceStaggerRatio The sequence stagger ratio.
   * @param[in] blurRadius The authored blur radius; zero disables blur.
   * @param[in] blurDurationRatio The common sequence-relative blur duration.
   * @param[in] blurMode The runtime blur sampling quality.
   */
  void ConfigureTextReveal(Ui::Text::Internal::Reveal::Unit        unit,
                           float                                   fadeDurationRatio,
                           Property::Index                         progressPropertyIndex,
                           uint64_t                                revision,
                           Ui::Text::Internal::Reveal::Sequence    sequence             = Ui::Text::Internal::Reveal::Sequence::WHOLE_TEXT,
                           float                                   sequenceStaggerRatio = 0.0f,
                           float                                   blurRadius           = 0.0f,
                           float                                   blurDurationRatio    = 1.0f,
                           Ui::Integration::Text::Reveal::BlurMode blurMode             = Ui::Integration::Text::Reveal::BlurMode::PERFORMANCE);

  /**
   * @brief Removes all constraints that bind reveal progress to renderers.
   */
  void RemoveTextRevealConstraints();

  /**
   * @brief Binds the stable Label reveal progress property to a renderer.
   *
   * The renderer receives the current fade duration and an APPLY_ALWAYS
   * constraint for progress.
   *
   * @param[in] renderer The renderer receiving reveal uniforms.
   */
  void BindTextRevealConstraint(VisualRenderer& renderer);

  /**
   * @brief Builds the source-glyph reveal plan for the synchronous visual path.
   *
   * CHARACTER avoids segmentation. WORD lazily creates a Segmentation::New()
   * instance owned by this visual instead of using SingletonService.
   *
   * @return The plan indexed by source glyph before final elision projection.
   */
  Ui::Text::Internal::Reveal::Plan BuildTextRevealSourcePlan(bool includeImageReplacements = false);

  /**
   * @brief Builds a final shared plan and extracts atomic ImageSpan timing.
   *
   * An incomplete replacement projection falls back to the established
   * text-only plan so metadata never contains an unpublished timing gap.
   */
  Ui::Text::Internal::Reveal::Plan BuildFinalTextRevealPlan(
    Vector<Ui::Text::ReplacementRevealTiming>& replacementTimings,
    uint64_t&                                  replacementSourceRevision);

  /**
   * @brief Publishes or clears ImageSpan Reveal constraints on the owner.
   */
  void PublishReplacementRevealTimings(const Vector<Ui::Text::ReplacementRevealTiming>& timings,
                                       uint64_t                                         sourceRevision);

  /**
   * @brief Uploads an accepted CPU result without consulting a layout model.
   *
   * All required planes are checked before ordinary metadata is replaced.
   * This boundary is shared by synchronous and asynchronous publication.
   */
  bool PublishPreparedRevealBlur(Actor actor, const PreparedRevealBlur& prepared, uint64_t sourceRevision,
                                 const Vector<Ui::Text::ReplacementRevealTiming>& ordinaryTimings);

  /**
   * @brief Removes the text's renderer.
   */
  void RemoveRenderer(Actor& actor, bool removeDefaultRenderer);

  /**
   * @brief Uploads pixel data to a new texture and adds it to the texture set.
   * @param[in,out] textureSet The texture set to receive the texture.
   * @param[in] data The pixel data to upload, retained by the caller.
   * @param[in] sampler The sampler.
   * @param[in] textureSetIndex The Index of TextureSet.
   */
  void AddTexture(TextureSet& textureSet, const PixelData& data, Sampler& sampler, unsigned int textureSetIndex);

  /**
   * @brief Create a texture in textureSet and add it.
   * @param[in] textureSet The textureSet to which the texture will be added.
   * @param[in] tilingInfo The tiling infomation to be uploaded to texture.
   * @param[in] data The PixelData to be uploaded to texture.
   * @param[in] sampler The sampler.
   * @param[in] textureSetIndex The Index of TextureSet.
   */
  void AddTilingTexture(TextureSet& textureSet, TilingInfo& tilingInfo, PixelData& data, Sampler& sampler,
                        unsigned int textureSetIndex);

  /**
   * @brief Prepares a height tile's textures and crops the full visual transform to its raster range.
   *
   * @param[in] info The full raster planes and the tile's size and vertical offset in pixels.
   * @param[in] renderer The primary renderer or the additional tile renderer to populate.
   * @param[in] sampler The sampler used for the tile's raster textures.
   * @return True if the tile was appended to the current rendering, or false if a synchronous
   *         property callback retired or replaced that rendering.
   */
  bool CreateTextureSet(TilingInfo& info, VisualRenderer& renderer, Sampler& sampler);

  /**
   * Prepare a cached cutout shader; return false if shader creation retired this publication.
   */
  bool PrepareCutoutShader(const Actor& control, bool coloredGlyphs, bool overlay);

  /**
   * Create renderer of the text for rendering.
   * @param[in] actor The actor.
   * @param[in] size The texture size.
   * @param[in] hasMultipleTextColors Whether the text contains multiple colors.
   * @param[in] containsColorGlyph Whether the text contains color glyph.
   * @param[in] styleEnabled Whether the legacy renderer should use the style feature.
   * @param[in] styleTextureEnabled Whether style texture plane generation is required.
   * @param[in] styleBlocksTextGradient Whether the current style state blocks TextGradient composition.
   * @param[in] isOverlayStyle Whether the style needs to overlay on the text (e.g. strikethrough, underline, etc.).
   * @param[in] embossEnabled Whether the style contains emboss.
   * @param[in] cutoutEnabled Effective cutout mode resolved for the current layout.
   */
  void AddRenderer(Actor& actor, const Vector2& size, bool hasMultipleTextColors, bool containsColorGlyph,
                   bool styleEnabled, bool styleTextureEnabled, bool styleBlocksTextGradient, bool isOverlayStyle,
                   bool embossEnabled, bool cutoutEnabled);

  /**
   * @brief Whether simple TextGradient shader composition is supported for the current render.
   */
  bool IsTextGradientCompositionSupported(const Vector2& size, bool hasMultipleTextColors, bool containsColorGlyph,
                                          bool styleBlocksTextGradient, bool isOverlayStyle, bool embossEnabled,
                                          bool isHeightTiling, bool isMarqueeEnabled, bool isCutoutEnabled) const;

  /**
   * @brief Whether mixed TextGradient shader composition is supported for the current render.
   */
  bool IsTextGradientMixedCompositionSupported(const Vector2& size, bool hasMultipleTextColors, bool containsColorGlyph,
                                               bool styleBlocksTextGradient, bool styleTextureEnabled,
                                               bool isOverlayStyle, bool embossEnabled,
                                               bool isMarqueeEnabled, bool isCutoutEnabled) const;

  /**
   * @brief Whether TextGradientOverlay shader composition is supported for the current render.
   */
  bool IsTextGradientOverlayCompositionSupported(const Vector2& size,
                                                 bool isMarqueeEnabled, bool isCutoutEnabled) const;

  /**
   * @brief Calculates CONTENT_BOUND gradient bounds inside the text texture.
   */
  Vector4 CalculateGradientContentBounds(const Vector2& textureSize) const;

  /**
   * @brief Resolves the active TextGradient bounds mode for the texture.
   */
  Vector4 ResolveTextGradientBounds(const Vector2& textureSize, const Vector4& contentBounds) const;

  /**
   * @brief Resolves the active TextGradientOverlay bounds mode for the texture.
   */
  Vector4 ResolveTextGradientOverlayBounds(const Vector2& textureSize, const Vector4& contentBounds) const;

  /**
   * @brief Checks prepared gradient units without copying authored stop arrays.
   * @return True when gradient geometry depends on the owning View's UI scale.
   */
  bool UsesUserSpaceGradient() const;

  /**
   * @brief Register TextGradient uniforms on a gradient-enabled renderer.
   *
   * @param[in] renderer The renderer receiving the gradient uniforms.
   * @param[in] textureSize The displayed texture size, before world transforms.
   * @param[in] textBounds The selected normalized bounds.
   * @param[in] uiScale The owner scale, or the scale captured by the async request.
   */
  void ApplyTextGradientUniforms(VisualRenderer& renderer, const Vector2& textureSize, const Vector4& textBounds, float uiScale);

  /**
   * @brief Register TextGradientOverlay uniforms on an overlay-enabled renderer.
   *
   * @param[in] renderer The renderer receiving the gradient uniforms.
   * @param[in] textureSize The displayed texture size, before world transforms.
   * @param[in] textBounds The selected normalized bounds.
   * @param[in] uiScale The owner scale, or the scale captured by the async request.
   */
  void ApplyTextGradientOverlayUniforms(VisualRenderer& renderer, const Vector2& textureSize, const Vector4& textBounds, float uiScale);

  /**
   * @brief Prepares full-text gradient geometry and binds it to the height tiles.
   *
   * @param[in] textureSize The full-text layout size in UI-scaled local coordinates, before world transforms.
   * @param[in] contentBounds The text content bounds normalized to textureSize.
   * @param[in] uiScale The owning View's effective UI scale, or the scale captured by the async request.
   * @return True if the rendering remains current, or false if a property callback retired or replaced it.
   */
  bool ApplyTiledGradientUniforms(const Vector2& textureSize, const Vector4& contentBounds, float uiScale);

  /**
   * @brief Distributes resolved gradient uniforms and constraints across height tiles.
   *
   * Cached bounds remain in full-text coordinates; sampling bounds use each
   * tile's actual texture height. Property callbacks may replace the rendering.
   *
   * @param[in] renderData The resolved full-text geometry and sampling bounds.
   * @param[in] overlay True for the overlay gradient; false for the base gradient.
   * @return True if the rendering remains current, or false if a property callback retired or replaced it.
   */
  bool ApplyGradientTiling(const Ui::Text::Internal::Gradient::RenderData& renderData, bool overlay);

  /**
   * @brief Uploads a validated cutout snapshot for the already selected shader.
   * @param[in] data Cropped planes and their full-control raster coordinates.
   * @return The textures for the current renderer; no additional renderer is created.
   */
  TextureSet GetCutoutTexture(const Ui::Text::CutoutRenderData& data);

  /**
   * @brief Resolves the requested cutout mode for the current features and owner background.
   * @return True if the next render can use shader cutout; independent of the published result.
   */
  bool IsCutoutRenderingEnabled() const;

  /**
   * @brief Rasterizes text using the cached shader features.
   * @param[in] size The full raster size, including cutout padding.
   * @param[in] gradientContext Borrowed USER_SPACE raster coordinates, or nullptr.
   * @param[in] cutoutEnabled Current eligibility resolved after shader creation callbacks.
   * @return Cropped cutout textures, or ordinary text textures.
   */
  TextureSet GetTextTexture(const Vector2& size, const Ui::Text::GradientRasterContext* gradientContext, bool cutoutEnabled);

  /**
   * Get the text rendering shader.
   * @param[in] factoryCache A pointer pointing to the VisualFactoryCache object
   * @param[in] featureBuilder Collection of current text shader's features. It will be cached as text visual.
   */
  Shader GetTextShader(VisualFactoryCache& factoryCache, TextVisualShaderFeature::FeatureBuilder& featureBuilder);

  /**
   * @brief Set the text to be always rendered
   * @param[in] requireRender Whether to text always rendered.
   */
  void SetRequireRender(bool requireRender);

  /**
   * @brief Retrieve the TextVisual object.
   * @param[in] visual A handle to the TextVisual
   * @return The TextVisual object
   */
  static TextVisual& GetVisualObject(Ui::Integration::Visual::Base& visual)
  {
    return static_cast<TextVisual&>(Ui::GetImplementation(visual).GetVisualObject());
  };

  /**
   * @brief Retrieve the TextVisual object.
   * @param[in] visual A handle to the TextVisual
   * @return The TextVisual object
   */
  static const TextVisual& GetVisualObject(const Ui::Integration::Visual::Base& visual)
  {
    return static_cast<const TextVisual&>(Ui::GetImplementation(visual).GetVisualObject());
  };

  /**
   * @copydoc TextLoadObserver::LoadComplete
   *
   * Called when the TextLoadingTask's work is complete.
   *
   * @param[in] success True if the load was successful, false otherwise.
   * @param[in] textInformation The text information including render info and parameters.
   */
  void LoadComplete(bool success, const TextInformation& textInformation) override;

private:
  // +26/+27 are TextScroller gradient tags; +28 is the Text::AtlasRenderer gradient tag.
  static constexpr uint32_t TEXT_VISUAL_CUTOUT_BACKGROUND_CONSTRAINT_TAG = Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 29u;

  typedef std::vector<VisualRenderer> RendererContainer;
  typedef std::vector<Constraint>     ConstraintContainer;

  /**
   * @brief Returns the optional background binding in the first slot.
   *
   * The default color handle is the common fast path. A color source set after
   * scene attachment can create tiled colors without that default, so identify
   * other first entries by tag rather than assuming they are the background.
   * @return The background constraint, or an empty handle when no binding exists.
   */
  Constraint GetCutoutBackgroundConstraint() const
  {
    return !mColorConstraintList.empty() && mColorConstraintList.front() != mColorConstraint &&
               mColorConstraintList.front().GetTag() == TEXT_VISUAL_CUTOUT_BACKGROUND_CONSTRAINT_TAG
             ? mColorConstraintList.front()
             : Constraint{};
  }

  void SetCutoutBackground(Ui::Integration::Visual::Base background);

  void UpdateCutoutBackgroundVisibility(Ui::View owner);

private:
  Ui::Text::ControllerPtr                    mController;         ///< The text's controller.
  Ui::Text::TypesetterPtr                    mTypesetter;         ///< The text's typesetter.
  Ui::Integration::Text::AsyncTextInterface* mAsyncTextInterface; ///< The text's async interface.
  TextVisualGradientDataPtr                  mGradientData;       ///< Lazily allocated TextGradient rendering state.
  TextVisualRevealDataPtr                    mRevealData;         ///< Lazily allocated TextReveal rendering state.

  TextVisualShaderFactory&                mTextVisualShaderFactory; ///< The shader factory for text visual.
  TextVisualShaderFeature::FeatureBuilder mTextShaderFeatureCache;  ///< The cached shader feature for text visual.

  WeakHandle<Actor> mControl;                    ///< The control where the renderer is added.
  Constraint        mColorConstraint{};          ///< Color constraint
  Constraint        mOpacityConstraint{};        ///< Opacity constraint
  Property::Index   mHasMultipleTextColorsIndex; ///< The index of uHasMultipleTextColors proeprty.
  Property::Index
                      mAnimatableTextColorPropertyIndex; ///< The index of animatable text color property registered by the control.
  Property::Index     mTextColorAnimatableIndex;         ///< The index of uTextColorAnimatable property.
  Property::Index     mTextRequireRenderPropertyIndex;   ///< The index of requireRender property.
  RendererContainer   mRendererList;
  ConstraintContainer mColorConstraintList; ///< Color constraints, preceded by an optional cutout background binding.
  ConstraintContainer mOpacityConstraintList;

  float                    mLineHeight;
  Ui::Text::LineHeightMode mLineHeightMode;
  Ui::Text::OverflowMode   mOverflowMode;
  uint32_t                 mTextLoadingTaskId;                    ///< The currently requested text loading(render) task Id.
  uint32_t                 mNaturalSizeTaskId;                    ///< The currently requested natural size task Id.
  uint32_t                 mHeightForWidthTaskId;                 ///< The currently requested height for width task Id.
  uint64_t                 mTextLoadingMaximumLinesRevision;      ///< MaximumLines revision owned by the latest render task.
  uint64_t                 mNaturalSizeMaximumLinesRevision;      ///< MaximumLines revision owned by the latest natural-size task.
  uint64_t                 mHeightForWidthMaximumLinesRevision;   ///< MaximumLines revision owned by the latest HFW task.
  bool                     mIsCutoutRenderer : 1;                 ///< Current renderer consumes cropped cutout inputs.
  bool                     mRendererUpdateNeeded : 1;             ///< The flag to indicate whether the renderer needs to be updated.
  bool                     mApplyingFittingMode : 1;              ///< Whether renderer update is running from OnApplyFittingMode().
  bool                     mTextRequireRender : 1;                ///< The flag to indicate whether the text needs to be rendered.
  bool                     mIsConstraintAppliedAlways : 1;        ///< Whether the constraint need to be applied always.
  bool                     mIsTextLoadingTaskRunning : 1;         ///< Whether the requested text loading task is running or not.
  bool                     mIsNaturalSizeTaskRunning : 1;         ///< Whether the requested natural size task is running or not.
  bool                     mIsHeightForWidthTaskRunning : 1;      ///< Whether the requested height for width task is running or not.
  bool                     mAsyncRenderUsesUserSpaceGradient : 1; ///< Render snapshot retained while completion or recovery is pending.
};

} // namespace Internal

} // namespace Ui

} //namespace DALI_NAMESPACE

#endif /* DALI_UI_INTERNAL_TEXT_VISUAL_H */
