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
#include <dali/public-api/common/dali-vector.h>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Represents a binary data buffer backed either by an external .bin file or an embedded GLB BIN chunk.
 */
class BufferDefinition
{
public:
  /**
   * @brief Constructs an external file-backed buffer definition.
   *
   * @param[in] resourcePath Directory path containing the external buffer file
   * @param[in] uri Relative or absolute file URI of the .bin buffer
   * @param[in] byteLength Expected byte length declared in the glTF asset
   */
  BufferDefinition(std::string resourcePath, std::string uri, uint32_t byteLength);

  /**
   * @brief Constructs an embedded memory-backed buffer definition (e.g. GLB BIN chunk).
   *
   * @param[in] embeddedBuffer Owned byte vector containing raw binary buffer data
   */
  explicit BufferDefinition(Dali::Vector<uint8_t>&& embeddedBuffer);

  /**
   * @brief Destructor.
   */
  ~BufferDefinition();

  /// @brief Deleted copy constructor.
  BufferDefinition(const BufferDefinition&) = delete;

  /// @brief Deleted copy assignment operator.
  BufferDefinition& operator=(const BufferDefinition&) = delete;

  /**
   * @brief Move constructor.
   *
   * @param[in] other BufferDefinition to move from
   */
  BufferDefinition(BufferDefinition&& other) noexcept;

  /**
   * @brief Move assignment operator.
   *
   * @param[in] other BufferDefinition to move from
   * @return Reference to this BufferDefinition
   */
  BufferDefinition& operator=(BufferDefinition&& other) noexcept;

  /**
   * @brief Updates the base directory path for resolving an external buffer URI.
   *
   * @param[in] resourcePath Directory path with trailing '/'
   */
  void SetResourcePath(const std::string& resourcePath);

  /**
   * @brief Queries whether this buffer is backed by embedded memory bytes.
   *
   * @return True if embedded, false if external file-backed
   */
  bool IsEmbedded() const noexcept;

  /**
   * @brief Checks whether the underlying binary stream can be opened and has sufficient bytes.
   *
   * @return True if the buffer is available for reading
   */
  bool IsAvailable();

  /**
   * @brief Returns an std::iostream positioned on this buffer, imbued with std::locale::classic().
   *
   * @pre IsAvailable() must be true before calling this method.
   * @return Reference to a binary stream for reading buffer contents
   */
  std::iostream& GetBufferStream();

private:
  void EnsureLoaded();

  struct Impl;
  std::unique_ptr<Impl> mImpl;
  std::string           mResourcePath;
  std::string           mUri;
  uint32_t              mByteLength{0u};
  bool                  mIsEmbedded{false};
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
