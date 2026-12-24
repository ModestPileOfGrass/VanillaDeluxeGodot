# Vanilla Deluxe

By **Seimy** and **Hero88go**.

**New Super Mario Bros. DS** as a real PC game. The original game's own code, from the matching decompilation by Tyler Zars and
used with permission, is built for PC. No emulator. Godot 4.8 shows the picture, the menus and everything around it.

> **No game content is included.** This repository contains only original code and tools. You need
> your own legally obtained copy of the game; the ROM is read at runtime and nothing extracted from it
> is stored here. This is an unofficial fan project, not affiliated with or endorsed by Nintendo.

## What it does
- The whole game: all 8 worlds, the minigames, the credits. Compared with the DS turn by turn.
- Real unlocked frame rate with the exact DS physics, and low delay.
- Co-op for two through the whole campaign, Mario vs. Luigi, and minigames for up to four, on one PC or online. Online is PC to PC, no server.
- **Vanilla** is the original game. **Deluxe** adds the Ice Flower, the Propeller Mushroom and the Super Acorn.
- Classic graphics like the DS, or Deluxe graphics in 3D with 13 styles (still in work). DLSS and ray tracing are optional.

## Play
Download a version from the Releases page, unzip it, start `Vanilla Deluxe.exe` and choose your own USA game file.
Everything else is in [docs/PLAYING.md](docs/PLAYING.md). What is checked and what is not: [docs/STATUS.md](docs/STATUS.md).

## Build it yourself
The game program is in `core/` ([core/README.md](core/README.md)), the menus and graphics are in `scripts/`, the downloads are made by
`tools/package/package.py`. The plan and its history: [docs/PLAN.md](docs/PLAN.md).

The first version of this project, a remake of World 1-1 by Seimy with its own physics, is still in `scripts/port/`.

## Layout
- `core/`: the game itself, the original code built for PC, with co-op and online.
- `scripts/`: menus, graphics and sound around it. `scripts/port/` is the first version (World 1-1).
- `tools/`: ROM reader, mod asset importer, FSB5 Vorbis decoder and a small .NET IL dumper.
- `docs/`: how to play, status, co-op, online, plan. Start here.
- `HANDOFF_HERO_EN.md`, `GUIA_RAPIDA.md`: notes and guide of the first version.
- `legado/`: old prototype and its notes, not used by the game.

## Credits
- [tylzars/nsmbds](https://github.com/tylzars/nsmbds), the decompilation of New Super Mario Bros. DS by Tyler Zars. Used with
  permission for the native core.

## License
The code is released under the MIT License (see `LICENSE`). It covers only the code in this
repository, not any game assets, which belong to their respective owners.

The largest melonDS traces (full memory dumps per frame) are not included. Record them again with
melonDS before running the comparisons that use them.
