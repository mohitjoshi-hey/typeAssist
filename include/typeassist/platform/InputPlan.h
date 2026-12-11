#pragma once

#include <cstdint>
#include <string>
#include <vector>

// One primitive input operation that a platform adapter can execute.
enum class InputStepKind {
    Backspace,      // erase one character before the cursor
    UnicodeText,    // insert `text` at the cursor
    VirtualKeyDown, // press `virtualKey`
    VirtualKeyUp    // release `virtualKey`
};

struct InputStep {
    InputStepKind kind;
    std::string text;
    std::uint16_t virtualKey = 0;
};

// The ordered sequence of steps needed to carry out a TextAction.
using InputPlan = std::vector<InputStep>;

// What the input layer should do with the physical key that produced an action.
struct HookDecision {
    bool swallow = false;
    InputPlan plan;
};
