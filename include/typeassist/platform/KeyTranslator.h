#pragma once

#include <cstdint>
#include <optional>

#include <typeassist/TextEngine.h>
#include <typeassist/platform/PlatformInterfaces.h>
#include <typeassist/platform/RawKeyEvent.h>

// Platform-neutral numeric codes for the keys KeyTranslator recognises.
// Platform adapters map their native key codes onto these values.
namespace VirtualKey {
inline constexpr std::uint32_t Backspace = 0x08;
inline constexpr std::uint32_t Enter = 0x0D;
inline constexpr std::uint32_t Space = 0x20;
inline constexpr std::uint32_t End = 0x23;
inline constexpr std::uint32_t Home = 0x24;
inline constexpr std::uint32_t ArrowLeft = 0x25;
inline constexpr std::uint32_t ArrowUp = 0x26;
inline constexpr std::uint32_t ArrowRight = 0x27;
inline constexpr std::uint32_t ArrowDown = 0x28;
inline constexpr std::uint32_t Z = 0x5A;
}  // namespace VirtualKey

// Translates one platform-neutral raw key event into a core KeyEvent.
// Events that should not reach the engine (key-up, injected input, unsupported
// keys, and unsupported modifier combinations) return std::nullopt.
class KeyTranslator {
public:
    explicit KeyTranslator(const ICharacterResolver& resolver);

    std::optional<KeyEvent> translate(const RawKeyEvent& event) const;

private:
    const ICharacterResolver& resolver_;
};
