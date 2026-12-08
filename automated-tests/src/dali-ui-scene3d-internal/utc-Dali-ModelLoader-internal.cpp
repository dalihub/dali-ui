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

#include <dali-ui-scene3d/internal/loader/glb-loader-impl.h>
#include <dali-ui-scene3d/internal/loader/gltf2-asset.h>
#include <dali-ui-scene3d/internal/loader/gltf2-util.h>
#include <dali-ui-scene3d/internal/loader/json-reader.h>
#include <dali-ui-scene3d/internal/loader/resource-bundle.h>
#include <dali-ui-scene3d/internal/loader/scene-definition.h>
#include <dali-ui-scene3d/internal/loader/utils.h>
#include <dali-ui-test-suite-utils.h>
#include <dali/public-api/common/dali-string.h>
#include <dali/public-api/common/dali-vector.h>
#include <dali/public-api/math/matrix.h>
#include <dali/public-api/math/quaternion.h>

#include <cstdint>
#include <cstdio>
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

  const std::string tmpValidExtGlb = "/tmp/dali_scene3d_utc_ext.glb";
  const std::string tmpBadGlb      = "/tmp/dali_scene3d_utc_bad.glb";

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
