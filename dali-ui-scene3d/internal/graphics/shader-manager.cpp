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

using Dali::Integration::ToDaliStringView;

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
std::string BuildVertexShaderSource(const ShaderKey& key)
{
  std::ostringstream oss;
  oss.imbue(std::locale::classic());
  oss << "//@name scene3d-base-color.vert\n\n"
      << "//@version 100\n\n"
      << "precision highp float;\n\n"
      << "INPUT highp vec3 aPosition;\n";
  if(key.hasBaseColorTexture)
  {
    oss << "INPUT highp vec2 aTexCoord;\n"
        << "OUTPUT highp vec2 vTexCoord;\n";
  }
  oss << "\nUNIFORM_BLOCK VertBlock\n{\n"
      << "  UNIFORM highp mat4 uMvpMatrix;\n";
  if(key.hasBaseColorTexture && key.hasTextureTransform)
  {
    oss << "  UNIFORM highp mat3 uBaseColorTextureTransform;\n";
  }
  oss << "};\n\n"
      << "void main()\n{\n";
  if(key.hasBaseColorTexture)
  {
    if(key.hasTextureTransform)
    {
      oss << "  vTexCoord = vec2(uBaseColorTextureTransform * vec3(aTexCoord, 1.0));\n";
    }
    else
    {
      oss << "  vTexCoord = aTexCoord;\n";
    }
  }
  oss << "  gl_Position = uMvpMatrix * vec4(aPosition, 1.0);\n"
      << "}\n";
  return oss.str();
}

std::string BuildFragmentShaderSource(const ShaderKey& key)
{
  std::ostringstream oss;
  oss.imbue(std::locale::classic());
  oss << "//@name scene3d-base-color.frag\n\n"
      << "//@version 100\n\n"
      << "precision highp float;\n\n";
  if(key.hasBaseColorTexture)
  {
    oss << "INPUT highp vec2 vTexCoord;\n"
        << "UNIFORM sampler2D sBaseColor;\n\n";
  }
  oss << "UNIFORM_BLOCK FragBlock\n{\n"
      << "  UNIFORM lowp vec4 uColor;\n"
      << "  UNIFORM lowp vec4 uBaseColorFactor;\n";
  if(key.alphaMode == Scene3D::Material3D::AlphaMode::MASK)
  {
    oss << "  UNIFORM highp float uAlphaCutoff;\n";
  }
  oss << "};\n\n"
      << "void main()\n{\n";
  if(key.hasBaseColorTexture)
  {
    oss << "  lowp vec4 baseColor = TEXTURE(sBaseColor, vTexCoord) * uBaseColorFactor;\n";
  }
  else
  {
    oss << "  lowp vec4 baseColor = uBaseColorFactor;\n";
  }

  if(key.alphaMode == Scene3D::Material3D::AlphaMode::MASK)
  {
    oss << "  if(baseColor.a < uAlphaCutoff)\n"
        << "  {\n"
        << "    discard;\n"
        << "  }\n"
        << "  baseColor.a = 1.0;\n";
  }
  else if(key.alphaMode == Scene3D::Material3D::AlphaMode::OPAQUE)
  {
    oss << "  baseColor.a = 1.0;\n";
  }

  oss << "  gl_FragColor = baseColor * uColor;\n"
      << "}\n";
  return oss.str();
}

std::string BuildShaderName(const ShaderKey& key)
{
  std::ostringstream oss;
  oss.imbue(std::locale::classic());
  oss << "SCENE3D_BASE_COLOR_A" << static_cast<uint32_t>(key.alphaMode)
      << "_T" << (key.hasBaseColorTexture ? 1u : 0u)
      << "_X" << (key.hasTextureTransform ? 1u : 0u);
  return oss.str();
}
} // namespace

ShaderManagerPtr ShaderManager::New()
{
  return ShaderManagerPtr(new ShaderManager());
}

Dali::Shader ShaderManager::ProduceShader(const ShaderKey& key)
{
  ShaderKey normalizedKey = key;
  if(!normalizedKey.hasBaseColorTexture)
  {
    normalizedKey.hasTextureTransform = false;
  }

  auto iter = mShaderCache.find(normalizedKey);
  if(iter != mShaderCache.end())
  {
    return iter->second;
  }

  const std::string vertexSource   = BuildVertexShaderSource(normalizedKey);
  const std::string fragmentSource = BuildFragmentShaderSource(normalizedKey);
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
