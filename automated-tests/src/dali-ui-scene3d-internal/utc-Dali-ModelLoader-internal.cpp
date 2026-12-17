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

#include <dali-ui-scene3d/internal/graphics/shader-manager.h>
#include <dali-ui-scene3d/internal/loader/blend-shape-details.h>
#include <dali-ui-scene3d/internal/loader/glb-loader-impl.h>
#include <dali-ui-scene3d/internal/loader/gltf2-asset.h>
#include <dali-ui-scene3d/internal/loader/gltf2-util.h>
#include <dali-ui-scene3d/internal/loader/json-reader.h>
#include <dali-ui-scene3d/internal/loader/resource-bundle.h>
#include <dali-ui-scene3d/internal/loader/scene-definition.h>
#include <dali-ui-scene3d/internal/loader/skinning-details.h>
#include <dali-ui-scene3d/internal/loader/utils.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/math/matrix.h>
#include <dali/public-api/math/quaternion.h>

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace Dali;
using namespace Dali::Ui::Scene3D::Loader;

void utc_dali_model_loader_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_model_loader_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
constexpr const char* TEST_RESOURCE_DIR = DALI_UI_SCENE3D_TEST_RESOURCE_DIR;
} // namespace

int UtcDaliModelLoaderGltf2ValidationAndConversionP(void)
{
  UiTestApplication application;

  DALI_TEST_EQUALS(EnsureTrailingSlash(""), std::string(""), TEST_LOCATION);
  DALI_TEST_EQUALS(EnsureTrailingSlash("assets\\sub"), std::string("assets/sub/"), TEST_LOCATION);
  DALI_TEST_EQUALS(EnsureTrailingSlash("assets/sub/"), std::string("assets/sub/"), TEST_LOCATION);
  DALI_TEST_EQUALS(ExtractParentDirectory("model.glb"), std::string(""), TEST_LOCATION);
  DALI_TEST_EQUALS(ExtractParentDirectory("dir\\sub\\model.glb"), std::string("dir/sub/"), TEST_LOCATION);
  DALI_TEST_EQUALS(GetLowercaseExtension("dir.with.dot/noext"), std::string(""), TEST_LOCATION);
  DALI_TEST_EQUALS(GetLowercaseExtension("dir\\MODEL.GLTF"), std::string(".gltf"), TEST_LOCATION);

  DALI_TEST_EQUALS(Gltf2::GetComponentByteSize(Gltf2::ComponentType::INVALID), 0u, TEST_LOCATION);
  DALI_TEST_EQUALS(Gltf2::GetAccessorElementCount(Gltf2::AccessorType::MAT2), 4u, TEST_LOCATION);
  DALI_TEST_EQUALS(Gltf2::GetAccessorElementCount(Gltf2::AccessorType::MAT3), 9u, TEST_LOCATION);
  DALI_TEST_EQUALS(Gltf2::GetAccessorElementCount(Gltf2::AccessorType::MAT4), 16u, TEST_LOCATION);
  DALI_TEST_EQUALS(Gltf2::GetAccessorElementCount(Gltf2::AccessorType::INVALID), 0u, TEST_LOCATION);
  DALI_TEST_CHECK(Gltf2::AccessorTypeFromString("MAT2") == Gltf2::AccessorType::MAT2);
  DALI_TEST_CHECK(Gltf2::AccessorTypeFromString("MAT3") == Gltf2::AccessorType::MAT3);
  DALI_TEST_CHECK(Gltf2::AccessorTypeFromString("MAT4") == Gltf2::AccessorType::MAT4);
  DALI_TEST_CHECK(Gltf2::AccessorTypeFromString("UNKNOWN") == Gltf2::AccessorType::INVALID);

  MaterialAlphaMode alphaMode = MaterialAlphaMode::OPAQUE;
  DALI_TEST_CHECK(!Gltf2::AlphaModeFromString("UNKNOWN_ALPHA", alphaMode));
  DALI_TEST_CHECK(Gltf2::AttributeFromString("COLOR_0") == Gltf2::AttributeSemantic::IGNORED);

  Gltf2::Node mirroredNode;
  float       mirroredMatValues[16] = {
    -2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 3.0f, 4.0f, 5.0f, 1.0f};
  mirroredNode.SetMatrix(Dali::Matrix(mirroredMatValues));
  DALI_TEST_EQUALS(mirroredNode.mScale.x, -2.0f, 0.001f, TEST_LOCATION);

  Gltf2::Node zeroScaleNode;
  float       zeroScaleValues[16] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
  zeroScaleNode.SetMatrix(Dali::Matrix(zeroScaleValues));
  DALI_TEST_EQUALS(zeroScaleNode.mRotation, Dali::Quaternion::IDENTITY, TEST_LOCATION);

  auto expectInvalidDoc = [](const char* jsonText)
  {
    Json::JsonDocument jdoc;
    Gltf2::Document    gdoc;
    if(!jdoc.Parse(jsonText))
    {
      return true;
    }
    return !Gltf2Util::ParseDocument(jdoc, gdoc);
  };

  DALI_TEST_CHECK(expectInvalidDoc("[]"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"scenes": []})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "1.0"}})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "extensionsRequired": ["KHR_draco_mesh_compression"]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 0}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 16}], "bufferViews": [{"buffer": 5, "byteLength": 4}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 16}], "bufferViews": [{"buffer": 0, "byteOffset": 12, "byteLength": 8}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 16}], "bufferViews": [{"buffer": 0, "byteLength": 16}], "accessors": [{"bufferView": 0, "componentType": 5126, "count": 0, "type": "VEC3"}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 64}], "bufferViews": [{"buffer": 0, "byteLength": 64, "byteStride": 4}], "accessors": [{"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 16}], "bufferViews": [{"buffer": 0, "byteLength": 16}], "accessors": [{"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "images": [{"bufferView": 3}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "textures": [{"source": 2}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "materials": [{"pbrMetallicRoughness": {"baseColorTexture": {"index": 2}}}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "meshes": [{"primitives": [{"mode": 99, "attributes": {"POSITION": 0}}]}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 64}], "bufferViews": [{"buffer": 0, "byteLength": 64}], "accessors": [{"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"}], "meshes": [{"primitives": [{"indices": 9, "attributes": {"POSITION": 0}}]}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 64}], "bufferViews": [{"buffer": 0, "byteLength": 64}], "accessors": [{"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"}], "meshes": [{"primitives": [{"indices": 0, "attributes": {"POSITION": 0}}]}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "meshes": [{"primitives": [{"attributes": {"POSITION": 9}}]}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 64}], "bufferViews": [{"buffer": 0, "byteLength": 64}], "accessors": [{"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC2"}], "meshes": [{"primitives": [{"attributes": {"POSITION": 0}}]}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 64}], "bufferViews": [{"buffer": 0, "byteLength": 64}], "accessors": [{"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC2"}], "meshes": [{"primitives": [{"attributes": {"TEXCOORD_0": 0}}]}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "nodes": [{"mesh": 4}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "nodes": [{"children": [4]}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "scene": 2, "scenes": [{"nodes": []}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "scenes": [{"nodes": [5]}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset": {"version": "2.0"}, "nodes": [{"name": 123}]})"));

  const char* const multiRootJson = R"({
    "asset": { "version": "2.0", "generator": "UTC" },
    "buffers": [{ "byteLength": 64 }],
    "bufferViews": [{ "buffer": 0, "byteLength": 64 }],
    "accessors": [
      { "bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3" },
      { "bufferView": 0, "componentType": 5121, "count": 3, "type": "VEC4", "normalized": true }
    ],
    "images": [{ "uri": "checker.png" }],
    "samplers": [
      { "minFilter": 9728, "magFilter": 9728, "wrapS": 33071, "wrapT": 33648 },
      { "minFilter": 9985, "magFilter": 9729 },
      { "minFilter": 9729, "magFilter": 9729 }
    ],
    "textures": [
      { "source": 0, "sampler": 0 },
      { "source": 0, "sampler": 1 },
      { "source": 0, "sampler": 2 },
      { "source": 0 }
    ],
    "materials": [
      { "pbrMetallicRoughness": { "baseColorTexture": { "index": 0 } } },
      { "pbrMetallicRoughness": { "baseColorTexture": { "index": 1 } } },
      { "pbrMetallicRoughness": { "baseColorTexture": { "index": 2 } } },
      { "pbrMetallicRoughness": { "baseColorTexture": { "index": 3 } } }
    ],
    "meshes": [{
      "primitives": [
        { "attributes": { "POSITION": 0, "COLOR_0": 1 }, "material": 0 },
        { "attributes": { "POSITION": 0 }, "material": 1 },
        { "attributes": { "POSITION": 0 }, "material": 2 },
        { "attributes": { "POSITION": 0 }, "material": 3 }
      ]
    }],
    "nodes": [
      { "name": "RootA", "mesh": 0 },
      { "mesh": 0 }
    ],
    "scene": 0,
    "scenes": [{ "nodes": [0, 1] }]
  })";

  Json::JsonDocument multiDocJson;
  Gltf2::Document    multiDoc;
  DALI_TEST_CHECK(multiDocJson.Parse(multiRootJson));
  DALI_TEST_CHECK(Gltf2Util::ParseDocument(multiDocJson, multiDoc));

  {
    ResourceBundle  failNoBinRes;
    SceneDefinition failNoBinScene;
    LoadResult      failNoBin{failNoBinRes, failNoBinScene};
    DALI_TEST_CHECK(!Gltf2Util::ConvertDocumentToLoadResult(multiDoc, TEST_RESOURCE_DIR, nullptr, failNoBin));

    Dali::Vector<uint8_t> shortBin;
    shortBin.Resize(8u);
    ResourceBundle  failShortRes;
    SceneDefinition failShortScene;
    LoadResult      failShortBin{failShortRes, failShortScene};
    DALI_TEST_CHECK(!Gltf2Util::ConvertDocumentToLoadResult(multiDoc, TEST_RESOURCE_DIR, &shortBin, failShortBin));
  }

  {
    Dali::Vector<uint8_t> validBin;
    validBin.Resize(64u, 0u);
    ResourceBundle  multiRes;
    SceneDefinition multiScene;
    LoadResult      multiResult{multiRes, multiScene};
    DALI_TEST_CHECK(Gltf2Util::ConvertDocumentToLoadResult(multiDoc, TEST_RESOURCE_DIR, &validBin, multiResult));
    DALI_TEST_EQUALS(multiResult.mScene.GetRoots().size(), size_t{1u}, TEST_LOCATION);
    DALI_TEST_EQUALS(multiResult.mScene.GetNodeCount(), 3u, TEST_LOCATION);
  }

  const char* const  scenelessJson = R"({
    "asset": { "version": "2.0" },
    "nodes": [
      { "name": "Parent", "children": [1] },
      { "name": "Child" }
    ]
  })";
  Json::JsonDocument scenelessDocJson;
  Gltf2::Document    scenelessDoc;
  DALI_TEST_CHECK(scenelessDocJson.Parse(scenelessJson));
  DALI_TEST_CHECK(Gltf2Util::ParseDocument(scenelessDocJson, scenelessDoc));
  ResourceBundle  scenelessRes;
  SceneDefinition scenelessScene;
  LoadResult      scenelessResult{scenelessRes, scenelessScene};
  DALI_TEST_CHECK(Gltf2Util::ConvertDocumentToLoadResult(scenelessDoc, TEST_RESOURCE_DIR, nullptr, scenelessResult));
  DALI_TEST_EQUALS(scenelessResult.mScene.GetNodeCount(), 3u, TEST_LOCATION);
  END_TEST;
}

