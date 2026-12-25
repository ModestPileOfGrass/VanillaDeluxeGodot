# macOS port status

This branch starts the macOS work. It adds a universal Godot export preset and keeps the supplied WebAssembly compile work in the tree. The full C++ game core still needs a macOS-capable runtime.

## What this branch contains

- Godot has a `macOS` export preset at `build/macos/Vanilla Deluxe.app` for both Intel and Apple Silicon Macs.
- The preset exports the current Godot project content, including its existing GDScript game path.
- The supplied WebAssembly compatibility patch is applied, and the compile probe is available as `tools/wasm_probe.py`.
- GitHub Actions runs that compile probe on the `macos-port` branch and saves compiler diagnostics.
- The run-ahead scheduler has a POSIX clock and lock path plus a single-thread WASI path. The 3D renderer also has a single-thread WASI path.

The export preset is only a packaging step. It does not make the Windows native game core run on macOS.

## Current compile checkpoint

The latest GitHub Actions run compiled all 1011 WASM-target C/C++ files and passed its link check with no duplicate definitions or incompatible function signatures. The probe skips the Windows-only `snd_out_win.cpp`; the target audio backend is being worked on separately. It skips 52 original ARM assembly inputs, but the current link surfaced no missing game-specific symbols. Raw `wasm-ld` leaves 32 C library calls and four Asyncify hooks as imports, so the next check is linking through WASI libc and applying Asyncify before attempting a core boot.

The WASIX job also runs `tools/wasm_fiber_test.cpp` under Wasmer. It switches two recursively nested game fibers, saves and reloads their stack and Asyncify buffers, and gets identical replay (`copy 3036 bytes, replay identical`). The `hw_step` entry now uses that Asyncify runner on WebAssembly, but the test still exercises the fiber layer separately from the full core.

The WebAssembly save-state backend is still a placeholder that fails to open, and the cooperative multi-console backend is a stub. A full core link and runtime integration remain unverified, so this is not yet a playable Mac port.

## Why the native core needs a separate port

The current core build uses a 32-bit Windows game process (`nsmb_core.exe`) and a 64-bit Windows Godot extension (`nsmb_core.windows.x86_64.dll`). The game code assumes 32-bit pointers, and the extension starts and communicates with that separate process. `scripts/core/core_native.gd` currently loads the Windows extension only.

macOS does not run the existing 32-bit Windows executable or load its DLL. A macOS port needs a new core runtime and a Mach-O GDExtension; adding an export preset alone is not enough.

## Port direction

Keep the game's 32-bit pointer model. The supplied WebAssembly work is a useful starting point because `wasm32` also has 32-bit pointers. It is not a finished runtime: its notes report 1004 of 1011 C/C++ files compiling, with no full link or execution yet, plus remaining platform files and assembly replacements. The Mac app will also need a concrete way to run the module and connect it to Godot.

The next core milestones are:

1. Finish compiling and linking the 32-bit WebAssembly core, including the remaining platform code and assembly replacements.
2. Choose and integrate a WebAssembly runtime for macOS, with a host layer for clocks, memory, threads, files, sound, and controller input.
3. Replace the Windows process-link code with a Mac-compatible boundary between the core and Godot.
4. Build and load the Godot extension for `arm64` and `x86_64`, then verify save states, rollback, audio, input, and the ROM loader on both architectures.
5. Add a signed and notarized release path after local builds work.

## Exporting the current Godot project

Use Godot 4.8 and install its matching macOS export templates. Select **Project → Export → macOS** and export the app. The preset targets the `universal` architecture, which Godot documents as `x86_64 + arm64`.

This produces the current Godot project build, not a complete macOS version of the native C++ source port. Distribution outside local development will need an Apple signing and notarization setup.
