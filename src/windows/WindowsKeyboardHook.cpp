#include <typeassist/windows/WindowsKeyboardHook.h>

#include <typeassist/platform/InputSession.h>
#include <typeassist/windows/WindowsCharacterResolver.h>
#include <typeassist/windows/WindowsInputSink.h>
#include <typeassist/windows/WindowsMessageLoop.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <atomic>
#include <cstdint>

struct WindowsKeyboardHook::Impl {
    WindowsCharacterResolver resolver_;
    InputSession session_;
    WindowsInputSink sink_;
    WindowsMessageLoop loop_;

    HHOOK hook_ = nullptr;
    std::atomic<bool> running_{false};
    std::atomic<bool> enabled_{false};
    std::atomic<bool> failed_{false};

    bool leftShift_ = false;
    bool rightShift_ = false;
    bool leftCtrl_ = false;
    bool rightCtrl_ = false;
    bool leftAlt_ = false;
    bool rightAlt_ = false;
    bool leftWin_ = false;
    bool rightWin_ = false;
    bool lastWasDown_ = false;
    DWORD lastVirtualKey_ = 0;

    static thread_local Impl* active_;

    Impl() : resolver_(), session_(resolver_) {}

    ~Impl() {
        stop();
    }

    static LRESULT CALLBACK hookProc(int nCode, WPARAM wParam, LPARAM lParam);

    bool installOnLoopThread() {
        active_ = nullptr;
        hook_ = SetWindowsHookExW(
            WH_KEYBOARD_LL,
            &Impl::hookProc,
            GetModuleHandleW(nullptr),
            0);
        if (hook_ == nullptr) {
            return false;
        }
        active_ = this;
        return true;
    }

    void uninstallOnLoopThread() {
        if (active_ == this) {
            active_ = nullptr;
        }
        if (hook_ != nullptr) {
            UnhookWindowsHookEx(hook_);
            hook_ = nullptr;
        }
    }

    bool start() {
        if (running_.load()) {
            return true;
        }
        if (!loop_.start()) {
            return false;
        }

        enabled_.store(false);
        failed_.store(false);
        const bool installed = loop_.invoke([this] { return installOnLoopThread(); });
        if (!installed) {
            loop_.stop();
            running_.store(false);
            return false;
        }

        running_.store(true);
        return true;
    }

    void stop() {
        running_.store(false);
        enabled_.store(false);
        if (loop_.isRunning()) {
            loop_.invoke([this] { uninstallOnLoopThread(); });
        }
        loop_.stop();
        session_.reset();
        failed_.store(false);
    }

    void setEnabled(bool value) {
        if (!running_.load()) {
            return;
        }
        if (!value) {
            enabled_.store(false);
            return;
        }
        loop_.invoke([this] {
            session_.reset();
            failed_.store(false);
            enabled_.store(true);
        });
    }

    bool isInjected(const KBDLLHOOKSTRUCT& info) const {
        const bool injectedFlag =
            (info.flags & LLKHF_INJECTED) != 0 ||
            (info.flags & LLKHF_LOWER_IL_INJECTED) != 0;
        const bool ownTag =
            static_cast<std::uintptr_t>(info.dwExtraInfo) ==
            kTypeAssistInjectedExtraInfo;
        return injectedFlag || ownTag;
    }

    void updateModifiers(DWORD virtualKey, bool down) {
        switch (virtualKey) {
        case VK_SHIFT:
            leftShift_ = down;
            rightShift_ = down;
            break;
        case VK_LSHIFT:
            leftShift_ = down;
            break;
        case VK_RSHIFT:
            rightShift_ = down;
            break;
        case VK_CONTROL:
            leftCtrl_ = down;
            rightCtrl_ = down;
            break;
        case VK_LCONTROL:
            leftCtrl_ = down;
            break;
        case VK_RCONTROL:
            rightCtrl_ = down;
            break;
        case VK_MENU:
            leftAlt_ = down;
            rightAlt_ = down;
            break;
        case VK_LMENU:
            leftAlt_ = down;
            break;
        case VK_RMENU:
            rightAlt_ = down;
            break;
        case VK_LWIN:
            leftWin_ = down;
            break;
        case VK_RWIN:
            rightWin_ = down;
            break;
        default:
            break;
        }
    }