int UtcDaliModelLoaderGlbEdgeCasesP(void)
{
  UiTestApplication application;

  auto writeGlbBytes = [](const std::string& path, const std::vector<uint8_t>& bytes)
  {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  };
  auto appendU32 = [](std::vector<uint8_t>& buf, uint32_t v)
  {
    const uint8_t b[4] = {
      static_cast<uint8_t>(v & 0xFFu),
      static_cast<uint8_t>((v >> 8u) & 0xFFu),
      static_cast<uint8_t>((v >> 16u) & 0xFFu),
      static_cast<uint8_t>((v >> 24u) & 0xFFu)};
    buf.insert(buf.end(), b, b + 4);
  };

  const std::string tmpValidExtGlb = (std::filesystem::temp_directory_path() / "dali_scene3d_utc_ext.glb").string();
  const std::string tmpBadGlb      = (std::filesystem::temp_directory_path() / "dali_scene3d_utc_bad.glb").string();

  {
    std::string jsonPayload = R"({"asset":{"version":"2.0"},"nodes":[{"name":"N"}],"scenes":[{"nodes":[0]}],"scene":0})";
    while(jsonPayload.size() % 4u != 0u)
    {
      jsonPayload.push_back('\0');
    }
    jsonPayload.append(4u, '\0');

    std::vector<uint8_t> bytes;
    const uint32_t       extLen   = 4u;
    const uint32_t       totalLen = 12u + 8u + static_cast<uint32_t>(jsonPayload.size()) + 8u + extLen;
    appendU32(bytes, 0x46546C67u);
    appendU32(bytes, 2u);
    appendU32(bytes, totalLen);
    appendU32(bytes, static_cast<uint32_t>(jsonPayload.size()));
    appendU32(bytes, 0x4E4F534Au);
    bytes.insert(bytes.end(), jsonPayload.begin(), jsonPayload.end());
    appendU32(bytes, extLen);
    appendU32(bytes, 0x54534554u);
    appendU32(bytes, 0u);
    writeGlbBytes(tmpValidExtGlb, bytes);

    GlbLoaderImpl   loader;
    ResourceBundle  rb;
    SceneDefinition sd;
    LoadResult      res{rb, sd};
    DALI_TEST_CHECK(loader.LoadModel(Dali::String(tmpValidExtGlb.c_str()), res));
    DALI_TEST_EQUALS(res.mScene.GetNodeCount(), 1u, TEST_LOCATION);
  }

  auto testMalformedGlb = [&](const std::vector<uint8_t>& bytes)
  {
    writeGlbBytes(tmpBadGlb, bytes);
    GlbLoaderImpl   loader;
    ResourceBundle  rb;
    SceneDefinition sd;
    LoadResult      res{rb, sd};
    DALI_TEST_CHECK(!loader.LoadModel(Dali::String(tmpBadGlb.c_str()), res));
  };

  {
    const std::string    j = R"({"asset":{"version":"2.0"}} )";
    std::vector<uint8_t> b;
    appendU32(b, 0x46546C67u);
    appendU32(b, 2u);
    appendU32(b, 12u + 8u + static_cast<uint32_t>(j.size()) + 4u);
    appendU32(b, static_cast<uint32_t>(j.size()));
    appendU32(b, 0x4E4F534Au);
    b.insert(b.end(), j.begin(), j.end());
    appendU32(b, 0u);
    testMalformedGlb(b);
  }
  {
    const std::string    j = R"({"asset":{"version":"2.0"}} )";
    std::vector<uint8_t> b;
    appendU32(b, 0x46546C67u);
    appendU32(b, 2u);
    appendU32(b, 12u + 8u + static_cast<uint32_t>(j.size()) + 8u + 4u);
    appendU32(b, static_cast<uint32_t>(j.size()));
    appendU32(b, 0x4E4F534Au);
    b.insert(b.end(), j.begin(), j.end());
    appendU32(b, 4u);
    appendU32(b, 0x4E4F534Au);
    appendU32(b, 0u);
    testMalformedGlb(b);
  }
  {
    const std::string    j = R"({"asset":{"version":"2.0"}} )";
    std::vector<uint8_t> b;
    appendU32(b, 0x46546C67u);
    appendU32(b, 2u);
    appendU32(b, 12u + 8u + static_cast<uint32_t>(j.size()) + 8u + 4u + 8u + 4u);
    appendU32(b, static_cast<uint32_t>(j.size()));
    appendU32(b, 0x4E4F534Au);
    b.insert(b.end(), j.begin(), j.end());
    appendU32(b, 4u);
    appendU32(b, 0x54534554u);
    appendU32(b, 0u);
    appendU32(b, 4u);
    appendU32(b, 0x004E4942u);
    appendU32(b, 0u);
    testMalformedGlb(b);
  }
  {
    const std::string    badJson = "{bad";
    std::vector<uint8_t> b;
    appendU32(b, 0x46546C67u);
    appendU32(b, 2u);
    appendU32(b, 12u + 8u + 4u);
    appendU32(b, 4u);
    appendU32(b, 0x4E4F534Au);
    b.insert(b.end(), badJson.begin(), badJson.end());
    testMalformedGlb(b);
  }
  {
    const std::string    v1Json = R"({"asset":{"version":"1.0"}} )";
    std::vector<uint8_t> b;
    appendU32(b, 0x46546C67u);
    appendU32(b, 2u);
    appendU32(b, 12u + 8u + static_cast<uint32_t>(v1Json.size()));
    appendU32(b, static_cast<uint32_t>(v1Json.size()));
    appendU32(b, 0x4E4F534Au);
    b.insert(b.end(), v1Json.begin(), v1Json.end());
    testMalformedGlb(b);
  }

  std::remove(tmpValidExtGlb.c_str());
  std::remove(tmpBadGlb.c_str());
  END_TEST;
}

