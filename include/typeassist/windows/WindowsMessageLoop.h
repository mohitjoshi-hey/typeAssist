#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>

// Runs a dedicated Windows message-pump thread and dispatches queued tasks on it.
class WindowsMessageLoop {
public:
    using Task = std::function<void()>;

    WindowsMessageLoop() = default;
    ~WindowsMessageLoop();

    WindowsMessageLoop(const WindowsMessageLoop&) = delete;
    WindowsMessageLoop& operator=(const WindowsMessageLoop&) = delete;

    bool start();
    void stop();
    bool post(Task task);
    bool invoke(Task task);
    bool isRunning() const;
    std::uint32_t threadId() const;

private:
    void run();
    void drainTasks();

    std::thread thread_;
    std::atomic<bool> running_{false};
    std::atomic<std::uint32_t> threadId_{0};
    std::mutex lifecycleMutex_;
    std::mutex readyMutex_;
    std::condition_variable readyCv_;
    bool ready_ = false;
    std::mutex tasksMutex_;
    std::deque<Task> tasks_;
};
