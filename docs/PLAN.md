# Plan: the whole game, 1:1, in Godot

## Goal
- **Vanilla:** the original New Super Mario Bros. DS, all 8 worlds, playing exactly like the DS. Co-op is added after the solo game is finished.
- **Deluxe:** the same game with power-ups and extras from the other "New" games. The player chooses which one to play.
- **Look:** the new HUD and menus. Optional in both modes, and never changes gameplay.
- **Screen:** one widescreen view with everything working in it. The DS two-screen layout is an option.
- Offline first. Online comes later.

## What changes
Until now, physics and enemies were adjusted by hand to match emulator recordings. That fixes one case and breaks another, and worlds 2 to 8 would need hundreds of enemies made that way.

There is now a complete decompilation of the game: [tylzars/nsmbds](https://github.com/tylzars/nsmbds), used here with permission from its author, Tyler Zars. Its tables give the same numbers measured for this port:

| Value | In the original code | Measured in this port |
|---|---|---|
| Jump speeds | `0x3a80` + `0 / 0x200 / 0x400 / 0x480` | 3.65625, 3.78125, 3.90625, 3.9375 |
| Mega jump | `0x7000` + `0x400 / 0x480` | 7.25, 7.28125 |
| Acceleration | `0x90, 0xb0, 0x80, 0x60, 0x300, 0x120` | all six match |
| Goomba speed and gravity | `0x800`, `0x300` | 0.5, 0.1875 |

So this becomes a **source port**: the game's own C++ code is compiled for PC as a native library (`core/`) and runs inside Godot. It is not an emulator and not a static recompilation. Godot draws the picture, plays the sound, reads the controller and provides the menus, widescreen and Deluxe.

The core is built as 32-bit, because the original code expects that. The game will use Godot's 32-bit Windows build. GDScript does not change.

**If this does not work on 1-1**, the same source is translated to GDScript by hand, starting with Mario and tile collision. Either way the numbers come from the original code.

## What stays and what gets replaced
| Stays | Replaced when the core runs |
|---|---|
| ROM, model, animation, texture, font and sound readers | Physics in `mario.gd` and `walker.gd` |
| Menus, saves, options, HUD, widescreen | `scripts/port/actors/` |
| Deluxe models and animations | Polygon collision in `nsmb_level_builder.gd` |

Nothing old is deleted until the core does the same job better.

## Who does what
| | Hero | Seimy |
|---|---|---|
| Owns | `core/`, comparison tests, controller input, unlocked FPS | `scripts/port/` display, menus, HUD, Deluxe |
| Now | Build the core and prove it on 1-1 | The open issues marked `seimy` |
| Next | Worlds 1 to 8, bosses, map | Draw what the core sends, world by world |
| Later | Co-op in the core | Deluxe power-ups on top of the core |

## Steps
1. Baseline: Godot 4.8, export fix, clear names for the tests.
2. Core compiles for PC.
3. **1-1 runs on the original code** and matches the recordings frame by frame. This decides the route.
4. World 1 from start to finish, one screen, with only the DS ROM.
5. Worlds 2 to 8, secret exits, Toad Houses, bosses, maps, ending, minigames.
6. Co-op on one PC.
7. Deluxe power-ups as separate add-ons.

## Also required
- **Unlocked FPS:** the game always runs 60 steps per second. Drawing can be any rate, blended between steps.
- **Controllers:** GameCube adapters (Nintendo, Lossless, Mayflash), XInput, DInput, Switch Pro, PlayStation, keyboard. Press-to-bind, saved profiles, plug in at any time.
- **Menus:** drawn in the game's own style, no overlay windows, usable with any controller.

## Rules
- Nothing from the ROM or the other games goes in the repository. Check `git status` before each commit.
- `docs/CORE_INTERFACE.md` is the contract between both sides. Change it only by pull request.
- Say what was tested and how. "Looks right" is not "matches the original".
- `ShaneDoyle/nsmb-coop` is a good guide for co-op, but it is GPL. Read it, do not copy its code.
