#include <typeassist/platform/KeyTranslator.h>

#include <iostream>
#include <optional>
#include <string>

using namespace std;

static int failures = 0;

class FakeCharacterResolver : public ICharacterResolver {
public:
    optional<char> resolve(const RawKeyEvent& event) const override {
        if (event.virtualKey == 'A') {
            return event.modifiers.shift ? 'A' : 'a';
        }
        if (event.virtualKey == '1') {
            return event.modifiers.shift ? '!' : '1';
        }
        return nullopt;
    }
};

static string typeName(KeyType type) {
    switch (type) {
    case KeyType::Character: return "Character";
    case KeyType::Space: return "Space";
    case KeyType::Backspace: return "Backspace";
    case KeyType::Enter: return "Enter";
    case KeyType::ArrowLeft: return "ArrowLeft";
    case KeyType::ArrowRight: return "ArrowRight";
    case KeyType::ArrowUp: return "ArrowUp";
    case KeyType::ArrowDown: return "ArrowDown";
    case KeyType::Home: return "Home";
    case KeyType::End: return "End";
    case KeyType::Undo: return "Undo";
    }
    return "Unknown";
}

static string describe(const optional<KeyEvent>& event) {
    if (!event.has_value()) return "<none>";
    string out = typeName(event->type);
    if (event->type == KeyType::Character) {
        out += "('";
        out += event->character;
        out += "')";
    }
    return out;
}

static void checkTranslation(const string& name, const KeyTranslator& translator,
                             const RawKeyEvent& raw,
                             const optional<KeyEvent>& expected) {
    const optional<KeyEvent> actual = translator.translate(raw);
    const bool matches = actual.has_value() == expected.has_value() &&
                         (!expected.has_value() ||
                          (actual->type == expected->type &&
                           actual->character == expected->character));
    if (matches) {
        cout << "PASS: " << name << "\n";
        return;
    }
    ++failures;
    cout << "FAIL: " << name << "\n"
         << "  expected: " << describe(expected) << "\n"
         << "  actual:   " << describe(actual) << "\n";
}

static RawKeyEvent keyDown(uint32_t virtualKey) {
    RawKeyEvent event;
    event.virtualKey = virtualKey;
    event.isKeyDown = true;
    return event;
}

