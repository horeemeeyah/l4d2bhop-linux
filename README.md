# l4d2-bhop-linux

External auto-bunnyhop for **Left 4 Dead 2 on Linux**. Hold a key and you jump again on every landing.

It reads the local player's `m_fFlags` from `client.so` and drives the `in_jump` button state from outside the game process. Works on X11 and Wayland.
**Because it reads the users client.so this CAN in some cases get you VAC banned, please use this with caution as I'm not at fault if you get banned, read more at the bottom.**

## Build

```bash
cmake -S . -B build
cmake --build build
```

Requires CMake 3.20+ and a C++20 compiler, if you don't want to build outside check the Actions tab.

## Usage

```bash
sudo ./build/l4d2_bhop            # hold Space
sudo ./build/l4d2_bhop --key 276  # hold mouse side button
```
or if you downloaded the package from the Releases tab then

```bash
sudo ./l4d2_bhop            # hold Space
sudo ./l4d2_bhop --key 276  # hold mouse side button
```

`--key` takes a Linux evdev key code (use `evtest` to find one). Root, or `CAP_SYS_PTRACE` plus the `input` group, is required.

## Supported build

Offsets in `src/offsets.hpp` were derived from `client.so` BuildID:

```
061961e4145ef8cbbbc7074db6a45e7fa9ba1f48
```

On any other build the tool refuses to attach. After a game update, re-derive the offsets:

| Value | How to find it |
|---|---|
| `s_pLocalPlayer` | `C_BasePlayer::GetLocalPlayer(int)`: `mov eax,[eax*4+X]` |
| `in_jump` | `+jump` ConCommand callback → `KeyDown(&in_jump)` |
| `m_fFlags`, `m_nWaterLevel` | `DT_BasePlayer` RecvProp table |

## Notes

- Launch L4D2 with `-insecure` to keep VAC off. Using this on VAC-secured servers can get your account banned.
- Ladders aren't special-cased yet (`m_MoveType` unresolved).

## UnKnoWnCheaTs Forum
- [https://www.unknowncheats.me/forum/other-fps-games/784637-left-4-dead-2-bhop-linux-script.html](https://www.unknowncheats.me/forum/other-fps-games/784637-left-4-dead-2-bhop-linux-script.html)
