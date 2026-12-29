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
#include <dali/devel-api/adaptor-framework/async-task-manager.h>
#include <chrono>
#include <cstdint>
#include <future>
#include <memory>
#include <string>

// INTERNAL INCLUDES
#include <dali-ui-test-suite-utils.h>
#include <dali-ui/ui-async-task-manager.h>
#include <dali-ui/ui-environment-variable.h>
#include <dali-ui/ui-event-thread-callback.h>

using namespace Dali;

namespace
{
/**
 * @brief Counts worker executions and event thread completions for a single task.
 * @note The event thread reads both counters after receiving the completion callback.
 */
struct WakeUpTask final : public AsyncTask
{
  /**
   * @brief Creates a task that counts completions on the event thread.
   */
  WakeUpTask()
  : AsyncTask(MakeCallback(this, &WakeUpTask::OnCompleted))
  {
  }

  WakeUpTask(const WakeUpTask&)            = delete;
  WakeUpTask& operator=(const WakeUpTask&) = delete;

  /**
   * @copydoc Dali::AsyncTask::Process()
   */
  void Process() override
  {
    ++processed;
  }

  /**
   * @copydoc Dali::AsyncTask::GetTaskName()
   */
  Dali::StringView GetTaskName() const override
  {
    return "WakeUpTask";
  }

  /**
   * @brief Counts the completed task.
   * @param[in] task The task returned by the worker
   */
  void OnCompleted(AsyncTaskPtr task)
  {
    DALI_TEST_CHECK(task.Get() == this);
    ++completed;
  }

protected:
  /**
   * @brief Releases the task when its last reference is dropped.
   */
  ~WakeUpTask() override = default;

public:
  uint32_t processed{0u};
  uint32_t completed{0u};
};
} // unnamed namespace

void utc_dali_async_task_worker_internal_startup(void)
{
  test_return_value = TET_UNDEF;
}

void utc_dali_async_task_worker_internal_cleanup(void)
{
  test_return_value = TET_PASS;
}

int UtcDaliAsyncTaskWorkerSingleThreadWakeUp(void)
{
  constexpr const char* THREAD_POOL_SIZE_VARIABLE = "DALI_ASYNC_MANAGER_THREAD_POOL_SIZE";
  const char*           previous                  = EnvironmentVariable::GetEnvironmentVariable(THREAD_POOL_SIZE_VARIABLE);
  const std::string     saved                     = previous ? previous : "";
  EnvironmentVariable::SetTestEnvironmentVariable(THREAD_POOL_SIZE_VARIABLE, "1");
  UiTestApplication application;
  auto              manager = AsyncTaskManager::Get();
  EnvironmentVariable::SetTestEnvironmentVariable(THREAD_POOL_SIZE_VARIABLE, saved.c_str());

  IntrusivePtr<WakeUpTask> task(new WakeUpTask());

  auto               workerCheckedQueue = std::make_shared<std::promise<void>>();
  auto               queueChecked       = workerCheckedQueue->get_future();
  std::promise<void> resumeWorker;
  const auto         WaitForTaskSubmission = [workerCheckedQueue, resume = resumeWorker.get_future().share()]
  {
    workerCheckedQueue->set_value();
    resume.wait();
  };
  Test::AsyncTaskManager::SetBeforeWorkerWaitCallback(WaitForTaskSubmission);

  // Start the sole worker and wait for it to find the queue empty.
  manager.AddTask(nullptr);
  const bool reachedEmptyQueue = queueChecked.wait_for(std::chrono::seconds(5)) == std::future_status::ready;
  if(reachedEmptyQueue)
  {
    // Submit while the worker is between its empty queue check and its wait.
    manager.AddTask(task);
  }
  // Release the worker even on timeout so teardown can join it.
  resumeWorker.set_value();

  DALI_TEST_CHECK(reachedEmptyQueue);
  DALI_TEST_CHECK(Test::WaitForEventThreadTrigger(1, 5, true));
  DALI_TEST_EQUALS(task->completed, 1u, TEST_LOCATION);
  DALI_TEST_EQUALS(task->processed, 1u, TEST_LOCATION);
  END_TEST;
}
