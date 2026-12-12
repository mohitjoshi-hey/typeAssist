#include <typeassist/platform/InputPlanner.h>

#include <algorithm>
#include <iostream>
#include <string>

using namespace std;

static int failures = 0;

static string kindName(InputStepKind kind) {
    switch (kind) {
    case InputStepKind::Backspace: return "Backspace";
    case InputStepKind::UnicodeText: return "UnicodeText";
    case InputStepKind::VirtualKeyDown: return "VirtualKeyDown";
    case InputStepKind::VirtualKeyUp: return "VirtualKeyUp";
    }
    return "Unknown";
}

static string describe(const InputPlan& plan) {
    string out = "[";
    for (size_t i = 0; i < plan.size(); ++i) {
        if (i > 0) out += ", ";
        out += kindName(plan[i].kind);
        if (!plan[i].text.empty()) out += "(\"" + plan[i].text + "\")";
        if (plan[i].virtualKey != 0) {
            out += "(vk=" + to_string(plan[i].virtualKey) + ")";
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
         << "  expected: swallow=" << (expectedSwallow ? "true" : "false")
         << " plan=" << describe(expectedPlan) << "\n"
         << "  actual:   swallow=" << (actual.swallow ? "true" : "false")
         << " plan=" << describe(actual.plan) << "\n";
}

static void checkTrue(const string& name, bool condition) {
    if (condition) {
        cout << "PASS: " << name << "\n";
    } else {
        ++failures;
        cout << "FAIL: " << name << "\n";
    }
}

static InputPlan backspacePlan(size_t count) {
    InputPlan plan;
    for (size_t i = 0; i < count; ++i) {
        plan.push_back(InputStep{InputStepKind::Backspace, ""});
    }
    return plan;
}

static InputPlan textPlan(const string& text) {
    return InputPlan{InputStep{InputStepKind::UnicodeText, text}};
}

static InputPlan replacePlan(size_t erase, const string& text) {
    InputPlan plan = backspacePlan(erase);
    if (!text.empty()) {
        plan.push_back(InputStep{InputStepKind::UnicodeText, text});
    }
    return plan;
}

int main() {
    InputPlanner planner;

    // --- PassThrough ---
    checkDecision("PassThrough is not swallowed and has no plan",
                  planner.decide({ActionType::PassThrough, "", 0}), false, {});

    // --- None ---
    checkDecision("None is swallowed and has no plan",
                  planner.decide({ActionType::None, "", 0}), true, {});

    // --- Replace ---
    checkDecision("Replace deletes then inserts",
                  planner.decide({ActionType::Replace, "hello", 1}), true,
                  replacePlan(1, "hello"));
    checkDecision("Replace deletes every erased character before inserting",
                  planner.decide({ActionType::Replace, "ab", 3}), true,
                  replacePlan(3, "ab"));
    checkDecision("Replace with empty text only deletes",
                  planner.decide({ActionType::Replace, "", 2}), true,
                  backspacePlan(2));
    checkDecision("Replace with zero erase only inserts",
                  planner.decide({ActionType::Replace, "hi", 0}), true,
                  textPlan("hi"));
    checkDecision("Replace with zero erase and empty text is a consumed no-op",
                  planner.decide({ActionType::Replace, "", 0}), true, {});

    // --- Insert ---
    checkDecision("Insert types the text",
                  planner.decide({ActionType::Insert, "abc", 0}), true,
                  textPlan("abc"));
    checkDecision("Insert with empty text is a consumed no-op",
                  planner.decide({ActionType::Insert, "", 0}), true, {});
    checkDecision("Insert ignores erase",
                  planner.decide({ActionType::Insert, "x", 5}), true,
                  textPlan("x"));

    // --- Delete ---
    checkDecision("Delete backspaces the erase count",
                  planner.decide({ActionType::Delete, "", 2}), true,
                  backspacePlan(2));
    checkDecision("Delete with zero erase is a consumed no-op",
                  planner.decide({ActionType::Delete, "", 0}), true, {});

    // Planned steps do not set a virtual key.
    {
        const HookDecision decision = planner.decide({ActionType::Replace, "z", 1});
        checkTrue("Planned steps leave virtualKey unset",
                  decision.plan.size() == 2 &&
                  decision.plan[0].virtualKey == 0 &&
                  decision.plan[1].virtualKey == 0);
    }

    // The planner must not mutate the action it was given.
    {
        TextAction action{ActionType::Replace, "text", 2};
        const TextAction before = action;
        (void)planner.decide(action);
        checkTrue("Planner does not mutate the TextAction",
                  action.type == before.type &&
                  action.text == before.text &&
                  action.erase == before.erase);
    }

    // Independent calls are deterministic.
    {
        TextAction action{ActionType::Replace, "ok", 2};
        const HookDecision first = planner.decide(action);
        const HookDecision second = planner.decide(action);
        checkDecision("Repeated calls give the expected plan (first)",
                      first, true, replacePlan(2, "ok"));
        checkDecision("Repeated calls give the expected plan (second)",
                      second, true, replacePlan(2, "ok"));
        checkTrue("Independent calls return equal decisions",
                  first.swallow == second.swallow &&
                  plansEqual(first.plan, second.plan));
    }

    // An unsupported action is not silently consumed.
    checkDecision("Unknown ActionType is passed through",
                  planner.decide({static_cast<ActionType>(99), "ignored", 4}),
                  false, {});

    if (failures == 0) {
        cout << "\nAll tests passed.\n";
        return 0;
    }
    cout << "\n" << failures << " test(s) failed.\n";
    return 1;
}
