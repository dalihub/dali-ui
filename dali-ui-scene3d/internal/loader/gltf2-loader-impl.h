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

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/loader/model-loader-impl.h>

namespace DALI_NAMESPACE::Ui::Scene3D::Loader
{
/**
 * @brief Text-based glTF 2.0 (.gltf) format loader implementation.
 */
class Gltf2LoaderImpl final : public ModelLoaderImpl
{
public:
  /// @brief Default constructor.
  Gltf2LoaderImpl() = default;

  /// @brief Destructor.
  ~Gltf2LoaderImpl() override = default;

  /**
   * @copydoc ModelLoaderImpl::LoadModel
   */
  bool LoadModel(const Dali::String& url, LoadResult& result) override;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
