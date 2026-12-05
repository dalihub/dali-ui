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
#include <dali-ui-foundation/internal/visuals/image/image-visual.h>

// EXTERNAL HEADERS
#include <dali/devel-api/adaptor-framework/async-task-manager.h>
#include <dali/devel-api/adaptor-framework/image-loading-devel.h>
#include <dali/devel-api/rendering/renderer-devel.h>
#include <dali/devel-api/rendering/texture-devel.h>
#include <dali/devel-api/scripting/enum-helper.h>
#include <dali/devel-api/scripting/scripting.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/rendering/decorated-visual-renderer.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/actors/layer.h>
#include <algorithm>
#include <cmath>
#include <cstring> // for strlen()
#include <limits>

// INTERNAL HEADERS
#include <dali-ui-foundation/integration-api/visuals/image-visual-actions-integ.h>
#include <dali-ui-foundation/integration-api/visuals/image-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-properties-integ.h>
#include <dali-ui-foundation/internal/texture-manager/texture-manager-impl.h>
#include <dali-ui-foundation/internal/visuals/image/image-visual-shader-factory.h>
#include <dali-ui-foundation/internal/visuals/image/image-visual-shader-feature-builder.h>
#include <dali-ui-foundation/internal/visuals/visual-base-data-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-base-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-factory-cache.h>
#include <dali-ui-foundation/internal/visuals/visual-factory-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-string-constants.h>
#include <dali-ui-foundation/internal/visuals/visual-url.h>
#include <dali-ui-foundation/public-api/visuals/visual-types.h>

using Dali::Integration::GetStdString;
using Dali::Integration::ToDaliString;
using Dali::Integration::ToDaliStringView;
using Dali::Integration::ToPropertyValue;
using Dali::Integration::ToStdStringView;

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{
namespace
{
// sampling modes
DALI_ENUM_TO_STRING_TABLE_BEGIN(SAMPLING_MODE)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::SamplingMode, BOX)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::SamplingMode, NEAREST)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::SamplingMode, LINEAR)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::SamplingMode, BOX_THEN_NEAREST)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::SamplingMode, BOX_THEN_LINEAR)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::SamplingMode, NO_FILTER)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::SamplingMode, DONT_CARE)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::SamplingMode, LANCZOS)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::SamplingMode, BOX_THEN_LANCZOS)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Dali::Ui::Image::SamplingMode, DEFAULT)
DALI_ENUM_TO_STRING_TABLE_END(SAMPLING_MODE)

// wrap modes
DALI_ENUM_TO_STRING_TABLE_BEGIN(WRAP_MODE)
  DALI_ENUM_TO_STRING_WITH_SCOPE(Dali::WrapMode, DEFAULT)
  DALI_ENUM_TO_STRING_WITH_SCOPE(Dali::WrapMode, CLAMP_TO_EDGE)
  DALI_ENUM_TO_STRING_WITH_SCOPE(Dali::WrapMode, REPEAT)
  DALI_ENUM_TO_STRING_WITH_SCOPE(Dali::WrapMode, MIRRORED_REPEAT)
DALI_ENUM_TO_STRING_TABLE_END(WRAP_MODE)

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

const Vector4 FULL_TEXTURE_RECT(0.f, 0.f, 1.f, 1.f);

constexpr float ALPHA_VALUE_PREMULTIPLIED(1.0f);

constexpr uint32_t TEXTURE_COUNT_FOR_GPU_ALPHA_MASK = 2u;
constexpr uint32_t TEXTURE_COUNT_FOR_GPU_YUV_TO_RGB = 3u;

struct NameIndexMatch
{
  const char* const name;
  Property::Index   index;
};

const NameIndexMatch NAME_INDEX_MATCH_TABLE[] = {
  {IMAGE_SAMPLING_MODE, Ui::Integration::ImageVisual::Property::SAMPLING_MODE},
  {IMAGE_DESIRED_WIDTH, Ui::Integration::ImageVisual::Property::DESIRED_WIDTH},
  {IMAGE_DESIRED_HEIGHT, Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT},
  {PIXEL_AREA_UNIFORM_NAME, Ui::Integration::ImageVisual::Property::PIXEL_AREA},
  {IMAGE_WRAP_MODE_U, Ui::Integration::ImageVisual::Property::WRAP_MODE_U},
  {IMAGE_WRAP_MODE_V, Ui::Integration::ImageVisual::Property::WRAP_MODE_V},
  {PRE_MULTIPLIED_ALPHA, Ui::Integration::ImageVisual::Property::PRE_MULTIPLIED_ALPHA},
  {SYNCHRONOUS_LOADING, Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING},
  {ALPHA_MASK_URL, Ui::Integration::ImageVisual::Property::ALPHA_MASK_URL},
  {CONTENT_SCALE_FOR_MASKING_NAME, Ui::Integration::ImageVisual::Property::CONTENT_SCALE_FOR_MASKING},
  {CROP_TO_MASK_NAME, Ui::Integration::ImageVisual::Property::CROP_TO_MASK},
  {MASKING_POLICY_NAME, Ui::Integration::ImageVisual::Property::MASKING_POLICY},
  {ENABLE_BROKEN_IMAGE, Ui::Integration::ImageVisual::Property::ENABLE_BROKEN_IMAGE},
  {LOAD_POLICY_NAME, Ui::Integration::ImageVisual::Property::LOAD_POLICY},
  {RELEASE_POLICY_NAME, Ui::Integration::ImageVisual::Property::RELEASE_POLICY},
  {FITTING_MODE, Ui::Integration::ImageVisual::Property::FITTING_MODE},
  {ORIENTATION_CORRECTION_NAME, Ui::Integration::ImageVisual::Property::ORIENTATION_CORRECTION},
  {FAST_TRACK_UPLOADING_NAME, Ui::Integration::ImageVisual::Property::FAST_TRACK_UPLOADING},
  {IMAGE_LOAD_WITH_VIEW_SIZE, Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE},
};
const int NAME_INDEX_MATCH_TABLE_SIZE = sizeof(NAME_INDEX_MATCH_TABLE) / sizeof(NAME_INDEX_MATCH_TABLE[0]);

Geometry CreateGeometry(VisualFactoryCache& factoryCache, ImageDimensions gridSize)
{
  Geometry geometry;

  if(gridSize == ImageDimensions(1, 1))
  {
    geometry = factoryCache.GetGeometry(VisualFactoryCache::QUAD_GEOMETRY);
  }
  else
  {
    geometry = VisualFactoryCache::CreateGridGeometry(gridSize, true);
  }

  return geometry;
}

} // unnamed namespace

ImageVisualPtr ImageVisual::New(VisualFactoryCache& factoryCache, ImageVisualShaderFactory& shaderFactory, Ui::Integration::VisualFactory::CreationOptions creationOptions,
                                const VisualUrl& imageUrl, const Property::Map& properties, ImageDimensions size)
{
  return New(factoryCache, shaderFactory, creationOptions, imageUrl, properties, size, Vector2::ZERO, 1.0f);
}

ImageVisualPtr ImageVisual::New(VisualFactoryCache& factoryCache, ImageVisualShaderFactory& shaderFactory, Ui::Integration::VisualFactory::CreationOptions creationOptions,
                                const VisualUrl& imageUrl, const Property::Map& properties, ImageDimensions desiredSize, const Vector2& arrangedViewSize, float arrangedViewScale)
{
  ImageVisualPtr imageVisualPtr(
    new ImageVisual(factoryCache, shaderFactory, creationOptions, imageUrl, desiredSize));
  imageVisualPtr->mImpl->mControlSize = arrangedViewSize;
  if(std::round(arrangedViewSize.width) > 0.0f && std::round(arrangedViewSize.height) > 0.0f)
  {
    // The arranged size is in pixels at this scale. Keep the two together, as SetTransformAndSize()
    // does, so the natural size of a view-size load is reported in natural units.
    imageVisualPtr->mImpl->mViewEffectiveScale = arrangedViewScale;
  }
  imageVisualPtr->SetProperties(properties);
  imageVisualPtr->Initialize();
  return imageVisualPtr;
}

ImageVisualPtr ImageVisual::New(VisualFactoryCache& factoryCache, ImageVisualShaderFactory& shaderFactory, Ui::Integration::VisualFactory::CreationOptions creationOptions,
                                const VisualUrl& imageUrl, ImageDimensions size)
{
  ImageVisualPtr imageVisualPtr(
    new ImageVisual(factoryCache, shaderFactory, creationOptions, imageUrl, size));
  imageVisualPtr->Initialize();
  return imageVisualPtr;
}

ImageVisual::ImageVisual(VisualFactoryCache& factoryCache, ImageVisualShaderFactory& shaderFactory, Ui::Integration::VisualFactory::CreationOptions creationOptions,
                         const VisualUrl& imageUrl, ImageDimensions size)
