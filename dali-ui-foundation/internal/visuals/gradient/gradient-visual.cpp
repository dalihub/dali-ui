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
#include "gradient-visual.h"

// EXTERNAL INCLUDES
#include <dali/devel-api/rendering/renderer-devel.h>
#include <dali/devel-api/scripting/enum-helper.h>
#include <dali/devel-api/scripting/scripting.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/rendering/decorated-visual-renderer.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/object/property-array.h>
#include <algorithm>
#include <cmath>
#include <typeinfo>

// INTERNAL INCLUDES
#include <dali-ui-foundation/extension-api/view.h>
#include <dali-ui-foundation/integration-api/visuals/gradient-visual-properties-integ.h>
#include <dali-ui-foundation/integration-api/visuals/visual-properties-integ.h>
#include <dali-ui-foundation/internal/graphics/builtin-shader-extern-gen.h>
#include <dali-ui-foundation/internal/visuals/gradient/conic-gradient.h>
#include <dali-ui-foundation/internal/visuals/gradient/linear-gradient.h>
#include <dali-ui-foundation/internal/visuals/gradient/radial-gradient.h>
#include <dali-ui-foundation/internal/visuals/visual-base-data-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-factory-cache.h>
#include <dali-ui-foundation/internal/visuals/visual-factory-impl.h>
#include <dali-ui-foundation/internal/visuals/visual-string-constants.h>
#include <dali-ui-foundation/public-api/views/view-impl.h>
#include <dali-ui-foundation/public-api/visuals/visual-types.h>

using Dali::Integration::ToDaliStringView;

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{
namespace
{
static constexpr int32_t CUSTOM_PROPERTY_COUNT(1); // alignment

DALI_ENUM_TO_STRING_TABLE_BEGIN(UNITS)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Ui::Gradient::Units, OBJECT_BOUNDING_BOX)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Ui::Gradient::Units, USER_SPACE)
DALI_ENUM_TO_STRING_TABLE_END(UNITS)

DALI_ENUM_TO_STRING_TABLE_BEGIN(SPREAD_METHOD)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Ui::Gradient::SpreadMethod, PAD)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Ui::Gradient::SpreadMethod, REFLECT)
  DALI_ENUM_CLASS_TO_STRING_WITH_SCOPE(Ui::Gradient::SpreadMethod, REPEAT)
DALI_ENUM_TO_STRING_TABLE_END(SPREAD_METHOD)

// uniform names
static constexpr std::string_view UNIFORM_ALIGNMENT_MATRIX_NAME("uAlignmentMatrix");
static constexpr std::string_view UNIFORM_TEXTURE_COORDINATE_SCALE_FACTOR_NAME("uTextureCoordinateScaleFactor");
static constexpr std::string_view UNIFORM_START_ANGLE_NAME("uStartAngle");
static constexpr std::string_view UNIFORM_START_OFFSET_NAME("uGradientOffset");

VisualFactoryCache::ShaderType SHADER_TYPE_TABLE[] = {
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_BOUNDING_BOX,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_BOUNDING_BOX_ROUNDED_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_BOUNDING_BOX_SQUIRCLE_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_BOUNDING_BOX_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_BOUNDING_BOX_ROUNDED_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_BOUNDING_BOX_SQUIRCLE_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_USER_SPACE,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_USER_SPACE_ROUNDED_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_USER_SPACE_SQUIRCLE_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_USER_SPACE_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_USER_SPACE_ROUNDED_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_LINEAR_USER_SPACE_SQUIRCLE_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_BOUNDING_BOX,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_BOUNDING_BOX_ROUNDED_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_BOUNDING_BOX_SQUIRCLE_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_BOUNDING_BOX_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_BOUNDING_BOX_ROUNDED_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_BOUNDING_BOX_SQUIRCLE_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_USER_SPACE,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_USER_SPACE_ROUNDED_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_USER_SPACE_SQUIRCLE_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_USER_SPACE_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_USER_SPACE_ROUNDED_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_RADIAL_USER_SPACE_SQUIRCLE_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_BOUNDING_BOX,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_BOUNDING_BOX_ROUNDED_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_BOUNDING_BOX_SQUIRCLE_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_BOUNDING_BOX_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_BOUNDING_BOX_ROUNDED_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_BOUNDING_BOX_SQUIRCLE_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_USER_SPACE,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_USER_SPACE_ROUNDED_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_USER_SPACE_SQUIRCLE_CORNER,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_USER_SPACE_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_USER_SPACE_ROUNDED_BORDERLINE,
  VisualFactoryCache::GRADIENT_SHADER_CONIC_USER_SPACE_SQUIRCLE_BORDERLINE,
};
#if defined(DEBUG_ENABLED)
constexpr uint32_t SHADER_TYPE_TABLE_COUNT = sizeof(SHADER_TYPE_TABLE) / sizeof(SHADER_TYPE_TABLE[0]);
#endif

