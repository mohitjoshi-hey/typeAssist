#include <typeassist/platform/KeyTranslator.h>

#include <optional>

KeyTranslator::KeyTranslator(const ICharacterResolver& resolver)
    : resolver_(resolver) {}

std::optional<KeyEvent> KeyTranslator::translate(const RawKeyEvent& event) const {
    // Key-up events and synthetic input must not reach the engine.
    if (!event.isKeyDown || event.isInjected) {
        return std::nullopt;
    }

    if (event.modifiers.ctrl) {
        if (!event.modifiers.shift && !event.modifiers.alt && !event.modifiers.win &&
            (event.virtualKey == VirtualKey::Z || event.virtualKey == 'z')) {
            return KeyEvent{KeyType::Undo, '\0'};
        }
        return std::nullopt;
    }

    if (event.modifiers.alt || event.modifiers.win) {
        return std::nullopt;
    }

    switch (event.virtualKey) {
    case VirtualKey::Space:
        if (event.modifiers.shift) return std::nullopt;
        return KeyEvent{KeyType::Space, '\0'};
    case VirtualKey::Enter:
        if (event.modifiers.shift) return std::nullopt;
        return KeyEvent{KeyType::Enter, '\0'};
    case VirtualKey::Backspace:
        if (event.modifiers.shift) return std::nullopt;
        return KeyEvent{KeyType::Backspace, '\0'};
    case VirtualKey::ArrowLeft:
        if (event.modifiers.shift) return std::nullopt;
        return KeyEvent{KeyType::ArrowLeft, '\0'};
    case VirtualKey::ArrowRight:
        if (event.modifiers.shift) return std::nullopt;
        return KeyEvent{KeyType::ArrowRight, '\0'};
    case VirtualKey::ArrowUp:
        if (event.modifiers.shift) return std::nullopt;
        return KeyEvent{KeyType::ArrowUp, '\0'};
    case VirtualKey::ArrowDown:
        if (event.modifiers.shift) return std::nullopt;
        return KeyEvent{KeyType::ArrowDown, '\0'};
    case VirtualKey::Home:
        if (event.modifiers.shift) return std::nullopt;
        return KeyEvent{KeyType::Home, '\0'};
    case VirtualKey::End:
        if (event.modifiers.shift) return std::nullopt;
        return KeyEvent{KeyType::End, '\0'};
    default:
        break;
    }

    // Shift is passed through to the resolver so it can produce uppercase
    // letters and shifted symbols.
    const std::optional<char> character = resolver_.resolve(event);
    if (!character.has_value() || *character == '\0') {
        return std::nullopt;
    }
    return KeyEvent{KeyType::Character, *character};
}
