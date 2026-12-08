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
#include <dali-ui-scene3d/internal/common/ibl-resource-manager.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/common/singleton-service.h>
#include <dali/devel-api/images/pixel-buffer-devel.h>
#include <dali/integration-api/debug.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/adaptor-framework/image-loading.h>
#include <dali/public-api/images/pixel-buffer.h>
#include <dali/public-api/images/pixel-data.h>
#include <dali/public-api/object/base-object.h>
#include <dali/public-api/object/weak-handle.h>
#include <unordered_map>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
static constexpr Dali::TypeInfoId gIblSingletonTypeInfoId = DALI_TYPE_ID(IblResourceManager);
constexpr uint32_t                CUBEMAP_FACE_COUNT      = 6u;
} // namespace

/**
 * @brief Reference-counted body implementation for the IblResourceManager singleton.
 */
class IblResourceManager::Impl : public Dali::BaseObject
{
public:
  /**
   * @brief Creates an unreferenced Impl solely for immediate BaseHandle construction.
   *
   * @return Newly allocated Impl with reference count zero
   */
  static DALI_INTERNAL Impl* NewForBaseHandle()
  {
    return new Impl();
  }

  Dali::Texture GetEmptyCubeTextureWhiteRGB()
  {
    if(!mEmptyCubeTextureWhiteRGB)
    {
      auto*           buffer     = new uint8_t[3u]{0xffu, 0xffu, 0xffu};
      Dali::PixelData whitePixel = Dali::PixelData::New(buffer, 3u, 1u, 1u, Dali::Pixel::RGB888, Dali::PixelData::DELETE_ARRAY);

      mEmptyCubeTextureWhiteRGB = Dali::Texture::New(Dali::TextureType::TEXTURE_CUBE, Dali::Pixel::RGB888, 1u, 1u);
      for(uint32_t faceIndex = 0u; faceIndex < CUBEMAP_FACE_COUNT; ++faceIndex)
      {
        mEmptyCubeTextureWhiteRGB.Upload(whitePixel, Dali::CubeMapLayer::POSITIVE_X + faceIndex, 0u, 0u, 0u, 1u, 1u);
      }
    }
    return mEmptyCubeTextureWhiteRGB;
  }

  Dali::Texture GetDefaultBrdfTexture()
  {
    if(!mDefaultBrdfTexture)
    {
#ifdef DALI_SCENE3D_IMAGE_DIR
      const char* imageDir = DALI_SCENE3D_IMAGE_DIR;
#else
      const char* imageDir = nullptr;
#endif
      if(imageDir && imageDir[0] != '\0')
      {
        std::string brdfPath(imageDir);
        if(brdfPath.back() != '/' && brdfPath.back() != '\\')
        {
          brdfPath.push_back('/');
        }
        brdfPath += "brdfLUT.webp";

        Dali::PixelBuffer pixelBuffer = Dali::LoadImageFromFile(Dali::Integration::ToDaliStringView(brdfPath));
        if(pixelBuffer)
        {
          Dali::PixelData pixelData = Dali::DevelPixelBuffer::Convert(pixelBuffer, true);
          if(pixelData && pixelData.GetWidth() > 0u && pixelData.GetHeight() > 0u)
          {
            mDefaultBrdfTexture = Dali::Texture::New(Dali::TextureType::TEXTURE_2D,
                                                     pixelData.GetPixelFormat(),
                                                     pixelData.GetWidth(),
                                                     pixelData.GetHeight());
            mDefaultBrdfTexture.Upload(pixelData);
          }
        }
      }

      if(!mDefaultBrdfTexture)
      {
        DALI_LOG_WARNING("Failed to load default brdfLUT.webp from DALI_SCENE3D_IMAGE_DIR; using 1x1 fallback BRDF texture\n");
        auto*           fallbackBuffer = new uint8_t[4u]{255u, 0u, 0u, 255u};
        Dali::PixelData fallbackPixel  = Dali::PixelData::New(fallbackBuffer, 4u, 1u, 1u, Dali::Pixel::RGBA8888, Dali::PixelData::DELETE_ARRAY);
        mDefaultBrdfTexture            = Dali::Texture::New(Dali::TextureType::TEXTURE_2D, Dali::Pixel::RGBA8888, 1u, 1u);
        mDefaultBrdfTexture.Upload(fallbackPixel);
      }
    }
    return mDefaultBrdfTexture;
  }

  Dali::Sampler GetBrdfSampler()
  {
    if(!mBrdfSampler)
    {
      mBrdfSampler = Dali::Sampler::New();
      mBrdfSampler.SetFilterMode(Dali::FilterMode::LINEAR, Dali::FilterMode::LINEAR);
      mBrdfSampler.SetWrapMode(Dali::WrapMode::CLAMP_TO_EDGE, Dali::WrapMode::CLAMP_TO_EDGE);
    }
    return mBrdfSampler;
  }