// enum of required list when we select shader
enum GradientVisualRequireFlag
{
  DEFAULT         = 0,
  ROUNDED_CORNER  = 1,
  SQUIRCLE_CORNER = 2,

  BORDERLINE = (1 << 0) * 3,
  USER_SPACE = (1 << 1) * 3,
  RADIAL     = (1 << 2) * 3,
  CONIC      = (2 << 2) * 3
};

Dali::WrapMode::Type GetWrapMode(Ui::Gradient::SpreadMethod spread)
{
  switch(spread)
  {
    case Ui::Gradient::SpreadMethod::REPEAT:
    {
      return Dali::WrapMode::REPEAT;
    }
    case Ui::Gradient::SpreadMethod::REFLECT:
    {
      return Dali::WrapMode::MIRRORED_REPEAT;
    }
    case Ui::Gradient::SpreadMethod::PAD:
    default:
    {
      return Dali::WrapMode::CLAMP_TO_EDGE;
    }
  }
}

} // unnamed namespace

GradientVisualPtr GradientVisual::New(VisualFactoryCache& factoryCache, const Property::Map& properties)
{
  GradientVisualPtr gradientVisualPtr(new GradientVisual(factoryCache));
  gradientVisualPtr->SetProperties(properties);
  gradientVisualPtr->Initialize();
  return gradientVisualPtr;
}

GradientVisual::GradientVisual(VisualFactoryCache& factoryCache)
: Visual::Base(factoryCache, Ui::Integration::InternalVisualType::GRADIENT, Visual::DecorationCapability::CORNER_RADIUS | Visual::DecorationCapability::BORDERLINE),
  mGradientTransform(),
  mGradient(nullptr),
  mGradientTextureCache(factoryCache.GetGradientTextureCache()),
  mGradientType(LINEAR),
  mStartOffsetIndex(Property::INVALID_INDEX)
{
}

GradientVisual::~GradientVisual()
{
  if(auto cache = mGradientTextureCache.lock())
  {
    cache->RequestRelease(mLookupTextureId);
  }
}

