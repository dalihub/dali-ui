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
#include <dali/devel-api/text-abstraction/font-client.h>
#include <dali/integration-api/constraint-integ.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/animation/constraints.h>
#include <dali/public-api/math/math-utils.h>
#include <dali/public-api/object/weak-handle.h>
#include <dali/public-api/rendering/geometry.h>
#include <dali/public-api/rendering/renderer.h>
#include <map>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-foundation/extension-api/view.h>
#include <dali-ui-foundation/integration-api/ui-constraint-tag-ranges.h>
#include <dali-ui-foundation/integration-api/view-depth-index-ranges.h>
#include <dali-ui-foundation/internal/graphics/builtin-shader-extern-gen.h>
#include <dali-ui-foundation/internal/text/color-glyph-helper.h>
#include <dali-ui-foundation/internal/text/final-glyph-index-domain.h>
#include <dali-ui-foundation/internal/text/glyph-metrics-helper.h>
#include <dali-ui-foundation/internal/text/glyph-run.h>
#include <dali-ui-foundation/internal/text/gradient-glyph-classification.h>
#include <dali-ui-foundation/internal/text/rendering/atlas/atlas-glyph-manager.h>
#include <dali-ui-foundation/internal/text/rendering/atlas/atlas-mesh-factory.h>
#include <dali-ui-foundation/internal/text/rendering/atlas/text-atlas-renderer.h>
#include <dali-ui-foundation/internal/text/rendering/styles/strikethrough-helper-functions.h>
#include <dali-ui-foundation/internal/text/rendering/styles/underline-helper-functions.h>
#include <dali-ui-foundation/internal/text/replacement/replacement-run-snapshot.h>
#include <dali-ui-foundation/internal/text/styled-text/gradient-span-data.h>
#include <dali-ui-foundation/internal/text/text-atlas-gradient-state.h>
#include <dali-ui-foundation/internal/text/text-gradient-bounds.h>
#include <dali-ui-foundation/internal/text/text-gradient-helper.h>
#include <dali-ui-foundation/internal/text/text-view.h>
#include <dali-ui-foundation/public-api/views/view-impl.h>

using namespace Dali;
using namespace Dali::Ui;
using namespace Dali::Ui::Text;

using Dali::Integration::ToDaliStringView;

namespace
{
#if defined(DEBUG_ENABLED)
Debug::Filter* gLogFilter = Debug::Filter::New(Debug::NoLogging, true, "LOG_TEXT_RENDERING");
#endif

const float    ZERO(0.0f);
const float    HALF(0.5f);
const float    ONE_AND_A_HALF(1.5f);
const uint32_t DOUBLE_PIXEL_PADDING = 4u; // Padding will be added twice to Atlas
const uint16_t NO_OUTLINE           = 0u;

constexpr const char*     UNIFORM_TEXT_GRADIENT_START_OFFSET_NAME("uTextGradientStartOffset");
static constexpr uint32_t TEXT_ATLAS_GRADIENT_START_OFFSET_CONSTRAINT_TAG(Dali::Ui::Integration::ConstraintTagRanges::UI_CONSTRAINT_TAG_START + 28u);

void GradientOffsetConstraint(float& current, const PropertyInputContainer& inputs)
{
  if(inputs.Count() > 0u)
  {
    current = inputs[0]->GetFloat();
  }
}

} // namespace

struct AtlasRenderer::Impl
{
  enum Style
  {
    STYLE_NORMAL,
    STYLE_DROP_SHADOW
  };

  ~Impl()
  {
    ClearGradientAnimBinding();
  }

  struct MeshRecord
  {
    MeshRecord()
    : mAtlasId(0u)
    {
    }

    uint32_t                         mAtlasId;
    AtlasManager::Mesh2D             mMesh;
    Vector<float>                    mGradientFlags;
    bool                             mHasGradientFill{false};
    Internal::GradientSpanPaintIndex mGradientSpanPaintIndex{0u};
  };

  struct GradientSpanAtlasResource
  {
    Internal::Gradient::Style style;
    Texture                   lookupTexture;
    Sampler                   lookupSampler;
    Vector4                   bounds{0.0f, 0.0f, 1.0f, 1.0f};
    GradientSpan::BoundsMode  boundsMode{GradientSpan::BoundsMode::SPAN_BOUND};
    bool                      initialized{false};

    void SetStyle(const Internal::Gradient::Style& newStyle)
    {
      if(initialized && Internal::Gradient::EqualStyle(style, newStyle))
      {
        return;
      }

      initialized   = true;
      style         = newStyle;
      lookupTexture = Internal::Gradient::CreateLookupTexture(style);
      lookupSampler = Sampler();
      if(lookupTexture)
      {
        lookupSampler = Sampler::New();
        lookupSampler.SetFilterMode(FilterMode::LINEAR, FilterMode::LINEAR);
        lookupSampler.SetWrapMode(Internal::Gradient::GetWrapMode(style.spreadMethod), WrapMode::CLAMP_TO_EDGE);
      }
    }

    bool IsEnabled() const
    {
      return Internal::Gradient::IsRenderable(style) && lookupTexture && lookupSampler;
    }
  };

  struct GradientSpanRendererBinding
  {
    Dali::Renderer                   renderer;
    Internal::GradientSpanPaintIndex paintIndex{0u};
  };

  struct PixelBounds
  {
    float minX{0.0f};
    float minY{0.0f};
    float maxX{0.0f};
    float maxY{0.0f};
    bool  valid{false};

    void Add(float left, float top, float right, float bottom)
    {
      if(right <= left || bottom <= top)
      {
        return;
      }
      if(!valid)
      {
        minX  = left;
        minY  = top;
        maxX  = right;
        maxY  = bottom;
        valid = true;
        return;
      }
      minX = std::min(minX, left);
      minY = std::min(minY, top);
      maxX = std::max(maxX, right);
      maxY = std::max(maxY, bottom);
    }
  };

  /**
   * brief Struct used to generate the underline/striketthrough mesh.
   * There is one Extent per line of text.
   */
  struct Extent
  {
    Extent()
    : mMeshRecordIndex(0u),
      mBaseLine(0.0f),
      mLeft(0.0f),
      mRight(0.0f),
      mLineChunkId(0u),
      mLinePosition(0.0f),
      mLineThickness(0.0f)
    {
    }

    uint32_t mMeshRecordIndex;
    float    mBaseLine;
    float    mLeft;
    float    mRight;
    uint32_t mLineChunkId;
    float    mLinePosition;
    float    mLineThickness;
  };

  struct MaxBlockSize
  {
    MaxBlockSize()
    : mFontId(0),
      mNeededBlockWidth(0),
      mNeededBlockHeight(0)
    {
    }

    FontId   mFontId;
    uint32_t mNeededBlockWidth;
    uint32_t mNeededBlockHeight;
  };

  struct CheckEntry
  {
    CheckEntry()
    : mFontId(0),
      mIndex(0)
    {
    }

    FontId           mFontId;
    Text::GlyphIndex mIndex;
  };

  struct TextCacheEntry
  {
    TextCacheEntry()
    : mFontId{0u},
      mIndex{0u},
      mImageId{0u},
      mOutlineWidth{0u},
      isItalic{false},
      isBold{false}
    {
    }

    FontId           mFontId;
    Text::GlyphIndex mIndex;
    uint32_t         mImageId;
    uint16_t         mOutlineWidth;
    bool             isItalic : 1;
    bool             isBold : 1;
  };

  Impl()
  {
    mGlyphManager = AtlasGlyphManager::Get();
    mFontClient   = TextAbstraction::FontClient::Get();

    mQuadVertexFormat["aPosition"]         = Property::VECTOR2;
    mQuadVertexFormat["aTexCoord"]         = Property::VECTOR2;
    mQuadVertexFormat["aColor"]            = Property::VECTOR4;
    mGradientVertexFormat["aGradientFill"] = Property::FLOAT;
  }

  void CacheGlyph(const GlyphInfo& glyph, FontId lastFontId, const AtlasGlyphManager::GlyphStyle& style,
                  AtlasManager::AtlasSlot& slot)
  {
    const Size& defaultTextAtlasSize =
      mFontClient.GetDefaultTextAtlasSize(); // Retrieve default size of text-atlas-block from font-client.
    const Size& maximumTextAtlasSize =
      mFontClient.GetMaximumTextAtlasSize(); // Retrieve maximum size of text-atlas-block from font-client.

    const bool glyphNotCached = !mGlyphManager.IsCached(
      glyph.fontId, glyph.index, style, slot); // Check FontGlyphRecord vector for entry with glyph index and fontId

    DALI_LOG_INFO(gLogFilter, Debug::Verbose, "AddGlyphs fontID[%u] glyphIndex[%u] [%s]\n", glyph.fontId, glyph.index,
                  (glyphNotCached) ? "not cached" : "cached");

    if(glyphNotCached)
    {
      MaxBlockSize& blockSize = mBlockSizes[0u];

      if(lastFontId != glyph.fontId)
      {
        uint32_t index = 0u;
        // Looks through all stored block sizes until finds the one which mataches required glyph font it.  Ensures new
        // atlas block size will match existing for same font id. CalculateBlocksSize() above ensures a block size entry
        // exists.
        for(std::vector<MaxBlockSize>::const_iterator it = mBlockSizes.begin(), endIt = mBlockSizes.end(); it != endIt;
            ++it, ++index)
        {
          const MaxBlockSize& blockSizeEntry = *it;
          if(blockSizeEntry.mFontId == glyph.fontId)
          {
            blockSize = mBlockSizes[index];
          }
        }
      }

      // Create a new image for the glyph
      PixelData bitmap;

      // Whether the glyph is an outline.
      const bool isOutline = 0u != style.outline;

      // Whether the current glyph is a color one.
      const bool isColorGlyph =
        Dali::Ui::Text::Internal::IsRenderableColorGlyph(mFontClient, glyph.fontId, glyph.index);

      if(!isOutline || (isOutline && !isColorGlyph))
      {
        // Retrieve the emoji's bitmap.
        TextAbstraction::GlyphBufferData glyphBufferData;
        glyphBufferData.width  = isColorGlyph ? static_cast<uint32_t>(glyph.width) : 0; // Desired width and height.
        glyphBufferData.height = isColorGlyph ? static_cast<uint32_t>(glyph.height) : 0;

        mFontClient.CreateBitmap(glyph.fontId, glyph.index, glyph.isItalicRequired, glyph.isBoldRequired,
                                 glyphBufferData, style.outline);

        uint32_t glyphBufferSize =
          glyphBufferData.width * glyphBufferData.height * Pixel::GetBytesPerPixel(glyphBufferData.format);
        // If glyph buffer data don't have ownership, Or if we need to decompress, create new memory and replace
        // ownership.
        if(!glyphBufferData.isBufferOwned ||
           glyphBufferData.compressionType != TextAbstraction::GlyphBufferData::CompressionType::NO_COMPRESSION)
        {
          uint8_t* newBuffer = (uint8_t*)malloc(glyphBufferSize);
          if(DALI_LIKELY(newBuffer != nullptr))
          {
            TextAbstraction::GlyphBufferData::Decompress(glyphBufferData, newBuffer);
            if(glyphBufferData.isBufferOwned)
            {
              // Release previous buffer
              free(glyphBufferData.buffer);
            }
            glyphBufferData.isBufferOwned   = true;
            glyphBufferData.buffer          = newBuffer;
            glyphBufferData.compressionType = TextAbstraction::GlyphBufferData::CompressionType::NO_COMPRESSION;
          }
        }

        // Create the pixel data.
        bitmap = PixelData::New(glyphBufferData.buffer, glyphBufferSize, glyphBufferData.width, glyphBufferData.height,
                                glyphBufferData.format, PixelData::FREE);

        // Change buffer ownership.
        glyphBufferData.isBufferOwned = false;

        if(bitmap)
        {
          // Ensure that the next image will fit into the current block size
          if(bitmap.GetWidth() > blockSize.mNeededBlockWidth)
          {
            blockSize.mNeededBlockWidth = bitmap.GetWidth();
          }

          if(bitmap.GetHeight() > blockSize.mNeededBlockHeight)
          {
            blockSize.mNeededBlockHeight = bitmap.GetHeight();
          }

          // If CheckAtlas in AtlasManager::Add can't fit the bitmap in the current atlas it will create a new atlas

          // Setting the block size and size of new atlas does not mean a new one will be created. An existing atlas may
          // still surffice.
          uint32_t default_width  = static_cast<uint32_t>(defaultTextAtlasSize.width);
          uint32_t default_height = static_cast<uint32_t>(defaultTextAtlasSize.height);

          while((blockSize.mNeededBlockWidth >= (default_width - (DOUBLE_PIXEL_PADDING + 1u)) ||
                 blockSize.mNeededBlockHeight >= (default_height - (DOUBLE_PIXEL_PADDING + 1u))) &&
                (default_width < maximumTextAtlasSize.width && default_height < maximumTextAtlasSize.height))
          {
            default_width <<= 1u;
            default_height <<= 1u;
          }
          mGlyphManager.SetNewAtlasSize(default_width, default_height, blockSize.mNeededBlockWidth,
                                        blockSize.mNeededBlockHeight);

          // Locate a new slot for our glyph
          mGlyphManager.Add(glyph, style, bitmap, slot); // slot will be 0 is glyph not added
        }
      }
    }
    else
    {
      // We have 2+ copies of the same glyph
      mGlyphManager.AdjustReferenceCount(glyph.fontId, slot.mImageId, 1); // increment
    }
  }

