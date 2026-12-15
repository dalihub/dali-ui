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
#include <dali-ui-scene3d/internal/common/model-cache-manager.h>

// EXTERNAL INCLUDES
#include <dali/devel-api/adaptor-framework/async-task-manager.h>
#include <dali/devel-api/common/singleton-service.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/string-utils.h>
#include <dali/public-api/common/intrusive-ptr.h>
#include <dali/public-api/object/base-object.h>
#include <dali/public-api/signals/callback.h>
#include <algorithm>
#include <map>
#include <memory>
#include <unordered_set>
#include <utility>
#include <vector>

// INTERNAL INCLUDES
#include <dali-ui-scene3d/internal/common/model-load-task.h>

using Dali::Integration::ToDaliString;
using Dali::Integration::ToStdString;

namespace DALI_NAMESPACE::Ui::Scene3D::Internal
{
namespace
{
static constexpr Dali::TypeInfoId gSingletonTypeInfoId = DALI_TYPE_ID(ModelCacheManager);

/**
 * @brief Resolves and normalizes @p resourceDirectoryUrl with a trailing path separator when non-empty.
 *
 * @param[in] modelUrl Path to the model file
 * @param[in] resourceDirectoryUrl Optional resource directory path
 * @return Normalized directory path
 */
std::string NormalizeResourceDirectory(const std::string& modelUrl, const std::string& resourceDirectoryUrl)
{
  std::string dir = resourceDirectoryUrl;
  if(dir.empty())
  {
    const std::size_t slashPos = modelUrl.find_last_of("/\\");
    if(slashPos != std::string::npos)
    {
      dir = modelUrl.substr(0u, slashPos + 1u);
    }
  }
  else if(dir.back() != '/' && dir.back() != '\\')
  {
    dir.push_back('/');
  }
  return dir;
}
} // namespace

/**
 * @brief Reference-counted body implementation for the ModelCacheManager singleton.
 */
class ModelCacheManager::Impl : public Dali::BaseObject
{
public:
  /**
   * @brief Creates a new reference-counted Impl instance.
   *
   * @return An IntrusivePtr owning the newly created Impl
   */
  static Dali::IntrusivePtr<Impl> New()
  {
    return Dali::IntrusivePtr<Impl>(new Impl());
  }

  /**
   * @brief Creates an unreferenced Impl solely for immediate BaseHandle construction.
   *
   * @warning Pass the result directly to ModelCacheManager's constructor so it acquires
   *          the first reference (returned reference count is zero). Use New() for native owners.
   * @return Newly allocated Impl with reference count zero
   */
  static DALI_INTERNAL Impl* NewForBaseHandle()
  {
    return new Impl();
  }

  /**
   * @copydoc ModelCacheManager::RequestModelLoad()
   */
  uint32_t RequestModelLoad(const Dali::String& modelUrl,
                            const Dali::String& resourceDirectoryUrl,
                            ModelLoadObserver*  observer,
                            std::string&        outCacheKey)
  {
    outCacheKey.clear();
    if(!observer || modelUrl.Empty())
    {
      return 0u;
    }

    const std::string modelStd  = ToStdString(modelUrl);
    const std::string resDirStd = NormalizeResourceDirectory(modelStd, ToStdString(resourceDirectoryUrl));
    outCacheKey                 = modelStd + "|" + resDirStd;

    const uint32_t loadId = ++mNextLoadId;
    mActiveLoadIds.insert(loadId);

    CacheEntry& entry = mEntries[outCacheKey];
    ++entry.refCount;

    if(entry.isLoaded)
    {
      mCacheHitQueue.push_back(CacheHitNotification{loadId, outCacheKey, observer});
      ScheduleCacheHitIdle();
      return loadId;
    }

    entry.pendingObservers.push_back(PendingObserver{loadId, observer});
    if(!entry.loadingTask)
    {
      entry.loadingTask = ModelLoadTask::New(outCacheKey,
                                             modelUrl,
                                             ToDaliString(resDirStd),
                                             Dali::MakeCallback(this, &Impl::OnLoadTaskCompleted));
      if(Dali::Adaptor::IsAvailable())
      {
        Dali::AsyncTaskManager::Get().AddTask(entry.loadingTask);
      }
    }

    return loadId;
  }