void GradientVisual::DoSetProperties(const Property::Map& propertyMap)
{
  bool needShaderUpdated    = false;
  bool needTextureUpdated   = false;
  bool needAlignmentUpdated = false;
  // Mutable properties. Allow to call as UpdateProperty action
  {
    bool regenerateGradientRequired = !mGradient;
    if(!regenerateGradientRequired)
    {
      // Re-generate gradient only if all mendentary properties are updated at the same time.
      if((propertyMap.Find(Ui::Integration::GradientVisual::Property::START_POSITION) && propertyMap.Find(Ui::Integration::GradientVisual::Property::END_POSITION)) ||
         (propertyMap.Find(Ui::Integration::GradientVisual::Property::CENTER) && (propertyMap.Find(Ui::Integration::GradientVisual::Property::RADIUS) || propertyMap.Find(Ui::Integration::GradientVisual::Property::START_ANGLE))))
      {
        regenerateGradientRequired = true;
      }
    }
    if(regenerateGradientRequired)
    {
      Type gradientType = Type::LINEAR;
      if(propertyMap.Find(Ui::Integration::GradientVisual::Property::RADIUS, RADIUS_NAME))
      {
        gradientType = Type::RADIAL;
      }
      else if(propertyMap.Find(Ui::Integration::GradientVisual::Property::START_ANGLE, CONIC_START_ANGLE_NAME))
      {
        gradientType = Type::CONIC;
      }

      if(NewGradient(gradientType, propertyMap))
      {
        if(DALI_LIKELY(mGradient))
        {
          mGradientType        = gradientType;
          needAlignmentUpdated = true;

          if(mImpl->mRenderer)
          {
            if(mGradientType == Type::CONIC)
            {
              ConicGradient* gradient = static_cast<ConicGradient*>(mGradient.Get());
              mImpl->mRenderer.RegisterProperty(ToDaliStringView(UNIFORM_START_ANGLE_NAME), gradient->GetStartAngle().radian);
            }
          }
          needShaderUpdated  = true;
          needTextureUpdated = true;
        }
      }
    }

    if(ApplyStopNodes(propertyMap))
    {
      needTextureUpdated = true;
    }

    const Property::Value* startOffsetValue = propertyMap.Find(Ui::Integration::GradientVisual::Property::START_OFFSET, START_OFFSET_NAME);
    float                  startOffset;
    if(startOffsetValue && startOffsetValue->Get(startOffset))
    {
      if(DALI_LIKELY(mGradient))
      {
        mGradient->SetStartOffset(startOffset);
      }
      if(mImpl->mRenderer && mStartOffsetIndex != Property::INVALID_INDEX)
      {
        mImpl->mRenderer.SetProperty(mStartOffsetIndex, startOffset);
      }
    }

    if(DALI_LIKELY(mGradient))
    {
      const Property::Value*     spreadValue  = propertyMap.Find(Ui::Integration::GradientVisual::Property::SPREAD_METHOD, SPREAD_METHOD_NAME);
      Ui::Gradient::SpreadMethod spreadMethod = mGradient->GetSpreadMethod();
      if(spreadValue && Scripting::GetEnumerationProperty(*spreadValue, SPREAD_METHOD_TABLE, SPREAD_METHOD_TABLE_COUNT, spreadMethod))
      {
        mGradient->SetSpreadMethod(spreadMethod);

        needTextureUpdated = true;
      }
      const Property::Value* unitsValue    = propertyMap.Find(Ui::Integration::GradientVisual::Property::UNITS, UNITS_NAME);
      Ui::Gradient::Units    gradientUnits = mGradient->GetUnits();
      if(unitsValue && Scripting::GetEnumerationProperty(*unitsValue, UNITS_TABLE, UNITS_TABLE_COUNT, gradientUnits))
      {
        mGradient->SetUnits(gradientUnits);

        needShaderUpdated    = true;
        needAlignmentUpdated = true;
      }
    }
  }

  if(needAlignmentUpdated)
  {
    UpdateAlignmentTransform();
  }

  if(DALI_LIKELY(mGradient) && mImpl->mRenderer)
  {
    if(needShaderUpdated)
    {
      UpdateShader();
    }
    if(needTextureUpdated)
    {
      ApplyLookupTexture();
    }
  }
}

void GradientVisual::OnSetTransform()
{
  // SetTransformAndSize has already stored the scale in the base implementation.
  if(mGradient && mGradient->GetUnits() == Ui::Gradient::Units::USER_SPACE)
  {
    UpdateAlignmentTransform();
  }
  if(mImpl->mRenderer && mImpl->mTransformMapChanged)
  {
    mImpl->SetTransformUniforms(mImpl->mRenderer);
  }
}

void GradientVisual::DoSetOnScene(Actor& actor)
{
  Ui::View owner = Ui::View::DownCast(actor);
  UpdateUiScale(owner ? Ui::Extension::View::GetEffectiveLayoutScale(GetImpl(owner)) : 1.0f);
  actor.AddRenderer(mImpl->mRenderer);

  // Gradient Visual generated and ready to display
  ResourceReady(Ui::Visual::ResourceStatus::READY);
}

void GradientVisual::UpdateUiScale(float effectiveScale)
{
  if(mImpl->mViewEffectiveScale != effectiveScale)
  {
    mImpl->mViewEffectiveScale = effectiveScale;
    if(mGradient && mGradient->GetUnits() == Ui::Gradient::Units::USER_SPACE)
    {
      UpdateAlignmentTransform();
    }
  }
}

