#include <typeassist/windows/WindowsCharacterResolver.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <optional>

std::optional<char> WindowsCharacterResolver::resolve(const RawKeyEvent& event) const {
    if (!event.isKeyDown || event.isInjected) {
        return std::nullopt;
    }
    if (event.modifiers.ctrl || event.modifiers.alt || event.modifiers.win) {
        return std::nullopt;
    }

    BYTE keyboardState[256] = {};
    if (event.modifiers.shift) {
        keyboardState[VK_SHIFT] = 0x80;
        keyboardState[VK_LSHIFT] = 0x80;
    }

    wchar_t buffer[8] = {};
    const int result = ToUnicodeEx(
        static_cast<UINT>(event.virtualKey),
        static_cast<UINT>(event.scanCode),
        keyboardState,
        buffer,
        static_cast<int>(sizeof(buffer) / sizeof(buffer[0])),
        0,
        GetKeyboardLayout(0));

    // 0: no translation, -1: dead key, >1: multiple characters (e.g. IME).
    if (result != 1) {
        return std::nullopt;
    }

    const wchar_t ch = buffer[0];
    if (ch < 0x20 || ch > 0x7E) {
        return std::nullopt;
    }
    return static_cast<char>(ch);
}
