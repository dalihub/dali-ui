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

#include "gradient.h"

#include <dali/integration-api/texture-integ.h>
#include <dali/public-api/math/vector4.h>
#include <algorithm> // std::sort
#include <utility>   // std::max

namespace
{
// The maximum width of the lookup texture ( it is a 1-dimension texture with the height as 1 )
const uint32_t MAXIMUM_TEXTURE_RESOLUTION(512u);
} // namespace

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Internal
{
Gradient::Gradient(IntrusivePtr<Gradient> oldGradient)
: mUnits(Ui::Gradient::Units::OBJECT_BOUNDING_BOX),
  mSpreadMethod(Ui::Gradient::SpreadMethod::PAD),
  mStartOffset(0.f)
{
  if(oldGradient)
  {
    mGradientStops = oldGradient->GetStops();
    mUnits         = oldGradient->GetUnits();
    mSpreadMethod  = oldGradient->GetSpreadMethod();
    mStartOffset   = oldGradient->GetStartOffset();
  }
}

Gradient::~Gradient()
{
}

const Vector<Gradient::GradientStop>& Gradient::GetStops() const
{
  return mGradientStops;
}

void Gradient::ClearStop()
{
  mGradientStops.Clear();
}

void Gradient::ApplyStops(const Vector<float>& offsets, const Vector<Vector4>& colors)
{
  uint32_t numStops = static_cast<uint32_t>(std::max(mGradientStops.Count(), std::max(offsets.Count(), colors.Count())));
  mGradientStops.Resize(numStops);

  for(uint32_t i = 0; i < offsets.Count(); ++i)
  {
    // the offset is clamped to the range [0.0, 1.0]
    mGradientStops[i].mOffset = Clamp(offsets[i], 0.f, 1.f);
  }
  for(uint32_t i = 0; i < colors.Count(); ++i)
  {
    mGradientStops[i].mStopColor = colors[i];
  }
}

void Gradient::SetUnits(Ui::Gradient::Units gradientUnits)
{
  mUnits = gradientUnits;
}

Ui::Gradient::Units Gradient::GetUnits() const
{
  return mUnits;
}

void Gradient::SetSpreadMethod(Ui::Gradient::SpreadMethod spread)
{
  mSpreadMethod = spread;
}

Ui::Gradient::SpreadMethod Gradient::GetSpreadMethod() const
{
  return mSpreadMethod;
}

const Matrix3& Gradient::GetAlignmentTransform() const
{
  return mAlignmentTransform;
}

void Gradient::NormalizeStops()
{
  const uint32_t numStops = static_cast<uint32_t>(mGradientStops.Count());
  if(numStops == 0u)
  {
    return;
  }

  // Fill -1 offsets automatically.
  if(mGradientStops[0].mOffset < 0.0f)
  {
    mGradientStops[0].mOffset = 0.0f;
  }
  if(mGradientStops[numStops - 1].mOffset < 0.0f)
  {
    mGradientStops[numStops - 1].mOffset = 1.0f;
  }
  for(uint32_t i = 0u; i < numStops - 1;)
  {
    uint32_t j = i + 1;
    for(; j < numStops; ++j)
    {
      if(mGradientStops[j].mOffset >= 0.0f)
      {
        break;
      }
    }
    if(j == i + 1)
    {
      ++i;
      continue;
    }
    const float offsetBegin = mGradientStops[i].mOffset;
    const float offsetEnd   = mGradientStops[j].mOffset;
    for(uint32_t k = i + 1; k < j; ++k)
    {
      mGradientStops[k].mOffset = offsetBegin + (offsetEnd - offsetBegin) * static_cast<float>(k - i) / (j - i);
    }
    i = j;
  }

  std::sort(mGradientStops.Begin(), mGradientStops.End());
}

/**
 * Following the SVG gradient.
 *
 * Not only the spread method decides the texture wrap mode:
 *    PAD-->GL_CLAMP_TO_EDGE; REPEAT-->GL_REPEAT; REFLECT-->GL_MIRROR_REPEAT
 *
 *  If the stops have not covered the whole zero to one range,
 *  the REPEAT spread behaves different from the two others in the lookup texture generation.
 */
Dali::Texture Gradient::GenerateLookupTexture()
{
  if(DALI_UNLIKELY(mGradientStops.Empty()))
  {
    return Dali::Texture();
  }

  NormalizeStops();
  return GenerateLookupTextureFromNormalizedStops();
}

Texture Gradient::GenerateLookupTextureFromNormalizedStops()
{
  uint32_t numStops = static_cast<uint32_t>(mGradientStops.Count());

  // Copy the stops to use pre-multiplied colors during texture generation. Also allow we can use additional stops if we need.
  Vector<float>   offsets;
  Vector<Vector4> preMulipliedColors;
  bool            hasAlpha = false;

  offsets.Resize(numStops);
  preMulipliedColors.Resize(numStops);
  for(uint32_t i = 0u; i < numStops; ++i)
  {
    offsets[i]            = mGradientStops[i].mOffset;
    preMulipliedColors[i] = mGradientStops[i].mStopColor;

    if(!Equals(preMulipliedColors[i].a, 1.0f, Math::MACHINE_EPSILON_1))
    {
      hasAlpha = true;
      preMulipliedColors[i].r *= preMulipliedColors[i].a;
      preMulipliedColors[i].g *= preMulipliedColors[i].a;
      preMulipliedColors[i].b *= preMulipliedColors[i].a;
    }
  }

  /**
   * If the stops have not covered the whole zero to one range,
   * for PAD and REFLECT, use the color of the first stop to fill the range  [0.0, first stop offset)
   *                  and use the color of the last stop to fill the range (last stop offset, 1.0]
   * for REPEAT, mix the two color of the first and last stop to fill the remainder
   */
  if(offsets[0] > 0.f)
  {
    Vector4 firstStopColor(preMulipliedColors[0]); // If spread method is PAD or REFLECT
    if(mSpreadMethod == Ui::Gradient::SpreadMethod::REPEAT)
    {
      Vector4 preMulipliedFirstColor = preMulipliedColors[0];
      Vector4 preMulipliedLastColor  = preMulipliedColors[numStops - 1];

      firstStopColor = (preMulipliedFirstColor * (1.f - offsets[numStops - 1]) +
                        preMulipliedLastColor * offsets[0]) /
                       (offsets[0] + 1.f - offsets[numStops - 1]);
    }

    offsets.Insert(offsets.Begin(), 0.0f);
    preMulipliedColors.Insert(preMulipliedColors.Begin(), firstStopColor);
    numStops++;
  }

  if(offsets[numStops - 1] < 1.f)
  {
    Vector4 lastStopColor(preMulipliedColors[numStops - 1]); // If spread method is PAD or REFLECT
    if(mSpreadMethod == Ui::Gradient::SpreadMethod::REPEAT)
    {
      lastStopColor = preMulipliedColors[0];
    }
    offsets.PushBack(1.0f);
    preMulipliedColors.PushBack(lastStopColor);
    numStops++;
  }

  /**
   * Generate the pixels with the color transit from one stop to next.
   */
  unsigned int resolution = EstimateTextureResolution();

  const Pixel::Format pixelFormat = hasAlpha ? Pixel::RGBA8888 : Pixel::RGB888;
  const uint32_t      bpp         = Pixel::GetBytesPerPixel(pixelFormat);

  unsigned int   bufferSize = resolution * bpp;
  unsigned char* pixels     = new unsigned char[bufferSize];
  PixelData      pixelData  = PixelData::New(pixels, bufferSize, resolution, 1u, 0u, pixelFormat, PixelData::DELETE_ARRAY, true); // The lookup colors are pre-multiplied.

  int   segmentStart = 0;
  int   segmentEnd   = 0;
  int   k            = 0;
  float length       = static_cast<float>(resolution);
  for(unsigned int i = 0; i < numStops - 1u; i++)
  {
    const float offsetEnd = std::min(1.0f, std::max(0.0f, offsets[i + 1]));

    segmentEnd = static_cast<int>(floorf(offsetEnd * length + 0.5f));
    if(segmentEnd == segmentStart)
    {
      continue;
    }
    float segmentWidth = static_cast<float>(segmentEnd - segmentStart);

    Vector4 preMulipliedStartColor = preMulipliedColors[i];
    Vector4 preMulipliedEndColor   = preMulipliedColors[i + 1];

    // A single texel cannot represent both stops. Keep the start color except
    // at the texture boundary, where the final stop must remain addressable.
    const float singleTexelRatio = segmentEnd == static_cast<int>(resolution) ? 1.f : 0.f;
    for(int j = segmentStart; j < segmentEnd; j++)
    {
      float   ratio        = segmentWidth > 1.f ? static_cast<float>(j - segmentStart) / (segmentWidth - 1.f) : singleTexelRatio;
      Vector4 currentColor = preMulipliedStartColor * (1.f - ratio) + preMulipliedEndColor * ratio;
      pixels[k * bpp]      = static_cast<unsigned char>(255.f * Clamp(currentColor.r, 0.f, 1.f));
      pixels[k * bpp + 1]  = static_cast<unsigned char>(255.f * Clamp(currentColor.g, 0.f, 1.f));
      pixels[k * bpp + 2]  = static_cast<unsigned char>(255.f * Clamp(currentColor.b, 0.f, 1.f));
      if(hasAlpha)
      {
        pixels[k * bpp + 3] = static_cast<unsigned char>(255.f * Clamp(currentColor.a, 0.f, 1.f));
      }
      k++;
    }
    segmentStart = segmentEnd;
  }

  Texture texture = Texture::New(TextureType::TEXTURE_2D, pixelFormat, resolution, 1u);
  if(DALI_UNLIKELY(Dali::Integration::IsGpuMemoryProfileEnabled()))
  {
    Dali::Integration::TextureUploadWithContent(texture, pixelData, "gradient", Dali::Integration::TextureContextTypeHint::GRADIENT_TEXTURE);
  }
  else
  {
    texture.Upload(pixelData);
  }

  return texture;
}

unsigned int Gradient::EstimateTextureResolution()
{
  return MAXIMUM_TEXTURE_RESOLUTION;
}

void Gradient::SetStartOffset(float startOffset)
{
  mStartOffset = startOffset;
}

float Gradient::GetStartOffset() const
{
  return mStartOffset;
}

} // namespace Internal

} // namespace Ui

} //namespace DALI_NAMESPACE