void GradientVisual::UpdateAlignmentTransform()
{
  if(!mGradient)
  {
    return;
  }

  Matrix3 transform = mGradient->GetAlignmentTransform();
  if(mGradient->GetUnits() == Ui::Gradient::Units::USER_SPACE && mImpl->mViewEffectiveScale != 1.0f)
  {
    // M_resolved = M_authored * diag(1/s, 1/s, 1). Keep the translation column.
    const float inverseScale = 1.0f / mImpl->mViewEffectiveScale;
    for(unsigned int i = 0u; i < 6u; ++i)
    {
      transform.AsFloat()[i] *= inverseScale;
    }
  }

  // Matrix3's approximate comparison can hide changes to small gradient coefficients.
  if(!std::equal(transform.AsFloat(), transform.AsFloat() + 9u, mGradientTransform.AsFloat()))
  {
    if(!std::all_of(transform.AsFloat(), transform.AsFloat() + 9u, [](float coefficient)
    { return std::isfinite(coefficient); }))
    {
      DALI_LOG_ERROR("Gradient alignment is not finite at UI scale %.9g; keeping the previous alignment.\n", mImpl->mViewEffectiveScale);
      return;
    }

    mGradientTransform = transform;
    if(mImpl->mRenderer)
    {
      mImpl->mRenderer.RegisterProperty(ToDaliStringView(UNIFORM_ALIGNMENT_MATRIX_NAME), mGradientTransform);
    }
  }
}

void GradientVisual::UpdateShader()
{
  if(mImpl->mRenderer)
  {
    Shader shader = GenerateShader();
    mImpl->mRenderer.SetShader(shader);
  }
}

void GradientVisual::DoCreatePropertyMap(Property::Map& map) const
{
  map.Clear();
  map.Insert(Ui::Integration::Visual::Property::TYPE, Ui::Integration::InternalVisualType::GRADIENT);

  if(DALI_LIKELY(mGradient))
  {
    if(mImpl->mRenderer && mStartOffsetIndex != Property::INVALID_INDEX)
    {
      mGradient->SetStartOffset(mImpl->mRenderer.GetProperty<float>(mStartOffsetIndex));
    }
    map.Insert(Ui::Integration::GradientVisual::Property::START_OFFSET, mGradient->GetStartOffset());
    map.Insert(Ui::Integration::GradientVisual::Property::UNITS, mGradient->GetUnits());
    map.Insert(Ui::Integration::GradientVisual::Property::SPREAD_METHOD, mGradient->GetSpreadMethod());

    const Vector<Gradient::GradientStop>& stops(mGradient->GetStops());
    Property::Array                       offsets;
    Property::Array                       colors;
    offsets.Reserve(static_cast<Dali::Property::Array::SizeType>(stops.Count()));
    colors.Reserve(static_cast<Dali::Property::Array::SizeType>(stops.Count()));
    for(unsigned int i = 0; i < stops.Count(); i++)
    {
      offsets.PushBack(stops[i].mOffset);
      colors.PushBack(stops[i].mStopColor);
    }

    map.Insert(Ui::Integration::GradientVisual::Property::STOP_OFFSET, offsets);
    map.Insert(Ui::Integration::GradientVisual::Property::STOP_COLOR, colors);
    switch(mGradientType)
    {
      case Type::LINEAR:
      {
        LinearGradient* gradient = static_cast<LinearGradient*>(mGradient.Get());
        map.Insert(Ui::Integration::GradientVisual::Property::START_POSITION, gradient->GetStartPosition());
        map.Insert(Ui::Integration::GradientVisual::Property::END_POSITION, gradient->GetEndPosition());
        break;
      }
      case Type::RADIAL:
      {
        RadialGradient* gradient = static_cast<RadialGradient*>(mGradient.Get());
        map.Insert(Ui::Integration::GradientVisual::Property::CENTER, gradient->GetCenter());
        map.Insert(Ui::Integration::GradientVisual::Property::RADIUS, gradient->GetRadius());
        break;
      }
      case Type::CONIC:
      {
        ConicGradient* gradient = static_cast<ConicGradient*>(mGradient.Get());
        map.Insert(Ui::Integration::GradientVisual::Property::CENTER, gradient->GetCenter());
        map.Insert(Ui::Integration::GradientVisual::Property::START_ANGLE, gradient->GetStartAngle().radian);
        break;
      }
    }
  }
  else
  {
    if(mImpl->mRenderer && mStartOffsetIndex != Property::INVALID_INDEX)
    {
      map.Insert(Ui::Integration::GradientVisual::Property::START_OFFSET, mImpl->mRenderer.GetProperty<float>(mStartOffsetIndex));
    }
    else
    {
      map.Insert(Ui::Integration::GradientVisual::Property::START_OFFSET, 0.0f);
    }
    map.Insert(Ui::Integration::GradientVisual::Property::UNITS, Ui::Gradient::Units::OBJECT_BOUNDING_BOX);
    map.Insert(Ui::Integration::GradientVisual::Property::SPREAD_METHOD, Ui::Gradient::SpreadMethod::PAD);
  }
}

