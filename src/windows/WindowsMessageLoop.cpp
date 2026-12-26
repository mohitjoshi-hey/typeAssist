#include <typeassist/windows/WindowsMessageLoop.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <chrono>
#include <future>
#include <memory>
#include <utility>

namespace {

constexpr UINT kRunTaskMessage = WM_APP + 0x41;

}  // namespace

WindowsMessageLoop::~WindowsMessageLoop() {
    stop();
}

bool WindowsMessageLoop::start() {
    std::lock_guard<std::mutex> lifecycleLock(lifecycleMutex_);
    if (running_.load()) {
        return true;
    }

    {
        std::lock_guard<std::mutex> readyLock(readyMutex_);
        ready_ = false;
    }

    try {
        thread_ = std::thread(&WindowsMessageLoop::run, this);
    } catch (...) {
        return false;
    }

    {
        std::unique_lock<std::mutex> readyLock(readyMutex_);
        readyCv_.wait(readyLock, [this] { return ready_; });
    }
    return running_.load();
}

void WindowsMessageLoop::stop() {
    std::lock_guard<std::mutex> lifecycleLock(lifecycleMutex_);
    if (!thread_.joinable()) {
        running_.store(false);
        return;
    }

    if (std::this_thread::get_id() == thread_.get_id()) {
        PostQuitMessage(0);
        return;
    }

    const DWORD tid = static_cast<DWORD>(threadId_.load());
    if (tid != 0) {
        PostThreadMessageW(tid, WM_QUIT, 0, 0);
    }
    thread_.join();
    running_.store(false);
    threadId_.store(0);

    std::lock_guard<std::mutex> tasksLock(tasksMutex_);
    tasks_.clear();
}

bool WindowsMessageLoop::post(Task task) {
    if (!task || !running_.load()) {
        return false;
    }

    const DWORD tid = static_cast<DWORD>(threadId_.load());
    if (tid == 0) {
        return false;
    }

    std::lock_guard<std::mutex> tasksLock(tasksMutex_);
    tasks_.push_back(std::move(task));
    if (!PostThreadMessageW(tid, kRunTaskMessage, 0, 0)) {
        tasks_.pop_back();
        return false;
    }
    return true;
}

bool WindowsMessageLoop::invoke(Task task) {
    if (!task || !running_.load()) {
        return false;
    }
    if (std::this_thread::get_id() == thread_.get_id()) {
        try {
            task();
            return true;
        } catch (...) {
            return false;
        }
    }

    std::shared_ptr<std::promise<bool>> promise =
        std::make_shared<std::promise<bool>>();
    std::future<bool> future = promise->get_future();
    const bool posted = post([task = std::move(task), promise]() mutable {
        bool ok = false;
        try {
            task();
            ok = true;
        } catch (...) {
            ok = false;
        }
        promise->set_value(ok);
    });
    if (!posted) {
        return false;
    }

    if (future.wait_for(std::chrono::seconds(5)) != std::future_status::ready) {
        return false;
    }
    try {
        return future.get();
    } catch (...) {
        return false;
    }
}

bool WindowsMessageLoop::isRunning() const {
    return running_.load();
}

std::uint32_t WindowsMessageLoop::threadId() const {
    return threadId_.load();
}

void WindowsMessageLoop::run() {
    const DWORD tid = GetCurrentThreadId();
    threadId_.store(static_cast<std::uint32_t>(tid));

    MSG message = {};
    PeekMessageW(&message, nullptr, WM_USER, WM_USER, PM_NOREMOVE);

    running_.store(true);
    {
        std::lock_guard<std::mutex> readyLock(readyMutex_);
        ready_ = true;
    }
    readyCv_.notify_all();

    while (true) {
        const BOOL result = GetMessageW(&message, nullptr, 0, 0);
        if (result <= 0) {
            break;
        }
        if (message.message == kRunTaskMessage) {
            drainTasks();
        }
    }

    running_.store(false);
    threadId_.store(0);
}

void WindowsMessageLoop::drainTasks() {
    std::deque<Task> pending;
    {
        std::lock_guard<std::mutex> tasksLock(tasksMutex_);
        pending.swap(tasks_);
    }
    for (Task& task : pending) {
        try {
            task();
        } catch (...) {
            // A failed task must not terminate the message pump.
        }
    }
}
