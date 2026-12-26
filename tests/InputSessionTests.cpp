#include <typeassist/platform/InputSession.h>

#include <algorithm>
#include <iostream>
#include <optional>
#include <string>

using namespace std;

static constexpr uint32_t kPunctuationBase = 0x100;

class FakeCharacterResolver : public ICharacterResolver {
public:
    optional<char> resolve(const RawKeyEvent& event) const override {
        if (event.virtualKey >= 'A' && event.virtualKey <= 'Z') {
            char c = static_cast<char>(event.virtualKey);
            return event.modifiers.shift
                ? c
                : static_cast<char>(c - 'A' + 'a');
        }
        if (event.virtualKey > kPunctuationBase &&
            event.virtualKey <= kPunctuationBase + 0x7E) {
            return static_cast<char>(event.virtualKey - kPunctuationBase);
        }
        return nullopt;
    }
};

static int failures = 0;

static RawKeyEvent keyDown(uint32_t virtualKey) {
    RawKeyEvent event;
    event.virtualKey = virtualKey;
    event.isKeyDown = true;
    return event;
}

static RawKeyEvent keyDownForChar(char c) {
    if (c >= 'a' && c <= 'z') {
        return keyDown(static_cast<uint32_t>('A' + (c - 'a')));
    }
    if (c >= 'A' && c <= 'Z') {
        RawKeyEvent event = keyDown(static_cast<uint32_t>(c));
        event.modifiers.shift = true;
        return event;
    }
    return keyDown(kPunctuationBase + static_cast<uint32_t>(
        static_cast<unsigned char>(c)));
}

static RawKeyEvent keyUp(uint32_t virtualKey) {
    RawKeyEvent event;
    event.virtualKey = virtualKey;
    event.isKeyDown = false;
    return event;
}

static RawKeyEvent ctrlZ() {
    RawKeyEvent event = keyDown(VirtualKey::Z);
    event.modifiers.ctrl = true;
    return event;
}

static string kindName(InputStepKind kind) {
    switch (kind) {
    case InputStepKind::Backspace: return "Backspace";
    case InputStepKind::UnicodeText: return "UnicodeText";
    case InputStepKind::VirtualKeyDown: return "VirtualKeyDown";
    case InputStepKind::VirtualKeyUp: return "VirtualKeyUp";
    }
    return "Unknown";
}

static string describe(const HookDecision& decision) {
    string out = decision.swallow ? "swallow=true plan=[" : "swallow=false plan=[";
    for (size_t i = 0; i < decision.plan.size(); ++i) {
        if (i > 0) out += ", ";
        out += kindName(decision.plan[i].kind);
        if (!decision.plan[i].text.empty()) {
            out += "(\"" + decision.plan[i].text + "\")";
        }
        if (decision.plan[i].virtualKey != 0) {
            out += "(vk=" + to_string(decision.plan[i].virtualKey) + ")";
        }
    }
    out += "]";
    return out;
}

static bool stepsEqual(const InputStep& a, const InputStep& b) {
    return a.kind == b.kind && a.text == b.text && a.virtualKey == b.virtualKey;
}

static bool plansEqual(const InputPlan& a, const InputPlan& b) {
    return a.size() == b.size() &&
           equal(a.begin(), a.end(), b.begin(),
                 [](const InputStep& x, const InputStep& y) {
                     return stepsEqual(x, y);
                 });
}

static void checkDecision(const string& name, const HookDecision& actual,
                          bool expectedSwallow, const InputPlan& expectedPlan) {
    if (actual.swallow == expectedSwallow && plansEqual(actual.plan, expectedPlan)) {
        cout << "PASS: " << name << "\n";
        return;
    }
    ++failures;
    cout << "FAIL: " << name << "\n"
         << "  expected: " << describe(HookDecision{expectedSwallow, expectedPlan}) << "\n"
         << "  actual:   " << describe(actual) << "\n";
}

static InputPlan textPlan(const string& text) {
    return InputPlan{InputStep{InputStepKind::UnicodeText, text}};
}

static InputPlan backspacePlan(size_t count) {
    InputPlan plan;
    for (size_t i = 0; i < count; ++i) {
        plan.push_back(InputStep{InputStepKind::Backspace, ""});
    }
    return plan;
}

