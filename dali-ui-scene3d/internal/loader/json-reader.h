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
#include <dali-ui-foundation/integration-api/builder/json-parser.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Json
{
/**
 * @brief Alias for the foundation JSON tree node.
 */
using Node = Dali::Ui::Integration::TreeNode;

/**
 * @brief Owns a JsonParser handle and its parsed TreeNode hierarchy.
 *
 * Because TreeNode string pointers borrow storage from JsonParser, this
 * JsonDocument instance must outlive any string_view or TreeNode reference
 * read from it.
 */
class JsonDocument
{
public:
  /**
   * @brief Parses a JSON source text into an internal TreeNode tree.
   *
   * @param[in] source UTF-8 JSON text
   * @return True if parsing succeeded without errors, false otherwise
   */
  bool Parse(std::string_view source);

  /**
   * @brief Returns the root node of the parsed JSON tree.
   *
   * @return Pointer to the root TreeNode, or nullptr if unparsed
   */
  const Node* GetRoot() const;

private:
  Dali::Ui::Integration::JsonParser mParser;
};

/**
 * @brief Validates that @p node has the expected @p type, throwing std::runtime_error on mismatch.
 *
 * @param[in] node TreeNode to check
 * @param[in] type Expected TreeNode::NodeType
 */
void Validate(const Node& node, Node::NodeType type);

/**
 * @brief Validates that @p node is a JSON object and returns it.
 *
 * @param[in] node TreeNode expected to be OBJECT
 * @return Reference to @p node
 */
const Node& Object(const Node& node);

/**
 * @brief Validates that @p node is a JSON array and returns it.
 *
 * @param[in] node TreeNode expected to be ARRAY
 * @return Reference to @p node
 */
const Node& Array(const Node& node);

/**
 * @brief Looks up a direct child by key on a JSON object node.
 *
 * @param[in] key Property name to find
 * @param[in] objectNode Parent JSON object node
 * @return Pointer to the child TreeNode if found, or nullptr
 */
const Node* FindObjectChild(std::string_view key, const Node& objectNode);

/**
 * @brief Value reader utilities for extracting typed primitives and arrays from TreeNode.
 */
struct Read
{
  /**
   * @brief Reads a boolean value (supporting BOOLEAN and numeric != 0 fallback).
   *
   * @param[in] node JSON node to read
   * @return Decoded boolean value
   */
  static bool Boolean(const Node& node)
  {
    if(node.GetType() == Node::BOOLEAN)
    {
      return node.GetBoolean();
    }
    return Number<int32_t>(node) != 0;
  }

  /**
   * @brief Reads a finite, in-range numeric value of type T from INTEGER or FLOAT TreeNodes.
   *
   * @tparam T Target arithmetic type
   * @param[in] node JSON node to read
   * @return Value converted to T
   */
  template<typename T>
  static T Number(const Node& node)
  {
    if(node.GetType() == Node::INTEGER)
    {
      if constexpr(std::is_unsigned_v<T>)
      {
        const uint32_t rawU32 = static_cast<uint32_t>(node.GetInteger());
        if constexpr(sizeof(T) < sizeof(uint32_t))
        {
          if(rawU32 > static_cast<uint32_t>(std::numeric_limits<T>::max()))
          {
            throw std::runtime_error("JSON integer out of range");
          }
        }
        return static_cast<T>(rawU32);
      }
      else if constexpr(std::is_integral_v<T>)
      {
        const int32_t rawI32 = node.GetInteger();
        if constexpr(sizeof(T) < sizeof(int32_t))
        {
          if(rawI32 < static_cast<int32_t>(std::numeric_limits<T>::lowest()) ||
             rawI32 > static_cast<int32_t>(std::numeric_limits<T>::max()))
          {
            throw std::runtime_error("JSON integer out of range");
          }
        }
        return static_cast<T>(rawI32);
      }
      else
      {
        return static_cast<T>(node.GetInteger());
      }
    }
    if(node.GetType() == Node::FLOAT)
    {
      const float val = node.GetFloat();
      if(!std::isfinite(val))
      {
        throw std::runtime_error("Non-finite JSON number");
      }
      if constexpr(std::is_integral_v<T>)
      {
        if constexpr(std::is_unsigned_v<T>)
        {
          if(val < 0.0f || val >= 4294967296.0f)
          {
            throw std::runtime_error("JSON float out of unsigned integer range");
          }
          const uint32_t asU32 = static_cast<uint32_t>(val);
          if constexpr(sizeof(T) < sizeof(uint32_t))
          {
            if(asU32 > static_cast<uint32_t>(std::numeric_limits<T>::max()))
            {
              throw std::runtime_error("JSON float out of target unsigned range");
            }
          }
          return static_cast<T>(asU32);
        }
        else
        {
          if(val < -2147483648.0f || val >= 2147483648.0f)
          {
            throw std::runtime_error("JSON float out of signed integer range");
          }
          const int32_t asI32 = static_cast<int32_t>(val);
          if constexpr(sizeof(T) < sizeof(int32_t))
          {
            if(asI32 < static_cast<int32_t>(std::numeric_limits<T>::lowest()) ||
               asI32 > static_cast<int32_t>(std::numeric_limits<T>::max()))
            {
              throw std::runtime_error("JSON float out of target signed range");
            }
          }
          return static_cast<T>(asI32);
        }
      }
      else
      {
        return static_cast<T>(val);
      }
    }
    throw std::runtime_error("Invalid JSON number");
  }

  /**
   * @brief Reads an unsigned integer and casts it to enum type E.
   *
   * @tparam E Target enum type
   * @param[in] node JSON node to read
   * @return Enum value
   */
  template<typename E>
  static E Enum(const Node& node)
  {
    return static_cast<E>(Number<uint32_t>(node));
  }

  /**
   * @brief Reads a non-owning string_view from a STRING TreeNode.
   *
   * @param[in] node JSON node expected to be STRING
   * @return String view backed by JsonParser storage
   */
  static std::string_view StringView(const Node& node)
  {
    Validate(node, Node::STRING);
    const char* str = node.GetString();
    return str ? std::string_view(str) : std::string_view();
  }

  /**
   * @brief Reads an owning std::string from a STRING TreeNode.
   *
   * @param[in] node JSON node expected to be STRING
   * @return Decoded std::string
   */
  static std::string String(const Node& node)
  {
    return std::string(StringView(node));
  }

  /**
   * @brief Reads a homogeneous JSON array using @p readElement for each element.
   *
   * @tparam T Element type
   * @tparam readElement Element reader function
   * @param[in] node JSON node expected to be ARRAY
   * @return Vector of decoded elements
   */
  template<typename T, T (*readElement)(const Node&)>
  static std::vector<T> Array(const Node& node)
  {
    const auto&    arrayNode = Json::Array(node);
    std::vector<T> result;
    result.reserve(arrayNode.Size());
    for(auto it = arrayNode.CBegin(); it != arrayNode.CEnd(); ++it)
    {
      result.push_back(readElement((*it).second));
    }
    return result;
  }
};

/**
 * @brief Abstract property descriptor for reading a named JSON field into an object of type T.
 *
 * @tparam T Target struct/class type
 */
template<typename T>
class PropertyBase
{
public:
  /**
   * @brief Constructs a property reader bound to @p key.
   *
   * @param[in] key JSON object key name
   */
  explicit PropertyBase(std::string key)
  : mKey(std::move(key))
  {
  }

  /**
   * @brief Virtual destructor.
   */
  virtual ~PropertyBase() = default;

  /**
   * @brief Returns the JSON key associated with this property.
   *
   * @return Key string reference
   */
  const std::string& GetKey() const noexcept
  {
    return mKey;
  }

  /**
   * @brief Reads @p node and writes the decoded value into @p target.
   *
   * @param[in] node JSON property value node
   * @param[out] target Destination C++ object
   */
  virtual void ReadValue(const Node& node, T& target) const = 0;

private:
  std::string mKey;
};

/**
 * @brief Concrete property descriptor writing into a data member pointer of T.
 *
 * @tparam T Target struct/class type
 * @tparam OwnerType Base or derived class owning the member
 * @tparam U Member value type
 */
template<typename T, typename OwnerType, typename U>
class MemberProperty final : public PropertyBase<T>
{
public:
  using ReadFn    = U (*)(const Node&);
  using MemberPtr = U OwnerType::*;

  /**
   * @brief Constructs a member property reader.
   *
   * @param[in] key JSON object key
   * @param[in] readFn Reader function producing U from a JSON node
   * @param[in] memberPtr Pointer-to-member on OwnerType
   */
  MemberProperty(std::string key, ReadFn readFn, MemberPtr memberPtr)
  : PropertyBase<T>(std::move(key)),
    mReadFn(readFn),
    mMemberPtr(memberPtr)
  {
  }

  /**
   * @copydoc PropertyBase::ReadValue
   */
  void ReadValue(const Node& node, T& target) const override
  {
    target.*mMemberPtr = mReadFn(node);
  }

private:
  ReadFn    mReadFn;
  MemberPtr mMemberPtr;
};

/**
 * @brief Concrete property descriptor invoking a setter method on T.
 *
 * @tparam T Target struct/class type
 * @tparam U Decoded value type
 */
template<typename T, typename U>
class SetterProperty final : public PropertyBase<T>
{
public:
  using ReadFn = U (*)(const Node&);
  using Setter = void (T::*)(const U&);

  /**
   * @brief Constructs a setter property reader.
   *
   * @param[in] key JSON object key
   * @param[in] readFn Reader function producing U from a JSON node
   * @param[in] setter Member setter function on T
   */
  SetterProperty(std::string key, ReadFn readFn, Setter setter)
  : PropertyBase<T>(std::move(key)),
    mReadFn(readFn),
    mSetter(setter)
  {
  }

  /**
   * @copydoc PropertyBase::ReadValue
   */
  void ReadValue(const Node& node, T& target) const override
  {
    (target.*mSetter)(mReadFn(node));
  }

private:
  ReadFn mReadFn;
  Setter mSetter;
};

/**
 * @brief Sorted property-table reader that deserializes a JSON object into an instance of T.
 *
 * @tparam T Target struct/class type
 */
template<typename T>
class Reader
{
public:
  /// @brief Default constructor.
  Reader() = default;

  /// @brief Destructor.
  ~Reader() = default;

  /// @brief Deleted copy constructor.
  Reader(const Reader&) = delete;

  /// @brief Deleted copy assignment operator.
  Reader& operator=(const Reader&) = delete;

  /// @brief Default move constructor.
  Reader(Reader&&) noexcept = default;

  /// @brief Default move assignment operator.
  Reader& operator=(Reader&&) noexcept = default;

  /**
   * @brief Registers a direct or base-class member property on this reader.
   *
   * @tparam OwnerType Class owning the member (T or a base of T)
   * @tparam U Member value type
   * @param[in] key JSON property name
   * @param[in] readFn Value reader function
   * @param[in] memberPtr Pointer to member on OwnerType
   * @return Reference to this reader for chaining
   */
  template<typename OwnerType, typename U>
  Reader<T>& RegisterMember(std::string key, U (*readFn)(const Node&), U OwnerType::* memberPtr)
  {
    static_assert(std::is_base_of_v<OwnerType, T>, "OwnerType must be T or a base class of T");
    return InsertProperty(std::make_unique<MemberProperty<T, OwnerType, U>>(std::move(key), readFn, memberPtr));
  }

  /**
   * @brief Registers a setter-based property on this reader.
   *
   * @tparam U Value type passed to setter
   * @param[in] key JSON property name
   * @param[in] readFn Value reader function
   * @param[in] setter Member setter taking const U&
   * @return Reference to this reader for chaining
   */
  template<typename U>
  Reader<T>& RegisterSetter(std::string key, U (*readFn)(const Node&), void (T::*setter)(const U&))
  {
    return InsertProperty(std::make_unique<SetterProperty<T, U>>(std::move(key), readFn, setter));
  }

  /**
   * @brief Deserializes all registered properties present on @p objectNode into @p target.
   *
   * @param[in] objectNode JSON object node
   * @param[out] target Destination object
   */
  void ReadObject(const Node& objectNode, T& target) const
  {
    Json::Object(objectNode);
    for(auto it = objectNode.CBegin(); it != objectNode.CEnd(); ++it)
    {
      auto child = *it;
      if(!child.first)
      {
        continue;
      }
      const std::string_view childKey(child.first);
      auto                   found = std::lower_bound(
        mProperties.begin(),
        mProperties.end(),
        childKey,
        [](const std::unique_ptr<PropertyBase<T>>& prop, std::string_view key)
      {
        return std::string_view(prop->GetKey()) < key;
      });
      if(found != mProperties.end() && (*found)->GetKey() == childKey)
      {
        (*found)->ReadValue(child.second, target);
      }
    }
  }

private:
  Reader<T>& InsertProperty(std::unique_ptr<PropertyBase<T>> prop)
  {
    auto insertPos = std::lower_bound(
      mProperties.begin(),
      mProperties.end(),
      prop->GetKey(),
      [](const std::unique_ptr<PropertyBase<T>>& existing, const std::string& key)
    {
      return existing->GetKey() < key;
    });
    if(insertPos == mProperties.end() || (*insertPos)->GetKey() != prop->GetKey())
    {
      mProperties.insert(insertPos, std::move(prop));
    }
    else
    {
      *insertPos = std::move(prop);
    }
    return *this;
  }

  std::vector<std::unique_ptr<PropertyBase<T>>> mProperties;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Json
