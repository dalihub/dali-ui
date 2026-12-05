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

// CLASS HEADER
#include <dali-ui-foundation/internal/visuals/svg/svg-visual.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/scripting/enum-helper.h>
#include <dali/devel-api/scripting/scripting.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/rendering/decorated-visual-renderer.h>
#include <dali/integration-api/string-utils.h>

// INTERNAL INCLUDES
#include <dali-ui-foundation/integration-api/visuals/image-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-properties-integ.h>
#include <dali-ui-foundation/internal/texture-manager/texture-manager-impl.h>
#include <dali-ui-foundation/internal/visuals/image/image-visual-shader-factory.h>
#include <dali-ui-foundation/internal/visuals/image/image-visual-shader-feature-builder.h>
#include <dali-ui-foundation/internal/visuals/svg/svg-loader.h>
#include <dali-ui-foundation/internal/visuals/visual-base-data-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-string-constants.h>

using Dali::Integration::ToDaliStringView;
using Dali::Integration::ToPropertyValue;

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{
namespace
{
constexpr Dali::Vector4 FULL_TEXTURE_RECT(0.f, 0.f, 1.f, 1.f);

constexpr float ALPHA_VALUE_PREMULTIPLIED(1.0f);

// load policies
DALI_ENUM_TO_STRING_TABLE_BEGIN(LOAD_POLICY)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::LoadPolicy, IMMEDIATE)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::LoadPolicy, ATTACHED)
DALI_ENUM_TO_STRING_TABLE_END(LOAD_POLICY)

// release policies
DALI_ENUM_TO_STRING_TABLE_BEGIN(RELEASE_POLICY)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::ReleasePolicy, DETACHED)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::ReleasePolicy, DESTROYED)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::ReleasePolicy, NEVER)
DALI_ENUM_TO_STRING_TABLE_END(RELEASE_POLICY)

// fitting mode
DALI_ENUM_TO_STRING_TABLE_BEGIN(FITTING_MODE)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::FittingMode, FIT_KEEP_ASPECT_RATIO)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::FittingMode, FILL)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::FittingMode, OVER_FIT_KEEP_ASPECT_RATIO)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::FittingMode, CENTER)
DALI_ENUM_TO_STRING_TABLE_END(FITTING_MODE)

struct NameIndexMatch
{
  const char* const name;
  Property::Index   index;
};

const NameIndexMatch NAME_INDEX_MATCH_TABLE[] = {
  {IMAGE_DESIRED_WIDTH, Ui::Integration::ImageVisual::Property::DESIRED_WIDTH},
  {IMAGE_DESIRED_HEIGHT, Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT},
  {SYNCHRONOUS_LOADING, Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING},
  {LOAD_POLICY_NAME, Ui::Integration::ImageVisual::Property::LOAD_POLICY},
  {RELEASE_POLICY_NAME, Ui::Integration::ImageVisual::Property::RELEASE_POLICY},
  {FITTING_MODE, Ui::Integration::ImageVisual::Property::FITTING_MODE},
};
const int NAME_INDEX_MATCH_TABLE_SIZE = sizeof(NAME_INDEX_MATCH_TABLE) / sizeof(NAME_INDEX_MATCH_TABLE[0]);

} // namespace

SvgVisualPtr SvgVisual::New(VisualFactoryCache& factoryCache, ImageVisualShaderFactory& shaderFactory, Ui::Integration::VisualFactory::CreationOptions creationOptions,
                            const VisualUrl& imageUrl, const Property::Map& properties)
{
  SvgVisualPtr svgVisual(new SvgVisual(factoryCache, shaderFactory, creationOptions, imageUrl, ImageDimensions{}));
  svgVisual->SetProperties(properties);
  svgVisual->Initialize();
  return svgVisual;
}

SvgVisualPtr SvgVisual::New(VisualFactoryCache& factoryCache, ImageVisualShaderFactory& shaderFactory, Ui::Integration::VisualFactory::CreationOptions creationOptions,
                            const VisualUrl& imageUrl, ImageDimensions size)
{
  SvgVisualPtr svgVisual(new SvgVisual(factoryCache, shaderFactory, creationOptions, imageUrl, size));
  svgVisual->Initialize();
  return svgVisual;
}

