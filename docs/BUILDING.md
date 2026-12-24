# Building the game for players

One command makes everything: the original game's code, the engine extension and the finished Windows game.

```
py -3.12 tools/package/package.py --rom "path to your ROM.nds"
```

The result is one folder and one zip in `core/build/package/out/`. The first time takes about 10 to 20 minutes, later builds only compile what changed. It works in any folder, also with spaces. Nothing outside the checkout is changed.

## What you need
| Tool | How to get it |
|---|---|
| Windows 10 or 11, 64-bit | |
| Python 3.11 or newer with `ninja` and `numpy` | `py -m pip install ninja numpy` |
| LLVM 23 or newer | `winget install LLVM.LLVM` |
| Visual Studio Build Tools | "Desktop development with C++": the x86 and x64 libraries and the Windows SDK |
| 1.5 GB of free disk space and an internet connection | For the engine, only the first time |
| Your own ROM | Only for `--rom`, see "The check" |

The command says what is missing. It downloads the engine and its export template by itself, only from the official release, and compares their checksums. Of the large template archive it takes only the one Windows file (40 MB).

## Options
| Option | Does |
|---|---|
| `--start menus` | Starts with the real menus (default) |
| `--start simple` | Starts with a plain "choose your ROM" page and then the game |
| `--start res://...` | Any other scene |
| `--test-build` | For our own testers, see "Open point" |
| `--out FOLDER`, `--name NAME` | Where the result goes and what it is called |
| `--keep-core` | Does not compile the native parts again |
| `--forbid WORD` | One more word that must not be in any file, for example your real name |

## What comes from where
| In the package | Comes from | Licence |
|---|---|---|
| `Vanilla Deluxe.exe`, engine | The official export template, not changed except for the file description | MIT, see `Licenses` |
| `Vanilla Deluxe.exe`, project files | `scenes/`, `scripts/`, `data/` of this repository, tests left out | MIT |
| `nsmb_core.windows.x86_64.dll` | `core/ext/`, `core/input/` | MIT |
| `nsmb_core.exe`, our part | `core/hw/`, `core/platform/`, `core/ext/host/` | MIT |
| `nsmb_core.exe`, game code | `core/game/`: the decompilation [tylzars/nsmbds](https://github.com/tylzars/nsmbds) by Tyler Zars | Used with permission from its author. **Not** under our MIT licence |
| C runtime | Linked into both native files, so players install nothing | Microsoft's terms for programs made with Visual Studio |
| Pictures, levels, models, music | **Not included.** The game reads them from the player's own ROM | |

The permission for the decompilation comes from its author. It does not come from Nintendo.

## The check
Every build is checked before it is put in place. It stops when a file has:
- the name of this PC or its user, or a path of this PC (8-bit and 16-bit text, in the programs and in the packed project)
- the mark of a ROM, a save or one of the DS file kinds, or packed DS pictures
- a picture, a sound or another kind of file that does not belong there, test data or source files
- a library that is not part of Windows, for example the Visual C++ runtime

With `--rom` it also compares every file with all files inside that ROM, piece by piece. Always use it for a build that goes to other people.

The original program has 42 small packed pictures of its own (start-up screen, minigames). They are neither in the source nor in the build: `core/platform/sys_romdata.cpp` reads them from the player's ROM.

## Try it like a stranger
```
py -3.12 tools/package/try_out.py "core/build/package/out/VanillaDeluxe-0.1.0.zip" --rom ROM --work SCRATCH-FOLDER
```
This unpacks the zip to a path with spaces and other letters, uses an empty user folder and no developer tools, and plays: choose the ROM, enter 1-1, save, close, start again, crash, end by force. It prints size, start time and memory.

## The engine version
`tools/package/engine.json` is the only place with the engine's version, addresses and checksums. To try a newer one:

```
py -3.12 tools/package/fetch.py --pin 4.9-dev1 > new-engine.json
py -3.12 tools/package/compare_engines.py --with new-engine.json --rom ROM --work SCRATCH-FOLDER
```
The second command runs all tests with both versions, compares pictures of 1-1 in Classic and Deluxe and the time per picture, and prints what differs. Rule for players' builds: only official builds, of any stage, and only when it ends with `CLEAN`. Then replace `engine.json`.

## The end of the program
Two things about Godot 4.8 to know, both seen in finished packages with a debugger:
- When a node is left over at the end (made, but never freed and in no scene), the engine frees its drawing object after the
  meshes it belongs to. That ends with exit code 0xC0000374 or 0xC0000005, although our log says "closed normally". So every
  node that is only a pattern for copies has to be freed. A run with the editor engine prints "RID allocations ... leaked".
- When jobs still stand in the queue of the WorkerThreadPool, the engine can wait for ever: its idle threads go back to sleep
  without being counted, and nobody wakes them again. (Worked out from the threads' stacks, not from the engine's source.)
  `package/report.gd` therefore hides the window and waits until the queue is empty ("waited N ms" in `reports/log.txt`). At the
  very first start that is the graphics driver translating shaders: seconds, on a busy PC up to half a minute. After 2 minutes it
  ends the program itself, writes "ended by force" and gives exit code 77. `try_out.py` takes that for a failure.

## Versions and crash notes
The version is in `tools/package/VERSION`. The build id behind it, for example `0.1.0 (2017de73)`, stands for the exact content of all sources. Both are in the title of the window, in `Read me.txt` and in every crash note. Scripts can read them from the project setting `application/config/version`.

For each build, `core/build/package/symbols/BUILD-ID/` keeps `nsmb_core.pdb` and a list of all files. With them the addresses in a crash note become names:

```
llvm-symbolizer --obj=core/build/package/symbols/BUILD-ID/nsmb_core.exe 0x10012345
```
Never give this folder to anyone, it has paths of your PC in it.

## Linux: what is missing
The project has a Linux export preset, but the original game cannot run there yet. In this order:

1. **Core process as a 32-bit Linux program.** The game code compiles with `--target=i686-pc-cygwin` to Windows objects. It needs the same settings with ELF output (`i686-linux-gnu`): `core/platform/marker.S` and the order of data in memory depend on the object format, and `this` must stay a normal argument.
2. **Counterparts of the Windows files** `core/platform/host_win.cpp` (crash reports, reserved addresses, division by zero through a signal handler) and `core/platform/host_fiber.cpp` (threads of the game).
3. **`core/ext/link_linux.cpp`**, the counterpart of `link_win.cpp`: the 16 functions declared in `core/ext/link_os.h`. Shared memory with `memfd_create`, waking with `futex`, starting the process with `posix_spawn` and ending it together with the game with `PR_SET_PDEATHSIG`. Handles become file descriptors.
4. **The extension** as `nsmb_core.linux.x86_64.so`: `gd.cpp` and `link_client.cpp` have nothing from Windows in them, `nsmb_core.cpp` only the text conversion and the low delay part. `core/ext/host/core_host.cpp` uses a Windows crash filter. `core/input/usb_win.cpp` needs a version with libusb or hidraw for GameCube adapters.
5. **`scripts/core/core_native.gd`** accepts only Windows today.
6. **Players** need 32-bit support of the C library, or the core process must be linked statically (musl). Static is better.

`package.py` already keeps the platform parts apart (`NATIVE`, `check_tools`, `fetch.py`), so a Linux build adds a second list of files and a second template.