  Dali::Sampler GetEnvironmentMapSampler()
  {
    if(!mEnvironmentMapSampler)
    {
      mEnvironmentMapSampler = Dali::Sampler::New();
      mEnvironmentMapSampler.SetFilterMode(Dali::FilterMode::LINEAR_MIPMAP_LINEAR, Dali::FilterMode::LINEAR);
      mEnvironmentMapSampler.SetWrapMode(Dali::WrapMode::CLAMP_TO_EDGE, Dali::WrapMode::CLAMP_TO_EDGE, Dali::WrapMode::CLAMP_TO_EDGE);
    }
    return mEnvironmentMapSampler;
  }

  bool GetCachedCubeTexture(const std::string& url, Dali::Texture& outTexture, uint32_t& outMipmapLevels)
  {
    if(url.empty())
    {
      return false;
    }

    auto iter = mCubeTextureCache.find(url);
    if(iter == mCubeTextureCache.end())
    {
      return false;
    }

    Dali::Texture cachedTexture = iter->second.texture.GetHandle();
    if(!cachedTexture)
    {
      mCubeTextureCache.erase(iter);
      return false;
    }

    outTexture      = cachedTexture;
    outMipmapLevels = iter->second.mipmapLevels;
    return true;
  }

  void CacheCubeTexture(const std::string& url, const Dali::Texture& texture, uint32_t mipmapLevels)
  {
    if(url.empty() || !texture)
    {
      return;
    }

    Dali::Texture textureHandle(texture);
    mCubeTextureCache[url] = CachedCubeEntry{Dali::WeakHandle<Dali::Texture>(textureHandle), mipmapLevels};
  }

  void Clear()
  {
    mEmptyCubeTextureWhiteRGB.Reset();
    mDefaultBrdfTexture.Reset();
    mBrdfSampler.Reset();
    mEnvironmentMapSampler.Reset();
    mCubeTextureCache.clear();
  }

protected:
  Impl()           = default;
  ~Impl() override = default;

private:
  Impl(const Impl&)            = delete;
  Impl& operator=(const Impl&) = delete;

  struct CachedCubeEntry
  {
    Dali::WeakHandle<Dali::Texture> texture{};
    uint32_t                        mipmapLevels{1u};
  };

private:
  Dali::Texture                                    mEmptyCubeTextureWhiteRGB;
  Dali::Texture                                    mDefaultBrdfTexture;
  Dali::Sampler                                    mBrdfSampler;
  Dali::Sampler                                    mEnvironmentMapSampler;
  std::unordered_map<std::string, CachedCubeEntry> mCubeTextureCache{};
};

IblResourceManager::IblResourceManager()  = default;
IblResourceManager::~IblResourceManager() = default;

IblResourceManager::IblResourceManager(Impl* impl)
: BaseHandle(impl)
{
}

IblResourceManager IblResourceManager::Get()
{
  IblResourceManager     manager;
  Dali::SingletonService singletonService = Dali::SingletonService::Get();
  if(singletonService)
  {
    Dali::BaseHandle handle = singletonService.GetSingleton(gIblSingletonTypeInfoId);
    if(handle)
    {
      manager = IblResourceManager(static_cast<Impl*>(handle.GetObjectPtr()));
    }
    else
    {
      manager = IblResourceManager(Impl::NewForBaseHandle());
      singletonService.Register(gIblSingletonTypeInfoId, manager);
    }
  }
  return manager;
}

Dali::Texture IblResourceManager::GetEmptyCubeTextureWhiteRGB()
{
  return static_cast<Impl&>(GetBaseObject()).GetEmptyCubeTextureWhiteRGB();
}

Dali::Texture IblResourceManager::GetDefaultBrdfTexture()
{
  return static_cast<Impl&>(GetBaseObject()).GetDefaultBrdfTexture();
}

Dali::Sampler IblResourceManager::GetBrdfSampler()
{
  return static_cast<Impl&>(GetBaseObject()).GetBrdfSampler();
}

Dali::Sampler IblResourceManager::GetEnvironmentMapSampler()
{
  return static_cast<Impl&>(GetBaseObject()).GetEnvironmentMapSampler();
}

bool IblResourceManager::GetCachedCubeTexture(const std::string& url, Dali::Texture& outTexture, uint32_t& outMipmapLevels)
{
  return static_cast<Impl&>(GetBaseObject()).GetCachedCubeTexture(url, outTexture, outMipmapLevels);
}

void IblResourceManager::CacheCubeTexture(const std::string& url, const Dali::Texture& texture, uint32_t mipmapLevels)
{
  static_cast<Impl&>(GetBaseObject()).CacheCubeTexture(url, texture, mipmapLevels);
}

void IblResourceManager::Clear()
{
  static_cast<Impl&>(GetBaseObject()).Clear();
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