void GradientVisual::DoCreateInstancePropertyMap(Property::Map& map) const
{
  // Do nothing
}

void GradientVisual::OnInitialize()
{
  Geometry geometry = mFactoryCache.GetGeometry(VisualFactoryCache::QUAD_GEOMETRY);
  Shader   shader   = GenerateShader();

  mImpl->mRenderer = DecoratedVisualRenderer::New(geometry, shader);
  mImpl->mRenderer.ReserveCustomProperties(CUSTOM_PROPERTY_COUNT + (mGradientType == Type::CONIC ? 1 : 0));

  mImpl->mRenderer.RegisterUniqueProperty(ToDaliStringView(UNIFORM_ALIGNMENT_MATRIX_NAME), mGradientTransform);
  if(DALI_LIKELY(mGradient) && mGradientType == Type::CONIC)
  {
    ConicGradient* gradient = static_cast<ConicGradient*>(mGradient.Get());
    mImpl->mRenderer.RegisterUniqueProperty(ToDaliStringView(UNIFORM_START_ANGLE_NAME), gradient->GetStartAngle().radian);
  }

  mImpl->mRenderer.RegisterUniqueProperty(ToDaliStringView(UNIFORM_TEXTURE_COORDINATE_SCALE_FACTOR_NAME), 1.0f);

  ApplyLookupTexture();

  float startOffset = mGradient ? mGradient->GetStartOffset() : 0.0f;
  mStartOffsetIndex = mImpl->mRenderer.RegisterUniqueProperty(Ui::Integration::GradientVisual::Property::START_OFFSET,
                                                              ToDaliStringView(UNIFORM_START_OFFSET_NAME), startOffset);

  // Register transform properties
  mImpl->SetTransformUniforms(mImpl->mRenderer);
}

bool GradientVisual::NewGradient(Type gradientType, const Property::Map& propertyMap)
{
  if(gradientType == Type::LINEAR)
  {
    const Property::Value* startPositionValue =
      propertyMap.Find(Ui::Integration::GradientVisual::Property::START_POSITION, START_POSITION_NAME);
    const Property::Value* endPositionValue = propertyMap.Find(Ui::Integration::GradientVisual::Property::END_POSITION, END_POSITION_NAME);
    Vector2                startPosition;
    Vector2                endPosition;

    if(startPositionValue && startPositionValue->Get(startPosition) && endPositionValue &&
       endPositionValue->Get(endPosition))
    {
      mGradient = LinearGradient::New(startPosition, endPosition, mGradient);
    }
    else
    {
      return false;
    }
  }
  else if(gradientType == Type::RADIAL)
  {
    const Property::Value* centerValue = propertyMap.Find(Ui::Integration::GradientVisual::Property::CENTER, CENTER_NAME);
    const Property::Value* radiusValue = propertyMap.Find(Ui::Integration::GradientVisual::Property::RADIUS, RADIUS_NAME);
    Vector2                center;
    float                  radius;
    if(centerValue && centerValue->Get(center) && radiusValue && radiusValue->Get(radius))
    {
      mGradient = RadialGradient::New(center, radius, mGradient);
    }
    else
    {
      return false;
    }
  }
  else // if(gradientType == Type::CONIC)
  {
    const Property::Value* centerValue = propertyMap.Find(Ui::Integration::GradientVisual::Property::CENTER, CENTER_NAME);
    const Property::Value* startAngleValue =
      propertyMap.Find(Ui::Integration::GradientVisual::Property::START_ANGLE, CONIC_START_ANGLE_NAME);
    Vector2 center;
    float   startAngle;
    if(centerValue && centerValue->Get(center) && startAngleValue && startAngleValue->Get(startAngle))
    {
      mGradient = ConicGradient::New(center, Dali::Radian(startAngle), mGradient);
    }
    else
    {
      return false;
    }
  }

  return true;
}

