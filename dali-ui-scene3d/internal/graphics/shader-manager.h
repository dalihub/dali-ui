#pragma once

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
#include <dali/public-api/common/intrusive-ptr.h>
#include <dali/public-api/object/ref-object.h>
#include <dali/public-api/rendering/shader.h>
#include <map>
#include <tuple>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/devel-api/model-components/material3d.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
class ShaderManager;
using ShaderManagerPtr = Dali::IntrusivePtr<ShaderManager>;

/**
 * @brief Key describing a PBR shader variant.
 */
struct ShaderKey
{
  Scene3D::Material3D::AlphaMode alphaMode{Scene3D::Material3D::AlphaMode::OPAQUE};
  bool                           hasNormal{false};
  bool                           hasTangent{false};
  bool                           hasTexCoord{false};
  bool                           hasBaseColorTexture{false};
  bool                           hasBaseColorTransform{false};
  bool                           hasMetallicRoughnessTexture{false};
  bool                           hasMetallicRoughnessTransform{false};
  bool                           hasNormalTexture{false};
  bool                           hasNormalTransform{false};
  bool                           hasOcclusionTexture{false};
  bool                           hasOcclusionTransform{false};
  bool                           hasEmissiveTexture{false};
  bool                           hasEmissiveTransform{false};
  bool                           hasSkinning{false};
  uint32_t                       jointSetCount{0u};
  bool                           hasMorphPosition{false};
  bool                           hasMorphNormal{false};
  bool                           hasMorphTangent{false};
  bool                           hasMorphVersion2{false};

  /**
   * @brief Strict weak ordering operator for map lookup.
   *
   * @param[in] rhs Key to compare against
   * @return True if this key precedes @p rhs
   */
  bool operator<(const ShaderKey& rhs) const
  {
    return std::tie(alphaMode,
                    hasNormal,
                    hasTangent,
                    hasTexCoord,
                    hasBaseColorTexture,
                    hasBaseColorTransform,
                    hasMetallicRoughnessTexture,
                    hasMetallicRoughnessTransform,
                    hasNormalTexture,
                    hasNormalTransform,
                    hasOcclusionTexture,
                    hasOcclusionTransform,
                    hasEmissiveTexture,
                    hasEmissiveTransform,
                    hasSkinning,
                    jointSetCount,
                    hasMorphPosition,
                    hasMorphNormal,
                    hasMorphTangent,
                    hasMorphVersion2) <
           std::tie(rhs.alphaMode,
                    rhs.hasNormal,
                    rhs.hasTangent,
                    rhs.hasTexCoord,
                    rhs.hasBaseColorTexture,
                    rhs.hasBaseColorTransform,
                    rhs.hasMetallicRoughnessTexture,
                    rhs.hasMetallicRoughnessTransform,
                    rhs.hasNormalTexture,
                    rhs.hasNormalTransform,
                    rhs.hasOcclusionTexture,
                    rhs.hasOcclusionTransform,
                    rhs.hasEmissiveTexture,
                    rhs.hasEmissiveTransform,
                    rhs.hasSkinning,
                    rhs.jointSetCount,
                    rhs.hasMorphPosition,
                    rhs.hasMorphNormal,
                    rhs.hasMorphTangent,
                    rhs.hasMorphVersion2);
  }

  /**
   * @brief Equality comparison operator.
   *
   * @param[in] rhs Key to compare against
   * @return True if both keys represent the same shader configuration
   */
  bool operator==(const ShaderKey& rhs) const
  {
    return std::tie(alphaMode,
                    hasNormal,
                    hasTangent,
                    hasTexCoord,
                    hasBaseColorTexture,
                    hasBaseColorTransform,
                    hasMetallicRoughnessTexture,
                    hasMetallicRoughnessTransform,
                    hasNormalTexture,
                    hasNormalTransform,
                    hasOcclusionTexture,
                    hasOcclusionTransform,
                    hasEmissiveTexture,
                    hasEmissiveTransform,
                    hasSkinning,
                    jointSetCount,
                    hasMorphPosition,
                    hasMorphNormal,
                    hasMorphTangent,
                    hasMorphVersion2) ==
           std::tie(rhs.alphaMode,
                    rhs.hasNormal,
                    rhs.hasTangent,
                    rhs.hasTexCoord,
                    rhs.hasBaseColorTexture,
                    rhs.hasBaseColorTransform,
                    rhs.hasMetallicRoughnessTexture,
                    rhs.hasMetallicRoughnessTransform,
                    rhs.hasNormalTexture,
                    rhs.hasNormalTransform,
                    rhs.hasOcclusionTexture,
                    rhs.hasOcclusionTransform,
                    rhs.hasEmissiveTexture,
                    rhs.hasEmissiveTransform,
                    rhs.hasSkinning,
                    rhs.jointSetCount,
                    rhs.hasMorphPosition,
                    rhs.hasMorphNormal,
                    rhs.hasMorphTangent,
                    rhs.hasMorphVersion2);
  }

  /**
   * @brief Inequality comparison operator.
   *
   * @param[in] rhs Key to compare against
   * @return True if keys differ
   */
  bool operator!=(const ShaderKey& rhs) const
  {
    return !(*this == rhs);
  }
};

/**
 * @brief Produces and caches PBR + IBL Dali::Shader instances by ShaderKey.
 */
class ShaderManager : public Dali::RefObject
{
public:
  /**
   * @brief Creates a new reference-counted ShaderManager instance.
   *
   * @return An IntrusivePtr owning the newly created ShaderManager
   */
  static ShaderManagerPtr New();

  /**
   * @brief Returns a cached or newly created Dali::Shader matching @p key.
   *
   * @param[in] key Shader configuration key
   * @return A valid Dali::Shader handle
   */
  Dali::Shader ProduceShader(const ShaderKey& key);

protected:
  /**
   * @brief Constructs a new ShaderManager.
   */
  ShaderManager() = default;

  /**
   * @brief Destructor. A reference-counted object may only be deleted via Unreference().
   */
  ~ShaderManager() override = default;

private:
  ShaderManager(const ShaderManager&)            = delete;
  ShaderManager& operator=(const ShaderManager&) = delete;

  std::map<ShaderKey, Dali::Shader> mShaderCache;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
