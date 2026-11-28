// External auto-bhop for Left 4 Dead 2 (Linux, 32-bit hl2_linux + client.so).
// Reads the local player's m_fFlags and drives kbutton_t in_jump for split-screen slot 0.

#include "bhop_logic.hpp"
#include "elf_build_id.hpp"
#include "input.hpp"
#include "offsets.hpp"
#include "process.hpp"

#include <linux/input-event-codes.h>
#include <signal.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <thread>

namespace {

std::atomic<bool> g_running{true};
void onSignal(int) { g_running = false; }

constexpr const char* kProcessComm  = "hl2_linux";
constexpr const char* kModuleSuffix = "/left4dead2/bin/client.so";
constexpr int         kSlot         = 0;

struct Resolved {
    pid_t          pid = 0;
    ModuleInfo     client;
    std::uintptr_t localPlayerSlot = 0; // &s_pLocalPlayer[kSlot]
    std::uintptr_t jumpState = 0;       // &in_jump.m_PerUser[kSlot].state
};

bool inModule(const ModuleInfo& m, std::uintptr_t a, std::size_t size)
{
    return a >= m.base && a + size <= m.end;
}

std::optional<Resolved> resolve()
{
    if (!offsets::kLocalPlayerArray || !offsets::kInJump || !offsets::kFlags || !offsets::kWaterLevel) {
        std::fprintf(stderr, "[bhop] required offset unset in offsets.hpp\n");
        return std::nullopt;
    }

    const auto pid = findProcessByComm(kProcessComm);
    if (!pid) return std::nullopt;

    const auto client = findModule(*pid, kModuleSuffix);
    if (!client) return std::nullopt;

    // The mapped path is the real on-disk file; check it's the build our offsets came from.
    const auto buildId = readElf32BuildId(client->path);
    if (!buildId || *buildId != offsets::kExpectedBuildId) {
        std::fprintf(stderr, "[bhop] client.so build-id mismatch: got %s, offsets are for %.*s\n",
                     buildId ? buildId->c_str() : "<unreadable>",
                     static_cast<int>(offsets::kExpectedBuildId.size()), offsets::kExpectedBuildId.data());
        return std::nullopt;
    }

    Resolved r;
    r.pid = *pid;
    r.client = *client;
    r.localPlayerSlot = client->base + *offsets::kLocalPlayerArray + kSlot * sizeof(std::uint32_t);
    r.jumpState = client->base + *offsets::kInJump + kSlot * offsets::kKButtonSlotStride + offsets::kKButtonStateField;

    if (!inModule(r.client, r.localPlayerSlot, 4) || !inModule(r.client, r.jumpState, 4)) {
        std::fprintf(stderr, "[bhop] resolved addresses fall outside client.so mapping\n");
        return std::nullopt;
    }
    return r;
}

std::optional<bhop::PlayerSnapshot> readLocalPlayer(const Resolved& r)
{
    const auto player = readValue<std::uint32_t>(r.pid, r.localPlayerSlot);
    if (!player || *player < 0x10000) return std::nullopt; // null / not in game

    const auto flags = readValue<std::uint32_t>(r.pid, *player + *offsets::kFlags);
    const auto water = readValue<std::uint8_t>(r.pid, *player + *offsets::kWaterLevel);
    if (!flags || !water) return std::nullopt;
    if (*water > 3) return std::nullopt; // WL_NotInWater..WL_Eyes; anything else = bad read

    return bhop::PlayerSnapshot{*flags, *water};
}

int parseKey(int argc, char** argv)
{
    // Optional: --key <evdev code>, e.g. 57 = KEY_SPACE, 276 = BTN_EXTRA (mouse side).
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--key") == 0) return std::atoi(argv[i + 1]);
    }
    return KEY_SPACE;
}

} // namespace

int main(int argc, char** argv)
{
    ::signal(SIGINT, onSignal);
    ::signal(SIGTERM, onSignal);

    const int keyCode = parseKey(argc, argv);
    KeyWatcher key(keyCode);
    if (!key.ok()) {
        std::fprintf(stderr, "[bhop] no input device exposes key %d (need root or 'input' group)\n", keyCode);
        return 1;
    }

    std::optional<Resolved> r;
    bool driving = false;
    std::uint32_t lastWritten = 0xFFFFFFFFu;

    std::printf("[bhop] waiting for %s (hotkey evdev code %d)\n", kProcessComm, keyCode);

    while (g_running) {
        if (!r || !processAlive(r->pid)) {
            r.reset();
            driving = false;
            lastWritten = 0xFFFFFFFFu;
            r = resolve();
            if (!r) {
                std::this_thread::sleep_for(std::chrono::seconds(2));
                continue;
            }
            std::printf("[bhop] attached pid %d, client.so @ 0x%zx\n", r->pid, static_cast<std::size_t>(r->client.base));
        }

        key.pump();
        const bool held = key.held();
        const auto snap = readLocalPlayer(*r);

        std::optional<std::uint32_t> want;
        if (snap) {
            want = bhop::decideJumpState(held, driving, *snap);
        } else if (driving) {
            want = 0u; // lost the player mid-hop: release jump
        }

        if (want) {
            if (*want != lastWritten) {
                if (writeValue<std::uint32_t>(r->pid, r->jumpState, *want)) {
                    lastWritten = *want;
                } else {
                    r.reset(); // write failed: process gone or permissions; re-resolve
                    continue;
                }
            }
            driving = held;
            if (!held) lastWritten = 0xFFFFFFFFu;
        }

        std::this_thread::sleep_for(std::chrono::microseconds(500));
    }

    // Shutdown: never leave jump stuck down.
    if (r && driving) writeValue<std::uint32_t>(r->pid, r->jumpState, 0u);
    std::printf("[bhop] exit\n");
    return 0;
}
