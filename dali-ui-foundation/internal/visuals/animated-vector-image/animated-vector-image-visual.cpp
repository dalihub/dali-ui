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
#include <dali-ui-foundation/internal/visuals/animated-vector-image/animated-vector-image-visual.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/adaptor-framework/window-devel.h>
#include <dali/devel-api/rendering/renderer-devel.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/rendering/decorated-visual-renderer.h>
#include <dali/integration-api/string-utils.h>
#include <dali/integration-api/texture-integ.h>
#include <dali/public-api/math/math-utils.h>

// INTERNAL INCLUDES
#include <dali-ui-foundation/integration-api/visuals/animated-vector-image-visual-signals-integ.h>
#include <dali-ui-foundation/integration-api/visuals/image-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-actions-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-properties-integ.h>
#include <dali-ui-foundation/internal/texture-manager/texture-manager-impl.h>
#include <dali-ui-foundation/internal/views/view/view-data-impl.h> ///< For Internal::ViewDataImpl::IsLayoutPassOnStack()
#include <dali-ui-foundation/internal/visuals/animated-vector-image/vector-animation-manager.h>
#include <dali-ui-foundation/internal/visuals/image/image-visual-shader-factory.h>
#include <dali-ui-foundation/internal/visuals/image/image-visual-shader-feature-builder.h>
#include <dali-ui-foundation/internal/visuals/visual-base-data-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-factory-cache.h>
#include <dali-ui-foundation/internal/visuals/visual-string-constants.h>
#include <dali-ui-foundation/public-api/visuals/visual-types.h>

using Dali::Integration::GetStdString;
using Dali::Integration::ToDaliString;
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
const Dali::Vector4 FULL_TEXTURE_RECT(0.f, 0.f, 1.f, 1.f);

constexpr float ALPHA_VALUE_PREMULTIPLIED(1.0f);

// stop behavior
DALI_ENUM_TO_STRING_TABLE_BEGIN(STOP_BEHAVIOR)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::AnimatedImage::StopBehavior, CURRENT_FRAME)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::AnimatedImage::StopBehavior, FIRST_FRAME)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::AnimatedImage::StopBehavior, LAST_FRAME)
DALI_ENUM_TO_STRING_TABLE_END(STOP_BEHAVIOR)

// looping mode
DALI_ENUM_TO_STRING_TABLE_BEGIN(LOOPING_MODE)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::LottieAnimation::LoopingMode, RESTART)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::LottieAnimation::LoopingMode, AUTO_REVERSE)
DALI_ENUM_TO_STRING_TABLE_END(LOOPING_MODE)

DALI_ENUM_TO_STRING_TABLE_BEGIN(LOAD_POLICY)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::LoadPolicy, ATTACHED)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::LoadPolicy, IMMEDIATE)
DALI_ENUM_TO_STRING_TABLE_END(LOAD_POLICY)

// release policies
DALI_ENUM_TO_STRING_TABLE_BEGIN(RELEASE_POLICY)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::ReleasePolicy, DETACHED)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::ReleasePolicy, DESTROYED)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::ReleasePolicy, NEVER)
DALI_ENUM_TO_STRING_TABLE_END(RELEASE_POLICY)

constexpr float MINIMUM_FRAME_SPEED_FACTOR(0.01f);
constexpr float MAXIMUM_FRAME_SPEED_FACTOR(100.0f);

struct NameIndexMatch
{
  const char* const name;
  Property::Index   index;
};

const NameIndexMatch NAME_INDEX_MATCH_TABLE[] = {
  {SYNCHRONOUS_LOADING, Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING},
  {IMAGE_DESIRED_WIDTH, Ui::Integration::ImageVisual::Property::DESIRED_WIDTH},
  {IMAGE_DESIRED_HEIGHT, Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT},
  {LOAD_POLICY_NAME, Ui::Integration::ImageVisual::Property::LOAD_POLICY},
  {RELEASE_POLICY_NAME, Ui::Integration::ImageVisual::Property::RELEASE_POLICY},
  {FITTING_MODE, Ui::Integration::ImageVisual::Property::FITTING_MODE},
  {LOOP_COUNT_NAME, Ui::Integration::ImageVisual::Property::LOOP_COUNT},
  {PLAY_RANGE_NAME, Ui::Integration::ImageVisual::Property::PLAY_RANGE},
  {STOP_BEHAVIOR_NAME, Ui::Integration::ImageVisual::Property::STOP_BEHAVIOR},
  {LOOPING_MODE_NAME, Ui::Integration::ImageVisual::Property::LOOPING_MODE},
  {REDRAW_IN_SCALING_DOWN_NAME, Ui::Integration::ImageVisual::Property::REDRAW_IN_SCALING_DOWN},
  {REDRAW_IN_SCALING_UP_NAME, Ui::Integration::ImageVisual::Property::REDRAW_IN_SCALING_UP},
  {ENABLE_FRAME_CACHE, Ui::Integration::ImageVisual::Property::ENABLE_FRAME_CACHE},
  {NOTIFY_AFTER_RASTERIZATION, Ui::Integration::ImageVisual::Property::NOTIFY_AFTER_RASTERIZATION},
  {FRAME_SPEED_FACTOR, Ui::Integration::ImageVisual::Property::FRAME_SPEED_FACTOR},
  {RENDER_SCALE_NAME, Ui::Integration::ImageVisual::Property::RENDER_SCALE},
  {ENABLE_ASPECT_FIT_NAME, Ui::Integration::ImageVisual::Property::ENABLE_ASPECT_FIT},
};
const int NAME_INDEX_MATCH_TABLE_SIZE = sizeof(NAME_INDEX_MATCH_TABLE) / sizeof(NAME_INDEX_MATCH_TABLE[0]);

#if defined(DEBUG_ENABLED)
Debug::Filter* gVectorAnimationLogFilter = Debug::Filter::New(Debug::NoLogging, false, "LOG_VECTOR_ANIMATION");
#endif

Dali::PixelData GetDummyRGBAPixelData()
{
  static Dali::PixelData pixelDataRGBA = PixelData::New(new uint8_t[4]{0x00, 0x00, 0x00, 0x00}, 4, 1, 1, Pixel::RGBA8888, PixelData::DELETE_ARRAY);
  return pixelDataRGBA;
}
} // unnamed namespace

