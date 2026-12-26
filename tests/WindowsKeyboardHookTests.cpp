#include <typeassist/windows/WindowsInputSink.h>
#include <typeassist/windows/WindowsKeyboardHook.h>

#include <iostream>
#include <string>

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

int main() {
    WindowsInputSink sink;
    checkTrue("Empty input plan succeeds without injecting input",
              sink.execute({}));

    WindowsKeyboardHook hook;
    checkTrue("New hook is not running", !hook.isRunning());
    checkTrue("New hook is not enabled", !hook.isEnabled());
    checkTrue("Enabling a stopped hook is a no-op", (hook.enable(), !hook.isEnabled()));

    checkTrue("Hook starts and installs successfully", hook.start());
    checkTrue("Started hook reports running", hook.isRunning());
    checkTrue("Hook starts paused", !hook.isEnabled());

    hook.enable();
    checkTrue("Enable turns processing on", hook.isEnabled());
    hook.pause();
    checkTrue("Pause turns processing off", !hook.isEnabled());
    checkTrue("Paused hook remains running", hook.isRunning());

    hook.resume();
    checkTrue("Resume turns processing back on", hook.isEnabled());
    checkTrue("Resume does not report failure", !hook.hasFailed());

    hook.stop();
    checkTrue("Stopped hook reports not running", !hook.isRunning());
    checkTrue("Stopped hook reports not enabled", !hook.isEnabled());
    checkTrue("Stopping twice is safe", (hook.stop(), !hook.isRunning()));

    if (failures == 0) {
        cout << "\nAll tests passed.\n";
        return 0;
    }
    cout << "\n" << failures << " test(s) failed.\n";
    return 1;
}
