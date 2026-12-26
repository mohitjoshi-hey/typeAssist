#pragma once

#include <typeassist/TextEngine.h>
#include <typeassist/platform/InputPlan.h>
#include <typeassist/platform/InputPlanner.h>
#include <typeassist/platform/KeyTranslator.h>
#include <typeassist/platform/RawKeyEvent.h>

// Connects raw key translation, text processing, and input planning for one
// stream of keyboard events.
class InputSession {
public:
    explicit InputSession(const ICharacterResolver& resolver);

    HookDecision handle(const RawKeyEvent& event);
    void reset();

private:
    KeyTranslator translator_;
    TextEngine engine_;
    InputPlanner planner_;
};
