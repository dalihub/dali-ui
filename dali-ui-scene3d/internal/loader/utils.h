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
#include <dali/public-api/common/dali-common.h>
#include <cstdint>
#include <string>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Returns a bitmask with the n-th bit set.
 *
 * @param[in] bitIndex Zero-based bit index
 * @return Bitmask value (1u << bitIndex)
 */
constexpr uint32_t NthBit(uint32_t bitIndex) noexcept
{
  return 1u << bitIndex;
}

/**
 * @brief Normalizes path separators to '/' and appends a trailing '/' when @p path is non-empty.
 *
 * @param[in] path Input directory path
 * @return Normalized directory path with trailing '/' if non-empty
 */
std::string EnsureTrailingSlash(const std::string& path);

/**
 * @brief Extracts the parent directory (including trailing '/') from a file path.
 *
 * @param[in] filePath Input file path
 * @return Parent directory path with trailing '/', or empty string if none
 */
std::string ExtractParentDirectory(const std::string& filePath);

/**
 * @brief Extracts the ASCII-lowercased file extension (including leading '.') from a file path.
 *
 * @param[in] filePath Input file path
 * @return Lowercased extension such as ".glb" or ".gltf", or empty string if none
 */
std::string GetLowercaseExtension(const std::string& filePath);

/**
 * @brief Loads the contents of a UTF-8/ASCII text file into a string.
 *
 * @param[in] path File path to read
 * @param[out] outFailed Set to true if file loading failed, false otherwise
 * @return File contents as std::string, or empty string on failure
 */
std::string LoadTextFile(const std::string& path, bool& outFailed);
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
