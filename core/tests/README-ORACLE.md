# Reference data from the original game

The other tests compare the core with data recorded from the original ROM. The data comes from the game, so it is never in
this repository. This file says how to make it again.

## What it is
A small command line program links the melonDS core (GPL, external tool, never copied here) and runs the ROM without a window
or sound. It only watches: the hooks read state and do not change timing. JIT is off, the 3D renderer is the software one and
the BIOS is melonDS's free one, so two runs of the same script give the same bytes.

## Build (Linux or WSL)
1. Clone melonDS at commit `068ef39083b4983819ee4ee25c748ff4be59f049` into a scratch folder outside the repository.
2. Apply the hooks with the scratch script `patch_melonds.py <melonDS folder>`. It adds `src/OracleHooks.h` and calls at:
   each ARM9/ARM7 instruction whose address is marked (interpreter), the start of each drawn line, line 192 before and after
   the 3D swap, the end of the 3D drawing at line 215 (drawing can be switched off for input searches), each geometry FIFO entry when it is executed, each main CPU I/O write and
   each sound register write. `tools/emu/harness/melonds_hook.patch` is the older single hook version.
3. `cmake -S melonDS -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_QT_SDL=OFF -DENABLE_OGLRENDERER=OFF
   -DENABLE_GDBSTUB=OFF -DENABLE_JIT=OFF -DENABLE_LTO_RELEASE=OFF`, then `ninja -C build -j2 core teakra`.
4. `g++ -std=gnu++20 -O2 -fwrapv -DARCHITECTURE_x86_64=1 -DNDEBUG -I melonDS/src -I build/src oracle.cpp build/src/libcore.a
   build/src/teakra/src/libteakra.a -lpthread -lz -o oracle`

`oracle.cpp` is `tools/emu/harness/harness.cpp` with the commands below. Do not define `JIT_ENABLED` for it: the class layouts
must match the library.

## Use
`oracle ROM script.txt`, one command per line:

| Command | Meaning |
|---|---|
| `run N` / `turns N` / `toturn N` | N vertical blanks / N main loop turns / until N turns are finished |
| `keys FILE` | button script, lines `from to A+RIGHT`, or `TOUCH:x,y`, counted in main loop turns since power-on |
| `press K N`, `hold K`, `release K`, `touch X Y N` | direct input |
| `mash K PERIOD ADDR VALUE SIZE MAX`, `until ADDR VALUE SIZE MAX` | wait for a memory value |
| `fixture DIR` | save the hardware state and picture of one frame |
| `gxcheck DIR...` | replay the saved geometry commands in a fresh geometry engine and compare the polygon list |
| `trace DIR [all]`, `trace off` | one row per turn: player, camera, counters, random states, all objects |
| `record NAME`, `record off` | sound: command lists, channel registers and shared work area per pass of the sound driver, every register write, memory changes, mixed output |
| `call N ADDR R0 R1 R2` | N turns from now, call a game function at the end of a turn (used to start one sound effect) |
| `level GROUP LEVEL AREA [POWER]` | replace these arguments of the game's `SetupCourseAndRequestObject` |
| `search FILE LASTTURN UP SEED` | find buttons that keep the player alive and moving, drawing is skipped |
| `force ADDR REG VALUE`, `unforce` | set a register each time the code reaches ADDR (used to pick another level) |
| `poke`, `peek`, `dump`, `save`, `load`, `shot`, `info`, `list` | small tools |

`make_fixtures.sh` rebuilds all fixtures from power-on. `mktrace.sh NAME LASTTURN` makes one trace from `keys/NAME.txt`.
`scripts/sound_*.txt` make the sound references, `scripts/search_all.py` the traces of the other World 1 levels.
File formats are described in the README of the output folders (`fixtures/`, `traces/`, `sound/`).

## Counting frames
Scripts count TURNS of the game's main loop. The console spends extra vertical blanks loading from the card, a PC build does
not, so vertical blanks since power-on do not line up. Turn N is the one that starts with `gElapsedFrames == N`. In the level
one turn is one vertical blank. The ROM is started directly: no logo or health screen time is included.

## Loading another level
Use `level 0 LEVEL AREA` before entering 1-1 on the map. It changes the arguments subgroupIndex and itemIndex of the one call of
`SetupCourseAndRequestObject`, so the game stores the right level number itself. World 1 levels: 1-1 = 0, 1-2 = 1, 1-3 = 2,
1-4 = 3, 1-5 = 4, 1-A = 5, tower = 6, castle = 7. Areas start at 0: tower boss 6 1, castle boss 7 2. The core can do the same to
replay these traces. The first fixtures used an older way (forcing the arguments of `ComputeFlatItemIndex`), which loads the
same area but leaves the level number at 0.

## Limits
melonDS is a strong reference, not the console. Register writes in the middle of a line count for the whole line, and its 3D
edge pixels are not proven exact.
