#pragma once

#include <memory>

// Installs a low-level Windows keyboard hook on a dedicated message-loop thread
// and runs raw key events through the platform-neutral input pipeline.
class WindowsKeyboardHook {
public:
    WindowsKeyboardHook();
    ~WindowsKeyboardHook();

    WindowsKeyboardHook(const WindowsKeyboardHook&) = delete;
    WindowsKeyboardHook& operator=(const WindowsKeyboardHook&) = delete;

    bool start();
    void enable();
    void pause();
    void resume();
    void stop();

    bool isRunning() const;
    bool isEnabled() const;
    bool hasFailed() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
