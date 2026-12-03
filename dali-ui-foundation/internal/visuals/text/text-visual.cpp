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
#include <dali/devel-api/adaptor-framework/image-loading-devel.h>
#include <dali/devel-api/rendering/renderer-devel.h>
#include <dali/devel-api/rendering/texture-devel.h>
#include <dali/devel-api/text-abstraction/text-abstraction-definitions.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/adaptor-framework/scene-holder.h>
#include <dali/integration-api/constraint-integ.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/pixel-data-integ.h>
#include <dali/integration-api/string-utils.h>
#include <dali/integration-api/texture-integ.h>
#include <string.h>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-foundation/extension-api/view.h>
#include <dali-ui-foundation/integration-api/ui-constraint-tag-ranges.h>
#include <dali-ui-foundation/integration-api/view-depth-index-ranges.h>
#include <dali-ui-foundation/integration-api/visuals/text-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-properties-integ.h>
#include <dali-ui-foundation/internal/graphics/builtin-shader-extern-gen.h>
#include <dali-ui-foundation/internal/text/color-glyph-helper.h>
#include <dali-ui-foundation/internal/text/marquee/marquee-renderer-state.h>
#include <dali-ui-foundation/internal/text/rendering/text-cutout-render-data.h>
#include <dali-ui-foundation/internal/text/rendering/text-raster-coordinate.h>
#include <dali-ui-foundation/internal/text/replacement/inline-replacement-reveal-bridge.h>
#include <dali-ui-foundation/internal/text/script-run.h>
#include <dali-ui-foundation/internal/text/styled-text/gradient-span-data.h>
#include <dali-ui-foundation/internal/text/text-effects-style.h>
#include <dali-ui-foundation/internal/text/text-enumerations-impl.h>
#include <dali-ui-foundation/internal/text/text-enumerations.h>
#include <dali-ui-foundation/internal/text/text-font-style.h>
#include <dali-ui-foundation/internal/text/text-gradient-bounds.h>
#include <dali-ui-foundation/internal/text/text-gradient-helper.h>
#include <dali-ui-foundation/internal/text/text-trace.h>
#include <dali-ui-foundation/internal/views/view/view-data-impl.h>
#include <dali-ui-foundation/internal/visuals/text/text-reveal-runtime-blur.h>
#include <dali-ui-foundation/internal/visuals/text/text-visual.h>
#include <dali-ui-foundation/internal/visuals/visual-base-data-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-base-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-string-constants.h>
#include <dali-ui-foundation/public-api/views/view-impl.h>
#include <dali-ui-foundation/public-api/visuals/visual-types.h>

using Dali::Integration::ToDaliString;
using Dali::Integration::ToPropertyValue;
using Dali::Integration::ToStdString;

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{
namespace
{
DALI_INIT_TRACE_FILTER(gTraceFilter, DALI_TRACE_PERFORMANCE_MARKER, false);

const int CUSTOM_PROPERTY_COUNT(24); // uTextColorAnimatable, uHasMultipleTextColors, requireRender, gradient uniforms

static constexpr uint32_t TEXT_VISUAL_COLOR_CONSTRAINT_TAG(Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 21);
static constexpr uint32_t TEXT_VISUAL_OPACITY_CONSTRAINT_TAG(Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START +
                                                             22);
static constexpr uint32_t TEXT_VISUAL_GRADIENT_START_OFFSET_CONSTRAINT_TAG(Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 23);
static constexpr uint32_t TEXT_VISUAL_GRADIENT_OVERLAY_START_OFFSET_CONSTRAINT_TAG(Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 24);
static constexpr uint32_t TEXT_VISUAL_REVEAL_PROGRESS_CONSTRAINT_TAG(Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 25);

const float VERTICAL_ALIGNMENT_TABLE[static_cast<int>(Text::Alignment::END) + 1] = {
  0.0f, // Text::Alignment::START
  0.5f, // Text::Alignment::CENTER
  1.0f  // Text::Alignment::END
};

constexpr const char* UNIFORM_TEXT_GRADIENT_START_POSITION_NAME    = "uTextGradientStartPosition";
constexpr const char* UNIFORM_TEXT_GRADIENT_END_POSITION_NAME      = "uTextGradientEndPosition";
constexpr const char* UNIFORM_TEXT_GRADIENT_START_OFFSET_NAME      = "uTextGradientStartOffset";
constexpr const char* UNIFORM_TEXT_GRADIENT_BOUNDS_NAME            = "uTextGradientBounds";
constexpr const char* UNIFORM_TEXT_GRADIENT_EVALUATION_MODE_NAME   = "uTextGradientEvaluationMode";
constexpr const char* UNIFORM_TEXT_GRADIENT_RADIAL_CENTER_NAME     = "uTextGradientRadialCenter";
constexpr const char* UNIFORM_TEXT_GRADIENT_EVALUATION_SCALE_NAME  = "uTextGradientEvaluationScale";
constexpr const char* UNIFORM_TEXT_GRADIENT_CONIC_CENTER_NAME      = "uTextGradientConicCenter";
constexpr const char* UNIFORM_TEXT_GRADIENT_CONIC_SCALE_NAME       = "uTextGradientConicScale";
constexpr const char* UNIFORM_TEXT_GRADIENT_CONIC_START_ANGLE_NAME = "uTextGradientConicStartAngle";

constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_START_POSITION_NAME    = "uTextGradientOverlayStartPosition";
constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_END_POSITION_NAME      = "uTextGradientOverlayEndPosition";
constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_START_OFFSET_NAME      = "uTextGradientOverlayStartOffset";
constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_BOUNDS_NAME            = "uTextGradientOverlayBounds";
constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_EVALUATION_MODE_NAME   = "uTextGradientOverlayEvaluationMode";
constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_RADIAL_CENTER_NAME     = "uTextGradientOverlayRadialCenter";
constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_EVALUATION_SCALE_NAME  = "uTextGradientOverlayEvaluationScale";
constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_CENTER_NAME      = "uTextGradientOverlayConicCenter";
constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_SCALE_NAME       = "uTextGradientOverlayConicScale";
constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_START_ANGLE_NAME = "uTextGradientOverlayConicStartAngle";
constexpr const char* UNIFORM_TEXT_GRADIENT_OVERLAY_MODE_NAME              = "uTextGradientOverlayMode";
constexpr const char* UNIFORM_TEXT_REVEAL_PROGRESS_NAME                    = "uTextRevealProgress";
constexpr const char* UNIFORM_TEXT_REVEAL_FADE_DURATION_NAME               = "uTextRevealFadeDuration";

bool IsAsyncRenderRequest(Ui::Integration::Text::Async::RequestType requestType)
{
  switch(requestType)
  {
    case Ui::Integration::Text::Async::RENDER_FIXED_SIZE:
    case Ui::Integration::Text::Async::RENDER_FIXED_WIDTH:
    case Ui::Integration::Text::Async::RENDER_FIXED_HEIGHT:
    case Ui::Integration::Text::Async::RENDER_CONSTRAINT:
      return true;
    case Ui::Integration::Text::Async::COMPUTE_NATURAL_SIZE:
    case Ui::Integration::Text::Async::COMPUTE_HEIGHT_FOR_WIDTH:
      return false;
  }
  return false;
}

bool HasCompleteTextRevealMetadata(const Text::AsyncTextRenderInfo& renderInfo, int maxTextureSize)
{
  if(!renderInfo.isTextRevealEnabled || !renderInfo.textPixelData || maxTextureSize <= 0)
  {
    return false;
  }

  const uint32_t metadataWidth  = renderInfo.textPixelData.GetWidth();
  const uint32_t metadataHeight = renderInfo.textPixelData.GetHeight();
  if(metadataWidth == 0u || metadataHeight == 0u)
  {
    return false;
  }

  // Renderer tiling uses the reported logical projection. Render scale can
  // make the worker raster larger, so tiled metadata follows the exact region
  // uploaded by each renderer rather than the full raster dimensions.
  const int32_t rendererHeight = static_cast<int32_t>(renderInfo.size.height);
  const int32_t rendererWidth  = static_cast<int32_t>(renderInfo.size.width);
  if(rendererWidth <= 0 || rendererHeight <= 0)
  {
    return false;
  }
  const size_t expectedRendererTiles =
    1u + static_cast<size_t>(rendererHeight - 1) / static_cast<size_t>(maxTextureSize);
  if(renderInfo.revealMetadataTiles.size() != expectedRendererTiles)
  {
    return false;
  }

  const bool isHeightTiling = expectedRendererTiles > 1u;
  if(isHeightTiling &&
     (metadataWidth < static_cast<uint32_t>(rendererWidth) ||
      metadataHeight < static_cast<uint32_t>(rendererHeight)))
  {
    return false;
  }

  int32_t rendererOffsetY = 0;
  for(const PixelData& metadata : renderInfo.revealMetadataTiles)
  {
    const uint32_t expectedWidth          = isHeightTiling ? static_cast<uint32_t>(rendererWidth) : metadataWidth;
    const uint32_t expectedRendererHeight = static_cast<uint32_t>(std::min(maxTextureSize, rendererHeight - rendererOffsetY));
    const uint32_t expectedHeight         = isHeightTiling ? expectedRendererHeight : metadataHeight;
    if(!metadata || metadata.GetPixelFormat() != Pixel::RGBA8888 ||
       metadata.GetWidth() != expectedWidth || metadata.GetHeight() != expectedHeight)
    {
      return false;
    }
    rendererOffsetY += static_cast<int32_t>(expectedRendererHeight);
  }

  return rendererOffsetY == rendererHeight;
}

struct NameIndexMatch
{
  const char* const name;
  Property::Index   index;
};

const NameIndexMatch NAME_INDEX_MATCH_TABLE[] = {
  {TEXT_PROPERTY, Ui::Integration::TextVisual::Property::TEXT},
  {FONT_FAMILY_PROPERTY, Ui::Integration::TextVisual::Property::FONT_FAMILY},
  {FONT_SIZE_PROPERTY, Ui::Integration::TextVisual::Property::FONT_SIZE},
  {FONT_WEIGHT_PROPERTY, Ui::Integration::TextVisual::Property::FONT_WEIGHT},
  {FONT_WIDTH_PROPERTY, Ui::Integration::TextVisual::Property::FONT_WIDTH},
  {FONT_SLANT_PROPERTY, Ui::Integration::TextVisual::Property::FONT_SLANT},
  {MULTI_LINE_PROPERTY, Ui::Integration::TextVisual::Property::MULTI_LINE},
  {LINE_WRAP_MODE_PROPERTY, Ui::Integration::TextVisual::Property::LINE_WRAP_MODE},
  {HORIZONTAL_ALIGNMENT_PROPERTY, Ui::Integration::TextVisual::Property::HORIZONTAL_ALIGNMENT},
  {VERTICAL_ALIGNMENT_PROPERTY, Ui::Integration::TextVisual::Property::VERTICAL_ALIGNMENT},
  {OVERFLOW_MODE_PROPERTY, Ui::Integration::TextVisual::Property::OVERFLOW_MODE},
  {LINE_HEIGHT_PROPERTY, Ui::Integration::TextVisual::Property::LINE_HEIGHT},
  {LINE_HEIGHT_MODE_PROPERTY, Ui::Integration::TextVisual::Property::LINE_HEIGHT_MODE},
  {TEXT_COLOR_PROPERTY, Ui::Integration::TextVisual::Property::TEXT_COLOR},
};
const int NAME_INDEX_MATCH_TABLE_SIZE = sizeof(NAME_INDEX_MATCH_TABLE) / sizeof(NAME_INDEX_MATCH_TABLE[0]);

void TextColorConstraint(Vector4& current, const PropertyInputContainer& inputs)
{
  Vector4 color = inputs[0]->GetVector4();
  current.r     = color.r * color.a;
  current.g     = color.g * color.a;
  current.b     = color.b * color.a;
  current.a     = color.a;
}

void OpacityConstraint(float& current, const PropertyInputContainer& inputs)
{
  // Make zero if the alpha value of text color is zero to skip rendering text
  if(EqualsZero(inputs[0]->GetVector4().a) && !inputs[1]->GetBoolean())
  {
    current = 0.0f;
  }
  else
  {
    current = 1.0f;
  }
}

void GradientOffsetConstraint(float& current, const PropertyInputContainer& inputs)
{
  current = inputs[0]->GetFloat();
}

} // unnamed namespace

TextVisualPtr TextVisual::New(VisualFactoryCache& factoryCache, TextVisualShaderFactory& shaderFactory,
                              const Property::Map& properties)
{
  TextVisualPtr textVisualPtr(new TextVisual(factoryCache, shaderFactory));
  textVisualPtr->SetProperties(properties);
  textVisualPtr->Initialize();
  return textVisualPtr;
}

float TextVisual::GetHeightForWidth(float width)
{
  return mController->GetHeightForWidth(width);
}

void TextVisual::GetNaturalSize(Vector2& naturalSize)
{
  naturalSize = mController->GetNaturalSize().GetVectorXY();
}

void TextVisual::DoCreatePropertyMap(Property::Map& map) const
{
  Property::Value value;

  map.Clear();
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::TEXT);

  std::string text;
  mController->GetText(text);
  map.Insert(Ui::Integration::TextVisual::Property::TEXT, ToPropertyValue(text));

  map.Insert(Ui::Integration::TextVisual::Property::FONT_FAMILY, ToPropertyValue(mController->GetDefaultFontFamily()));
  map.Insert(Ui::Integration::TextVisual::Property::FONT_SIZE, mController->GetDefaultFontSize(Text::Controller::PIXEL_SIZE));
  map.Insert(Ui::Integration::TextVisual::Property::FONT_WEIGHT, Text::ToFontWeight(mController->GetDefaultFontWeight()));
  map.Insert(Ui::Integration::TextVisual::Property::FONT_WIDTH, Text::ToFontWidth(mController->GetDefaultFontWidth()));
  map.Insert(Ui::Integration::TextVisual::Property::FONT_SLANT, Text::ToFontSlant(mController->GetDefaultFontSlant()));

  map.Insert(Ui::Integration::TextVisual::Property::MULTI_LINE, mController->IsMultiLineEnabled());
  map.Insert(Ui::Integration::TextVisual::Property::LINE_WRAP_MODE, mController->GetLineWrapMode());

  map.Insert(Ui::Integration::TextVisual::Property::HORIZONTAL_ALIGNMENT, mController->GetHorizontalAlignment());
  map.Insert(Ui::Integration::TextVisual::Property::VERTICAL_ALIGNMENT, mController->GetVerticalAlignment());

  map.Insert(Ui::Integration::TextVisual::Property::OVERFLOW_MODE, mOverflowMode);
  map.Insert(Ui::Integration::TextVisual::Property::LINE_HEIGHT, mLineHeight);
  map.Insert(Ui::Integration::TextVisual::Property::LINE_HEIGHT_MODE, mLineHeightMode);

  map.Insert(Ui::Integration::TextVisual::Property::TEXT_COLOR, mController->GetDefaultColor());
}

void TextVisual::DoCreateInstancePropertyMap(Property::Map& map) const
{
  map.Clear();
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::TEXT);
  std::string text;
  mController->GetText(text);
  map.Insert(Ui::Integration::TextVisual::Property::TEXT, ToPropertyValue(text));
}

TextVisual::TextVisual(VisualFactoryCache& factoryCache, TextVisualShaderFactory& shaderFactory)
: Visual::Base(factoryCache, Ui::Integration::InternalVisualType::TEXT, Visual::DecorationCapability::NONE),
  mController(Text::Controller::New()),
  mTypesetter(Text::Typesetter::New(mController->GetRenderTextModel())),
  mAsyncTextInterface(nullptr),
  mGradientData(),
  mRevealData(),
  mTextVisualShaderFactory(shaderFactory),
  mTextShaderFeatureCache(),
  mHasMultipleTextColorsIndex(Property::INVALID_INDEX),
  mAnimatableTextColorPropertyIndex(Property::INVALID_INDEX),
  mTextColorAnimatableIndex(Property::INVALID_INDEX),
  mTextRequireRenderPropertyIndex(Property::INVALID_INDEX),
  mLineHeight(Text::LINE_HEIGHT_AUTO),
  mLineHeightMode(Text::LineHeightMode::RELATIVE),
  mOverflowMode(Text::OverflowMode::ELLIPSIS),
  mTextLoadingTaskId(0u),
  mNaturalSizeTaskId(0u),
  mHeightForWidthTaskId(0u),
  mTextLoadingMaximumLinesRevision(0u),
  mNaturalSizeMaximumLinesRevision(0u),
  mHeightForWidthMaximumLinesRevision(0u),
  mIsCutoutRenderer(false),
  mRendererUpdateNeeded(false),
  mApplyingFittingMode(false),
  mTextRequireRender(false),
  mIsConstraintAppliedAlways(false),
  mIsTextLoadingTaskRunning(false),
  mIsNaturalSizeTaskRunning(false),
  mIsHeightForWidthTaskRunning(false),
  mAsyncRenderUsesUserSpaceGradient(false)
{
  // Enable fitting mode, to acquire effectiveScale value.
  mImpl->mFittingModeRequired = true;
}

TextVisual::~TextVisual()
{
}

void TextVisual::OnInitialize()
{
  Geometry geometry       = mFactoryCache.GetGeometry(VisualFactoryCache::QUAD_GEOMETRY);
  auto     featureBuilder = TextVisualShaderFeature::FeatureBuilder();
  Shader   shader         = GetTextShader(mFactoryCache, featureBuilder);

  mImpl->mRenderer = VisualRenderer::New(geometry, shader);
  mImpl->mRenderer.ReserveCustomProperties(CUSTOM_PROPERTY_COUNT);
  mTextRequireRenderPropertyIndex = mImpl->mRenderer.RegisterUniqueProperty("requireRender", mTextRequireRender);
  mHasMultipleTextColorsIndex =
    mImpl->mRenderer.RegisterUniqueProperty("uHasMultipleTextColors", static_cast<float>(false));

  // Apply overflow mode now. (Because contorller's text elide disabled as default)
  switch(mOverflowMode)
  {
    case Text::OverflowMode::CLIP:
    {
      mController->SetTextElideEnabled(false);
      break;
    }
    case Text::OverflowMode::ELLIPSIS:
    {
      mController->SetTextElideEnabled(true);
      break;
    }
  }

  // Retrieve the layout engine to set the cursor's width.
  Text::Layout::Engine& engine = mController->GetLayoutEngine();

  // Sets 0 as cursor's width.
  engine.SetCursorWidth(0u); // Do not layout space for the cursor.

  // Register transform properties
  mImpl->SetTransformUniforms(mImpl->mRenderer);
}

void TextVisual::DoSetProperties(const Property::Map& propertyMap)
{
  for(Property::Map::SizeType index = 0u, count = propertyMap.Count(); index < count; ++index)
  {
    const KeyValuePair& keyValue = propertyMap.GetKeyValue(index);
    if(keyValue.first.type == Property::Key::Type::INDEX)
    {
      DoSetProperty(keyValue.first.indexKey, keyValue.second);
    }
    else
    {
      for(int i = 0; i < NAME_INDEX_MATCH_TABLE_SIZE; ++i)
      {
        if(keyValue.first == NAME_INDEX_MATCH_TABLE[i].name)
        {
          DoSetProperty(NAME_INDEX_MATCH_TABLE[i].index, keyValue.second);
          break;
        }
      }
    }
  }

  if(IsOnScene())
  {
    mRendererUpdateNeeded = true;

    // TODO : Need to trigger the owner to call OnSetTransform()
    // TODO : RelayoutRequest might not be works for dali-ui.
    // if(mImpl->mEventObserver)
    // {
    //   mImpl->mEventObserver->RelayoutRequest(*this);
    // }
    UpdateRenderer();
  }
}

void TextVisual::DoSetOnScene(Actor& actor)
{
  mControl = actor;

  const Vector4& defaultColor = mController->GetRenderTextModel()->GetDefaultColor();
  if(mTextColorAnimatableIndex == Property::INVALID_INDEX)
  {
    mTextColorAnimatableIndex = mImpl->mRenderer.RegisterUniqueProperty("uTextColorAnimatable", defaultColor);
  }
  else
  {
    mImpl->mRenderer.SetProperty(mTextColorAnimatableIndex, defaultColor);
  }

  if(mAnimatableTextColorPropertyIndex != Property::INVALID_INDEX)
  {
    // Create constraint for the animatable text's color Property with uTextColorAnimatable in the renderer.
    if(mTextColorAnimatableIndex != Property::INVALID_INDEX)
    {
      if(!mColorConstraint)
      {
        mColorConstraint = Constraint::New<Vector4>(mImpl->mRenderer, mTextColorAnimatableIndex, TextColorConstraint);
        mColorConstraint.AddSource(Source(actor, mAnimatableTextColorPropertyIndex));
        Dali::Integration::ConstraintSetInternalTag(mColorConstraint, TEXT_VISUAL_COLOR_CONSTRAINT_TAG);
        mColorConstraint.Apply();
      }
      mColorConstraint.SetApplyRate(mIsConstraintAppliedAlways ? Dali::Constraint::APPLY_ALWAYS
                                                               : Dali::Constraint::APPLY_ONCE);

      mColorConstraintList.push_back(mColorConstraint);
    }

    // Make zero if the alpha value of text color is zero to skip rendering text
    if(!mOpacityConstraint)
    {
      // VisualRenderer::Property::OPACITY uses same animatable property internally.
      mOpacityConstraint =
        Constraint::New<float>(mImpl->mRenderer, Dali::DevelRenderer::Property::OPACITY, OpacityConstraint);
      mOpacityConstraint.AddSource(Source(actor, mAnimatableTextColorPropertyIndex));
      mOpacityConstraint.AddSource(Source(mImpl->mRenderer, mTextRequireRenderPropertyIndex));
      Dali::Integration::ConstraintSetInternalTag(mOpacityConstraint, TEXT_VISUAL_OPACITY_CONSTRAINT_TAG);
      mOpacityConstraint.Apply();
    }
    mOpacityConstraint.SetApplyRate(mIsConstraintAppliedAlways ? Dali::Constraint::APPLY_ALWAYS
                                                               : Dali::Constraint::APPLY_ONCE);

    mOpacityConstraintList.push_back(mOpacityConstraint);
  }

  // Renderer needs textures and to be added to control
  mRendererUpdateNeeded = true;

  UpdateRenderer();
}

void TextVisual::RemoveRenderer(Actor& actor, bool removeDefaultRenderer)
{
  if(auto* data = GetTextVisualRevealData(mRevealData))
  {
    RemoveRuntimeRevealBlur(data->runtimeBlur, actor);
  }
  for(RendererContainer::iterator iter = mRendererList.begin(); iter != mRendererList.end(); ++iter)
  {
    Renderer renderer = (*iter);
    if(renderer && (removeDefaultRenderer || (renderer != mImpl->mRenderer)))
    {
      // Removes the renderer from the actor.
      actor.RemoveRenderer(renderer);
    }
  }
  // Clear the renderer list
  mRendererList.clear();
  if(auto* gradientData = GetTextVisualGradientData(mGradientData))
  {
    gradientData->mTextGradientMaskPixelData = PixelData();
    gradientData->mGradientRenderer          = VisualRenderer();
    gradientData->mHasGradientContext        = false;
    gradientData->mGradientOverlayRenderer   = VisualRenderer();
    gradientData->mHasGradientOverlayContext = false;
  }
  RemoveGradientAnimConstraints();
  RemoveGradientOverlayAnimConstraints();
  RemoveTextRevealConstraints();

  if(removeDefaultRenderer)
  {
    // Remove default renderer's textureset
    mImpl->mRenderer.RemoveTextures();
    mIsCutoutRenderer = false;
  }

  // Retain the background and default color bindings, removing tiled colors
  // even when the animatable color source was set after scene attachment.
  if(mColorConstraint || !mColorConstraintList.empty())
  {
    const auto backgroundConstraint = GetCutoutBackgroundConstraint();
    for(auto& constraint : mColorConstraintList)
    {
      if(constraint && constraint != mColorConstraint && constraint != backgroundConstraint)
      {
        constraint.Remove();
      }
    }
    mColorConstraintList.clear();
    if(backgroundConstraint)
    {
      mColorConstraintList.push_back(backgroundConstraint);
    }
    if(mColorConstraint)
    {
      mColorConstraintList.push_back(mColorConstraint);
    }
  }
  if(mOpacityConstraint || !mOpacityConstraintList.empty())
  {
    for(auto& constraint : mOpacityConstraintList)
    {
      if(constraint && (constraint != mOpacityConstraint))
      {
        constraint.Remove();
      }
    }
    mOpacityConstraintList.clear();
    if(mOpacityConstraint)
    {
      mOpacityConstraintList.push_back(mOpacityConstraint);
    }
  }
}