AnimatedVectorImageVisualPtr AnimatedVectorImageVisual::New(VisualFactoryCache&                             factoryCache,
                                                            ImageVisualShaderFactory&                       shaderFactory,
                                                            Ui::Integration::VisualFactory::CreationOptions creationOptions,
                                                            const VisualUrl&                                imageUrl,
                                                            const Property::Map&                            properties)
{
  AnimatedVectorImageVisualPtr visual(
    new AnimatedVectorImageVisual(factoryCache, shaderFactory, creationOptions, imageUrl, ImageDimensions{}));
  visual->SetProperties(properties);
  visual->Initialize();
  return visual;
}

AnimatedVectorImageVisualPtr AnimatedVectorImageVisual::New(VisualFactoryCache&                             factoryCache,
                                                            ImageVisualShaderFactory&                       shaderFactory,
                                                            Ui::Integration::VisualFactory::CreationOptions creationOptions,
                                                            const VisualUrl&                                imageUrl,
                                                            ImageDimensions                                 size)
{
  AnimatedVectorImageVisualPtr visual(new AnimatedVectorImageVisual(factoryCache, shaderFactory, creationOptions, imageUrl, size));
  visual->Initialize();
  return visual;
}

AnimatedVectorImageVisual::AnimatedVectorImageVisual(VisualFactoryCache&                             factoryCache,
                                                     ImageVisualShaderFactory&                       shaderFactory,
                                                     Ui::Integration::VisualFactory::CreationOptions creationOptions,
                                                     const VisualUrl&                                imageUrl,
                                                     ImageDimensions                                 size)
: Visual::Base(factoryCache, Ui::Integration::InternalVisualType::LOTTIE_ANIMATION, Visual::DecorationCapability::CORNER_RADIUS | Visual::DecorationCapability::BORDERLINE),
  mImageUrl(imageUrl),
  mAnimationData(),
  mVectorAnimationTask(VectorAnimationTask::New(factoryCache)),
  mImageVisualShaderFactory(shaderFactory),
  mVisualSize(),
  mVisualScale(Vector2::ONE),
  mDesiredSize(size),
  mPlacementActor(),
  mEventCallback(nullptr),
  mPixelArea(0.f, 0.f, 1.f, 1.f),
  mPixelAreaIndex(Property::INVALID_INDEX),
  mFrameSpeedFactor(1.0f),
  mRenderScale(1.0f),
  mPlayState(Ui::AnimatedImage::PlayState::STOPPED),
  mReleasePolicy(Ui::Image::ReleasePolicy::DETACHED),
  mLoadPolicy(Ui::Image::LoadPolicy::ATTACHED),
  mLastSentPlayStateId(0u),
  mLoadState(LoadState::NOT_STARTED),
  mRasterizeCompleted(false),
  mRendererAdded(false),
  mRedrawInScalingDown(true),
  mRedrawInScalingUp(true),
  mFrameCacheEnabled(false),
  mUseNativeImage(false),
  mNotifyAfterRasterization(false)
{
  // By default, load a file synchronously
  mImpl->mFlags |= Visual::Base::Impl::IS_SYNCHRONOUS_RESOURCE_LOADING;

  mImpl->mFittingModeRequired = true;

  if(creationOptions & Ui::Integration::VisualFactory::CreationOptions::IMAGE_VISUAL_IGNORE_VIEW_PADDING)
  {
    mImpl->mFlags |= Visual::Base::Impl::IS_FITTING_MODE_IGNORE_VIEW_PADDING;
  }
}

AnimatedVectorImageVisual::~AnimatedVectorImageVisual()
{
  if(Dali::Adaptor::IsAvailable())
  {
    if(mImageUrl.IsBufferResource())
    {
      TextureManager& textureManager = mFactoryCache.GetTextureManager();
      textureManager.RemoveEncodedImageBuffer(mImageUrl);
    }

    if(mEventCallback)
    {
      mFactoryCache.GetVectorAnimationManager().UnregisterEventCallback(mEventCallback);
      mEventCallback = nullptr;
    }

    // Finalize animation task and disconnect the signal in the main thread
    mVectorAnimationTask->ResourceReadySignal().Disconnect(this, &AnimatedVectorImageVisual::OnResourceReady);
    mVectorAnimationTask->Finalize();
  }

  if(DALI_UNLIKELY(!mAnimationData.dynamicProperties.empty()))
  {
    // Delete owned dynamic properties callback if exist
    for(auto&& dynamicPropertyInfo : mAnimationData.dynamicProperties)
    {
      delete dynamicPropertyInfo.callback;
    }
  }
}

void AnimatedVectorImageVisual::GetNaturalSize(Vector2& naturalSize)
{
  if(mDesiredSize.GetWidth() > 0 && mDesiredSize.GetHeight() > 0)
  {
    naturalSize.x = mDesiredSize.GetWidth();
    naturalSize.y = mDesiredSize.GetHeight();
  }
  else
  {
    if(mLoadState == LoadState::FAILED && mImpl->mRenderer)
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
      uint32_t width, height;
      mVectorAnimationTask->GetDefaultSize(width, height);
      if(width > 0u && height > 0u)
      {
        naturalSize.x = static_cast<float>(width);
        naturalSize.y = static_cast<float>(height);
      }
      else if(mVisualSize != Vector2::ZERO)
      {
        // Animation not yet loaded: fall back to last rendered size, in pixels at the scale of the
        // last transform. Report it in natural units.
        naturalSize = mVisualSize / (mImpl->mViewEffectiveScale > 0.0f ? mImpl->mViewEffectiveScale : 1.0f);
      }
    }
  }

  DALI_LOG_INFO(gVectorAnimationLogFilter, Debug::Verbose,
                "AnimatedVectorImageVisual::GetNaturalSize: w = %f, h = %f [%p]\n", naturalSize.width,
                naturalSize.height, this);
}

