#include <typeassist/windows/WindowsCharacterResolver.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <iostream>
#include <optional>

using namespace std;

static int failures = 0;

static void checkTrue(const string& name, bool condition) {
    if (condition) {
        cout << "PASS: " << name << "\n";
    } else {
        ++failures;
        cout << "FAIL: " << name << "\n";
    }
}

static RawKeyEvent keyDownForVirtualKey(UINT virtualKey, bool shift) {
    RawKeyEvent event;
    event.virtualKey = virtualKey;
    event.scanCode = MapVirtualKeyW(virtualKey, MAPVK_VK_TO_VSC);
    event.modifiers.shift = shift;
    event.isKeyDown = true;
    return event;
}

int main() {
    WindowsCharacterResolver resolver;

    checkTrue("Unsupported key is rejected",
              !resolver.resolve(keyDownForVirtualKey(VK_F1, false)).has_value());
    checkTrue("Control character is rejected",
              !resolver.resolve(keyDownForVirtualKey(VK_RETURN, false)).has_value());

    RawKeyEvent injected = keyDownForVirtualKey('A', false);
    injected.isInjected = true;
    checkTrue("Injected event is rejected", !resolver.resolve(injected).has_value());

    RawKeyEvent keyUp = keyDownForVirtualKey('A', false);
    keyUp.isKeyDown = false;
    checkTrue("Key-up event is rejected", !resolver.resolve(keyUp).has_value());

    const wchar_t characters[] = L"aZ09.,;/-";
    for (wchar_t character : characters) {
        const SHORT scan = VkKeyScanW(character);
        if (scan == -1) {
            continue;
        }
        const BYTE modifiers = HIBYTE(scan);
        if ((modifiers & 0x06) != 0) {
            continue; // Requires Ctrl or Alt on this layout.
        }
        const RawKeyEvent event = keyDownForVirtualKey(
            LOBYTE(scan), (modifiers & 0x01) != 0);
        const optional<char> resolved = resolver.resolve(event);
        checkTrue(
            string("Printable ASCII character resolves: ") +
                static_cast<char>(character),
            resolved.has_value() && *resolved == static_cast<char>(character));
    }

    if (failures == 0) {
        cout << "\nAll tests passed.\n";
        return 0;
    }
    cout << "\n" << failures << " test(s) failed.\n";
    return 1;
}