void TextVisual::DoSetOffScene(Actor& actor)
{
  if(mController->IsAsyncRendering() && mIsTextLoadingTaskRunning)
  {
    Text::AsyncTextManager::Get().RequestCancel(mTextLoadingTaskId);
    mIsTextLoadingTaskRunning = false;
  }

  RemoveRenderer(actor, true);

  // Change the constraint as APPLY_ONCE if apply rate was always.
  if(mIsConstraintAppliedAlways)
  {
    if(mColorConstraint)
    {
      mColorConstraint.SetApplyRate(Dali::Constraint::APPLY_ONCE);
    }
    if(mOpacityConstraint)
    {
      mOpacityConstraint.SetApplyRate(Dali::Constraint::APPLY_ONCE);
    }
  }

  // Resets the control handle.
  mControl.Reset();
}

void TextVisual::SetFittingMode(Ui::Image::FittingMode fittingMode)
{
  // Do nothing
}

void TextVisual::OnApplyFittingMode(const Vector2& controlSize, const Insets& padding, float effectiveScale)
{
  // Apply UiScale to controller
  const bool uiScaleChanged = mController->SetUiScale(effectiveScale);
  if(uiScaleChanged || controlSize != mImpl->mControlSize)
  {
    if(uiScaleChanged)
    {
      mController->InvalidateFontData();
    }

    // Renderer needs textures and to be added to control
    mRendererUpdateNeeded = true;
  }
  // Track the active fitting update so resource reuse is limited to this call.
  mApplyingFittingMode = true;
  Visual::Base::OnApplyFittingMode(controlSize, padding, effectiveScale);
  mApplyingFittingMode = false;
}

Vector4 TextVisual::CalculateGradientViewBounds(Ui::Integration::Visual::Base visual, const Vector2& coordinateSize)
{
  TextVisual& visualObject = GetVisualObject(visual);
  Vector2     visualOffset = Vector2::ZERO;
  if(visualObject.mImpl->mTransform)
  {
    visualOffset = visualObject.mImpl->mTransform->mOffset;
  }
  return Text::Internal::CalculateGradientViewBounds(coordinateSize, visualObject.mImpl->mControlSize, visualOffset);
}

Vector2 TextVisual::GetGradientViewCoordinateSize(Ui::Integration::Visual::Base visual)
{
  TextVisual& visualObject = GetVisualObject(visual);
  return visualObject.mImpl->GetTransformVisualSize(visualObject.mImpl->mControlSize);
}

PixelData TextVisual::RenderMarqueeText(Ui::Integration::Visual::Base     visual,
                                        const Vector2&                    size,
                                        Text::Direction                   textDirection,
                                        Text::Typesetter::RenderBehaviour behaviour,
                                        bool                              ignoreHorizontalAlignment,
                                        Pixel::Format                     pixelFormat,
                                        const Vector2&                    originSize,
                                        const Text::MarqueeStartAnchor&   marqueeStartAnchor,
                                        Text::MarqueeTextureAnchor*       marqueeTextureAnchor)
{
  TextVisual& visualObject = GetVisualObject(visual);
  visualObject.mTypesetter->SetModel(visualObject.mController->GetRenderTextModel());
  visualObject.mTypesetter->SetFinalElisionResult(visualObject.mController->GetFinalElisionResult());
  std::optional<Text::GradientRasterContext> gradientContext;
  if(Text::Internal::RequiresGradientRasterContext(visualObject.mController->GetRenderTextModel()->GetGradientSpanModelData()))
  {
    gradientContext.emplace(Text::GradientRasterContext{size, CalculateGradientViewBounds(visual, size), visualObject.mController->GetUiScale()});
  }
  const bool gradientCoverage = visualObject.mTextShaderFeatureCache.IsEnabledTextGradient() &&
                                !visualObject.mTextShaderFeatureCache.IsEnabledTextGradientMixed() &&
                                (behaviour == Text::Typesetter::RENDER_TEXT_AND_STYLES ||
                                 behaviour == Text::Typesetter::RENDER_NO_STYLES);
  PixelData pixelData = gradientCoverage
                          ? visualObject.mTypesetter->RenderTextGradientMask(size, textDirection, ignoreHorizontalAlignment, pixelFormat, originSize)
                          : visualObject.mTypesetter->Render(size,
                                                             textDirection,
                                                             behaviour,
                                                             ignoreHorizontalAlignment,
                                                             pixelFormat,
                                                             originSize, gradientContext ? &*gradientContext : nullptr);
  if(marqueeTextureAnchor)
  {
    *marqueeTextureAnchor = visualObject.mTypesetter->ResolveMarqueeTextureAnchor(marqueeStartAnchor);
  }
  return pixelData;
}

PixelData TextVisual::RenderMarqueeTextGradientPreserved(Ui::Integration::Visual::Base visual,
                                                         const Vector2&                size,
                                                         Text::Direction               textDirection,
                                                         bool                          ignoreHorizontalAlignment,
                                                         Pixel::Format                 pixelFormat,
                                                         const Vector2&                originSize)
{
  TextVisual& visualObject = GetVisualObject(visual);
  visualObject.mTypesetter->SetModel(visualObject.mController->GetRenderTextModel());
  visualObject.mTypesetter->SetFinalElisionResult(visualObject.mController->GetFinalElisionResult());
  std::optional<Text::GradientRasterContext> gradientContext;
  if(Text::Internal::RequiresGradientRasterContext(visualObject.mController->GetRenderTextModel()->GetGradientSpanModelData()))
  {
    gradientContext.emplace(Text::GradientRasterContext{size, CalculateGradientViewBounds(visual, size), visualObject.mController->GetUiScale()});
  }
  return visualObject.mTypesetter->RenderTextGradientPreserved(size, textDirection, ignoreHorizontalAlignment, pixelFormat, originSize, gradientContext ? &*gradientContext : nullptr);
}

PixelData TextVisual::RenderMarqueeTextGradientMask(Ui::Integration::Visual::Base visual,
                                                    const Vector2&                size,
                                                    Text::Direction               textDirection,
                                                    bool                          ignoreHorizontalAlignment,
                                                    Pixel::Format                 pixelFormat,
                                                    const Vector2&                originSize)
{
  TextVisual& visualObject = GetVisualObject(visual);
  visualObject.mTypesetter->SetModel(visualObject.mController->GetRenderTextModel());
  visualObject.mTypesetter->SetFinalElisionResult(visualObject.mController->GetFinalElisionResult());
  return visualObject.mTypesetter->RenderTextGradientMask(size, textDirection, ignoreHorizontalAlignment, pixelFormat, originSize);
}

void TextVisual::OnSetTransform()
{
  UpdateRenderer();

  if(mRendererList.size() > 1u)
  {
    TextVisualPtr keepAlive(this);
    const bool    policy        = !IsTransformMapSetForFittingMode();
    const auto    rendererCount = mRendererList.size();
    // A callback may replace or remove tiles. Keep the current handle, not a
    // reference into the container, and stop when this publication changes.
    for(uint32_t tile = 1u; tile < rendererCount; ++tile)
    {
      auto       renderer = mRendererList[tile];
      const auto index    = Dali::VisualRenderer::Property::VISUAL_EFFECTIVE_SCALE_ENABLED;
      if(renderer.GetProperty<bool>(index) != policy)
      {
        renderer.SetProperty(index, policy);
        if(mRendererList.size() != rendererCount || mRendererList[tile] != renderer ||
           policy != !IsTransformMapSetForFittingMode())
        {
          break;
        }
      }
    }
  }
}

void TextVisual::DoSetProperty(Dali::Property::Index index, const Dali::Property::Value& propertyValue)
{
  switch(index)
  {
    case Ui::Integration::TextVisual::Property::TEXT:
    {
      mController->SetText(ToStdString(propertyValue));
      break;
    }
    case Ui::Integration::TextVisual::Property::FONT_FAMILY:
    {
      SetFontFamilyProperty(mController, propertyValue);
      break;
    }
    case Ui::Integration::TextVisual::Property::FONT_SIZE:
    {
      const float fontSize = propertyValue.Get<float>();
      if(!Equals(mController->GetDefaultFontSize(Text::Controller::PIXEL_SIZE), fontSize))
      {
        mController->SetDefaultFontSize(fontSize, Text::Controller::PIXEL_SIZE);
      }
      break;
    }
    case Ui::Integration::TextVisual::Property::FONT_WEIGHT:
    {
      Text::FontWeight weight(static_cast<Text::FontWeight>(-1)); // Set to invalid value to ensure a valid value does get set
      if(Text::GetFontWeightEnumeration(propertyValue, weight))
      {
        mController->SetDefaultFontWeight(Text::ToTextAbstractionFontWeight(weight));
      }
      break;
    }
    case Ui::Integration::TextVisual::Property::FONT_WIDTH:
    {
      Text::FontWidth width(static_cast<Text::FontWidth>(-1)); // Set to invalid value to ensure a valid value does get set
      if(Text::GetFontWidthEnumeration(propertyValue, width))
      {
        mController->SetDefaultFontWidth(Text::ToTextAbstractionFontWidth(width));
      }
      break;
    }
    case Ui::Integration::TextVisual::Property::FONT_SLANT:
    {
      Text::FontSlant slant(static_cast<Text::FontSlant>(-1)); // Set to invalid value to ensure a valid value does get set
      if(Text::GetFontSlantEnumeration(propertyValue, slant))
      {
        mController->SetDefaultFontSlant(Text::ToTextAbstractionFontSlant(slant));
      }
      break;
    }
    case Ui::Integration::TextVisual::Property::MULTI_LINE:
    {
      mController->SetMultiLineEnabled(propertyValue.Get<bool>());
      break;
    }
    case Ui::Integration::TextVisual::Property::LINE_WRAP_MODE:
    {
      Text::LineWrapMode mode(static_cast<Text::LineWrapMode>(-1)); // Set to invalid value to ensure a valid value does get set
      if(Text::GetLineWrapModeEnumeration(propertyValue, mode))
      {
        mController->SetLineWrapMode(mode);
      }
      break;
    }
    case Ui::Integration::TextVisual::Property::HORIZONTAL_ALIGNMENT:
    {
      if(mController)
      {
        Text::Alignment alignment(static_cast<Text::Alignment>(-1)); // Set to invalid value to ensure a valid mode does get set
        if(Ui::Text::GetHorizontalAlignmentEnumeration(propertyValue, alignment))
        {
          mController->SetHorizontalAlignment(alignment);
        }
      }
      break;
    }
    case Ui::Integration::TextVisual::Property::VERTICAL_ALIGNMENT:
    {
      if(mController)
      {
        Text::Alignment alignment(static_cast<Text::Alignment>(-1)); // Set to invalid value to ensure a valid mode does get set
        if(Ui::Text::GetVerticalAlignmentEnumeration(propertyValue, alignment))
        {
          mController->SetVerticalAlignment(alignment);
        }
      }
      break;
    }
    case Ui::Integration::TextVisual::Property::OVERFLOW_MODE:
    {
      Text::OverflowMode mode(static_cast<Text::OverflowMode>(-1)); // Set to invalid value to ensure a valid value does get set
      if(Text::GetOverflowModeEnumeration(propertyValue, mode))
      {
        if(mOverflowMode != mode)
        {
          mOverflowMode = mode;
          switch(mode)
          {
            case Text::OverflowMode::CLIP:
            {
              mController->SetTextElideEnabled(false);
              break;
            }
            case Text::OverflowMode::ELLIPSIS:
            {
              mController->SetTextElideEnabled(true);
              break;
            }
          }
        }
      }
      break;
    }
    case Ui::Integration::TextVisual::Property::LINE_HEIGHT:
    {
      float lineHeight = 0.0f;
      if(propertyValue.Get(lineHeight))
      {
        if(!Dali::Equals(mLineHeight, lineHeight))
        {
          mLineHeight = lineHeight;
          UpdateLineHeight();
        }
      }
      break;
    }
    case Ui::Integration::TextVisual::Property::LINE_HEIGHT_MODE:
    {
      Text::LineHeightMode mode(static_cast<Text::LineHeightMode>(-1)); // Set to invalid value to ensure a valid value does get set
      if(Text::GetLineHeightModeEnumeration(propertyValue, mode))
      {
        if(mLineHeightMode != mode)
        {
          mLineHeightMode = mode;
          UpdateLineHeight();
        }
      }
      break;
    }
    case Ui::Integration::TextVisual::Property::TEXT_COLOR:
    {
      const Vector4& textColor = propertyValue.Get<Vector4>();
      if(mController->GetDefaultColor() != textColor)
      {
        mController->SetDefaultColor(textColor);
      }
      break;
    }
  }
}

void TextVisual::UpdateLineHeight()
{
  if(Equals(mLineHeight, Text::LINE_HEIGHT_AUTO, Math::MACHINE_EPSILON_1000))
  {
    // clear explicit line height and use the natural line height.
    mController->SetRelativeLineSize(-1.0f);
    mController->SetDefaultLineSize(0.0f);
  }
  else if(mLineHeightMode == Text::LineHeightMode::RELATIVE)
  {
    mController->SetDefaultLineSize(0.0f);
    mController->SetRelativeLineSize(mLineHeight);
  }
  else // LineHeightMode::ABSOLUTE
  {
    mController->SetRelativeLineSize(-1.0f);
    mController->SetDefaultLineSize(mLineHeight);
  }
}

void TextVisual::UpdateRenderer()
{
  // Handles may outlive Application::MainLoop. Property setters must not
  // rebuild render resources after the adaptor has retired their scene.
  if(!Dali::Adaptor::IsAvailable())
  {
    Actor control = mControl.GetHandle();
    if(control)
    {
      RemoveRenderer(control, true);
    }
    return;
  }
  if(mController->IsAsyncRendering())
  {
    return;
  }

  Actor control = mControl.GetHandle();
  if(!control)
  {
    // Nothing to do.
    return;
  }

  if(mController->IsMarqueeEnabled())
  {
    // A visual transform can change independently of Label::OnRelayout().
    // Respect the same FINISH_LOOP deferral here; replacing its shader would
    // disconnect the animation and finish the requested loop prematurely.
    if(Text::IsMarqueeStopRequested(control))
    {
      return;
    }
  }

  // Calculates the size to be used to relayout.
  Vector2 relayoutSize = mImpl->GetTransformVisualSize(mImpl->mControlSize);
  // TODO : Round the size and offset to avoid pixel alignment issues.

  auto textLengthUtf32 = mController->GetNumberOfCharacters();
  if((fabsf(relayoutSize.width) < Math::MACHINE_EPSILON_1000) ||
     (fabsf(relayoutSize.height) < Math::MACHINE_EPSILON_1000) || textLengthUtf32 == 0u)
  {
    bool cutoutEnabled = false;
    if(mController->IsTextCutout())
    {
      cutoutEnabled = IsCutoutRenderingEnabled();
      mController->SetCutoutRenderingEnabled(cutoutEnabled);
      if(textLengthUtf32 == 0u && cutoutEnabled)
      {
        // Empty coverage still draws the owner's background across the control.
        relayoutSize = mImpl->mControlSize;
      }
    }
    if((fabsf(relayoutSize.width) < Math::MACHINE_EPSILON_1000) ||
       (fabsf(relayoutSize.height) < Math::MACHINE_EPSILON_1000) ||
       (textLengthUtf32 == 0u && !cutoutEnabled))
    {
      const bool wasCutoutRenderer = mIsCutoutRenderer;
      RemoveRenderer(control, true);
      if(wasCutoutRenderer)
      {
        UpdateCutoutBackgroundVisibility(Ui::View::DownCast(control));
      }
      ResourceReady(Ui::Visual::ResourceStatus::READY);
      return;
    }
  }

  Vector2 layoutConstraintSize = relayoutSize;
  if(mController->HasValidReplacementSource() && mController->GetFinalElisionResult())
  {
    // Keep replacement relayout constrained by the control area that produced
    // the final result, not by the reduced render-texture height.
    layoutConstraintSize = mController->GetRenderTextModel()->GetControlSize();
  }

  Dali::LayoutDirection::Type layoutDirection = mController->GetLayoutDirection(control);

  const Text::Controller::UpdateTextType updateTextType = mController->Relayout(layoutConstraintSize, layoutDirection);
  // Layout may rebuild a projected model. Resolve active cutout once for that
  // model; ordinary text does not write cutout state or repeat eligibility work.
  bool cutoutEnabled = false;
  if(mController->IsTextCutout())
  {
    cutoutEnabled = IsCutoutRenderingEnabled();
    mController->SetCutoutRenderingEnabled(cutoutEnabled);
  }
  mTypesetter->SetModel(mController->GetRenderTextModel());
  mTypesetter->SetFinalElisionResult(mController->GetFinalElisionResult());

  const bool textModelUpdated =
    Text::Controller::NONE_UPDATED != (Text::Controller::MODEL_UPDATED & updateTextType);
  if(textModelUpdated || mRendererUpdateNeeded)
  {
    bool hasPublishedTextResource =
      GetResourceStatus() == Ui::Visual::ResourceStatus::READY && !mRendererList.empty();
    for(const Renderer& renderer : mRendererList)
    {
      hasPublishedTextResource =
        hasPublishedTextResource && renderer && renderer.GetTextures().GetTextureCount() > 0u;
    }

    // Fitting must finalize controller layout, but may reapply an already-published
    // result. Reuse it only when no renderer or transform invalidation is pending.
    const bool reusePublishedFittingResource =
      textModelUpdated &&
      !mRendererUpdateNeeded &&
      mApplyingFittingMode &&
      IsTransformMapSetForFittingMode() &&
      !mImpl->mTransformMapChanged &&
      hasPublishedTextResource;

    mRendererUpdateNeeded = false;

    if(reusePublishedFittingResource)
    {
      ResourceReady(Ui::Visual::ResourceStatus::READY);
      return;
    }

    // Remove the texture set and any renderer previously set.
    // Note, we don't need to remove the mImpl->Renderer, since it will be added again after AddRenderer call.
    RemoveRenderer(control, false);

    if((relayoutSize.width > Math::MACHINE_EPSILON_1000) && (relayoutSize.height > Math::MACHINE_EPSILON_1000))
    {
      const Text::ModelInterface* const renderModel = mController->GetRenderTextModel();

      // Check whether it is a markup text with multiple text colors
      const Vector4* const          colorsBuffer = renderModel->GetColors();
      const Text::ColorIndex* const colorIndices = renderModel->GetColorIndices();

      TextAbstraction::FontClient  fontClient            = TextAbstraction::FontClient::Get();
      const Text::GlyphInfo* const glyphsBuffer          = renderModel->GetGlyphs();
      const Text::Length           numberOfGlyphs        = renderModel->GetNumberOfGlyphs();
      const bool                   hasColorIndexBuffer   = nullptr != colorsBuffer && nullptr != colorIndices;
      const auto*                  gradientSpanData      = renderModel->GetGradientSpanModelData();
      const bool                   hasGradientSpan       = gradientSpanData && !gradientSpanData->glyphPaintIndices.Empty();
      bool                         hasMultipleTextColors = hasGradientSpan;
      bool                         containsColorGlyph    = false;
      for(Text::Length glyphIndex = 0; glyphIndex < numberOfGlyphs; glyphIndex++)
      {
        if(hasColorIndexBuffer && *(colorIndices + glyphIndex) > 0u)
        {
          hasMultipleTextColors = true;
        }

        if(!containsColorGlyph)
        {
          const Text::GlyphInfo* const glyphInfo = glyphsBuffer + glyphIndex;
          if(Text::Internal::IsRenderableColorGlyph(fontClient, glyphInfo->fontId, glyphInfo->index))
          {
            containsColorGlyph = true;
          }
        }

        if(hasMultipleTextColors && containsColorGlyph)
        {
          break;
        }
      }

      // Check whether the text contains any style colors (e.g. underline color, shadow color, etc.)

      const bool shadowEnabled = renderModel->IsShadowEnabled();

      const bool outlineEnabled    = renderModel->IsOutlineEnabled();
      const bool backgroundEnabled = renderModel->IsBackgroundEnabled();
      // Legacy "Markup" accessors also report range decoration runs produced by StyledText spans.
      const bool underlineRunEnabled     = renderModel->IsMarkupUnderlineSet();
      const bool strikethroughRunEnabled = renderModel->IsMarkupStrikethroughSet();
      const bool underlineEnabled        = renderModel->IsUnderlineEnabled() || underlineRunEnabled;
      const bool strikethroughEnabled    = renderModel->IsStrikethroughEnabled() || strikethroughRunEnabled;
      const bool backgroundMarkupSet     = renderModel->IsMarkupBackgroundColorSet();
      const bool styleTextureEnabled     = shadowEnabled || outlineEnabled || backgroundEnabled || backgroundMarkupSet;
      const bool styleBlocksTextGradient = cutoutEnabled;
      const bool styleEnabled            = styleTextureEnabled || styleBlocksTextGradient;
      const bool isOverlayStyle          = underlineEnabled || strikethroughEnabled;
      const bool embossEnabled           = mController->IsEmbossEnabled();

      // Shader cutout composes the background across the full control quad.
      if(cutoutEnabled)
      {
        if(!PrepareCutoutShader(control, containsColorGlyph || hasMultipleTextColors, isOverlayStyle))
        {
          return;
        }

        if(mImpl->mTransformMapUsingDefault)
        {
          relayoutSize = mImpl->mControlSize;
          mController->SetOffsetWithCutout(Vector2::ZERO);
        }
        else
        {
          // mTransform stores the size and offset of the current visual.
          // padding and alignment information is stored in mOffset.
          // When Cutout Enabled, the current visual must draw the entire control.
          // so set the size to controlSize and offset to 0.

          relayoutSize = mImpl->mControlSize;

          // Note : TextVisual which is not created by Label should not support cutout feature!
          // We can assume that current transform is absolute offset / size which is effectScale applied already
          // and the visualTransform will be change for next layout (mean, we can reset it as initial value freely).

          auto& visualTransform = mImpl->GetOrCreateTransform();

          // Relayout to the original size has been completed, so save only the offset information and use it in
          // typesetter.
          // Note : We reset OffsetWithCutout whenever visual trasnform updated. So we need to "append" the offset
          // if UpdateRenderer() called without visual transform changed.
          const Vector2& previousCutoutOffset = renderModel->GetOffsetWithCutout();
          mController->SetOffsetWithCutout(visualTransform.mOffset + previousCutoutOffset);

          visualTransform.SetPropertyMap(Property::Map());
        }
      }

      const bool wasCutoutRenderer = mIsCutoutRenderer;
      AddRenderer(control, relayoutSize, hasMultipleTextColors, containsColorGlyph, styleEnabled,
                  styleTextureEnabled, styleBlocksTextGradient, isOverlayStyle, embossEnabled, cutoutEnabled);
      // Scene attachment must finish preparing the owner's other visuals before
      // relayout transfers ownership; disabling a new background here would
      // defer its ResourceReady notification until cutout is switched off.
      if((wasCutoutRenderer || mIsCutoutRenderer) && IsOnScene())
      {
        UpdateCutoutBackgroundVisibility(Ui::View::DownCast(control));
      }

      // Text rendered and ready to display
      ResourceReady(cutoutEnabled && mRendererList.empty() ? Ui::Visual::ResourceStatus::FAILED
                                                           : Ui::Visual::ResourceStatus::READY);
    }
  }
}

bool TextVisual::PrepareCutoutShader(const Actor& control, bool coloredGlyphs, bool overlay)
{
  // Create the cutout shader before AddRenderer changes publication state.
  // Its ObjectCreatedSignal may synchronously publish a newer result.
  const auto renderRevision = mController->GetRenderRevision();
  mTextVisualShaderFactory.GetCutoutShader(mFactoryCache, coloredGlyphs, overlay);
  if(mControl.GetHandle() != control || !mRendererList.empty())
  {
    return false;
  }
  if(mController->GetRenderRevision() != renderRevision || !IsCutoutRenderingEnabled())
  {
    // No nested result was published. Rebuild the current request instead.
    mRendererUpdateNeeded = true;
    mController->RequestRelayout();
    return false;
  }
  return true;
}

