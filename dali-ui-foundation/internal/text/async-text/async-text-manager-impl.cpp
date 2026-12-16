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
#include <dali/devel-api/adaptor-framework/environment-variable.h>
#include <dali/devel-api/common/singleton-service.h>
#include <dali/integration-api/adaptor-framework/adaptor.h>
#include <dali/integration-api/debug.h>
#include <dali/public-api/math/math-utils.h>

#include <locale>
#include <mutex>
#include <sstream>
#include <utility>

// INTERNAL INCLUDES
#include <dali-ui-foundation/internal/text/async-text/async-text-manager-impl.h>
#include <dali-ui-foundation/internal/text/text-locale.h>

namespace DALI_NAMESPACE
{
namespace Ui
{
namespace
{
static constexpr Dali::TypeInfoId gSingletonTypeInfoId = DALI_TYPE_ID(Text::AsyncTextManager);

const char*    DALI_TEXT_NUMBER_OF_ASYNC_TEXT_LOADER("DALI_TEXT_NUMBER_OF_ASYNC_TEXT_LOADER");
const int      DEFAULT_NUMBER_OF_LOADER = 4;
const int      MINIMUM_NUMBER_OF_LOADER = 1;
const int      MAXIMUM_NUMBER_OF_LOADER = 16;
const uint32_t EMPTY_TASK_ID            = 0u;

} // namespace

namespace Text
{
namespace Internal
{
namespace
{
std::mutex                                  gStaticAsyncTextManagerMutex; ///< Mutex for AsyncTextManager
Dali::Ui::Text::Internal::AsyncTextManager* gAsyncTextManager =
  nullptr; ///< Must be used under gStaticAsyncTextManagerMutex
} // namespace
AsyncTextManager::AsyncTextManager()
: mLocale(),
  mTaskId(0u),
  mAvailableLoaders(),
  mRunningLoaders(),
  mWaitingTasks(),
  mRunningTasks()
{
  int numberOfLoader = DEFAULT_NUMBER_OF_LOADER;
  if(const char* loaderCount = Dali::EnvironmentVariable::GetEnvironmentVariable(DALI_TEXT_NUMBER_OF_ASYNC_TEXT_LOADER))
  {
    std::istringstream input(loaderCount);
    input.imbue(std::locale::classic());
    numberOfLoader = 0;
    // Integer extraction saturates out-of-range input before the loader limits are applied.
    input >> numberOfLoader;
  }

  numberOfLoader = Dali::Clamp(numberOfLoader, MINIMUM_NUMBER_OF_LOADER, MAXIMUM_NUMBER_OF_LOADER);
  DALI_LOG_RELEASE_INFO("Number of async text loaders:%d\n", numberOfLoader);

  mLocale = GetSystemTextLocale();

  if(DALI_LIKELY(Dali::Adaptor::IsAvailable()))
  {
    auto                                 fontClient  = TextAbstraction::FontClient::Get();
    const TextAbstraction::FontPathList& customFonts = fontClient.GetCustomFontDirectories();
    for(int i = 0; i < numberOfLoader; i++)
    {
      Text::AsyncTextLoader loader = Text::AsyncTextLoader::New();
      // Register initial directories at the first worker boundary, like later additions.
      for(const auto& path : customFonts)
      {
        loader.RequestAddCustomFont(path);
      }
      mAvailableLoaders.push_back(loader);
    }

    fontClient.CustomFontAddedSignal().Connect(this, &AsyncTextManager::OnCustomFontAdded);
    Dali::Adaptor::Get().LocaleChangedSignal().Connect(this, &AsyncTextManager::OnLocaleChanged);
    auto styleMonitor = Dali::StyleMonitor::Get();
    if(styleMonitor)
    {
      styleMonitor.StyleChangeSignal().Connect(this, &AsyncTextManager::OnStyleChanged);
    }
  }

  std::unique_lock<std::mutex> lock(gStaticAsyncTextManagerMutex);
  gAsyncTextManager = this;
}

AsyncTextManager::~AsyncTextManager()
{
  {
    std::unique_lock<std::mutex> lock(gStaticAsyncTextManagerMutex);
    if(gAsyncTextManager == this)
    {
      gAsyncTextManager = nullptr;
    }
  }
  {
    Mutex::ScopedLock lock(mTasksMutex);
    {
      Mutex::ScopedLock loaderLock(mLoaderMutex);
      mAvailableLoaders.clear();
      mLocaleChangedLoaders.clear();
      mRunningLoaders.clear();
    }
    mWaitingTasks.clear();
    mRunningTasks.clear();
  }
}

Text::AsyncTextManager AsyncTextManager::Get()
{
  Text::AsyncTextManager asyncTextManagerHandle;

  SingletonService service(SingletonService::Get());
  if(service)
  {
    // Check whether the singleton is already created
    Dali::BaseHandle handle = service.GetSingleton(gSingletonTypeInfoId);
    if(handle)
    {
      // If so, downcast the handle
      AsyncTextManager* impl = static_cast<Internal::AsyncTextManager*>(handle.GetObjectPtr());
      asyncTextManagerHandle = Text::AsyncTextManager(impl);
    }
    else // create and register the object
    {
      asyncTextManagerHandle = Text::AsyncTextManager(AsyncTextManager::NewForBaseHandle());
      service.Register(gSingletonTypeInfoId, asyncTextManagerHandle);
    }
  }

  return asyncTextManagerHandle;
}

void AsyncTextManager::OnCustomFontAdded(const std::string& path)
{
  std::vector<Text::AsyncTextLoader> loaders;
  loaders.reserve(MAXIMUM_NUMBER_OF_LOADER);
  {
    Mutex::ScopedLock lock(mLoaderMutex);
    loaders.insert(loaders.end(), mAvailableLoaders.begin(), mAvailableLoaders.end());
    loaders.insert(loaders.end(), mRunningLoaders.begin(), mRunningLoaders.end());
    loaders.insert(loaders.end(), mLocaleChangedLoaders.begin(), mLocaleChangedLoaders.end());
  }

  // Keep handles alive across pool moves without holding the pool lock while
  // waiting for a loader's custom-font queue mutex.
  for(auto& loader : loaders)
  {
    loader.RequestAddCustomFont(path);
  }
}

void AsyncTextManager::OnLocaleChanged(std::string locale)
{
  // Match LocaleContext's two legacy outputs without allocating temporary
  // canonical tags. Raw spelling is retained for the worker shaping snapshot.
  const bool changed = !IsSameTextLocale(mLocale, locale);
  mLocale            = std::move(locale);
  if(changed)
  {
    InvalidateLoaders();
  }
}

void AsyncTextManager::OnStyleChanged(Dali::StyleMonitor /* monitor */, Dali::StyleChange::Type change)
{
  if(change == Dali::StyleChange::DEFAULT_FONT_CHANGE)
  {
    Mutex::ScopedLock lock(mLoaderMutex);
    // Each worker applies selection changes before its next task. A busy
    // worker keeps the physical resources used by its current request.
    for(auto* loaders : {&mAvailableLoaders, &mLocaleChangedLoaders, &mRunningLoaders})
    {
      for(auto& loader : *loaders)
      {
        loader.RequestFontConfigurationUpdate();
      }
    }
  }
}

void AsyncTextManager::InvalidateLoaders()
{
  {
    Mutex::ScopedLock lock(mLoaderMutex);
    while(!mAvailableLoaders.empty())
    {
      mLocaleChangedLoaders.push_back(mAvailableLoaders.back());
      mAvailableLoaders.pop_back();
    }
    for(auto& loader : mLocaleChangedLoaders)
    {
      loader.SetLocaleUpdateNeeded(true);
    }
    // Busy workers finish with their current locale and font resources.
    for(auto& loader : mRunningLoaders)
    {
      loader.SetLocaleUpdateNeeded(true);
    }
  }
  ResolveLocaleChangedLoader();
}

void AsyncTextManager::ResolveLocaleChangedLoader()
{
  while(true)
  {
    // Resolve locale changed loaders one my one, to minimize mutex lock.
    Text::AsyncTextLoader localeChangedLoader;
    {
      Mutex::ScopedLock lock(mLoaderMutex);
      if(!mLocaleChangedLoaders.empty())
      {
        localeChangedLoader = mLocaleChangedLoaders.back();
        mLocaleChangedLoaders.pop_back();
      }
    }
    if(DALI_LIKELY(!localeChangedLoader))
    {
      break;
    }
    if(localeChangedLoader.IsModuleClearNeeded())
    {
      localeChangedLoader.ClearModule();
      localeChangedLoader.SetModuleClearNeeded(false);
    }
    if(localeChangedLoader.IsLocaleUpdateNeeded())
    {
      localeChangedLoader.SetLocale(mLocale);
      localeChangedLoader.SetLocaleUpdateNeeded(false);
    }
    {
      Mutex::ScopedLock lock(mLoaderMutex);
      mAvailableLoaders.push_back(std::move(localeChangedLoader));
    }
    // Newly available task added now. Request to waiting task works.
    SetLoaderToWaitingTask();
  }
}

/// Main + Worker thread called. Might be called under mTasksMutex mutex
Text::AsyncTextLoader AsyncTextManager::GetAvailableLoader()
{
  Text::AsyncTextLoader avaiableLoader;
  {
    Mutex::ScopedLock lock(mLoaderMutex);
    if(!mAvailableLoaders.empty())
    {
      avaiableLoader = mAvailableLoaders.back();
      mAvailableLoaders.pop_back();
      mRunningLoaders.push_back(avaiableLoader);
    }
  }
  return avaiableLoader;
}

uint32_t AsyncTextManager::RequestLoad(AsyncTextParameters&& parameters, TextLoadObserver* observer)
{
  if(parameters.language.empty())
  {
    // Earlier locale subscribers may submit before our callback. Refresh idle
    // loaders here; busy loaders retain their context until release.
    const auto& locale = GetSystemTextLocale();
    if(!IsSameTextLocale(mLocale, locale))
    {
      OnLocaleChanged(locale);
    }
  }

  // Each task must have its own unique id.
  mTaskId++;

  auto           task   = Dali::Ui::Internal::TextLoadingTask::New(mTaskId, std::move(parameters),
                                                                   MakeCallback(this, &AsyncTextManager::LoadComplete));
  const uint32_t taskId = task->GetId();
  LoadElement    element(task, observer);

  if(observer)
  {
    observer->ConnectDestructionSignal();
    observer->DestructionSignal().Connect(this, &AsyncTextManager::ObserverDestroyed);
  }

  {
    Mutex::ScopedLock lock(mTasksMutex);

    Text::AsyncTextLoader loader = GetAvailableLoader();
    if(loader)
    {
      // Add element to running map.
      mRunningTasks[taskId] = element;

      // Loader move available list -> running list.
      task->SetLoader(loader);
    }
    else
    {
      // There is no available loader, add element to waiting queue.
      mWaitingTasks[taskId] = element;
    }
  }

  // We need to add task now, due to task completed callback could trace this task.
  Dali::AsyncTaskManager::Get().AddTask(task);

  return taskId;
}

void AsyncTextManager::RequestCancel(uint32_t taskId)
{
  TextLoadObserver*                cancelledObserver = nullptr;
  Ui::Internal::TextLoadingTaskPtr cancelledTask;

  {
    Mutex::ScopedLock lock(mTasksMutex);
    auto              it = mWaitingTasks.find(taskId);
    if(it != mWaitingTasks.end())
    {
      if(it->second.mObserver)
      {
        cancelledObserver = it->second.mObserver;
      }
      cancelledTask = std::move(it->second.mTask);
      mWaitingTasks.erase(it);
    }
    else
    {
      auto runningTaskIt = mRunningTasks.find(taskId);
      if(runningTaskIt != mRunningTasks.end())
      {
        if(runningTaskIt->second.mObserver)
        {
          cancelledObserver = runningTaskIt->second.mObserver;
        }
        mRunningTasks.erase(runningTaskIt);
      }
    }
  }

  if(cancelledObserver && cancelledObserver->DisconnectDestructionSignal())
  {
    cancelledObserver->DestructionSignal().Disconnect(this, &AsyncTextManager::ObserverDestroyed);
  }
  if(cancelledTask)
  {
    Dali::AsyncTaskManager::Get().RemoveTask(cancelledTask);
  }
}

void AsyncTextManager::LoadComplete(Ui::Internal::TextLoadingTaskPtr task)
{
  uint32_t taskId = task->GetId();

  if(taskId == EMPTY_TASK_ID)
  {
    // Ignore callback from empty task.
    return;
  }

  TextLoadObserver* completedObserver = nullptr;

  {
    Mutex::ScopedLock lock(mTasksMutex);

    auto it = mRunningTasks.find(taskId);
    if(it != mRunningTasks.end())
    {
      // Find task, execute load complete.
      if(it->second.mObserver)
      {
        completedObserver = it->second.mObserver;
      }
      // If a task has completed, we souhld to remove the element from running map.
      mRunningTasks.erase(it);
    }
    else
    {
      DALI_LOG_DEBUG_INFO("LoadComplete -> Running task already removed! : %u\n", taskId);
    }
  }

  if(completedObserver)
  {
    // TODO : If it fails for any reason, false should be sent.
    bool success = true;
    if(completedObserver->DisconnectDestructionSignal())
    {
      completedObserver->DestructionSignal().Disconnect(this, &AsyncTextManager::ObserverDestroyed);
    }
    completedObserver->LoadComplete(success, TextLoadObserver::TextInformation(task->mRenderInfo, task->mParameters));
  }

  // Resolve locale changed events here, and request loader again.
  ResolveLocaleChangedLoader();
}

/// Worker thread called
void AsyncTextManager::ReleaseLoaderToManager(Ui::Internal::TextLoadingTaskPtr task, Text::AsyncTextLoader loader)
{
  std::unique_lock<std::mutex> lock(gStaticAsyncTextManagerMutex);
  if(gAsyncTextManager)
  {
    gAsyncTextManager->ReleaseLoader(task, loader);
  }
  else
  {
    DALI_LOG_DEBUG_INFO("Skip ReleaseLoader\n");
  }
}

/// Worker thread called
void AsyncTextManager::ReleaseLoader(Ui::Internal::TextLoadingTaskPtr task, Text::AsyncTextLoader loader)
{
  bool setLoaderAvailable = false;
  {
    Mutex::ScopedLock lock(mLoaderMutex);
    for(auto iter = mRunningLoaders.begin(); iter != mRunningLoaders.end(); ++iter)
    {
      if(*iter == loader)
      {
        setLoaderAvailable = !(loader.IsModuleClearNeeded() || loader.IsLocaleUpdateNeeded());
        if(DALI_LIKELY(setLoaderAvailable))
        {
          mAvailableLoaders.push_back(loader);
        }
        else
        {
          mLocaleChangedLoaders.push_back(loader);
        }
        mRunningLoaders.erase(iter);
        break;
      }
    }
  }

  if(DALI_LIKELY(setLoaderAvailable))
  {
    SetLoaderToWaitingTask();
  }
}

/// Main + Worker thread called
void AsyncTextManager::SetLoaderToWaitingTask()
{
  Mutex::ScopedLock lock(mTasksMutex);
  if(!mWaitingTasks.empty())
  {
    Text::AsyncTextLoader loader = GetAvailableLoader();
    if(loader)
    {
      // Takes out the oldest waiting queue. Give loader directly.
      auto        item = mWaitingTasks.begin();
      LoadElement element(std::move(item->second));
      mWaitingTasks.erase(item);

      if(element.mObserver)
      {
        // Puts it into the running map.
        uint32_t waitingTaskId       = element.mTask->GetId();
        mRunningTasks[waitingTaskId] = element;

        // Set loader and ready to process.
        element.mTask->SetLoader(loader);
      }
    }
  }
}

void AsyncTextManager::ObserverDestroyed(TextLoadObserver* observer)
{
  // TODO : Optimize here if possible.
  static std::vector<Ui::Internal::TextLoadingTaskPtr> cancelledTasks;
  {
    Mutex::ScopedLock lock(mTasksMutex);
    for(auto it = mRunningTasks.begin(); it != mRunningTasks.end();)
    {
      if(it->second.mObserver == observer)
      {
        it->second.mObserver = nullptr;
        it                   = mRunningTasks.erase(it);
      }
      else
      {
        ++it;
      }
    }
    for(auto it = mWaitingTasks.begin(); it != mWaitingTasks.end();)
    {
      if(it->second.mObserver == observer)
      {
        cancelledTasks.emplace_back(std::move(it->second.mTask));
        it->second.mObserver = nullptr;
        it                   = mWaitingTasks.erase(it);
      }
      else
      {
        ++it;
      }
    }
  }
  while(!cancelledTasks.empty())
  {
    Dali::AsyncTaskManager::Get().RemoveTask(cancelledTasks.back());
    cancelledTasks.pop_back();
  }
}

} // namespace Internal

} // namespace Text

} // namespace Ui

} //namespace DALI_NAMESPACE
