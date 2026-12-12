#include <typeassist/platform/InputPlanner.h>

#include <cstddef>

namespace {

void appendBackspaces(InputPlan& plan, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        plan.push_back(InputStep{InputStepKind::Backspace, ""});
    }
}

}  // namespace

HookDecision InputPlanner::decide(const TextAction& action) const {
    HookDecision decision;

    switch (action.type) {
    case ActionType::PassThrough:
        // The original key reaches the application untouched.
        return decision;

    case ActionType::None:
        // Consume the key; the engine intentionally changes nothing on screen.
        decision.swallow = true;
        return decision;

    case ActionType::Replace:
        decision.swallow = true;
        appendBackspaces(decision.plan, action.erase);
        if (!action.text.empty()) {
            decision.plan.push_back(InputStep{InputStepKind::UnicodeText, action.text});
        }
        return decision;

    case ActionType::Insert:
        decision.swallow = true;
        if (!action.text.empty()) {
            decision.plan.push_back(InputStep{InputStepKind::UnicodeText, action.text});
        }
        return decision;

    case ActionType::Delete:
        decision.swallow = true;
        appendBackspaces(decision.plan, action.erase);
        return decision;

    default:
        // An ActionType outside the known values can only come from a bad cast.
        // Let the original key through rather than consuming it without a plan.
        return decision;
    }
}