void AnimatedVectorImageVisual::DoCreatePropertyMap(Property::Map& map) const
{
  map.Clear();
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::LOTTIE_ANIMATION);
  if(mImageUrl.IsValid())
  {
    map.Insert(Ui::Integration::ImageVisual::Property::URL, ToPropertyValue(mImageUrl.GetUrl()));
  }
  map.Insert(Ui::Integration::ImageVisual::Property::LOOP_COUNT, mAnimationData.loopCount);

  uint32_t startFrame, endFrame;
  mVectorAnimationTask->GetPlayRange(startFrame, endFrame);

  Property::Array playRange;
  playRange.PushBack(static_cast<int32_t>(startFrame));
  playRange.PushBack(static_cast<int32_t>(endFrame));
  map.Insert(Ui::Integration::ImageVisual::Property::PLAY_RANGE, playRange);

  map.Insert(Ui::Integration::ImageVisual::Property::PLAY_STATE, static_cast<int32_t>(mPlayState));
  map.Insert(Ui::Integration::ImageVisual::Property::CURRENT_FRAME_NUMBER,
             static_cast<int32_t>(mVectorAnimationTask->GetCurrentFrameNumber()));
  map.Insert(Ui::Integration::ImageVisual::Property::TOTAL_FRAME_COUNT,
             static_cast<int32_t>(mVectorAnimationTask->GetTotalFrameCount()));

  map.Insert(Ui::Integration::ImageVisual::Property::STOP_BEHAVIOR, mAnimationData.stopBehavior);
  map.Insert(Ui::Integration::ImageVisual::Property::LOOPING_MODE, mAnimationData.loopingMode);
  map.Insert(Ui::Integration::ImageVisual::Property::REDRAW_IN_SCALING_DOWN, mRedrawInScalingDown);
  map.Insert(Ui::Integration::ImageVisual::Property::REDRAW_IN_SCALING_UP, mRedrawInScalingUp);

  Property::Map layerInfo;
  if(mLoadState == LoadState::LOADED)
  {
    mVectorAnimationTask->GetLayerInfo(layerInfo);
  }
  map.Insert(Ui::Integration::ImageVisual::Property::CONTENT_INFO, layerInfo);

  Property::Map markerInfo;
  if(mLoadState == LoadState::LOADED)
  {
    mVectorAnimationTask->GetMarkerInfo(markerInfo);
  }
  map.Insert(Ui::Integration::ImageVisual::Property::MARKER_INFO, markerInfo);

  map.Insert(Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING, IsSynchronousLoadingRequired());
  map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_WIDTH, mDesiredSize.GetWidth());
  map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT, mDesiredSize.GetHeight());
  map.Insert(Ui::Integration::ImageVisual::Property::LOAD_POLICY, mLoadPolicy);
  map.Insert(Ui::Integration::ImageVisual::Property::RELEASE_POLICY, mReleasePolicy);

  map.Insert(Ui::Integration::ImageVisual::Property::ENABLE_FRAME_CACHE, mFrameCacheEnabled);
  map.Insert(Ui::Integration::ImageVisual::Property::NOTIFY_AFTER_RASTERIZATION, mNotifyAfterRasterization);
  map.Insert(Ui::Integration::ImageVisual::Property::FRAME_SPEED_FACTOR, mFrameSpeedFactor);
  map.Insert(Ui::Integration::ImageVisual::Property::RENDER_SCALE, mRenderScale);
  map.Insert(Ui::Integration::ImageVisual::Property::ENABLE_ASPECT_FIT, mVectorAnimationTask->IsAspectFitEnabled());
}

void AnimatedVectorImageVisual::DoCreateInstancePropertyMap(Property::Map& map) const
{
  // Do nothing
}

void AnimatedVectorImageVisual::DoSetProperties(const Property::Map& propertyMap)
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

  EnsureLoading();
  TriggerVectorRasterization();
}

