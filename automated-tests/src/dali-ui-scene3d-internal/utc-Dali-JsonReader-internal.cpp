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

#include <dali-ui-scene3d/internal/loader/json-reader.h>
#include <dali-ui-test-suite-utils.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

using namespace Dali;
using namespace Dali::Ui::Scene3D::Loader;

void utc_dali_json_reader_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_json_reader_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

namespace
{
enum class SampleJsonMode : uint32_t
{
  FIRST  = 0u,
  SECOND = 2u
};

struct NestedJsonChild
{
  int32_t     id{0};
  std::string label;
};

NestedJsonChild ReadNestedJsonChild(const Json::Node& node)
{
  static const auto reader = []()
  {
    Json::Reader<NestedJsonChild> r;
    r.RegisterMember("id", &Json::Read::Number<int32_t>, &NestedJsonChild::id)
      .RegisterMember("label", &Json::Read::String, &NestedJsonChild::label);
    return r;
  }();

  NestedJsonChild out;
  reader.ReadObject(node, out);
  return out;
}

struct SampleJsonObject
{
  bool                 flag{false};
  bool                 intFlag{false};
  int32_t              count{0};
  float                ratio{0.0f};
  float                intAsFloat{0.0f};
  SampleJsonMode       mode{SampleJsonMode::FIRST};
  std::string          title;
  std::string          subtitle;
  std::vector<int32_t> values;
  NestedJsonChild      nested;

  void SetSubtitle(const std::string& text)
  {
    subtitle = text;
  }
};
} // namespace

int UtcDaliJsonReaderParseAndDeserializeP(void)
{
  UiTestApplication application;

  Json::JsonDocument emptyDoc;
  DALI_TEST_CHECK(emptyDoc.GetRoot() == nullptr);
  DALI_TEST_CHECK(!emptyDoc.Parse("{ invalid json"));

  const char* const validJson = R"({
    "flag": true,
    "intFlag": 1,
    "zeroFlag": 0,
    "count": 42,
    "floatCount": 7.0,
    "ratio": 1.5,
    "intAsFloat": 3,
    "mode": 2,
    "title": "Scene3D",
    "subtitle": "GltfReader",
    "values": [10, 20, 30],
    "nested": { "id": 99, "label": "ChildNode" },
    "ignored": "extra"
  })";

  Json::JsonDocument doc;
  DALI_TEST_CHECK(doc.Parse(validJson));
  const Json::Node* root = doc.GetRoot();
  DALI_TEST_CHECK(root != nullptr);

  const Json::Node* zeroFlagNode   = Json::FindObjectChild("zeroFlag", *root);
  const Json::Node* floatCountNode = Json::FindObjectChild("floatCount", *root);
  const Json::Node* missingNode    = Json::FindObjectChild("doesNotExist", *root);
  DALI_TEST_CHECK(zeroFlagNode != nullptr);
  DALI_TEST_CHECK(floatCountNode != nullptr);
  DALI_TEST_CHECK(missingNode == nullptr);
  DALI_TEST_EQUALS(Json::Read::Boolean(*zeroFlagNode), false, TEST_LOCATION);
  DALI_TEST_EQUALS(Json::Read::Number<int32_t>(*floatCountNode), 7, TEST_LOCATION);
  DALI_TEST_EQUALS(Json::Read::Number<uint32_t>(*floatCountNode), 7u, TEST_LOCATION);

  Json::Reader<SampleJsonObject> reader;
  reader.RegisterMember("flag", &Json::Read::Boolean, &SampleJsonObject::flag)
    .RegisterMember("intFlag", &Json::Read::Boolean, &SampleJsonObject::intFlag)
    .RegisterMember("count", &Json::Read::Number<int32_t>, &SampleJsonObject::count)
    .RegisterMember("ratio", &Json::Read::Number<float>, &SampleJsonObject::ratio)
    .RegisterMember("intAsFloat", &Json::Read::Number<float>, &SampleJsonObject::intAsFloat)
    .RegisterMember("mode", &Json::Read::Enum<SampleJsonMode>, &SampleJsonObject::mode)
    .RegisterMember("title", &Json::Read::String, &SampleJsonObject::title)
    // Re-registering an existing key exercises property replacement in InsertProperty.
    .RegisterMember("title", &Json::Read::String, &SampleJsonObject::title)
    .RegisterSetter("subtitle", &Json::Read::String, &SampleJsonObject::SetSubtitle)
    .RegisterMember("values", &Json::Read::Array<int32_t, &Json::Read::Number<int32_t>>, &SampleJsonObject::values)
    .RegisterMember("nested", &ReadNestedJsonChild, &SampleJsonObject::nested);

  SampleJsonObject parsed;
  reader.ReadObject(*root, parsed);
  DALI_TEST_EQUALS(parsed.flag, true, TEST_LOCATION);
  DALI_TEST_EQUALS(parsed.intFlag, true, TEST_LOCATION);
  DALI_TEST_EQUALS(parsed.count, 42, TEST_LOCATION);
  DALI_TEST_EQUALS(parsed.ratio, 1.5f, 0.001f, TEST_LOCATION);
  DALI_TEST_EQUALS(parsed.intAsFloat, 3.0f, 0.001f, TEST_LOCATION);
  DALI_TEST_CHECK(parsed.mode == SampleJsonMode::SECOND);
  DALI_TEST_EQUALS(parsed.title, std::string("Scene3D"), TEST_LOCATION);
  DALI_TEST_EQUALS(parsed.subtitle, std::string("GltfReader"), TEST_LOCATION);
  DALI_TEST_EQUALS(parsed.values.size(), size_t{3u}, TEST_LOCATION);
  DALI_TEST_EQUALS(parsed.values[0], 10, TEST_LOCATION);
  DALI_TEST_EQUALS(parsed.values[2], 30, TEST_LOCATION);
  DALI_TEST_EQUALS(parsed.nested.id, 99, TEST_LOCATION);
  DALI_TEST_EQUALS(parsed.nested.label, std::string("ChildNode"), TEST_LOCATION);

  const Json::Node* titleNode  = Json::FindObjectChild("title", *root);
  const Json::Node* countNode  = Json::FindObjectChild("count", *root);
  const Json::Node* valuesNode = Json::FindObjectChild("values", *root);
  DALI_TEST_CHECK(titleNode != nullptr);
  DALI_TEST_CHECK(countNode != nullptr);
  DALI_TEST_CHECK(valuesNode != nullptr);

  bool caughtNumberError = false;
  try
  {
    (void)Json::Read::Number<int32_t>(*titleNode);
  }
  catch(const std::runtime_error&)
  {
    caughtNumberError = true;
  }
  DALI_TEST_CHECK(caughtNumberError);

  bool caughtStringError = false;
  try
  {
    (void)Json::Read::String(*countNode);
  }
  catch(const std::runtime_error&)
  {
    caughtStringError = true;
  }
  DALI_TEST_CHECK(caughtStringError);

  bool caughtArrayError = false;
  try
  {
    (void)Json::Array(*titleNode);
  }
  catch(const std::runtime_error&)
  {
    caughtArrayError = true;
  }
  DALI_TEST_CHECK(caughtArrayError);

  bool caughtObjectError = false;
  try
  {
    (void)Json::Object(*valuesNode);
  }
  catch(const std::runtime_error&)
  {
    caughtObjectError = true;
  }
  DALI_TEST_CHECK(caughtObjectError);
  END_TEST;
}