SvgVisual::SvgVisual(VisualFactoryCache& factoryCache, ImageVisualShaderFactory& shaderFactory, Ui::Integration::VisualFactory::CreationOptions creationOptions,
                     const VisualUrl& imageUrl, ImageDimensions size)
: Visual::Base(factoryCache, Ui::Integration::InternalVisualType::SVG, Visual::DecorationCapability::CORNER_RADIUS | Visual::DecorationCapability::BORDERLINE),
  mImageVisualShaderFactory(shaderFactory),
  mSvgLoader(factoryCache.GetSvgLoader()),
  mSvgLoadId(SvgLoader::INVALID_SVG_LOAD_ID),
  mSvgRasterizeId(SvgLoader::INVALID_SVG_RASTERIZE_ID),
  mImageUrl(imageUrl),
  mDefaultWidth(0),
  mDefaultHeight(0),
  mPlacementActor(),
  mDesiredSize(size),
  mLoadPolicy(Ui::Image::LoadPolicy::ATTACHED),
  mReleasePolicy(Ui::Image::ReleasePolicy::DETACHED),
  mFittingMode(Ui::Image::FittingMode::FILL),
  mLoadCompleted(false),
  mRasterizeCompleted(false),
  mRasterizeSucceeded(false),
  mLoadFailed(false),
  mRasterizeForcibly(true)
{
  mImpl->mFittingModeRequired = true;

  if(creationOptions & Ui::Integration::VisualFactory::CreationOptions::IMAGE_VISUAL_IGNORE_VIEW_PADDING)
  {
    mImpl->mFlags |= Visual::Base::Impl::IS_FITTING_MODE_IGNORE_VIEW_PADDING;
  }
}

SvgVisual::~SvgVisual()
{
  if(DALI_LIKELY(Dali::Adaptor::IsAvailable()))
  {
    const bool keepUnusedTexture = mReleasePolicy == Ui::Image::ReleasePolicy::NEVER;
    if(mSvgLoadId != SvgLoader::INVALID_SVG_LOAD_ID)
    {
      mSvgLoader.RequestLoadRemove(mSvgLoadId, this, keepUnusedTexture);
      mSvgLoadId = SvgLoader::INVALID_SVG_LOAD_ID;
    }
    if(mSvgRasterizeId != SvgLoader::INVALID_SVG_RASTERIZE_ID)
    {
      // We don't need to remove task synchronously.
      mSvgLoader.RequestRasterizeRemove(mSvgRasterizeId, this, false, keepUnusedTexture);
      mSvgRasterizeId = SvgLoader::INVALID_SVG_RASTERIZE_ID;
    }

    if(mImageUrl.IsBufferResource())
    {
      TextureManager& textureManager = mFactoryCache.GetTextureManager();
      textureManager.RemoveEncodedImageBuffer(mImageUrl);
    }
  }
}

void SvgVisual::OnInitialize()
{
  Shader   shader   = GenerateShader();
  Geometry geometry = mFactoryCache.GetGeometry(VisualFactoryCache::QUAD_GEOMETRY);
  mImpl->mRenderer  = DecoratedVisualRenderer::New(geometry, shader);

  if(mSvgLoadId == SvgLoader::INVALID_SVG_LOAD_ID)
  {
    const bool synchronousLoading =
      IsSynchronousLoadingRequired() && (mImageUrl.IsLocalResource() || mImageUrl.IsBufferResource());

    // It will call SvgVisual::LoadComplete() synchronously if it required, or we already loaded same svg before.
    mSvgLoadId = mSvgLoader.Load(mImageUrl, this, synchronousLoading);
  }
}

