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
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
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
 * @brief Describes a JSON key and how to read it into a member or setter.
 *
 * @tparam Member Pointer to a data member or setter
 * @tparam ReadValue Function that decodes the JSON node
 * @tparam Size Size of the key literal including the terminating null
 */
template<auto Member, auto ReadValue, std::size_t Size>
struct Property
{
  static constexpr std::size_t KEY_SIZE = Size;

  /**
   * @brief Decodes a property and applies it to the target.
   *
   * @tparam T Destination object type
   * @param[in] node Value of the JSON property
   * @param[in,out] target Object to update
   */
  template<typename T>
  static void Apply(const Node& node, T& target)
  {
    if constexpr(std::is_member_function_pointer_v<decltype(Member)>)
    {
      (target.*Member)(ReadValue(node));
    }
    else
    {
      target.*Member = ReadValue(node);
    }
  }

  const char (&key)[Size];
};

/**
 * @brief Associates a key literal with a property decoder, deducing the key size.
 *
 * @tparam Member Pointer to a data member or setter
 * @tparam ReadValue Function that decodes the JSON node
 * @tparam Size Size of the key literal including the terminating null
 * @param[in] key JSON property name
 * @return Property descriptor used to construct a reader
 */
template<auto Member, auto ReadValue, std::size_t Size>
constexpr auto MakeProperty(const char (&key)[Size])
{
  return Property<Member, ReadValue, Size>{key};
}

/**
 * @brief Looks up JSON properties in a table sorted at compile time.
 *
 * The table owns the key bytes. Member and decoder pointers are template
 * arguments so the table needs neither load-time relocations nor cleanup.
 * Concurrent calls must use separate targets and thread-safe decoders.
 *
 * @tparam Properties Property descriptors in declaration order
 */
template<typename... Properties>
class Reader
{
public:
  /**
   * @brief Copies keys into lookup order, placing later duplicates first.
   *
   * @param[in] properties Property descriptors produced by MakeProperty
   */
  constexpr explicit Reader(Properties... properties)
  {
    std::size_t index = 0u;
    (Insert(properties.key, index++), ...);
  }

  Reader()                         = delete;
  Reader(const Reader&)            = delete;
  Reader& operator=(const Reader&) = delete;
  ~Reader()                        = default;

  /**
   * @brief Reads known fields, leaving missing properties unchanged.
   *
   * @tparam T Destination object type
   * @param[in] objectNode JSON object to read
   * @param[in,out] target Object to update
   */
  template<typename T>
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
      const std::string_view key(child.first);
      const auto             found = std::lower_bound(mKeys.begin(), mKeys.end(), key, Key::Less);
      if(found != mKeys.end() && found->Name() == key)
      {
        // Dispatch in declaration order without storing function pointers.
        std::size_t index = 0u;
        (void)((index++ == found->index && (Properties::Apply(child.second, target), true)) || ...);
      }
    }
  }

private:
  struct Key
  {
    /**
     * @brief Returns a view of the stored key.
     *
     * @return JSON property name
     */
    constexpr std::string_view Name() const
    {
      return {bytes, length};
    }

    /**
     * @brief Compares a stored key with the requested name.
     *
     * @param[in] entry Key in the lookup table
     * @param[in] name Requested property name
     * @return True if the key precedes the name, false otherwise
     */
    static bool Less(const Key& entry, std::string_view name)
    {
      return entry.Name() < name;
    }

    std::size_t index;
    std::size_t length;
    char        bytes[std::max({Properties::KEY_SIZE...})];
  };

  /**
   * @brief Inserts a key into the sorted prefix of the table.
   *
   * @param[in] name JSON property name
   * @param[in] index Declaration index and number of keys already inserted
   */
  constexpr void Insert(std::string_view name, std::size_t index)
  {
    std::size_t position = index;
    while(position > 0u && name <= mKeys[position - 1u].Name())
    {
      mKeys[position] = mKeys[position - 1u];
      --position;
    }
    Key& key   = mKeys[position];
    key.index  = index;
    key.length = name.size();
    for(std::size_t i = 0u; i < name.size(); ++i)
    {
      key.bytes[i] = name[i];
    }
  }

private:
  std::array<Key, sizeof...(Properties)> mKeys{};
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader::Json
