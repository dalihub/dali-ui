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
#include <dali-ui-scene3d/internal/loader/utils.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/adaptor-framework/file-loader.h>
#include <dali/public-api/common/dali-vector.h>
#include <algorithm>
#include <ios>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
namespace
{
/**
 * @brief Locale-independent ASCII uppercase-to-lowercase character helper.
 *
 * @param[in] ch Input character
 * @return Lowercased ASCII character
 */
constexpr char ToAsciiLower(char ch) noexcept
{
  return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
}
} // namespace

std::string EnsureTrailingSlash(const std::string& path)
{
  if(path.empty())
  {
    return std::string();
  }
  std::string normalized = path;
  std::replace(normalized.begin(), normalized.end(), '\\', '/');
  if(normalized.back() != '/')
  {
    normalized.push_back('/');
  }
  return normalized;
}

std::string ExtractParentDirectory(const std::string& filePath)
{
  std::string normalized = filePath;
  std::replace(normalized.begin(), normalized.end(), '\\', '/');
  const auto slashPos = normalized.rfind('/');
  if(slashPos == std::string::npos)
  {
    return std::string();
  }
  return normalized.substr(0u, slashPos + 1u);
}

std::string GetLowercaseExtension(const std::string& filePath)
{
  std::string normalized = filePath;
  std::replace(normalized.begin(), normalized.end(), '\\', '/');
  const auto slashPos = normalized.rfind('/');
  const auto dotPos   = normalized.rfind('.');
  if(dotPos == std::string::npos || (slashPos != std::string::npos && dotPos < slashPos))
  {
    return std::string();
  }
  std::string ext = normalized.substr(dotPos);
  for(char& ch : ext)
  {
    ch = ToAsciiLower(ch);
  }
  return ext;
}

std::string LoadTextFile(const std::string& path, bool& outFailed)
{
  std::streampos     fileSize = 0;
  Dali::Vector<char> fileContent;
  if(Dali::FileLoader::ReadFile(path, fileSize, fileContent, Dali::FileLoader::TEXT) && fileSize >= 0)
  {
    outFailed = false;
    return std::string(fileContent.Begin(), static_cast<size_t>(fileSize));
  }
  outFailed = true;
  return std::string();
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