  void PrepareGradientSpanResources(const Internal::GradientSpanModelData* data,
                                    const Vector<Vector2>&                 positions,
                                    const Vector<GlyphInfo>&               glyphs,
                                    const GlyphIndex*                      finalStyleSourceIndices,
                                    const Vector2&                         layoutSize,
                                    const Vector2&                         controlSize,
                                    const LineRun*                         lines,
                                    Length                                 numberOfLines,
                                    float                                  minLineOffset)
  {
    if(data == nullptr || data->paints.Empty() || data->glyphPaintIndices.Empty() ||
       layoutSize.width < Math::MACHINE_EPSILON_1000 || layoutSize.height < Math::MACHINE_EPSILON_1000)
    {
      mGradientSpanResources.clear();
      return;
    }

    mGradientSpanResources.resize(data->paints.Count());
    std::vector<PixelBounds> spanBounds(data->paints.Count());

    const uint32_t glyphCount = static_cast<uint32_t>(std::min(positions.Count(), glyphs.Count()));
    for(uint32_t finalGlyphIndex = 0u; finalGlyphIndex < glyphCount; ++finalGlyphIndex)
    {
      const GlyphInfo& glyph = glyphs[finalGlyphIndex];
      if(Text::IsSyntheticReplacementGlyph(glyph) || glyph.width <= 0.0f || glyph.height <= 0.0f)
      {
        continue;
      }

      const Vector2& position = positions[finalGlyphIndex];
      const float    rawLeft  = position.x - minLineOffset;
      const float    rawTop   = position.y;
      const float    left     = std::max(0.0f, rawLeft);
      const float    top      = std::max(0.0f, rawTop);
      const float    right    = std::min(layoutSize.width, rawLeft + glyph.width);
      const float    bottom   = std::min(layoutSize.height, rawTop + glyph.height);

      const GlyphIndex styleGlyphIndex = ResolveFinalStyleSourceGlyph(finalStyleSourceIndices, finalGlyphIndex);
      if(styleGlyphIndex >= data->glyphPaintIndices.Count())
      {
        continue;
      }
      const Internal::GradientSpanPaintIndex paintIndex = data->glyphPaintIndices[styleGlyphIndex];
      if(paintIndex > 0u && paintIndex <= spanBounds.size())
      {
        spanBounds[paintIndex - 1u].Add(left, top, right, bottom);
      }
    }

    const auto ToNormalizedBounds = [&layoutSize](const PixelBounds& pixels)
    {
      if(!pixels.valid)
      {
        return Vector4(0.0f, 0.0f, 1.0f, 1.0f);
      }
      return Vector4(pixels.minX / layoutSize.width,
                     pixels.minY / layoutSize.height,
                     std::max(pixels.maxX - pixels.minX, Math::MACHINE_EPSILON_1000) / layoutSize.width,
                     std::max(pixels.maxY - pixels.minY, Math::MACHINE_EPSILON_1000) / layoutSize.height);
    };

    const Vector4 normalizedContentBounds = Internal::CalculateAtlasGradientContentBounds(
      layoutSize, lines, numberOfLines, minLineOffset);
    const Vector4 normalizedViewBounds(
      0.0f,
      0.0f,
      std::max(controlSize.width, Math::MACHINE_EPSILON_1000) / layoutSize.width,
      std::max(controlSize.height, Math::MACHINE_EPSILON_1000) / layoutSize.height);

    for(uint32_t index = 0u; index < data->paints.Count(); ++index)
    {
      GradientSpanAtlasResource&         destination = mGradientSpanResources[index];
      const Internal::GradientSpanPaint& source      = data->paints[index];
      if(!spanBounds[index].valid)
      {
        destination = {};
        continue;
      }
      destination.SetStyle(source.style);
      destination.boundsMode = source.boundsMode;
      switch(source.boundsMode)
      {
        case GradientSpan::BoundsMode::VIEW_BOUND:
        {
          destination.bounds = normalizedViewBounds;
          break;
        }
        case GradientSpan::BoundsMode::CONTENT_BOUND:
        {
          destination.bounds = normalizedContentBounds;
          break;
        }
        case GradientSpan::BoundsMode::SPAN_BOUND:
        default:
        {
          destination.bounds = ToNormalizedBounds(spanBounds[index]);
          break;
        }
      }
    }
  }

  void GenerateMesh(const GlyphInfo& glyph, const Vector2& position, const Vector4& color, uint16_t outline,
                    AtlasManager::AtlasSlot& slot, std::vector<MeshRecord>& meshContainer,
                    Vector<TextCacheEntry>& newTextCache, bool isGlyphCached, float fontMetricsAscender,
                    bool underlineEnabled, uint32_t underlineChunkId, float underlinePosition, float underlineThickness,
                    Vector<Extent>& underlineExtents, bool strikethroughEnabled, uint32_t strikethroughChunkId,
                    float strikethroughThickness, Vector<Extent>& strikethroughExtents,
                    bool usesGradientFill, Internal::GradientSpanPaintIndex gradientSpanPaintIndex)
  {
    // Generate mesh data for this quad, plugging in our supplied position
    AtlasManager::Mesh2D newMesh;
    mGlyphManager.GenerateMeshData(slot.mImageId, position, newMesh);

    if(!isGlyphCached)
    {
      TextCacheEntry textCacheEntry;
      textCacheEntry.mFontId       = glyph.fontId;
      textCacheEntry.mImageId      = slot.mImageId;
      textCacheEntry.mIndex        = glyph.index;
      textCacheEntry.mOutlineWidth = outline;
      textCacheEntry.isItalic      = glyph.isItalicRequired;
      textCacheEntry.isBold        = glyph.isBoldRequired;

      newTextCache.PushBack(textCacheEntry);
    }

    AtlasManager::Vertex2D* verticesBuffer = newMesh.mVertices.Begin();

    for(uint32_t index = 0u, size = static_cast<uint32_t>(newMesh.mVertices.Count()); index < size; ++index)
    {
      AtlasManager::Vertex2D& vertex = *(verticesBuffer + index);

      // Set the color of the vertex.
      vertex.mColor = color;
    }

    // Since Free Type font doesn't contain the strikethrough-position property,
    // strikethrough position will be calculated by moving the underline position upwards by half the value of the line
    // height.
    const float baseLine              = position.y + glyph.yBearing;
    const float strikethroughPosition = (baseLine + underlinePosition) - (fontMetricsAscender * HALF);

    StitchTextMesh(slot, meshContainer, newMesh, baseLine, underlineEnabled, underlineChunkId, underlinePosition,
                   underlineThickness, underlineExtents, strikethroughEnabled, strikethroughChunkId,
                   strikethroughPosition, strikethroughThickness, strikethroughExtents, usesGradientFill,
                   gradientSpanPaintIndex);
  }

  void CreateActors(const std::vector<MeshRecord>& meshContainer, const Size& textSize, const Vector4& color,
                    const Vector4& shadowColor, const Vector2& shadowOffset, Actor textControl,
                    Property::Index animatablePropertyIndex, bool drawShadow, bool allowGradient, int depth)
  {
    if(!mActor)
    {
      // Create a container actor to act as a common parent for text and shadow, to avoid color inheritence issues.
      mActor = Actor::New();
      mActor.SetProperty(Actor::Property::PARENT_ORIGIN, ParentOrigin::TOP_LEFT);
      mActor.SetProperty(Actor::Property::PIVOT, Pivot::TOP_LEFT);
      mActor.SetProperty(Actor::Property::SIZE, textSize);
      mActor.SetProperty(Actor::Property::COLOR_MODE, USE_OWN_MULTIPLY_PARENT_COLOR);
    }

    for(std::vector<MeshRecord>::const_iterator it = meshContainer.begin(), endIt = meshContainer.end(); it != endIt;
        ++it)
    {
      const MeshRecord& meshRecord = *it;

      Actor actor = CreateMeshActor(textControl, animatablePropertyIndex, color, meshRecord, textSize, STYLE_NORMAL,
                                    allowGradient, depth);

      // Whether the actor has renderers.
      const bool hasRenderer = actor.GetRendererCount() > 0u;

      // Create an effect if necessary
      if(hasRenderer && drawShadow)
      {
        // Change the color of the vertices.
        for(Vector<AtlasManager::Vertex2D>::Iterator vIt    = meshRecord.mMesh.mVertices.Begin(),
                                                     vEndIt = meshRecord.mMesh.mVertices.End();
            vIt != vEndIt; ++vIt)
        {
          AtlasManager::Vertex2D& vertex = *vIt;

          vertex.mColor = shadowColor;
        }

        Actor shadowActor =
          CreateMeshActor(textControl, animatablePropertyIndex, color, meshRecord, textSize, STYLE_DROP_SHADOW, false, depth);
#if defined(DEBUG_ENABLED)
        shadowActor.SetProperty(Dali::Actor::Property::NAME, "Text Shadow renderable actor");
#endif
        // Offset shadow in x and y
        shadowActor.RegisterProperty("uOffset", shadowOffset);
        Dali::Renderer renderer(shadowActor.GetRendererAt(0));
        int            depthIndex = renderer.GetProperty<int>(Dali::Renderer::Property::DEPTH_INDEX);
        renderer.SetProperty(Dali::Renderer::Property::DEPTH_INDEX, depthIndex - 1);
        mActor.Add(shadowActor);
      }

      if(hasRenderer)
      {
        mActor.Add(actor);
      }
    }
  }

