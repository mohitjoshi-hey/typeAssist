#include <typeassist/windows/WindowsInputSink.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <vector>

namespace {

void appendVirtualKey(std::vector<INPUT>& inputs, WORD virtualKey, bool keyUp) {
    INPUT input = {};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = virtualKey;
    input.ki.wScan = static_cast<WORD>(MapVirtualKeyW(virtualKey, MAPVK_VK_TO_VSC));
    input.ki.dwFlags = keyUp ? KEYEVENTF_KEYUP : 0;
    input.ki.dwExtraInfo = static_cast<ULONG_PTR>(kTypeAssistInjectedExtraInfo);
    inputs.push_back(input);
}

void appendUnicodeChar(std::vector<INPUT>& inputs, unsigned char ch) {
    for (int up = 0; up < 2; ++up) {
        INPUT input = {};
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = 0;
        input.ki.wScan = ch;
        input.ki.dwFlags = KEYEVENTF_UNICODE;
        if (up != 0) {
            input.ki.dwFlags |= KEYEVENTF_KEYUP;
        }
        input.ki.dwExtraInfo = static_cast<ULONG_PTR>(kTypeAssistInjectedExtraInfo);
        inputs.push_back(input);
    }
}

}  // namespace

bool WindowsInputSink::execute(const InputPlan& plan) {
    if (plan.empty()) {
        return true;
    }

    std::vector<INPUT> inputs;
    inputs.reserve(plan.size() * 2);

    for (const InputStep& step : plan) {
        switch (step.kind) {
        case InputStepKind::Backspace:
            appendVirtualKey(inputs, VK_BACK, false);
            appendVirtualKey(inputs, VK_BACK, true);
            break;

        case InputStepKind::UnicodeText:
            for (unsigned char ch : step.text) {
                if (ch < 0x20 || ch > 0x7E) {
                    return false;
                }
                appendUnicodeChar(inputs, ch);
            }
            break;

        case InputStepKind::VirtualKeyDown:
            if (step.virtualKey == 0) {
                return false;
            }
            appendVirtualKey(inputs, step.virtualKey, false);
            break;

        case InputStepKind::VirtualKeyUp:
            if (step.virtualKey == 0) {
                return false;
            }
            appendVirtualKey(inputs, step.virtualKey, true);
            break;

        default:
            return false;
        }
    }

    if (inputs.empty()) {
        return true;
    }

    const UINT sent = SendInput(
        static_cast<UINT>(inputs.size()),
        inputs.data(),
        static_cast<int>(sizeof(INPUT)));
    return sent == inputs.size();
}