bool GradientVisual::ApplyStopNodes(const Property::Map& propertyMap)
{
  if(DALI_UNLIKELY(!mGradient))
  {
    return false;
  }

  const Property::Value* stopOffsetValue = propertyMap.Find(Ui::Integration::GradientVisual::Property::STOP_OFFSET, STOP_OFFSET_NAME);
  const Property::Value* stopColorValue  = propertyMap.Find(Ui::Integration::GradientVisual::Property::STOP_COLOR, STOP_COLOR_NAME);

  if(stopOffsetValue == nullptr && stopColorValue == nullptr)
  {
    return false;
  }

  if(stopOffsetValue != nullptr && stopColorValue != nullptr)
  {
    mGradient->ClearStop();
  }

  Vector<float>   offsetArray;
  Vector<Vector4> colorArray;
  GetStopOffsets(stopOffsetValue, offsetArray);
  GetStopColors(stopColorValue, colorArray);

  mGradient->ApplyStops(offsetArray, colorArray);

  return true;
}

void GradientVisual::ApplyLookupTexture()
{
  // Set up the texture set. If lookup texture generate failed, set empty texture handle so don't be rendered anything.
  if(DALI_LIKELY(mGradient) && mImpl->mRenderer)
  {
    TextureSet    textureSet = TextureSet::New();
    Dali::Texture lookupTexture;
    if(auto cache = mGradientTextureCache.lock())
    {
      cache->RequestRelease(mLookupTextureId);
      mLookupTextureId = cache->Acquire(*mGradient);
      lookupTexture    = cache->GetTexture(mLookupTextureId);
    }
    textureSet.SetTexture(0u, lookupTexture);
    Dali::WrapMode::Type wrap = GetWrapMode(mGradient->GetSpreadMethod());
    if(wrap != Dali::WrapMode::DEFAULT)
    {
      Sampler sampler = Sampler::New();
      sampler.SetWrapMode(wrap, wrap);
      textureSet.SetSampler(0u, sampler);
    }
    mImpl->mRenderer.SetTextures(textureSet);

    if(DALI_LIKELY(lookupTexture))
    {
      // TODO: Radial REPEAT/REFLECT periods drift because texel-center scaling
      // is applied before wrapping. Correct the period without allowing the
      // end color to bleed into the first texel.
      float textureSize = static_cast<float>(lookupTexture.GetWidth());
      mImpl->mRenderer.RegisterProperty(ToDaliStringView(UNIFORM_TEXTURE_COORDINATE_SCALE_FACTOR_NAME),
                                        (textureSize - 1.0f) / textureSize);
    }
  }
}