  /**
   * @brief Builds atlas geometry for the View output and its authored styles.
   * @param[in] view View supplying style-source mappings and rendering properties.
   * @param[in] textControl Control owning the render actors.
   * @param[in] animatablePropertyIndex Control color property used by rendering constraints.
   * @param[in] positions Positions in the same output glyph domain as glyphs.
   * @param[in] glyphs Complete rendered glyph sequence.
   * @param[in] defaultColor Fallback text color.
   * @param[in] colorsBuffer Model-owned palette.
   * @param[in] colorIndicesBuffer Color indices for authored glyph styling.
   * @param[in] depth Render depth.
   * @param[in] minLineOffset Minimum alignment offset of the complete layout.
   */
  void AddGlyphs(Text::ViewInterface& view, Actor textControl, Property::Index animatablePropertyIndex,
                 const Vector<Vector2>& positions, const Vector<GlyphInfo>& glyphs, const Vector4& defaultColor,
                 const Vector4* const colorsBuffer, const ColorIndex* const colorIndicesBuffer, int depth,
                 float minLineOffset)
  {
    AtlasManager::AtlasSlot slot;
    slot.mImageId = 0u;
    slot.mAtlasId = 0u;

    AtlasManager::AtlasSlot slotOutline;
    slotOutline.mImageId = 0u;
    slotOutline.mAtlasId = 0u;

    std::vector<MeshRecord> meshContainer;
    std::vector<MeshRecord> meshContainerOutline;
    Vector<Extent>          underlineExtents;
    Vector<Extent>          strikethroughExtents;

    const Vector2&   textSize(view.GetLayoutSize());
    const Vector2    halfTextSize(textSize * 0.5f);
    const Vector2&   shadowOffset(view.GetShadowOffset());
    const Vector4&   shadowColor(view.GetShadowColor());
    const bool       shadowEnabled    = view.IsShadowEnabled();
    const bool       underlineEnabled = view.IsUnderlineEnabled();
    const uint16_t   outlineWidth     = view.GetOutlineWidth();
    const Vector4&   outlineColor(view.GetOutlineColor());
    const Vector2&   outlineOffset(view.GetOutlineOffset());
    const bool       isOutline            = view.IsOutlineEnabled();
    const GlyphInfo* hyphens              = view.GetHyphens();
    const Length*    hyphenIndices        = view.GetHyphenIndices();
    const Length     hyphensCount         = view.GetHyphensCount();
    const bool       strikethroughEnabled = view.IsStrikethroughEnabled();
    const float      characterSpacing(view.GetCharacterSpacing());

    const bool useDefaultColor = (NULL == colorsBuffer);

    // Get a handle of the font client. Used to retrieve the bitmaps of the glyphs.
    TextAbstraction::FontClient fontClient = TextAbstraction::FontClient::Get();

    // Get the underline runs.
    const Length               numberOfUnderlineRuns = view.GetNumberOfUnderlineRuns();
    Vector<UnderlinedGlyphRun> underlineRuns;
    underlineRuns.Resize(numberOfUnderlineRuns);
    view.GetUnderlineRuns(underlineRuns.Begin(), 0u, numberOfUnderlineRuns);

    // Aggregate underline-style-properties from view
    const UnderlineStyleProperties viewUnderlineProperties{view.GetUnderlineType(),
                                                           view.GetUnderlineColor(),
                                                           view.GetUnderlineHeight(),
                                                           view.GetDashedUnderlineGap(),
                                                           view.GetDashedUnderlineWidth(),
                                                           true,
                                                           true,
                                                           true,
                                                           true,
                                                           true};

    float maxUnderlineHeight = viewUnderlineProperties.height;

    // Get the strikethrough runs.
    const Length                  numberOfStrikethroughRuns = view.GetNumberOfStrikethroughRuns();
    Vector<StrikethroughGlyphRun> strikethroughRuns;
    strikethroughRuns.Resize(numberOfStrikethroughRuns);
    view.GetStrikethroughRuns(strikethroughRuns.Begin(), 0u, numberOfStrikethroughRuns);

    const StrikethroughStyleProperties viewStrikethroughProperties{view.GetStrikethroughColor(),
                                                                   view.GetStrikethroughHeight(), true, true};

    float maxStrikethroughHeight = viewStrikethroughProperties.height;

    FontId lastFontId                  = 0;
    Style  style                       = STYLE_NORMAL;
    float  currentUnderlinePosition    = ZERO;
    float  currentFontMetricsAscender  = ZERO;
    bool   thereAreUnderlinedGlyphs    = false;
    bool   thereAreStrikethroughGlyphs = false;

    if(shadowEnabled)
    {
      style = STYLE_DROP_SHADOW;
    }

    CalculateBlocksSize(glyphs);

    // Avoid emptying mTextCache (& removing references) until after incremented references for the new text
    Vector<TextCacheEntry>                 newTextCache;
    const GlyphInfo* const                 glyphsBuffer    = glyphs.Begin();
    const Vector2* const                   positionsBuffer = positions.Begin();
    const Vector2                          lineOffsetPosition(minLineOffset, 0.f);
    uint32_t                               hyphenIndex             = 0;
    const GlyphIndex* const                finalStyleSourceIndices = view.GetFinalGlyphStyleSourceIndices();
    const Internal::GradientSpanModelData* gradientSpanData        = view.GetGradientSpanModelData();
    if(mGradientState.IsEnabled() || gradientSpanData)
    {
      Ui::View owner   = Ui::View::DownCast(textControl);
      mGradientUiScale = owner ? Ui::Extension::View::GetEffectiveLayoutScale(Ui::GetImpl(owner)) : 1.0f;
    }
    PrepareGradientSpanResources(gradientSpanData,
                                 positions,
                                 glyphs,
                                 finalStyleSourceIndices,
                                 textSize,
                                 view.GetControlSize(),
                                 view.GetLines(),
                                 view.GetNumberOfLines(),
                                 minLineOffset);

    // For septated underlined chunks. (this is for Markup case)
    uint32_t underlineChunkId = 0u;    // give id for each chunk.
    bool     isPreUnderlined  = false; // status of underlined for previous glyph.
    std::map<uint32_t, UnderlineStyleProperties>
      mapUnderlineChunkIdWithProperties;                                       // mapping underlineChunkId with UnderlineStyleProperties to get properties
                                                                               // of underlined chunk
    UnderlineStyleProperties preUnderlineProperties = viewUnderlineProperties; // the previous UnderlineStyleProperties

    // For septated strikethrough chunks. (this is for Markup case)
    uint32_t strikethroughChunkId = 0u;    // give id for each chunk.
    bool     isPreStrikethrough   = false; // status of strikethrough for previous glyph.
    std::map<uint32_t, StrikethroughStyleProperties>
      mapStrikethroughChunkIdWithProperties; // mapping strikethroughChunkId with StrikethroughStyleProperties to get
                                             // properties of strikethrough chunk
    StrikethroughStyleProperties preStrikethroughProperties =
      viewStrikethroughProperties; // the previous StrikethroughStyleProperties

    const Character*              textBuffer                = view.GetTextBuffer();
    float                         calculatedAdvance         = 0.f;
    const Vector<CharacterIndex>& glyphToCharacterMap       = view.GetGlyphsToCharacters();
    const CharacterIndex*         glyphToCharacterMapBuffer = glyphToCharacterMap.Begin();

    // To keep the last fontMetrics of lastDecorativeLinesFontId
    FontId      lastDecorativeLinesFontId = 0; // DecorativeLines like Undeline and Strikethrough
    FontMetrics lastDecorativeLinesFontMetrics;
    fontClient.GetFontMetrics(lastDecorativeLinesFontId, lastDecorativeLinesFontMetrics);

    // Iteration on glyphs
    for(uint32_t i = 0, glyphSize = static_cast<uint32_t>(glyphs.Size()); i < glyphSize; ++i)
    {
      // AddGlyphs receives the complete final sequence, so i is already in the
      // final glyph domain used by the style-source map.
      const GlyphIndex styleGlyphIndex = ResolveFinalStyleSourceGlyph(finalStyleSourceIndices, i);
      GlyphInfo        glyph;
      bool             addHyphen =
        ((hyphenIndex < hyphensCount) && hyphenIndices && (i == hyphenIndices[hyphenIndex]));
      // TODO : Shouldn't we have to control here when i == 0 cases?
      if(addHyphen && hyphens && i > 0u)
      {
        glyph = hyphens[hyphenIndex];
        i--;
      }
      else
      {
        glyph = *(glyphsBuffer + i);
      }

      // Synthetic replacement glyphs are layout-only. ImageVisual renders the
      // reserved box, so atlas/font/style work must be skipped completely.
      if(Text::IsSyntheticReplacementGlyph(glyph))
      {
        if(addHyphen)
        {
          hyphenIndex++;
        }
        continue;
      }

      Vector<UnderlinedGlyphRun>::ConstIterator currentUnderlinedGlyphRunIt = underlineRuns.End();
      const bool                                isGlyphUnderlined =
        underlineEnabled || IsGlyphUnderlined(styleGlyphIndex, underlineRuns, currentUnderlinedGlyphRunIt);
      const UnderlineStyleProperties currentUnderlineProperties = GetCurrentUnderlineProperties(
        styleGlyphIndex, isGlyphUnderlined, underlineRuns, currentUnderlinedGlyphRunIt, viewUnderlineProperties);
      float currentUnderlineHeight = currentUnderlineProperties.height;
      thereAreUnderlinedGlyphs     = thereAreUnderlinedGlyphs || isGlyphUnderlined;

      Vector<StrikethroughGlyphRun>::ConstIterator currentStrikethroughGlyphRunIt = strikethroughRuns.End();
      const bool                                   isGlyphStrikethrough =
        strikethroughEnabled || IsGlyphStrikethrough(styleGlyphIndex, strikethroughRuns, currentStrikethroughGlyphRunIt);
      const StrikethroughStyleProperties currentStrikethroughProperties = GetCurrentStrikethroughProperties(
        styleGlyphIndex, isGlyphStrikethrough, strikethroughRuns, currentStrikethroughGlyphRunIt, viewStrikethroughProperties);
      float currentStrikethroughHeight = currentStrikethroughProperties.height;
      thereAreStrikethroughGlyphs      = thereAreStrikethroughGlyphs || isGlyphStrikethrough;

      // No operation for white space
      if(!Dali::EqualsZero(glyph.width) && !Dali::EqualsZero(glyph.height))
      {
        // Check and update decorative-lines informations
        if(isGlyphUnderlined || isGlyphStrikethrough)
        {
          bool isDecorativeLinesFontIdUpdated = false;
          // Are we still using the same fontId as previous
          if(glyph.fontId != lastDecorativeLinesFontId)
          {
            // We need to fetch fresh font metrics
            lastDecorativeLinesFontId      = glyph.fontId;
            isDecorativeLinesFontIdUpdated = true;
            fontClient.GetFontMetrics(lastDecorativeLinesFontId, lastDecorativeLinesFontMetrics);

            if(isGlyphStrikethrough || isGlyphUnderlined)
            {
              // The currentUnderlinePosition will be used for both Underline and/or Strikethrough
              currentUnderlinePosition   = FetchUnderlinePositionFromFontMetrics(lastDecorativeLinesFontMetrics);
              currentFontMetricsAscender = lastDecorativeLinesFontMetrics.ascender;
            }
          }

          if(isGlyphUnderlined &&
             (isDecorativeLinesFontIdUpdated || !(currentUnderlineProperties.IsHeightEqualTo(preUnderlineProperties))))
          {
            // If the Underline Height is changed then we need to recalculate height.
            if(!(currentUnderlineProperties.IsHeightEqualTo(preUnderlineProperties)))
            {
              maxUnderlineHeight = currentUnderlineHeight;
            }

            CalcualteUnderlineHeight(lastDecorativeLinesFontMetrics, currentUnderlineHeight, maxUnderlineHeight);
          }

          if(isGlyphStrikethrough && (isDecorativeLinesFontIdUpdated ||
                                      !(currentStrikethroughProperties.IsHeightEqualTo(preStrikethroughProperties))))
          {
            // If the Strikethrough Height is changed then we need to recalculate height.
            if(!(currentStrikethroughProperties.IsHeightEqualTo(preStrikethroughProperties)))
            {
              maxStrikethroughHeight = currentStrikethroughHeight;
            }

            CalcualteStrikethroughHeight(currentStrikethroughHeight, maxStrikethroughHeight);
          }
        } // decorative-lines

        AtlasGlyphManager::GlyphStyle glyphStyle;
        glyphStyle.isItalic = glyph.isItalicRequired;
        glyphStyle.isBold   = glyph.isBoldRequired;

        // Retrieves and caches the glyph's bitmap.
        CacheGlyph(glyph, lastFontId, glyphStyle, slot);

        // Retrieves and caches the outline glyph's bitmap.
        if(isOutline)
        {
          glyphStyle.outline = outlineWidth;
          CacheGlyph(glyph, lastFontId, glyphStyle, slotOutline);
        }

        // Move the origin (0,0) of the mesh to the center of the actor
        Vector2 position = *(positionsBuffer + i);

        if(addHyphen)
        {
          GlyphInfo tempInfo = *(glyphsBuffer + i);
          calculatedAdvance  = GetCalculatedAdvance(*(textBuffer + (*(glyphToCharacterMapBuffer + i))), characterSpacing,
                                                    tempInfo.advance);
          position.x         = position.x + calculatedAdvance - tempInfo.xBearing + glyph.xBearing;
          position.y += tempInfo.yBearing - glyph.yBearing;
        }

        position = Vector2(roundf(position.x), position.y) - halfTextSize -
                   lineOffsetPosition; // roundf() avoids pixel alignment issues.

        if(0u != slot.mImageId) // invalid slot id, glyph has failed to be added to atlas
        {
          Vector2 positionPlusOutlineOffset = position + outlineOffset;
          if(isOutline)
          {
            // Add an offset to the text.
            const float outlineWidthOffset = static_cast<float>(outlineWidth);
            positionPlusOutlineOffset += Vector2(outlineWidthOffset, outlineWidthOffset);
          }

          // Get the color of the character.
          const ColorIndex colorIndex = useDefaultColor ? 0u : *(colorIndicesBuffer + i);
          const Vector4&   color =
            (useDefaultColor || (0u == colorIndex)) ? defaultColor : *(colorsBuffer + colorIndex - 1u);
          const bool supportsGradientFill =
            Internal::ClassifyGradientGlyph(mFontClient, glyph, colorIndicesBuffer, i).usesGradientFill;
          Internal::GradientSpanPaintIndex gradientSpanPaintIndex = 0u;
          if(supportsGradientFill && gradientSpanData != nullptr &&
             styleGlyphIndex < gradientSpanData->glyphPaintIndices.Count())
          {
            const Internal::GradientSpanPaintIndex candidate =
              gradientSpanData->glyphPaintIndices[styleGlyphIndex];
            if(candidate > 0u && candidate <= mGradientSpanResources.size() &&
               mGradientSpanResources[candidate - 1u].IsEnabled())
            {
              gradientSpanPaintIndex = candidate;
            }
          }
          const bool usesGradientFill = supportsGradientFill &&
                                        (gradientSpanPaintIndex > 0u || mGradientState.IsEnabled());

          // The new underlined chunk. Add new id if they are not consecutive indices (this is for Markup case)
          //  Examples: "Hello <u>World</u> Hello <u>World</u>", "<u>World</u> Hello <u>World</u>", "<u>   World</u>
          //  Hello <u>World</u>"
          if((!isPreUnderlined && isGlyphUnderlined) ||
             (isGlyphUnderlined && (preUnderlineProperties != currentUnderlineProperties)))
          {
            underlineChunkId++;
            mapUnderlineChunkIdWithProperties.insert(
              std::pair<uint32_t, UnderlineStyleProperties>(underlineChunkId, currentUnderlineProperties));
            if(currentUnderlineProperties.height < 1.0f)
            {
              maxUnderlineHeight = 1.0f;
            }
          }

          // Keep status of underlined for previous glyph to check consecutive indices
          isPreUnderlined        = isGlyphUnderlined;
          preUnderlineProperties = currentUnderlineProperties;

          // The new strikethrough chunk. Add new id if they are not consecutive indices (this is for Markup case)
          //  Examples: "Hello <s>World</s> Hello <s>World</s>", "<s>World</s> Hello <s>World</s>", "<s>   World</s>
          //  Hello <s>World</s>"
          if((!isPreStrikethrough && isGlyphStrikethrough) ||
             (isGlyphStrikethrough && (preStrikethroughProperties != currentStrikethroughProperties)))
          {
            strikethroughChunkId++;
            mapStrikethroughChunkIdWithProperties.insert(std::pair<uint32_t, StrikethroughStyleProperties>(
              strikethroughChunkId, currentStrikethroughProperties));
            if(currentStrikethroughProperties.height < 1.0f)
            {
              maxStrikethroughHeight = 1.0f;
            }
          }

          // Keep status of Strikethrough for previous glyph to check consecutive indices
          isPreStrikethrough         = isGlyphStrikethrough;
          preStrikethroughProperties = currentStrikethroughProperties;

          GenerateMesh(glyph, positionPlusOutlineOffset, color, NO_OUTLINE, slot, meshContainer, newTextCache, false,
                       currentFontMetricsAscender, isGlyphUnderlined, underlineChunkId, currentUnderlinePosition,
                       maxUnderlineHeight, underlineExtents, isGlyphStrikethrough, strikethroughChunkId,
                       maxStrikethroughHeight, strikethroughExtents, usesGradientFill, gradientSpanPaintIndex);

          lastFontId = glyph.fontId; // Prevents searching for existing blocksizes when string of the same fontId.
        }

        if(isOutline && (0u != slotOutline.mImageId)) // invalid slot id, glyph has failed to be added to atlas
        {
          GenerateMesh(glyph, position, outlineColor, outlineWidth, slotOutline, meshContainerOutline, newTextCache,
                       false, currentFontMetricsAscender, false, 0u, currentUnderlinePosition, maxUnderlineHeight,
                       underlineExtents, false, 0u, maxStrikethroughHeight, strikethroughExtents, false, 0u);
        }
      }

      if(addHyphen)
      {
        hyphenIndex++;
      }
    } // glyphs

    // Now remove references for the old text
    RemoveText();
    mTextCache.Swap(newTextCache);

    if(thereAreUnderlinedGlyphs)
    {
      // Check to see if any of the text needs an underline
      GenerateUnderlines(meshContainer, underlineExtents, viewUnderlineProperties, mapUnderlineChunkIdWithProperties);
    }

    if(thereAreStrikethroughGlyphs)
    {
      // Check to see if any of the text needs a strikethrough
      GenerateStrikethrough(meshContainer, strikethroughExtents, viewStrikethroughProperties,
                            mapStrikethroughChunkIdWithProperties);
    }

    // For each MeshData object, create a mesh actor and add to the renderable actor
    bool isShadowDrawn = false;
    if(!meshContainerOutline.empty())
    {
      const bool drawShadow = STYLE_DROP_SHADOW == style;
      CreateActors(meshContainerOutline, textSize, outlineColor, shadowColor, shadowOffset, textControl,
                   animatablePropertyIndex, drawShadow, false, depth);

      isShadowDrawn = drawShadow;
    }

    // For each MeshData object, create a mesh actor and add to the renderable actor
    if(!meshContainer.empty())
    {
      const bool drawShadow = !isShadowDrawn && (STYLE_DROP_SHADOW == style);
      CreateActors(meshContainer, textSize, defaultColor, shadowColor, shadowOffset, textControl,
                   animatablePropertyIndex, drawShadow, true, depth);
    }

#if defined(DEBUG_ENABLED)
    Ui::AtlasGlyphManager::Metrics metrics = mGlyphManager.GetMetrics();
    DALI_LOG_INFO(gLogFilter, Debug::General,
                  "TextAtlasRenderer::GlyphManager::GlyphCount: %i, AtlasCount: %i, TextureMemoryUse: %iK\n",
                  metrics.mGlyphCount, metrics.mAtlasMetrics.mAtlasCount,
                  metrics.mAtlasMetrics.mTextureMemoryUsed / 1024);

    if(gLogFilter->IsEnabledFor(Debug::Verbose))
    {
      DALI_LOG_INFO(gLogFilter, Debug::Verbose, "%s\n", metrics.mVerboseGlyphCounts.c_str());

      for(uint32_t i = 0; i < metrics.mAtlasMetrics.mAtlasCount; ++i)
      {
        DALI_LOG_INFO(
          gLogFilter, Debug::Verbose, "   Atlas [%i] %sPixels: %s Size: %ix%i, BlockSize: %ix%i, BlocksUsed: %i/%i\n",
          i + 1, i > 8 ? "" : " ", metrics.mAtlasMetrics.mAtlasMetrics[i].mPixelFormat == Pixel::L8 ? "L8  " : "BGRA",
          metrics.mAtlasMetrics.mAtlasMetrics[i].mSize.mWidth, metrics.mAtlasMetrics.mAtlasMetrics[i].mSize.mHeight,
          metrics.mAtlasMetrics.mAtlasMetrics[i].mSize.mBlockWidth,
          metrics.mAtlasMetrics.mAtlasMetrics[i].mSize.mBlockHeight,
          metrics.mAtlasMetrics.mAtlasMetrics[i].mBlocksUsed, metrics.mAtlasMetrics.mAtlasMetrics[i].mTotalBlocks);
      }
    }
#endif
  }

