# Vanilla Deluxe

By **Seimy** and **Hero88go**.

A native PC version of **New Super Mario Bros. DS**, with an **unlocked frame rate**, **rollback online play** and an
optional **3D look in 13 styles**. All 8 worlds, alone or with a friend.

![World 4 in Deluxe graphics](docs/screenshots/hero.jpg)

**It is a source port, not an emulator.** The game is compiled for PC from C++ source code: the matching
[decompilation](https://github.com/tylzars/nsmbds) of the DS game by Tyler Zars, used with permission. No DS machine code is run,
emulated or translated. Our own code stands in for the console around it: 2D and 3D graphics, sound, files, saves and controllers.
So the physics, the enemies and the levels are the real ones, because it is the real code.

The game logic runs at the DS's 60 steps per second, the picture at any rate your screen can show.

Nothing from the game is included. You bring your own copy. **Free forever.**

## Play in 4 steps
You need Windows 10 or 11 (64-bit) and **your own game file** (USA version, `.nds`).

1. **[Download the newest version](https://github.com/seiiimy/VanillaDeluxeGodot/releases/latest)**: under *Assets*, take the zip **without** `DLSS5` in its name.
2. Right-click the zip, choose **Extract All**, then **Extract**.
3. Open the new folder and double-click **Vanilla Deluxe**. If Windows shows a blue warning, click **More info**, then **Run anyway**.
4. Drag your `.nds` file onto the window. You only do this once.

### Graphics card
You do not need a big one. Video memory the game used in World 1-1 at 1080p, measured on an RTX 5070:

| Graphics | Video memory |
|---|---|
| Classic | about 0.1 GB |
| Deluxe, Low | about 0.25 GB |
| Deluxe, Ultra | about 0.6 GB |

Windows and the driver need some on top. Ray tracing and DLSS are optional extras and off by default.

**Runs slowly?** In **Options, Video**, set Deluxe Quality to Low and turn Ray Tracing off. Or press **F8** for Classic, which needs the least.

| Key | Does |
|---|---|
| Arrow keys or W A S D | Move |
| Space or Z | Jump |
| Shift or X | Run, throw fireballs |
| Esc | Menu: options, back to the title, quit |
| F8 | Classic or Deluxe graphics |
| F1 | Report a bug |

Or plug in a controller. Everything else is in the **[full guide](docs/PLAYING.md)**.

## Features

### Smooth and quick
- **Unlocked frame rate:** your monitor's rate, a limit of your choice, or no limit. The physics stay exactly those of the DS.
- **Run-ahead:** the game works out the next real step before it is shown, so the extra frames add no delay. At 240 fps a jump is ready to be
  drawn about 4 ms after the press. With the timing of the DS it is about 30 ms. How it was measured: [docs/LATENCY.md](docs/LATENCY.md).
- NVIDIA Reflex, DLSS and ray traced light on cards that have them. All optional.

### Online with rollback
- **No input delay for your own character**, at any distance. Your press counts for the next step, as offline.
- **Rollback:** your PC does not wait for your friend's buttons. It assumes they stay as they are, and when something else arrives, it goes
  back to that step and plays it again with the right buttons, before the next picture.
- **Subframe rollback (early inputs):** the game runs 60 steps a second, about 17 ms each. Usual rollback sends buttons once per step and
  corrects at the next one. Here controllers are read about 1000 times a second, a press is sent the moment it happens, and your friend's PC
  corrects as soon as it arrives, in the middle of a step. In a test at 160 ms ping, the other player's press was right on the screen after
  89 ms instead of 101 ms, with about half as many visible corrections.
- **PC to PC:** no server and no account. You send your friend a short text and you are connected.
- Both games compare themselves at every step, and repair a difference instead of ending the match.
- Co-op through all worlds for two, Mario vs. Luigi, and minigames for up to four, online or on one PC.

How it works, with all numbers: [docs/ONLINE.md](docs/ONLINE.md).

### Two ways to play, two ways to look
- **Vanilla** is the original game. **Deluxe** adds the Ice Flower, the Propeller Mushroom and the Super Acorn.
- **Classic graphics** show the exact DS picture, now wide. **Deluxe graphics** draw the same game in 3D. F8 switches at any time.
- One screen instead of two, with everything of the second DS screen in reach.
- With your own Wii U files of New Super Mario Bros. U, Deluxe graphics use its character models.
- In co-op you can pick each other up and throw.

### Controllers
Xbox, PlayStation, Switch Pro and GameCube adapters. Every button can be changed, for every player.

## 13 styles, and you can mix them
Every style changes the whole scenery. All of them are in the game: **Options, Video, Deluxe Style**.

| | | |
|---|---|---|
| ![Golden Evening](docs/screenshots/golden.jpg) | ![Natural](docs/screenshots/natural.jpg) | ![Morning Mist](docs/screenshots/mist.jpg) |
| Golden Evening | Natural | Morning Mist |
| ![Storybook](docs/screenshots/storybook.jpg) | ![Knitted Wool](docs/screenshots/wool.jpg) | ![Anime Sky](docs/screenshots/anime.jpg) |
| Storybook | Knitted Wool | Anime Sky |
| ![Clay](docs/screenshots/clay.jpg) | ![Papercraft](docs/screenshots/paper.jpg) | ![Miniature](docs/screenshots/miniature.jpg) |
| Clay | Papercraft | Miniature |
| ![Lush Forest](docs/screenshots/forest.jpg) | ![Meadow](docs/screenshots/meadow.jpg) | ![Vivid](docs/screenshots/vivid.jpg) |
| Lush Forest | Meadow | Vivid |
| ![Clean](docs/screenshots/clean.jpg) |  |  |
| Clean |  |  |

**Mix your own:** take the ground from one style, the plants from another, the sky from a third. Styles that are built in their own way, like
Knitted Wool or Papercraft, only work as a whole.

![Mixing styles in the Deluxe Look menu](docs/screenshots/menu-mix.jpg)

## Screenshots

| | |
|---|---|
| ![World map](docs/screenshots/map.jpg) | ![World 8 castle](docs/screenshots/castle.jpg) |
| World map | World 8 castle |
| ![World 3](docs/screenshots/water.jpg) | ![World 3 tower in co-op](docs/screenshots/tower.jpg) |
| World 3 | World 3 tower in co-op |
| ![World 7](docs/screenshots/mushrooms.jpg) | ![Map of World 5](docs/screenshots/snowmap.jpg) |
| World 7 | Map of World 5 |

### Menus

| | |
|---|---|
| ![Title screen](docs/screenshots/menu-title.jpg) | ![Main menu](docs/screenshots/menu-game.jpg) |
| Title screen | Main menu |
| ![Files, for Vanilla and for Deluxe](docs/screenshots/menu-files.jpg) | ![Play Together: online or on one PC](docs/screenshots/menu-together.jpg) |
| Files, for Vanilla and for Deluxe | Play Together: online or on one PC |
| ![Mario, Luigi or both](docs/screenshots/menu-player.jpg) | ![Video options](docs/screenshots/menu-video.jpg) |
| Mario, Luigi or both | Video options |
| ![Every button can be changed](docs/screenshots/menu-controls.jpg) | ![The menu over the game](docs/screenshots/menu-pause.jpg) |
| Every button can be changed | The menu over the game |

## Play online with a friend
1. Both choose **Select a Game**, **Play Together**, **Online**.
2. One takes **Create a Room**, then **Copy**, and sends that text to the other, for example in a chat.
3. The other takes **Join a Room**, copies that text, and sends the **answer** back the same way.
4. The first one copies the answer. Both press **Ready**, and the one who made the room starts.

## How exact is it?
All 80 levels were played from start to goal by test programs and compared with the DS, turn by turn. Classic graphics and sound were compared
with the DS, too. Not tried yet: a match between two real homes, and real controllers of every kind. The full list, also of what is
open: [docs/STATUS.md](docs/STATUS.md).

> **No game files are included.** You need your own legally obtained copy of the game. The ROM is read when you play, and nothing extracted
> from it is stored here, apart from the screenshots on this page. This is an unofficial fan project, not affiliated with or endorsed by Nintendo.

## macOS port
The `macos-port` branch adds a universal macOS export preset and the first WebAssembly compile work. The native C++ game core still needs a macOS runtime; see [docs/MACOS_PORT.md](docs/MACOS_PORT.md) for the port status.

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
- **[tylzars/nsmbds](https://github.com/tylzars/nsmbds)** by Tyler Zars: the decompilation of New Super Mario Bros. DS that this port is built on. Used with permission.
- **[Godot](https://godotengine.org)** 4.8 shows the picture and the menus.
- GGPO and Slippi showed how good rollback online play can be. The online code here is our own.

## License
Our own code is released under the MIT License (see `LICENSE`). The decompiled game source in `core/game/` is **not** under that license: it is used
with permission from its author. The game's assets belong to their respective owners.

The largest melonDS traces (full memory dumps per frame) are not included. Record them again with
melonDS before running the comparisons that use them.