int main() {
    FakeCharacterResolver resolver;
    KeyTranslator translator(resolver);

    // --- Character translation ---
    checkTranslation("Letter resolves through the character resolver",
                     translator, keyDown('A'),
                     KeyEvent{KeyType::Character, 'a'});
    {
        RawKeyEvent raw = keyDown('A');
        raw.modifiers.shift = true;
        checkTranslation("Shifted letter is resolved with modifiers",
                         translator, raw,
                         KeyEvent{KeyType::Character, 'A'});
    }
    {
        RawKeyEvent raw = keyDown('1');
        raw.modifiers.shift = true;
        checkTranslation("Shifted symbol is resolved with modifiers",
                         translator, raw,
                         KeyEvent{KeyType::Character, '!'});
    }

    // --- Named keys ---
    checkTranslation("Space maps to Space", translator,
                     keyDown(VirtualKey::Space), KeyEvent{KeyType::Space, '\0'});
    checkTranslation("Enter maps to Enter", translator,
                     keyDown(VirtualKey::Enter), KeyEvent{KeyType::Enter, '\0'});
    checkTranslation("Backspace maps to Backspace", translator,
                     keyDown(VirtualKey::Backspace),
                     KeyEvent{KeyType::Backspace, '\0'});
    checkTranslation("ArrowLeft maps to ArrowLeft", translator,
                     keyDown(VirtualKey::ArrowLeft),
                     KeyEvent{KeyType::ArrowLeft, '\0'});
    checkTranslation("ArrowRight maps to ArrowRight", translator,
                     keyDown(VirtualKey::ArrowRight),
                     KeyEvent{KeyType::ArrowRight, '\0'});
    checkTranslation("ArrowUp maps to ArrowUp", translator,
                     keyDown(VirtualKey::ArrowUp),
                     KeyEvent{KeyType::ArrowUp, '\0'});
    checkTranslation("ArrowDown maps to ArrowDown", translator,
                     keyDown(VirtualKey::ArrowDown),
                     KeyEvent{KeyType::ArrowDown, '\0'});
    checkTranslation("Home maps to Home", translator,
                     keyDown(VirtualKey::Home), KeyEvent{KeyType::Home, '\0'});
    checkTranslation("End maps to End", translator,
                     keyDown(VirtualKey::End), KeyEvent{KeyType::End, '\0'});

    // --- Ctrl+Z ---
    {
        RawKeyEvent raw = keyDown(VirtualKey::Z);
        raw.modifiers.ctrl = true;
        checkTranslation("Ctrl+Z maps to Undo", translator, raw,
                         KeyEvent{KeyType::Undo, '\0'});
    }

    // --- Ignored events ---
    {
        RawKeyEvent raw = keyDown('A');
        raw.isKeyDown = false;
        checkTranslation("Key-up event is ignored", translator, raw, nullopt);
    }
    {
        RawKeyEvent raw = keyDown(VirtualKey::Space);
        raw.isKeyDown = false;
        checkTranslation("Named key-up event is ignored", translator, raw, nullopt);
    }
    {
        RawKeyEvent raw = keyDown('A');
        raw.isInjected = true;
        checkTranslation("Injected character event is ignored", translator, raw,
                         nullopt);
    }
    {
        RawKeyEvent raw = keyDown(VirtualKey::ArrowLeft);
        raw.isInjected = true;
        checkTranslation("Injected named key event is ignored", translator, raw,
                         nullopt);
    }
    {
        RawKeyEvent raw = keyDown(VirtualKey::Z);
        raw.modifiers.ctrl = true;
        raw.isInjected = true;
        checkTranslation("Injected Ctrl+Z event is ignored", translator, raw,
                         nullopt);
    }

    // --- Unsupported keys and modifiers ---
    checkTranslation("Unsupported key is ignored", translator, keyDown(0x70),
                     nullopt);
    {
        RawKeyEvent raw = keyDown('A');
        raw.modifiers.ctrl = true;
        checkTranslation("Ctrl+letter is unsupported", translator, raw, nullopt);
    }
    {
        RawKeyEvent raw = keyDown('A');
        raw.modifiers.alt = true;
        checkTranslation("Alt+letter is unsupported", translator, raw, nullopt);
    }
    {
        RawKeyEvent raw = keyDown('A');
        raw.modifiers.win = true;
        checkTranslation("Win+letter is unsupported", translator, raw, nullopt);
    }
    {
        RawKeyEvent raw = keyDown(VirtualKey::Z);
        raw.modifiers.ctrl = true;
        raw.modifiers.shift = true;
        checkTranslation("Ctrl+Shift+Z is unsupported", translator, raw, nullopt);
    }
    {
        RawKeyEvent raw = keyDown(VirtualKey::Z);
        raw.modifiers.ctrl = true;
        raw.modifiers.alt = true;
        checkTranslation("Ctrl+Alt+Z is unsupported", translator, raw, nullopt);
    }
    {
        RawKeyEvent raw = keyDown(VirtualKey::ArrowLeft);
        raw.modifiers.shift = true;
        checkTranslation("Shift+navigation key is unsupported", translator, raw,
                         nullopt);
    }
    {
        RawKeyEvent raw = keyDown(VirtualKey::Space);
        raw.modifiers.shift = true;
        checkTranslation("Shift+Space is unsupported", translator, raw, nullopt);
    }

    // --- Repeated key-down still translates ---
    {
        RawKeyEvent raw = keyDown('A');
        raw.isRepeat = true;
        checkTranslation("Repeated key-down still translates", translator, raw,
                         KeyEvent{KeyType::Character, 'a'});
    }

    if (failures == 0) {
        cout << "\nAll tests passed.\n";
        return 0;
    }
    cout << "\n" << failures << " test(s) failed.\n";
    return 1;
}