Shader GradientVisual::GenerateShader() const
{
  bool userspaceUnit  = (mGradient ? mGradient->GetUnits() == Ui::Gradient::Units::USER_SPACE : false);
  bool roundedCorner  = IsRoundedCornerRequired();
  bool squircleCorner = IsSquircleCornerRequired();
  bool borderline     = IsBorderlineRequired();
  bool radialGradient = (mGradientType == Type::RADIAL);
  bool conicGradient  = (mGradientType == Type::CONIC);

  uint32_t shaderTypeFlag = GradientVisualRequireFlag::DEFAULT;
  if(squircleCorner)
  {
    shaderTypeFlag += GradientVisualRequireFlag::SQUIRCLE_CORNER;
  }
  else if(roundedCorner)
  {
    shaderTypeFlag += GradientVisualRequireFlag::ROUNDED_CORNER;
  }

  if(borderline)
  {
    shaderTypeFlag += GradientVisualRequireFlag::BORDERLINE;
  }
  if(userspaceUnit)
  {
    shaderTypeFlag += GradientVisualRequireFlag::USER_SPACE;
  }

  if(radialGradient)
  {
    shaderTypeFlag += GradientVisualRequireFlag::RADIAL;
  }
  else if(conicGradient)
  {
    shaderTypeFlag += GradientVisualRequireFlag::CONIC;
  }

  DALI_ASSERT_DEBUG(shaderTypeFlag < SHADER_TYPE_TABLE_COUNT && "Invalid gradient shader type generated!");

  VisualFactoryCache::ShaderType shaderType = SHADER_TYPE_TABLE[shaderTypeFlag];
  Shader                         shader     = mFactoryCache.GetShader(shaderType);
  if(!shader)
  {
    std::string vertexShaderPrefixList;
    std::string fragmentShaderPrefixList;

    if(roundedCorner)
    {
      vertexShaderPrefixList += "#define IS_REQUIRED_ROUNDED_CORNER\n";
      fragmentShaderPrefixList += "#define IS_REQUIRED_ROUNDED_CORNER\n";
      if(squircleCorner)
      {
        fragmentShaderPrefixList += "#define IS_REQUIRED_SQUIRCLE_CORNER\n";
      }
    }
    if(borderline)
    {
      vertexShaderPrefixList += "#define IS_REQUIRED_BORDERLINE\n";
      fragmentShaderPrefixList += "#define IS_REQUIRED_BORDERLINE\n";
    }

    if(radialGradient)
    {
      fragmentShaderPrefixList += "#define RADIAL\n";
    }
    else if(conicGradient)
    {
      fragmentShaderPrefixList += "#define CONIC\n";
    }

    if(userspaceUnit)
    {
      vertexShaderPrefixList += "#define USER_SPACE\n";
    }

    shader = mFactoryCache.GenerateAndSaveShader(shaderType,
                                                 vertexShaderPrefixList + SHADER_GRADIENT_VISUAL_SHADER_VERT.data(),
                                                 fragmentShaderPrefixList + SHADER_GRADIENT_VISUAL_SHADER_FRAG.data());

    shader.ReserveCustomProperties(borderline ? 3 : 2);
    shader.RegisterUniqueProperty("viewEffectiveScale", 1.0f);
    shader.RegisterUniqueProperty("visualTransformUseEffectiveScale", 1.0f);
    if(borderline)
    {
      shader.RegisterUniqueProperty(BORDERLINE_TEXTURE_POLICY, 0.0f);
    }
  }

  return shader;
}

void GradientVisual::GetStopOffsets(const Property::Value* value, Vector<float>& stopOffsets)
{
  if(value) // Only check valve type if a valid Property has been passed in
  {
    switch(value->GetType())
    {
      case Property::VECTOR2:
      {
        Vector2 offset2;
        value->Get(offset2);
        stopOffsets.PushBack(offset2.x);
        stopOffsets.PushBack(offset2.y);
        break;
      }
      case Property::VECTOR3:
      {
        Vector3 offset3;
        value->Get(offset3);
        stopOffsets.PushBack(offset3.x);
        stopOffsets.PushBack(offset3.y);
        stopOffsets.PushBack(offset3.z);
        break;
      }
      case Property::VECTOR4:
      {
        Vector4 offset4;
        value->Get(offset4);
        stopOffsets.PushBack(offset4.x);
        stopOffsets.PushBack(offset4.y);
        stopOffsets.PushBack(offset4.z);
        stopOffsets.PushBack(offset4.w);
        break;
      }
      case Property::ARRAY:
      {
        const Property::Array* offsetArray = value->GetArray();
        if(offsetArray)
        {
          unsigned int numStop = offsetArray->Count();
          float        offset;
          for(unsigned int i = 0; i < numStop; i++)
          {
            if(offsetArray->GetElementAt(i).Get(offset))
            {
              stopOffsets.PushBack(offset);
            }
          }
        }
        break;
      }
      default:
      {
        DALI_LOG_WARNING("GetStopOffsets passed unsupported Property Map\n");
        // Unsupported Type
      }
    }
  }
}

void GradientVisual::GetStopColors(const Property::Value* value, Vector<Vector4>& stopColors)
{
  if(value) // Only check valve type if a valid Property has been passed in
  {
    switch(value->GetType())
    {
      case Property::ARRAY:
      {
        const Property::Array* colorArray = value->GetArray();
        if(colorArray)
        {
          uint32_t numStop = colorArray->Count();
          Vector4  color;
          for(uint32_t i = 0; i < numStop; i++)
          {
            if(colorArray->GetElementAt(i).Get(color))
            {
              stopColors.PushBack(color);
            }
          }
        }
        break;
      }
      default:
      {
        DALI_LOG_WARNING("GetStopColors passed unsupported Property Map\n");
        // Unsupported Type
      }
    }
  }
}

} // namespace Internal

} // namespace Ui

} //namespace DALI_NAMESPACE
