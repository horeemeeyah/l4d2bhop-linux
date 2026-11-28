#pragma once
// Pure decision logic, testable without the game.

#include <cstdint>
#include <optional>

namespace bhop {

inline constexpr std::uint32_t kFlOnGround   = 1u << 0; // Source FL_ONGROUND
inline constexpr std::uint32_t kKeyStateDown = 1u << 0; // kbutton_t state bit 0

struct PlayerSnapshot {
    std::uint32_t flags = 0;
    std::uint8_t  waterLevel = 0;
};

// Returns the kbutton state value to write, or nullopt to leave it alone.
//
// The engine only jumps on a *new* IN_JUMP press while grounded, so:
//   grounded  -> jump down  (fresh press on the landing frame)
//   airborne  -> jump up    (re-arms the press for the next landing)
//   swimming  -> jump down  (hold to surface)
//   hotkey released after we were driving it -> jump up once, then hands off.
inline std::optional<std::uint32_t> decideJumpState(bool hotkeyHeld,
                                                    bool wasDriving,
                                                    const PlayerSnapshot& p)
{
    if (!hotkeyHeld) {
        if (wasDriving) return 0u;
        return std::nullopt;
    }
    if (p.waterLevel > 1) return kKeyStateDown;
    if (p.flags & kFlOnGround) return kKeyStateDown;
    return 0u;
}

} // namespace bhop
