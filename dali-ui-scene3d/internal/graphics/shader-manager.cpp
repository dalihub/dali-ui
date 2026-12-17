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
#include <algorithm>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/graphics/builtin-shader-extern-gen.h>
#include <dali-ui-scene3d/internal/loader/skinning-details.h>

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
    key.hasTangent      = false;
    key.hasMorphNormal  = false;
    key.hasMorphTangent = false;
  }
  if(!key.hasTangent)
  {
    key.hasMorphTangent = false;
  }

  if(!key.hasSkinning || key.jointSetCount == 0u)
  {
    key.hasSkinning   = false;
    key.jointSetCount = 0u;
  }
  else
  {
    key.jointSetCount = std::min(key.jointSetCount, Loader::Skinning::MAX_JOINT_SETS);
  }

  if(!key.hasMorphPosition && !key.hasMorphNormal && !key.hasMorphTangent)
  {
    key.hasMorphVersion2 = false;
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
  if(key.hasSkinning)
  {
    oss << "#define SKINNING\n";
  }
  if(key.hasMorphPosition)
  {
    oss << "#define MORPH_POSITION\n";
  }
  if(key.hasMorphNormal)
  {
    oss << "#define MORPH_NORMAL\n";
  }
  if(key.hasMorphTangent)
  {
    oss << "#define MORPH_TANGENT\n";
  }
  if(key.hasMorphVersion2)
  {
    oss << "#define MORPH_VERSION_2_0\n";
  }

  return oss.str();
}

void EraseSubstring(std::string& str, std::string_view needle)
{
  const std::size_t pos = str.find(needle);
  if(pos != std::string::npos)
  {
    str.erase(pos, needle.size());
  }
}

void ReplaceTokenLine(std::string& str, std::string_view token, const std::string& replacement)
{
  const std::size_t pos = str.find(token);
  if(pos == std::string::npos)
  {
    return;
  }

  std::size_t lineStart = str.rfind('\n', pos);
  lineStart             = (lineStart == std::string::npos) ? 0u : (lineStart + 1u);
  std::size_t lineEnd   = str.find('\n', pos);
  lineEnd               = (lineEnd == std::string::npos) ? str.size() : (lineEnd + 1u);

  str.replace(lineStart, lineEnd - lineStart, replacement);
}

void ApplySkinningMacros(std::string& vertexSource, const ShaderKey& key)
{
  EraseSubstring(vertexSource, "#define ADD_EXTRA_SKINNING_ATTRIBUTES\n");
  EraseSubstring(vertexSource, "#define ADD_EXTRA_WEIGHTS\n");

  if(key.hasSkinning && key.jointSetCount > 1u)
  {
    std::ostringstream attributes;
    std::ostringstream weights;
    attributes.imbue(std::locale::classic());
    weights.imbue(std::locale::classic());

    for(uint32_t i = 1u; i < key.jointSetCount; ++i)
    {
      attributes << "INPUT highp vec4 aJoints" << i << ";\n";
      attributes << "INPUT highp vec4 aWeights" << i << ";\n";

      weights << "  bone +=\n"
              << "    uBone[int(aJoints" << i << ".x)] * aWeights" << i << ".x +\n"
              << "    uBone[int(aJoints" << i << ".y)] * aWeights" << i << ".y +\n"
              << "    uBone[int(aJoints" << i << ".z)] * aWeights" << i << ".z +\n"
              << "    uBone[int(aJoints" << i << ".w)] * aWeights" << i << ".w;\n";
    }

    ReplaceTokenLine(vertexSource, "ADD_EXTRA_SKINNING_ATTRIBUTES", attributes.str());
    ReplaceTokenLine(vertexSource, "ADD_EXTRA_WEIGHTS", weights.str());
  }
  else
  {
    ReplaceTokenLine(vertexSource, "ADD_EXTRA_SKINNING_ATTRIBUTES", std::string{});
    ReplaceTokenLine(vertexSource, "ADD_EXTRA_WEIGHTS", std::string{});
  }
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
      << (key.hasEmissiveTransform ? 1u : 0u)
      << "_S" << (key.hasSkinning ? key.jointSetCount : 0u)
      << "_M" << (key.hasMorphPosition ? 1u : 0u)
      << (key.hasMorphNormal ? 1u : 0u)
      << (key.hasMorphTangent ? 1u : 0u)
      << (key.hasMorphVersion2 ? 1u : 0u);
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

  const std::string defines      = BuildDefinesBlock(normalizedKey);
  std::string       vertexSource = InjectDefines(SHADER_PBR_SHADER_VERT, defines);
  ApplySkinningMacros(vertexSource, normalizedKey);
  const std::string fragmentSource = InjectDefines(SHADER_PBR_SHADER_FRAG, defines);
  const std::string shaderName     = BuildShaderName(normalizedKey);

  uint32_t hintFlags = Dali::Shader::Hint::NONE;
  if(normalizedKey.alphaMode == Scene3D::Material3D::AlphaMode::BLEND)
  {
    hintFlags |= Dali::Shader::Hint::OUTPUT_IS_TRANSPARENT;
  }
  if(normalizedKey.hasSkinning || normalizedKey.hasMorphPosition)
  {
    hintFlags |= Dali::Shader::Hint::MODIFIES_GEOMETRY;
  }
  const auto hints = static_cast<Dali::Shader::Hint::Value>(hintFlags);

  Dali::Shader shader = Dali::Shader::New(ToDaliStringView(vertexSource),
                                          ToDaliStringView(fragmentSource),
                                          hints,
                                          ToDaliStringView(shaderName));
  mShaderCache.emplace(normalizedKey, shader);
  return shader;
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
