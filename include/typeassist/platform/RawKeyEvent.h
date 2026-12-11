#pragma once

#include <cstdint>

// Which modifier keys were held when a key event occurred.
struct ModifierState {
    bool ctrl = false;
    bool shift = false;
    bool alt = false;
    bool win = false;
};

// A platform-neutral description of one physical key event, before it is
// translated into a KeyEvent for the text engine.
struct RawKeyEvent {
    std::uint32_t virtualKey = 0;
    std::uint32_t scanCode = 0;
    ModifierState modifiers;
    bool isKeyDown = false;
    bool isRepeat = false;
    bool isInjected = false;
};