  void RemoveText()
  {
    for(Vector<TextCacheEntry>::Iterator oldTextIter = mTextCache.Begin(); oldTextIter != mTextCache.End();
        ++oldTextIter)
    {
      if(oldTextIter->mImageId != 0u)
      {
        mGlyphManager.AdjustReferenceCount(
          oldTextIter->mFontId,
          oldTextIter->mImageId,
          -1 /*decrement*/);
      }
    }
    mTextCache.Resize(0);
  }

  void SetGradientState(const Internal::Gradient::AtlasRendererState& state)
  {
    const bool identityChange = mGradientState.resourceId != state.resourceId;
    const bool styleChange    = identityChange ||
                             mGradientState.styleRevision != state.styleRevision;
    const bool lookupChange = identityChange ||
                              mGradientState.lookupRevision != state.lookupRevision ||
                              mGradientState.lookupTexture != state.lookupTexture ||
                              mGradientState.lookupSampler != state.lookupSampler;

    mGradientState = state;
    if(!styleChange && !lookupChange)
    {
      return;
    }

    for(auto& renderer : mGradientRenderers)
    {
      if(lookupChange)
      {
        TextureSet textureSet = renderer.GetTextures();
        textureSet.SetTexture(1u, mGradientState.lookupTexture);
        textureSet.SetSampler(1u, mGradientState.lookupSampler);
      }
      if(styleChange)
      {
        ApplyGradientStyleProperties(renderer);
      }
    }
  }

