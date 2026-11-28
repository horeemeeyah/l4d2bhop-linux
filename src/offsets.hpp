#pragma once
// Every build-dependent value lives here.
//
// Source build: left4dead2/bin/client.so
//   ELF32 i386, GNU BuildID 061961e4145ef8cbbbc7074db6a45e7fa9ba1f48
//   sha256 6d129e8335a2957747e92c63a28faa72f657bfdf12f2586a6a977ce0336126d6
//   file size 15246611 bytes
//
// client.so is linked at base 0, so every "module VA" below is also the RVA:
// runtime address = load base of client.so + value.
// All values were derived by disassembling that exact file (not from public dumps).

#include <cstdint>
#include <optional>
#include <string_view>

namespace offsets {

inline constexpr std::string_view kExpectedBuildId = "061961e4145ef8cbbbc7074db6a45e7fa9ba1f48";

// C_BasePlayer::s_pLocalPlayer[MAX_SPLITSCREEN_PLAYERS] (uint32 pointers, 32-bit process).
// Module VA / RVA. From C_BasePlayer::GetLocalPlayer(int nSlot) at VA 0x626ab0:
//   mov eax, [eax*4 + 0xedf3e8]   (322 call sites)
inline constexpr std::optional<std::uint32_t> kLocalPlayerArray = 0xedf3e8;

// kbutton_t in_jump. Module VA / RVA. From the "+jump" ConCommand callback at VA 0x770a90:
//   KeyDown(&in_jump = 0xf033f8, ...)
inline constexpr std::optional<std::uint32_t> kInJump = 0xf033f8;

// kbutton_t is split-screen: per-slot { int down[2]; int state; }.
// From KeyDown at VA 0x770510: lea ebx,[kb + slot*12]; state at [ebx+0x8]; state |= 3 on press.
inline constexpr std::uint32_t kKButtonSlotStride = 0xC;
inline constexpr std::uint32_t kKButtonStateField = 0x8;

// Field offsets inside C_BasePlayer (from object start), from the DT_BasePlayer
// RecvProp table built at VA ~0x6259fa:
//   RecvPropInt("m_fFlags",      0xE0,  size 4)
//   RecvPropInt("m_nWaterLevel", 0x136, size 1)
inline constexpr std::optional<std::uint32_t> kFlags      = 0xE0;
inline constexpr std::optional<std::uint32_t> kWaterLevel = 0x136;

// m_MoveType: NOT resolved from this build. Ladder gating is disabled until it is.
inline constexpr std::optional<std::uint32_t> kMoveType = std::nullopt;

} // namespace offsets