void SvgVisual::DoSetProperties(const Property::Map& propertyMap)
{
  // url already passed in from constructor
  for(Property::Map::SizeType iter = 0; iter < propertyMap.Count(); ++iter)
  {
    KeyValuePair keyValue = propertyMap.GetKeyValue(iter);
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

  // Load image immediately if LOAD_POLICY requires it
  if(mLoadPolicy == Ui::Image::LoadPolicy::IMMEDIATE)
  {
    const bool synchronousLoading =
      IsSynchronousLoadingRequired() && (mImageUrl.IsLocalResource() || mImageUrl.IsBufferResource());

    // It will call SvgVisual::LoadComplete() synchronously if it required, or we already loaded same svg before.
    mSvgLoadId = mSvgLoader.Load(mImageUrl, this, synchronousLoading);

    AddRasterizationTask(mDesiredSize);
  }
}

void SvgVisual::DoSetProperty(Property::Index index, const Property::Value& value)
{
  switch(index)
  {
    case Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING:
    {
      bool sync = false;
      if(value.Get(sync))
      {
        if(sync)
        {
          mImpl->mFlags |= Impl::IS_SYNCHRONOUS_RESOURCE_LOADING;
        }
        else
        {
          mImpl->mFlags &= ~Impl::IS_SYNCHRONOUS_RESOURCE_LOADING;
        }
      }
      else
      {
        DALI_LOG_ERROR("ImageVisual: synchronousLoading property has incorrect type\n");
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::DESIRED_WIDTH:
    {
      int32_t desiredWidth = 0;
      if(value.Get(desiredWidth))
      {
        mDesiredSize.SetWidth(desiredWidth);
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT:
    {
      int32_t desiredHeight = 0;
      if(value.Get(desiredHeight))
      {
        mDesiredSize.SetHeight(desiredHeight);
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::RELEASE_POLICY:
    {
      int releasePolicy = static_cast<int>(mReleasePolicy);
      if(DALI_LIKELY(Scripting::GetEnumerationProperty(value, RELEASE_POLICY_TABLE, RELEASE_POLICY_TABLE_COUNT,
                                                       releasePolicy)))
      {
        mReleasePolicy = Ui::Image::ReleasePolicy(releasePolicy);
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::LOAD_POLICY:
    {
      int loadPolicy = static_cast<int>(mLoadPolicy);
      if(DALI_LIKELY(Scripting::GetEnumerationProperty(value, LOAD_POLICY_TABLE, LOAD_POLICY_TABLE_COUNT, loadPolicy)))
      {
        mLoadPolicy = Ui::Image::LoadPolicy(loadPolicy);
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::FITTING_MODE:
    {
      int32_t fittingMode = static_cast<int32_t>(mFittingMode);
      if(DALI_LIKELY(Scripting::GetEnumerationProperty(value, FITTING_MODE_TABLE, FITTING_MODE_TABLE_COUNT, fittingMode)))
      {
        mFittingMode = static_cast<Ui::Image::FittingMode>(fittingMode);
      }
      break;
    }
  }
}

void SvgVisual::DoSetOnScene(Actor& actor)
{
  // Register transform properties
  mImpl->SetTransformUniforms(mImpl->mRenderer);

  // Defer the rasterisation task until we get given a size (by Size Negotiation algorithm)

  // Hold the weak handle of the placement actor and delay the adding of renderer until the svg rasterization is
  // finished.
  mPlacementActor = actor;

  if(mLoadFailed)
  {
    Vector2 imageSize = Vector2::ZERO;
    imageSize         = actor.GetProperty(Actor::Property::SIZE).Get<Vector2>();
    mFactoryCache.UpdateBrokenImageRenderer(mImpl->mRenderer, imageSize);
    ApplyBrokenImageBlending();
    actor.AddRenderer(mImpl->mRenderer);

    ResourceReady(Ui::Visual::ResourceStatus::FAILED);
  }
  else
  {
    if(mImpl->mEventObserver)
    {
      // SVG visual needs it's size set before it can be rasterized hence request relayout once on stage
      mImpl->mEventObserver->RelayoutRequest(*this);
    }

    if(mDesiredSize.GetWidth() > 0 && mDesiredSize.GetHeight() > 0)
    {
      // Use desired size. We don't need to wait size negotiation this case.
      AddRasterizationTask(mDesiredSize);
    }

    if(DALI_UNLIKELY(mLoadFailed))
    {
      // If rasterize failed.
      EmitResourceReady(Ui::Visual::ResourceStatus::FAILED);
    }
    else if(mRasterizeCompleted && mLoadCompleted)
    {
      // The case when we got cached rasterized result, or case ReleasePolicy is not DETACHED.
      // Since "IsOnScene()" still false, RasterizeComplete will not send resource ready signal. Need to emit this time.
      EmitResourceReady(Ui::Visual::ResourceStatus::READY);
    }
  }
}

void SvgVisual::DoSetOffScene(Actor& actor)
{
  // Remove rasterizing task
  if(mReleasePolicy == Ui::Image::ReleasePolicy::DETACHED &&
     mSvgRasterizeId != SvgLoader::INVALID_SVG_RASTERIZE_ID)
  {
    // When adding the actor back to stage the SVG rasterization should be forced again. (To emit ResourceReady signal
    // at SceneOn).
    mRasterizeForcibly     = true;
    mRasterizeCompleted    = false;
    mImpl->mResourceStatus = Ui::Visual::ResourceStatus::PREPARING;

    // We don't need to remove task synchronously.
    mSvgLoader.RequestRasterizeRemove(mSvgRasterizeId, this, false);
    mSvgRasterizeId = SvgLoader::INVALID_SVG_RASTERIZE_ID;

    // Remove textureset now.
    mImpl->mRenderer.RemoveTextures();
  }

  actor.RemoveRenderer(mImpl->mRenderer);
  mPlacementActor.Reset();
}

void SvgVisual::GetNaturalSize(Vector2& naturalSize)
{
  if(mDesiredSize.GetWidth() > 0 && mDesiredSize.GetHeight() > 0)
  {
    naturalSize.x = mDesiredSize.GetWidth();
    naturalSize.y = mDesiredSize.GetHeight();
  }
  else if(mLoadFailed && mImpl->mRenderer)
  {
    // Load failed, use broken image size
    auto textureSet = mImpl->mRenderer.GetTextures();
    if(textureSet && textureSet.GetTextureCount())
    {
      auto texture = textureSet.GetTexture(0);
      if(texture)
      {
        naturalSize.x = static_cast<float>(texture.GetWidth());
        naturalSize.y = static_cast<float>(texture.GetHeight());
        return;
      }
    }
  }
  else
  {
    naturalSize.x = static_cast<float>(mDefaultWidth);
    naturalSize.y = static_cast<float>(mDefaultHeight);
  }
}

void SvgVisual::DoCreatePropertyMap(Property::Map& map) const
{
  map.Clear();
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::SVG);
  if(mImageUrl.IsValid())
  {
    map.Insert(Ui::Integration::ImageVisual::Property::URL, ToPropertyValue(mImageUrl.GetUrl()));
  }

  map.Insert(Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING, IsSynchronousLoadingRequired());
  map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_WIDTH, mDesiredSize.GetWidth());
  map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT, mDesiredSize.GetHeight());
  map.Insert(Ui::Integration::ImageVisual::Property::LOAD_POLICY, mLoadPolicy);
  map.Insert(Ui::Integration::ImageVisual::Property::RELEASE_POLICY, mReleasePolicy);
  map.Insert(Ui::Integration::ImageVisual::Property::FITTING_MODE, mFittingMode);
}

void SvgVisual::DoCreateInstancePropertyMap(Property::Map& map) const
{
  // Do nothing
}

void SvgVisual::ApplyBrokenImageBlending()
{
  const bool preMultiplied = TextureManager::IsAlphaPreMultiplied(mImpl->mRenderer.GetTextures());
  if(preMultiplied)
  {
    mImpl->mFlags |= Impl::IS_PRE_MULTIPLIED_ALPHA;
  }
  else
  {
    mImpl->mFlags &= ~Impl::IS_PRE_MULTIPLIED_ALPHA;
  }

  // The shader takes the texture as pre-multiplied unless the renderer says otherwise.
  mImpl->mRenderer.RegisterProperty(PRE_MULTIPLIED_ALPHA, preMultiplied ? 1.0f : 0.0f);
  mImpl->mRenderer.SetProperty(Renderer::Property::BLEND_PRE_MULTIPLIED_ALPHA, preMultiplied);
}

void SvgVisual::EmitResourceReady(Ui::Visual::ResourceStatus resourceStatus)
{
  SvgVisualPtr self = this; // Keep reference until this API finished

  // Rasterized pixels are uploaded to texture. If weak handle is holding a placement actor, it is the time to add the
  // renderer to actor.
  Actor actor = mPlacementActor.GetHandle();
  if(actor)
  {
    if(mImpl->mRenderer)
    {
      if(resourceStatus == Ui::Visual::ResourceStatus::FAILED)
      {
        Vector2 imageSize = Vector2::ZERO;
        imageSize         = actor.GetProperty(Actor::Property::SIZE).Get<Vector2>();
        mFactoryCache.UpdateBrokenImageRenderer(mImpl->mRenderer, imageSize);
        ApplyBrokenImageBlending();
      }
      actor.AddRenderer(mImpl->mRenderer);
    }
    // reset the weak handle so that the renderer only get added to actor once
    mPlacementActor.Reset();
  }

  // Svg loaded and ready to display
  ResourceReady(resourceStatus);
}

void SvgVisual::AddRasterizationTask(const Dali::ImageDimensions& size)
{
  if(!mRasterizeForcibly && size == mLastRequiredSize)
  {
    // No size change. Skip rasterization.
    return;
  }

  // Reset the flag
  mRasterizeForcibly = false;

  mLastRequiredSize = size;

  // Remove previous task
  if(mSvgRasterizeId != SvgLoader::INVALID_SVG_RASTERIZE_ID)
  {
    mSvgLoader.RequestRasterizeRemove(mSvgRasterizeId, this, false);
    mSvgRasterizeId = SvgLoader::INVALID_SVG_RASTERIZE_ID;
  }

  const bool synchronousRasterize =
    IsSynchronousLoadingRequired() && (mImageUrl.IsLocalResource() || mImageUrl.IsBufferResource());

  mRasterizeCompleted = false;
  mRasterizeSucceeded = false;
  mSvgRasterizeId     = mSvgLoader.Rasterize(mSvgLoadId, size.GetWidth(), size.GetHeight(), this, synchronousRasterize);
}

/// Called when SvgLoader::Load is completed.
void SvgVisual::LoadComplete(int32_t loadId, Dali::VectorImageRenderer vectorImageRenderer)
{
  // mSvgLoadId might not be updated if svg file is cached. Update now.
  mSvgLoadId = loadId;

  mLoadCompleted = true;

  if(DALI_LIKELY(vectorImageRenderer))
  {
    vectorImageRenderer.GetDefaultSize(mDefaultWidth, mDefaultHeight);
    if(mImpl->mEventObserver)
    {
      // Request relayout so ApplyFittingMode is called once the natural size is known.
      mImpl->mEventObserver->RelayoutRequest(*this);
    }

    // Very rarely, rasterize completed inovked before load completed invoke.
    // In this case, we should send resource ready here.
    if(DALI_UNLIKELY(mRasterizeCompleted && IsOnScene()))
    {
      EmitResourceReady(mRasterizeSucceeded ? Ui::Visual::ResourceStatus::READY : Ui::Visual::ResourceStatus::FAILED);
    }
  }
  else if(!mLoadFailed)
  {
    mLoadFailed = true;

    // Remove rasterizing task if we requested before.
    if(mSvgRasterizeId != SvgLoader::INVALID_SVG_RASTERIZE_ID)
    {
      mSvgLoader.RequestRasterizeRemove(mSvgRasterizeId, this, true);
      mSvgRasterizeId = SvgLoader::INVALID_SVG_RASTERIZE_ID;
    }

    if(IsOnScene())
    {
      EmitResourceReady(Ui::Visual::ResourceStatus::FAILED);
    }
  }
}

/// Called when SvgLoader::Rasterize is completed.
void SvgVisual::RasterizeComplete(int32_t rasterizeId, Dali::TextureSet textureSet)
{
  // rasterize id might not be updated if rasterize is cached.
  mSvgRasterizeId = rasterizeId;

  mRasterizeCompleted = true;
  mRasterizeSucceeded = static_cast<bool>(textureSet);

  if(DALI_LIKELY(textureSet))
  {
    if(DALI_LIKELY(mImpl->mRenderer))
    {
      TextureSet currentTextureSet = mImpl->mRenderer.GetTextures();

      if(textureSet != currentTextureSet)
      {
        mImpl->mRenderer.SetTextures(textureSet);
      }
    }

    if(IsOnScene() && DALI_LIKELY(mLoadCompleted))
    {
      EmitResourceReady(Ui::Visual::ResourceStatus::READY);
    }
  }
  else if(!mLoadFailed)
  {
    mLoadFailed = true;

    if(IsOnScene())
    {
      EmitResourceReady(Ui::Visual::ResourceStatus::FAILED);
    }
  }
}

void SvgVisual::SetFittingMode(Ui::Image::FittingMode fittingMode)
{
  mFittingMode = fittingMode;
}

void SvgVisual::OnApplyFittingMode(const Vector2& controlSize, const Insets& padding, float effectiveScale)
{
  DoApplyFittingMode(controlSize, padding, effectiveScale, mFittingMode);
}

void SvgVisual::OnSetTransform()
{
  if(mImpl->mRenderer && mImpl->mTransformMapChanged)
  {
    mImpl->SetTransformUniforms(mImpl->mRenderer);
  }

  if(IsOnScene() && !mLoadFailed)
  {
    Dali::ImageDimensions size;
    if(mDesiredSize.GetWidth() > 0 && mDesiredSize.GetHeight() > 0)
    {
      // Use desired size
      size = mDesiredSize;
    }
    else
    {
      // Use visual size
      Vector2 visualSize = mImpl->GetTransformVisualSize(mImpl->mControlSize);

      // roundf and change as integer scale.
      size = Dali::ImageDimensions(static_cast<uint32_t>(roundf(visualSize.x)),
                                   static_cast<uint32_t>(roundf(visualSize.y)));
    }

    AddRasterizationTask(size);
  }
}

void SvgVisual::UpdateShader()
{
  if(mImpl->mRenderer)
  {
    Shader shader = GenerateShader();
    mImpl->mRenderer.SetShader(shader);
  }
}

Shader SvgVisual::GenerateShader() const
{
  Shader shader;
  if(!IsUsingCustomShader())
  {
    shader = mImageVisualShaderFactory.GetShader(
      mFactoryCache, ImageVisualShaderFeature::FeatureBuilder()
                       .EnableRoundedCorner(IsRoundedCornerRequired(), IsSquircleCornerRequired())
                       .EnableBorderline(IsBorderlineRequired()));
  }
  else
  {
    shader = Shader::New(ToDaliStringView(mImpl->GetCustomShaderAt(0)->mVertexShader.empty()
                                            ? mImageVisualShaderFactory.GetVertexShaderSource().data()
                                            : mImpl->GetCustomShaderAt(0)->mVertexShader),
                         ToDaliStringView(mImpl->GetCustomShaderAt(0)->mFragmentShader.empty()
                                            ? mImageVisualShaderFactory.GetFragmentShaderSource().data()
                                            : mImpl->GetCustomShaderAt(0)->mFragmentShader),
                         mImpl->GetCustomShaderAt(0)->mHints);

    shader.ReserveCustomProperties(4);
    shader.RegisterUniqueProperty("viewEffectiveScale", 1.0f);
    shader.RegisterUniqueProperty("visualTransformUseEffectiveScale", 1.0f);
    shader.RegisterProperty(PIXEL_AREA_UNIFORM_NAME, FULL_TEXTURE_RECT);

    // Most of image visual shader user (like svg, animated vector image visual) use pre-multiplied alpha.
    // If the visual dont want to using pre-multiplied alpha, it should be set as 0.0f as renderer side.
    shader.RegisterProperty(PRE_MULTIPLIED_ALPHA, ALPHA_VALUE_PREMULTIPLIED);
  }
  return shader;
}

} // namespace Internal

} // namespace Ui

} //namespace DALI_NAMESPACE