void TextVisual::AddTexture(TextureSet& textureSet, const PixelData& data, Sampler& sampler, unsigned int textureSetIndex)
{
  Texture texture =
    Texture::New(Dali::TextureType::TEXTURE_2D, data.GetPixelFormat(), data.GetWidth(), data.GetHeight());
  if(DALI_UNLIKELY(Dali::Integration::IsGpuMemoryProfileEnabled()))
  {
    {
      std::string text;
      mController->GetText(text);
      Dali::Integration::TextureUploadWithContent(texture, data, ToDaliString(std::move(text)), Dali::Integration::TextureContextTypeHint::TEXT_SIMPLE_LABEL);
    }
  }
  else
  {
    texture.Upload(data);
  }

  textureSet.SetTexture(textureSetIndex, texture);
  textureSet.SetSampler(textureSetIndex, sampler);
}

void TextVisual::AddTilingTexture(TextureSet& textureSet, TilingInfo& tilingInfo, PixelData& data, Sampler& sampler,
                                  unsigned int textureSetIndex)
{
  Texture texture =
    Texture::New(Dali::TextureType::TEXTURE_2D, data.GetPixelFormat(), tilingInfo.width, tilingInfo.height);
  if(DALI_UNLIKELY(Dali::Integration::IsGpuMemoryProfileEnabled()))
  {
    std::string text;
    mController->GetText(text);
    text += " : (" + std::to_string(tilingInfo.offsetHeight) + ")";
    Dali::Integration::TextureUploadWithContent(texture, PixelData(), ToDaliString(std::move(text)), Dali::Integration::TextureContextTypeHint::TEXT_SIMPLE_LABEL, true);
  }
  DevelTexture::UploadSubPixelData(texture, data, 0u, tilingInfo.offsetHeight, tilingInfo.width, tilingInfo.height);

  textureSet.SetTexture(textureSetIndex, texture);
  textureSet.SetSampler(textureSetIndex, sampler);
}

