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
 * @brief Binary glTF 2.0 (.glb) format loader implementation.
 */
class GlbLoaderImpl final : public ModelLoaderImpl
{
public:
  /// @brief Default constructor.
  GlbLoaderImpl() = default;

  /// @brief Destructor.
  ~GlbLoaderImpl() override = default;

  /**
   * @copydoc ModelLoaderImpl::LoadModel
   */
  bool LoadModel(const Dali::String& url, LoadResult& result) override;
};
} // namespace DALI_NAMESPACE::Ui::Scene3D::Loader
