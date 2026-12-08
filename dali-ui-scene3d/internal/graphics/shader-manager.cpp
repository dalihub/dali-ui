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
#include <dali-ui-scene3d/internal/graphics/shader-manager.h>

// EXTERNAL INCLUDES
#include <dali/integration-api/string-utils.h>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/graphics/builtin-shader-extern-gen.h>

using Dali::Integration::ToDaliStringView;

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
constexpr std::string_view VERSION_TAG = "//@version 100\n";

ShaderKey NormalizeShaderKey(ShaderKey key)
{
  if(!key.hasTexCoord)
  {
    key.hasBaseColorTexture           = false;
    key.hasBaseColorTransform         = false;
    key.hasMetallicRoughnessTexture   = false;
    key.hasMetallicRoughnessTransform = false;
    key.hasNormalTexture              = false;
    key.hasNormalTransform            = false;
    key.hasOcclusionTexture           = false;
    key.hasOcclusionTransform         = false;
    key.hasEmissiveTexture            = false;
    key.hasEmissiveTransform          = false;
  }

  if(!key.hasBaseColorTexture)
  {
    key.hasBaseColorTransform = false;
  }
  if(!key.hasMetallicRoughnessTexture)
  {
    key.hasMetallicRoughnessTransform = false;
  }
  if(!key.hasNormalTexture)
  {
    key.hasNormalTransform = false;
  }
  if(!key.hasOcclusionTexture)
  {
    key.hasOcclusionTransform = false;
  }
  if(!key.hasEmissiveTexture)
  {
    key.hasEmissiveTransform = false;
  }
  if(!key.hasNormal)
  {
    key.hasTangent = false;
  }

  return key;
}

std::string BuildDefinesBlock(const ShaderKey& key)
{
  std::ostringstream oss;
  oss.imbue(std::locale::classic());

  switch(key.alphaMode)
  {
    case Scene3D::Material3D::AlphaMode::MASK:
      oss << "#define ALPHA_MODE_MASK\n";
      break;
    case Scene3D::Material3D::AlphaMode::BLEND:
      oss << "#define ALPHA_MODE_BLEND\n";
      break;
    case Scene3D::Material3D::AlphaMode::OPAQUE:
    default:
      oss << "#define ALPHA_MODE_OPAQUE\n";
      break;
  }

  if(key.hasNormal)
  {
    oss << "#define HAS_NORMAL\n";
  }
  if(key.hasTangent)
  {
    oss << "#define HAS_TANGENT\n";
  }
  if(key.hasTexCoord)
  {
    oss << "#define HAS_TEXCOORD\n";
  }
  if(key.hasBaseColorTexture)
  {
    oss << "#define HAS_BASE_COLOR_TEXTURE\n";
  }
  if(key.hasBaseColorTransform)
  {
    oss << "#define HAS_BASE_COLOR_TRANSFORM\n";
  }
  if(key.hasMetallicRoughnessTexture)
  {
    oss << "#define HAS_METALLIC_ROUGHNESS_TEXTURE\n";
  }
  if(key.hasMetallicRoughnessTransform)
  {
    oss << "#define HAS_METALLIC_ROUGHNESS_TRANSFORM\n";
  }
  if(key.hasNormalTexture)
  {
    oss << "#define HAS_NORMAL_TEXTURE\n";
  }
  if(key.hasNormalTransform)
  {
    oss << "#define HAS_NORMAL_TRANSFORM\n";
  }
  if(key.hasOcclusionTexture)
  {
    oss << "#define HAS_OCCLUSION_TEXTURE\n";
  }
  if(key.hasOcclusionTransform)
  {
    oss << "#define HAS_OCCLUSION_TRANSFORM\n";
  }
  if(key.hasEmissiveTexture)
  {
    oss << "#define HAS_EMISSIVE_TEXTURE\n";
  }
  if(key.hasEmissiveTransform)
  {
    oss << "#define HAS_EMISSIVE_TRANSFORM\n";
  }

  return oss.str();
}

std::string InjectDefines(std::string_view source, const std::string& defines)
{
  std::string result;
  result.reserve(source.size() + defines.size() + 1u);

  const std::size_t pos = source.find(VERSION_TAG);
  if(pos != std::string_view::npos)
  {
    const std::size_t insertPos = pos + VERSION_TAG.size();
    result.append(source.substr(0u, insertPos));
    result.append(defines);
    result.append(source.substr(insertPos));
  }
  else
  {
    result.append(defines);
    result.append(source);
  }
  return result;
}

std::string BuildShaderName(const ShaderKey& key)
{
  std::ostringstream oss;
  oss.imbue(std::locale::classic());
  oss << "SCENE3D_PBR_A" << static_cast<uint32_t>(key.alphaMode)
      << "_G" << (key.hasNormal ? 1u : 0u)
      << (key.hasTangent ? 1u : 0u)
      << (key.hasTexCoord ? 1u : 0u)
      << "_T" << (key.hasBaseColorTexture ? 1u : 0u)
      << (key.hasMetallicRoughnessTexture ? 1u : 0u)
      << (key.hasNormalTexture ? 1u : 0u)
      << (key.hasOcclusionTexture ? 1u : 0u)
      << (key.hasEmissiveTexture ? 1u : 0u)
      << "_X" << (key.hasBaseColorTransform ? 1u : 0u)
      << (key.hasMetallicRoughnessTransform ? 1u : 0u)
      << (key.hasNormalTransform ? 1u : 0u)
      << (key.hasOcclusionTransform ? 1u : 0u)
      << (key.hasEmissiveTransform ? 1u : 0u);
  return oss.str();
}
} // namespace

ShaderManagerPtr ShaderManager::New()
{
  return ShaderManagerPtr(new ShaderManager());
}

Dali::Shader ShaderManager::ProduceShader(const ShaderKey& key)
{
  const ShaderKey normalizedKey = NormalizeShaderKey(key);

  auto iter = mShaderCache.find(normalizedKey);
  if(iter != mShaderCache.end())
  {
    return iter->second;
  }

  const std::string defines        = BuildDefinesBlock(normalizedKey);
  const std::string vertexSource   = InjectDefines(SHADER_PBR_SHADER_VERT, defines);
  const std::string fragmentSource = InjectDefines(SHADER_PBR_SHADER_FRAG, defines);
  const std::string shaderName     = BuildShaderName(normalizedKey);
  const auto        hints          = (normalizedKey.alphaMode == Scene3D::Material3D::AlphaMode::BLEND)
                                       ? Dali::Shader::Hint::OUTPUT_IS_TRANSPARENT
                                       : Dali::Shader::Hint::NONE;

  Dali::Shader shader = Dali::Shader::New(ToDaliStringView(vertexSource),
                                          ToDaliStringView(fragmentSource),
                                          hints,
                                          ToDaliStringView(shaderName));
  mShaderCache.emplace(normalizedKey, shader);
  return shader;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