bool TextVisual::CreateTextureSet(TilingInfo& info, VisualRenderer& renderer, Sampler& sampler)
{
  const Actor      control         = mControl.GetHandle();
  const auto       renderRevision  = mController->GetRenderRevision();
  const auto       rendererCount   = mRendererList.size();
  const TextureSet firstTextureSet = rendererCount ? mRendererList.front().GetTextures() : TextureSet{};
  // Recheck after callbacks; a detached owner also requires renderer cleanup.
  const auto validateTilingBuild = [&]()
  {
    if(mControl.GetHandle() != control)
    {
      if(!mControl.GetHandle())
      {
        Actor retiredControl = control;
        // Rebuilds retain the primary renderer while the tile list is empty.
        retiredControl.RemoveRenderer(mImpl->mRenderer);
        RemoveRenderer(retiredControl, true);
      }
      return false;
    }
    return renderRevision == mController->GetRenderRevision() && mRendererList.size() == rendererCount &&
           (!rendererCount || mRendererList.front().GetTextures() == firstTextureSet);
  };
  TextureSet textureSet      = TextureSet::New();
  uint32_t   textureSetIndex = 0u;

  // Convert the buffer to pixel data to make it a texture.

  if(info.textPixelData)
  {
    AddTilingTexture(textureSet, info, info.textPixelData, sampler, textureSetIndex);
    ++textureSetIndex;
  }

  if(mTextShaderFeatureCache.IsEnabledTextGradientMixed())
  {
    AddTilingTexture(textureSet, info, info.maskPixelData, sampler, textureSetIndex);
    ++textureSetIndex;
  }

  // Create each lookup once; every tile's TextureSet retains the shared texture and sampler.
  const auto addLookup = [this, &textureSet, &textureSetIndex](const Text::Internal::Gradient::Style& style)
  {
    if(mRendererList.empty())
    {
      Text::Internal::Gradient::AddLookupTexture(textureSet, textureSetIndex, style);
    }
    else
    {
      const TextureSet firstTile = mRendererList.front().GetTextures();
      textureSet.SetTexture(textureSetIndex, firstTile.GetTexture(textureSetIndex));
      textureSet.SetSampler(textureSetIndex, firstTile.GetSampler(textureSetIndex));
      ++textureSetIndex;
    }
  };
  if(mTextShaderFeatureCache.IsEnabledAnyTextGradient())
  {
    addLookup(GetTextVisualGradientData(mGradientData)->mTextGradientStyle);
  }
  if(mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
  {
    addLookup(GetTextVisualGradientData(mGradientData)->mTextGradientOverlayStyle);
  }

  if(mTextShaderFeatureCache.IsEnabledStyle() && info.stylePixelData)
  {
    AddTilingTexture(textureSet, info, info.stylePixelData, sampler, textureSetIndex);
    ++textureSetIndex;
  }

  if(mTextShaderFeatureCache.IsEnabledOverlay() && info.overlayStylePixelData)
  {
    AddTilingTexture(textureSet, info, info.overlayStylePixelData, sampler, textureSetIndex);
    ++textureSetIndex;
  }

  if(mTextShaderFeatureCache.IsEnabledEmoji() && !mTextShaderFeatureCache.IsEnabledMultiColor() &&
     !mTextShaderFeatureCache.IsEnabledAnyTextGradient() && info.maskPixelData)
  {
    AddTilingTexture(textureSet, info, info.maskPixelData, sampler, textureSetIndex);
    ++textureSetIndex;
  }

  if(mTextShaderFeatureCache.IsEnabledTextReveal())
  {
    // Reveal metadata is an all-or-nothing renderer input. Async publication
    // validates the complete tile set; synchronous rendering creates each tile
    // immediately before this call.
    DALI_ASSERT_ALWAYS(info.revealPixelData && info.textPixelData &&
                       info.revealPixelData.GetPixelFormat() == Pixel::RGBA8888 &&
                       info.revealPixelData.GetWidth() == static_cast<uint32_t>(info.width) &&
                       info.revealPixelData.GetHeight() == static_cast<uint32_t>(info.height));
    Sampler nearestSampler = Sampler::New();
    nearestSampler.SetFilterMode(FilterMode::NEAREST, FilterMode::NEAREST);
    AddTexture(textureSet, info.revealPixelData, nearestSampler, textureSetIndex);
  }

  renderer.SetTextures(textureSet);

  // Enable the pre-multiplied alpha to improve the text quality
  renderer.SetProperty(Renderer::Property::BLEND_PRE_MULTIPLIED_ALPHA, true);
  if(!validateTilingBuild())
  {
    return false;
  }

  // Apply the shared transform first; the tile's size/offset must survive.
  mImpl->SetTransformUniforms(renderer);
  if(!validateTilingBuild())
  {
    return false;
  }
  if(renderer != mImpl->mRenderer)
  {
    // Cropped transforms use the same units and scale policy as the full visual.
    renderer.SetProperty(Dali::VisualRenderer::Property::VISUAL_EFFECTIVE_SCALE_ENABLED, !IsTransformMapSetForFittingMode());
  }
  // Crop the full visual transform in raster proportions. Raster pixels may
  // already include UI scale, whereas an authored absolute size does not.
  const Visual::Transform transform  = mImpl->mTransform ? *mImpl->mTransform : Visual::Transform{};
  const double            fullHeight = info.textPixelData.GetHeight();
  const double            fraction   = static_cast<double>(info.height) / fullHeight;
  Vector2                 tileSize   = transform.mSize;
  tileSize.y                         = static_cast<float>(static_cast<double>(tileSize.y) * fraction);
  Vector2 tileOffset                 = transform.mOffset;
  Vector2 tilePivot                  = renderer.GetProperty<Vector2>(VisualRenderer::Property::TRANSFORM_PIVOT);
  if(transform.mOffsetSizeMode.y == transform.mOffsetSizeMode.w && transform.mExtraSize.y == 0.0f)
  {
    // Equal size/offset units let the ordinary fitted path keep its pivot.
    tileOffset.y += static_cast<float>(static_cast<double>(transform.mSize.y) *
                                       (info.offsetHeight + (fullHeight - info.height) * (tilePivot.y - 0.5)) / fullHeight);
  }
  else
  {
    // Moving the pivot also works when size and offset use different units.
    tilePivot.y = static_cast<float>((fullHeight * (tilePivot.y - 0.5) + info.offsetHeight) / info.height + 0.5);
    renderer.SetProperty(VisualRenderer::Property::TRANSFORM_PIVOT, tilePivot);
    if(!validateTilingBuild())
    {
      return false;
    }
    Vector2 tileExtraSize = transform.mExtraSize;
    tileExtraSize.y       = static_cast<float>(static_cast<double>(tileExtraSize.y) * fraction);
    renderer.SetProperty(VisualRenderer::Property::EXTRA_SIZE, tileExtraSize);
    if(!validateTilingBuild())
    {
      return false;
    }
  }
  renderer.SetProperty(VisualRenderer::Property::TRANSFORM_SIZE, tileSize);
  if(!validateTilingBuild())
  {
    return false;
  }
  renderer.SetProperty(VisualRenderer::Property::TRANSFORM_OFFSET, tileOffset);
  if(!validateTilingBuild())
  {
    return false;
  }
  renderer.SetProperty(Renderer::Property::BLEND_MODE, BlendMode::ON);
  if(!validateTilingBuild())
  {
    return false;
  }
  renderer.RegisterProperty("uHasMultipleTextColors",
                            static_cast<float>(mTextShaderFeatureCache.IsEnabledMultiColor()));
  if(!validateTilingBuild())
  {
    return false;
  }

  mRendererList.push_back(renderer);
  return true;
}

// From async text manager
void TextVisual::LoadComplete(bool loadingSuccess, const TextInformation& textInformation)
{
  if(!Dali::Adaptor::IsAvailable())
  {
    return;
  }
  const Text::AsyncTextParameters& parameters          = textInformation.parameters;
  const auto                       publicationRevision = mController->GetRenderRevision();
  const auto                       publicationTaskId   = mTextLoadingTaskId;

  const bool isRenderRequest = IsAsyncRenderRequest(parameters.requestType);
  // Current styles may have switched from BBOX to USER_SPACE since dispatch.
  const bool usesUserSpaceGradient   = isRenderRequest && (parameters.hasUserSpaceGradient || UsesUserSpaceGradient());
  const auto hasCurrentGradientScale = [&]()
  {
    if(!isRenderRequest)
    {
      return true;
    }
    Ui::View owner = Ui::View::DownCast(mControl.GetHandle());
    // Match Controller::SetUiScale: sub-epsilon changes do not schedule a
    // new text layout and must not strand a manual request.
    if(!owner || Dali::Equals(Ui::Extension::View::GetEffectiveLayoutScale(GetImpl(owner)), parameters.decorationUiScale, Math::MACHINE_EPSILON_1000))
    {
      return true;
    }
    // Shader creation can invoke application code without changing the text
    // revision. Recheck styles only on a scale mismatch; stable completions
    // do not repeat the span-paint lookup.
    return !usesUserSpaceGradient && !UsesUserSpaceGradient();
  };
  if(isRenderRequest && !hasCurrentGradientScale())
  {
    // The manager delivers only its current, uncancelled task. Measure will
    // clear the manual request state and dispatch with the owner's new scale.
    mIsTextLoadingTaskRunning = false;
    return;
  }

  if(parameters.maximumNumberOfLinesRevision != mController->GetMaximumNumberOfLinesRevision() ||
     parameters.maximumNumberOfLines != static_cast<Text::Length>(mController->GetMaximumNumberOfLines()))
  {
    // The maximum line count changed after this request was captured. Clear a
    // running flag only when this completion still owns the latest request of
    // its type; a newer request may already own that flag.
    switch(parameters.requestType)
    {
      case Ui::Integration::Text::Async::RENDER_FIXED_SIZE:
      case Ui::Integration::Text::Async::RENDER_FIXED_WIDTH:
      case Ui::Integration::Text::Async::RENDER_FIXED_HEIGHT:
      case Ui::Integration::Text::Async::RENDER_CONSTRAINT:
      {
        if(parameters.maximumNumberOfLinesRevision == mTextLoadingMaximumLinesRevision)
        {
          mIsTextLoadingTaskRunning = false;
        }
        break;
      }
      case Ui::Integration::Text::Async::COMPUTE_NATURAL_SIZE:
      {
        if(parameters.maximumNumberOfLinesRevision == mNaturalSizeMaximumLinesRevision)
        {
          mIsNaturalSizeTaskRunning = false;
        }
        break;
      }
      case Ui::Integration::Text::Async::COMPUTE_HEIGHT_FOR_WIDTH:
      {
        if(parameters.maximumNumberOfLinesRevision == mHeightForWidthMaximumLinesRevision)
        {
          mIsHeightForWidthTaskRunning = false;
        }
        break;
      }
      default:
      {
        break;
      }
    }
    return;
  }
  if(isRenderRequest && !mController->IsAsyncRendering())
  {
    // A render that completed after switching back to the synchronous path is
    // no longer allowed to replace that path's renderer.
    mIsTextLoadingTaskRunning = false;
    return;
  }
  auto* revealData = GetTextVisualRevealData(mRevealData);
  if(isRenderRequest && parameters.textRevealRevision != (revealData ? revealData->revision : 0u))
  {
    // Do not clear the running flag here: a newer request may already own it.
    return;
  }
  if(isRenderRequest && parameters.isTextRevealEnabled &&
     (mController->IsMarqueeEnabled() || IsCutoutRenderingEnabled()))
  {
    // Marquee and cutout do not consume Reveal metadata. A result requested
    // before either mode was enabled must not replace their current renderer.
    return;
  }

  switch(parameters.requestType)
  {
    case Ui::Integration::Text::Async::RENDER_FIXED_SIZE:
    case Ui::Integration::Text::Async::RENDER_FIXED_WIDTH:
    case Ui::Integration::Text::Async::RENDER_FIXED_HEIGHT:
    case Ui::Integration::Text::Async::RENDER_CONSTRAINT:
    {
      mIsTextLoadingTaskRunning = false;
      break;
    }
    case Ui::Integration::Text::Async::COMPUTE_NATURAL_SIZE:
    {
      mIsNaturalSizeTaskRunning = false;
      break;
    }
    case Ui::Integration::Text::Async::COMPUTE_HEIGHT_FOR_WIDTH:
    {
      mIsHeightForWidthTaskRunning = false;
      break;
    }
    default:
    {
      DALI_LOG_ERROR("Unexpected request type : %d\n", parameters.requestType);
      break;
    }
  }

  Ui::Visual::ResourceStatus resourceStatus;
  if(isRenderRequest &&
     (parameters.isCutoutEnabled != static_cast<bool>(textInformation.renderInfo.cutout) ||
      textInformation.renderInfo.isCutoutEnabled != static_cast<bool>(textInformation.renderInfo.cutout)))
  {
    loadingSuccess = false;
  }

  if(loadingSuccess && textInformation.renderInfo.cutout && !textInformation.renderInfo.cutout->IsValid(Dali::GetMaxTextureSize()))
  {
    loadingSuccess = false;
  }
  if(loadingSuccess)
  {
    // The loader records the actual rejected raster dimensions, before conversion
    // to display units. Effective RS1 marquee still needs this final limit check.
    const auto exceedsTextureLimit = [&]()
    {
      int32_t     width, height;
      const auto& size = textInformation.renderInfo.size;
      return parameters.maxTextureSize > 0 &&
             (parameters.renderScale > 1.0f || parameters.isMarqueeEnabled) &&
             (!Text::Raster::Convert(size.x, width) || !Text::Raster::Convert(size.y, height) ||
              width > parameters.maxTextureSize || height > parameters.maxTextureSize);
    };
    if(isRenderRequest && parameters.isMarqueeEnabled && parameters.textColor != mController->GetDefaultColor() &&
       !Text::IsManualAsyncRenderInProgress(mControl.GetHandle()) &&
       UsesDefaultMarqueeTextColor(textInformation.renderInfo.containsColorGlyph, parameters.textColor.a != mController->GetDefaultColor().a) &&
       (textInformation.renderInfo.textPixelData || !exceedsTextureLimit()))
    {
      // Initial ON_OVERFLOW requests resolve marquee on the worker. Retry a
      // stale baked color before publishing, without rerasterizing static text.
      mController->RequestAsyncRender();
      mController->RequestRelayout();
      return;
    }
    resourceStatus = Ui::Visual::ResourceStatus::READY;

    Text::AsyncTextRenderInfo renderInfo = textInformation.renderInfo;

    if(parameters.requestType == Ui::Integration::Text::Async::COMPUTE_NATURAL_SIZE ||
       parameters.requestType == Ui::Integration::Text::Async::COMPUTE_HEIGHT_FOR_WIDTH)
    {
      if(mAsyncTextInterface)
      {
        mAsyncTextInterface->AsyncSizeComputed(renderInfo);
        return;
      }
    }

    Actor control = mControl.GetHandle();
    if(!control)
    {
      // Nothing to do.
      ResourceReady(Ui::Visual::ResourceStatus::READY);
      return;
    }

    if(!renderInfo.textPixelData && !renderInfo.cutout)
    {
      // Other pixel-less results keep their existing removal/completion contract.
      if(!exceedsTextureLimit())
      {
        const bool wasCutoutRenderer = mIsCutoutRenderer;
        RemoveRenderer(control, true);
        if(wasCutoutRenderer)
        {
          UpdateCutoutBackgroundVisibility(Ui::View::DownCast(control));
        }
      }
      mAsyncRenderUsesUserSpaceGradient = false;
      if(mTextLoadingTaskId != publicationTaskId ||
         mController->GetRenderRevision() != publicationRevision || mControl.GetHandle() != control)
      {
        return;
      }
      if(mAsyncTextInterface)
      {
        mAsyncTextInterface->AsyncRenderFinished(std::move(renderInfo));
      }
      if(mTextLoadingTaskId == publicationTaskId &&
         mController->GetRenderRevision() == publicationRevision && mControl.GetHandle() == control)
      {
        ResourceReady(Ui::Visual::ResourceStatus::FAILED);
      }
      return;
    }

    // Calculate the size of the visual that can fit the text.
    // The size of the text after it has been laid-out, size of pixel data buffer.
    Size layoutSize = renderInfo.size;

    // Restore display dimensions without changing the completed request.
    const bool  isRenderScale = parameters.renderScale > 1.0f;
    const float textWidth     = isRenderScale ? parameters.renderScaleWidth : parameters.textWidth;
    const float textHeight    = isRenderScale ? parameters.renderScaleHeight : parameters.textHeight;

    // Size of the text control including padding.
    Vector2 textControlSize(textWidth + (parameters.padding.start + parameters.padding.end),
                            textHeight + (parameters.padding.top + parameters.padding.bottom));

    if(renderInfo.cutout && parameters.text.empty())
    {
      // Empty coverage only draws the current owner background. Preserve the
      // request's callback dimensions separately in renderedSize.
      textControlSize = mImpl->mControlSize;
      renderInfo.size = textControlSize;
    }
    bool isVerticalScroll = false;
    if(parameters.isMarqueeEnabled)
    {
      // In case of marquee, the layout width (renderInfo's width) is the natural size of the text.
      // Since the layout size is the size of the visual transform, it should be reset to the text area excluding
      // padding.
      if(parameters.marqueeOrientation == Text::MarqueeOrientation::HORIZONTAL)
      {
        layoutSize.width = textWidth;
      }
      else
      {
        layoutSize.height = textHeight;
        isVerticalScroll  = true;
      }
    }

    // Calculate the offset for vertical alignment only, as the layout engine will do the horizontal alignment.
    Vector2 alignmentOffset;
    alignmentOffset.x = 0.0f;
    alignmentOffset.y = isVerticalScroll ? 0.0f
                                         : (textHeight - layoutSize.y) *
                                             VERTICAL_ALIGNMENT_TABLE[static_cast<int>(parameters.verticalAlignment)];

    Vector2 visualTransformOffset;
    if(renderInfo.isCutoutEnabled)
    {
      // When Cutout Enabled, the current visual must draw the entire control.
      // so set the size to controlSize and offset to 0.
      visualTransformOffset.x = 0.0f;
      visualTransformOffset.y = 0.0f;

      // The layout size is set to the text control size including padding.
      layoutSize = textControlSize;
    }
    else
    {
      // This affects font rendering quality.
      // It need to be integerized.
      visualTransformOffset.x = roundf(parameters.padding.start + alignmentOffset.x);
      visualTransformOffset.y =
        isRenderScale
          ? roundf((layoutSize.y + parameters.padding.top + alignmentOffset.y) * 2.0f) * 0.5f - layoutSize.y
          : roundf(parameters.padding.top + alignmentOffset.y);
    }

    SetRequireRender(renderInfo.isCutoutEnabled);

    // Mark that we don't use viewEffectiveScale at transform's size & offset for this visual.
    // (Because visual transform size and polic already apply viewEffectiveScale).
    SetTransformMapUsageForFittingMode(true);

    // Reset cutout offset before call SetTransformAndSize.
    // (cutout offset will be set at OnSetTransform)
    if(mController->IsTextCutout() && IsCutoutRenderingEnabled())
    {
      mController->SetOffsetWithCutout(Vector2::ZERO);
    }

    // Transform offset is used for subpixel data upload in text tiling.
    // We should set the transform before creating a tiling texture.
    Property::Map visualTransform;
    visualTransform.Add(Ui::Integration::Visual::Transform::Property::SIZE, layoutSize)
      .Add(Ui::Integration::Visual::Transform::Property::SIZE_POLICY,
           Vector2(Ui::Integration::Visual::Transform::Policy::ABSOLUTE, Ui::Integration::Visual::Transform::Policy::ABSOLUTE))
      .Add(Ui::Integration::Visual::Transform::Property::OFFSET, visualTransformOffset)
      .Add(Ui::Integration::Visual::Transform::Property::OFFSET_POLICY,
           Vector2(Ui::Integration::Visual::Transform::Policy::ABSOLUTE, Ui::Integration::Visual::Transform::Policy::ABSOLUTE))
      .Add(Ui::Integration::Visual::Transform::Property::ORIGIN, Ui::VisualOrigin::TOP_LEFT)
      .Add(Ui::Integration::Visual::Transform::Property::PIVOT, Ui::VisualPivot::TOP_LEFT);
    SetTransformAndSize(visualTransform, textControlSize, parameters.effectiveTextScale);

    // Get the maximum texture size.
    const int  maxTextureSize   = Dali::GetMaxTextureSize();
    const bool isHeightTiling   = !renderInfo.cutout && renderInfo.size.height > static_cast<float>(maxTextureSize);
    const bool isCutoutEnabled  = static_cast<bool>(renderInfo.cutout);
    const bool isMarqueeEnabled = parameters.isMarqueeEnabled;
    const bool textGradientStyleBlocksComposition =
      renderInfo.styleBlocksTextGradient ||
      (isMarqueeEnabled && (renderInfo.styleTextureEnabled || renderInfo.isOverlayStyle));
    const bool textGradientCompositionEnabled =
      IsTextGradientCompositionSupported(renderInfo.size, renderInfo.hasMultipleTextColors,
                                         renderInfo.containsColorGlyph, textGradientStyleBlocksComposition,
                                         renderInfo.isOverlayStyle, renderInfo.isEmbossEnabled, isHeightTiling,
                                         isMarqueeEnabled, isCutoutEnabled);
    const bool textGradientMixedPixelDataAvailable =
      renderInfo.textGradientPreservedPixelData && renderInfo.textGradientMaskPixelData;
    const bool textGradientMixedCompositionEnabled =
      IsTextGradientMixedCompositionSupported(renderInfo.size, renderInfo.hasMultipleTextColors,
                                              renderInfo.containsColorGlyph, textGradientStyleBlocksComposition,
                                              renderInfo.styleTextureEnabled, renderInfo.isOverlayStyle,
                                              renderInfo.isEmbossEnabled,
                                              isMarqueeEnabled, isCutoutEnabled) &&
      textGradientMixedPixelDataAvailable;
    const bool textGradientOverlayCompositionEnabled =
      IsTextGradientOverlayCompositionSupported(renderInfo.size, isMarqueeEnabled, isCutoutEnabled);
    const bool featureStyleEnabled =
      (textGradientCompositionEnabled || textGradientMixedCompositionEnabled) ? renderInfo.styleTextureEnabled
                                                                              : renderInfo.styleEnabled;
    const bool textRevealEnabled =
      revealData && revealData->unit != Text::Internal::Reveal::Unit::DISABLED &&
      HasCompleteTextRevealMetadata(renderInfo, maxTextureSize) &&
      !isMarqueeEnabled && !isCutoutEnabled;
    if(revealData)
    {
      revealData->fadeDuration = textRevealEnabled ? renderInfo.textRevealFadeDuration : 0.0f;
    }

    TextVisualShaderFeature::FeatureBuilder featureBuilder;
    featureBuilder.EnableMultiColor(renderInfo.hasMultipleTextColors)
      .EnableEmoji(renderInfo.containsColorGlyph)
      .EnableStyle(featureStyleEnabled)
      .EnableOverlay(renderInfo.isOverlayStyle)
      .EnableEmboss(renderInfo.isEmbossEnabled)
      .EnableTextGradient(textGradientCompositionEnabled)
      .EnableTextGradientMixed(textGradientMixedCompositionEnabled)
      .EnableTextGradientOverlay(textGradientOverlayCompositionEnabled)
      .EnableTextReveal(textRevealEnabled);

    // Shader creation can reenter application code. Preserve a nested publication's cache.
    Shader      shader        = renderInfo.cutout
                                  ? mTextVisualShaderFactory.GetCutoutShader(mFactoryCache,
                                                                             renderInfo.cutout->coverage.GetPixelFormat() == Pixel::RGBA8888,
                                                                             static_cast<bool>(renderInfo.cutout->overlay))
                                  : mTextVisualShaderFactory.GetShader(mFactoryCache, featureBuilder);
    const auto* currentReveal = GetTextVisualRevealData(mRevealData);
    if(!Dali::Adaptor::IsAvailable() || mControl.GetHandle() != control ||
       !mController->IsAsyncRendering() || mTextLoadingTaskId != publicationTaskId ||
       mController->GetRenderRevision() != publicationRevision ||
       parameters.textRevealRevision != (currentReveal ? currentReveal->revision : 0u) || !hasCurrentGradientScale())
    {
      return;
    }
    mTextShaderFeatureCache = featureBuilder;
    SetRequireRender(isCutoutEnabled || (isMarqueeEnabled && textGradientMixedPixelDataAvailable));
    // Cutout planes are ready to publish even when a USER_SPACE style remains
    // configured. Retire the previous renderer list for this path as well.
    if(!usesUserSpaceGradient || renderInfo.cutout)
    {
      mImpl->mRenderer.SetShader(shader);
      RemoveRenderer(control, false);
    }

    const bool wasCutoutRenderer = mIsCutoutRenderer;
    mIsCutoutRenderer            = false;
    if(renderInfo.cutout)
    {
      auto textures = GetCutoutTexture(*renderInfo.cutout);
      mImpl->mRenderer.SetTextures(textures);
      mImpl->mRenderer.SetProperty(Renderer::Property::BLEND_MODE, BlendMode::ON);
      mRendererList.push_back(mImpl->mRenderer);
    }
    // Ordinary results retain the existing text and height-tiling paths.
    else if(renderInfo.size.height <= static_cast<float>(maxTextureSize))
    {
      // Filter mode needs to be set to linear to produce better quality while scaling.
      Sampler sampler = Sampler::New();
      sampler.SetFilterMode(FilterMode::LINEAR, FilterMode::LINEAR);

      TextureSet textureSet = TextureSet::New();

      uint32_t textureSetIndex = 0u;
      if(mTextShaderFeatureCache.IsEnabledTextGradientMixed())
      {
        auto& gradientData = GetOrCreateTextVisualGradientData(mGradientData);
        AddTexture(textureSet, renderInfo.textGradientPreservedPixelData, sampler, textureSetIndex);
        ++textureSetIndex;
        if(!usesUserSpaceGradient)
        {
          gradientData.mTextGradientMaskPixelData = renderInfo.textGradientMaskPixelData;
        }
        AddTexture(textureSet, renderInfo.textGradientMaskPixelData, sampler, textureSetIndex);
        ++textureSetIndex;
        Text::Internal::Gradient::AddLookupTexture(textureSet, textureSetIndex, gradientData.mTextGradientStyle);
        if(mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
        {
          Text::Internal::Gradient::AddLookupTexture(textureSet, textureSetIndex, gradientData.mTextGradientOverlayStyle);
        }
      }
      else
      {
        AddTexture(textureSet, renderInfo.textPixelData, sampler, textureSetIndex);
        ++textureSetIndex;

        if(mTextShaderFeatureCache.IsEnabledTextGradient())
        {
          auto& gradientData = GetOrCreateTextVisualGradientData(mGradientData);
          Text::Internal::Gradient::AddLookupTexture(textureSet, textureSetIndex, gradientData.mTextGradientStyle);
        }
        if(mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
        {
          auto& gradientData = GetOrCreateTextVisualGradientData(mGradientData);
          Text::Internal::Gradient::AddLookupTexture(textureSet, textureSetIndex, gradientData.mTextGradientOverlayStyle);
        }
      }

      if(mTextShaderFeatureCache.IsEnabledStyle())
      {
        // Create RGBA texture for all the text styles that render in the background (without the text itself)
        AddTexture(textureSet, renderInfo.stylePixelData, sampler, textureSetIndex);
        ++textureSetIndex;
      }
      if(mTextShaderFeatureCache.IsEnabledOverlay())
      {
        // Create RGBA texture for overlay styles such as underline and strikethrough (without the text itself)
        AddTexture(textureSet, renderInfo.overlayStylePixelData, sampler, textureSetIndex);
        ++textureSetIndex;
      }

      if(mTextShaderFeatureCache.IsEnabledEmoji() &&
         !mTextShaderFeatureCache.IsEnabledMultiColor() &&
         !mTextShaderFeatureCache.IsEnabledAnyTextGradient())
      {
        AddTexture(textureSet, renderInfo.maskPixelData, sampler, textureSetIndex);
        ++textureSetIndex;
      }

      if(textRevealEnabled)
      {
        Sampler nearestSampler = Sampler::New();
        nearestSampler.SetFilterMode(FilterMode::NEAREST, FilterMode::NEAREST);
        AddTexture(textureSet, renderInfo.revealMetadataTiles.front(), nearestSampler, textureSetIndex);
      }

      if(usesUserSpaceGradient)
      {
        if(!hasCurrentGradientScale() || mController->GetRenderRevision() != publicationRevision)
        {
          return;
        }
        mImpl->mRenderer.SetShader(shader);
        RemoveRenderer(control, false);
        if(mTextShaderFeatureCache.IsEnabledTextGradientMixed())
        {
          GetOrCreateTextVisualGradientData(mGradientData).mTextGradientMaskPixelData = renderInfo.textGradientMaskPixelData;
        }
      }
      mImpl->mRenderer.SetTextures(textureSet);
      mImpl->mRenderer.SetProperty(mHasMultipleTextColorsIndex,
                                   static_cast<float>(mTextShaderFeatureCache.IsEnabledMultiColor()));
      mImpl->mRenderer.SetProperty(Renderer::Property::BLEND_MODE, BlendMode::ON);

      if(mTextShaderFeatureCache.IsEnabledAnyTextGradient() || mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
      {
        if(mTextShaderFeatureCache.IsEnabledAnyTextGradient())
        {
          const Vector4 textBounds = ResolveTextGradientBounds(renderInfo.size, renderInfo.textLogicalBounds);
          ApplyTextGradientUniforms(mImpl->mRenderer, renderInfo.size, textBounds, parameters.decorationUiScale);
        }
        if(mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
        {
          const Vector4 overlayBounds = ResolveTextGradientOverlayBounds(renderInfo.size, renderInfo.textLogicalBounds);
          ApplyTextGradientOverlayUniforms(mImpl->mRenderer, renderInfo.size, overlayBounds, parameters.decorationUiScale);
        }
      }

      if(textRevealEnabled)
      {
        BindTextRevealConstraint(mImpl->mRenderer);
      }

      mRendererList.push_back(mImpl->mRenderer);
    }
    else
    {
      if(!textGradientMixedPixelDataAvailable &&
         IsTextGradientMixedCompositionSupported(renderInfo.size, renderInfo.hasMultipleTextColors,
                                                 renderInfo.containsColorGlyph, textGradientStyleBlocksComposition,
                                                 renderInfo.styleTextureEnabled, renderInfo.isOverlayStyle,
                                                 renderInfo.isEmbossEnabled, isMarqueeEnabled, isCutoutEnabled))
      {
        // An incomplete tiled mixed result follows the existing pixel-less
        // completion contract; never publish a shader with missing inputs.
        DALI_LOG_ERROR("Missing mixed gradient pixels for tiled text\n");
        // The non-USER_SPACE path has already cleared the list, retaining its default renderer.
        control.RemoveRenderer(mImpl->mRenderer);
        RemoveRenderer(control, true);
        if(wasCutoutRenderer)
        {
          UpdateCutoutBackgroundVisibility(Ui::View::DownCast(control));
        }
        renderInfo.textPixelData.Reset();
        mAsyncRenderUsesUserSpaceGradient = false;
        if(mTextLoadingTaskId != publicationTaskId ||
           mController->GetRenderRevision() != publicationRevision || mControl.GetHandle() != control)
        {
          return;
        }
        if(mAsyncTextInterface)
        {
          mAsyncTextInterface->AsyncRenderFinished(std::move(renderInfo));
        }
        if(mTextLoadingTaskId == publicationTaskId &&
           mController->GetRenderRevision() == publicationRevision && mControl.GetHandle() == control)
        {
          ResourceReady(Ui::Visual::ResourceStatus::FAILED);
        }
        return;
      }

      // Filter mode needs to be set to linear to produce better quality while scaling.
      Sampler sampler = Sampler::New();
      sampler.SetFilterMode(FilterMode::LINEAR, FilterMode::LINEAR);

      if(usesUserSpaceGradient)
      {
        mImpl->mRenderer.SetShader(shader);
        RemoveRenderer(control, false);
      }

      int verifiedWidth  = renderInfo.textPixelData.GetWidth();
      int verifiedHeight = renderInfo.textPixelData.GetHeight();

      // Set information for creating textures.
      TilingInfo info(verifiedWidth, std::min(verifiedHeight, maxTextureSize));

      // Mixed composition uses the worker's existing preserved foreground and coverage.
      info.textPixelData = mTextShaderFeatureCache.IsEnabledTextGradientMixed()
                             ? renderInfo.textGradientPreservedPixelData
                             : renderInfo.textPixelData;

      if(mTextShaderFeatureCache.IsEnabledStyle())
      {
        info.stylePixelData = renderInfo.stylePixelData;
      }

      if(mTextShaderFeatureCache.IsEnabledOverlay())
      {
        info.overlayStylePixelData = renderInfo.overlayStylePixelData;
      }

      if(mTextShaderFeatureCache.IsEnabledTextGradientMixed())
      {
        info.maskPixelData = renderInfo.textGradientMaskPixelData;
      }
      else if(mTextShaderFeatureCache.IsEnabledEmoji() && !mTextShaderFeatureCache.IsEnabledMultiColor())
      {
        info.maskPixelData = renderInfo.maskPixelData;
      }

      size_t revealTileIndex = 0u;
      if(textRevealEnabled)
      {
        info.revealPixelData = renderInfo.revealMetadataTiles[revealTileIndex++];
      }

      // Create a textureset in the default renderer.
      if(!CreateTextureSet(info, mImpl->mRenderer, sampler))
      {
        return;
      }
      if(textRevealEnabled)
      {
        BindTextRevealConstraint(mImpl->mRenderer);
      }

      verifiedHeight -= maxTextureSize;

      Geometry geometry = mFactoryCache.GetGeometry(VisualFactoryCache::QUAD_GEOMETRY);

      // Create a renderer by cutting maxTextureSize.
      while(verifiedHeight > 0)
      {
        VisualRenderer tilingRenderer = VisualRenderer::New(geometry, shader);
        tilingRenderer.SetProperty(Dali::Renderer::Property::DEPTH_INDEX, Ui::Integration::DepthIndex::CONTENT);
        // New offset position of buffer for tiling.
        info.offsetHeight += static_cast<uint32_t>(maxTextureSize);
        // New height for tiling.
        info.height = (verifiedHeight - maxTextureSize) > 0 ? maxTextureSize : verifiedHeight;

        if(textRevealEnabled)
        {
          info.revealPixelData = renderInfo.revealMetadataTiles[revealTileIndex++];
        }

        // Create a textureset int the new tiling renderer.
        if(!CreateTextureSet(info, tilingRenderer, sampler))
        {
          return;
        }
        if(textRevealEnabled)
        {
          BindTextRevealConstraint(tilingRenderer);
        }

        verifiedHeight -= maxTextureSize;
      }
      if(mTextShaderFeatureCache.IsEnabledAnyTextGradient() || mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
      {
        if(!ApplyTiledGradientUniforms(renderInfo.size, renderInfo.textLogicalBounds, parameters.decorationUiScale))
        {
          return;
        }
      }
    }

    const Vector4& defaultColor = parameters.textColor;

    for(RendererContainer::iterator iter = mRendererList.begin(); iter != mRendererList.end(); ++iter)
    {
      VisualRenderer renderer = (*iter);
      if(renderer)
      {
        // Register transform properties
        if(!isHeightTiling)
        {
          mImpl->SetTransformUniforms(renderer);
        }

        control.AddRenderer(renderer);

        if(renderInfo.isEmbossEnabled)
        {
          float          sizeX             = std::max(layoutSize.x, Math::MACHINE_EPSILON_100);
          float          sizeY             = std::max(std::min((float)maxTextureSize, layoutSize.y), Math::MACHINE_EPSILON_100);
          const Vector2& embossSize        = Vector2(1.0f / sizeX, 1.0f / sizeY);
          const Vector2& embossDirection   = parameters.embossDirection;
          const float    embossStrength    = parameters.embossStrength;
          const Vector4& embossLightColor  = parameters.embossLightColor;
          const Vector4& embossShadowColor = parameters.embossShadowColor;

          renderer.RegisterProperty("uEmbossSize", embossSize);
          renderer.RegisterProperty("uEmbossDirection", embossDirection);
          renderer.RegisterProperty("uEmbossStrength", embossStrength);
          renderer.RegisterProperty("uEmbossLightColor", embossLightColor);
          renderer.RegisterProperty("uEmbossShadowColor", embossShadowColor);
        }

        if(renderer != mImpl->mRenderer)
        {
          // Set constraint for text label's color for non-default renderers.
          if(mAnimatableTextColorPropertyIndex != Property::INVALID_INDEX)
          {
            // Register unique property, or get property for default renderer.
            Property::Index index = renderer.RegisterUniqueProperty("uTextColorAnimatable", defaultColor);

            // Create constraint for the animatable text's color Property with uTextColorAnimatable in the renderer.
            if(index != Property::INVALID_INDEX)
            {
              Constraint colorConstraint = Constraint::New<Vector4>(renderer, index, TextColorConstraint);
              colorConstraint.AddSource(Source(control, mAnimatableTextColorPropertyIndex));
              colorConstraint.SetApplyRate(mIsConstraintAppliedAlways ? Dali::Constraint::APPLY_ALWAYS
                                                                      : Dali::Constraint::APPLY_ONCE);
              Dali::Integration::ConstraintSetInternalTag(colorConstraint, TEXT_VISUAL_COLOR_CONSTRAINT_TAG);
              colorConstraint.Apply();

              mColorConstraintList.push_back(colorConstraint);
            }

            // Make zero if the alpha value of text color is zero to skip rendering text
            // VisualRenderer::Property::OPACITY uses same animatable property internally.
            Constraint opacityConstraint =
              Constraint::New<float>(renderer, Dali::DevelRenderer::Property::OPACITY, OpacityConstraint);
            opacityConstraint.AddSource(Source(control, mAnimatableTextColorPropertyIndex));
            opacityConstraint.AddSource(Source(mImpl->mRenderer, mTextRequireRenderPropertyIndex));
            opacityConstraint.SetApplyRate(mIsConstraintAppliedAlways ? Dali::Constraint::APPLY_ALWAYS
                                                                      : Dali::Constraint::APPLY_ONCE);
            Dali::Integration::ConstraintSetInternalTag(opacityConstraint, TEXT_VISUAL_OPACITY_CONSTRAINT_TAG);
            opacityConstraint.Apply();

            mOpacityConstraintList.push_back(opacityConstraint);
          }
        }
      }
    }

    // Publish blur before client callbacks and replacement placement delivery.
    // The ordinary textures/timing above remain a complete fallback if any
    // optional plane or capability check fails.
    if(renderInfo.revealBlur && textRevealEnabled && !renderInfo.isEmbossEnabled && !isHeightTiling)
    {
      const auto& prepared           = *renderInfo.revealBlur;
      const auto& options            = prepared.options;
      Ui::View    owner              = Ui::View::DownCast(control);
      const auto* latestReveal       = GetTextVisualRevealData(mRevealData);
      const bool  currentReplacement = !parameters.replacementSourceSnapshot.hasValidReplacementSource ||
                                      (IsCurrentInlineReplacementRender(owner, renderInfo.replacementLayoutGeneration) &&
                                       renderInfo.replacementSourceRevision == mController->GetReplacementSourceSnapshot().sourceRevision);
      if(owner && latestReveal && latestReveal->revision == parameters.textRevealRevision &&
         mController->IsAsyncRendering() && currentReplacement &&
         latestReveal->blurRadius > 0.0f && latestReveal->blurDurationRatio > 0.0f &&
         options.controlSize == textControlSize &&
         options.radius == ResolveRevealBlurRadius(latestReveal->blurRadius * Ui::Extension::View::GetEffectiveLayoutScale(GetImpl(owner))) &&
         options.durationRatio == latestReveal->blurDurationRatio &&
         options.stagger == latestReveal->sequenceStaggerRatio &&
         options.perLine == (latestReveal->sequence == Text::Internal::Reveal::Sequence::PER_LINE) &&
         PublishPreparedRevealBlur(control, prepared, renderInfo.replacementSourceRevision, renderInfo.replacementRevealTimings))
      {
        renderInfo.replacementRevealTimings = prepared.timings;
        renderInfo.textRevealFadeDuration   = prepared.fadeDuration;
      }
    }
    renderInfo.revealBlur.reset();

    // Allocation/attachment above can invoke application code. Do not deliver
    // the old result's image timings or completion after a newer publication.
    const auto* publishedReveal = GetTextVisualRevealData(mRevealData);
    if(!Dali::Adaptor::IsAvailable() || mTextLoadingTaskId != publicationTaskId ||
       mController->GetRenderRevision() != publicationRevision ||
       parameters.textRevealRevision != (publishedReveal ? publishedReveal->revision : 0u) ||
       !mController->IsAsyncRendering() || mControl.GetHandle() != control || !hasCurrentGradientScale())
    {
      return;
    }

    if(mAsyncTextInterface && parameters.isMarqueeEnabled)
    {
      mAsyncTextInterface->AsyncInitializeMarquee(renderInfo);
    }

    if(mAsyncTextInterface &&
       (parameters.isTextFitEnabled || parameters.isTextFitCandidatesEnabled))
    {
      if(parameters.isTextFitCandidatesEnabled)
      {
        mController->SetCurrentLineSize(parameters.minLineSize);
      }
      mAsyncTextInterface->AsyncTextFitChanged(parameters.fontSize);
    }

    if(mTextLoadingTaskId != publicationTaskId || !hasCurrentGradientScale())
    {
      return;
    }
    Ui::View owner = Ui::View::DownCast(control);
    if(IsCurrentInlineReplacementRender(owner, renderInfo.replacementLayoutGeneration))
    {
      const Text::ReplacementSourceSnapshot& currentSource = mController->GetReplacementSourceSnapshot();
      if(renderInfo.replacementSourceRevision == currentSource.sourceRevision &&
         renderInfo.replacementLayoutGeneration != 0u)
      {
        if(textRevealEnabled)
        {
          PublishReplacementRevealTimings(renderInfo.replacementRevealTimings,
                                          renderInfo.replacementSourceRevision);
        }
        else
        {
          ClearInlineReplacementReveal(owner);
        }
      }
    }

    // Retain rejected snapshots for Measure to release a manual request,
    // but do not let a completed USER_SPACE request affect later plain/BBOX
    // work. A callback above may already have dispatched a newer task.
    if(mAsyncRenderUsesUserSpaceGradient && mTextLoadingTaskId == publicationTaskId && !mIsTextLoadingTaskRunning)
    {
      mAsyncRenderUsesUserSpaceGradient = false;
    }
    if(wasCutoutRenderer || mIsCutoutRenderer)
    {
      UpdateCutoutBackgroundVisibility(owner);
    }
    if(mAsyncTextInterface)
    {
      mAsyncTextInterface->AsyncRenderFinished(std::move(renderInfo));
    }

    // A completion callback may request the next render. The result committed
    // above remains visible until that request publishes its own valid result.
    SetConstraintApplyAlways(mIsConstraintAppliedAlways, true);
    if(const auto* gradientData = GetTextVisualGradientData(mGradientData))
    {
      SetGradientAnimApplyAlways(gradientData->mGradientAnimApplyAlways, true);
      SetGradientOverlayAnimApplyAlways(gradientData->mGradientOverlayAnimApplyAlways, true);
    }
  }
  else
  {
    resourceStatus = Ui::Visual::ResourceStatus::FAILED;
  }

  // Signal to observers ( control ) that resources are ready. Must be all resources.
  ResourceReady(resourceStatus);
}

void TextVisual::SetAsyncTextInterface(Ui::Integration::Text::AsyncTextInterface* asyncTextInterface)
{
  mAsyncTextInterface = asyncTextInterface;
}

void TextVisual::SetTextGradientStyle(const Text::Internal::Gradient::Style& style)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData && !Text::Internal::Gradient::IsRenderable(style))
  {
    return;
  }

  gradientData                             = &GetOrCreateTextVisualGradientData(mGradientData);
  gradientData->mTextGradientStyle         = style;
  gradientData->mTextGradientMaskPixelData = PixelData();
  gradientData->mGradientRenderer          = VisualRenderer();
  gradientData->mHasGradientContext        = false;
  mRendererUpdateNeeded                    = true;

  if(IsOnScene())
  {
    UpdateRenderer();
  }
}

void TextVisual::SetTextGradientBoundsMode(Text::GradientBoundsMode mode)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData && mode == Text::GradientBoundsMode::CONTENT_BOUND)
  {
    return;
  }

  gradientData                          = &GetOrCreateTextVisualGradientData(mGradientData);
  gradientData->mTextGradientBoundsMode = mode;
  gradientData->mGradientRenderer       = VisualRenderer();
  gradientData->mHasGradientContext     = false;
  mRendererUpdateNeeded                 = true;

  if(IsOnScene())
  {
    UpdateRenderer();
  }
}

void TextVisual::SetTextGradientOverlayStyle(const Text::Internal::Gradient::Style& style)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData && !Text::Internal::Gradient::IsRenderable(style))
  {
    return;
  }

  gradientData = &GetOrCreateTextVisualGradientData(mGradientData);
  RemoveGradientOverlayAnimConstraints();
  gradientData->mTextGradientOverlayStyle  = style;
  gradientData->mGradientOverlayRenderer   = VisualRenderer();
  gradientData->mHasGradientOverlayContext = false;
  mRendererUpdateNeeded                    = true;

  if(IsOnScene())
  {
    UpdateRenderer();
  }
}

void TextVisual::SetTextGradientOverlayBoundsMode(Text::GradientBoundsMode mode)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData && mode == Text::GradientBoundsMode::CONTENT_BOUND)
  {
    return;
  }

  gradientData                                 = &GetOrCreateTextVisualGradientData(mGradientData);
  gradientData->mTextGradientOverlayBoundsMode = mode;
  gradientData->mGradientOverlayRenderer       = VisualRenderer();
  gradientData->mHasGradientOverlayContext     = false;
  mRendererUpdateNeeded                        = true;

  if(IsOnScene())
  {
    UpdateRenderer();
  }
}

void TextVisual::SetTextGradientOverlayMode(Text::GradientOverlayMode mode)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData && mode == Text::GradientOverlayMode::SRC_OVER)
  {
    return;
  }

  gradientData                           = &GetOrCreateTextVisualGradientData(mGradientData);
  gradientData->mTextGradientOverlayMode = mode;
  mRendererUpdateNeeded                  = true;

  if(IsOnScene())
  {
    UpdateRenderer();
  }
}