  /**
   * @copydoc ModelCacheManager::CancelModelLoad()
   */
  void CancelModelLoad(uint32_t loadId, ModelLoadObserver* observer)
  {
    if(loadId == 0u)
    {
      return;
    }

    mActiveLoadIds.erase(loadId);

    mCacheHitQueue.erase(std::remove_if(mCacheHitQueue.begin(), mCacheHitQueue.end(), [loadId, observer](const CacheHitNotification& item)
    { return item.loadId == loadId && item.observer == observer; }),
                         mCacheHitQueue.end());

    if(mCacheHitQueue.empty() && mCacheHitIdleCallback)
    {
      if(Dali::Adaptor::IsAvailable())
      {
        Dali::Adaptor::Get().RemoveIdle(mCacheHitIdleCallback);
      }
      mCacheHitIdleCallback = nullptr;
    }

    for(auto& pair : mEntries)
    {
      auto& observers = pair.second.pendingObservers;
      observers.erase(std::remove_if(observers.begin(), observers.end(), [loadId, observer](const PendingObserver& item)
      { return item.loadId == loadId && item.observer == observer; }),
                      observers.end());
    }
  }

  /**
   * @copydoc ModelCacheManager::ReleaseModelCache()
   */
  void ReleaseModelCache(const std::string& cacheKey)
  {
    if(cacheKey.empty())
    {
      return;
    }

    auto iter = mEntries.find(cacheKey);
    if(iter == mEntries.end())
    {
      return;
    }

    CacheEntry& entry = iter->second;
    if(entry.refCount > 0u)
    {
      --entry.refCount;
    }

    if(entry.refCount == 0u)
    {
      if(entry.loadingTask)
      {
        if(Dali::Adaptor::IsAvailable())
        {
          Dali::AsyncTaskManager::Get().RemoveTask(entry.loadingTask);
        }
        entry.loadingTask.Reset();
      }
      mEntries.erase(iter);
    }
  }

  /**
   * @copydoc ModelCacheManager::GetCacheRefCount()
   */
  uint32_t GetCacheRefCount(const std::string& cacheKey) const
  {
    auto iter = mEntries.find(cacheKey);
    return (iter != mEntries.end()) ? iter->second.refCount : 0u;
  }

  /**
   * @copydoc ModelCacheManager::GetActiveTaskCount()
   */
  uint32_t GetActiveTaskCount() const
  {
    uint32_t count = 0u;
    for(const auto& pair : mEntries)
    {
      if(pair.second.loadingTask)
      {
        ++count;
      }
    }
    return count;
  }

protected:
  /**
   * @brief Constructs a new ModelCacheManager::Impl.
   */
  Impl() = default;

  /**
   * @brief Destructor. Cleans up any pending idle callbacks and worker tasks if Adaptor is available.
   */
  ~Impl() override
  {
    const bool adaptorAvailable = Dali::Adaptor::IsAvailable();
    if(adaptorAvailable && mCacheHitIdleCallback)
    {
      Dali::Adaptor::Get().RemoveIdle(mCacheHitIdleCallback);
    }
    mCacheHitIdleCallback = nullptr;
    mCacheHitQueue.clear();
    mActiveLoadIds.clear();

    if(adaptorAvailable)
    {
      for(auto& pair : mEntries)
      {
        if(pair.second.loadingTask)
        {
          Dali::AsyncTaskManager::Get().RemoveTask(pair.second.loadingTask);
          pair.second.loadingTask.Reset();
        }
      }
    }
    mEntries.clear();
  }

private:
  Impl(const Impl&)            = delete;
  Impl& operator=(const Impl&) = delete;

  struct PendingObserver
  {
    uint32_t           loadId{0u};
    ModelLoadObserver* observer{nullptr};
  };

  struct CacheEntry
  {
    std::shared_ptr<CachedModel> model{};
    ModelLoadTaskPtr             loadingTask{};
    std::vector<PendingObserver> pendingObservers{};
    uint32_t                     refCount{0u};
    bool                         isLoaded{false};
  };

  struct CacheHitNotification
  {
    uint32_t           loadId{0u};
    std::string        cacheKey{};
    ModelLoadObserver* observer{nullptr};
  };

  /**
   * @brief Registers an Idle callback with Adaptor to deliver queued cache-hit notifications asynchronously.
   */
  void ScheduleCacheHitIdle()
  {
    if(!mCacheHitIdleCallback && Dali::Adaptor::IsAvailable())
    {
      mCacheHitIdleCallback = Dali::MakeCallback(this, &Impl::OnCacheHitIdle);
      if(!Dali::Adaptor::Get().AddIdle(mCacheHitIdleCallback, false))
      {
        mCacheHitIdleCallback = nullptr;
      }
    }
  }

  /**
   * @brief Main-thread Idle callback delivering cached model results to observers.
   */
  void OnCacheHitIdle()
  {
    mCacheHitIdleCallback = nullptr;

    Dali::IntrusivePtr<Impl> selfKeepAlive(this);
    auto                     notifications = std::move(mCacheHitQueue);
    mCacheHitQueue.clear();

    for(const auto& item : notifications)
    {
      if(mActiveLoadIds.erase(item.loadId) == 0u)
      {
        continue;
      }

      auto iter = mEntries.find(item.cacheKey);
      if(iter != mEntries.end() && iter->second.isLoaded && iter->second.model)
      {
        std::shared_ptr<CachedModel> cachedModel = iter->second.model;
        item.observer->OnModelLoaded(item.loadId, cachedModel.get(), true);
      }
      else
      {
        item.observer->OnModelLoaded(item.loadId, nullptr, false);
      }
    }
  }