  void UpdateGradient(const Vector2& coordinateSize, const Vector4& bounds, float uiScale, const Vector4* spanViewBounds)
  {
    const bool coordinateChange = mGradientCoordinateSize != coordinateSize;
    const bool scaleChange      = mGradientUiScale != uiScale;
    const bool boundsChange     = mGradientBounds != bounds;
    const bool boundsSizeChange = mGradientBounds.z != bounds.z || mGradientBounds.w != bounds.w;
    const bool userSpace        = mGradientState.style.units == Ui::Gradient::Units::USER_SPACE;
    // Preserve the legacy BBOX update condition when a span update supplied the
    // shared coordinate size first. USER_SPACE must observe the original dirty state.
    const bool globalCoordinateChange = coordinateChange && (!spanViewBounds || userSpace);
    bool       spanViewBoundsChange   = false;
    if(spanViewBounds)
    {
      for(const auto& resource : mGradientSpanResources)
      {
        if(resource.boundsMode == GradientSpan::BoundsMode::VIEW_BOUND && resource.bounds != *spanViewBounds)
        {
          spanViewBoundsChange = true;
          break;
        }
      }
    }

    if(globalCoordinateChange || boundsChange || (scaleChange && userSpace))
    {
      for(auto& renderer : mGradientRenderers)
      {
        ApplyGradientFrameProperties(renderer, globalCoordinateChange, boundsChange,
                                     boundsSizeChange || (scaleChange && userSpace), coordinateSize, bounds, uiScale);
      }
    }
    if(spanViewBounds && (coordinateChange || spanViewBoundsChange || scaleChange))
    {
      for(auto& binding : mGradientSpanRendererBindings)
      {
        if(binding.paintIndex == 0u || binding.paintIndex > mGradientSpanResources.size())
        {
          continue;
        }
        const auto& resource  = mGradientSpanResources[binding.paintIndex - 1u];
        const bool  viewBound = resource.boundsMode == GradientSpan::BoundsMode::VIEW_BOUND;
        if(coordinateChange || (spanViewBoundsChange && viewBound) ||
           (scaleChange && resource.style.units == Ui::Gradient::Units::USER_SPACE))
        {
          ApplyGradientProperties(binding.renderer, resource.style, viewBound ? *spanViewBounds : resource.bounds, coordinateSize, uiScale);
        }
      }
    }
    // Commit the shared context only after both sets of bindings consume it.
    if(spanViewBoundsChange)
    {
      for(auto& resource : mGradientSpanResources)
      {
        if(resource.boundsMode == GradientSpan::BoundsMode::VIEW_BOUND)
        {
          resource.bounds = *spanViewBounds;
        }
      }
    }
    mGradientCoordinateSize = coordinateSize;
    mGradientBounds         = bounds;
    mGradientUiScale        = uiScale;
  }

  void UpdateGradientSpanViewBounds(const Vector2& coordinateSize, const Vector4& bounds)
  {
    UpdateGradient(coordinateSize, mGradientBounds, mGradientUiScale, &bounds);
  }

  void RemoveGradientAnimConstraints()
  {
    for(auto& constraint : mGradientAnimConstraints)
    {
      if(constraint)
      {
        constraint.Remove();
      }
    }
    mGradientAnimConstraints.clear();
  }

  void ClearGradientAnimBinding()
  {
    RemoveGradientAnimConstraints();
    mGradientAnimSourceActor.Reset();
    mGradientAnimOffsetIndex = Property::INVALID_INDEX;
    mGradientAnimApplyAlways = false;
  }

  void BindGradientAnimConstraint(Dali::Renderer renderer)
  {
    Actor sourceActor = mGradientAnimSourceActor.GetHandle();
    if(!renderer ||
       !sourceActor ||
       mGradientAnimOffsetIndex == Property::INVALID_INDEX)
    {
      return;
    }

    const Property::Index rendererStartOffsetIndex = renderer.GetPropertyIndex(UNIFORM_TEXT_GRADIENT_START_OFFSET_NAME);
    if(rendererStartOffsetIndex == Property::INVALID_INDEX)
    {
      return;
    }

    Constraint constraint = Constraint::New<float>(renderer, rendererStartOffsetIndex, GradientOffsetConstraint);
    constraint.AddSource(Source(sourceActor, mGradientAnimOffsetIndex));
    constraint.SetApplyRate(mGradientAnimApplyAlways ? Dali::Constraint::APPLY_ALWAYS
                                                     : Dali::Constraint::APPLY_ONCE);
    Dali::Integration::ConstraintSetInternalTag(constraint, TEXT_ATLAS_GRADIENT_START_OFFSET_CONSTRAINT_TAG);
    constraint.Apply();
    mGradientAnimConstraints.push_back(constraint);
  }

  void RebindGradientAnimConstraints()
  {
    RemoveGradientAnimConstraints();
    for(auto& renderer : mGradientRenderers)
    {
      BindGradientAnimConstraint(renderer);
    }
  }

  void SetGradientAnimProperties(Actor sourceActor, Property::Index startOffsetPropertyIndex)
  {
    if(!sourceActor || startOffsetPropertyIndex == Property::INVALID_INDEX)
    {
      ClearGradientAnimBinding();
      return;
    }

    Actor      currentSourceActor = mGradientAnimSourceActor.GetHandle();
    const bool changed            = currentSourceActor != sourceActor || mGradientAnimOffsetIndex != startOffsetPropertyIndex;

    // The renderer is owned by the control, so keep the animation source weak
    // and take a temporary Actor handle only while binding constraints.
    mGradientAnimSourceActor = WeakHandle<Actor>(sourceActor);
    mGradientAnimOffsetIndex = startOffsetPropertyIndex;

    if(changed)
    {
      RebindGradientAnimConstraints();
    }
  }

  void SetGradientAnimApplyAlways(bool applyAlways, bool notifyToConstraint)
  {
    if(mGradientAnimApplyAlways != applyAlways || notifyToConstraint)
    {
      mGradientAnimApplyAlways = applyAlways;
      for(auto& constraint : mGradientAnimConstraints)
      {
        if(constraint)
        {
          constraint.SetApplyRate(mGradientAnimApplyAlways ? Dali::Constraint::APPLY_ALWAYS
                                                           : Dali::Constraint::APPLY_ONCE);
        }
      }
    }
  }