bool TextVisual::UsesDefaultMarqueeTextColor(bool containsColorGlyph, bool alphaChanged) const
{
  const auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(gradientData && Text::Internal::Gradient::IsRenderable(gradientData->mTextGradientStyle) &&
     !mController->IsEmbossEnabled())
  {
    // Color glyphs inside GradientSpan retain their fallback TextColor alpha.
    // The existing result identifies color glyphs, but not their intersection
    // with spans. Refresh this combination conservatively on alpha changes.
    const auto* spans = mController->GetLogicalTextModel()->GetGradientSpanModelData();
    return alphaChanged && containsColorGlyph && spans && !spans->characterRuns.Empty();
  }
  return mController->HasDefaultColorCharacters(alphaChanged && containsColorGlyph);
}

PixelData TextVisual::GetTextGradientMaskPixelData() const
{
  const auto* gradientData = GetTextVisualGradientData(mGradientData);
  return gradientData ? gradientData->mTextGradientMaskPixelData : PixelData();
}

void TextVisual::SetGradientAnimProperties(Property::Index startOffsetPropertyIndex)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData && startOffsetPropertyIndex == Property::INVALID_INDEX)
  {
    return;
  }

  gradientData       = &GetOrCreateTextVisualGradientData(mGradientData);
  const bool changed = gradientData->mGradientAnimOffsetIndex != startOffsetPropertyIndex;

  gradientData->mGradientAnimOffsetIndex = startOffsetPropertyIndex;

  if(changed)
  {
    RebindGradientAnimConstraints();
  }
}

void TextVisual::SetGradientOverlayAnimProperties(Property::Index startOffsetPropertyIndex)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData && startOffsetPropertyIndex == Property::INVALID_INDEX)
  {
    return;
  }

  gradientData       = &GetOrCreateTextVisualGradientData(mGradientData);
  const bool changed = gradientData->mGradientOverlayAnimOffsetIndex != startOffsetPropertyIndex;

  gradientData->mGradientOverlayAnimOffsetIndex = startOffsetPropertyIndex;

  if(changed)
  {
    RebindGradientOverlayAnimConstraints();
  }
}

void TextVisual::SetConstraintApplyAlways(bool applyAlways, bool notifyToConstraint)
{
  if(mIsConstraintAppliedAlways != applyAlways || notifyToConstraint)
  {
    mIsConstraintAppliedAlways = applyAlways;

    // Change apply rate only if it is scene on.
    if(mAnimatableTextColorPropertyIndex != Property::INVALID_INDEX && mControl.GetHandle())
    {
      auto colorBegin = mColorConstraintList.begin();
      if(colorBegin != mColorConstraintList.end() && *colorBegin != mColorConstraint &&
         colorBegin->GetTag() == TEXT_VISUAL_CUTOUT_BACKGROUND_CONSTRAINT_TAG)
      {
        ++colorBegin;
      }
      for(auto iter = colorBegin; iter != mColorConstraintList.end(); ++iter)
      {
        auto& constraint = *iter;
        if(constraint)
        {
          constraint.SetApplyRate(mIsConstraintAppliedAlways ? Dali::Constraint::APPLY_ALWAYS
                                                             : Dali::Constraint::APPLY_ONCE);
        }
      }
      for(auto& constraint : mOpacityConstraintList)
      {
        if(constraint)
        {
          constraint.SetApplyRate(mIsConstraintAppliedAlways ? Dali::Constraint::APPLY_ALWAYS
                                                             : Dali::Constraint::APPLY_ONCE);
        }
      }
    }
  }
}

void TextVisual::SetGradientAnimApplyAlways(bool applyAlways, bool notifyToConstraint)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData && !applyAlways)
  {
    return;
  }

  gradientData = &GetOrCreateTextVisualGradientData(mGradientData);
  if(gradientData->mGradientAnimApplyAlways != applyAlways || notifyToConstraint)
  {
    gradientData->mGradientAnimApplyAlways = applyAlways;

    if(mControl.GetHandle())
    {
      for(auto& constraint : gradientData->mGradientAnimConstraints)
      {
        if(constraint)
        {
          constraint.SetApplyRate(gradientData->mGradientAnimApplyAlways ? Dali::Constraint::APPLY_ALWAYS
                                                                         : Dali::Constraint::APPLY_ONCE);
        }
      }
    }
  }
}

void TextVisual::SetGradientOverlayAnimApplyAlways(bool applyAlways, bool notifyToConstraint)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData && !applyAlways)
  {
    return;
  }

  gradientData = &GetOrCreateTextVisualGradientData(mGradientData);
  if(gradientData->mGradientOverlayAnimApplyAlways != applyAlways || notifyToConstraint)
  {
    gradientData->mGradientOverlayAnimApplyAlways = applyAlways;

    if(mControl.GetHandle())
    {
      for(auto& constraint : gradientData->mGradientOverlayAnimConstraints)
      {
        if(constraint)
        {
          constraint.SetApplyRate(gradientData->mGradientOverlayAnimApplyAlways ? Dali::Constraint::APPLY_ALWAYS
                                                                                : Dali::Constraint::APPLY_ONCE);
        }
      }
    }
  }
}

void TextVisual::RemoveGradientAnimConstraints()
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData)
  {
    return;
  }

  for(auto& constraint : gradientData->mGradientAnimConstraints)
  {
    if(constraint)
    {
      constraint.Remove();
    }
  }
  gradientData->mGradientAnimConstraints.clear();
}

void TextVisual::RemoveGradientOverlayAnimConstraints()
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData)
  {
    return;
  }

  for(auto& constraint : gradientData->mGradientOverlayAnimConstraints)
  {
    if(constraint)
    {
      constraint.Remove();
    }
  }
  gradientData->mGradientOverlayAnimConstraints.clear();
}

void TextVisual::RebindGradientAnimConstraints()
{
  RemoveGradientAnimConstraints();

  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData ||
     !gradientData->mHasGradientContext ||
     !mTextShaderFeatureCache.IsEnabledAnyTextGradient() ||
     !gradientData->mGradientRenderer ||
     gradientData->mGradientAnimOffsetIndex == Property::INVALID_INDEX)
  {
    return;
  }

  const Text::Internal::Gradient::RenderData renderData =
    Text::Internal::Gradient::ResolveRenderData(gradientData->mTextGradientStyle,
                                                gradientData->mLastGradientBounds,
                                                gradientData->mLastGradientCoordSize);
  if(!renderData.enabled)
  {
    return;
  }

  if(mRendererList.size() > 1u)
  {
    ApplyGradientTiling(renderData, false);
    return;
  }

  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientRenderer, UNIFORM_TEXT_GRADIENT_START_POSITION_NAME, renderData.startPosition);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientRenderer, UNIFORM_TEXT_GRADIENT_END_POSITION_NAME, renderData.endPosition);
  const Property::Index startOffsetIndex =
    Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientRenderer, UNIFORM_TEXT_GRADIENT_START_OFFSET_NAME, renderData.startOffset);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientRenderer, UNIFORM_TEXT_GRADIENT_BOUNDS_NAME, renderData.bounds);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientRenderer, UNIFORM_TEXT_GRADIENT_EVALUATION_MODE_NAME, static_cast<float>(renderData.evaluationMode));
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientRenderer, UNIFORM_TEXT_GRADIENT_RADIAL_CENTER_NAME, renderData.radialCenter);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientRenderer, UNIFORM_TEXT_GRADIENT_EVALUATION_SCALE_NAME, renderData.GetEvaluationScale());
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientRenderer, UNIFORM_TEXT_GRADIENT_CONIC_CENTER_NAME, renderData.conicCenter);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientRenderer, UNIFORM_TEXT_GRADIENT_CONIC_SCALE_NAME, renderData.conicScale);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientRenderer, UNIFORM_TEXT_GRADIENT_CONIC_START_ANGLE_NAME, renderData.conicStartAngle);

  BindGradientAnimConstraints(gradientData->mGradientRenderer, startOffsetIndex);
}

void TextVisual::RebindGradientOverlayAnimConstraints()
{
  RemoveGradientOverlayAnimConstraints();

  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData ||
     !gradientData->mHasGradientOverlayContext ||
     !mTextShaderFeatureCache.IsEnabledTextGradientOverlay() ||
     !gradientData->mGradientOverlayRenderer ||
     gradientData->mGradientOverlayAnimOffsetIndex == Property::INVALID_INDEX)
  {
    return;
  }

  const Text::Internal::Gradient::RenderData renderData =
    Text::Internal::Gradient::ResolveRenderData(gradientData->mTextGradientOverlayStyle,
                                                gradientData->mLastGradientOverlayBounds,
                                                gradientData->mLastGradientOverlayCoordSize);
  if(!renderData.enabled)
  {
    return;
  }

  if(mRendererList.size() > 1u)
  {
    ApplyGradientTiling(renderData, true);
    return;
  }

  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_START_POSITION_NAME, renderData.startPosition);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_END_POSITION_NAME, renderData.endPosition);
  const Property::Index startOffsetIndex =
    Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_START_OFFSET_NAME, renderData.startOffset);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_BOUNDS_NAME, renderData.bounds);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_EVALUATION_MODE_NAME, static_cast<float>(renderData.evaluationMode));
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_RADIAL_CENTER_NAME, renderData.radialCenter);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_EVALUATION_SCALE_NAME, renderData.GetEvaluationScale());
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_CENTER_NAME, renderData.conicCenter);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_SCALE_NAME, renderData.conicScale);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_START_ANGLE_NAME, renderData.conicStartAngle);
  Text::Internal::Gradient::SetRendererProperty(gradientData->mGradientOverlayRenderer, UNIFORM_TEXT_GRADIENT_OVERLAY_MODE_NAME, static_cast<float>(gradientData->mTextGradientOverlayMode));

  BindGradientOverlayAnimConstraints(gradientData->mGradientOverlayRenderer, startOffsetIndex);
}

void TextVisual::BindGradientAnimConstraints(VisualRenderer& renderer,
                                             Property::Index startOffsetIndex)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  Actor control      = mControl.GetHandle();
  if(!gradientData || !control || gradientData->mGradientAnimOffsetIndex == Property::INVALID_INDEX)
  {
    return;
  }

  const auto applyRate = gradientData->mGradientAnimApplyAlways ? Dali::Constraint::APPLY_ALWAYS
                                                                : Dali::Constraint::APPLY_ONCE;

  if(gradientData->mGradientAnimOffsetIndex != Property::INVALID_INDEX)
  {
    Constraint constraint = Constraint::New<float>(renderer, startOffsetIndex, GradientOffsetConstraint);
    constraint.AddSource(Source(control, gradientData->mGradientAnimOffsetIndex));
    constraint.SetApplyRate(applyRate);
    Dali::Integration::ConstraintSetInternalTag(constraint, TEXT_VISUAL_GRADIENT_START_OFFSET_CONSTRAINT_TAG);
    constraint.Apply();
    gradientData->mGradientAnimConstraints.push_back(constraint);
  }
}

void TextVisual::BindGradientOverlayAnimConstraints(VisualRenderer& renderer,
                                                    Property::Index startOffsetIndex)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  Actor control      = mControl.GetHandle();
  if(!gradientData || !control || gradientData->mGradientOverlayAnimOffsetIndex == Property::INVALID_INDEX)
  {
    return;
  }

  const auto applyRate = gradientData->mGradientOverlayAnimApplyAlways ? Dali::Constraint::APPLY_ALWAYS
                                                                       : Dali::Constraint::APPLY_ONCE;

  if(gradientData->mGradientOverlayAnimOffsetIndex != Property::INVALID_INDEX)
  {
    Constraint constraint = Constraint::New<float>(renderer, startOffsetIndex, GradientOffsetConstraint);
    constraint.AddSource(Source(control, gradientData->mGradientOverlayAnimOffsetIndex));
    constraint.SetApplyRate(applyRate);
    Dali::Integration::ConstraintSetInternalTag(constraint, TEXT_VISUAL_GRADIENT_OVERLAY_START_OFFSET_CONSTRAINT_TAG);
    constraint.Apply();
    gradientData->mGradientOverlayAnimConstraints.push_back(constraint);
  }
}

void TextVisual::ConfigureTextReveal(Text::Internal::Reveal::Unit            unit,
                                     float                                   fadeDurationRatio,
                                     Property::Index                         progressPropertyIndex,
                                     uint64_t                                revision,
                                     Text::Internal::Reveal::Sequence        sequence,
                                     float                                   sequenceStaggerRatio,
                                     float                                   blurRadius,
                                     float                                   blurDurationRatio,
                                     Ui::Integration::Text::Reveal::BlurMode blurMode)
{
  sequence             = unit == Text::Internal::Reveal::Unit::DISABLED ? Text::Internal::Reveal::Sequence::WHOLE_TEXT : sequence;
  sequenceStaggerRatio = unit == Text::Internal::Reveal::Unit::DISABLED ? 0.0f : sequenceStaggerRatio;
  auto* data           = GetTextVisualRevealData(mRevealData);
  if(!data)
  {
    if(unit == Text::Internal::Reveal::Unit::DISABLED)
    {
      return;
    }
  }
  else if(data->unit == unit &&
          data->sequence == sequence &&
          Equals(data->fadeDurationRatio, fadeDurationRatio) &&
          Equals(data->sequenceStaggerRatio, sequenceStaggerRatio) &&
          Equals(data->blurRadius, blurRadius) &&
          Equals(data->blurDurationRatio, blurDurationRatio) &&
          data->blurMode == blurMode &&
          data->progressPropertyIndex == progressPropertyIndex &&
          data->revision == revision)
  {
    return;
  }

  data                        = &GetOrCreateTextVisualRevealData(mRevealData);
  data->unit                  = unit;
  data->sequence              = sequence;
  data->fadeDurationRatio     = fadeDurationRatio;
  data->sequenceStaggerRatio  = sequenceStaggerRatio;
  data->blurRadius            = blurRadius;
  data->blurDurationRatio     = blurDurationRatio;
  data->blurMode              = blurMode;
  data->progressPropertyIndex = progressPropertyIndex;
  data->revision              = revision;
  mRendererUpdateNeeded       = true;
  if(unit == Text::Internal::Reveal::Unit::DISABLED)
  {
    RemoveTextRevealConstraints();
    data->fadeDuration = 0.0f;
  }

  if(IsOnScene())
  {
    if(mController->IsAsyncRendering() && unit != Text::Internal::Reveal::Unit::DISABLED &&
       !mController->IsMarqueeEnabled() && !mIsCutoutRenderer &&
       (!mTextShaderFeatureCache.IsEnabledTextReveal() || data->constraints.empty()))
    {
      // Keep the previous publication until the async replacement is ready.
      // A full fade with simultaneous sequence starts has opacity == progress
      // for every text unit, so it needs no glyph metadata. Bind that exact
      // foreground fade immediately, including when an animation starts in
      // this event. Blur itself still needs the prepared worker payload.
      // Other schedules can only reuse ordinary text at the visible endpoint.
      Actor owner = mControl.GetHandle();
      if(owner)
      {
        // Renderer opacity must not fade decoration planes with the foreground.
        const bool fullFade = fadeDurationRatio == 1.0f &&
                              (sequence == Text::Internal::Reveal::Sequence::WHOLE_TEXT || sequenceStaggerRatio == 0.0f) &&
                              !mTextShaderFeatureCache.IsEnabledStyle() && !mTextShaderFeatureCache.IsEnabledOverlay();
        if((fullFade || !mTextShaderFeatureCache.IsEnabledTextReveal()) && progressPropertyIndex != Property::INVALID_INDEX)
        {
          if(mTextShaderFeatureCache.IsEnabledTextReveal())
          {
            // None may itself still be pending. Its old metadata has lost its
            // progress binding; recover the ordinary foreground from those
            // same textures instead of discarding the only visible result.
            RemoveRuntimeRevealBlur(data->runtimeBlur, owner);
            auto featureBuilder = mTextShaderFeatureCache;
            featureBuilder.EnableTextReveal(false);
            auto shader = GetTextShader(mFactoryCache, featureBuilder);
            for(auto& renderer : mRendererList)
            {
              renderer.SetShader(shader);
            }
          }
          RemoveTextRevealConstraints();
          for(auto& renderer : mRendererList)
          {
            Constraint constraint = Constraint::New<float>(renderer, Dali::DevelRenderer::Property::OPACITY,
                                                           [fullFade](float& opacity, const PropertyInputContainer& inputs)
            {
              const float progress = Text::Internal::Reveal::ResolveRenderProgress(inputs[0]->GetFloat());
              opacity *= fullFade ? progress : (progress == 1.0f ? 1.0f : 0.0f);
            });
            constraint.AddSource(Source(owner, progressPropertyIndex));
            constraint.SetRemoveAction(Constraint::DISCARD);
            constraint.SetApplyRate(Constraint::APPLY_ALWAYS);
            Dali::Integration::ConstraintSetInternalTag(constraint, TEXT_VISUAL_REVEAL_PROGRESS_CONSTRAINT_TAG);
            constraint.Apply();
            data->pendingConstraints.push_back(constraint);
          }
        }
        else
        {
          // None -> Reveal before the None publication has completed has no
          // usable progress binding, even if the old shader has metadata.
          RemoveRenderer(owner, true);
        }
      }
    }
    UpdateRenderer();
  }
}

void TextVisual::RemoveTextRevealConstraints()
{
  auto* data = GetTextVisualRevealData(mRevealData);
  if(!data)
  {
    return;
  }

  for(auto& constraint : data->constraints)
  {
    if(constraint)
    {
      constraint.Remove();
      constraint.Reset();
    }
  }
  data->constraints.clear();
  for(auto& constraint : data->pendingConstraints)
  {
    constraint.Remove();
  }
  data->pendingConstraints.clear();
}

void TextVisual::BindTextRevealConstraint(VisualRenderer& renderer)
{
  auto* data    = GetTextVisualRevealData(mRevealData);
  Actor control = mControl.GetHandle();
  if(!data || !control || data->progressPropertyIndex == Property::INVALID_INDEX || !renderer)
  {
    return;
  }

  // RegisterUniqueProperty deliberately skips the name lookup and would add a
  // duplicate uniform on every renderer rebuild. Reuse the named properties so
  // the constraint and shader always address the same index. Initializing from
  // the source also prevents a rebuilt renderer from flashing progress zero.
  const Property::Index progressIndex =
    renderer.RegisterProperty(UNIFORM_TEXT_REVEAL_PROGRESS_NAME,
                              control.GetCurrentProperty<float>(data->progressPropertyIndex));
  renderer.RegisterProperty(UNIFORM_TEXT_REVEAL_FADE_DURATION_NAME, data->fadeDuration);
  if(progressIndex == Property::INVALID_INDEX)
  {
    return;
  }

  Constraint constraint = Constraint::New<float>(renderer, progressIndex, GradientOffsetConstraint);
  constraint.AddSource(Source(control, data->progressPropertyIndex));
  constraint.SetApplyRate(Dali::Constraint::APPLY_ALWAYS);
  Dali::Integration::ConstraintSetInternalTag(constraint, TEXT_VISUAL_REVEAL_PROGRESS_CONSTRAINT_TAG);
  constraint.Apply();
  data->constraints.push_back(constraint);
}

Text::Internal::Reveal::Plan TextVisual::BuildTextRevealSourcePlan(bool includeImageReplacements)
{
  auto* data = GetTextVisualRevealData(mRevealData);
  DALI_ASSERT_ALWAYS(data && data->unit != Text::Internal::Reveal::Unit::DISABLED);

  const Text::ModelInterface&            model             = *mController->GetRenderTextModel();
  const Text::ReplacementRenderState&    replacementState  = mController->GetReplacementRenderState();
  const Text::ReplacementSourceSnapshot& replacementSource = mController->GetReplacementSourceSnapshot();
  const bool                             canIncludeImages  = includeImageReplacements && replacementSource.hasValidReplacementSource &&
                                replacementState.processingModel && replacementState.projection.HasReplacements();
  if(data->unit == Text::Internal::Reveal::Unit::WORD)
  {
    if(!data->segmentation)
    {
      // Segmentation::Get() depends on the UI-thread SingletonService and is
      // invalid on adaptor worker threads. Own an explicit instance instead.
      data->segmentation = TextAbstraction::Segmentation::New();
    }
    if(canIncludeImages)
    {
      return Text::Internal::Reveal::BuildPlanWithImageReplacements(model,
                                                                    data->unit,
                                                                    data->fadeDurationRatio,
                                                                    data->segmentation,
                                                                    replacementSource,
                                                                    replacementState.placements);
    }
    return Text::Internal::Reveal::BuildPlan(model, data->unit, data->fadeDurationRatio, data->segmentation);
  }
  if(canIncludeImages)
  {
    return Text::Internal::Reveal::BuildPlanWithImageReplacements(model,
                                                                  data->unit,
                                                                  data->fadeDurationRatio,
                                                                  data->segmentation,
                                                                  replacementSource,
                                                                  replacementState.placements);
  }
  if(data->unit == Text::Internal::Reveal::Unit::PIXEL)
  {
    return Text::Internal::Reveal::BuildPixelPlan(model, data->fadeDurationRatio);
  }
  if(data->unit == Text::Internal::Reveal::Unit::LINE)
  {
    return Text::Internal::Reveal::BuildLinePlan(model, data->fadeDurationRatio);
  }
  return Text::Internal::Reveal::BuildCharacterPlan(model, data->fadeDurationRatio);
}

Text::Internal::Reveal::Plan TextVisual::BuildFinalTextRevealPlan(
  Vector<Text::ReplacementRevealTiming>& replacementTimings,
  uint64_t&                              replacementSourceRevision)
{
  auto* data = GetTextVisualRevealData(mRevealData);
  DALI_ASSERT_ALWAYS(data && data->unit != Text::Internal::Reveal::Unit::DISABLED);

  replacementTimings.Clear();
  replacementSourceRevision                                       = 0u;
  const Text::ReplacementRenderState&    replacementState         = mController->GetReplacementRenderState();
  const Text::ReplacementSourceSnapshot& replacementSource        = mController->GetReplacementSourceSnapshot();
  const bool                             hasReplacementProjection = replacementSource.hasValidReplacementSource &&
                                        replacementState.processingModel &&
                                        replacementState.projection.HasReplacements();
  auto sourcePlan = BuildTextRevealSourcePlan(hasReplacementProjection);
  auto finalPlan  = mTypesetter->CreateFinalRevealPlan(sourcePlan,
                                                       data->unit,
                                                       data->sequence,
                                                       data->sequenceStaggerRatio);
  if(hasReplacementProjection)
  {
    replacementSourceRevision = replacementSource.sourceRevision;
    if(!mTypesetter->ExtractReplacementRevealTimings(finalPlan,
                                                     replacementSource,
                                                     replacementState.placements,
                                                     replacementTimings))
    {
      replacementTimings.Clear();
      sourcePlan = BuildTextRevealSourcePlan(false);
      finalPlan  = mTypesetter->CreateFinalRevealPlan(sourcePlan,
                                                      data->unit,
                                                      data->sequence,
                                                      data->sequenceStaggerRatio);
    }
  }
  return finalPlan;
}

void TextVisual::PublishReplacementRevealTimings(
  const Vector<Text::ReplacementRevealTiming>& timings,
  uint64_t                                     sourceRevision)
{
  Actor    control = mControl.GetHandle();
  auto*    data    = GetTextVisualRevealData(mRevealData);
  Ui::View owner   = Ui::View::DownCast(control);

  const Text::ReplacementSourceSnapshot& currentSource = mController->GetReplacementSourceSnapshot();
  if(!data || data->unit == Text::Internal::Reveal::Unit::DISABLED ||
     sourceRevision == 0u || sourceRevision != currentSource.sourceRevision || timings.Empty())
  {
    ClearInlineReplacementReveal(owner);
    return;
  }
  PublishInlineReplacementRevealTimings(owner,
                                        timings,
                                        sourceRevision,
                                        data->progressPropertyIndex);
}