  /**
   * @brief Main-thread completion callback invoked by AsyncTaskManager when a ModelLoadTask finishes.
   *
   * @param[in] task Completed AsyncTask handle
   */
  void OnLoadTaskCompleted(Dali::AsyncTaskPtr task)
  {
    if(!task)
    {
      return;
    }

    Dali::IntrusivePtr<Impl> selfKeepAlive(this);
    auto*                    loadTask = static_cast<ModelLoadTask*>(task.Get());
    const std::string        cacheKey = loadTask->GetCacheKey();

    auto iter = mEntries.find(cacheKey);
    if(iter == mEntries.end() || iter->second.loadingTask.Get() != loadTask)
    {
      return;
    }

    CacheEntry& entry     = iter->second;
    auto        observers = std::move(entry.pendingObservers);
    entry.pendingObservers.clear();
    entry.loadingTask.Reset();

    if(loadTask->HasSucceeded())
    {
      std::shared_ptr<CachedModel> loadedModel = loadTask->TakeLoadedModel();
      loadedModel->mResources.GenerateGpuResources();
      entry.model    = loadedModel;
      entry.isLoaded = true;

      for(const auto& obs : observers)
      {
        if(mActiveLoadIds.erase(obs.loadId) > 0u)
        {
          obs.observer->OnModelLoaded(obs.loadId, loadedModel.get(), true);
        }
      }
    }
    else
    {
      mEntries.erase(iter);
      for(const auto& obs : observers)
      {
        if(mActiveLoadIds.erase(obs.loadId) > 0u)
        {
          obs.observer->OnModelLoaded(obs.loadId, nullptr, false);
        }
      }
    }
  }

private:
  std::map<std::string, CacheEntry> mEntries{};
  std::vector<CacheHitNotification> mCacheHitQueue{};
  std::unordered_set<uint32_t>      mActiveLoadIds{};
  Dali::CallbackBase*               mCacheHitIdleCallback{nullptr};
  uint32_t                          mNextLoadId{0u};
};

ModelCacheManager::ModelCacheManager()  = default;
ModelCacheManager::~ModelCacheManager() = default;

ModelCacheManager::ModelCacheManager(Impl* impl)
: BaseHandle(impl)
{
}

ModelCacheManager ModelCacheManager::Get()
{
  ModelCacheManager      manager;
  Dali::SingletonService singletonService = Dali::SingletonService::Get();
  if(singletonService)
  {
    Dali::BaseHandle handle = singletonService.GetSingleton(gSingletonTypeInfoId);
    if(handle)
    {
      manager = ModelCacheManager(static_cast<Impl*>(handle.GetObjectPtr()));
    }
    else
    {
      manager = ModelCacheManager(Impl::NewForBaseHandle());
      singletonService.Register(gSingletonTypeInfoId, manager);
    }
  }
  return manager;
}

std::string ModelCacheManager::MakeCacheKey(const Dali::String& modelUrl, const Dali::String& resourceDirectoryUrl)
{
  const std::string modelStd  = ToStdString(modelUrl);
  const std::string resDirStd = NormalizeResourceDirectory(modelStd, ToStdString(resourceDirectoryUrl));
  return modelStd + "|" + resDirStd;
}

uint32_t ModelCacheManager::RequestModelLoad(const Dali::String& modelUrl,
                                             const Dali::String& resourceDirectoryUrl,
                                             ModelLoadObserver*  observer,
                                             std::string&        outCacheKey)
{
  return static_cast<Impl&>(GetBaseObject()).RequestModelLoad(modelUrl, resourceDirectoryUrl, observer, outCacheKey);
}

void ModelCacheManager::CancelModelLoad(uint32_t loadId, ModelLoadObserver* observer)
{
  static_cast<Impl&>(GetBaseObject()).CancelModelLoad(loadId, observer);
}

void ModelCacheManager::ReleaseModelCache(const std::string& cacheKey)
{
  static_cast<Impl&>(GetBaseObject()).ReleaseModelCache(cacheKey);
}

uint32_t ModelCacheManager::GetCacheRefCount(const std::string& cacheKey) const
{
  return static_cast<const Impl&>(GetBaseObject()).GetCacheRefCount(cacheKey);
}

uint32_t ModelCacheManager::GetActiveTaskCount() const
{
  return static_cast<const Impl&>(GetBaseObject()).GetActiveTaskCount();
}
} // namespace DALI_NAMESPACE::Ui::Scene3D::Internal
