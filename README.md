# Vanilla Deluxe Godot

A fan-made port of **New Super Mario Bros. DS** ("Vanilla Deluxe") to **Godot 4.7**, built to play
like the original. Mario's physics and World 1-1 are checked frame by frame against recordings from
the melonDS emulator.

On top of the original, it adds power-ups and 3D models taken from two fan games, at runtime and from
the player's own copies: **Mario vs Luigi** (ice flower, blue shell, Mario's model and animations) and
**MiiBumm's Mega Item Mod** (Super Leaf / tanooki suit).

> **No game content is included.** This repository contains only original code and tools. You need
> your own legally obtained copy of the game; the ROM is read at runtime and nothing extracted from it
> is stored here. This is an unofficial fan project, not affiliated with or endorsed by Nintendo.

> **New direction (December 22, 2026):** the plan is to run the original game code inside the engine. Start with
> [docs/SEIMY_START_HERE.md](docs/SEIMY_START_HERE.md) and [docs/PLAN.md](docs/PLAN.md). Progress is in
> [docs/STATUS.md](docs/STATUS.md).

## Features
- 1:1 reproduction of Mario's movement, enemies, blocks, score and timer in World 1-1, verified against melonDS traces.
- The original DS assets (models, textures, sequenced music and sound effects) are loaded straight from the ROM.
- Optional widescreen HUD and reserve item box.
- Optional power-ups from fan mods:
  - **Ice flower**: ice balls freeze enemies into blocks you can stand on.
  - **Super Leaf**: tail swipe and slow float.
  - **Blue shell**: slide, bounce off walls and break blocks.
- Mod assets are imported with `tools/import_mod_assets.py`. It reads Unity data through UnityPy and decodes FSB5 Vorbis audio through the system libvorbis.

## Running
1. Open `project.godot` in Godot 4.7.2.
2. Run the project. The main scene, `scenes/port/rom_loader.tscn`, asks for your NSMB (USA) ROM.
   For tests, set the environment variable `FIXTURE=/path/to/rom.nds`.
3. Optional: generate the mod assets from your own copies:
   ```
   python3 tools/import_mod_assets.py <MarioVsLuigi folder> <MMIM folder> mod_assets
   ```
   Put the result in `mod_assets/` (it is ignored by git), `$MOD_ASSETS` or `user://mod_assets`.
   Without it, the game falls back to the original DS content.
4. For the menu, world map and saves, provide your own extracted copy of NSMB Wii (USA): set `WII_DIR` to its
   `DATA/files` folder. Without it, the game starts directly in World 1-1.

## Tests
- `port_tests/power_test.tscn`: tests the ice flower and leaf; set `SHELLTEST=1` to test the blue shell instead.
- `pruebas_melonds/verify_all.sh`: compares the port with the melonDS traces. The paths in this script need adjusting.

## Layout
- `scripts/port/`: the game. Main files: `mario.gd` (physics), `mario_model_view.gd` (3D model), `nds_sound.gd` (DS sound engine).
- `tools/`: ROM reader, mod asset importer, FSB5 Vorbis decoder and a small .NET IL dumper.
- `HANDOFF_HERO_EN.md`: current status, required files, what to fix and what to test. Start here (Spanish: `HANDOFF_HERO.md`).
- `GUIA_RAPIDA.md`: developer guide (in Spanish).
- `legado/`: old prototype and its notes, not used by the game.

## Credits
- [tylzars/nsmbds](https://github.com/tylzars/nsmbds), the decompilation of New Super Mario Bros. DS by Tyler Zars. Used with
  permission for the native core.

## License
The code is released under the MIT License (see `LICENSE`). It covers only the code in this
repository, not any game assets, which belong to their respective owners.

The largest melonDS traces (full memory dumps per frame) are not included. Record them again with
melonDS before running the comparisons that use them.
