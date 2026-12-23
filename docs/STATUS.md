# Status

_Updated 2026-12-23, 10:00 (US Arizona)_

**The whole game runs, all eight worlds. Version 0.9.0 is on the Releases page of this repository.** Unzip it, start it, choose your own USA game file. How to play, the Wii U models and playing together: `docs/PLAYING.md` on branch `core-source-port`.

The code is on branch `core-source-port`, pull request 8. Newest pictures: https://vanilla-deluxe-look.pages.dev

| Part | State |
|---|---|
| Original game | **Done.** World 1 to 8 with goals and secret exits compared with recordings of the DS, turn by turn. The recordings that still differ depend on the clock or the music of the original, with the same start values they are equal |
| Crashes | 740 runs through all 185 areas, 264 runs in the Deluxe mode, 88 areas in co-op: none |
| Minigames, ending | Run without a crash. Not compared with the DS |
| Sound | Same sounds at the same moment as the DS in the full game. The effects start 31 ms sooner |
| Classic graphics | The exact DS picture, now wide. Two smoother looks to choose from |
| Deluxe graphics | Own scenery for every world, all eight world maps, boss arenas. 13 styles, Golden evening is the default. The others were not looked at in Worlds 2 to 8 |
| Characters and enemies | From your own Wii U files, or the DS ones. About 35 enemies and the bosses checked next to the DS |
| Vanilla and Deluxe mode | Deluxe adds the Ice Flower, the Propeller Mushroom and the Super Acorn. Own save files |
| Co-op | Campaign for two, on one PC or online. Pick up and throw each other |
| Mario vs. Luigi | On one PC or online, Big Stars in the HUD |
| Online | Direct, with rollback. 48 kinds of connection and 30 matches in a row between two copies on one PC, no difference between the two sides |
| Menus, HUD, import of the game files | Done |
| Controllers | Every button can be changed. Tested with simulated devices only |

## Needs you
1. **Play it.** Nobody has played it from start to finish by hand yet. Send the newest file from `%APPDATA%\VanillaDeluxe\reports` when something goes wrong.
2. **The first online match with Hero.** `docs/FIRST_ONLINE_TEST.md`, about 20 minutes. Two real homes are the one thing that cannot be tested here.
3. **A real controller**, best a GameCube adapter, an Xbox and a Switch Pro one.
4. Delete the old branch `avances-2026-12-07`: it still holds pictures and memory recordings of the game.

## Known
- Four players on one PC are not possible yet, two are.
- DLSS works in our own builds and is not in the download: its licence has to be decided first.
- Some decoration has no 3D shape of its own yet and is the original picture: birch trees, the front of the haunted house, sign doors, rails.
- The first start with Deluxe graphics takes longer, because the graphics driver prepares everything once.
