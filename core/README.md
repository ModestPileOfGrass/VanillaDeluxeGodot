# core: the original game, compiled for PC

A 32-bit native library that runs the real New Super Mario Bros. DS code. It is a source port: no emulator, no
recompiled machine code.

| Folder | What it is |
|---|---|
| `game/` | The game's C++ source from [tylzars/nsmbds](https://github.com/tylzars/nsmbds) by Tyler Zars, commit `64a58d0c1b11c236cf0486a13df0820d34dfa0da`, used with permission. Changed only where the PC needs it. Each change is marked `PORT:` |
| `hw/` | PC versions of the DS hardware: 2D, 3D and sound. `hw.h` is the shared header |
| `platform/` | Start-up, frame stepping, files from the ROM, saves, threads, math that was assembly |
| `compat/` | Small differences between the original compiler and Clang |
| `ext/` | The extension that connects the core to the engine |
| `tests/` | Command line test program and comparisons with the original |

## Rules
- Do not "improve" game code in `game/`. If the original has a quirk, it stays.
- No ROM data in the repository. The player's own ROM is loaded at run time.
- Build output goes to `core/build/`, which is ignored by Git.