  void ApplyGradientGeometryProperties(Dali::Renderer renderer, const Vector2& coordinateSize, const Vector4& bounds, float uiScale)
  {
    if(!renderer || !mGradientState.IsEnabled())
    {
      return;
    }

    const auto data = Internal::Gradient::ResolveRenderData(
      mGradientState.style, bounds, Internal::ResolveGradientCoordinateSize(mGradientState.style.units, coordinateSize, uiScale));
    if(!data.enabled)
    {
      return;
    }
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientEvaluationMode", static_cast<float>(data.evaluationMode));
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientStartPosition", data.startPosition);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientEndPosition", data.endPosition);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientRadialCenter", data.radialCenter);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientEvaluationScale", data.GetEvaluationScale());
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientConicCenter", data.conicCenter);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientConicScale", data.conicScale);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientConicStartAngle", data.conicStartAngle);
  }

  void ApplyGradientStyleProperties(Dali::Renderer renderer)
  {
    if(!renderer || !mGradientState.IsEnabled())
    {
      return;
    }

    const auto data = Internal::Gradient::ResolveRenderData(
      mGradientState.style, mGradientBounds, Internal::ResolveGradientCoordinateSize(mGradientState.style.units, mGradientCoordinateSize, mGradientUiScale));
    if(!data.enabled)
    {
      return;
    }
    Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_START_OFFSET_NAME, data.startOffset);
    ApplyGradientGeometryProperties(renderer, mGradientCoordinateSize, mGradientBounds, mGradientUiScale);
  }

  void ApplyGradientFrameProperties(Dali::Renderer renderer,
                                    bool           coordinateChange,
                                    bool           boundsChange,
                                    bool boundsSizeChange, const Vector2& coordinateSize, const Vector4& bounds, float uiScale)
  {
    if(!renderer || !mGradientState.IsEnabled())
    {
      return;
    }

    if(coordinateChange)
    {
      Internal::Gradient::SetRendererProperty(renderer, "uTextGradientLayoutSize", coordinateSize);
    }
    if(boundsChange)
    {
      Internal::Gradient::SetRendererProperty(renderer, "uTextGradientBounds", bounds);
    }
    if(coordinateChange || boundsSizeChange)
    {
      ApplyGradientGeometryProperties(renderer, coordinateSize, bounds, uiScale);
    }
  }

  void ApplyAllGradientProperties(Dali::Renderer renderer)
  {
    if(!renderer || !mGradientState.IsEnabled())
    {
      return;
    }

    ApplyGradientProperties(renderer, mGradientState.style, mGradientBounds, mGradientCoordinateSize, mGradientUiScale);
  }

  void ApplyGradientProperties(Dali::Renderer                   renderer,
                               const Internal::Gradient::Style& style,
                               const Vector4&                   bounds,
                               const Vector2&                   coordinateSize,
                               float                            uiScale)
  {
    if(!renderer || !Internal::Gradient::IsRenderable(style))
    {
      return;
    }

    const auto data = Internal::Gradient::ResolveRenderData(style, bounds, Internal::ResolveGradientCoordinateSize(style.units, coordinateSize, uiScale));
    if(!data.enabled)
    {
      return;
    }
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientLayoutSize", coordinateSize);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientBounds", bounds);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientEvaluationMode", static_cast<float>(data.evaluationMode));
    Internal::Gradient::SetRendererProperty(renderer, UNIFORM_TEXT_GRADIENT_START_OFFSET_NAME, data.startOffset);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientStartPosition", data.startPosition);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientEndPosition", data.endPosition);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientRadialCenter", data.radialCenter);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientEvaluationScale", data.GetEvaluationScale());
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientConicCenter", data.conicCenter);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientConicScale", data.conicScale);
    Internal::Gradient::SetRendererProperty(renderer, "uTextGradientConicStartAngle", data.conicStartAngle);
  }

  Actor CreateMeshActor(Actor textControl, Property::Index animatablePropertyIndex, const Vector4& defaultColor,
                        const MeshRecord& meshRecord, const Vector2& actorSize, Style style, bool allowGradient, int depth)
  {
    VertexBuffer quadVertices = VertexBuffer::New(mQuadVertexFormat);
    quadVertices.SetData(const_cast<AtlasManager::Vertex2D*>(&meshRecord.mMesh.mVertices[0]),
                         static_cast<uint32_t>(meshRecord.mMesh.mVertices.Size()));

    Geometry quadGeometry = Geometry::New();
    quadGeometry.AddVertexBuffer(quadVertices);

    const bool isColorShader =
      (STYLE_DROP_SHADOW != style) && (Pixel::BGRA8888 == mGlyphManager.GetPixelFormat(meshRecord.mAtlasId));
    const GradientSpanAtlasResource* gradientSpanResource = nullptr;
    if(meshRecord.mGradientSpanPaintIndex > 0u &&
       meshRecord.mGradientSpanPaintIndex <= mGradientSpanResources.size())
    {
      gradientSpanResource = &mGradientSpanResources[meshRecord.mGradientSpanPaintIndex - 1u];
    }
    const bool gradientEnabled          = gradientSpanResource ? gradientSpanResource->IsEnabled() : mGradientState.IsEnabled();
    const bool hasCompleteGradientFlags = meshRecord.mGradientFlags.Count() == meshRecord.mMesh.mVertices.Count();
    const bool useGradientShader        = allowGradient && (STYLE_NORMAL == style) && !isColorShader &&
                                   gradientEnabled && meshRecord.mHasGradientFill &&
                                   hasCompleteGradientFlags;
    if(useGradientShader)
    {
      VertexBuffer gradientVertices = VertexBuffer::New(mGradientVertexFormat);
      gradientVertices.SetData(const_cast<float*>(meshRecord.mGradientFlags.Begin()), static_cast<uint32_t>(meshRecord.mGradientFlags.Count()));
      quadGeometry.AddVertexBuffer(gradientVertices);
    }
    quadGeometry.SetIndexBuffer(&meshRecord.mMesh.mIndices[0], static_cast<uint32_t>(meshRecord.mMesh.mIndices.Size()));

    TextureSet textureSet;
    if(useGradientShader)
    {
      const TextureSet atlasTextureSet = mGlyphManager.GetTextures(meshRecord.mAtlasId);
      textureSet                       = TextureSet::New();
      textureSet.SetTexture(0u, atlasTextureSet.GetTexture(0u));
      const Sampler atlasSampler = atlasTextureSet.GetSampler(0u);
      if(atlasSampler)
      {
        textureSet.SetSampler(0u, atlasSampler);
      }
      textureSet.SetTexture(1u, gradientSpanResource ? gradientSpanResource->lookupTexture : mGradientState.lookupTexture);
      textureSet.SetSampler(1u, gradientSpanResource ? gradientSpanResource->lookupSampler : mGradientState.lookupSampler);
    }
    else
    {
      textureSet = mGlyphManager.GetTextures(meshRecord.mAtlasId);
    }

    // Choose the shader to use.
    Shader shader;
    if(useGradientShader)
    {
      if(!mShaderL8Gradient)
      {
        mShaderL8Gradient = Shader::New(
          ToDaliStringView(SHADER_TEXT_ATLAS_GRADIENT_SHADER_VERT),
          ToDaliStringView(SHADER_TEXT_ATLAS_L8_GRADIENT_SHADER_FRAG),
          static_cast<Shader::Hint::Value>(Shader::Hint::FILE_CACHE_SUPPORT | Shader::Hint::INTERNAL),
          "TEXT_ATLAS_L8_GRADIENT");
      }
      shader = mShaderL8Gradient;
    }
    else if(isColorShader)
    {
      // The glyph is an emoji and is not a shadow.
      if(!mShaderRgba)
      {
        mShaderRgba =
          Shader::New(ToDaliStringView(SHADER_TEXT_ATLAS_SHADER_VERT), ToDaliStringView(SHADER_TEXT_ATLAS_RGBA_SHADER_FRAG),
                      static_cast<Shader::Hint::Value>(Shader::Hint::FILE_CACHE_SUPPORT | Shader::Hint::INTERNAL),
                      "TEXT_ATLAS_RGBA");
      }
      shader = mShaderRgba;
    }
    else
    {
      // The glyph is text or a shadow.
      if(!mShaderL8)
      {
        mShaderL8 =
          Shader::New(ToDaliStringView(SHADER_TEXT_ATLAS_SHADER_VERT), ToDaliStringView(SHADER_TEXT_ATLAS_L8_SHADER_FRAG),
                      static_cast<Shader::Hint::Value>(Shader::Hint::FILE_CACHE_SUPPORT | Shader::Hint::INTERNAL),
                      "TEXT_ATLAS_L8");
      }
      shader = mShaderL8;
    }

    DALI_LOG_INFO(gLogFilter, Debug::Verbose, "defaultColor[%f, %f, %f, %f ]\n", defaultColor.r, defaultColor.g,
                  defaultColor.b, defaultColor.a);

    Dali::Property::Index shaderTextColorIndex = shader.RegisterProperty("textColorAnimatable", defaultColor);

    if(animatablePropertyIndex != Property::INVALID_INDEX)
    {
      // create constraint for the animatable text's color Property with textColorAnimatable in the shader.
      if(shaderTextColorIndex)
      {
        Constraint constraint = Constraint::New<Vector4>(shader, shaderTextColorIndex, EqualToConstraint());
        constraint.AddSource(Source(textControl, animatablePropertyIndex));
        constraint.Apply();
      }
    }
    else
    {
      // If not animating the text colour then set to 1's so shader uses the current vertex color
      shader.RegisterProperty("textColorAnimatable", Vector4(1.0, 1.0, 1.0, 1.0));
    }

    Dali::Renderer renderer = Dali::Renderer::New(quadGeometry, shader);
    renderer.SetTextures(textureSet);
    renderer.SetProperty(Dali::Renderer::Property::BLEND_MODE, BlendMode::ON);
    renderer.SetProperty(Dali::Renderer::Property::DEPTH_INDEX, Dali::Ui::Integration::DepthIndex::CONTENT + depth);
    if(useGradientShader)
    {
      if(gradientSpanResource)
      {
        ApplyGradientProperties(renderer, gradientSpanResource->style, gradientSpanResource->bounds, mGradientCoordinateSize, mGradientUiScale);
        mGradientSpanRendererBindings.push_back({renderer, meshRecord.mGradientSpanPaintIndex});
      }
      else
      {
        mGradientRenderers.push_back(renderer);
        ApplyAllGradientProperties(renderer);
      }
    }

    Actor actor = Actor::New();
#if defined(DEBUG_ENABLED)
    actor.SetProperty(Dali::Actor::Property::NAME, "Text renderable actor");
#endif
    actor.AddRenderer(renderer);
    // Keep all of the origins aligned
    actor.SetProperty(Actor::Property::PARENT_ORIGIN, ParentOrigin::TOP_LEFT);
    actor.SetProperty(Actor::Property::PIVOT, Pivot::TOP_LEFT);
    actor.SetProperty(Actor::Property::SIZE, actorSize);
    actor.RegisterProperty("uOffset", Vector2::ZERO);
    actor.SetProperty(Actor::Property::COLOR_MODE, USE_OWN_MULTIPLY_PARENT_COLOR);

    return actor;
  }

  void StitchTextMesh(AtlasManager::AtlasSlot& slot, std::vector<MeshRecord>& meshContainer,
                      AtlasManager::Mesh2D& newMesh, float baseLine, bool underlineEnabled, uint32_t underlineChunkId,
                      float underlinePosition, float underlineThickness, Vector<Extent>& underlineExtents,
                      bool strikethroughEnabled, uint32_t strikethroughChunkId, float strikethroughPosition,
                      float strikethroughThickness, Vector<Extent>& strikethroughExtents, bool usesGradientFill,
                      Internal::GradientSpanPaintIndex gradientSpanPaintIndex)
  {
    if(slot.mImageId)
    {
      float left  = newMesh.mVertices[0].mPosition.x;
      float right = newMesh.mVertices[1].mPosition.x;

      // Check to see if there's a mesh data object that references the same atlas ?
      uint32_t index = 0;
      for(std::vector<MeshRecord>::iterator mIt = meshContainer.begin(), mEndIt = meshContainer.end(); mIt != mEndIt;
          ++mIt, ++index)
      {
        if(slot.mAtlasId == mIt->mAtlasId && gradientSpanPaintIndex == mIt->mGradientSpanPaintIndex)
        {
          if(mGradientState.IsEnabled() || gradientSpanPaintIndex > 0u)
          {
            for(uint32_t vertex = 0u; vertex < newMesh.mVertices.Count(); ++vertex)
            {
              mIt->mGradientFlags.PushBack(usesGradientFill ? 1.0f : 0.0f);
            }
            mIt->mHasGradientFill = mIt->mHasGradientFill || usesGradientFill;
          }
          // Append the mesh to the existing mesh and adjust any extents
          Ui::Internal::AtlasMeshFactory::AppendMesh(mIt->mMesh, newMesh);

          if(underlineEnabled)
          {
            AdjustExtents(underlineExtents, meshContainer, index, baseLine, left, right, underlineChunkId,
                          underlinePosition, underlineThickness);
          }
          if(strikethroughEnabled)
          {
            AdjustExtents(strikethroughExtents, meshContainer, index, baseLine, left, right, strikethroughChunkId,
                          strikethroughPosition, strikethroughThickness);
          }

          return;
        }
      }

      // No mesh data object currently exists that references this atlas, so create a new one
      MeshRecord meshRecord;
      meshRecord.mAtlasId                = slot.mAtlasId;
      meshRecord.mMesh                   = newMesh;
      meshRecord.mGradientSpanPaintIndex = gradientSpanPaintIndex;
      if(mGradientState.IsEnabled() || gradientSpanPaintIndex > 0u)
      {
        for(uint32_t vertex = 0u; vertex < newMesh.mVertices.Count(); ++vertex)
        {
          meshRecord.mGradientFlags.PushBack(usesGradientFill ? 1.0f : 0.0f);
        }
        meshRecord.mHasGradientFill = usesGradientFill;
      }
      meshContainer.push_back(meshRecord);

      if(underlineEnabled)
      {
        // Adjust extents for this new meshrecord
        AdjustExtents(underlineExtents, meshContainer, static_cast<uint32_t>(meshContainer.size() - 1u), baseLine, left, right,
                      underlineChunkId, underlinePosition, underlineThickness);
      }
      if(strikethroughEnabled)
      {
        AdjustExtents(strikethroughExtents, meshContainer, static_cast<uint32_t>(meshContainer.size() - 1u), baseLine, left, right,
                      strikethroughChunkId, strikethroughPosition, strikethroughThickness);
      }
    }
  }

  void AdjustExtents(Vector<Extent>& extents, std::vector<MeshRecord>& meshRecords, uint32_t index, float baseLine,
                     float left, float right, uint32_t lineChunkId, float linePosition, float lineThickness)

  {
    bool foundExtent = false;
    for(Vector<Extent>::Iterator eIt = extents.Begin(), eEndIt = extents.End(); eIt != eEndIt; ++eIt)
    {
      if(Equals(baseLine, eIt->mBaseLine) && lineChunkId == eIt->mLineChunkId)
      {
        foundExtent = true;
        if(left < eIt->mLeft)
        {
          eIt->mLeft = left;
        }
        if(right > eIt->mRight)
        {
          eIt->mRight = right;
        }

        if(linePosition > eIt->mLinePosition)
        {
          eIt->mLinePosition = linePosition;
        }
        if(lineThickness > eIt->mLineThickness)
        {
          eIt->mLineThickness = lineThickness;
        }
      }
    }
    if(!foundExtent)
    {
      Extent extent;
      extent.mMeshRecordIndex = index;
      extent.mBaseLine        = baseLine;
      extent.mLeft            = left;
      extent.mRight           = right;
      extent.mLineChunkId     = lineChunkId;
      extent.mLinePosition    = linePosition;
      extent.mLineThickness   = lineThickness;
      extents.PushBack(extent);
    }
  }

  void CalculateBlocksSize(const Vector<GlyphInfo>& glyphs)
  {
    for(Vector<GlyphInfo>::ConstIterator glyphIt = glyphs.Begin(), glyphEndIt = glyphs.End(); glyphIt != glyphEndIt;
        ++glyphIt)
    {
      const FontId fontId    = (*glyphIt).fontId;
      bool         foundFont = false;

      for(std::vector<MaxBlockSize>::const_iterator blockIt = mBlockSizes.begin(), blockEndIt = mBlockSizes.end();
          blockIt != blockEndIt; ++blockIt)
      {
        if((*blockIt).mFontId == fontId) // Different size fonts will have a different fontId
        {
          DALI_LOG_INFO(gLogFilter, Debug::Verbose,
                        "Text::AtlasRenderer::CalculateBlocksSize match found fontID(%u) glyphIndex(%u)\n", fontId,
                        (*glyphIt).index);
          foundFont = true;
          break;
        }
      }

      if(!foundFont)
      {
        FontMetrics fontMetrics;
        mFontClient.GetFontMetrics(fontId, fontMetrics);

        MaxBlockSize maxBlockSize;
        maxBlockSize.mNeededBlockWidth  = static_cast<uint32_t>(fontMetrics.height);
        maxBlockSize.mNeededBlockHeight = maxBlockSize.mNeededBlockWidth;
        maxBlockSize.mFontId            = fontId;
        DALI_LOG_INFO(
          gLogFilter, Debug::Verbose,
          "Text::AtlasRenderer::CalculateBlocksSize New font with no matched blocksize, setting blocksize[%u]\n",
          maxBlockSize.mNeededBlockWidth);
        mBlockSizes.push_back(maxBlockSize);
      }
    }
  }

  void GenerateUnderlines(std::vector<MeshRecord>& meshRecords, Vector<Extent>& extents,
                          const UnderlineStyleProperties&                     viewUnderlineProperties,
                          const std::map<uint32_t, UnderlineStyleProperties>& mapUnderlineChunkIdWithProperties)
  {
    for(Vector<Extent>::ConstIterator eIt = extents.Begin(), eEndIt = extents.End(); eIt != eEndIt; ++eIt)
    {
      AtlasManager::Vertex2D vert;
      uint32_t               index = eIt->mMeshRecordIndex;
      Vector2                uv    = mGlyphManager.GetAtlasSize(meshRecords[index].mAtlasId);

      auto pairUnderlineChunkIdWithProperties = mapUnderlineChunkIdWithProperties.find(eIt->mLineChunkId);

      const UnderlineStyleProperties underlineProperties =
        (pairUnderlineChunkIdWithProperties == mapUnderlineChunkIdWithProperties.end())
          ? viewUnderlineProperties
          : pairUnderlineChunkIdWithProperties->second;

      const Vector4& underlineColor =
        underlineProperties.colorDefined ? underlineProperties.color : viewUnderlineProperties.color;
      const Text::Underline::Type& underlineType =
        underlineProperties.typeDefined ? underlineProperties.type : viewUnderlineProperties.type;
      const float& dashedUnderlineGap =
        underlineProperties.dashGapDefined ? underlineProperties.dashGap : viewUnderlineProperties.dashGap;
      const float& dashedUnderlineWidth =
        underlineProperties.dashWidthDefined ? underlineProperties.dashWidth : viewUnderlineProperties.dashWidth;

      // Make sure we don't hit texture edge for single pixel texture ( filled pixel is in top left of every atlas )
      float u           = HALF / uv.x;
      float v           = HALF / uv.y;
      float thickness   = eIt->mLineThickness;
      float ShiftLineBy = (underlineType == Text::Underline::Type::DOUBLE) ? floor(thickness * ONE_AND_A_HALF)
                                                                           : floor(thickness * HALF);
      float baseLine    = eIt->mBaseLine + eIt->mLinePosition - ShiftLineBy;
      float tlx         = eIt->mLeft;
      float brx         = eIt->mRight;

      AtlasManager::Mesh2D newMesh;
      uint32_t             faceIndex = 0;

      if(underlineType == Text::Underline::Type::DASHED)
      {
        float dashTlx = tlx;

        while((dashTlx >= tlx) && (dashTlx < brx))
        {
          const float dashBrx     = dashTlx + dashedUnderlineWidth;
          const float nextDashTlx = dashBrx + dashedUnderlineGap;
          if(!(dashBrx <= brx && nextDashTlx > dashTlx))
          {
            break;
          }

          // The top left edge of the underline
          vert.mPosition.x  = dashTlx;
          vert.mPosition.y  = baseLine;
          vert.mTexCoords.x = ZERO;
          vert.mTexCoords.y = ZERO;
          vert.mColor       = underlineColor;
          newMesh.mVertices.PushBack(vert);

          // The top right edge of the underline
          vert.mPosition.x  = dashBrx;
          vert.mPosition.y  = baseLine;
          vert.mTexCoords.x = u;
          vert.mColor       = underlineColor;
          newMesh.mVertices.PushBack(vert);

          // The bottom left edge of the underline
          vert.mPosition.x  = dashTlx;
          vert.mPosition.y  = baseLine + thickness;
          vert.mTexCoords.x = ZERO;
          vert.mTexCoords.y = v;
          vert.mColor       = underlineColor;
          newMesh.mVertices.PushBack(vert);

          // The bottom right edge of the underline
          vert.mPosition.x  = dashBrx;
          vert.mPosition.y  = baseLine + thickness;
          vert.mTexCoords.x = u;
          vert.mColor       = underlineColor;
          newMesh.mVertices.PushBack(vert);

          dashTlx = nextDashTlx;

          // Six indices in counter clockwise winding
          newMesh.mIndices.PushBack(faceIndex + 1u);
          newMesh.mIndices.PushBack(faceIndex);
          newMesh.mIndices.PushBack(faceIndex + 2u);
          newMesh.mIndices.PushBack(faceIndex + 2u);
          newMesh.mIndices.PushBack(faceIndex + 3u);
          newMesh.mIndices.PushBack(faceIndex + 1u);

          faceIndex += 4;
        }
      }
      else
      {
        // It's either SOLID or DOUBLE so we need to generate the first solid underline anyway.
        vert.mPosition.x  = tlx;
        vert.mPosition.y  = baseLine;
        vert.mTexCoords.x = ZERO;
        vert.mTexCoords.y = ZERO;
        vert.mColor       = underlineColor;
        newMesh.mVertices.PushBack(vert);

        vert.mPosition.x  = brx;
        vert.mPosition.y  = baseLine;
        vert.mTexCoords.x = u;
        vert.mColor       = underlineColor;
        newMesh.mVertices.PushBack(vert);

        vert.mPosition.x  = tlx;
        vert.mPosition.y  = baseLine + thickness;
        vert.mTexCoords.x = ZERO;
        vert.mTexCoords.y = v;
        vert.mColor       = underlineColor;
        newMesh.mVertices.PushBack(vert);

        vert.mPosition.x  = brx;
        vert.mPosition.y  = baseLine + thickness;
        vert.mTexCoords.x = u;
        vert.mColor       = underlineColor;
        newMesh.mVertices.PushBack(vert);

        // Six indices in counter clockwise winding
        newMesh.mIndices.PushBack(faceIndex + 1u);
        newMesh.mIndices.PushBack(faceIndex);
        newMesh.mIndices.PushBack(faceIndex + 2u);
        newMesh.mIndices.PushBack(faceIndex + 2u);
        newMesh.mIndices.PushBack(faceIndex + 3u);
        newMesh.mIndices.PushBack(faceIndex + 1u);
        faceIndex += 4;

        if(underlineType == Text::Underline::Type::DOUBLE)
        {
          baseLine += 2 * thickness;

          // The top left edge of the underline
          vert.mPosition.x  = tlx;
          vert.mPosition.y  = baseLine; // Vertical start of the second underline
          vert.mTexCoords.x = ZERO;
          vert.mTexCoords.y = ZERO;
          vert.mColor       = underlineColor;
          newMesh.mVertices.PushBack(vert);

          // The top right edge of the underline
          vert.mPosition.x  = brx;
          vert.mPosition.y  = baseLine;
          vert.mTexCoords.x = u;
          vert.mColor       = underlineColor;
          newMesh.mVertices.PushBack(vert);

          // The bottom left edge of the underline
          vert.mPosition.x  = tlx;
          vert.mPosition.y  = baseLine + thickness; // Vertical End of the second underline
          vert.mTexCoords.x = ZERO;
          vert.mTexCoords.y = v;
          vert.mColor       = underlineColor;
          newMesh.mVertices.PushBack(vert);

          // The bottom right edge of the underline
          vert.mPosition.x  = brx;
          vert.mPosition.y  = baseLine + thickness;
          vert.mTexCoords.x = u;
          vert.mColor       = underlineColor;
          newMesh.mVertices.PushBack(vert);

          // Six indices in counter clockwise winding
          newMesh.mIndices.PushBack(faceIndex + 1u);
          newMesh.mIndices.PushBack(faceIndex);
          newMesh.mIndices.PushBack(faceIndex + 2u);
          newMesh.mIndices.PushBack(faceIndex + 2u);
          newMesh.mIndices.PushBack(faceIndex + 3u);
          newMesh.mIndices.PushBack(faceIndex + 1u);

          faceIndex += 4;
        }
      }
      if(!meshRecords[index].mGradientFlags.Empty())
      {
        for(uint32_t vertex = 0u; vertex < newMesh.mVertices.Count(); ++vertex)
        {
          meshRecords[index].mGradientFlags.PushBack(0.0f);
        }
      }
      Ui::Internal::AtlasMeshFactory::AppendMesh(meshRecords[index].mMesh, newMesh);
    }
  }

  void GenerateStrikethrough(
    std::vector<MeshRecord>& meshRecords, Vector<Extent>& extents,
    const StrikethroughStyleProperties&                     viewStrikethroughProperties,
    const std::map<uint32_t, StrikethroughStyleProperties>& mapStrikethroughChunkIdWithProperties)
  {
    for(Vector<Extent>::ConstIterator eIt = extents.Begin(), eEndIt = extents.End(); eIt != eEndIt; ++eIt)
    {
      AtlasManager::Vertex2D vert;
      uint32_t               index = eIt->mMeshRecordIndex;
      Vector2                uv    = mGlyphManager.GetAtlasSize(meshRecords[index].mAtlasId);

      auto pairStrikethroughChunkIdWithProperties = mapStrikethroughChunkIdWithProperties.find(eIt->mLineChunkId);

      const StrikethroughStyleProperties strikethroughProperties =
        (pairStrikethroughChunkIdWithProperties == mapStrikethroughChunkIdWithProperties.end())
          ? viewStrikethroughProperties
          : pairStrikethroughChunkIdWithProperties->second;

      const Vector4& strikethroughColor =
        strikethroughProperties.colorDefined ? strikethroughProperties.color : viewStrikethroughProperties.color;

      // Make sure we don't hit texture edge for single pixel texture ( filled pixel is in top left of every atlas )
      float u                     = HALF / uv.x;
      float v                     = HALF / uv.y;
      float thickness             = eIt->mLineThickness;
      float tlx                   = eIt->mLeft;
      float brx                   = eIt->mRight;
      float strikethroughPosition = eIt->mLinePosition;

      AtlasManager::Mesh2D newMesh;
      uint32_t             faceIndex = 0;

      vert.mPosition.x  = tlx;
      vert.mPosition.y  = strikethroughPosition;
      vert.mTexCoords.x = ZERO;
      vert.mTexCoords.y = ZERO;
      vert.mColor       = strikethroughColor;
      newMesh.mVertices.PushBack(vert);

      vert.mPosition.x  = brx;
      vert.mPosition.y  = strikethroughPosition;
      vert.mTexCoords.x = u;
      vert.mColor       = strikethroughColor;
      newMesh.mVertices.PushBack(vert);

      vert.mPosition.x  = tlx;
      vert.mPosition.y  = strikethroughPosition + thickness;
      vert.mTexCoords.x = ZERO;
      vert.mTexCoords.y = v;
      vert.mColor       = strikethroughColor;
      newMesh.mVertices.PushBack(vert);

      vert.mPosition.x  = brx;
      vert.mPosition.y  = strikethroughPosition + thickness;
      vert.mTexCoords.x = u;
      vert.mColor       = strikethroughColor;
      newMesh.mVertices.PushBack(vert);

      // Six indices in counter clockwise winding
      newMesh.mIndices.PushBack(faceIndex + 1u);
      newMesh.mIndices.PushBack(faceIndex);
      newMesh.mIndices.PushBack(faceIndex + 2u);
      newMesh.mIndices.PushBack(faceIndex + 2u);
      newMesh.mIndices.PushBack(faceIndex + 3u);
      newMesh.mIndices.PushBack(faceIndex + 1u);
      faceIndex += 4;

      if(!meshRecords[index].mGradientFlags.Empty())
      {
        for(uint32_t vertex = 0u; vertex < newMesh.mVertices.Count(); ++vertex)
        {
          meshRecords[index].mGradientFlags.PushBack(0.0f);
        }
      }
      Ui::Internal::AtlasMeshFactory::AppendMesh(meshRecords[index].mMesh, newMesh);
    }
  }

  Actor                                    mActor;            ///< The actor parent which renders the text
  AtlasGlyphManager                        mGlyphManager;     ///< Glyph Manager to handle upload and caching
  TextAbstraction::FontClient              mFontClient;       ///< The font client used to supply glyph information
  Shader                                   mShaderL8;         ///< The shader for glyphs and emoji's shadows.
  Shader                                   mShaderL8Gradient; ///< Gradient-enabled L8 shader variant.
  Shader                                   mShaderRgba;       ///< The shader for emojis.
  std::vector<MaxBlockSize>                mBlockSizes;       ///< Maximum size needed to contain a glyph in a block within a new atlas
  Vector<TextCacheEntry>                   mTextCache;        ///< Caches data from previous render
  Property::Map                            mQuadVertexFormat; ///< Describes the vertex format for text
  Property::Map                            mGradientVertexFormat;
  Internal::Gradient::AtlasRendererState   mGradientState;
  std::vector<GradientSpanAtlasResource>   mGradientSpanResources;
  std::vector<GradientSpanRendererBinding> mGradientSpanRendererBindings;
  std::vector<Dali::Renderer>              mGradientRenderers;
  std::vector<Dali::Constraint>            mGradientAnimConstraints;
  WeakHandle<Actor>                        mGradientAnimSourceActor;
  Property::Index                          mGradientAnimOffsetIndex{Property::INVALID_INDEX};
  Vector2                                  mGradientCoordinateSize{Vector2::ONE};
  float                                    mGradientUiScale{1.0f};
  Vector4                                  mGradientBounds{0.0f, 0.0f, 1.0f, 1.0f};
  bool                                     mGradientAnimApplyAlways{false};
};