: Visual::Base(factoryCache, Ui::Integration::InternalVisualType::IMAGE, Visual::DecorationCapability::CORNER_RADIUS | Visual::DecorationCapability::BORDERLINE),
  mPixelArea(FULL_TEXTURE_RECT),
  mPixelAreaIndex(Property::INVALID_INDEX),
  mPreMultipliedAlphaIndex(Property::INVALID_INDEX),
  mPlacementActor(),
  mImageUrl(imageUrl),
  mMaskingData(),
  mInitialLoadingSizeProvider(nullptr),
  mDesiredSize(size),
  mLastRequiredSize(size),
  mTextureId(TextureManager::INVALID_TEXTURE_ID),
  mTextures(),
  mNativeTexture(),
  mImageVisualShaderFactory(shaderFactory),
  mSamplingMode(Ui::Image::SamplingMode::BOX_THEN_LINEAR),
  mWrapModeU(WrapMode::DEFAULT),
  mWrapModeV(WrapMode::DEFAULT),
  mLoadPolicy(Ui::Image::LoadPolicy::ATTACHED),
  mReleasePolicy(Ui::Image::ReleasePolicy::DETACHED),
  mFittingMode(Ui::Image::FittingMode::FILL),
  mLoadState(TextureManager::LoadState::NOT_STARTED),
  mPreMultiplyAlphaOnLoad(mFactoryCache.GetPreMultiplyOnLoad()),
  mOrientationCorrection(true),
  mNeedYuvToRgb(false),
  mNeedYuva(false),
  mNeedUnifiedYuvAndRgb(false),
  mBrokenImageEnabled(true),
  mUseFastTrackUploading(false),
  mRendererAdded(false),
  mUseBrokenImageRenderer(false),
  mImageLoadWithViewSize(false),
  mReloadOnSizeChange(false)
{
  mImpl->mFittingModeRequired = true;

  if(creationOptions & Ui::Integration::VisualFactory::CreationOptions::IMAGE_VISUAL_IGNORE_VIEW_PADDING)
  {
    mImpl->mFlags |= Visual::Base::Impl::IS_FITTING_MODE_IGNORE_VIEW_PADDING;
  }
}

ImageVisual::~ImageVisual()
{
  if(DALI_LIKELY(Dali::Adaptor::IsAvailable()))
  {
    {
      TextureManager& textureManager = mFactoryCache.GetTextureManager();

      mImageUrl.DecreaseExternalResourceReference(textureManager);
      if(mMaskingData)
      {
        mMaskingData->mAlphaMaskUrl.DecreaseExternalResourceReference(textureManager);
      }
    }

    if(mTextureId != TextureManager::INVALID_TEXTURE_ID)
    {
      RemoveTexture(mReleasePolicy == Ui::Image::ReleasePolicy::NEVER);
    }

    ResetFastTrackLoadingTask();
  }
}

void ImageVisual::DoSetProperties(const Property::Map& propertyMap)
{
  // Url is already received in constructor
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
  // Read the arranged view size after all properties, before either load policy
  // can start loading. Later property updates must not reset the current load size.
  Dali::ImageDimensions loadSize = mDesiredSize;
  if(!mImpl->mRenderer && mImageLoadWithViewSize)
  {
    const float width  = std::round(mImpl->mControlSize.width);
    const float height = std::round(mImpl->mControlSize.height);
    if(std::isfinite(width) && std::isfinite(height) && width > 0.0f && height > 0.0f)
    {
      const float maximumSize = std::numeric_limits<uint16_t>::max();
      loadSize                = Dali::ImageDimensions(static_cast<uint16_t>(std::min(width, maximumSize)),
                                                      static_cast<uint16_t>(std::min(height, maximumSize)));
    }
    if(loadSize.GetWidth() > 0 && loadSize.GetHeight() > 0)
    {
      mLastRequiredSize = loadSize;
    }
  }

  // Load image immediately if LOAD_POLICY requires it.
  // DoAction(UPDATE_PROPERTY) re-enters here; requesting again would register this
  // observer twice for a loading texture while its destruction signal connects once.
  if(mLoadPolicy == Ui::Image::LoadPolicy::IMMEDIATE && mTextureId == TextureManager::INVALID_TEXTURE_ID)
  {
    LoadTexture(mTextures, loadSize, TextureManager::ReloadPolicy::CACHED);
  }
}

