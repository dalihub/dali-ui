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

#ifndef DALI_UI_TEXT_BUFFER_WIPE_H
#define DALI_UI_TEXT_BUFFER_WIPE_H

// EXTERNAL INCLUDES
#include <dali/public-api/common/dali-vector.h>
#include <cstddef>
#include <string>
#include <type_traits>

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/text/text-definitions.h>

namespace DALI_NAMESPACE::Ui::Text
{
/**
 * @brief Overwrites a range of character elements with zeros.
 *
 * Volatile stores must remain observable even immediately before deallocation.
 *
 * @tparam T The character type, either char or Character.
 * @param[out] characters The writable range to overwrite. May be null when @p count is zero.
 * @param[in] count The number of elements to overwrite.
 */
template<typename T>
void WipeCharacters(volatile T* characters, std::size_t count) noexcept
{
  static_assert(std::is_same_v<T, char> || std::is_same_v<T, Character>);
  for(std::size_t index = 0u; index < count; ++index)
  {
    characters[index] = 0;
  }
}

/**
 * @brief Overwrites every byte within the current string size, including bytes after embedded nulls.
 *
 * @param[in,out] text The string to overwrite without changing its size or capacity.
 */
inline void WipeCharacters(std::string& text) noexcept
{
  WipeCharacters(text.data(), text.size());
}

/**
 * @brief Overwrites the active UTF-32 elements of a character vector.
 *
 * @param[in,out] text The vector to overwrite without changing its count or capacity.
 */
inline void WipeCharacters(Vector<Character>& text) noexcept
{
  WipeCharacters(text.Data(), text.Count());
}

/**
 * @brief Wipes a local buffer on scope exit, including early returns.
 *
 * Declare after the buffer. Never use on borrowed data or a returned buffer.
 * Only the live range at scope exit is accessible. Allocate the final storage
 * before writing sensitive data and track the used length separately. Wipe
 * any populated range before an operation that discards or replaces it.
 *
 * @tparam Buffer The local buffer type supported by WipeCharacters().
 */
template<typename Buffer>
class ScopedTextWipe
{
public:
  /**
   * @brief Registers a local buffer for conditional wiping on scope exit.
   *
   * @param[in,out] buffer The buffer to protect. It must outlive this guard.
   * @param[in] secure If true, wipes the buffer on destruction. Otherwise, leaves it unchanged.
   */
  ScopedTextWipe(Buffer& buffer, bool secure) noexcept
  : mBuffer(secure ? &buffer : nullptr)
  {
  }

  /**
   * @brief Overwrites the registered buffer if secure wiping was requested.
   */
  ~ScopedTextWipe()
  {
    if(mBuffer)
    {
      WipeCharacters(*mBuffer);
    }
  }

  ScopedTextWipe(const ScopedTextWipe&)            = delete;
  ScopedTextWipe& operator=(const ScopedTextWipe&) = delete;

private:
  Buffer* mBuffer;
};
} // namespace DALI_NAMESPACE::Ui::Text

#endif // DALI_UI_TEXT_BUFFER_WIPE_H