bool TextVisual::PrepareAsyncSizeComputationRequest(Text::AsyncTextParameters& parameters)
{
  switch(parameters.requestType)
  {
    case Ui::Integration::Text::Async::COMPUTE_NATURAL_SIZE:
    {
      if(mIsNaturalSizeTaskRunning)
      {
        Text::AsyncTextManager::Get().RequestCancel(mNaturalSizeTaskId);
      }
      mIsNaturalSizeTaskRunning        = true;
      mNaturalSizeMaximumLinesRevision = parameters.maximumNumberOfLinesRevision;
      return true;
    }
    case Ui::Integration::Text::Async::COMPUTE_HEIGHT_FOR_WIDTH:
    {
      if(mIsHeightForWidthTaskRunning)
      {
        Text::AsyncTextManager::Get().RequestCancel(mHeightForWidthTaskId);
      }
      mIsHeightForWidthTaskRunning        = true;
      mHeightForWidthMaximumLinesRevision = parameters.maximumNumberOfLinesRevision;
      return true;
    }
    default:
    {
      DALI_LOG_ERROR("Unexpected request type : %d\n", parameters.requestType);
      return false;
    }
  }
}

void TextVisual::StoreAsyncSizeTaskId(Ui::Integration::Text::Async::RequestType requestType, uint32_t taskId)
{
  switch(requestType)
  {
    case Ui::Integration::Text::Async::COMPUTE_NATURAL_SIZE:
    {
      mNaturalSizeTaskId = taskId;
      break;
    }
    case Ui::Integration::Text::Async::COMPUTE_HEIGHT_FOR_WIDTH:
    {
      mHeightForWidthTaskId = taskId;
      break;
    }
    default:
    {
      // requestType was validated by PrepareAsyncSizeComputationRequest().
      break;
    }
  }
}

void TextVisual::RequestAsyncSizeComputation(Text::AsyncTextParameters& parameters)
{
  if(!PrepareAsyncSizeComputationRequest(parameters))
  {
    return;
  }

  const auto     requestType = parameters.requestType;
  const uint32_t taskId      = Text::AsyncTextManager::Get().RequestLoad(parameters, this);
  StoreAsyncSizeTaskId(requestType, taskId);
}

void TextVisual::RequestAsyncSizeComputationOwned(Text::AsyncTextParameters&& parameters)
{
  if(!PrepareAsyncSizeComputationRequest(parameters))
  {
    return;
  }

  const auto     requestType = parameters.requestType;
  const uint32_t taskId      = Text::AsyncTextManager::Get().RequestLoad(std::move(parameters), this);
  StoreAsyncSizeTaskId(requestType, taskId);
}

void TextVisual::CancelAsyncRender(Ui::Integration::Visual::Base visual)
{
  TextVisual& visualObject                       = GetVisualObject(visual);
  visualObject.mAsyncRenderUsesUserSpaceGradient = false;
  if(visualObject.mIsTextLoadingTaskRunning)
  {
    Text::AsyncTextManager::Get().RequestCancel(visualObject.mTextLoadingTaskId);
    visualObject.mIsTextLoadingTaskRunning = false;
  }
  // A completion callback may already be publishing with the running flag
  // cleared. Invalidate its ownership as well as cancelling queued work.
  visualObject.mTextLoadingTaskId = 0u;
}

void TextVisual::CancelAsyncRequests(Ui::Integration::Visual::Base visual)
{
  CancelAsyncRender(visual);
  TextVisual& visualObject = GetVisualObject(visual);
  if(visualObject.mIsNaturalSizeTaskRunning)
  {
    Text::AsyncTextManager::Get().RequestCancel(visualObject.mNaturalSizeTaskId);
    visualObject.mIsNaturalSizeTaskRunning = false;
  }
  if(visualObject.mIsHeightForWidthTaskRunning)
  {
    Text::AsyncTextManager::Get().RequestCancel(visualObject.mHeightForWidthTaskId);
    visualObject.mIsHeightForWidthTaskRunning = false;
  }
}

bool TextVisual::PrepareAsyncRendererRequest(Actor& control, Text::AsyncTextParameters& parameters)
{
  if(!Dali::Adaptor::IsAvailable())
  {
    RemoveRenderer(control, true);
    return false;
  }
  if((fabsf(parameters.textWidth) < Math::MACHINE_EPSILON_1000) ||
     (fabsf(parameters.textHeight) < Math::MACHINE_EPSILON_1000) ||
     (parameters.text.empty() && !parameters.isCutoutEnabled))
  {
    mAsyncRenderUsesUserSpaceGradient = false;
    if(mIsTextLoadingTaskRunning)
    {
      Text::AsyncTextManager::Get().RequestCancel(mTextLoadingTaskId);
      mIsTextLoadingTaskRunning = false;
    }
    mTextLoadingTaskId = 0u;

    // Empty requests publish removal here without dispatching a worker.
    const bool wasCutoutRenderer = mIsCutoutRenderer;
    RemoveRenderer(control, true);
    if(wasCutoutRenderer)
    {
      UpdateCutoutBackgroundVisibility(Ui::View::DownCast(control));
    }

    // Nothing else to do if the relayout size is zero.
    ResourceReady(Ui::Visual::ResourceStatus::READY);

    if(mAsyncTextInterface)
    {
      Text::AsyncTextRenderInfo renderInfo;
      if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_SIZE)
      {
        renderInfo.renderedSize = Size(parameters.textWidth, parameters.textHeight);
      }
      else if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_WIDTH)
      {
        renderInfo.renderedSize = Size(parameters.textWidth, 0.0f);
      }
      else if(parameters.requestType == Ui::Integration::Text::Async::RENDER_FIXED_HEIGHT)
      {
        renderInfo.renderedSize = Size(0.0f, parameters.textHeight);
      }
      else
      {
        renderInfo.renderedSize = Size::ZERO;
      }

      mAsyncTextInterface->AsyncRenderFinished(std::move(renderInfo));
    }

    return false;
  }

  // Get the maximum texture size.
  const int maxTextureSize = Dali::GetMaxTextureSize();

  if(parameters.textWidth > maxTextureSize && (!parameters.isCutoutEnabled || parameters.isMarqueeEnabled))
  {
    DALI_LOG_DEBUG_INFO(
      "layoutSize(%f) > maxTextureSize(%d): To guarantee the behavior of Texture::New, layoutSize must not be bigger "
      "than maxTextureSize\n",
      parameters.textWidth, maxTextureSize);
    parameters.textWidth = static_cast<float>(maxTextureSize);
  }

  // This does not mean whether task is actually running or waiting.
  // It is whether text visual received a completion callback after requesting a task.
  if(mIsTextLoadingTaskRunning)
  {
    Text::AsyncTextManager::Get().RequestCancel(mTextLoadingTaskId);
  }

  parameters.hasUserSpaceGradient   = UsesUserSpaceGradient();
  mAsyncRenderUsesUserSpaceGradient = parameters.hasUserSpaceGradient;

  mIsTextLoadingTaskRunning        = true;
  mTextLoadingMaximumLinesRevision = parameters.maximumNumberOfLinesRevision;

  return true;
}

bool TextVisual::UpdateAsyncRenderer(Text::AsyncTextParameters& parameters)
{
  Actor control = mControl.GetHandle();
  if(!control)
  {
    // Nothing to do.
    ResourceReady(Ui::Visual::ResourceStatus::READY);
    return false;
  }

  if(PrepareAsyncRendererRequest(control, parameters))
  {
    mTextLoadingTaskId = Text::AsyncTextManager::Get().RequestLoad(parameters, this);
  }

  return true;
}

bool TextVisual::UpdateAsyncRendererOwned(Text::AsyncTextParameters&& parameters)
{
  Actor control = mControl.GetHandle();
  if(!control)
  {
    // Nothing to do.
    ResourceReady(Ui::Visual::ResourceStatus::READY);
    return false;
  }

  if(PrepareAsyncRendererRequest(control, parameters))
  {
    mTextLoadingTaskId = Text::AsyncTextManager::Get().RequestLoad(std::move(parameters), this);
  }

  return true;
}

bool TextVisual::IsTextGradientCompositionSupported(const Vector2& size, bool hasMultipleTextColors,
                                                    bool containsColorGlyph, bool styleBlocksTextGradient,
                                                    bool isOverlayStyle, bool embossEnabled, bool isHeightTiling,
                                                    bool isMarqueeEnabled, bool isCutoutEnabled) const
{
  (void)isOverlayStyle;
  (void)isMarqueeEnabled;

  const auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData || !Text::Internal::Gradient::IsRenderable(gradientData->mTextGradientStyle))
  {
    return false;
  }

  if((isHeightTiling && isMarqueeEnabled) || isCutoutEnabled)
  {
    return false;
  }

  if(hasMultipleTextColors || containsColorGlyph || styleBlocksTextGradient || embossEnabled)
  {
    return false;
  }

  if(size.width < Math::MACHINE_EPSILON_1000 || size.height < Math::MACHINE_EPSILON_1000)
  {
    return false;
  }

  return true;
}

bool TextVisual::IsTextGradientMixedCompositionSupported(const Vector2& size, bool hasMultipleTextColors,
                                                         bool containsColorGlyph, bool styleBlocksTextGradient,
                                                         bool styleTextureEnabled, bool isOverlayStyle,
                                                         bool embossEnabled,
                                                         bool isMarqueeEnabled, bool isCutoutEnabled) const
{
  (void)styleTextureEnabled;
  (void)isOverlayStyle;

  const auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData || !Text::Internal::Gradient::IsRenderable(gradientData->mTextGradientStyle))
  {
    return false;
  }

  if(isMarqueeEnabled || isCutoutEnabled)
  {
    return false;
  }

  if(!(hasMultipleTextColors || containsColorGlyph) ||
     styleBlocksTextGradient ||
     embossEnabled)
  {
    return false;
  }

  if(size.width < Math::MACHINE_EPSILON_1000 || size.height < Math::MACHINE_EPSILON_1000)
  {
    return false;
  }

  return true;
}

bool TextVisual::IsTextGradientOverlayCompositionSupported(const Vector2& size,
                                                           bool isMarqueeEnabled, bool isCutoutEnabled) const
{
  const auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData || !Text::Internal::Gradient::IsRenderable(gradientData->mTextGradientOverlayStyle))
  {
    return false;
  }

  if(isMarqueeEnabled || isCutoutEnabled)
  {
    return false;
  }

  if(size.width < Math::MACHINE_EPSILON_1000 || size.height < Math::MACHINE_EPSILON_1000)
  {
    return false;
  }

  return true;
}

Vector4 TextVisual::CalculateGradientContentBounds(const Vector2& textureSize) const
{
  const Text::ModelInterface* const textModel = mController->GetRenderTextModel();
  return Text::Internal::CalculateGradientContentBounds(textureSize,
                                                        textModel->GetLayoutSize(),
                                                        textModel->GetLines(),
                                                        textModel->GetNumberOfLines(),
                                                        textModel->GetVerticalAlignment());
}

Vector4 TextVisual::ResolveTextGradientBounds(const Vector2& textureSize, const Vector4& contentBounds) const
{
  const auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(gradientData && gradientData->mTextGradientBoundsMode == Text::GradientBoundsMode::VIEW_BOUND)
  {
    Vector2 visualOffset = Vector2::ZERO;
    if(mImpl->mTransform)
    {
      visualOffset = mImpl->mTransform->mOffset;
    }

    return Text::Internal::CalculateGradientViewBounds(textureSize, mImpl->mControlSize, visualOffset);
  }

  return contentBounds;
}

Vector4 TextVisual::ResolveTextGradientOverlayBounds(const Vector2& textureSize, const Vector4& contentBounds) const
{
  const auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(gradientData && gradientData->mTextGradientOverlayBoundsMode == Text::GradientBoundsMode::VIEW_BOUND)
  {
    Vector2 visualOffset = Vector2::ZERO;
    if(mImpl->mTransform)
    {
      visualOffset = mImpl->mTransform->mOffset;
    }

    return Text::Internal::CalculateGradientViewBounds(textureSize, mImpl->mControlSize, visualOffset);
  }

  return contentBounds;
}

bool TextVisual::UsesUserSpaceGradient() const
{
  const auto* gradientData  = GetTextVisualGradientData(mGradientData);
  const auto  usesUserSpace = [](const Text::Internal::Gradient::Style& style)
  {
    return style.units == Ui::Gradient::Units::USER_SPACE && Text::Internal::Gradient::IsRenderable(style);
  };
  if(gradientData && (usesUserSpace(gradientData->mTextGradientStyle) || usesUserSpace(gradientData->mTextGradientOverlayStyle)))
  {
    return true;
  }
  const auto* spans = mController->GetLogicalTextModel()->GetGradientSpanModelData();
  if(spans)
  {
    for(const auto& paint : spans->paints)
    {
      if(usesUserSpace(paint.style))
      {
        return true;
      }
    }
  }
  return false;
}

void TextVisual::ApplyTextGradientUniforms(VisualRenderer& renderer, const Vector2& textureSize, const Vector4& textBounds, float uiScale)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData)
  {
    return;
  }

  const Vector2                              coordinateSize = Text::Internal::ResolveGradientCoordinateSize(gradientData->mTextGradientStyle.units, textureSize, uiScale);
  const Text::Internal::Gradient::RenderData renderData =
    Text::Internal::Gradient::ResolveRenderData(gradientData->mTextGradientStyle, textBounds, coordinateSize);
  if(!renderData.enabled)
  {
    return;
  }

  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_START_POSITION_NAME, renderData.startPosition);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_END_POSITION_NAME, renderData.endPosition);
  const Property::Index startOffsetIndex =
    Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_START_OFFSET_NAME, renderData.startOffset);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_BOUNDS_NAME, renderData.bounds);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_EVALUATION_MODE_NAME, static_cast<float>(renderData.evaluationMode));
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_RADIAL_CENTER_NAME, renderData.radialCenter);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_EVALUATION_SCALE_NAME, renderData.GetEvaluationScale());
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_CONIC_CENTER_NAME, renderData.conicCenter);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_CONIC_SCALE_NAME, renderData.conicScale);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_CONIC_START_ANGLE_NAME, renderData.conicStartAngle);

  gradientData->mGradientRenderer      = renderer;
  gradientData->mLastGradientCoordSize = coordinateSize;
  gradientData->mLastGradientBounds    = renderData.bounds;
  gradientData->mHasGradientContext    = true;

  RemoveGradientAnimConstraints();
  BindGradientAnimConstraints(renderer, startOffsetIndex);
}

void TextVisual::ApplyTextGradientOverlayUniforms(VisualRenderer& renderer, const Vector2& textureSize, const Vector4& textBounds, float uiScale)
{
  auto* gradientData = GetTextVisualGradientData(mGradientData);
  if(!gradientData)
  {
    return;
  }

  const Vector2                              coordinateSize = Text::Internal::ResolveGradientCoordinateSize(gradientData->mTextGradientOverlayStyle.units, textureSize, uiScale);
  const Text::Internal::Gradient::RenderData renderData =
    Text::Internal::Gradient::ResolveRenderData(gradientData->mTextGradientOverlayStyle, textBounds, coordinateSize);
  if(!renderData.enabled)
  {
    return;
  }

  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_START_POSITION_NAME, renderData.startPosition);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_END_POSITION_NAME, renderData.endPosition);
  const Property::Index startOffsetIndex =
    Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_START_OFFSET_NAME, renderData.startOffset);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_BOUNDS_NAME, renderData.bounds);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_EVALUATION_MODE_NAME, static_cast<float>(renderData.evaluationMode));
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_RADIAL_CENTER_NAME, renderData.radialCenter);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_EVALUATION_SCALE_NAME, renderData.GetEvaluationScale());
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_CENTER_NAME, renderData.conicCenter);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_SCALE_NAME, renderData.conicScale);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_START_ANGLE_NAME, renderData.conicStartAngle);
  Text::Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_OVERLAY_MODE_NAME, static_cast<float>(gradientData->mTextGradientOverlayMode));

  gradientData->mGradientOverlayRenderer      = renderer;
  gradientData->mLastGradientOverlayCoordSize = coordinateSize;
  gradientData->mLastGradientOverlayBounds    = renderData.bounds;
  gradientData->mHasGradientOverlayContext    = true;

  RemoveGradientOverlayAnimConstraints();
  BindGradientOverlayAnimConstraints(renderer, startOffsetIndex);
}

bool TextVisual::ApplyTiledGradientUniforms(const Vector2& textureSize, const Vector4& contentBounds, float uiScale)
{
  auto& gradientData = *GetTextVisualGradientData(mGradientData);
  for(bool overlay : {false, true})
  {
    if(overlay ? !mTextShaderFeatureCache.IsEnabledTextGradientOverlay() : !mTextShaderFeatureCache.IsEnabledAnyTextGradient())
    {
      continue;
    }
    const auto&   style          = overlay ? gradientData.mTextGradientOverlayStyle : gradientData.mTextGradientStyle;
    const Vector2 coordinateSize = Text::Internal::ResolveGradientCoordinateSize(style.units, textureSize, uiScale);
    const Vector4 bounds         = overlay ? ResolveTextGradientOverlayBounds(textureSize, contentBounds) : ResolveTextGradientBounds(textureSize, contentBounds);
    const auto    renderData     = Text::Internal::Gradient::ResolveRenderData(style, bounds, coordinateSize);
    if(!renderData.enabled)
    {
      continue;
    }

    // Publish the full-text context before any property callback can replace it.
    if(overlay)
    {
      gradientData.mGradientOverlayRenderer      = mImpl->mRenderer;
      gradientData.mLastGradientOverlayCoordSize = coordinateSize;
      gradientData.mLastGradientOverlayBounds    = renderData.bounds;
      gradientData.mHasGradientOverlayContext    = true;
      RemoveGradientOverlayAnimConstraints();
    }
    else
    {
      gradientData.mGradientRenderer      = mImpl->mRenderer;
      gradientData.mLastGradientCoordSize = coordinateSize;
      gradientData.mLastGradientBounds    = renderData.bounds;
      gradientData.mHasGradientContext    = true;
      RemoveGradientAnimConstraints();
    }
    if(!ApplyGradientTiling(renderData, overlay))
    {
      return false;
    }
  }
  return true;
}

bool TextVisual::ApplyGradientTiling(const Text::Internal::Gradient::RenderData& renderData, bool overlay)
{
  auto&          gradientData  = *GetTextVisualGradientData(mGradientData);
  const Vector4  fullBounds    = renderData.bounds;
  VisualRenderer firstRenderer = overlay ? gradientData.mGradientOverlayRenderer : gradientData.mGradientRenderer;
  if(!firstRenderer)
  {
    return false;
  }

  TextVisualPtr    keepAlive(this);
  const Actor      control         = mControl.GetHandle();
  const auto       renderRevision  = mController->GetRenderRevision();
  const auto       tileCount       = mRendererList.size();
  const TextureSet firstTextureSet = firstRenderer.GetTextures();
  const auto       isTilingCurrent = [&](size_t tile, const VisualRenderer& renderer)
  {
    return mControl.GetHandle() == control && mController->GetRenderRevision() == renderRevision &&
           mRendererList.size() == tileCount && mRendererList[tile] == renderer &&
           mRendererList.front().GetTextures() == firstTextureSet;
  };

  static constexpr const char* baseProperties[] = {
    UNIFORM_TEXT_GRADIENT_START_POSITION_NAME,
    UNIFORM_TEXT_GRADIENT_END_POSITION_NAME,
    UNIFORM_TEXT_GRADIENT_START_OFFSET_NAME,
    UNIFORM_TEXT_GRADIENT_EVALUATION_MODE_NAME,
    UNIFORM_TEXT_GRADIENT_RADIAL_CENTER_NAME,
    UNIFORM_TEXT_GRADIENT_EVALUATION_SCALE_NAME,
    UNIFORM_TEXT_GRADIENT_CONIC_CENTER_NAME,
    UNIFORM_TEXT_GRADIENT_CONIC_SCALE_NAME,
    UNIFORM_TEXT_GRADIENT_CONIC_START_ANGLE_NAME};
  static constexpr const char* overlayProperties[] = {
    UNIFORM_TEXT_GRADIENT_OVERLAY_START_POSITION_NAME,
    UNIFORM_TEXT_GRADIENT_OVERLAY_END_POSITION_NAME,
    UNIFORM_TEXT_GRADIENT_OVERLAY_START_OFFSET_NAME,
    UNIFORM_TEXT_GRADIENT_OVERLAY_EVALUATION_MODE_NAME,
    UNIFORM_TEXT_GRADIENT_OVERLAY_RADIAL_CENTER_NAME,
    UNIFORM_TEXT_GRADIENT_OVERLAY_EVALUATION_SCALE_NAME,
    UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_CENTER_NAME,
    UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_SCALE_NAME,
    UNIFORM_TEXT_GRADIENT_OVERLAY_CONIC_START_ANGLE_NAME,
    UNIFORM_TEXT_GRADIENT_OVERLAY_MODE_NAME};
  const Property::Value values[] = {
    renderData.startPosition,
    renderData.endPosition,
    renderData.startOffset,
    static_cast<float>(renderData.evaluationMode),
    renderData.radialCenter,
    renderData.GetEvaluationScale(),
    renderData.conicCenter,
    renderData.conicScale,
    renderData.conicStartAngle,
    static_cast<float>(gradientData.mTextGradientOverlayMode)};
  const auto* properties      = overlay ? overlayProperties : baseProperties;
  const auto  propertyCount   = overlay ? sizeof(overlayProperties) / sizeof(overlayProperties[0])
                                        : sizeof(baseProperties) / sizeof(baseProperties[0]);
  const char* boundsName      = overlay ? UNIFORM_TEXT_GRADIENT_OVERLAY_BOUNDS_NAME : UNIFORM_TEXT_GRADIENT_BOUNDS_NAME;
  const char* startOffsetName = overlay ? UNIFORM_TEXT_GRADIENT_OVERLAY_START_OFFSET_NAME : UNIFORM_TEXT_GRADIENT_START_OFFSET_NAME;

  double fullHeight = 0.0;
  for(const auto& renderer : mRendererList)
  {
    fullHeight += renderer.GetTextures().GetTexture(0u).GetHeight();
  }
  double tileOffset = 0.0;
  for(size_t tile = 0u; tile < tileCount; ++tile)
  {
    // Uniform writes can synchronously retire or replace this tile publication.
    VisualRenderer renderer = mRendererList[tile];
    for(size_t i = 0u; i < propertyCount; ++i)
    {
      Text::Internal::Gradient::SetRendererProperty(renderer, properties[i], values[i]);
      if(!isTilingCurrent(tile, renderer))
      {
        return false;
      }
    }
    // Each tile needs its own constraint to follow the same animated source.
    const Property::Index startOffsetIndex = renderer.GetPropertyIndex(startOffsetName);
    if(overlay)
    {
      BindGradientOverlayAnimConstraints(renderer, startOffsetIndex);
    }
    else
    {
      BindGradientAnimConstraints(renderer, startOffsetIndex);
    }
    const double tileHeight = renderer.GetTextures().GetTexture(0u).GetHeight();
    // Match the fragment shader's denominator clamp before converting to tile UVs.
    // Width is unchanged by height tiling, so keep its authored rounding intact.
    // Keep cached full-text bounds unchanged so rebinding cannot accumulate tile offsets.
    Vector4 tileBounds = fullBounds;
    tileBounds.y       = static_cast<float>((static_cast<double>(fullBounds.y) * fullHeight - tileOffset) / tileHeight);
    tileBounds.w       = static_cast<float>(static_cast<double>(std::max(fullBounds.w, 0.000001f)) * fullHeight / tileHeight);
    Text::Internal::Gradient::SetRendererProperty(renderer, boundsName, tileBounds);
    if(!isTilingCurrent(tile, renderer))
    {
      return false;
    }
    tileOffset += tileHeight;
  }
  return true;
}

