#pragma once

#include <optional>

#include <typeassist/platform/PlatformInterfaces.h>

// Resolves supported printable ASCII characters from raw Windows key events.
class WindowsCharacterResolver : public ICharacterResolver {
public:
    std::optional<char> resolve(const RawKeyEvent& event) const override;
};