void AnimatedVectorImageVisual::DoSetProperty(Property::Index index, const Property::Value& value)
{
  switch(index)
  {
    case Ui::Integration::ImageVisual::Property::LOOP_COUNT:
    {
      int32_t loopCount;
      if(value.Get(loopCount))
      {
        mAnimationData.loopCount = loopCount;
        mAnimationData.resendFlag |= VectorAnimationTask::RESEND_LOOP_COUNT;
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::PLAY_RANGE:
    {
      const Property::Array* array = value.GetArray();
      if(array)
      {
        mAnimationData.playRange = *array;
        mAnimationData.resendFlag |= VectorAnimationTask::RESEND_PLAY_RANGE;
      }
      else if(value.GetType() == Property::STRING)
      {
        std::string markerName;
        if(GetStdString(value, markerName))
        {
          Property::Array markerArray;
          markerArray.Add(ToPropertyValue(markerName));
          mAnimationData.playRange = std::move(markerArray);
          mAnimationData.resendFlag |= VectorAnimationTask::RESEND_PLAY_RANGE;
        }
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::STOP_BEHAVIOR:
    {
      int32_t stopBehavior = static_cast<int32_t>(mAnimationData.stopBehavior);
      if(Scripting::GetEnumerationProperty(value, STOP_BEHAVIOR_TABLE, STOP_BEHAVIOR_TABLE_COUNT, stopBehavior))
      {
        mAnimationData.stopBehavior = static_cast<Ui::AnimatedImage::StopBehavior>(stopBehavior);
        mAnimationData.resendFlag |= VectorAnimationTask::RESEND_STOP_BEHAVIOR;
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::LOOPING_MODE:
    {
      int32_t loopingMode = static_cast<int32_t>(mAnimationData.loopingMode);
      if(Scripting::GetEnumerationProperty(value, LOOPING_MODE_TABLE, LOOPING_MODE_TABLE_COUNT, loopingMode))
      {
        mAnimationData.loopingMode = static_cast<Ui::LottieAnimation::LoopingMode>(loopingMode);
        mAnimationData.resendFlag |= VectorAnimationTask::RESEND_LOOPING_MODE;
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::REDRAW_IN_SCALING_DOWN:
    {
      bool redraw;
      if(value.Get(redraw))
      {
        mRedrawInScalingDown = redraw;
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::REDRAW_IN_SCALING_UP:
    {
      bool redraw;
      if(value.Get(redraw))
      {
        mRedrawInScalingUp = redraw;
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING:
    {
      bool sync = false;
      if(value.Get(sync))
      {
        if(sync)
        {
          mImpl->mFlags |= Visual::Base::Impl::IS_SYNCHRONOUS_RESOURCE_LOADING;
        }
        else
        {
          mImpl->mFlags &= ~Visual::Base::Impl::IS_SYNCHRONOUS_RESOURCE_LOADING;
        }
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::DESIRED_WIDTH:
    {
      int32_t desiredWidth = 0;
      if(value.Get(desiredWidth))
      {
        mDesiredSize.SetWidth(desiredWidth);
        SetVectorImageSize();
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT:
    {
      int32_t desiredHeight = 0;
      if(value.Get(desiredHeight))
      {
        mDesiredSize.SetHeight(desiredHeight);
        SetVectorImageSize();
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::LOAD_POLICY:
    {
      int32_t policy = static_cast<int32_t>(mLoadPolicy);
      if(Scripting::GetEnumerationProperty(value, LOAD_POLICY_TABLE, LOAD_POLICY_TABLE_COUNT, policy))
      {
        mLoadPolicy = static_cast<Ui::Image::LoadPolicy>(policy);
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::RELEASE_POLICY:
    {
      int32_t releasePolicy = static_cast<int32_t>(mReleasePolicy);
      if(DALI_LIKELY(Scripting::GetEnumerationProperty(value, RELEASE_POLICY_TABLE, RELEASE_POLICY_TABLE_COUNT,
                                                       releasePolicy)))
      {
        mReleasePolicy = static_cast<Ui::Image::ReleasePolicy>(releasePolicy);
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::ENABLE_FRAME_CACHE:
    {
      bool frameCacheEnabled = false;
      if(value.Get(frameCacheEnabled))
      {
        mFrameCacheEnabled = frameCacheEnabled;
        if(mVectorAnimationTask)
        {
          mVectorAnimationTask->KeepRasterizedBuffer(mFrameCacheEnabled);
        }
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::NOTIFY_AFTER_RASTERIZATION:
    {
      bool notifyAfterRasterization = false;
      if(value.Get(notifyAfterRasterization))
      {
        if(mNotifyAfterRasterization != notifyAfterRasterization)
        {
          mNotifyAfterRasterization = notifyAfterRasterization;

          mAnimationData.notifyAfterRasterization = mNotifyAfterRasterization;
          mAnimationData.resendFlag |= VectorAnimationTask::RESEND_NOTIFY_AFTER_RASTERIZATION;
        }
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::FRAME_SPEED_FACTOR:
    {
      float frameSpeedFactor = 1.0f;
      if(value.Get(frameSpeedFactor))
      {
        // TODO : Could we remove this limitation?
        Dali::ClampInPlace(frameSpeedFactor, MINIMUM_FRAME_SPEED_FACTOR, MAXIMUM_FRAME_SPEED_FACTOR);

        if(!Dali::Equals(mFrameSpeedFactor, frameSpeedFactor))
        {
          mFrameSpeedFactor = frameSpeedFactor;

          mAnimationData.frameSpeedFactor = mFrameSpeedFactor;
          mAnimationData.resendFlag |= VectorAnimationTask::RESEND_FRAME_SPEED_FACTOR;
        }
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::RENDER_SCALE:
    {
      float renderScale = 1.0f;
      if(value.Get(renderScale))
      {
        mRenderScale = renderScale;
        SetVectorImageSize();
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::ENABLE_ASPECT_FIT:
    {
      bool aspectFitEnabled = true;
      if(value.Get(aspectFitEnabled))
      {
        if(mVectorAnimationTask)
        {
          mVectorAnimationTask->SetAspectFitEnabled(aspectFitEnabled);
        }
      }
      break;
    }
    case Ui::Integration::ImageVisual::Property::PIXEL_AREA:
    {
      value.Get(mPixelArea);
      if(mImpl->mRenderer)
      {
        if(mPixelAreaIndex != Property::INVALID_INDEX)
        {
          mImpl->mRenderer.SetProperty(mPixelAreaIndex, mPixelArea);
        }
        else
        {
          mPixelAreaIndex = mImpl->mRenderer.RegisterUniqueProperty(Ui::Integration::ImageVisual::Property::PIXEL_AREA,
                                                                    PIXEL_AREA_UNIFORM_NAME, mPixelArea);
        }
      }
      break;
    }
  }
}

Dali::Property AnimatedVectorImageVisual::OnGetPropertyObject(Dali::Property::Key key, bool changeProperties)
{
  if((key.type == Property::Key::Type::INDEX && key.indexKey == Ui::Integration::ImageVisual::Property::PIXEL_AREA) ||
     (key.type == Property::Key::Type::STRING && key.stringKey == PIXEL_AREA_UNIFORM_NAME))
  {
    if(DALI_LIKELY(mImpl->mRenderer))
    {
      if(mPixelAreaIndex == Property::INVALID_INDEX)
      {
        mPixelAreaIndex = mImpl->mRenderer.RegisterProperty(Ui::Integration::ImageVisual::Property::PIXEL_AREA,
                                                            PIXEL_AREA_UNIFORM_NAME, mPixelArea);
      }
      return Dali::Property(mImpl->mRenderer, mPixelAreaIndex);
    }
  }

  Handle handle;
  return Dali::Property(handle, Property::INVALID_INDEX);
}

void AnimatedVectorImageVisual::OnInitialize(void)
{
  mVectorAnimationTask->ResourceReadySignal().Connect(this, &AnimatedVectorImageVisual::OnResourceReady);
  mVectorAnimationTask->SetAnimationFinishedCallback(
    MakeCallback(this, &AnimatedVectorImageVisual::OnAnimationFinished));

  if(mImageUrl.IsBufferResource())
  {
    // Increase reference count of External Resources :
    // EncodedImageBuffer.
    // Reference count will be decreased at destructor of the visual.
    TextureManager& textureManager = mFactoryCache.GetTextureManager();
    textureManager.UseExternalResource(mImageUrl);
  }

  mVectorAnimationTask->KeepRasterizedBuffer(mFrameCacheEnabled);

  Shader shader = GenerateShader();

  Geometry geometry = mFactoryCache.GetGeometry(VisualFactoryCache::QUAD_GEOMETRY);

  mImpl->mRenderer = DecoratedVisualRenderer::New(geometry, shader);

  TextureSet textureSet = TextureSet::New();
  mImpl->mRenderer.SetTextures(textureSet);

  // Register transform properties
  mImpl->SetTransformUniforms(mImpl->mRenderer);

  if(mPixelArea != FULL_TEXTURE_RECT)
  {
    mPixelAreaIndex = mImpl->mRenderer.RegisterUniqueProperty(Ui::Integration::ImageVisual::Property::PIXEL_AREA,
                                                              PIXEL_AREA_UNIFORM_NAME, mPixelArea);
  }

  mVectorAnimationTask->SetRenderer(mImpl->mRenderer);
  EnsureLoading();
}

void AnimatedVectorImageVisual::DoSetOnScene(Actor& actor)
{
  // Defer the rasterisation task until we get given a size (by Size Negotiation algorithm)

  // Hold the weak handle of the placement actor and delay the adding of renderer until the rasterization is finished.
  mPlacementActor = actor;
  actor.OnSceneVisibilityChangedSignal().Connect(this, &AnimatedVectorImageVisual::OnControlEffectiveVisibilityChanged);
  EnsureLoading();

  if(mLoadState == LoadState::FAILED)
  {
    Vector2 imageSize = actor.GetProperty(Actor::Property::SIZE).Get<Vector2>();
    mFactoryCache.UpdateBrokenImageRenderer(mImpl->mRenderer, imageSize, false);
    ApplyBrokenImageBlending();
    actor.AddRenderer(mImpl->mRenderer);
    mRendererAdded = true;
    ResourceReady(Ui::Visual::ResourceStatus::FAILED);
  }
  else
  {
    // Add property notification for scaling & size
    mScaleNotification = actor.AddPropertyNotification(Actor::Property::WORLD_SCALE, StepCondition(0.1f, 1.0f));
    mScaleNotification.NotifySignal().Connect(this, &AnimatedVectorImageVisual::OnScaleNotification);

    mSizeNotification = actor.AddPropertyNotification(Actor::Property::SIZE, StepCondition(3.0f));
    mSizeNotification.NotifySignal().Connect(this, &AnimatedVectorImageVisual::OnSizeNotification);

    if(mImpl->mEventObserver)
    {
      // The visual needs it's size set before it can be rasterized hence request relayout once on stage
      mImpl->mEventObserver->RelayoutRequest(*this);
    }

    // Check whether we can re-use latest frame.
    if(mReleasePolicy != Ui::Image::ReleasePolicy::DETACHED && mRasterizeCompleted)
    {
      DALI_LOG_DEBUG_INFO("[%p] Reuse cached texture (url:%s)\n", this, mImageUrl.GetEllipsedUrl().c_str());

      // Call OnResourceReady synchronously.
      OnResourceReady(VectorAnimationTask::ResourceStatus::READY);
    }
    else
    {
      mAnimationData.resendFlag |= VectorAnimationTask::RESEND_NEED_RESOURCE_READY;
      TriggerVectorRasterization();
    }
  }

  DALI_LOG_INFO(gVectorAnimationLogFilter, Debug::Verbose, "AnimatedVectorImageVisual::DoSetOnScene [%p]\n", this);
}

void AnimatedVectorImageVisual::DoSetOffScene(Actor& actor)
{
  StopAnimation();
  TriggerVectorRasterization();

  if(mImpl->mRenderer)
  {
    actor.RemoveRenderer(mImpl->mRenderer);
    mRendererAdded = false;
  }

  // Remove property notification
  actor.RemovePropertyNotification(mScaleNotification);
  actor.RemovePropertyNotification(mSizeNotification);

  actor.OnSceneVisibilityChangedSignal().Disconnect(this, &AnimatedVectorImageVisual::OnControlEffectiveVisibilityChanged);

  mPlacementActor.Reset();

  if(mReleasePolicy == Ui::Image::ReleasePolicy::DETACHED)
  {
    mImpl->mResourceStatus = Ui::Visual::ResourceStatus::PREPARING;

    // Reset the visual size to zero so that when adding the actor back to stage the rasterization is forced
    mRasterizeCompleted   = false;
    mVisualSize           = Vector2::ZERO;
    mVisualScale          = Vector2::ONE;
    mAnimationData.width  = 0;
    mAnimationData.height = 0;

    // Remove textureset now.
    // TODO : Could we reset textureset here?
    // mImpl->mRenderer.RemoveTextures();
  }

  DALI_LOG_INFO(gVectorAnimationLogFilter, Debug::Verbose, "AnimatedVectorImageVisual::DoSetOffScene [%p]\n", this);
}

void AnimatedVectorImageVisual::OnApplyFittingMode(const Vector2& controlSize, const Insets& padding, float effectiveScale)
{
  DoApplyFittingMode(controlSize, padding, effectiveScale, Ui::Image::FittingMode::FIT_KEEP_ASPECT_RATIO);
}

void AnimatedVectorImageVisual::OnSetTransform()
{
  if(mImpl->mRenderer && mImpl->mTransformMapChanged)
  {
    mImpl->SetTransformUniforms(mImpl->mRenderer);
  }

  if(IsOnScene())
  {
    Vector2 visualSize = mImpl->GetTransformVisualSize(mImpl->mControlSize);

    if(visualSize != mVisualSize)
    {
      DALI_LOG_INFO(gVectorAnimationLogFilter, Debug::Verbose,
                    "AnimatedVectorImageVisual::OnSetTransform: width = %f, height = %f [%p]\n", visualSize.width,
                    visualSize.height, this);

      mVisualSize = visualSize;

      SetVectorImageSize();

      if(mPlayState == Ui::AnimatedImage::PlayState::PLAYING &&
         mAnimationData.playState != Ui::AnimatedImage::PlayState::PLAYING)
      {
        mAnimationData.playState = Ui::AnimatedImage::PlayState::PLAYING;
        mAnimationData.resendFlag |= VectorAnimationTask::RESEND_PLAY_STATE;
      }

      TriggerVectorRasterization();
    }
  }
}

void AnimatedVectorImageVisual::UpdateShader()
{
  if(mImpl->mRenderer)
  {
    Shader shader = GenerateShader();
    mImpl->mRenderer.SetShader(shader);
  }
}

void AnimatedVectorImageVisual::OnDoAction(const Property::Index actionId, const Property::Value& attributes)
{
  // Check if action is valid for this visual type and perform action if possible
  switch(actionId)
  {
    case Dali::Ui::Integration::AnimatedVectorImageVisual::Action::PLAY:
    {
      if(IsOnScene() && mVisualSize != Vector2::ZERO)
      {
        // Always resend Playing state. If task is already playing, it will be ignored at Rasterize time.
        mAnimationData.playState = Ui::AnimatedImage::PlayState::PLAYING;
        mAnimationData.resendFlag |= VectorAnimationTask::RESEND_PLAY_STATE;
      }
      DALI_LOG_DEBUG_INFO("[%p] Play request (url:%s)\n", this, mImageUrl.GetEllipsedUrl().c_str());
      mPlayState = Ui::AnimatedImage::PlayState::PLAYING;
      break;
    }
    case Dali::Ui::Integration::AnimatedVectorImageVisual::Action::PAUSE:
    {
      if(mAnimationData.playState == Ui::AnimatedImage::PlayState::PLAYING)
      {
        mAnimationData.playState = Ui::AnimatedImage::PlayState::PAUSED;
        mAnimationData.resendFlag |= VectorAnimationTask::RESEND_PLAY_STATE;
      }
      DALI_LOG_DEBUG_INFO("[%p] Pause request (url:%s)\n", this, mImageUrl.GetEllipsedUrl().c_str());
      mPlayState = Ui::AnimatedImage::PlayState::PAUSED;
      break;
    }
    case Dali::Ui::Integration::AnimatedVectorImageVisual::Action::STOP:
    {
      if(mAnimationData.playState != Ui::AnimatedImage::PlayState::STOPPED)
      {
        mAnimationData.playState = Ui::AnimatedImage::PlayState::STOPPED;
        mAnimationData.resendFlag |= VectorAnimationTask::RESEND_PLAY_STATE;
      }
      DALI_LOG_DEBUG_INFO("[%p] Stop request (url:%s)\n", this, mImageUrl.GetEllipsedUrl().c_str());
      mPlayState = Ui::AnimatedImage::PlayState::STOPPED;
      break;
    }
    case Dali::Ui::Integration::AnimatedVectorImageVisual::Action::JUMP_TO:
    {
      int32_t frameNumber;
      if(attributes.Get(frameNumber))
      {
        mAnimationData.currentFrame = frameNumber;
        mAnimationData.resendFlag |= VectorAnimationTask::RESEND_CURRENT_FRAME;
        DALI_LOG_DEBUG_INFO("[%p] Jump to (%d) request (url:%s)\n", this, frameNumber,
                            mImageUrl.GetEllipsedUrl().c_str());
      }
      break;
    }
    case Dali::Ui::Integration::AnimatedVectorImageVisual::Action::FLUSH:
    {
      if(DALI_LIKELY(Dali::Adaptor::IsAvailable()))
      {
        DALI_LOG_DEBUG_INFO("[%p] Flush request (url:%s)\n", this, mImageUrl.GetEllipsedUrl().c_str());
        SendAnimationData();
      }
      break;
    }
  }

  TriggerVectorRasterization();
}

void AnimatedVectorImageVisual::OnDoActionExtension(const Property::Index actionId, const Dali::Any& attributes)
{
  switch(actionId)
  {
    case Dali::Ui::Integration::AnimatedVectorImageVisual::Action::SET_DYNAMIC_PROPERTY:
    {
      Dali::Ui::Integration::AnimatedVectorImageVisual::DynamicProperty info =
        AnyCast<Dali::Ui::Integration::AnimatedVectorImageVisual::DynamicProperty>(attributes);
      mAnimationData.dynamicProperties.push_back(info);
      mAnimationData.resendFlag |= VectorAnimationTask::RESEND_DYNAMIC_PROPERTY;
      break;
    }
  }

  TriggerVectorRasterization();
}

void AnimatedVectorImageVisual::OnResourceReady(VectorAnimationTask::ResourceStatus status)
{
  DALI_LOG_DEBUG_INFO("[%p] OnResourceReady (status:%d) (url:%s)\n", this, static_cast<int>(status),
                      mImageUrl.GetEllipsedUrl().c_str());

  AnimatedVectorImageVisualPtr self = this; // Keep reference until this API finished

  if(status == VectorAnimationTask::ResourceStatus::LOADED)
  {
    mLoadState = LoadState::LOADED;
    if(mImpl->mEventObserver)
    {
      mImpl->mEventObserver->RelayoutRequest(*this);
    }
    TriggerVectorRasterization();
  }
  else
  {
    mRasterizeCompleted = true;

    if(status == VectorAnimationTask::ResourceStatus::FAILED)
    {
      mLoadState = LoadState::FAILED;
    }
    if(status == VectorAnimationTask::ResourceStatus::READY)
    {
      // Texture was ready. Change the shader if we need.
      bool useNativeImage = false;
      if(mImpl->mRenderer)
      {
        auto textureSet = mImpl->mRenderer.GetTextures();
        if(textureSet && textureSet.GetTextureCount() > 0)
        {
          auto texture = textureSet.GetTexture(0u);
          if(texture)
          {
            useNativeImage = DevelTexture::IsNative(texture);

            if(DALI_UNLIKELY(Dali::Integration::IsGpuMemoryProfileEnabled()))
            {
              if(useNativeImage)
              {
                // Call Upload API, only for add informations of GPU memory usage.
                Dali::Integration::TextureUploadWithContent(texture, GetDummyRGBAPixelData(), ToDaliString(mImageUrl.GetUrl()), Dali::Integration::TextureContextTypeHint::NATIVE_LOTTIE_IMAGE, true);
              }
            }

            if(mUseNativeImage != useNativeImage)
            {
              mUseNativeImage = useNativeImage;
              UpdateShader();
            }
          }
        }
      }
    }

    // If weak handle is holding a placement actor, it is the time to add the renderer to actor.
    Actor actor = mPlacementActor.GetHandle();
    if(actor && !mRendererAdded)
    {
      if(mLoadState != LoadState::FAILED)
      {
        actor.AddRenderer(mImpl->mRenderer);
        ResourceReady(Ui::Visual::ResourceStatus::READY);
      }
      else
      {
        Vector2 imageSize = actor.GetProperty(Actor::Property::SIZE).Get<Vector2>();
        mFactoryCache.UpdateBrokenImageRenderer(mImpl->mRenderer, imageSize, false);
        ApplyBrokenImageBlending();
        actor.AddRenderer(mImpl->mRenderer);
        ResourceReady(Ui::Visual::ResourceStatus::FAILED);
      }

      mRendererAdded = true;
    }
  }

  DALI_LOG_INFO(gVectorAnimationLogFilter, Debug::Verbose, "status = %d [%p]\n", status, this);
}

void AnimatedVectorImageVisual::OnAnimationFinished(uint32_t playStateId)
{
  DALI_LOG_DEBUG_INFO("[%p] OnAnimationFinished (id : %u vs %u) (url:%s)\n", this, mLastSentPlayStateId, playStateId,
                      mImageUrl.GetEllipsedUrl().c_str());

  // Only send event when animation is finished by the last Play/Pause/Stop request.
  // A new play state request can be pending before its ID is assigned in SendAnimationData().
  // In that case, the callback belongs to the previous animation even if the IDs still match.
  if(mLastSentPlayStateId != playStateId ||
     (mAnimationData.resendFlag & VectorAnimationTask::RESEND_PLAY_STATE))
  {
    return;
  }

  AnimatedVectorImageVisualPtr self = this; // Keep reference until this API finished

  DALI_LOG_INFO(gVectorAnimationLogFilter, Debug::Verbose,
                "AnimatedVectorImageVisual::OnAnimationFinished: action state = %d [%p]\n", mPlayState, this);

  if(mPlayState != Ui::AnimatedImage::PlayState::STOPPED)
  {
    mPlayState = Ui::AnimatedImage::PlayState::STOPPED;

    mAnimationData.playState = Ui::AnimatedImage::PlayState::STOPPED;

    if(mImpl->mEventObserver)
    {
      mImpl->mEventObserver->NotifyVisualEvent(*this, Dali::Ui::Integration::AnimatedVectorImageVisual::Signal::ANIMATION_FINISHED);
    }
  }

  if(!mNotifyAfterRasterization && mImpl->mRenderer)
  {
    mImpl->mRenderer.SetProperty(DevelRenderer::Property::RENDERING_BEHAVIOR, DevelRenderer::Rendering::IF_REQUIRED);
  }
}

void AnimatedVectorImageVisual::EnsureLoading()
{
  if(mLoadState != LoadState::NOT_STARTED || !mImpl->mRenderer)
  {
    return;
  }
  Actor actor = mPlacementActor.GetHandle();
  if(mLoadPolicy != Ui::Image::LoadPolicy::IMMEDIATE && (!actor || !actor.IsOnSceneVisible()))
  {
    return;
  }
  mLoadState = LoadState::LOADING; // RequestLoad can complete synchronously.
  EncodedImageBuffer buffer;
  if(mImageUrl.IsBufferResource())
  {
    buffer = mFactoryCache.GetTextureManager().GetEncodedImageBuffer(mImageUrl);
  }
  mVectorAnimationTask->RequestLoad(mImageUrl, buffer, IsSynchronousLoadingRequired());
}

void AnimatedVectorImageVisual::SendAnimationData()
{
  if(mLoadState != LoadState::LOADED)
  {
    return; // Retain settings and callbacks until frame metadata is available.
  }
  if(mAnimationData.resendFlag)
  {
    if(mAnimationData.resendFlag & VectorAnimationTask::RESEND_PLAY_STATE)
    {
      // Keep last sent playId. It will be used when we try to emit AnimationFinished signal.
      // The OnAnimationFinished signal what before Play/Pause/Stop action send could be come after action sent.
      // To ensure the OnAnimationFinished signal comes belong to what we sent, we need to keep last sent playId.
      mAnimationData.playStateId = ++mLastSentPlayStateId;
      DALI_LOG_DEBUG_INFO("[%p] Resend play state request (id:%u) (state:%d,%d) (url:%s)\n", this, mLastSentPlayStateId,
                          static_cast<int>(mPlayState), static_cast<int>(mAnimationData.playState),
                          mImageUrl.GetEllipsedUrl().c_str());
    }
    mVectorAnimationTask->SetAnimationData(mAnimationData);

    if(mAnimationData.resendFlag & VectorAnimationTask::RESEND_DYNAMIC_PROPERTY)
    {
      // Remove applied dynamic properties
      mAnimationData.dynamicProperties.clear();
    }

    if(mImpl->mRenderer && ((mAnimationData.resendFlag & VectorAnimationTask::RESEND_PLAY_STATE) ||
                            (mAnimationData.resendFlag & VectorAnimationTask::RESEND_NOTIFY_AFTER_RASTERIZATION)))
    {
      if(!mNotifyAfterRasterization && mPlayState == Ui::AnimatedImage::PlayState::PLAYING)
      {
        // Make rendering behaviour if we don't notify after rasterization, but animation playing.
        mImpl->mRenderer.SetProperty(DevelRenderer::Property::RENDERING_BEHAVIOR,
                                     DevelRenderer::Rendering::CONTINUOUSLY);
      }
      else
      {
        // Otherwise, notify will be sended after rasterization. Make behaviour as required.
        mImpl->mRenderer.SetProperty(DevelRenderer::Property::RENDERING_BEHAVIOR,
                                     DevelRenderer::Rendering::IF_REQUIRED);
      }
    }

    mAnimationData.resendFlag = 0;
  }
}

void AnimatedVectorImageVisual::SetVectorImageSize()
{
  uint32_t width, height;
  if(mDesiredSize.GetWidth() > 0 && mDesiredSize.GetHeight() > 0)
  {
    width  = mDesiredSize.GetWidth();
    height = mDesiredSize.GetHeight();
  }
  else
  {
    width  = static_cast<uint32_t>(std::roundf(mVisualSize.width * mVisualScale.width * std::fabs(mRenderScale)));
    height = static_cast<uint32_t>(std::roundf(mVisualSize.height * mVisualScale.height * std::fabs(mRenderScale)));
  }

  if(mAnimationData.width != width || mAnimationData.height != height)
  {
    mAnimationData.width  = width;
    mAnimationData.height = height;
    mAnimationData.resendFlag |= VectorAnimationTask::RESEND_SIZE;
  }
}

void AnimatedVectorImageVisual::StopAnimation()
{
  if(mAnimationData.playState != Ui::AnimatedImage::PlayState::STOPPED)
  {
    mAnimationData.playState = Ui::AnimatedImage::PlayState::STOPPED;
    mAnimationData.resendFlag |= VectorAnimationTask::RESEND_PLAY_STATE;

    mPlayState = Ui::AnimatedImage::PlayState::STOPPED;
  }
}

void AnimatedVectorImageVisual::ApplyBrokenImageBlending()
{
  const bool preMultiplied = TextureManager::IsAlphaPreMultiplied(mImpl->mRenderer.GetTextures());
  if(preMultiplied)
  {
    mImpl->mFlags |= Visual::Base::Impl::IS_PRE_MULTIPLIED_ALPHA;
  }
  else
  {
    mImpl->mFlags &= ~Visual::Base::Impl::IS_PRE_MULTIPLIED_ALPHA;
  }

  // The shader takes the texture as pre-multiplied unless the renderer says otherwise.
  mImpl->mRenderer.RegisterProperty(PRE_MULTIPLIED_ALPHA, preMultiplied ? 1.0f : 0.0f);
  mImpl->mRenderer.SetProperty(Renderer::Property::BLEND_PRE_MULTIPLIED_ALPHA, preMultiplied);
}

void AnimatedVectorImageVisual::TriggerVectorRasterization()
{
  if(mLoadState == LoadState::LOADED && !mEventCallback && Dali::Adaptor::IsAvailable())
  {
    mEventCallback               = MakeCallback(this, &AnimatedVectorImageVisual::OnProcessEvents);
    auto& vectorAnimationManager = mFactoryCache.GetVectorAnimationManager();
    vectorAnimationManager.RegisterEventCallback(mEventCallback);

    // LAYOUT PROCESSING WINDOW, pass half. This method is reachable from inside a
    // Measure/Arrange pass -- a visual created from a view's OnMeasure, a fitting-mode
    // transform applied from its OnArrange, or any DoAction on this visual -- and an
    // unconditional main-loop wake there lets a per-pass producer drive ProcessEvents
    // forever. Only the WAKE is parked; the callback registered above is always kept,
    // so no work is lost:
    //  - the manager registers itself as a ONCE POST processor, and a registration made
    //    during the pre phase is drained by RunPostProcessors() in the SAME ProcessEvents
    //    cycle, so the animation data still reaches the task this frame;
    //  - the rasterized frame comes back on the vector animation thread's own event-thread
    //    trigger, which wakes the main loop independently of this request.
    // A pass driven by an explicit View::Measure()/Arrange() outside ProcessEvents parks
    // like every other in-window request: retained, and serviced by the next independently
    // triggered cycle (docs/layout-structure.md, "The layout processing window").
    // The LayoutFinished half is deliberately NOT gated: a slot runs in the post phase,
    // after the once-post bucket has been swapped and drained, so its registration lands in
    // the next cycle and this wake is the only thing that can service it. The framework's
    // own post-phase entry -- ViewDataImpl::OnLayoutFinished -> ApplyFittingMode ->
    // OnSetTransform on a fitting-mode visual -- runs at pass depth 0 and stays ungated for
    // the same reason; it converges because OnSetTransform only triggers when the visual
    // size actually changed.
    if(!Internal::ViewDataImpl::IsLayoutPassOnStack())
    {
      Dali::Adaptor::Get().RequestProcessEventsAndUpdate(); // Trigger event processing
    }
  }
}

void AnimatedVectorImageVisual::OnScaleNotification(PropertyNotification source)
{
  Actor actor = mPlacementActor.GetHandle();
  if(actor)
  {
    Vector3 scale = actor.GetProperty<Vector3>(Actor::Property::WORLD_SCALE);

    if((!Dali::Equals(mVisualScale.width, scale.width) || !Dali::Equals(mVisualScale.height, scale.height)))
    {
      bool redrawInScalingDown = mRedrawInScalingDown && (scale.width <= 1.0f || scale.height <= 1.0f);
      bool redrawInScalingUp   = mRedrawInScalingUp && (scale.width >= 1.0f || scale.height >= 1.0f);

      if(redrawInScalingDown || redrawInScalingUp)
      {
        mVisualScale.width  = scale.width;
        mVisualScale.height = scale.height;

        DALI_LOG_INFO(gVectorAnimationLogFilter, Debug::Verbose,
                      "AnimatedVectorImageVisual::OnScaleNotification: scale = %f, %f [%p]\n", mVisualScale.width,
                      mVisualScale.height, this);

        SetVectorImageSize();
        SendAnimationData();

        Dali::Adaptor::Get().RequestProcessEventsAndUpdate(); // Trigger event processing
      }
    }
  }
}

void AnimatedVectorImageVisual::OnSizeNotification(PropertyNotification source)
{
  Actor actor = mPlacementActor.GetHandle();
  if(actor)
  {
    Vector3 size    = actor.GetCurrentProperty<Vector3>(Actor::Property::SIZE);
    Vector2 newSize = mImpl->GetTransformVisualSize(Vector2(size));
    if(Dali::EqualsZero(newSize.width) || Dali::EqualsZero(newSize.height))
    {
      newSize = Vector2(size);
    }

    if(!Dali::Equals(mVisualSize.width, newSize.width) || !Dali::Equals(mVisualSize.height, newSize.height))
    {
      mVisualSize.width  = newSize.width;
      mVisualSize.height = newSize.height;

      DALI_LOG_INFO(gVectorAnimationLogFilter, Debug::Verbose,
                    "AnimatedVectorImageVisual::OnSizeNotification: size = %f, %f [%p]\n", mVisualSize.width,
                    mVisualSize.height, this);

      SetVectorImageSize();
      SendAnimationData();

      Dali::Adaptor::Get().RequestProcessEventsAndUpdate(); // Trigger event processing
    }
  }
}

void AnimatedVectorImageVisual::OnControlEffectiveVisibilityChanged(Actor actor, bool visible)
{
  if(visible)
  {
    EnsureLoading();
  }
  else
  {
    StopAnimation();
    TriggerVectorRasterization();

    DALI_LOG_INFO(gVectorAnimationLogFilter, Debug::Verbose,
                  "AnimatedVectorImageVisual::OnControlEffectiveVisibilityChanged: invisibile. Pause animation [%p]\n",
                  this);
  }
}

void AnimatedVectorImageVisual::OnProcessEvents()
{
  SendAnimationData();

  mEventCallback = nullptr; // The callback will be deleted in the VectorAnimationManager
}

Shader AnimatedVectorImageVisual::GenerateShader() const
{
  Shader shader;
  if(IsUsingCustomShader())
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
  else
  {
    shader = mImageVisualShaderFactory.GetShader(
      mFactoryCache, ImageVisualShaderFeature::FeatureBuilder()
                       .EnableRoundedCorner(IsRoundedCornerRequired(), IsSquircleCornerRequired())
                       .EnableBorderline(IsBorderlineRequired())
                       .SetTextureForFragmentShaderCheck(
                         mUseNativeImage ? mImpl->mRenderer.GetTextures().GetTexture(0) : Dali::Texture()));
  }
  return shader;
}

} // namespace Internal

} // namespace Ui

} //namespace DALI_NAMESPACE