void TextVisual::AddRenderer(Actor& actor, const Vector2& size, bool hasMultipleTextColors, bool containsColorGlyph,
                             bool styleEnabled, bool styleTextureEnabled, bool styleBlocksTextGradient,
                             bool isOverlayStyle, bool embossEnabled, bool cutoutEnabled)
{
  std::optional<Text::GradientRasterContext> gradientContext;
  if(Text::Internal::RequiresGradientRasterContext(mController->GetRenderTextModel()->GetGradientSpanModelData()))
  {
    const Vector2 offset = mImpl->mTransform ? mImpl->mTransform->mOffset : Vector2::ZERO;
    gradientContext.emplace(Text::GradientRasterContext{size,
                                                        Text::Internal::CalculateGradientViewBounds(size, mImpl->mControlSize, offset), mController->GetUiScale()});
  }
  const auto* context = gradientContext ? &*gradientContext : nullptr;

  auto* revealData = GetTextVisualRevealData(mRevealData);

  // Get the maximum size.
  const int  maxTextureSize   = Dali::GetMaxTextureSize();
  const bool isMarqueeEnabled = mController->IsMarqueeEnabled();
  // A cropped cutout uses one full-control quad even when the canvas is tall.
  const bool isHeightTiling = size.height >= static_cast<float>(maxTextureSize) &&
                              !cutoutEnabled;
  const bool textGradientStyleBlocksComposition =
    styleBlocksTextGradient ||
    (isMarqueeEnabled && (styleTextureEnabled || isOverlayStyle));
  const bool textGradientCompositionEnabled =
    IsTextGradientCompositionSupported(size, hasMultipleTextColors, containsColorGlyph, textGradientStyleBlocksComposition,
                                       isOverlayStyle, embossEnabled, isHeightTiling,
                                       isMarqueeEnabled, cutoutEnabled);
  const bool textGradientMixedCompositionEnabled =
    IsTextGradientMixedCompositionSupported(size, hasMultipleTextColors, containsColorGlyph, textGradientStyleBlocksComposition,
                                            styleTextureEnabled, isOverlayStyle, embossEnabled,
                                            isMarqueeEnabled, cutoutEnabled);
  const bool textGradientOverlayCompositionEnabled =
    IsTextGradientOverlayCompositionSupported(size, isMarqueeEnabled, cutoutEnabled);
  const bool featureStyleEnabled =
    (textGradientCompositionEnabled || textGradientMixedCompositionEnabled) ? styleTextureEnabled
                                                                            : styleEnabled;
  const bool textRevealEnabled =
    revealData && revealData->unit != Text::Internal::Reveal::Unit::DISABLED &&
    !isMarqueeEnabled && !cutoutEnabled;
  if(revealData && revealData->unit != Text::Internal::Reveal::Unit::DISABLED && !textRevealEnabled)
  {
    DALI_LOG_DEBUG_INFO("Text::Reveal foreground rendering is disabled while marquee or cutout is active\n");
  }
  // CPU render-resource preparation only. Layout may already have run in
  // Label; actual GPU upload and ResourceReady callbacks are outside this scope.
  DALI_TEXT_TRACE_SCOPE(gTraceFilter, "DALI_TEXT_RENDER");

  RemoveTextRevealConstraints();
  if(!textRevealEnabled)
  {
    PublishReplacementRevealTimings({}, 0u);
  }

  TextVisualShaderFeature::FeatureBuilder featureBuilder;
  featureBuilder.EnableMultiColor(hasMultipleTextColors)
    .EnableEmoji(containsColorGlyph)
    .EnableStyle(featureStyleEnabled)
    .EnableOverlay(isOverlayStyle)
    .EnableEmboss(embossEnabled)
    .EnableTextGradient(textGradientCompositionEnabled)
    .EnableTextGradientMixed(textGradientMixedCompositionEnabled)
    .EnableTextGradientOverlay(textGradientOverlayCompositionEnabled)
    .EnableTextReveal(textRevealEnabled);

  Shader shader     = GetTextShader(mFactoryCache, featureBuilder);
  mIsCutoutRenderer = false;
  mImpl->mRenderer.SetShader(shader);

  if(auto* gradientData = GetTextVisualGradientData(mGradientData))
  {
    gradientData->mTextGradientMaskPixelData = PixelData();
  }

  // Shader creation can reenter through ObjectRegistry callbacks. Resolve the
  // current request again, then share that decision with texture preparation.
  cutoutEnabled = mController->IsTextCutout() && IsCutoutRenderingEnabled();

  // No tiling required. Use the default renderer.
  if(size.height < maxTextureSize || cutoutEnabled)
  {
    TextureSet textureSet = GetTextTexture(size, context, cutoutEnabled);

    if(!textureSet)
    {
      // UpdateRenderer retained the default renderer for reuse. A rejected
      // crop must also retire its previous textures and shader from the actor.
      actor.RemoveRenderer(mImpl->mRenderer);
      RemoveRenderer(actor, true);
      return;
    }
    mImpl->mRenderer.SetTextures(textureSet);
    mImpl->mRenderer.SetProperty(mHasMultipleTextColorsIndex, static_cast<float>(hasMultipleTextColors));
    mImpl->mRenderer.SetProperty(Renderer::Property::BLEND_MODE, BlendMode::ON);

    if(mTextShaderFeatureCache.IsEnabledAnyTextGradient() || mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
    {
      const Vector4 contentBounds = CalculateGradientContentBounds(size);
      if(mTextShaderFeatureCache.IsEnabledAnyTextGradient())
      {
        const Vector4 textBounds = ResolveTextGradientBounds(size, contentBounds);
        ApplyTextGradientUniforms(mImpl->mRenderer, size, textBounds, mController->GetUiScale());
      }
      if(mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
      {
        const Vector4 overlayBounds = ResolveTextGradientOverlayBounds(size, contentBounds);
        ApplyTextGradientOverlayUniforms(mImpl->mRenderer, size, overlayBounds, mController->GetUiScale());
      }
    }

    if(textRevealEnabled)
    {
      BindTextRevealConstraint(mImpl->mRenderer);
    }

    mRendererList.push_back(mImpl->mRenderer);
  }
  // If the pixel data exceeds the maximum size, tiling is required.
  else
  {
    // Filter mode needs to be set to linear to produce better quality while scaling.
    Sampler sampler = Sampler::New();
    sampler.SetFilterMode(FilterMode::LINEAR, FilterMode::LINEAR);

    // Create RGBA texture if the text contains emojis or multiple text colors, otherwise L8 texture
    Pixel::Format textPixelFormat = (containsColorGlyph || hasMultipleTextColors) ? Pixel::RGBA8888 : Pixel::L8;

    // Check the text direction
    Text::Direction                       textDirection = mController->GetTextDirection();
    Text::Internal::Reveal::Plan          revealPlan;
    Vector<Text::ReplacementRevealTiming> replacementTimings;
    uint64_t                              replacementSourceRevision = 0u;

    // Create a texture for the text without any styles
    PixelData data = mTextShaderFeatureCache.IsEnabledTextGradientMixed()
                       ? mTypesetter->RenderTextGradientPreserved(size, textDirection, false, Pixel::RGBA8888, Size::ZERO, context)
                       : mTypesetter->Render(size, textDirection, Text::Typesetter::RENDER_NO_STYLES, false, textPixelFormat, Size::ZERO, context);

    if(textRevealEnabled)
    {
      revealPlan = BuildFinalTextRevealPlan(replacementTimings, replacementSourceRevision);
    }

    int verifiedWidth  = data.GetWidth();
    int verifiedHeight = data.GetHeight();

    // Set information for creating textures.
    TilingInfo info(verifiedWidth, std::min(verifiedHeight, maxTextureSize));

    // Get the pixel data of text.
    info.textPixelData = data;

    if(mTextShaderFeatureCache.IsEnabledStyle())
    {
      // Create RGBA texture for all the text styles (without the text itself)
      info.stylePixelData =
        mTypesetter->Render(size, textDirection, Text::Typesetter::RENDER_NO_TEXT, false, Pixel::RGBA8888);
    }

    if(mTextShaderFeatureCache.IsEnabledOverlay())
    {
      // Create RGBA texture for all the overlay styles
      info.overlayStylePixelData =
        mTypesetter->Render(size, textDirection, Text::Typesetter::RENDER_OVERLAY_STYLE, false, Pixel::RGBA8888);
    }

    if(mTextShaderFeatureCache.IsEnabledTextGradientMixed())
    {
      info.maskPixelData = mTypesetter->RenderTextGradientMask(size, textDirection, false, Pixel::L8);
    }
    else if(mTextShaderFeatureCache.IsEnabledEmoji() && !mTextShaderFeatureCache.IsEnabledMultiColor())
    {
      // Create a L8 texture as a mask to avoid color glyphs (e.g. emojis) to be affected by text color animation
      info.maskPixelData = mTypesetter->Render(size, textDirection, Text::Typesetter::RENDER_MASK, false, Pixel::L8);
    }

    // Create a textureset in the default renderer.
    if(textRevealEnabled)
    {
      info.revealPixelData = mTypesetter->RenderTextRevealMetadata(
        Vector2(static_cast<float>(info.width), static_cast<float>(info.height)), textDirection,
        revealPlan, revealData->fadeDuration, info.offsetHeight, size);
    }
    if(!CreateTextureSet(info, mImpl->mRenderer, sampler))
    {
      return;
    }
    if(textRevealEnabled)
    {
      BindTextRevealConstraint(mImpl->mRenderer);
    }

    verifiedHeight -= maxTextureSize;

    Geometry geometry = mFactoryCache.GetGeometry(VisualFactoryCache::QUAD_GEOMETRY);

    // Create a renderer by cutting maxTextureSize.
    while(verifiedHeight > 0)
    {
      VisualRenderer tilingRenderer = VisualRenderer::New(geometry, shader);
      tilingRenderer.SetProperty(Dali::Renderer::Property::DEPTH_INDEX, Ui::Integration::DepthIndex::CONTENT);
      // New offset position of buffer for tiling.
      info.offsetHeight += maxTextureSize;
      // New height for tiling.
      info.height = (verifiedHeight - maxTextureSize) > 0 ? maxTextureSize : verifiedHeight;
      if(textRevealEnabled)
      {
        info.revealPixelData = mTypesetter->RenderTextRevealMetadata(
          Vector2(static_cast<float>(info.width), static_cast<float>(info.height)), textDirection,
          revealPlan, revealData->fadeDuration, info.offsetHeight, size);
      }
      // Create a textureset int the new tiling renderer.
      if(!CreateTextureSet(info, tilingRenderer, sampler))
      {
        return;
      }
      if(textRevealEnabled)
      {
        BindTextRevealConstraint(tilingRenderer);
      }

      verifiedHeight -= maxTextureSize;
    }
    if(mTextShaderFeatureCache.IsEnabledAnyTextGradient() || mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
    {
      if(!ApplyTiledGradientUniforms(size, CalculateGradientContentBounds(size), mController->GetUiScale()))
      {
        return;
      }
    }
    if(mTextShaderFeatureCache.IsEnabledTextReveal())
    {
      PublishReplacementRevealTimings(replacementTimings, replacementSourceRevision);
    }
    else
    {
      PublishReplacementRevealTimings({}, 0u);
    }
  }

  const Vector4& defaultColor = mController->GetRenderTextModel()->GetDefaultColor();

  for(RendererContainer::iterator iter = mRendererList.begin(); iter != mRendererList.end(); ++iter)
  {
    VisualRenderer renderer = (*iter);
    if(renderer)
    {
      // Register transform properties
      if(!isHeightTiling)
      {
        mImpl->SetTransformUniforms(renderer);
      }

      // Note, AddRenderer will ignore renderer if it is already added.
      actor.AddRenderer(renderer);

      if(embossEnabled)
      {
        float          sizeX             = std::max(size.x, Math::MACHINE_EPSILON_100);
        float          sizeY             = std::max(std::min((float)maxTextureSize, size.y), Math::MACHINE_EPSILON_100);
        const Vector2& embossSize        = Vector2(1.0f / sizeX, 1.0f / sizeY);
        const Vector2& embossDirection   = mController->GetEmbossDirection();
        const float    embossStrength    = mController->GetEmbossStrength();
        const Vector4& embossLightColor  = mController->GetEmbossLightColor();
        const Vector4& embossShadowColor = mController->GetEmbossShadowColor();

        renderer.RegisterProperty("uEmbossSize", embossSize);
        renderer.RegisterProperty("uEmbossDirection", embossDirection);
        renderer.RegisterProperty("uEmbossStrength", embossStrength);
        renderer.RegisterProperty("uEmbossLightColor", embossLightColor);
        renderer.RegisterProperty("uEmbossShadowColor", embossShadowColor);
      }

      if(renderer != mImpl->mRenderer)
      {
        // Set constraint for text label's color for non-default renderers.
        if(mAnimatableTextColorPropertyIndex != Property::INVALID_INDEX)
        {
          // Register unique property, or get property for default renderer.
          Property::Index index = renderer.RegisterUniqueProperty("uTextColorAnimatable", defaultColor);

          // Create constraint for the animatable text's color Property with uTextColorAnimatable in the renderer.
          if(index != Property::INVALID_INDEX)
          {
            Constraint colorConstraint = Constraint::New<Vector4>(renderer, index, TextColorConstraint);
            colorConstraint.AddSource(Source(actor, mAnimatableTextColorPropertyIndex));
            colorConstraint.SetApplyRate(mIsConstraintAppliedAlways ? Dali::Constraint::APPLY_ALWAYS
                                                                    : Dali::Constraint::APPLY_ONCE);
            Dali::Integration::ConstraintSetInternalTag(colorConstraint, TEXT_VISUAL_COLOR_CONSTRAINT_TAG);
            colorConstraint.Apply();

            mColorConstraintList.push_back(colorConstraint);
          }

          // Make zero if the alpha value of text color is zero to skip rendering text
          // VisualRenderer::Property::OPACITY uses same animatable property internally.
          Constraint opacityConstraint =
            Constraint::New<float>(renderer, Dali::DevelRenderer::Property::OPACITY, OpacityConstraint);
          opacityConstraint.AddSource(Source(actor, mAnimatableTextColorPropertyIndex));
          opacityConstraint.AddSource(Source(mImpl->mRenderer, mTextRequireRenderPropertyIndex));
          opacityConstraint.SetApplyRate(mIsConstraintAppliedAlways ? Dali::Constraint::APPLY_ALWAYS
                                                                    : Dali::Constraint::APPLY_ONCE);
          Dali::Integration::ConstraintSetInternalTag(opacityConstraint, TEXT_VISUAL_OPACITY_CONSTRAINT_TAG);
          opacityConstraint.Apply();

          mOpacityConstraintList.push_back(opacityConstraint);
        }
      }
    }
  }
  // Optional blur-effect publication can create additional scene resources.
  DALI_TEXT_TRACE_END();

  // Unsupported configurations keep the complete ordinary Reveal publication.
  // Keep at least two Gaussian samples, as ordinary BlurEffect does. Resolve
  // this before sizing the halo so every target and shader uses the same radius.
  const bool     blurEnabled = revealData && revealData->blurRadius > 0.0f && revealData->blurDurationRatio > 0.0f;
  const uint32_t blurRadius  = blurEnabled
                                 ? ResolveRevealBlurRadius(revealData->blurRadius * mController->GetUiScale())
                                 : 0u;
  if(revealData && blurRadius != 0u && textRevealEnabled &&
     !mController->IsAsyncRendering() &&
     !embossEnabled && !isHeightTiling && mRendererList.size() == 1u)
  {
    Ui::View      ownerView   = Ui::View::DownCast(actor);
    const Vector3 controlSize = actor.GetProperty<Vector3>(Actor::Property::SIZE);
    const float   halo        = 2.0f * static_cast<float>(blurRadius + 2u);
    if(ownerView && Dali::Integration::SceneHolder::Get(actor) &&
       controlSize.x > 0.0f && controlSize.y > 0.0f &&
       std::ceil(controlSize.x) + halo < static_cast<float>(maxTextureSize) &&
       std::ceil(controlSize.y) + halo < static_cast<float>(maxTextureSize))
    {
      Vector<Text::ReplacementRevealTiming> timings;
      uint64_t                              sourceRevision = 0u;
      auto                                  plan           = BuildFinalTextRevealPlan(timings, sourceRevision);
      RevealBlurPreparationOptions          options;
      options.rasterSize       = size;
      options.controlSize      = Vector2(controlSize.x, controlSize.y);
      options.radius           = blurRadius;
      options.maxTextureSize   = static_cast<uint32_t>(maxTextureSize);
      options.durationRatio    = revealData->blurDurationRatio;
      options.stagger          = revealData->sequenceStaggerRatio;
      options.textDirection    = mController->GetTextDirection();
      options.foregroundFormat = mRendererList.front().GetTextures().GetTexture(0u).GetPixelFormat();
      options.perLine          = revealData->sequence == Text::Internal::Reveal::Sequence::PER_LINE;
      options.decorations      = mTextShaderFeatureCache.IsEnabledStyle() || mTextShaderFeatureCache.IsEnabledOverlay();
      options.gradientMixed    = mTextShaderFeatureCache.IsEnabledTextGradientMixed();
      options.colorMask        = !mTextShaderFeatureCache.IsEnabledAnyTextGradient() &&
                          mTextShaderFeatureCache.IsEnabledEmoji() && !mTextShaderFeatureCache.IsEnabledMultiColor();
      const auto prepared = PrepareRevealBlur(*mTypesetter, std::move(plan), timings, options,
                                              &mController->GetReplacementRenderState().placements, context);
      if(prepared)
      {
        PublishPreparedRevealBlur(actor, *prepared, sourceRevision, timings);
      }
    }
  }
}

bool TextVisual::PublishPreparedRevealBlur(Actor actor, const PreparedRevealBlur& prepared, uint64_t sourceRevision,
                                           const Vector<Text::ReplacementRevealTiming>& ordinaryTimings)
{
  auto* data = GetTextVisualRevealData(mRevealData);
  if(!Dali::Adaptor::IsAvailable() || !data || data->runtimeBlur || !actor || mRendererList.size() != 1u || !Dali::Integration::SceneHolder::Get(actor))
  {
    return false;
  }
  const auto revision         = data->revision;
  const bool asynchronous     = mController->IsAsyncRendering();
  auto       foreground       = mRendererList.front();
  const auto original         = foreground.GetTextures();
  const auto originalShader   = foreground.GetShader();
  const auto renderRevision   = mController->GetRenderRevision();
  const auto sourceIdentity   = mController->GetReplacementSourceSnapshot().sourceRevision;
  const auto layoutGeneration = mController->GetReplacementRenderState().layoutGeneration;
  const auto features         = mTextShaderFeatureCache.GetShaderType();
  const auto uiScale          = mController->GetUiScale();
  const auto renderScale      = mController->GetRenderScale();
  const auto scene            = Dali::Integration::SceneHolder::Get(actor);
  const auto ownerView        = Ui::View::DownCast(actor);
  if(!ownerView)
  {
    return false;
  }
  const auto padding        = ownerView.GetPadding();
  const auto effectiveScale = Ui::Extension::View::GetEffectiveLayoutScale(GetImpl(ownerView));
  // Capture quality and display radius from this revision, not a later Label
  // getter during runtime allocation (which can reenter or publish asynchronously).
  const auto  blurSettings = ResolveRuntimeRevealBlurSettings(data->blurMode, data->blurRadius * effectiveScale);
  const auto& options      = prepared.options;
  const auto  maximum      = Dali::GetMaxTextureSize();
  const float halo         = 2.0f * static_cast<float>(options.radius + 2u);
  // Async text constraints may be ceil-rounded before fractional UI padding
  // is restored. Capture uses the actual owner's uSize, as the text vertex
  // shader does, rather than that rounded layout constraint.
  const auto    ownerSize = actor.GetProperty<Vector3>(Actor::Property::SIZE);
  const Vector2 captureSize(ownerSize.x, ownerSize.y);
  // A source/style request can be queued without changing the renderer yet.
  // Compare both that invalidation and the resolved resources/owner geometry.
  auto unchanged = [&]()
  {
    return Dali::Adaptor::IsAvailable() && GetTextVisualRevealData(mRevealData) == data && data->revision == revision &&
           mController->GetRenderRevision() == renderRevision && mController->IsAsyncRendering() == asynchronous &&
           mController->GetReplacementSourceSnapshot().sourceRevision == sourceIdentity &&
           mController->GetReplacementRenderState().layoutGeneration == layoutGeneration &&
           mTextShaderFeatureCache.GetShaderType() == features && mController->GetUiScale() == uiScale &&
           mController->GetRenderScale() == renderScale && mControl.GetHandle() == actor &&
           Dali::Integration::SceneHolder::Get(actor) == scene && actor.GetProperty<Vector3>(Actor::Property::SIZE) == ownerSize &&
           ownerView.GetPadding() == padding && Ui::Extension::View::GetEffectiveLayoutScale(GetImpl(ownerView)) == effectiveScale &&
           mRendererList.size() == 1u && mRendererList.front() == foreground;
  };
  if(options.radius == 0u || options.radius != ResolveRevealBlurRadius(static_cast<float>(options.radius)) || maximum <= 0 ||
     !(options.controlSize.x > 0.0f && options.controlSize.y > 0.0f &&
       options.rasterSize.x > 0.0f && options.rasterSize.y > 0.0f) ||
     !std::isfinite(options.controlSize.x + options.controlSize.y + options.rasterSize.x + options.rasterSize.y) ||
     options.rasterSize.x > static_cast<float>(maximum) || options.rasterSize.y > static_cast<float>(maximum) ||
     !(captureSize.x > 0.0f && captureSize.y > 0.0f) || !std::isfinite(captureSize.x + captureSize.y) ||
     std::ceil(captureSize.x) + halo >= static_cast<float>(maximum) ||
     std::ceil(captureSize.y) + halo >= static_cast<float>(maximum))
  {
    return false;
  }
  const bool gradientMixed = mTextShaderFeatureCache.IsEnabledTextGradientMixed();
  const bool colorMask     = !mTextShaderFeatureCache.IsEnabledAnyTextGradient() &&
                         mTextShaderFeatureCache.IsEnabledEmoji() && !mTextShaderFeatureCache.IsEnabledMultiColor();
  if(!original || original.GetTextureCount() < 2u || gradientMixed != options.gradientMixed || colorMask != options.colorMask ||
     options.decorations != (mTextShaderFeatureCache.IsEnabledStyle() || mTextShaderFeatureCache.IsEnabledOverlay()) ||
     options.perLine != !prepared.lines.empty() || !(prepared.blurDuration > 0.0f) || !std::isfinite(prepared.blurDuration))
  {
    return false;
  }
  const auto source          = original.GetTexture(0u);
  const auto metadataIndex   = original.GetTextureCount() - 1u;
  auto       metadataTexture = original.GetTexture(metadataIndex);
  if(!source || source.GetPixelFormat() != options.foregroundFormat ||
     source.GetWidth() != static_cast<uint32_t>(options.rasterSize.x) || source.GetHeight() != static_cast<uint32_t>(options.rasterSize.y))
  {
    return false;
  }
  auto matching = [](PixelData pixels, uint32_t width, uint32_t height, Pixel::Format format)
  {
    if(!pixels || pixels.GetWidth() != width || pixels.GetHeight() != height || pixels.GetPixelFormat() != format)
    {
      return false;
    }
    const auto   buffer   = Dali::Integration::GetPixelDataBuffer(pixels);
    const size_t rowBytes = static_cast<size_t>(width) * Pixel::GetBytesPerPixel(format);
    const size_t stride   = pixels.GetStrideBytes() ? pixels.GetStrideBytes() : rowBytes;
    return height > 0u && buffer.buffer && stride >= rowBytes &&
           (static_cast<size_t>(height) - 1u) * stride + rowBytes <= buffer.bufferSize;
  };
  if(!metadataTexture || !matching(prepared.metadata, metadataTexture.GetWidth(), metadataTexture.GetHeight(), Pixel::RGBA8888) ||
     !std::isfinite(prepared.fadeDuration) || prepared.fadeDuration < 0.0f ||
     !std::isfinite(prepared.planTiming.x + prepared.planTiming.y) ||
     prepared.planTiming.x < 0.0f || prepared.planTiming.y < 0.0f || prepared.planTiming.y > 1.0f)
  {
    return false;
  }
  for(const auto& atlas : prepared.sourceAtlases)
  {
    if(!atlas.foreground)
    {
      return false;
    }
    const auto width  = atlas.foreground.GetWidth();
    const auto height = atlas.foreground.GetHeight();
    if(width < 3u || height < 3u || width > static_cast<uint32_t>(maximum) || height > static_cast<uint32_t>(maximum) ||
       !matching(atlas.foreground, width, height, options.foregroundFormat) || !matching(atlas.metadata, width, height, Pixel::RGBA8888) ||
       ((gradientMixed || colorMask) ? !matching(atlas.mask, width, height, Pixel::L8) : bool(atlas.mask)))
    {
      return false;
    }
  }
  for(const auto& line : prepared.lines)
  {
    if(!line.sequence.hasTextForeground)
    {
      if(line.foreground || line.mask || line.metadata || line.atlasIndex != RevealBlurLineRaster::NO_ATLAS ||
         std::none_of(prepared.images.begin(), prepared.images.end(), [&](const auto& image)
      {
        return image.lineIndex == line.sequence.lineIndex;
      }))
      {
        return false;
      }
      continue;
    }
    const auto& rectangle = line.sequence.textureRect;
    const float width     = rectangle.z * static_cast<float>(source.GetWidth());
    const float height    = rectangle.w * static_cast<float>(source.GetHeight());
    if(!(rectangle.x >= 0.0f && rectangle.y >= 0.0f && rectangle.z > 0.0f && rectangle.w > 0.0f) ||
       rectangle.x + rectangle.z > 1.000001f || rectangle.y + rectangle.w > 1.000001f ||
       !std::isfinite(width + height + line.sequence.start) ||
       line.sequence.start < 0.0f || line.sequence.start > 1.0f)
    {
      return false;
    }
    const auto w = static_cast<uint32_t>(std::round(width));
    const auto h = static_cast<uint32_t>(std::round(height));
    if(line.atlasIndex != RevealBlurLineRaster::NO_ATLAS)
    {
      if(line.atlasIndex >= prepared.sourceAtlases.size() || line.foreground || line.mask || line.metadata)
      {
        return false;
      }
      const auto& atlas       = prepared.sourceAtlases[line.atlasIndex];
      const auto& entry       = line.atlasRectangle;
      const auto  atlasWidth  = atlas.foreground.GetWidth();
      const auto  atlasHeight = atlas.foreground.GetHeight();
      if(w == 0u || h == 0u || entry.width != w || entry.height != h || entry.x == 0u || entry.y == 0u ||
         entry.x >= atlasWidth || entry.y >= atlasHeight || w >= atlasWidth - entry.x || h >= atlasHeight - entry.y)
      {
        return false;
      }
    }
    else if(!matching(line.foreground, w, h, options.foregroundFormat) || !matching(line.metadata, w, h, Pixel::RGBA8888) ||
            ((gradientMixed || colorMask) && !matching(line.mask, w, h, Pixel::L8)))
    {
      return false;
    }
  }
  std::vector<RuntimeRevealBlurSequence> sequences;
  sequences.reserve(prepared.lines.size());
  std::vector<TextureSet> atlasTextures(prepared.sourceAtlases.size());
  Shader                  atlasShader;
  if(!prepared.sourceAtlases.empty())
  {
    atlasShader = mTextVisualShaderFactory.GetRevealSourceShader(mFactoryCache, mTextShaderFeatureCache);
    if(!unchanged() || !atlasShader)
    {
      return false;
    }
  }
  for(const auto& line : prepared.lines)
  {
    RuntimeRevealBlurSequence sequence;
    static_cast<RevealBlurSequence&>(sequence) = line.sequence;
    if(!sequence.hasTextForeground)
    {
      sequences.push_back(std::move(sequence));
      continue;
    }
    const bool atlased = line.atlasIndex != RevealBlurLineRaster::NO_ATLAS;
    if(atlased)
    {
      sequence.atlasShader    = atlasShader;
      const auto& atlas       = prepared.sourceAtlases[line.atlasIndex];
      const auto& entry       = line.atlasRectangle;
      const float width       = static_cast<float>(atlas.foreground.GetWidth());
      const float height      = static_cast<float>(atlas.foreground.GetHeight());
      sequence.atlasRectangle = Vector4(static_cast<float>(entry.x) / width, static_cast<float>(entry.y) / height,
                                        static_cast<float>(entry.width) / width, static_cast<float>(entry.height) / height);
      sequence.textures       = atlasTextures[line.atlasIndex];
    }
    if(!sequence.textures)
    {
      sequence.textures = TextureSet::New();
      if(!unchanged())
      {
        return false;
      }
      for(uint32_t index = 0u; index < original.GetTextureCount(); ++index)
      {
        sequence.textures.SetTexture(index, original.GetTexture(index));
        sequence.textures.SetSampler(index, original.GetSampler(index));
      }
      const auto* atlas  = atlased ? &prepared.sourceAtlases[line.atlasIndex] : nullptr;
      auto        upload = [&](PixelData pixels, uint32_t index)
      {
        auto texture = Texture::New(TextureType::TEXTURE_2D, pixels.GetPixelFormat(), pixels.GetWidth(), pixels.GetHeight());
        if(!unchanged())
        {
          return false;
        }
        bool uploaded = false;
        if(DALI_UNLIKELY(Dali::Integration::IsGpuMemoryProfileEnabled()))
        {
          std::string text;
          mController->GetText(text);
          uploaded = Dali::Integration::TextureUploadWithContent(texture, pixels, ToDaliString(std::move(text)), Dali::Integration::TextureContextTypeHint::TEXT_SIMPLE_LABEL);
        }
        else
        {
          uploaded = texture.Upload(pixels);
        }
        if(!uploaded)
        {
          return false;
        }
        // Upload retains PixelData in its queued message. The prepared result
        // and this local handle can expire without manually freeing its buffer.
        sequence.textures.SetTexture(index, texture);
        return true;
      };
      if(!upload(atlased ? atlas->foreground : line.foreground, 0u) ||
         !upload(atlased ? atlas->metadata : line.metadata, metadataIndex))
      {
        return false;
      }
      if((gradientMixed || colorMask) &&
         !upload(atlased ? atlas->mask : line.mask, gradientMixed ? 1u : metadataIndex - 1u))
      {
        return false;
      }
      if(atlased)
      {
        atlasTextures[line.atlasIndex] = sequence.textures;
      }
    }
    sequences.push_back(std::move(sequence));
  }
  std::unique_ptr<RuntimeRevealBlurDecorations> decorations;
  std::unique_ptr<RuntimeRevealBlurImages>      images;
  if(!prepared.images.empty())
  {
    images                 = std::make_unique<RuntimeRevealBlurImages>();
    images->sourceRevision = sourceRevision;
    images->placements     = prepared.images;
  }
  if(mTextShaderFeatureCache.IsEnabledStyle() || mTextShaderFeatureCache.IsEnabledOverlay())
  {
    // Reuse the existing style planes. Capture must omit their samplers as
    // well as shader features, so gradient/color-mask indices remain correct.
    uint32_t styleIndex = gradientMixed ? 3u : (mTextShaderFeatureCache.IsEnabledTextGradient() ? 2u : 1u);
    if(mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
    {
      ++styleIndex;
    }
    const uint32_t planeCount = static_cast<uint32_t>(mTextShaderFeatureCache.IsEnabledStyle()) +
                                static_cast<uint32_t>(mTextShaderFeatureCache.IsEnabledOverlay());
    if(styleIndex + planeCount >= metadataIndex + 1u)
    {
      return false;
    }
    auto compact = [styleIndex, planeCount](TextureSet textures)
    {
      auto     result = TextureSet::New();
      uint32_t slot   = 0u;
      for(uint32_t index = 0u; index < textures.GetTextureCount(); ++index)
      {
        if(index < styleIndex || index >= styleIndex + planeCount)
        {
          result.SetTexture(slot, textures.GetTexture(index));
          result.SetSampler(slot++, textures.GetSampler(index));
        }
      }
      return result;
    };
    decorations                     = std::make_unique<RuntimeRevealBlurDecorations>();
    decorations->foregroundTextures = compact(original);
    auto feature                    = mTextShaderFeatureCache;
    feature.EnableStyle(false).EnableOverlay(false);
    decorations->foregroundShader = mTextVisualShaderFactory.GetShader(mFactoryCache, feature);
    // Compact shared atlas sets once; preserving TextureSet identity also
    // preserves the compatible source group after decoration slots are removed.
    for(auto& textures : atlasTextures)
    {
      if(textures)
      {
        textures = compact(textures);
      }
    }
    for(size_t index = 0u; index < sequences.size(); ++index)
    {
      auto& sequence = sequences[index];
      if(sequence.hasTextForeground)
      {
        const auto atlasIndex = prepared.lines[index].atlasIndex;
        sequence.textures     = atlasIndex == RevealBlurLineRaster::NO_ATLAS ? compact(sequence.textures) : atlasTextures[atlasIndex];
      }
    }
    for(bool overlay : {false, true})
    {
      if(overlay ? mTextShaderFeatureCache.IsEnabledOverlay() : mTextShaderFeatureCache.IsEnabledStyle())
      {
        const auto plane = original.GetTexture(styleIndex);
        if(!plane || plane.GetWidth() != source.GetWidth() || plane.GetHeight() != source.GetHeight() ||
           plane.GetPixelFormat() != Pixel::RGBA8888)
        {
          return false;
        }
        auto& textureSet = overlay ? decorations->overlay : decorations->background;
        textureSet       = TextureSet::New();
        textureSet.SetTexture(0u, original.GetTexture(styleIndex));
        textureSet.SetSampler(0u, original.GetSampler(styleIndex++));
      }
    }
  }
  // Object-created callbacks during allocation may have requested a new result.
  if(!unchanged() || data->runtimeBlur || foreground.GetTextures() != original || foreground.GetShader() != originalShader)
  {
    return false;
  }
  auto runtimeBlur = PrepareRuntimeRevealBlur(actor, foreground, captureSize, data->progressPropertyIndex,
                                              options.radius, prepared.blurDuration, std::move(sequences),
                                              !mTextShaderFeatureCache.IsEnabledMultiColor() && !mTextShaderFeatureCache.IsEnabledEmoji() &&
                                                !mTextShaderFeatureCache.IsEnabledAnyTextGradient() && !mTextShaderFeatureCache.IsEnabledTextGradientOverlay() &&
                                                !IsCutoutRenderingEnabled(),
                                              std::move(decorations), std::move(images), blurSettings);
  if(!runtimeBlur)
  {
    return false;
  }
  if(!unchanged() || data->runtimeBlur || foreground.GetTextures() != original || foreground.GetShader() != originalShader)
  {
    // Detached construction has not borrowed or restored any owner resource.
    return false;
  }
  // Own the candidate before attach: scene/task creation can reenter. Cleanup
  // cancels this actor before restoring its borrowed foreground, and the
  // returning activation must never overwrite a newer publication.
  data->runtimeBlur            = runtimeBlur;
  const auto  fadeIndex        = foreground.GetPropertyIndex(UNIFORM_TEXT_REVEAL_FADE_DURATION_NAME);
  const float previousFade     = foreground.GetProperty<float>(fadeIndex);
  bool        timingsPublished = false;
  auto        current          = [&]()
  {
    return unchanged() && data->runtimeBlur == runtimeBlur && HasCurrentRuntimeRevealBlurForeground(runtimeBlur);
  };
  auto cancel = [&]()
  {
    // A newer publication may already have retired us. In that case even
    // restoring the old scalar would overwrite the new renderer's schedule.
    if(GetTextVisualRevealData(mRevealData) == data && data->runtimeBlur == runtimeBlur)
    {
      const auto cancellationRevision = data->revision;
      RemoveRuntimeRevealBlur(data->runtimeBlur, actor);
      if(GetTextVisualRevealData(mRevealData) == data && data->revision == cancellationRevision &&
         !data->runtimeBlur && foreground.GetTextures() == original &&
         foreground.GetProperty<float>(fadeIndex) == prepared.fadeDuration)
      {
        foreground.SetProperty(fadeIndex, previousFade);
      }
      // The caller's ordinary schedule remains authoritative if optional
      // upload fails. A source/revision mutation instead owns its next result;
      // do not restore this snapshot over that newer request.
      if(timingsPublished && unchanged() && !data->runtimeBlur &&
         foreground.GetTextures() == original && foreground.GetShader() == originalShader)
      {
        PublishReplacementRevealTimings(ordinaryTimings, sourceRevision);
      }
    }
    return false;
  };
  if(!ActivateRuntimeRevealBlur(runtimeBlur, actor) || !current())
  {
    return cancel();
  }
  foreground.SetProperty(fadeIndex, prepared.fadeDuration);
  if(!current())
  {
    return cancel();
  }
  timingsPublished = true;
  PublishReplacementRevealTimings(prepared.timings, sourceRevision);
  if(!current())
  {
    return cancel();
  }
  RefreshRuntimeRevealBlurImages(runtimeBlur);
  if(!current())
  {
    return cancel();
  }
  // No observable allocations or property writes follow the final metadata
  // upload. Cancelled construction therefore leaves the ordinary plane intact.
  bool metadataUploaded;
  if(DALI_UNLIKELY(Dali::Integration::IsGpuMemoryProfileEnabled()))
  {
    std::string text;
    mController->GetText(text);
    text += " : TextRevealMetadata";
    metadataUploaded = Dali::Integration::TextureUploadWithContent(metadataTexture, prepared.metadata, ToDaliString(std::move(text)), Dali::Integration::TextureContextTypeHint::TEXT_SIMPLE_LABEL);
  }
  else
  {
    metadataUploaded = metadataTexture.Upload(prepared.metadata);
  }
  if(!metadataUploaded)
  {
    return cancel();
  }
  data->fadeDuration = prepared.fadeDuration;
  return true;
}

void TextVisual::RefreshRevealBlurImages(Ui::Integration::Visual::Base visual)
{
  if(visual)
  {
    auto& impl = GetVisualObject(visual);
    if(auto* data = GetTextVisualRevealData(impl.mRevealData))
    {
      RefreshRuntimeRevealBlurImages(data->runtimeBlur);
    }
  }
}

bool TextVisual::IsCutoutRenderingEnabled() const
{
  if(!mController->IsTextCutout())
  {
    return false;
  }
  const auto* gradient      = GetTextVisualGradientData(mGradientData);
  const auto* reveal        = GetTextVisualRevealData(mRevealData);
  Ui::View    owner         = Ui::View::DownCast(mControl.GetHandle());
  auto        background    = owner ? ViewDataImpl::Get(GetImpl(owner)).GetVisual(Ui::Integration::View::Property::BACKGROUND)
                                    : Ui::Integration::Visual::Base();
  const auto* gradientSpans = mController->GetLogicalTextModel()->GetGradientSpanModelData();
  return Text::IsShaderCutoutSupported(gradientSpans && !gradientSpans->characterRuns.Empty(),
                                       mController->IsMarqueeEnabled(),
                                       gradient && Text::Internal::Gradient::IsRenderable(gradient->mTextGradientStyle),
                                       gradient && Text::Internal::Gradient::IsRenderable(gradient->mTextGradientOverlayStyle),
                                       reveal && reveal->unit != Text::Internal::Reveal::Unit::DISABLED,
                                       mController->HasValidReplacementSource(),
                                       mController->IsEmbossEnabled(),
                                       background && Ui::GetImplementation(background).GetType() != Ui::Integration::InternalVisualType::COLOR);
}

bool TextVisual::CanUpdateCutoutTextColor(Ui::Integration::Visual::Base visual)
{
  auto& self = GetVisualObject(visual);
  return self.mIsCutoutRenderer && !self.mIsTextLoadingTaskRunning && self.IsCutoutRenderingEnabled() &&
         !self.mTextShaderFeatureCache.IsEnabledEmoji() && !self.mTextShaderFeatureCache.IsEnabledMultiColor() &&
         !self.mTextShaderFeatureCache.IsEnabledOverlay() &&
         !self.mController->GetRenderTextModel()->GetGradientSpanModelData();
}

TextureSet TextVisual::GetCutoutTexture(const Ui::Text::CutoutRenderData& data)
{
  auto sampler = Sampler::New();
  sampler.SetFilterMode(FilterMode::LINEAR, FilterMode::LINEAR);
  sampler.SetWrapMode(WrapMode::CLAMP_TO_EDGE, WrapMode::CLAMP_TO_EDGE);
  auto textures = TextureSet::New();
  AddTexture(textures, data.coverage, sampler, 0u);
  AddTexture(textures, data.style, sampler, 1u);
  if(data.overlay)
  {
    AddTexture(textures, data.overlay, sampler, 2u);
  }
  mImpl->mRenderer.RegisterProperty("uCutoutRect", data.rect);
  mImpl->mRenderer.RegisterProperty("uCutoutControlSize", data.controlSize);
  mIsCutoutRenderer = true;
  return textures;
}

TextureSet TextVisual::GetTextTexture(const Vector2& size, const Text::GradientRasterContext* gradientContext, bool cutoutEnabled)
{
  if(cutoutEnabled)
  {
    Ui::Text::CutoutRenderData planes;
    const auto                 format = mTextShaderFeatureCache.IsEnabledEmoji() || mTextShaderFeatureCache.IsEnabledMultiColor()
                                          ? Pixel::RGBA8888
                                          : Pixel::L8;
    if(mTypesetter->RenderCutoutPlanes(size, planes, format, Dali::GetMaxTextureSize()))
    {
      return GetCutoutTexture(planes);
    }
    DALI_LOG_ERROR("Cutout raster bounds exceed the texture limit or are invalid\n");
    return {};
  }

  // Filter mode needs to be set to linear to produce better quality while scaling.
  Sampler sampler = Sampler::New();
  sampler.SetFilterMode(FilterMode::LINEAR, FilterMode::LINEAR);

  TextureSet textureSet = TextureSet::New();

  // Create RGBA texture if the text contains emojis or multiple text colors, otherwise L8 texture
  Pixel::Format textPixelFormat =
    (mTextShaderFeatureCache.IsEnabledEmoji() || mTextShaderFeatureCache.IsEnabledMultiColor())
      ? Pixel::RGBA8888
      : Pixel::L8;

  // Check the text direction
  Text::Direction textDirection   = mController->GetTextDirection();
  uint32_t        textureSetIndex = 0u;

  if(mTextShaderFeatureCache.IsEnabledTextGradientMixed())
  {
    auto&     gradientData = GetOrCreateTextVisualGradientData(mGradientData);
    PixelData preservedData =
      mTypesetter->RenderTextGradientPreserved(size, textDirection, false, Pixel::RGBA8888, Size::ZERO, gradientContext);
    AddTexture(textureSet, preservedData, sampler, textureSetIndex);
    ++textureSetIndex;

    gradientData.mTextGradientMaskPixelData =
      mTypesetter->RenderTextGradientMask(size, textDirection, false, Pixel::L8);
    AddTexture(textureSet, gradientData.mTextGradientMaskPixelData, sampler, textureSetIndex);
    ++textureSetIndex;

    Text::Internal::Gradient::AddLookupTexture(textureSet, textureSetIndex, gradientData.mTextGradientStyle);
    if(mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
    {
      Text::Internal::Gradient::AddLookupTexture(textureSet, textureSetIndex, gradientData.mTextGradientOverlayStyle);
    }
  }
  else
  {
    // Create a texture for the text without any styles.
    PixelData data =
      mTypesetter->Render(size, textDirection, Text::Typesetter::RENDER_NO_STYLES, false, textPixelFormat, Size::ZERO, gradientContext);
    AddTexture(textureSet, data, sampler, textureSetIndex);
    ++textureSetIndex;

    if(mTextShaderFeatureCache.IsEnabledTextGradient())
    {
      auto& gradientData = GetOrCreateTextVisualGradientData(mGradientData);
      Text::Internal::Gradient::AddLookupTexture(textureSet, textureSetIndex, gradientData.mTextGradientStyle);
    }
    if(mTextShaderFeatureCache.IsEnabledTextGradientOverlay())
    {
      auto& gradientData = GetOrCreateTextVisualGradientData(mGradientData);
      Text::Internal::Gradient::AddLookupTexture(textureSet, textureSetIndex, gradientData.mTextGradientOverlayStyle);
    }
  }

  if(mTextShaderFeatureCache.IsEnabledStyle())
  {
    // Create RGBA texture for all the text styles that render in the background (without the text itself)
    PixelData styleData = mTypesetter->Render(size, textDirection, Text::Typesetter::RENDER_NO_TEXT, false, Pixel::RGBA8888);

    AddTexture(textureSet, styleData, sampler, textureSetIndex);
    ++textureSetIndex;
  }

  if(mTextShaderFeatureCache.IsEnabledOverlay())
  {
    // Create RGBA texture for overlay styles such as underline and strikethrough (without the text itself)
    PixelData overlayStyleData =
      mTypesetter->Render(size, textDirection, Text::Typesetter::RENDER_OVERLAY_STYLE, false, Pixel::RGBA8888);
    AddTexture(textureSet, overlayStyleData, sampler, textureSetIndex);
    ++textureSetIndex;
  }

  if(!mTextShaderFeatureCache.IsEnabledAnyTextGradient() &&
     mTextShaderFeatureCache.IsEnabledEmoji() &&
     !mTextShaderFeatureCache.IsEnabledMultiColor())
  {
    PixelData maskData = mTypesetter->Render(size, textDirection, Text::Typesetter::RENDER_MASK, false, Pixel::L8);
    AddTexture(textureSet, maskData, sampler, textureSetIndex);
    ++textureSetIndex;
  }

  if(mTextShaderFeatureCache.IsEnabledTextReveal())
  {
    auto* revealData = GetTextVisualRevealData(mRevealData);
    DALI_ASSERT_ALWAYS(revealData);
    Vector<Text::ReplacementRevealTiming> replacementTimings;
    uint64_t                              replacementSourceRevision = 0u;
    const auto                            finalPlan                 = BuildFinalTextRevealPlan(replacementTimings,
                                                                                               replacementSourceRevision);
    PixelData                             metadata                  = mTypesetter->RenderTextRevealMetadata(size,
                                                                                                            textDirection,
                                                                                                            finalPlan,
                                                                                                            revealData->fadeDuration);

    DALI_ASSERT_ALWAYS(metadata && metadata.GetPixelFormat() == Pixel::RGBA8888 &&
                       metadata.GetWidth() == static_cast<uint32_t>(size.width) &&
                       metadata.GetHeight() == static_cast<uint32_t>(size.height));

    Sampler nearestSampler = Sampler::New();
    nearestSampler.SetFilterMode(FilterMode::NEAREST, FilterMode::NEAREST);
    AddTexture(textureSet, metadata, nearestSampler, textureSetIndex);
    PublishReplacementRevealTimings(replacementTimings, replacementSourceRevision);
  }

  return textureSet;
}

Shader TextVisual::GetTextShader(VisualFactoryCache&                      factoryCache,
                                 TextVisualShaderFeature::FeatureBuilder& featureBuilder)
{
  // Cache the features used by texture preparation and renderer constraints.
  mTextShaderFeatureCache  = featureBuilder;
  const bool cutoutEnabled = mController->IsTextCutout() && IsCutoutRenderingEnabled();
  SetRequireRender(cutoutEnabled);

  if(cutoutEnabled)
  {
    return mTextVisualShaderFactory.GetCutoutShader(factoryCache,
                                                    featureBuilder.IsEnabledEmoji() || featureBuilder.IsEnabledMultiColor(),
                                                    featureBuilder.IsEnabledOverlay());
  }

  return mTextVisualShaderFactory.GetShader(factoryCache, mTextShaderFeatureCache);
}

void TextVisual::SetRequireRender(bool requireRender)
{
  // Independent foregrounds remain visible when the default text color is transparent.
  requireRender = requireRender || mTextShaderFeatureCache.IsEnabledMultiColor() ||
                  mTextShaderFeatureCache.IsEnabledAnyTextGradient();
  if(!requireRender && mTextShaderFeatureCache.IsEnabledEmoji() && mController->IsMarqueeEnabled())
  {
    // Mixed marquee uses the scroller shader instead of the cached text shader.
    // Its preserved color glyphs are independent of the default text alpha.
    const auto* gradientData = GetTextVisualGradientData(mGradientData);
    requireRender            = gradientData && Text::Internal::Gradient::IsRenderable(gradientData->mTextGradientStyle) &&
                    !mController->IsEmbossEnabled();
  }

  // Avoid function calls if there is no change.
  if(mTextRequireRender != requireRender)
  {
    mTextRequireRender = requireRender;
    if(mImpl->mRenderer)
    {
      mImpl->mRenderer.SetProperty(mTextRequireRenderPropertyIndex, mTextRequireRender);
    }

    // Notify once to opacity constraints
    if(!mIsConstraintAppliedAlways && mAnimatableTextColorPropertyIndex != Property::INVALID_INDEX &&
       mControl.GetHandle())
    {
      for(auto& constraint : mOpacityConstraintList)
      {
        if(constraint)
        {
          constraint.SetApplyRate(Dali::Constraint::APPLY_ONCE);
        }
      }
    }
  }
}

} // namespace Internal

} // namespace Ui

} //namespace DALI_NAMESPACE