    ModifierState currentModifiers() const {
        ModifierState modifiers;
        modifiers.shift = leftShift_ || rightShift_;
        modifiers.ctrl = leftCtrl_ || rightCtrl_;
        modifiers.alt = leftAlt_ || rightAlt_;
        modifiers.win = leftWin_ || rightWin_;
        return modifiers;
    }

    LRESULT handleHook(int nCode, WPARAM wParam, LPARAM lParam) {
        if (nCode < 0 || lParam == 0) {
            return CallNextHookEx(nullptr, nCode, wParam, lParam);
        }

        try {
            const KBDLLHOOKSTRUCT* info =
                reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
            const bool keyDown =
                wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN;
            const bool keyUp =
                wParam == WM_KEYUP || wParam == WM_SYSKEYUP;
            if (!keyDown && !keyUp) {
                return CallNextHookEx(nullptr, nCode, wParam, lParam);
            }

            // Never process synthetic input, including our own injected plans.
            if (isInjected(*info)) {
                return CallNextHookEx(nullptr, nCode, wParam, lParam);
            }

            updateModifiers(info->vkCode, keyDown);

            if (!enabled_.load()) {
                return CallNextHookEx(nullptr, nCode, wParam, lParam);
            }

            if (!keyDown) {
                lastWasDown_ = false;
                return CallNextHookEx(nullptr, nCode, wParam, lParam);
            }

            RawKeyEvent raw;
            raw.virtualKey = info->vkCode;
            raw.scanCode = info->scanCode;
            raw.modifiers = currentModifiers();
            raw.isKeyDown = true;
            raw.isRepeat = lastWasDown_ && lastVirtualKey_ == info->vkCode;
            raw.isInjected = false;
            lastWasDown_ = true;
            lastVirtualKey_ = info->vkCode;

            const HookDecision decision = session_.handle(raw);
            if (!decision.swallow) {
                return CallNextHookEx(nullptr, nCode, wParam, lParam);
            }

            // Execute synchronously before returning so later keystrokes cannot
            // overtake this replacement plan.
            if (!decision.plan.empty() && !sink_.execute(decision.plan)) {
                enabled_.store(false);
                failed_.store(true);
                session_.reset();
            }
            return 1;
        } catch (...) {
            enabled_.store(false);
            failed_.store(true);
            try {
                session_.reset();
            } catch (...) {
            }
            return CallNextHookEx(nullptr, nCode, wParam, lParam);
        }
    }
};

thread_local WindowsKeyboardHook::Impl* WindowsKeyboardHook::Impl::active_ = nullptr;

LRESULT CALLBACK WindowsKeyboardHook::Impl::hookProc(
    int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode < 0 || active_ == nullptr) {
        return CallNextHookEx(nullptr, nCode, wParam, lParam);
    }
    return active_->handleHook(nCode, wParam, lParam);
}

WindowsKeyboardHook::WindowsKeyboardHook()
    : impl_(std::make_unique<Impl>()) {}

WindowsKeyboardHook::~WindowsKeyboardHook() {
    if (impl_) {
        impl_->stop();
    }
}

bool WindowsKeyboardHook::start() {
    return impl_ && impl_->start();
}

void WindowsKeyboardHook::enable() {
    if (impl_) {
        impl_->setEnabled(true);
    }
}

void WindowsKeyboardHook::pause() {
    if (impl_) {
        impl_->setEnabled(false);
    }
}

void WindowsKeyboardHook::resume() {
    if (impl_) {
        impl_->setEnabled(true);
    }
}

void WindowsKeyboardHook::stop() {
    if (impl_) {
        impl_->stop();
    }
}

bool WindowsKeyboardHook::isRunning() const {
    return impl_ && impl_->running_.load();
}

bool WindowsKeyboardHook::isEnabled() const {
    return impl_ && impl_->running_.load() && impl_->enabled_.load();
}

bool WindowsKeyboardHook::hasFailed() const {
    return impl_ && impl_->failed_.load();
}
