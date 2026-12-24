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
#include <dali-ui-foundation/internal/text/input-filter-processor.h>

// EXTERNAL INCLUDES
#include <dali/public-api/common/dali-namespace.h>
#include <algorithm>
#include <iterator>
#include <regex>

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/text/text-buffer-wipe.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace Text
{
namespace
{
/**
 * @brief Filters protected text into a fixed buffer without growing it while it contains input.
 *
 * @param[in,out] text The input to overwrite before replacing it with the filtered bytes.
 * @param[in] pattern The compiled input pattern.
 * @param[in] keepMatches If true, keeps whole matches. Otherwise, removes them.
 * @return true if bytes were removed, false if all input bytes were retained.
 */
bool FilterProtectedText(std::string& text, const std::regex& pattern, bool keepMatches)
{
  // Whole matches do not overlap. Both operations only discard input bytes.
  std::string    result(text.size(), '\0');
  ScopedTextWipe wipeResult(result, true);
  auto           output = result.begin();
  if(keepMatches)
  {
    for(std::sregex_iterator current(text.cbegin(), text.cend(), pattern), end; current != end; ++current)
    {
      const auto& match = (*current)[0];
      output            = std::copy(match.first, match.second, output);
    }
  }
  else
  {
    output = std::regex_replace(output, text.cbegin(), text.cend(), pattern, "");
  }

  if(output == result.end())
  {
    return false;
  }

  WipeCharacters(text);
  text.assign(result.data(), static_cast<std::size_t>(output - result.begin()));
  return true;
}
} // namespace

InputFilterProcessor::InputFilterProcessor()
: mAllowPattern(),
  mDenyPattern()
{
}

void InputFilterProcessor::SetAllowPattern(const std::string& pattern)
{
  mAllowPattern = pattern;
}

const std::string& InputFilterProcessor::GetAllowPattern() const
{
  return mAllowPattern;
}

void InputFilterProcessor::SetDenyPattern(const std::string& pattern)
{
  mDenyPattern = pattern;
}

const std::string& InputFilterProcessor::GetDenyPattern() const
{
  return mDenyPattern;
}

bool InputFilterProcessor::IsAllowed(const std::string& source) const
{
  if(mAllowPattern.empty())
  {
    return true;
  }

  const std::regex pattern(mAllowPattern);
  return std::regex_match(source, pattern);
}

bool InputFilterProcessor::IsDenied(const std::string& source) const
{
  if(mDenyPattern.empty())
  {
    return false;
  }

  const std::regex pattern(mDenyPattern);
  return std::regex_match(source, pattern);
}

bool InputFilterProcessor::ApplyAllowPattern(std::string& text) const
{
  return ApplyAllowPattern(text, false);
}

bool InputFilterProcessor::ApplyAllowPattern(std::string& text, bool secure) const
{
  if(mAllowPattern.empty())
  {
    return false;
  }

  const std::regex pattern(mAllowPattern);
  if(secure)
  {
    return FilterProtectedText(text, pattern, true);
  }

  std::string result;
  auto        current = std::sregex_iterator(text.begin(), text.end(), pattern);
  auto        end     = std::sregex_iterator();

  while(current != end)
  {
    result.append(text, current->position(), current->length());
    ++current;
  }

  if(result == text)
  {
    return false;
  }

  text = result;
  return true;
}

bool InputFilterProcessor::ApplyDenyPattern(std::string& text) const
{
  return ApplyDenyPattern(text, false);
}

bool InputFilterProcessor::ApplyDenyPattern(std::string& text, bool secure) const
{
  if(mDenyPattern.empty())
  {
    return false;
  }

  const std::regex pattern(mDenyPattern);
  if(secure)
  {
    return FilterProtectedText(text, pattern, false);
  }

  std::string result;
  std::regex_replace(std::back_inserter(result), text.cbegin(), text.cend(), pattern, "");

  if(result == text)
  {
    return false;
  }

  text = result;
  return true;
}

} // namespace Text
} // namespace Ui
} //namespace DALI_NAMESPACE
