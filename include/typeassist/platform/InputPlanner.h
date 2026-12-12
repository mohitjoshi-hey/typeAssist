#pragma once

#include <typeassist/TextEngine.h>
#include <typeassist/platform/InputPlan.h>

// Converts a TextAction from the engine into explicit input execution steps.
class InputPlanner {
public:
    HookDecision decide(const TextAction& action) const;
};
