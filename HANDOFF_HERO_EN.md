# Handoff for Hero and his agent — Vanilla Deluxe Godot (Dec 22, 2026)

*Spanish version: `HANDOFF_HERO.md`.*

A port of New Super Mario Bros. DS to Godot 4.7.2, written in GDScript. World 1 is linked from start to
finish (menu → intro → map → levels → tower → castle). Worlds 2-8 load, but they are missing sprites and
have no map.

- **Working branch: `avances-limpio`** (PR #1). `main` has not moved since December 4.
- Do not use `avances-2026-12-07`: it is an old copy containing game and mod material.
- This document comes from reading the code and the notes. Anything that was not run is marked as such.
- The code comments and the other project notes are in Spanish.

## 1. The four games the agent needs

The repository contains only code. Each person supplies their own copies, and **none of this gets pushed**.

| Game | Required? | What it is for | If missing |
|---|---|---|---|
| **New Super Mario Bros. DS** (USA) | Yes | Levels, enemies, models, music and sound effects | Does not start |
| **New Super Mario Bros. Wii** (USA) | Yes, for the full game | Menu, HUD, windows, map sparkles and sounds | Goes straight to 1-1: **no menu, map or saved games** |
| **MMIM** (MiiBumm's Mega Item Mod) | For Mario and the power-ups | Mario and Luigi's bodies and animations, suits, Super Leaf and sounds | Mario uses the DS model and the extra power-ups are unavailable |
| **Mario vs Luigi** (MvL) | Together with MMIM | Ice, blue shell, hammer, propeller, mini and base animations | The importer does not work: it needs both |

If two sources conflict: **MMIM wins for power-up animations and sounds; the DS ROM wins for levels,
physics and enemies.** The ice flower uses the MvL texture, because MMIM does not have one.

### 1.1 New Super Mario Bros. DS

- US version, code `A2DE`. The game rejects any other region.
- Expected SHA-1: `a22713711b5cd58dfbafc9688dadea66c59888ce`. If it does not match, you get a warning but can
  continue.
- **To play:** pick the `.nds` at startup or drag it onto the window. It is then stored in `user://`.
- **For the tests:** set the `FIXTURE` variable to the path of the `.nds`.
- It uses the folders `/course`, `/enemy`, `/player`, `/map`, `/obj`, `/uiStudio`, `/polygon_unit`,
  `/particle`, `/script`, `/BG_*` and `sound_data.sdat`. Nothing needs to be extracted by hand.
- To look inside: `python3 tools/rom.py ls <text>` and `python3 tools/rom.py names <file>`.
- Code: `rom_store.gd`, `nds_rom.gd`, `nitro_model.gd`, `nds_sound.gd` (in `scripts/port/`).

### 1.2 New Super Mario Bros. Wii

You need the US game's `DATA/files` folder, extracted with Dolphin (right-click the game → Properties →
Filesystem → extract). The code reads only these eight files:

```
Layout/gameScene/gameScene.arc                 HUD, icons and coins (its presence is how Wii files are detected)
Layout/stockItem/stockItem.arc                 reserve box and item icons
Layout/yesnoWindow/yesnoWindow.arc             Yes/No window on the map
US/EngUS/Font/mj2d01_marioFont_64_IA4.brfnt    HUD and menu letters and numbers
US/EngUS/Font/mj2d00_MessageFont_32_I4.brfnt   window text
US/EngUS/Font/mj2d00_PictureFont_32_RGBA8.brfnt  button pictures
Effect/effect_wnmario_map.breft                map sparkle, smoke and ring
Sound/wii_mj2d_sound.brsar                     sound effects
```

It looks for them in this order:
1. The `WII_DIR` variable, set to the path of `DATA/files`.
2. The file `user://wii_dir.txt`, with that path on one line.
3. A `wii_files/` folder in the project root, with the same subfolders (ignored by Git).

F6 switches between Wii and DS sounds. Code: `wii_assets.gd`, `wii_sound.gd`, `wide_hud.gd` and `menu/`.

### 1.3 MMIM

- Author's download: https://miibumm.itch.io/mmim (Windows version, Win64).
- The notes **do not say which version** the work was done with; the web page lists 1.0.0.0. Ask the
  repository owner if something does not match.
- Unzip it and point to the folder that contains `*_Data`, which has `.assets` files inside.
- This provides: large and small bodies, 10 suits, tanooki with animated tail, penguin, Luigi and his fox
  suit, the objects for each power-up, the animation controller (68 states) and the sounds.

### 1.4 Mario vs Luigi

- Author's download: https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/releases
- The project's values were taken from **v2.2.0.1**. Use that one: another version may change names.
- Unzip the Windows version and point to the folder that contains `*_Data/data.unity3d`.
- This provides: ice flower and ice balls, ice block, blue shell, hammer, propeller, mini, reserve icons,
  base animations and Luigi textures.

### 1.5 Converting MMIM and MvL into `mod_assets`

```
pip install UnityPy numpy pillow
python3 tools/import_mod_assets.py "<MvL folder>" "<MMIM folder>" mod_assets
```

**MvL first, then MMIM.** To check that it worked:

- These must exist: `ice_flower.png` (its presence is how the mods are detected), `mvl_mario.json`,
  `mvl_animator.json`, `mmim_animator.json`, `mmim_large.json`, `mmim_small.json`, `tanooki.json`,
  `tail.json`, `sfx/` and `luigi/`.
- The output must not contain "ERROR: no se pudo leer el Animator de MvL" (could not read the MvL Animator),
  "sin animaciones de MMIM" (no MMIM animations) or "sin sonidos" (no sounds). The importer keeps going
  when something fails, so read its output.
- `python3 tools/catalogo/catalogo.py mod_assets data/catalogo.json --check` checks that nothing is missing.
- Everything about Luigi is logged in `mod_assets/luigi_log.txt`.

On Linux, sounds may need `libvorbis` and `libvorbisenc`. On Windows it uses what ships with UnityPy.

The game looks in `MOD_ASSETS` first; otherwise in `user://mod_assets` or the project's `mod_assets/`.
Between those two the most recent wins, so delete old copies.

`GENERAR.bat` and `TANDA_PC.md` are mentioned in the code and notes, but **they are not in the repository**.
The command above replaces `GENERAR.bat`.

To look up internal mod values (speeds, gravity):
`python3 tools/dump_mod_data.py <MvL> <MMIM> <output>`. Do not push that output either.

## 2. The agent's first session

```
git clone -b avances-limpio https://github.com/seiiimy/VanillaDeluxeGodot
cd VanillaDeluxeGodot
```

The scripts' default paths belong to another machine: always set the variables.

```
# Linux, WSL or Git Bash
export GODOT="/path/Godot_v4.7.2"  FIXTURE="/path/nsmb.nds"
export MOD_ASSETS="/path/mod_assets"  WII_DIR="/path/DATA/files"

# PowerShell, to play
$env:WII_DIR="C:\path\DATA\files"; $env:MOD_ASSETS="C:\path\mod_assets"; & "C:\path\Godot.exe" --path .
```

The tests are bash scripts; they have not been checked on Windows. On Windows, `user://` is
`%APPDATA%\Godot\app_userdata\Vanilla Deluxe Godot Port\`.

1. `"$GODOT" --headless --editor --quit --path .` once, to build the cache.
2. `tools/regresion.sh` → must give 14/14 (Mario and power-ups).
3. `tools/finales.sh` → must give 9/9 (every World 1 level can be finished).
4. `python3 tools/inventory.py "$FIXTURE"` → creates `generated/` with the priority queue.
5. Only then start on section 4.

**Controls:** A/D or arrows move · Space or Z jump · **Shift or X run and use the power-up** · S or ↓ crouch ·
Q drop the reserve item · E choose the reserve item (to test power-ups) · Esc or Enter pause.
**Development:** F1 levels · F2 restart · F3 stats · F4 collisions · F6 Wii/DS sounds · Tab widescreen/DS.

## 3. What has been checked

- **Today**, on a clean clone with Godot 4.7.2 on Linux and without any of the four games: it imports without
  errors, all 173 scripts and scenes load, and it starts.
- **Not today:** nobody played it, ran the importer or repeated the tests. The 14/14 and 9/9 are results
  written down between December 7 and 11.

## 4. To fix

### First
1. **The exported game ships without `data/`** (confirmed today). `export_presets.cfg` excludes `data/*`, which
   holds `actor_registry.json`: without it, the enemies and objects in the registry do not appear. Removing
   `data/*, ` from both `exclude_filter` lines fixes it (also confirmed).
2. **There is no Windows export**, only Web and Linux. When creating it, do not exclude `data/*`. An exported
   game should find the mods in `user://mod_assets` and the Wii files through `user://wii_dir.txt`: untested.
3. **Tower (A07), widescreen:** gray strip on the left edge; the background does not reach it.
4. **1-1, goal:** broken texture right after grabbing the flag. Visible with `autoplay`, LEVEL=A01, around frame
   1516.
5. **1-A (A06_2), widescreen:** odd band of water at the bottom (sprites 316 and 317).
6. **Title:** the logo is cut off at the top for the first second. Check first whether the original does it too.

### DS game
7. `.nsbta` texture animations are not read (Bowser's flame, `koopafire1`).
8. Castle scenes: Bowser Jr. before the fight and skeleton Bowser at the end.
9. Intro: lightning, cloud, smoke, birds, Toads and dust.
10. Bowser runs ~1 frame early when chaining two `kp_walk` actions.
11. Red ring (34): its sound and the reward for all 8 coins are missing.
12. Water and lava do not rise or fall.
13. Mega Mushroom: the ends of the meter are not drawn and its fill rate is unmeasured; landing on blocks
    differs slightly from the original.
14. `pruebas_melonds/verify_all.sh` does not work as is: it uses `/home/claude/test` paths and traces that are
    not pushed. They must be recorded again with melonDS.

### MMIM and Mario vs Luigi
15. **Ice, shell, hammer, propeller and mini use MvL physics.** They still need to be matched to MMIM.
16. **Penguin suit:** the model is imported and there is sliding code, but nothing activates it. The item, the
    in-game model and its sounds are missing.
17. **Other MMIM power-ups** (cloud, gold, lightning, super hammer, boomerang, bee): textures, parts or sounds
    are imported, but there is no playable power-up.
18. **Mario vs. Luigi matches:** the selection screen exists; starting a match shows "coming soon". There is no
    game mode and no online play.
19. Particles when ice breaks.

### Wii
20. Map HUD with the Wii designs: `corseSelectMenu`, `corseSelectUIGuide` and `worldCollectionCoin` (`Layout/`
    folder). It was planned and no code reads them yet.
21. Without the Wii files there is no menu or map. Decide whether to make a version with DS graphics.

### Worlds 2-8
22. Sprites not started: Swooper (222), Bob-omb (28), winged ? block (290), fog (310).
23. Half done: Hammer Bro. (59) does not throw hammers; Boomerang Bro. (158) does not throw the boomerang;
    Venus Fire Trap (123) does not spit fire.
24. ?/! switches, rotating lifts, events and the rest: `python3 tools/mundo.py N` lists them by how many levels
    they unlock. Anything approximate is described in `note`, in `data/actor_registry.json`.
25. Maps for worlds 2-8. `world_map.gd` can be reused.
26. Minigames: only the menu entry exists.

## 5. To test

- [ ] The importer with MMIM and MvL on Windows, from start to finish.
- [ ] Windows: open, pick the ROM, play, close and reopen.
- [ ] `regresion.sh` and `finales.sh` before touching anything, as a baseline.
- [ ] All of World 1 by hand, without the level selector or invincibility, with Mario and with Luigi.
- [ ] Items 3 to 6 in section 4: confirm they appear on your PC.
- [ ] Save, load, export and import a game, DS `.sav`, dying and returning to the map, Game Over.
- [ ] Secret exits, Toad Houses and Star Coins.
- [ ] Power-ups with both characters: fire, ice, leaf, shell, hammer, propeller, mini and mega. Check the model,
      animation and sound, and that they carry over to the next level.
- [ ] ROM only, and ROM plus each of the other sources: it should not break.
- [ ] Widescreen and DS mode (Tab) in every World 1 level.
- [ ] Every menu option, gamepad and button remapping.
- [ ] Performance on a real GPU: only CPU has been measured (0.5–1.1 ms per frame).
- [ ] Goombas and Koopas on the slopes in A04_1 and their falls in A02_1 and A02_3. The small hop on slopes was
      fixed on December 9, although other notes still list it as pending.
- [ ] The exported game, after items 1 and 2.

## 6. Rules for the agent

- **Nothing from the four games goes in the repository**, which is public: no ROM, `mod_assets/`, `wii_files/`,
  `generated/`, screenshots or memory traces. Check `git status` before every commit.
- Do not draw or invent assets: only use the four sources.
- Do not code levels by hand: they all come from the ROM through the same loader.
- An unknown sprite is flagged, not replaced with another one.
- Before saying "same as the original", measure it in melonDS (`GUIA_RAPIDA.md` and
  `tools/emu/harness/README.md`).
- Before closing a change: `regresion.sh` 14/14 and `finales.sh` 9/9.
- Small commits, on your own branch, with a PR into `avances-limpio`.

## 7. What to read next (in Spanish)

1. `CLAUDE.md`: short project rules. It asks the agent to reply in Spanish; tell it if you want English.
2. `GUIA_RAPIDA.md`: how to add sprites and compare with the original.
3. `PROGRESS.md`: the first section is current. From "Estado actual (2026-12-01)" onward it is old.
4. `INDICE.md`: file and line of every function.
5. `legado/docs/PORT_1-1.md`: 1-1 measurements and details of how MvL and MMIM were integrated. It is the only
   part of `legado/` that is still useful.

## 8. Message to paste to the agent

> Work on VanillaDeluxeGodot, branch `avances-limpio`. Reply to me in English. Read all of
> `HANDOFF_HERO_EN.md`, then `CLAUDE.md` and `GUIA_RAPIDA.md` (both in Spanish). Before touching any code, check
> that you have my four sources: the NSMB DS USA ROM (`FIXTURE`), the NSMB Wii `DATA/files` folder (`WII_DIR`),
> and `mod_assets` generated from Mario vs Luigi and MMIM (`MOD_ASSETS`). If any is missing, tell me which one.
> Run `tools/regresion.sh` and `tools/finales.sh` and show me the results. Then start with items 1 and 2 of
> "To fix", on a new branch. Do not push anything extracted from the games.