Text::RendererPtr AtlasRenderer::New()
{
  DALI_LOG_INFO(gLogFilter, Debug::Verbose, "Text::AtlasRenderer::New()\n");

  return Text::RendererPtr(new AtlasRenderer());
}

Actor AtlasRenderer::Render(Text::ViewInterface& view, Actor textControl, Property::Index animatablePropertyIndex,
                            float& alignmentOffset, int depth)
{
  DALI_LOG_INFO(gLogFilter, Debug::General, "Text::AtlasRenderer::Render()\n");

  UnparentAndReset(mImpl->mActor);
  mImpl->RemoveGradientAnimConstraints();
  mImpl->mGradientRenderers.clear();
  mImpl->mGradientSpanRendererBindings.clear();
  mImpl->mGradientCoordinateSize = view.GetLayoutSize();

  Length numberOfGlyphs = view.GetNumberOfGlyphs();

  if(numberOfGlyphs > 0u)
  {
    Vector<GlyphInfo> glyphs;
    glyphs.Resize(numberOfGlyphs);

    Vector<Vector2> positions;
    positions.Resize(numberOfGlyphs);

    numberOfGlyphs = view.GetGlyphs(glyphs.Begin(), positions.Begin(), alignmentOffset, 0u, numberOfGlyphs);

    glyphs.Resize(numberOfGlyphs);
    positions.Resize(numberOfGlyphs);

    const Vector4* const    colorsBuffer       = view.GetColors();
    const ColorIndex* const colorIndicesBuffer = view.GetColorIndices();
    const Vector4&          defaultColor       = view.GetTextColor();

    mImpl->AddGlyphs(view, textControl, animatablePropertyIndex, positions, glyphs, defaultColor, colorsBuffer,
                     colorIndicesBuffer, depth, alignmentOffset);

    /* In the case where AddGlyphs does not create a renderable Actor for example when glyphs are all whitespace create
     * a new Actor. */
    /* This renderable actor is used to position the text, other "decorations" can rely on there always being an Actor
     * regardless of it is whitespace or regular text. */
    if(!mImpl->mActor)
    {
      mImpl->mActor = Actor::New();
    }
  }
  else
  {
    mImpl->mGradientSpanResources.clear();
  }

  mImpl->RebindGradientAnimConstraints();

  return mImpl->mActor;
}