int UtcDaliModelLoaderSkinningMorphAndSparseValidationP(void)
{
  UiTestApplication application;

  // 1. ParseAttributeKey coverage for JOINTS_n and WEIGHTS_n
  {
    Gltf2::AttributeSemantic sem = Gltf2::AttributeSemantic::IGNORED;
    uint32_t                 idx = 99u;

    Gltf2::ParseAttributeKey("JOINTS_0", sem, idx);
    DALI_TEST_CHECK(sem == Gltf2::AttributeSemantic::JOINTS);
    DALI_TEST_EQUALS(idx, 0u, TEST_LOCATION);

    Gltf2::ParseAttributeKey("JOINTS_3", sem, idx);
    DALI_TEST_CHECK(sem == Gltf2::AttributeSemantic::JOINTS);
    DALI_TEST_EQUALS(idx, 3u, TEST_LOCATION);

    Gltf2::ParseAttributeKey("WEIGHTS_0", sem, idx);
    DALI_TEST_CHECK(sem == Gltf2::AttributeSemantic::WEIGHTS);
    DALI_TEST_EQUALS(idx, 0u, TEST_LOCATION);

    Gltf2::ParseAttributeKey("WEIGHTS_2", sem, idx);
    DALI_TEST_CHECK(sem == Gltf2::AttributeSemantic::WEIGHTS);
    DALI_TEST_EQUALS(idx, 2u, TEST_LOCATION);

    // Valid glTF set index >= MAX_JOINT_SETS is still parsed as JOINTS (clamped at mesh conversion),
    // while empty or leading-zero suffixes fall back to IGNORED per glTF 2.0 regex ^(0|[1-9][0-9]*)$.
    Gltf2::ParseAttributeKey("JOINTS_4", sem, idx);
    DALI_TEST_CHECK(sem == Gltf2::AttributeSemantic::JOINTS);
    DALI_TEST_EQUALS(idx, 4u, TEST_LOCATION);

    Gltf2::ParseAttributeKey("JOINTS_", sem, idx);
    DALI_TEST_CHECK(sem == Gltf2::AttributeSemantic::IGNORED);

    Gltf2::ParseAttributeKey("WEIGHTS_01", sem, idx);
    DALI_TEST_CHECK(sem == Gltf2::AttributeSemantic::IGNORED);

    Gltf2::ParseAttributeKey("JOINTS_abc", sem, idx);
    DALI_TEST_CHECK(sem == Gltf2::AttributeSemantic::IGNORED);

    Gltf2::ParseAttributeKey("JOINTS_99999999999", sem, idx);
    DALI_TEST_CHECK(sem == Gltf2::AttributeSemantic::IGNORED);
  }

  // 2. ShaderManager macro generation for multi-set skinning, UNIFORM_BLOCK Bones, and morph targets
  {
    auto shaderManager = Dali::Ui::Scene3D::Internal::ShaderManager::New();

    Dali::Ui::Scene3D::Internal::ShaderKey skinKey1;
    skinKey1.hasNormal     = true;
    skinKey1.hasTexCoord   = true;
    skinKey1.hasTangent    = true;
    skinKey1.hasSkinning   = true;
    skinKey1.jointSetCount = 1u;

    Dali::Ui::Scene3D::Internal::ShaderKey skinKey3 = skinKey1;
    skinKey3.jointSetCount                          = 3u;

    Dali::Ui::Scene3D::Internal::ShaderKey morphSkinKey = skinKey3;
    morphSkinKey.hasMorphPosition                       = true;
    morphSkinKey.hasMorphNormal                         = true;
    morphSkinKey.hasMorphTangent                        = true;
    morphSkinKey.hasMorphVersion2                       = true;

    Shader shader1     = shaderManager->ProduceShader(skinKey1);
    Shader shader3     = shaderManager->ProduceShader(skinKey3);
    Shader shaderMorph = shaderManager->ProduceShader(morphSkinKey);
    DALI_TEST_CHECK(shader1);
    DALI_TEST_CHECK(shader3);
    DALI_TEST_CHECK(shaderMorph);
    DALI_TEST_CHECK(shader1 != shader3);
    DALI_TEST_CHECK(shader3 != shaderMorph);
  }

  // 3. Invalid sparse, skin, morph target, and weights validation checks
  auto expectInvalidDoc = [](const char* jsonText)
  {
    Json::JsonDocument jdoc;
    Gltf2::Document    gdoc;
    if(!jdoc.Parse(jsonText))
    {
      return true;
    }
    return !Gltf2Util::ParseDocument(jdoc, gdoc);
  };

  // Sparse count > accessor count
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset": {"version": "2.0"},
    "buffers": [{"byteLength": 128}],
    "bufferViews": [{"buffer": 0, "byteLength": 64}, {"buffer": 0, "byteOffset": 64, "byteLength": 64}],
    "accessors": [{
      "componentType": 5126, "count": 3, "type": "VEC3",
      "sparse": {
        "count": 4,
        "indices": {"bufferView": 0, "componentType": 5123},
        "values": {"bufferView": 1}
      }
    }]
  })"));

  // Sparse invalid index componentType (FLOAT = 5126)
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset": {"version": "2.0"},
    "buffers": [{"byteLength": 128}],
    "bufferViews": [{"buffer": 0, "byteLength": 64}, {"buffer": 0, "byteOffset": 64, "byteLength": 64}],
    "accessors": [{
      "componentType": 5126, "count": 3, "type": "VEC3",
      "sparse": {
        "count": 1,
        "indices": {"bufferView": 0, "componentType": 5126},
        "values": {"bufferView": 1}
      }
    }]
  })"));

  // JOINTS_0 with signed BYTE componentType (5120, invalid)
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset": {"version": "2.0"},
    "buffers": [{"byteLength": 128}],
    "bufferViews": [{"buffer": 0, "byteLength": 128}],
    "accessors": [
      {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"},
      {"bufferView": 0, "componentType": 5120, "count": 3, "type": "VEC4"}
    ],
    "meshes": [{"primitives": [{"attributes": {"POSITION": 0, "JOINTS_0": 1}}]}]
  })"));

  // WEIGHTS_0 with unnormalized UNSIGNED_BYTE
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset": {"version": "2.0"},
    "buffers": [{"byteLength": 128}],
    "bufferViews": [{"buffer": 0, "byteLength": 128}],
    "accessors": [
      {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"},
      {"bufferView": 0, "componentType": 5121, "count": 3, "type": "VEC4", "normalized": false}
    ],
    "meshes": [{"primitives": [{"attributes": {"POSITION": 0, "WEIGHTS_0": 1}}]}]
  })"));

  // Skin with empty joints or out-of-range joint node
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset": {"version": "2.0"},
    "nodes": [{"name": "J0"}],
    "skins": [{"joints": []}]
  })"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset": {"version": "2.0"},
    "nodes": [{"name": "J0"}],
    "skins": [{"joints": [5]}]
  })"));

  // Node referencing out-of-range skin
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset": {"version": "2.0"},
    "nodes": [{"skin": 2}]
  })"));

  // Morph target with mismatched vertex count
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset": {"version": "2.0"},
    "buffers": [{"byteLength": 128}],
    "bufferViews": [{"buffer": 0, "byteLength": 128}],
    "accessors": [
      {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"},
      {"bufferView": 0, "componentType": 5126, "count": 2, "type": "VEC3"}
    ],
    "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "targets": [{"POSITION": 1}]}]}]
  })"));

  // 4. > 256 joints clamping + unvisited joint subtree conversion
  {
    std::string jointsList;
    std::string nodesList = R"({"name": "SkinnedMeshNode", "mesh": 0, "skin": 0})";
    for(uint32_t j = 0u; j < 260u; ++j)
    {
      if(j > 0u)
      {
        jointsList += ",";
      }
      jointsList += std::to_string(j + 1u);
      nodesList += R"(, {"name": "Joint)" + std::to_string(j) + R"("})";
    }

    const std::string manyJointsJson =
      R"({"asset": {"version": "2.0"}, "buffers": [{"byteLength": 128}], "bufferViews": [{"buffer": 0, "byteLength": 128}], "accessors": [)"
      R"({"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"},)"
      R"({"bufferView": 0, "componentType": 5123, "count": 3, "type": "VEC4"},)"
      R"({"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC4"}],)"
      R"("meshes": [{"primitives": [{"attributes": {"POSITION": 0, "JOINTS_0": 1, "WEIGHTS_0": 2}}]}],)"
      R"("nodes": [)" +
      nodesList + R"(], "skins": [{"joints": [)" + jointsList + R"(]}], "scene": 0, "scenes": [{"nodes": [0]}]})";

    Json::JsonDocument jdoc;
    Gltf2::Document    gdoc;
    DALI_TEST_CHECK(jdoc.Parse(manyJointsJson.c_str()));
    DALI_TEST_CHECK(Gltf2Util::ParseDocument(jdoc, gdoc));

    Dali::Vector<uint8_t> bin;
    bin.Resize(128u, 0u);
    ResourceBundle  rb;
    SceneDefinition sd;
    LoadResult      res{rb, sd};
    DALI_TEST_CHECK(Gltf2Util::ConvertDocumentToLoadResult(gdoc, TEST_RESOURCE_DIR, &bin, res));
    DALI_TEST_EQUALS(res.mResources.mSkeletons.size(), size_t{1u}, TEST_LOCATION);
    DALI_TEST_EQUALS(res.mResources.mSkeletons[0].mJoints.size(), static_cast<size_t>(Skinning::MAX_JOINTS), TEST_LOCATION);
    // Unvisited joint nodes outside scenes[0].nodes must also be instantiated into SceneDefinition!
    DALI_TEST_CHECK(res.mScene.GetNodeCount() > 260u);
  }

  // 5. Additional validation & MeshDefinition negative/edge cases
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset":{"version":"2.0"},"accessors":[{"bufferView":9,"componentType":5126,"count":1,"type":"VEC3"}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset":{"version":"2.0"},"buffers":[{"byteLength":16}],
    "bufferViews":[{"buffer":0,"byteLength":2},{"buffer":0,"byteOffset":4,"byteLength":12}],
    "accessors":[{"componentType":5126,"count":3,"type":"VEC3","sparse":{"count":2,"indices":{"bufferView":0,"byteOffset":2,"componentType":5123},"values":{"bufferView":1}}}]
  })"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset":{"version":"2.0"},"buffers":[{"byteLength":16}],
    "bufferViews":[{"buffer":0,"byteLength":8}],
    "accessors":[{"componentType":5126,"count":3,"type":"VEC3","sparse":{"count":1,"indices":{"bufferView":0,"componentType":5123},"values":{"bufferView":5}}}]
  })"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset":{"version":"2.0"},"buffers":[{"byteLength":16}],
    "bufferViews":[{"buffer":0,"byteLength":8},{"buffer":0,"byteOffset":8,"byteLength":8}],
    "accessors":[{"componentType":5126,"count":3,"type":"VEC3","sparse":{"count":1,"indices":{"bufferView":0,"componentType":5123},"values":{"bufferView":1,"byteOffset":4}}}]
  })"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset":{"version":"2.0"},"buffers":[{"byteLength":64}],"bufferViews":[{"buffer":0,"byteLength":64}],
    "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"}],
    "meshes":[{"weights":[0.5],"primitives":[{"attributes":{"POSITION":0},"targets":[{"POSITION":0},{"POSITION":0}]}]}]
  })"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({"asset":{"version":"2.0"},"nodes":[{}],"skins":[{"joints":[0],"inverseBindMatrices":9}]})"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset":{"version":"2.0"},"buffers":[{"byteLength":64}],"bufferViews":[{"buffer":0,"byteLength":64}],
    "accessors":[{"bufferView":0,"componentType":5126,"count":1,"type":"VEC4"}],
    "nodes":[{}],"skins":[{"joints":[0],"inverseBindMatrices":0}]
  })"));
  DALI_TEST_CHECK(expectInvalidDoc(R"({
    "asset":{"version":"2.0"},"buffers":[{"byteLength":64}],"bufferViews":[{"buffer":0,"byteLength":64}],
    "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"}],
    "meshes":[{"primitives":[{"attributes":{"POSITION":0},"targets":[{"POSITION":0},{"POSITION":0}]}]}],
    "nodes":[{"mesh":0,"weights":[0.5]}]
  })"));

  // Non-object mesh extras + scene-less skin joint root insertion
  {
    const char* sceneLessSkinJson = R"({
      "asset":{"version":"2.0"},"buffers":[{"byteLength":64}],"bufferViews":[{"buffer":0,"byteLength":64}],
      "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"}],
      "meshes":[{"extras":123,"primitives":[{"attributes":{"POSITION":0}}]}],
      "nodes":[{"name":"IsolatedJoint"}],
      "skins":[{"joints":[0]}]
    })";
    Json::JsonDocument jdoc;
    Gltf2::Document    gdoc;
    DALI_TEST_CHECK(jdoc.Parse(sceneLessSkinJson));
    DALI_TEST_CHECK(Gltf2Util::ParseDocument(jdoc, gdoc));
    Dali::Vector<uint8_t> bin;
    bin.Resize(64u, 0u);
    ResourceBundle  rb;
    SceneDefinition sd;
    LoadResult      res{rb, sd};
    DALI_TEST_CHECK(Gltf2Util::ConvertDocumentToLoadResult(gdoc, TEST_RESOURCE_DIR, &bin, res));
  }

  // Direct MeshDefinition::LoadRaw edge cases (U32 attribute, out-of-range sparse index, oversized morph, mismatched joint/morph counts)
  {
    Dali::Vector<uint8_t> rawBuf;
    rawBuf.Resize(128u, 0u);
    // Put sparse index = 9 at offset 64 (>= vertexCount 3)
    rawBuf[64u] = 9u;
    std::vector<BufferDefinition> buffers;
    buffers.emplace_back(std::move(rawBuf));

    MeshDefinition::Accessor validPos;
    validPos.mBufferIdx        = 0u;
    validPos.mCount            = 3u;
    validPos.mComponentCount   = 3u;
    validPos.mComponentStorage = MeshDefinition::ComponentStorage::FLOAT;

    // U32 dense POSITION fails DecodeRawToFloatBytes
    {
      MeshDefinition          md;
      MeshDefinition::RawData raw;
      md.mPositions                   = validPos;
      md.mPositions.mComponentStorage = MeshDefinition::ComponentStorage::U32;
      DALI_TEST_CHECK(!md.LoadRaw(buffers, raw));

      md.mPositions.mBufferIdx = INVALID_INDEX;
      md.mPositions.mHasSparse = true;
      md.mPositions.mSparse.mCount = 1u;
      DALI_TEST_CHECK(!md.LoadRaw(buffers, raw));
    }

    // Out-of-range sparse targetIndex >= mCount fails DecodeFloatAttribute
    {
      MeshDefinition          md;
      MeshDefinition::RawData raw;
      md.mPositions                              = validPos;
      md.mPositions.mHasSparse                   = true;
      md.mPositions.mSparse.mCount               = 1u;
      md.mPositions.mSparse.mIndicesBufferIdx    = 0u;
      md.mPositions.mSparse.mIndicesByteOffset   = 64u;
      md.mPositions.mSparse.mIndicesStorage      = MeshDefinition::ComponentStorage::U8;
      md.mPositions.mSparse.mValuesBufferIdx     = 0u;
      md.mPositions.mSparse.mValuesByteOffset    = 0u;
      DALI_TEST_CHECK(!md.LoadRaw(buffers, raw));
    }

    // Mismatched JOINTS_0 / WEIGHTS_0 component counts fail LoadRaw
    {
      MeshDefinition          md;
      MeshDefinition::RawData raw;
      md.mPositions = validPos;
      MeshDefinition::Accessor badJoint = validPos; // componentCount == 3 != 4
      MeshDefinition::Accessor okWeight = validPos;
      okWeight.mComponentCount          = 4u;
      md.mJoints.push_back(badJoint);
      md.mWeights.push_back(okWeight);
      DALI_TEST_CHECK(!md.LoadRaw(buffers, raw));

      md.mJoints[0].mComponentCount  = 4u;
      md.mWeights[0].mComponentCount = 3u;
      DALI_TEST_CHECK(!md.LoadRaw(buffers, raw));
    }

    // Mismatched morph POSITION / NORMAL / TANGENT deltas fail DecodeBlendShapes
    {
      MeshDefinition          md;
      MeshDefinition::RawData raw;
      md.mPositions = validPos;
      md.mNormals   = validPos;
      md.mTangents  = validPos;

      MeshDefinition::BlendShapeTarget t;
      t.mDeltas                = validPos;
      t.mDeltas.mComponentCount = 2u;
      md.mBlendShapes.push_back(t);
      DALI_TEST_CHECK(!md.LoadRaw(buffers, raw));

      md.mBlendShapes[0].mDeltas                 = validPos;
      md.mBlendShapes[0].mNormals                = validPos;
      md.mBlendShapes[0].mNormals.mComponentCount = 2u;
      DALI_TEST_CHECK(!md.LoadRaw(buffers, raw));

      md.mBlendShapes[0].mNormals                 = validPos;
      md.mBlendShapes[0].mTangents                = validPos;
      md.mBlendShapes[0].mTangents.mComponentCount = 2u;
      DALI_TEST_CHECK(!md.LoadRaw(buffers, raw));
    }
  }

  END_TEST;
}
