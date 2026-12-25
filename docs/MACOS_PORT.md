# macOS port status

This branch has a universal macOS export preset for the existing Godot project. That preset packages the current GDScript path; it does not run the original C++ game core on macOS.

## WebAssembly core work

The WASM probe compiles the core sources with the project's build settings. `tools/wasm_build.py` now assembles those objects in the original overlay data order, supplies the missing overlay table and the one assembly data replacement, links against WASI libc, then runs Binaryen Asyncify. The CI job also builds a small audio check and a no-ROM core smoke program.

The no-ROM smoke check confirms that the linked WASI module starts, rejects an invalid ROM, and returns from `hw_step` through `host_run`. It does not enter a game or trigger a fiber switch. A separate WASIX job tests switching, saving, restoring, and replaying game fibers through Asyncify; it has reported identical replay (`copy 3036 bytes, replay identical`).

The audio bridge exports `snd_host_take()` and `snd_host_buffer()` from the WASM core. They return stereo signed 16-bit samples at the existing DS rate (32728.5 Hz). The project's `CoreAudio` already accepts audio from a host object's `take_audio()` method, so the future Mac host can convert these samples to `PackedVector2Array` and use the existing buffering and rate correction. No such WASM-backed `NsmbCore` host exists yet.

The full-link workflow passed on December 25, 2026 ([run 51852430770](https://github.com/ModestPileOfGrass/VanillaDeluxeGodot/actions/runs/51852430770)). It checked 6,796 data sections with none outside their overlay blocks, linked an 8 MB module with 102 overlay constructors, and completed the no-ROM smoke check. The audio test generated 327,284 frames and measured a 440.0 Hz tone. These checks cover module linking, the invalid-ROM path, and the audio pull API; they do not boot the game. The WebAssembly save-state backend currently fails to open, and the multi-console backend is a stub.

## Why the Mac app still needs a host

The current core build uses a 32-bit Windows game process (`nsmb_core.exe`) and a 64-bit Windows Godot extension (`nsmb_core.windows.x86_64.dll`). The game assumes 32-bit pointers, and the extension starts and communicates with that separate process. `scripts/core/core_native.gd` loads only the Windows extension today.

A WASM module preserves 32-bit pointers, but it still needs an embedded runtime and a macOS GDExtension that implements the existing `NsmbCore` interface. That boundary must handle ROM loading, input, video output, audio, files, and lifecycle. The current workflow does not provide that host or a playable Mac build.

## Next milestones

1. Get the full-link CI job green and resolve any remaining link or runtime issues.
2. Choose an embedded WebAssembly runtime for macOS and implement a GDExtension host for the exported core calls.
3. Implement usable save states and the remaining host services, then boot a valid ROM and verify video, audio, controls, and restart behavior.
4. Build and test the Godot extension on Apple Silicon and Intel Macs.
5. Add signing and notarization after local builds work.

## Exporting the current Godot project

Use Godot 4.8 and install its matching macOS export templates. Select **Project → Export → macOS** and export the app. The preset targets the `universal` architecture (`x86_64` and `arm64`). This produces the current Godot project build, not a complete macOS version of the original C++ core.
