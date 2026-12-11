#include <typeassist/platform/InputPlan.h>
#include <typeassist/platform/PlatformInterfaces.h>
#include <typeassist/platform/RawKeyEvent.h>

// Compile-only check: the platform-neutral headers must build on their own.
int main() {
    ModifierState modifiers;
    RawKeyEvent raw;
    InputStep step{InputStepKind::UnicodeText, "a"};
    InputPlan plan;
    plan.push_back(step);
    HookDecision decision;
    decision.swallow = true;
    decision.plan = plan;

    (void)modifiers;
    (void)raw;
    (void)decision;
    return 0;
}
