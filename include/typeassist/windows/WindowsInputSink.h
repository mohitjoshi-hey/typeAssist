#pragma once

#include <cstdint>

#include <typeassist/platform/PlatformInterfaces.h>

// Marker placed in dwExtraInfo on every event injected by typeAssist.
inline constexpr std::uintptr_t kTypeAssistInjectedExtraInfo = 0x54594153u;

// Executes an InputPlan through the Windows SendInput API.
class WindowsInputSink : public IInputSink {
public:
    bool execute(const InputPlan& plan) override;
};