int main() {
    FakeCharacterResolver resolver;

    // --- Normal character input ---
    {
        InputSession session(resolver);
        checkDecision("First character is capitalized through the pipeline",
                      session.handle(keyDownForChar('a')), true, textPlan("A"));
        checkDecision("Following lowercase character passes through",
                      session.handle(keyDownForChar('b')), false, {});
    }

    // --- Space and Enter ---
    {
        InputSession session(resolver);
        checkDecision("Space passes through",
                      session.handle(keyDown(VirtualKey::Space)), false, {});
        checkDecision("Enter passes through",
                      session.handle(keyDown(VirtualKey::Enter)), false, {});
        checkDecision("Enter prepares sentence capitalization for the next letter",
                      session.handle(keyDownForChar('a')), true, textPlan("A"));
    }
    {
        InputSession session(resolver);
        (void)session.handle(keyDownForChar('a'));
        (void)session.handle(keyDown(VirtualKey::Enter));
        checkDecision("First letter after Enter is capitalized",
                      session.handle(keyDownForChar('b')), true, textPlan("B"));
    }

    // --- Backspace ---
    {
        InputSession session(resolver);
        (void)session.handle(keyDownForChar('a'));
        checkDecision("Backspace passes through",
                      session.handle(keyDown(VirtualKey::Backspace)), false, {});
        checkDecision("Undo after Backspace restores the character",
                      session.handle(ctrlZ()), true, textPlan("A"));
    }

    // --- Automatic text replacement ---
    {
        InputSession session(resolver);
        (void)session.handle(keyDownForChar('a'));
        checkDecision("Comma passes through",
                      session.handle(keyDownForChar(',')), false, {});
        checkDecision("Letter after comma inserts the automatic space",
                      session.handle(keyDownForChar('b')), true, textPlan(" b"));
    }
    {
        InputSession session(resolver);
        for (char c : string("hello.")) {
            (void)session.handle(keyDownForChar(c));
        }
        (void)session.handle(keyDownForChar('w'));
        InputPlan expectedPlan = backspacePlan(1);
        expectedPlan.push_back(InputStep{InputStepKind::UnicodeText, " wo"});
        checkDecision("Sentence spacing replacement is planned",
                      session.handle(keyDownForChar('o')), true, expectedPlan);
    }

    // --- Arrow and navigation events ---
    {
        const uint32_t navigationKeys[] = {
            VirtualKey::ArrowLeft, VirtualKey::ArrowRight, VirtualKey::ArrowUp,
            VirtualKey::ArrowDown, VirtualKey::Home, VirtualKey::End
        };
        const char* navigationNames[] = {
            "ArrowLeft", "ArrowRight", "ArrowUp", "ArrowDown", "Home", "End"
        };
        for (size_t i = 0; i < 6; ++i) {
            InputSession session(resolver);
            (void)session.handle(keyDownForChar('a'));
            checkDecision(string(navigationNames[i]) + " passes through",
                          session.handle(keyDown(navigationKeys[i])), false, {});
        }
    }

    // --- Unsupported keys ---
    {
        InputSession session(resolver);
        checkDecision("Unsupported key passes through",
                      session.handle(keyDown(0x70)), false, {});
        checkDecision("Unsupported key leaves engine state untouched",
                      session.handle(keyDownForChar('a')), true, textPlan("A"));
    }
    {
        InputSession session(resolver);
        RawKeyEvent ctrlA = keyDownForChar('a');
        ctrlA.modifiers.ctrl = true;
        checkDecision("Unsupported Ctrl combination passes through",
                      session.handle(ctrlA), false, {});
        checkDecision("Unsupported Ctrl combination leaves engine state untouched",
                      session.handle(keyDownForChar('a')), true, textPlan("A"));
    }

    // --- Injected and key-up events ---
    {
        InputSession session(resolver);
        RawKeyEvent injected = keyDownForChar('a');
        injected.isInjected = true;
        checkDecision("Injected key passes through",
                      session.handle(injected), false, {});
        checkDecision("Injected key leaves engine state untouched",
                      session.handle(keyDownForChar('a')), true, textPlan("A"));
    }
    {
        InputSession session(resolver);
        checkDecision("Key-up event passes through",
                      session.handle(keyUp('A')), false, {});
        checkDecision("Key-up event leaves engine state untouched",
                      session.handle(keyDownForChar('a')), true, textPlan("A"));
    }

    // --- Successful Undo ---
    {
        InputSession session(resolver);
        (void)session.handle(keyDownForChar('a'));
        (void)session.handle(keyDownForChar('b'));
        checkDecision("Successful Undo plans a replacement",
                      session.handle(ctrlZ()), true, backspacePlan(1));
        checkDecision("Successful Undo updates engine history",
                      session.handle(ctrlZ()), true, backspacePlan(1));
    }

    // --- Empty Undo history ---
    {
        InputSession session(resolver);
        checkDecision("Undo with empty history passes through",
                      session.handle(ctrlZ()), false, {});
        checkDecision("Empty Undo leaves engine state untouched",
                      session.handle(keyDownForChar('a')), true, textPlan("A"));
    }
    {
        InputSession session(resolver);
        (void)session.handle(keyDownForChar('a'));
        checkDecision("Undo of the only edit is planned",
                      session.handle(ctrlZ()), true, backspacePlan(1));
        checkDecision("Undo after history is exhausted passes through",
                      session.handle(ctrlZ()), false, {});
    }

    // --- Reset clears tracked engine state ---
    {
        InputSession session(resolver);
        (void)session.handle(keyDownForChar('a'));
        (void)session.handle(keyDownForChar('b'));
        session.reset();
        checkDecision("Reset clears undo history",
                      session.handle(ctrlZ()), false, {});
        checkDecision("Reset starts a fresh sentence",
                      session.handle(keyDownForChar('a')), true, textPlan("A"));
    }

    // --- Unsafe Undo with non-empty history is consumed ---
    {
        InputSession session(resolver);
        for (char c : string("a.b")) {
            (void)session.handle(keyDownForChar(c));
        }
        for (int i = 0; i < 255; ++i) {
            (void)session.handle(keyDownForChar('c'));
        }
        (void)session.handle(keyDownForChar('('));
        checkDecision("Unsafe Undo with non-empty history is swallowed",
                      session.handle(ctrlZ()), true, {});
        checkDecision("Undo after unsafe failure passes through as empty",
                      session.handle(ctrlZ()), false, {});
    }

    if (failures == 0) {
        cout << "\nAll tests passed.\n";
        return 0;
    }
    cout << "\n" << failures << " test(s) failed.\n";
    return 1;
}