void ImageVisual::DoSetProperty(Property::Index index, const Property::Value& value)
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
          mImpl->mFlags |= Visual::Base::Impl::IS_SYNCHRONOUS_RESOURCE_LOADING;
        }
        else
        {
          mImpl->mFlags &= ~Visual::Base::Impl::IS_SYNCHRONOUS_RESOURCE_LOADING;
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
      else
      {
        DALI_LOG_ERROR("ImageVisual: desiredWidth property has incorrect type\n");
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
      else
      {
        DALI_LOG_ERROR("ImageVisual: desiredHeight property has incorrect type\n");
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::SAMPLING_MODE:
    {
      int samplingMode = 0;
      Scripting::GetEnumerationProperty(value, SAMPLING_MODE_TABLE, SAMPLING_MODE_TABLE_COUNT, samplingMode);
      mSamplingMode = Dali::Ui::Image::SamplingMode(samplingMode);
      break;
    }

    case Ui::Integration::ImageVisual::Property::PIXEL_AREA:
    {
      value.Get(mPixelArea);

      if(DALI_UNLIKELY(mImpl->mRenderer))
      {
        // Unusual case. SetProperty called after OnInitialize().
        // Assume that DoAction call UPDATE_PROPERTY.
        if(mPixelAreaIndex != Property::INVALID_INDEX)
        {
          mImpl->mRenderer.SetProperty(mPixelAreaIndex, mPixelArea);
        }
        else if(mPixelArea != FULL_TEXTURE_RECT)
        {
          mPixelAreaIndex = mImpl->mRenderer.RegisterProperty(Ui::Integration::ImageVisual::Property::PIXEL_AREA,
                                                              PIXEL_AREA_UNIFORM_NAME, mPixelArea);
        }
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::WRAP_MODE_U:
    {
      int wrapMode = 0;
      Scripting::GetEnumerationProperty(value, WRAP_MODE_TABLE, WRAP_MODE_TABLE_COUNT, wrapMode);
      mWrapModeU = Dali::WrapMode::Type(wrapMode);
      break;
    }

    case Ui::Integration::ImageVisual::Property::WRAP_MODE_V:
    {
      int wrapMode = 0;
      Scripting::GetEnumerationProperty(value, WRAP_MODE_TABLE, WRAP_MODE_TABLE_COUNT, wrapMode);
      mWrapModeV = Dali::WrapMode::Type(wrapMode);
      break;
    }

    case Ui::Integration::ImageVisual::Property::PRE_MULTIPLIED_ALPHA:
    {
      bool premultipliedAlpha = false;
      if(value.Get(premultipliedAlpha))
      {
        mPreMultiplyAlphaOnLoad = premultipliedAlpha;
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::ALPHA_MASK_URL:
    {
      std::string alphaUrl = "";
      if(GetStdString(value, alphaUrl))
      {
        AllocateMaskData();
        mMaskingData->mAlphaMaskUrl = alphaUrl;
        if(mMaskingData->mAlphaMaskUrl.IsValid())
        {
          if(DALI_LIKELY(Dali::Adaptor::IsAvailable()))
          {
            // Increase reference count of External Resources :
            // EncodedImageBuffer or ExternalTextures.
            // Reference count will be decreased at destructor of the visual.
            mMaskingData->mAlphaMaskUrl.IncreaseExternalResourceReference(mFactoryCache.GetTextureManager());
          }
          if(mMaskingData->mAlphaMaskUrl.GetProtocolType() == VisualUrl::TEXTURE)
          {
            mMaskingData->mPreappliedMasking = false;
          }
        }
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::CONTENT_SCALE_FOR_MASKING:
    {
      float scale = 1.0f;
      if(value.Get(scale))
      {
        AllocateMaskData();
        mMaskingData->mContentScaleFactor = scale;
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::CROP_TO_MASK:
    {
      bool crop = false;
      if(value.Get(crop))
      {
        AllocateMaskData();
        mMaskingData->mCropToMask = crop;
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::MASKING_POLICY:
    {
      int maskingPolicy = 0;
      if(value.Get(maskingPolicy))
      {
        AllocateMaskData();

        bool externalTextureUsed = false;
        if(mImageUrl.IsValid() && mImageUrl.GetProtocolType() == VisualUrl::TEXTURE)
        {
          externalTextureUsed = true;
        }
        else if(mMaskingData->mAlphaMaskUrl.IsValid() &&
                mMaskingData->mAlphaMaskUrl.GetProtocolType() == VisualUrl::TEXTURE)
        {
          externalTextureUsed = true;
        }

        if(externalTextureUsed)
        {
          // For external textures, only gpu masking is available.
          // Therefore, MASKING_POLICY is set to ON_RENDERING forcelly.
          mMaskingData->mPreappliedMasking = false;
        }
        else
        {
          mMaskingData->mPreappliedMasking = (Ui::Image::MaskingPolicy(maskingPolicy) ==
                                              Ui::Image::MaskingPolicy::ON_LOADING);
        }
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::ENABLE_BROKEN_IMAGE:
    {
      bool brokenImageEnabled = true;
      if(value.Get(brokenImageEnabled))
      {
        mBrokenImageEnabled = brokenImageEnabled;
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::RELEASE_POLICY:
    {
      int releasePolicy = 0;
      Scripting::GetEnumerationProperty(value, RELEASE_POLICY_TABLE, RELEASE_POLICY_TABLE_COUNT, releasePolicy);
      mReleasePolicy = Ui::Image::ReleasePolicy(releasePolicy);
      break;
    }

    case Ui::Integration::ImageVisual::Property::LOAD_POLICY:
    {
      int loadPolicy = 0;
      Scripting::GetEnumerationProperty(value, LOAD_POLICY_TABLE, LOAD_POLICY_TABLE_COUNT, loadPolicy);
      mLoadPolicy = Ui::Image::LoadPolicy(loadPolicy);
      break;
    }

    case Ui::Integration::ImageVisual::Property::FITTING_MODE:
    {
      int fittingMode = 0;
      Scripting::GetEnumerationProperty(value, FITTING_MODE_TABLE, FITTING_MODE_TABLE_COUNT, fittingMode);
      mFittingMode = Ui::Image::FittingMode(fittingMode);
      break;
    }

    case Ui::Integration::ImageVisual::Property::ORIENTATION_CORRECTION:
    {
      bool orientationCorrection = true;
      if(value.Get(orientationCorrection))
      {
        mOrientationCorrection = orientationCorrection;
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::FAST_TRACK_UPLOADING:
    {
      bool useFastTrackUploading = false;
      if(value.Get(useFastTrackUploading))
      {
        mUseFastTrackUploading = useFastTrackUploading;
      }
      break;
    }

    case Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE:
    {
      bool imageLoadWithViewSize = false;
      if(value.Get(imageLoadWithViewSize))
      {
        mImageLoadWithViewSize = imageLoadWithViewSize;
      }
      break;
    }
  }
}

void ImageVisual::AllocateMaskData()
{
  if(!mMaskingData)
  {
    mMaskingData.reset(new TextureManager::MaskingData());
    if(mImageUrl.IsValid() && mImageUrl.GetProtocolType() == VisualUrl::TEXTURE)
    {
      mMaskingData->mPreappliedMasking = false;
    }
  }
}

void ImageVisual::GetNaturalSize(Vector2& naturalSize)
{
  if(mImageLoadWithViewSize && (mLastRequiredSize.GetWidth() > 0 && mLastRequiredSize.GetHeight() > 0))
  {
    // The required size is the view size in pixels at the scale of the last transform. Report natural
    // units: the owner multiplies the natural size by its effective scale.
    const float   scale = mImpl->mViewEffectiveScale > 0.0f ? mImpl->mViewEffectiveScale : 1.0f;
    const Vector2 requiredSize(static_cast<float>(mLastRequiredSize.GetWidth()), static_cast<float>(mLastRequiredSize.GetHeight()));
    if(mImpl->mRenderer)
    {
      auto textureSet = mImpl->mRenderer.GetTextures();
      if(textureSet && textureSet.GetTextureCount())
      {
        auto texture = textureSet.GetTexture(0);
        if(texture)
        {
          if(mTextureSize != Vector2::ZERO)
          {
            // A texture that covers the required size was decoded at it, in pixels. One that does not is
            // the source image, which loading never enlarges, so it is in natural units already.
            const bool decodedAtRequiredSize = mTextureSize.width >= requiredSize.width && mTextureSize.height >= requiredSize.height;
            naturalSize                      = decodedAtRequiredSize ? mTextureSize / scale : mTextureSize;
            return;
          }
        }
      }
    }

    naturalSize = requiredSize / scale;
    return;
  }
  else if(mDesiredSize.GetWidth() > 0 && mDesiredSize.GetHeight() > 0)
  {
    if(mImpl->mRenderer)
    {
      auto textureSet = mImpl->mRenderer.GetTextures();
      if(textureSet && textureSet.GetTextureCount())
      {
        auto texture = textureSet.GetTexture(0);
        if(texture)
        {
          if(mTextureSize != Vector2::ZERO)
          {
            naturalSize = mTextureSize;
            return;
          }
        }
      }
    }

    naturalSize.x = mDesiredSize.GetWidth();
    naturalSize.y = mDesiredSize.GetHeight();
    return;
  }
  else if(mImpl->mRenderer) // Check if we have a loaded image
  {
    auto textureSet = mImpl->mRenderer.GetTextures();
    if(textureSet && textureSet.GetTextureCount())
    {
      if(mTextureSize != Vector2::ZERO)
      {
        naturalSize = mTextureSize;
        return;
      }
    }
  }

  if(mMaskingData != NULL && mMaskingData->mAlphaMaskUrl.IsValid() && mMaskingData->mCropToMask)
  {
    ImageDimensions dimensions = Dali::GetClosestImageSize(mMaskingData->mAlphaMaskUrl.GetUrl());
    if(dimensions != ImageDimensions(0, 0))
    {
      naturalSize.x = dimensions.GetWidth();
      naturalSize.y = dimensions.GetHeight();
    }
    return;
  }
  else if(mImageUrl.IsValid())
  {
    if(mImageUrl.GetProtocolType() == VisualUrl::LOCAL)
    {
      // Note that We don't consider desired image size for this case.
      // Just use (0, 0) value for desired size of image.
      ImageDimensions dimensions = Dali::GetClosestImageSize(mImageUrl.GetUrl(), ImageDimensions(0, 0),
                                                             static_cast<Dali::SamplingMode::Type>(mSamplingMode), mOrientationCorrection);

      if(dimensions != ImageDimensions(0, 0))
      {
        naturalSize.x = dimensions.GetWidth();
        naturalSize.y = dimensions.GetHeight();
      }
      else
      {
        Actor   actor     = mPlacementActor.GetHandle();
        Vector2 imageSize = Vector2::ZERO;
        if(actor)
        {
          imageSize = actor.GetProperty(Actor::Property::SIZE).Get<Vector2>();
        }
        else
        {
          imageSize = mPlacementActorSize;
        }

        mUseBrokenImageRenderer = true;
        mFactoryCache.UpdateBrokenImageRenderer(mImpl->mRenderer, imageSize);
        auto textureSet  = mImpl->mRenderer.GetTextures();
        auto brokenImage = textureSet ? textureSet.GetTexture(0u) : Texture();
        naturalSize      = Vector2::ZERO;

        // Blend the way the broken image holds its pixels.
        SetTexturePreMultiplied(TextureManager::IsAlphaPreMultiplied(textureSet));
        if(brokenImage)
        {
          naturalSize.x = static_cast<float>(brokenImage.GetWidth());
          naturalSize.y = static_cast<float>(brokenImage.GetHeight());
        }
      }
      return;
    }
  }
  naturalSize = Vector2::ZERO;
}

void ImageVisual::OnInitialize()
{
  if(DALI_LIKELY(Dali::Adaptor::IsAvailable()))
  {
    // Increase reference count of External Resources :
    // EncodedImageBuffer or ExternalTextures.
    // Reference count will be decreased at destructor of the visual.
    mImageUrl.IncreaseExternalResourceReference(mFactoryCache.GetTextureManager());
  }

  // Generate geometry and shader. Note that we should check AddOn when generate geometry, due to LoadPolicy::IMMEDIATE
  // case
  Geometry geometry = GenerateGeometry(mTextureId, true);
  Shader   shader   = GenerateShader();

  // Create the renderer
  mImpl->mRenderer = DecoratedVisualRenderer::New(geometry, shader);

  if(mPixelArea != FULL_TEXTURE_RECT)
  {
    mPixelAreaIndex = mImpl->mRenderer.RegisterUniqueProperty(Ui::Integration::ImageVisual::Property::PIXEL_AREA,
                                                              PIXEL_AREA_UNIFORM_NAME, mPixelArea);
  }

  // Register transform properties
  mImpl->SetTransformUniforms(mImpl->mRenderer);

  ApplyPreMultipliedAlphaToRenderer();

  if(mMaskingData)
  {
    mImpl->mRenderer.RegisterUniqueProperty(Ui::Integration::ImageVisual::Property::CROP_TO_MASK, CROP_TO_MASK_NAME,
                                            static_cast<float>(mMaskingData->mCropToMask));
  }
}

void ImageVisual::LoadTexture(TextureSet& textures, const Dali::ImageDimensions& size,
                              TextureManager::ReloadPolicy forceReload)
{
  TextureManager& textureManager = mFactoryCache.GetTextureManager();

  mLastRequiredSize = size;

  auto textureObserver   = this;
  auto preMultiplyOnLoad = mPreMultiplyAlphaOnLoad && !IsUsingCustomShader()
                             ? TextureManager::MultiplyOnLoad::MULTIPLY_ON_LOAD
                             : TextureManager::MultiplyOnLoad::LOAD_WITHOUT_MULTIPLY;

  bool synchronousLoading = IsSynchronousLoadingRequired();
  if(synchronousLoading && mImageUrl.IsValid() && mImageUrl.GetProtocolType() == VisualUrl::REMOTE)
  {
    DALI_LOG_DEBUG_INFO(
      "Download image(%s) can’t use synchronous loading. it is forced to load asynchronously instead.",
      mImageUrl.GetEllipsedUrl().c_str());
    synchronousLoading = false;
  }

  bool loadingStatus = false;

  // Remove previous loading task.
  ResetFastTrackLoadingTask();

  // Rare case. If someone call LoadTexture during fast track loading task running, (Ex : Action::RELOAD)
  // we should remove previously added renderer now.
  if(mRendererAdded)
  {
    Actor actor = mPlacementActor.GetHandle();
    if(actor)
    {
      actor.RemoveRenderer(mImpl->mRenderer);
      mRendererAdded = false;
    }
  }

  /**
   * @brief Check whether FastTrackUploading is avaliable or not.
   * @return True if we can use fast track uploading feature. False otherwise.
   */
  auto IsFastTrackUploadingAvailable = [&]()
  {
    if(mUseFastTrackUploading && mLoadPolicy == Ui::Image::LoadPolicy::ATTACHED &&
       mReleasePolicy == Ui::Image::ReleasePolicy::DETACHED &&
       forceReload == TextureManager::ReloadPolicy::CACHED &&
       (mImageUrl.GetProtocolType() == VisualUrl::LOCAL || mImageUrl.GetProtocolType() == VisualUrl::REMOTE) &&
       !synchronousLoading && !mImageLoadWithViewSize && !IsUsingCustomShader() &&
       !(mMaskingData && mMaskingData->mAlphaMaskUrl.IsValid()))
    {
      return true;
    }
    else if(mUseFastTrackUploading)
    {
      DALI_LOG_DEBUG_INFO(
        "FastTrack : Fail to load fast track. mUrl : [%s]%s%s%s%s%s%s%s%s\n", mImageUrl.GetEllipsedUrl().c_str(),
        (mLoadPolicy != Ui::Image::LoadPolicy::ATTACHED) ? "/ mLoadPolicy != ATTACHED" : "",
        (mReleasePolicy != Ui::Image::ReleasePolicy::DETACHED) ? "/ mReleasePolicy != DETACHED" : "",
        (forceReload != TextureManager::ReloadPolicy::CACHED) ? "/ forceReload != CACHED" : "",
        (!(mImageUrl.GetProtocolType() == VisualUrl::LOCAL || mImageUrl.GetProtocolType() == VisualUrl::REMOTE))
          ? "/ url is not image"
          : "",
        (synchronousLoading) ? "/ synchronousLoading" : "", (mImageLoadWithViewSize) ? "/ imageLoadWithViewSize " : "",
        (IsUsingCustomShader()) ? "/ use customs shader" : "",
        (mMaskingData && mMaskingData->mAlphaMaskUrl.IsValid()) ? "/ use masking url" : "");
    }
    return false;
  };

  if(IsFastTrackUploadingAvailable())
  {
    // The render thread can draw the uploaded texture before FastLoadComplete() runs here, so set
    // the expected state up front to get the first frame right.
    SetTexturePreMultiplied(preMultiplyOnLoad == TextureManager::MultiplyOnLoad::MULTIPLY_ON_LOAD);

    // Set new TextureSet with fast track loading task
    mFastTrackLoadingTask =
      FastTrackLoadingTask::New(mImageUrl, size, static_cast<Dali::SamplingMode::Type>(mSamplingMode), mOrientationCorrection,
                                preMultiplyOnLoad == TextureManager::MultiplyOnLoad::MULTIPLY_ON_LOAD
                                  ? Dali::Ui::Integration::PreMultiplyOnLoad::ON
                                  : Dali::Ui::Integration::PreMultiplyOnLoad::OFF,
                                mFactoryCache.GetLoadYuvPlanes(), MakeCallback(this, &ImageVisual::FastLoadComplete));

    TextureSet textureSet = TextureSet::New();
    if(!mFastTrackLoadingTask->mLoadPlanesAvailable)
    {
      DALI_ASSERT_ALWAYS(mFastTrackLoadingTask->mTextures.size() >= 1u);
      textureSet.SetTexture(0u, mFastTrackLoadingTask->mTextures[0]);
    }
    else
    {
      DALI_ASSERT_ALWAYS(mFastTrackLoadingTask->mTextures.size() >= 4u);
      textureSet.SetTexture(3u, mFastTrackLoadingTask->mTextures[3]);
      textureSet.SetTexture(2u, mFastTrackLoadingTask->mTextures[2]);
      textureSet.SetTexture(1u, mFastTrackLoadingTask->mTextures[1]);
      textureSet.SetTexture(0u, mFastTrackLoadingTask->mTextures[0]);

      // We cannot determine what kind of shader will be used.
      // Just use unified shader, and then change shader after load completed.
      mNeedUnifiedYuvAndRgb = true;
      UpdateShader();
    }
    mImpl->mRenderer.SetTextures(textureSet);

    Dali::AsyncTaskManager::Get().AddTask(mFastTrackLoadingTask);

    mLoadState = TextureManager::LoadState::LOADING;
  }
  else
  {
    textures = textureManager.LoadTexture(mImageUrl, size, static_cast<Dali::SamplingMode::Type>(mSamplingMode), mMaskingData,
                                          synchronousLoading, mTextureId, loadingStatus, textureObserver,
                                          mOrientationCorrection, forceReload, preMultiplyOnLoad);
  }

  if(textures)
  {
    if(loadingStatus)
    {
      mLoadState = TextureManager::LoadState::LOADING;
    }
    else
    {
      mLoadState = TextureManager::LoadState::LOAD_FINISHED;
    }

    // Synchronous loading gets no LoadComplete(), so this is its only completion point.
    // Blend the way the textures hold their pixels, which can differ from what was requested.
    SetTexturePreMultiplied(TextureManager::IsAlphaPreMultiplied(textures));

    if(mWrapModeU != Dali::WrapMode::DEFAULT || mWrapModeV != Dali::WrapMode::DEFAULT)
    {
      Sampler sampler = Sampler::New();
      sampler.SetWrapMode(mWrapModeU, mWrapModeV);
      textures.SetSampler(0u, sampler);
    }
  }
  else if(synchronousLoading)
  {
    // Synchronous loading is failed
    mLoadState = TextureManager::LoadState::LOAD_FAILED;
  }
}

void ImageVisual::InitializeRenderer()
{
  // Load Texture if mTextures is empty.
  // mTextures is already set, the mTexture can be used to create Renderer.
  // There are two cases mTextures is empty.
  // 1. mTextureId == TextureManager::INVALID_TEXTURE_ID
  //  - Visual is on stage with LoadPolicy::ATTACHED
  // 2. mTextureId != TextureManager::INVALID_TEXTURE_ID
  //  - If ReleasePolicy is DESTROYED, InitializeRenderer called every on stage called.
  //  - Then every resources those contained in Visual are Reset but mTextureId is remained when the Off stage time,
  //  - So, mTextures needed to be get from texture manager to created resources like mImpl->mRenderer.
  if(!mTextures)
  {
    if(mTextureId == TextureManager::INVALID_TEXTURE_ID)
    {
      LoadTexture(mTextures, mImageLoadWithViewSize ? mLastRequiredSize : mDesiredSize,
                  TextureManager::ReloadPolicy::CACHED);
    }
    else
    {
      mTextures = mFactoryCache.GetTextureManager().GetTextureSet(mTextureId);
      if(mTextures && (mWrapModeU != Dali::WrapMode::DEFAULT || mWrapModeV != Dali::WrapMode::DEFAULT))
      {
        Sampler sampler = Sampler::New();
        sampler.SetWrapMode(mWrapModeU, mWrapModeV);
        mTextures.SetSampler(0u, sampler);
      }
    }
  }

  if(mTextures)
  {
    mImpl->mRenderer.SetTextures(mTextures);
    ComputeTextureSize();
    CheckMaskTexture();
    UpdateNativeTextureInfomation(mTextures);

    bool needToUpdateShader = (!!mNativeTexture) || mUseBrokenImageRenderer;

    if(mTextures.GetTextureCount() >= TEXTURE_COUNT_FOR_GPU_YUV_TO_RGB)
    {
      if(mTextures.GetTexture(0).GetPixelFormat() == Pixel::L8 &&
         mTextures.GetTexture(1).GetPixelFormat() == Pixel::CHROMINANCE_U &&
         mTextures.GetTexture(2).GetPixelFormat() == Pixel::CHROMINANCE_V)
      {
        mNeedYuvToRgb      = true;
        needToUpdateShader = true;
      }
      mNeedYuva = (mTextures.GetTextureCount() > TEXTURE_COUNT_FOR_GPU_YUV_TO_RGB) ? true : false;
    }

    if(needToUpdateShader)
    {
      UpdateShader();
    }
    mTextures.Reset(); // Visual should not keep a handle to the texture after this point.

    if(DALI_UNLIKELY(mUseBrokenImageRenderer))
    {
      // We need to re-generate geometry only if it was broken image before, and result changed after Reload.
      auto geometry = GenerateGeometry(mTextureId, true);

      // Update geometry only if we need.
      if(geometry)
      {
        mImpl->mRenderer.SetGeometry(geometry);
      }
    }

    // We don't use broken image anymore.
    mUseBrokenImageRenderer = false;
  }
}

void ImageVisual::CompleteSynchronousLoad()
{
  if(mTextures && mImpl->mRenderer)
  {
    InitializeRenderer();
  }

  // A synchronous load has no LoadComplete callback. Do not report completion
  // while an asynchronous image or mask load is still pending.
  if(mLoadState == TextureManager::LoadState::LOAD_FINISHED)
  {
    Actor actor = mPlacementActor.GetHandle();
    if(actor && mImpl->mRenderer)
    {
      actor.AddRenderer(mImpl->mRenderer);
      mRendererAdded = true;
      mPlacementActor.Reset();
    }
    ResourceReady(Ui::Visual::ResourceStatus::READY);
  }
  else if(mLoadState == TextureManager::LoadState::LOAD_FAILED)
  {
    if(mImpl->mRenderer && !mUseBrokenImageRenderer)
    {
      ShowBrokenImage();
    }
    ResourceReady(Ui::Visual::ResourceStatus::FAILED);
  }
}

void ImageVisual::SetInitialLoadingSizeProvider(InitialLoadingSizeProvider provider)
{
  mInitialLoadingSizeProvider = provider;
}

void ImageVisual::SetInitialLoadingSize(Actor& actor)
{
  // Preserve an arranged size supplied at visual creation.
  // An asynchronous request can still be NOT_STARTED here; do not overwrite its size.
  if(!mInitialLoadingSizeProvider || !mImageLoadWithViewSize ||
     mLoadState != TextureManager::LoadState::NOT_STARTED ||
     mTextureId != TextureManager::INVALID_TEXTURE_ID ||
     (mImpl->mControlSize.width > 0.0f && mImpl->mControlSize.height > 0.0f))
  {
    return;
  }

  // CENTER needs the image's natural dimensions; custom transforms own their size.
  if(mFittingMode == Ui::Image::FittingMode::CENTER || !mImpl->mTransformMapUsingDefault ||
     (mImpl->mFlags & Visual::Base::Impl::IS_FITTING_MODE_IGNORE_VIEW_PADDING) ||
     mImageUrl.GetProtocolType() == VisualUrl::TEXTURE)
  {
    return;
  }

  const Vector2 size   = mInitialLoadingSizeProvider(actor);
  const float   width  = std::round(size.width);
  const float   height = std::round(size.height);
  if(std::isfinite(width) && std::isfinite(height) && width > 0.0f && height > 0.0f)
  {
    const float maximum = std::numeric_limits<uint16_t>::max();
    mLastRequiredSize   = ImageDimensions(static_cast<uint16_t>(std::min(width, maximum)),
                                          static_cast<uint16_t>(std::min(height, maximum)));
  }
}

void ImageVisual::DoSetOnScene(Actor& actor)
{
  if(mImageUrl.IsValid())
  {
    SetInitialLoadingSize(actor);
    InitializeRenderer();
  }

  if(!mImpl->mRenderer)
  {
    return;
  }

  mPlacementActor = actor;

  if(mLoadState == TextureManager::LoadState::LOAD_FINISHED)
  {
    actor.AddRenderer(mImpl->mRenderer);
    mRendererAdded = true;
    mPlacementActor.Reset();

    // Image loaded and ready to display
    ResourceReady(Ui::Visual::ResourceStatus::READY);
  }
  else if(mLoadState == TextureManager::LoadState::LOAD_FAILED)
  {
    ShowBrokenImage();
    ResourceReady(Ui::Visual::ResourceStatus::FAILED);
  }
  else
  {
    if(mFastTrackLoadingTask)
    {
      actor.AddRenderer(mImpl->mRenderer);
      mRendererAdded = true;
    }
  }
}

void ImageVisual::DoSetOffScene(Actor& actor)
{
  // Visual::Base::SetOffScene only calls DoSetOffScene if mRenderer exists (is on onstage)

  // Image release is dependent on the ReleasePolicy, renderer is removed.
  actor.RemoveRenderer(mImpl->mRenderer);
  mRendererAdded = false;

  if(mReleasePolicy == Ui::Image::ReleasePolicy::DETACHED)
  {
    ResetRenderer();
  }

  mPlacementActor.Reset();
}

void ImageVisual::DoCreatePropertyMap(Property::Map& map) const
{
  map.Clear();
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::IMAGE);

  bool sync = IsSynchronousLoadingRequired();
  map.Insert(Ui::Integration::ImageVisual::Property::SYNCHRONOUS_LOADING, sync);
  if(mImageUrl.IsValid())
  {
    Dali::ImageDimensions size = mImageLoadWithViewSize ? mLastRequiredSize : mDesiredSize;

    map.Insert(Ui::Integration::ImageVisual::Property::URL, ToPropertyValue(mImageUrl.GetUrl()));
    map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_WIDTH, size.GetWidth());
    map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT, size.GetHeight());
  }

  map.Insert(Ui::Integration::ImageVisual::Property::PRE_MULTIPLIED_ALPHA, mPreMultiplyAlphaOnLoad);

  map.Insert(Ui::Integration::ImageVisual::Property::SAMPLING_MODE, mSamplingMode);

  if(mImpl->mRenderer && mPixelAreaIndex != Property::INVALID_INDEX)
  {
    // Update values from Renderer
    Vector4 pixelArea = mImpl->mRenderer.GetProperty<Vector4>(mPixelAreaIndex);
    map.Insert(Ui::Integration::ImageVisual::Property::PIXEL_AREA, pixelArea);
  }
  else
  {
    map.Insert(Ui::Integration::ImageVisual::Property::PIXEL_AREA, mPixelArea);
  }

  map.Insert(Ui::Integration::ImageVisual::Property::WRAP_MODE_U, mWrapModeU);
  map.Insert(Ui::Integration::ImageVisual::Property::WRAP_MODE_V, mWrapModeV);

  if(mMaskingData != NULL)
  {
    map.Insert(Ui::Integration::ImageVisual::Property::ALPHA_MASK_URL, ToPropertyValue(mMaskingData->mAlphaMaskUrl.GetUrl()));
    map.Insert(Ui::Integration::ImageVisual::Property::CONTENT_SCALE_FOR_MASKING, mMaskingData->mContentScaleFactor);
    map.Insert(Ui::Integration::ImageVisual::Property::CROP_TO_MASK, mMaskingData->mCropToMask);
    map.Insert(Ui::Integration::ImageVisual::Property::MASKING_POLICY, mMaskingData->mPreappliedMasking
                                                                         ? Ui::Image::MaskingPolicy::ON_LOADING
                                                                         : Ui::Image::MaskingPolicy::ON_RENDERING);
  }

  map.Insert(Ui::Integration::ImageVisual::Property::LOAD_POLICY, mLoadPolicy);
  map.Insert(Ui::Integration::ImageVisual::Property::RELEASE_POLICY, mReleasePolicy);
  map.Insert(Ui::Integration::ImageVisual::Property::FITTING_MODE, mFittingMode);
  map.Insert(Ui::Integration::ImageVisual::Property::ORIENTATION_CORRECTION, mOrientationCorrection);
  map.Insert(Ui::Integration::ImageVisual::Property::ENABLE_BROKEN_IMAGE, mBrokenImageEnabled);

  map.Insert(Ui::Integration::ImageVisual::Property::FAST_TRACK_UPLOADING, mUseFastTrackUploading);
  map.Insert(Ui::Integration::ImageVisual::Property::IMAGE_LOAD_WITH_VIEW_SIZE, mImageLoadWithViewSize);
}

void ImageVisual::DoCreateInstancePropertyMap(Property::Map& map) const
{
  map.Clear();
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::IMAGE);
  if(mImageUrl.IsValid())
  {
    Dali::ImageDimensions size = mImageLoadWithViewSize ? mLastRequiredSize : mDesiredSize;
    map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_WIDTH, size.GetWidth());
    map.Insert(Ui::Integration::ImageVisual::Property::DESIRED_HEIGHT, size.GetHeight());
  }
}

void ImageVisual::SetTexturePreMultiplied(bool preMultiplied)
{
  if(preMultiplied)
  {
    mImpl->mFlags |= Visual::Base::Impl::IS_PRE_MULTIPLIED_ALPHA;
  }
  else
  {
    mImpl->mFlags &= ~Visual::Base::Impl::IS_PRE_MULTIPLIED_ALPHA;
  }

  ApplyPreMultipliedAlphaToRenderer();
}

void ImageVisual::ApplyPreMultipliedAlphaToRenderer()
{
  if(!mImpl->mRenderer)
  {
    return;
  }

  const bool preMultiplied = IsPreMultipliedAlphaEnabled();

  if(mPreMultipliedAlphaIndex != Property::INVALID_INDEX)
  {
    mImpl->mRenderer.SetProperty(mPreMultipliedAlphaIndex, preMultiplied ? 1.0f : 0.0f);
  }
  else if(!preMultiplied)
  {
    // Register PRE_MULTIPLIED_ALPHA only if it become false.
    // Default PRE_MULTIPLIED_ALPHA value is 1.0f, at image-visual-shader-factory.cpp
    mPreMultipliedAlphaIndex =
      mImpl->mRenderer.RegisterProperty(Ui::Integration::ImageVisual::Property::PRE_MULTIPLIED_ALPHA, PRE_MULTIPLIED_ALPHA, 0.0f);
  }

  mImpl->mRenderer.SetProperty(Renderer::Property::BLEND_PRE_MULTIPLIED_ALPHA, preMultiplied);
}

void ImageVisual::OnDoAction(const Dali::Property::Index actionId, const Dali::Property::Value& attributes)
{
  // Check if action is valid for this visual type and perform action if possible

  switch(actionId)
  {
    case Dali::Ui::Integration::ImageVisual::Action::RELOAD:
    {
      // Reset resource ready status when we call reload.
      ResourceReady(Ui::Visual::ResourceStatus::PREPARING);
      mLoadState = TextureManager::LoadState::NOT_STARTED;

      // Need to reset textureset after change load state.
      mTextures.Reset();
      UpdateNativeTextureInfomation(Dali::TextureSet());

      Dali::ImageDimensions size = mImageLoadWithViewSize ? mLastRequiredSize : mDesiredSize;
      // Reload before layout must also refresh this visual's first valid size.
      mReloadOnSizeChange           = mImageLoadWithViewSize && (size.GetWidth() == 0u || size.GetHeight() == 0u);
      const bool synchronousLoading = IsSynchronousLoadingRequired() && mImageUrl.GetProtocolType() != VisualUrl::REMOTE;
      LoadTexture(mTextures, size, TextureManager::ReloadPolicy::FORCED);
      if(synchronousLoading)
      {
        CompleteSynchronousLoad();
      }
      else if(mLoadState == TextureManager::LoadState::LOAD_FINISHED)
      {
        // A cached asynchronous load has already applied its textures in LoadComplete.
        mTextures.Reset();
      }
      break;
    }
  }
}

void ImageVisual::SetFittingMode(Ui::Image::FittingMode fittingMode)
{
  mFittingMode = fittingMode;
}

void ImageVisual::OnApplyFittingMode(const Vector2& controlSize, const Insets& padding, float effectiveScale)
{
  const bool hasViewSize = mImageLoadWithViewSize &&
                           mLastRequiredSize.GetWidth() > 0 &&
                           mLastRequiredSize.GetHeight() > 0;
  const bool hasDesiredSize = mDesiredSize.GetWidth() > 0 &&
                              mDesiredSize.GetHeight() > 0;

  // Aspect-ratio fitting needs the image's natural size. Avoid synchronously
  // reading the image header while the resource is still loading and no usable
  // size is already known. Resource-ready invalidation will apply the fitting
  // mode again with the decoded texture size.
  if(mFittingMode != Ui::Image::FittingMode::FILL &&
     GetResourceStatus() == Ui::Visual::ResourceStatus::PREPARING &&
     !hasViewSize &&
     !hasDesiredSize)
  {
    Visual::Base::OnApplyFittingMode(controlSize, padding, effectiveScale);
    return;
  }

  DoApplyFittingMode(controlSize, padding, effectiveScale, mFittingMode);
}

void ImageVisual::OnSetTransform()
{
  if(mImpl->mRenderer && mImpl->mTransformMapChanged)
  {
    mImpl->SetTransformUniforms(mImpl->mRenderer);
  }

  if(mImageLoadWithViewSize)
  {
    const Vector2 size   = mImpl->GetTransformVisualSize(mImpl->mControlSize);
    const float   width  = std::round(size.width);
    const float   height = std::round(size.height);
    // Layout/scale updates can arrive before the view has a usable content size.
    // Keep the existing texture instead of requesting the original (or an overflowed size).
    if(!std::isfinite(width) || !std::isfinite(height) || width <= 0.0f || height <= 0.0f)
    {
      return;
    }
    const float                 maximum = std::numeric_limits<uint16_t>::max();
    const Dali::ImageDimensions visualSize(static_cast<uint16_t>(std::min(width, maximum)),
                                           static_cast<uint16_t>(std::min(height, maximum)));

    // Reload if visual size is updated
    if(mLastRequiredSize != visualSize)
    {
      RemoveTexture();
      mLoadState = TextureManager::LoadState::NOT_STARTED;

      // Need to reset textureset after change load state.
      mTextures.Reset();
      UpdateNativeTextureInfomation(Dali::TextureSet());

      const auto reloadPolicy       = mReloadOnSizeChange ? TextureManager::ReloadPolicy::FORCED : TextureManager::ReloadPolicy::CACHED;
      mReloadOnSizeChange           = false;
      const bool synchronousLoading = IsSynchronousLoadingRequired() && mImageUrl.GetProtocolType() != VisualUrl::REMOTE;
      LoadTexture(mTextures, visualSize, reloadPolicy);
      if(synchronousLoading)
      {
        CompleteSynchronousLoad();
      }
      else if(mLoadState == TextureManager::LoadState::LOAD_FINISHED)
      {
        // A cached asynchronous load has already applied its textures in LoadComplete.
        mTextures.Reset();
      }
    }
  }
}

void ImageVisual::UpdateShader()
{
  if(mImpl->mRenderer)
  {
    Shader shader = GenerateShader();
    mImpl->mRenderer.SetShader(shader);
  }
}

// From FastTrackLoadingTask
void ImageVisual::FastLoadComplete(FastTrackLoadingTaskPtr task)
{
  Ui::Visual::ResourceStatus resourceStatus;

  DALI_ASSERT_ALWAYS(mFastTrackLoadingTask == task && "Task was not canceled successfully!");
  DALI_ASSERT_ALWAYS(mRendererAdded && "Some FastTrack logic missed!");

  Actor actor = mPlacementActor.GetHandle();

  if(mFastTrackLoadingTask && mFastTrackLoadingTask->mLoadSuccess)
  {
    resourceStatus = Ui::Visual::ResourceStatus::READY;
    mLoadState     = TextureManager::LoadState::LOAD_FINISHED;

    // Change premultiplied alpha flag after change renderer.
    SetTexturePreMultiplied(mFastTrackLoadingTask->mTextures[0].IsAlphaPreMultiplied());

    if(mFastTrackLoadingTask->mLoadPlanesAvailable)
    {
      if(mFastTrackLoadingTask->mPlanesLoaded)
      {
        // Use regular yuv cases.
        mNeedYuvToRgb = true;
        if(!mFastTrackLoadingTask->mHasAlpha)
        {
          auto textureSet = mImpl->mRenderer.GetTextures();
          textureSet.SetTexture(3u, Texture());
          mNeedYuva = false;
        }
        else
        {
          mNeedYuva = true;
        }
      }
      else
      {
        // Use regular image cases.
        mNeedYuvToRgb = false;

        auto textureSet = mImpl->mRenderer.GetTextures();
        DALI_ASSERT_ALWAYS(textureSet && textureSet.GetTextureCount() > 0u && "Previous texture set must exist!");

        Dali::TextureSet newTextureSet = TextureSet::New();
        newTextureSet.SetTexture(0u, textureSet.GetTexture(0u));
        mImpl->mRenderer.SetTextures(newTextureSet);
      }

      // We can specify what kind of shader we need to use now. Update shader.
      mNeedUnifiedYuvAndRgb = false;
      UpdateShader();
    }
  }
  else
  {
    resourceStatus = Ui::Visual::ResourceStatus::FAILED;
    mLoadState     = TextureManager::LoadState::LOAD_FAILED;

    if(mNeedUnifiedYuvAndRgb || mNeedYuvToRgb || mNeedYuva)
    {
      // Update shader as regular image cases before show broken image.
      auto textureSet = mImpl->mRenderer.GetTextures();
      DALI_ASSERT_ALWAYS(textureSet && textureSet.GetTextureCount() > 0u && "Previous texture set must exist!");

      Dali::TextureSet newTextureSet = TextureSet::New();
      newTextureSet.SetTexture(0u, textureSet.GetTexture(0u));
      mImpl->mRenderer.SetTextures(newTextureSet);

      mNeedYuvToRgb         = false;
      mNeedYuva             = false;
      mNeedUnifiedYuvAndRgb = false;

      UpdateShader();
    }

    // Change renderer as broken.
    ShowBrokenImage();
  }

  mFastTrackLoadingTask.Reset();

  // Signal to observers ( control ) that resources are ready. Must be all resources.
  ResourceReady(resourceStatus);
}

// From Texture Manager
void ImageVisual::LoadComplete(bool loadingSuccess, TextureInformation textureInformation)
{
  Ui::Visual::ResourceStatus resourceStatus;

  if(mImpl->mRenderer)
  {
    Actor actor = mPlacementActor.GetHandle();
    if(!loadingSuccess)
    {
      ShowBrokenImage();
      textureInformation.textureSet = mImpl->mRenderer.GetTextures();
    }
    else
    {
      // Blend the way the textures hold their pixels, which can differ from what was requested.
      SetTexturePreMultiplied(TextureManager::IsAlphaPreMultiplied(textureInformation.textureSet));

      if(mWrapModeU != Dali::WrapMode::DEFAULT || mWrapModeV != Dali::WrapMode::DEFAULT)
      {
        Sampler sampler = Sampler::New();
        sampler.SetWrapMode(mWrapModeU, mWrapModeV);
        textureInformation.textureSet.SetSampler(0u, sampler);
      }

      mImpl->mRenderer.SetTextures(textureInformation.textureSet);
      ComputeTextureSize();
      CheckMaskTexture();
      UpdateNativeTextureInfomation(textureInformation.textureSet);

      bool needToUpdateShader = mUseBrokenImageRenderer;
      if(textureInformation.textureSet.GetTextureCount() >= TEXTURE_COUNT_FOR_GPU_YUV_TO_RGB)
      {
        if(textureInformation.textureSet.GetTexture(0).GetPixelFormat() == Pixel::L8 &&
           textureInformation.textureSet.GetTexture(1).GetPixelFormat() == Pixel::CHROMINANCE_U &&
           textureInformation.textureSet.GetTexture(2).GetPixelFormat() == Pixel::CHROMINANCE_V)
        {
          mNeedYuvToRgb      = true;
          needToUpdateShader = true;
        }
        mNeedYuva = (textureInformation.textureSet.GetTextureCount() > TEXTURE_COUNT_FOR_GPU_YUV_TO_RGB) ? true : false;
      }

      if(needToUpdateShader)
      {
        UpdateShader();
      }

      if(actor)
      {
        actor.AddRenderer(mImpl->mRenderer);
        mRendererAdded = true;
        // reset the weak handle so that the renderer only get added to actor once
        mPlacementActor.Reset();
      }

      auto geometry = GenerateGeometry(textureInformation.textureId, mUseBrokenImageRenderer);

      if(DALI_UNLIKELY(geometry))
      {
        // Rare cases. If load successed image don't use quad geometry (i.e. Show some n-patch broken image, and call
        // Reload(), and success) or If given texture use AddOn, then we need to make to use quad geometry and update
        // shader agian.
        mImpl->mRenderer.SetGeometry(geometry);
      }

      // We don't use broken image anymore.
      mUseBrokenImageRenderer = false;
    }
  }

  // Storing TextureSet needed when renderer staged.
  if(!mImpl->mRenderer)
  {
    mTextures = textureInformation.textureSet;

    UpdateNativeTextureInfomation(mTextures);
  }
  else
  {
    mTextures.Reset(); // The renderer now owns the completed texture set.
  }

  // Image loaded, set status regardless of staged status.
  if(loadingSuccess)
  {
    resourceStatus = Ui::Visual::ResourceStatus::READY;
    mLoadState     = TextureManager::LoadState::LOAD_FINISHED;
  }
  else
  {
    resourceStatus = Ui::Visual::ResourceStatus::FAILED;
    mLoadState     = TextureManager::LoadState::LOAD_FAILED;
  }

  // Signal to observers ( control ) that resources are ready. Must be all resources.
  ResourceReady(resourceStatus);
}

void ImageVisual::RemoveTexture(bool keepUnusedTexture)
{
  if(mTextureId != TextureManager::INVALID_TEXTURE_ID)
  {
    mFactoryCache.GetTextureManager().RequestRemove(mTextureId, this, keepUnusedTexture);
    mTextureId = TextureManager::INVALID_TEXTURE_ID;
  }
  else
  {
    ResetFastTrackLoadingTask();
  }
}

void ImageVisual::ComputeTextureSize()
{
  if(mImpl->mRenderer)
  {
    auto textureSet = mImpl->mRenderer.GetTextures();
    if(textureSet && textureSet.GetTextureCount())
    {
      auto texture = textureSet.GetTexture(0);
      if(texture)
      {
        mTextureSize.x = static_cast<float>(texture.GetWidth());
        mTextureSize.y = static_cast<float>(texture.GetHeight());
        if(textureSet.GetTextureCount() > 1u && mMaskingData && !mMaskingData->mPreappliedMasking &&
           mMaskingData->mCropToMask)
        {
          Texture maskTexture = textureSet.GetTexture(1);
          if(maskTexture)
          {
            mTextureSize.x = static_cast<float>(std::min(static_cast<uint32_t>(mTextureSize.x * mMaskingData->mContentScaleFactor),
                                                         maskTexture.GetWidth()));
            mTextureSize.y = static_cast<float>(std::min(static_cast<uint32_t>(mTextureSize.y * mMaskingData->mContentScaleFactor),
                                                         maskTexture.GetHeight()));
          }
        }
      }
    }
  }
}

Vector2 ImageVisual::ComputeMaskTextureRatio()
{
  Vector2 maskTextureRatio;
  if(mImpl->mRenderer)
  {
    auto textureSet = mImpl->mRenderer.GetTextures();
    if(textureSet && textureSet.GetTextureCount())
    {
      auto texture = textureSet.GetTexture(0);
      if(texture)
      {
        if(textureSet.GetTextureCount() > 1u && mMaskingData && !mMaskingData->mPreappliedMasking &&
           mMaskingData->mCropToMask)
        {
          Texture maskTexture = textureSet.GetTexture(1);
          if(maskTexture)
          {
            float textureWidth  = std::max(static_cast<float>(texture.GetWidth() * mMaskingData->mContentScaleFactor),
                                           Dali::Math::MACHINE_EPSILON_1);
            float textureHeight = std::max(static_cast<float>(texture.GetHeight() * mMaskingData->mContentScaleFactor),
                                           Dali::Math::MACHINE_EPSILON_1);
            maskTextureRatio =
              Vector2(std::min(static_cast<float>(maskTexture.GetWidth()), textureWidth) / textureWidth,
                      std::min(static_cast<float>(maskTexture.GetHeight()), textureHeight) / textureHeight);
          }
        }
      }
    }
  }
  return maskTextureRatio;
}

Shader ImageVisual::GenerateShader() const
{
  Shader shader;

  const bool useStandardShader = !IsUsingCustomShader();
  const bool useNativeImage    = (!!mNativeTexture);

  if(useStandardShader)
  {
    bool requiredAlphaMaskingOnRendering =
      (mMaskingData && !mMaskingData->mMaskImageLoadingFailed) ? !mMaskingData->mPreappliedMasking : false;
    // Create and cache the standard shader
    shader = mImageVisualShaderFactory.GetShader(
      mFactoryCache,
      ImageVisualShaderFeature::FeatureBuilder()
        .ApplyDefaultTextureWrapMode(mWrapModeU <= WrapMode::CLAMP_TO_EDGE && mWrapModeV <= WrapMode::CLAMP_TO_EDGE)
        .EnableRoundedCorner(IsRoundedCornerRequired(), IsSquircleCornerRequired())
        .EnableBorderline(IsBorderlineRequired())
        .SetTextureForFragmentShaderCheck(useNativeImage ? mNativeTexture : Dali::Texture())
        .EnableAlphaMaskingOnRendering(requiredAlphaMaskingOnRendering)
        .EnableYuvToRgb(mNeedYuvToRgb, mNeedYuva, mNeedUnifiedYuvAndRgb));
  }
  else
  {
    bool             usesWholeTexture = true;
    std::string_view vertexShaderView;
    std::string_view fragmentShaderView;

    if(IsUsingCustomShader() && !mImpl->GetCustomShaderAt(0)->mVertexShader.empty())
    {
      vertexShaderView = mImpl->GetCustomShaderAt(0)->mVertexShader;
      usesWholeTexture = false; // Impossible to tell.
    }
    else
    {
      vertexShaderView = mImageVisualShaderFactory.GetVertexShaderSource();
    }

    if(IsUsingCustomShader() && !mImpl->GetCustomShaderAt(0)->mFragmentShader.empty())
    {
      fragmentShaderView = mImpl->GetCustomShaderAt(0)->mFragmentShader;
    }
    else
    {
      fragmentShaderView = mImageVisualShaderFactory.GetFragmentShaderSource();
    }

    // If the texture is native, we may need to change prefix and sampler in
    // the fragment shader
    if(useNativeImage)
    {
      bool        modifiedFragmentShader = false;
      std::string fragmentShaderString   = std::string(fragmentShaderView);

      modifiedFragmentShader = DevelTexture::ApplyNativeFragmentShader(mNativeTexture, fragmentShaderString, 1);
      if(modifiedFragmentShader)
      {
        fragmentShaderView = std::string_view(fragmentShaderString);
      }

      // Create shader here cause fragmentShaderString scope issue
      shader = Shader::New(ToDaliStringView(vertexShaderView), ToDaliStringView(fragmentShaderView), mImpl->GetCustomShaderAt(0)->mHints,
                           ToDaliStringView(mImpl->GetCustomShaderAt(0)->mName));
    }
    else
    {
      shader = Shader::New(ToDaliStringView(vertexShaderView), ToDaliStringView(fragmentShaderView), mImpl->GetCustomShaderAt(0)->mHints,
                           ToDaliStringView(mImpl->GetCustomShaderAt(0)->mName));
    }

    shader.ReserveCustomProperties(3 + (usesWholeTexture));
    shader.RegisterUniqueProperty("viewEffectiveScale", 1.0f);
    shader.RegisterUniqueProperty("visualTransformUseEffectiveScale", 1.0f);
    if(usesWholeTexture)
    {
      shader.RegisterProperty(PIXEL_AREA_UNIFORM_NAME, FULL_TEXTURE_RECT);
    }

    // Most of image visual shader user (like svg, animated vector image visual) use pre-multiplied alpha.
    // If the visual dont want to using pre-multiplied alpha, it should be set as 0.0f as renderer side.
    shader.RegisterProperty(PRE_MULTIPLIED_ALPHA, ALPHA_VALUE_PREMULTIPLIED);
  }

  return shader;
}

Dali::Property ImageVisual::OnGetPropertyObject(Dali::Property::Key key, bool changeProperties)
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

void ImageVisual::CheckMaskTexture()
{
  if(mMaskingData && !mMaskingData->mPreappliedMasking)
  {
    bool       maskLoadFailed = true;
    TextureSet textures       = mImpl->mRenderer.GetTextures();
    if(textures && textures.GetTextureCount() >= TEXTURE_COUNT_FOR_GPU_ALPHA_MASK)
    {
      if(mMaskingData->mCropToMask)
      {
        mImpl->mRenderer.RegisterProperty(MASK_TEXTURE_RATIO_NAME, ComputeMaskTextureRatio());
      }
      else
      {
        mImpl->mRenderer.RegisterProperty(MASK_TEXTURE_RATIO_NAME, Vector2::ONE);
      }
      maskLoadFailed = false;
    }

    if(mMaskingData->mMaskImageLoadingFailed != maskLoadFailed)
    {
      mMaskingData->mMaskImageLoadingFailed = maskLoadFailed;
      UpdateShader();
    }
  }
}

void ImageVisual::ResetRenderer()
{
  RemoveTexture();
  mImpl->mResourceStatus = Ui::Visual::ResourceStatus::PREPARING;

  // Remove textureset now.
  mImpl->mRenderer.RemoveTextures();
  ComputeTextureSize();

  mLoadState = TextureManager::LoadState::NOT_STARTED;

  // Need to reset textureset after change load state.
  mTextures.Reset();
  UpdateNativeTextureInfomation(Dali::TextureSet());
}

void ImageVisual::ShowBrokenImage()
{
  if(mBrokenImageEnabled)
  {
    Actor actor = mPlacementActor.GetHandle();

    Vector2 imageSize = Vector2::ZERO;
    if(actor)
    {
      imageSize           = actor.GetProperty(Actor::Property::SIZE).Get<Vector2>();
      mPlacementActorSize = imageSize;

      if(mRendererAdded)
      {
        actor.RemoveRenderer(mImpl->mRenderer);
        mRendererAdded = false;
      }
    }

    mUseBrokenImageRenderer = true;
    mFactoryCache.UpdateBrokenImageRenderer(mImpl->mRenderer, imageSize);
    auto textureSet = mImpl->mRenderer.GetTextures();

    // Blend the way the broken image holds its pixels.
    SetTexturePreMultiplied(TextureManager::IsAlphaPreMultiplied(textureSet));

    if(actor && textureSet && textureSet.GetTexture(0u))
    {
      actor.AddRenderer(mImpl->mRenderer);
      mRendererAdded = true;
      mPlacementActor.Reset();
    }
  }
  else
  {
    if(mRendererAdded)
    {
      Actor actor = mPlacementActor.GetHandle();
      if(actor)
      {
        actor.RemoveRenderer(mImpl->mRenderer);
        mRendererAdded = false;
      }
    }
    ResetRenderer();
  }
}

void ImageVisual::ResetFastTrackLoadingTask()
{
  if(mFastTrackLoadingTask)
  {
    Dali::AsyncTaskManager::Get().RemoveTask(mFastTrackLoadingTask);
    mFastTrackLoadingTask.Reset();
  }
}

Geometry ImageVisual::GenerateGeometry(TextureManager::TextureId textureId, bool createForce)
{
  Geometry geometry;
  if(DALI_LIKELY(Dali::Adaptor::IsAvailable()))
  {
    if(IsUsingCustomShader())
    {
      if(createForce)
      {
        geometry = CreateGeometry(mFactoryCache, mImpl->GetCustomShaderAt(0)->mGridSize);
      }
    }
    else
    {
      uint32_t firstElementCount{0u};
      uint32_t secondElementCount{0u};

      geometry = mFactoryCache.GetTextureManager().GetRenderGeometry(textureId, firstElementCount, secondElementCount);
      if(geometry)
      {
        if(mImpl->mRenderer)
        {
          Dali::DevelRenderer::DrawCommand drawCommand{};
          drawCommand.drawType = DevelRenderer::DrawType::INDEXED;

          if(firstElementCount)
          {
            drawCommand.firstIndex   = 0;
            drawCommand.elementCount = firstElementCount;
            drawCommand.queue        = DevelRenderer::RENDER_QUEUE_OPAQUE;
            DevelRenderer::AddDrawCommand(mImpl->mRenderer, drawCommand);
          }

          if(secondElementCount)
          {
            drawCommand.firstIndex   = firstElementCount;
            drawCommand.elementCount = secondElementCount;
            drawCommand.queue        = DevelRenderer::RENDER_QUEUE_TRANSPARENT;
            DevelRenderer::AddDrawCommand(mImpl->mRenderer, drawCommand);
          }
        }
      }
    }
  }

  if(!geometry && createForce)
  {
    // Create default quad geometry now
    geometry = CreateGeometry(mFactoryCache, ImageDimensions(1, 1));
  }

  return geometry;
}

void ImageVisual::UpdateNativeTextureInfomation(TextureSet textureSet)
{
  // Reset previous flags and infomations.
  mNativeTexture.Reset();

  if(textureSet && textureSet.GetTextureCount() > 0u)
  {
    Texture texture = textureSet.GetTexture(0u);
    if(DevelTexture::IsNative(texture))
    {
      // Keep native texture handle.
      mNativeTexture = texture;
    }
  }
}

} // namespace Internal

} // namespace Ui

} //namespace DALI_NAMESPACE
