#include <typeassist/platform/InputSession.h>

#include <optional>

InputSession::InputSession(const ICharacterResolver& resolver)
    : translator_(resolver) {}

HookDecision InputSession::handle(const RawKeyEvent& event) {
    const std::optional<KeyEvent> key = translator_.translate(event);
    if (!key.has_value()) {
        // Unsupported keys, key-up events, and injected input pass through
        // without touching engine state.
        return HookDecision{};
    }

    if (key->type == KeyType::Undo && !engine_.hasUndoHistory()) {
        // Nothing tracked can be undone, so let the application handle Ctrl+Z.
        return HookDecision{};
    }

    const TextAction action = engine_.process(*key);
    return planner_.decide(action);
}

void InputSession::reset() {
    engine_ = TextEngine{};
}