bool AtlasRenderer::SetAtlasGradientState(const Internal::Gradient::AtlasRendererState& state)
{
  mImpl->SetGradientState(state);
  return true;
}

void AtlasRenderer::UpdateAtlasGradient(const Vector2& coordinateSize, const Vector4& bounds, float uiScale, const Vector4* spanViewBounds)
{
  mImpl->UpdateGradient(coordinateSize, bounds, uiScale, spanViewBounds);
}

void AtlasRenderer::UpdateAtlasGradientSpanViewBounds(const Vector2& coordinateSize, const Vector4& bounds)
{
  mImpl->UpdateGradientSpanViewBounds(coordinateSize, bounds);
}

void AtlasRenderer::SetAtlasGradientAnimProperties(Actor sourceActor, Property::Index startOffsetPropertyIndex)
{
  mImpl->SetGradientAnimProperties(sourceActor, startOffsetPropertyIndex);
}

void AtlasRenderer::SetAtlasGradientAnimApplyAlways(bool applyAlways, bool notifyToConstraint)
{
  mImpl->SetGradientAnimApplyAlways(applyAlways, notifyToConstraint);
}

AtlasRenderer::AtlasRenderer()
{
  mImpl = new Impl();
}

AtlasRenderer::~AtlasRenderer()
{
  mImpl->RemoveText();
  delete mImpl;
}
