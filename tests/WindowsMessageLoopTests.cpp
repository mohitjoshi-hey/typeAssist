#include <typeassist/windows/WindowsMessageLoop.h>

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
    WindowsMessageLoop loop;
    checkTrue("New message loop is not running", !loop.isRunning());
    checkTrue("Starting the message loop succeeds", loop.start());
    checkTrue("Started message loop reports running", loop.isRunning());

    int value = 0;
    checkTrue("Synchronous invoke runs on the loop thread",
              loop.invoke([&] { value = 42; }));
    checkTrue("Synchronous invoke executed the task", value == 42);

    int posted = 0;
    checkTrue("Posted task is accepted", loop.post([&] { ++posted; }));
    checkTrue("Barrier invoke waits behind posted task",
              loop.invoke([&] { value = 7; }));
    checkTrue("Posted task ran before the barrier", posted == 1);
    checkTrue("Barrier invoke ran", value == 7);

    loop.stop();
    checkTrue("Stopped message loop reports not running", !loop.isRunning());
    checkTrue("Post to stopped loop is rejected",
              !loop.post([&] { ++posted; }));
    checkTrue("Stopped loop can be restarted", loop.start());
    checkTrue("Restarted loop reports running", loop.isRunning());
    loop.stop();
    checkTrue("Second stop leaves loop stopped", !loop.isRunning());

    if (failures == 0) {
        cout << "\nAll tests passed.\n";
        return 0;
    }
    cout << "\n" << failures << " test(s) failed.\n";
    return 1;
}
