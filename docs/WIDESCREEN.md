# Widescreen and smooth motion

How the original game shows more of the level than the DS did, and moves smoothly on fast monitors, without its rules changing by a single bit. Interface: `core/hw/wide.h`.

## The idea
Before the game draws a frame, it draws once more, just for us: with a wider "is it in view" test, into its own polygon list and sprite table. Then every byte of the game's memory is put back, and the game draws as always. Whatever its drawing code changes on the way (random numbers, "hidden" flags, timers), it cannot matter.

`wide_frame()` then gives lists of what is on the screen: tiles, objects, sprites, camera, windows, screen changes. Classic graphics build the DS picture from them at any width. Deluxe graphics draw their own things from them. `wide_compose()` builds the Classic picture on the CPU and proves that the lists are complete.

## Facts from the decompilation
Files are under `core/game/src`. Pixels are DS pixels. L and R are the left and right border of the DS picture.

### How far the game itself reaches past the DS picture
| What | Left | Right | Where |
|---|---|---|---|
| Level tiles in the map | 112 to 128 | 112 to 128 | `AdvanceFilledLeftByRegion`, `AdvanceFilledRightByRegion` (`ov000/tile_map_view_display_layers.cpp`), `ResetSlotScreen` |
| The same while looking ahead with L or R | 16 on the far side | 16 on the far side | `mFillOffset` in `UpdateHorizontalScroll` |
| Enemies and items are created | their border at L-47 | their border at R+48 | `CreateEntryObjectsForSlotView` (`ov000/reactive_object.cpp`) |
| They are removed | 80 + half their size | the same | `IsBoundsOutsideViewPadded` (`main/view_bounds_checks.cpp`) |

16:9 needs 43 on each side, 16:10 needs 26. **Both fit inside what the game already keeps alive**, so enemies are there before you can see them. 21:9 needs 96: enemies would appear and disappear in plain sight. It works, but only 16:9 and 16:10 look right.

### Tiles
- Three 512 x 512 maps that repeat. BG2 is the level, BG1 and BG3 are scenery. BG0 is the 3D picture.
- BG2 is a ring: `CopyColumnToBg2Screen` writes one 16 pixel column per side and frame, `CopyRowToBg2Screen` one row. The source is `gTilePages` (16 x 16 cells per page, `GetTilePageIndex`), so any part of the level can be read at any time.
- Changed blocks go through `WriteTileValueFromTable` and `ApplyPendingScreenChanges`. Animated tiles change the tile pictures, not the map, so they are right everywhere (`CycleThemeTileImages`).
- Some tiles are blank in the map and drawn as 3D squares from `gQuadGridCellValues` (`RefreshQuadGridCells`, `DrawQuadGrid`, at most 28 columns).
- Scenery follows the camera by `gParallaxFactors`. Effects per line (waves, clouds) come from `RefreshLineScrollBuffers`: 192 positions, sent between the lines.
- The game cuts off the fraction of the camera when it writes the registers. The exact value stays in `gBgScrollBaseX/Y`.

### Sprites
- Everything in the level goes through `AddMainOamEntriesScrolled` (`main/main_oam_entries.cpp`), everything fixed to the screen through `AddMainOamEntriesWithScale`. Three functions test `x < 256` and drop the rest.
- The hardware has 9 bits for x. The three tests are all that keeps sprites inside; 9 bits are enough for 16:9.
- At most 128 sprites, also in the wide picture.

### 3D
- **There is no perspective anywhere in the game.** Every camera calls `G3i_OrthoW_`. So a wider picture is exact, it only needs more polygons.
- No use of the hardware's box test. Objects are left out only by `ReactiveObject::TryPassDrawGate` and by the classes that call `IsBoundsOutsideView` themselves.
- That function must not simply be widened: `ContentObject`, `KoopaJr`, `KoopaJrDemo`, `Wakaba` and others use it for their rules (landing, ending, giving an item). `Pakkun`, `Togezo`, `Bakubaku`, `Jugem`, `Moray` and `PathWiggler` note "outside" in the object while they are asked. This is why the extra pass puts the memory back.
- Water, lava and poison are strips of 448 pixels that begin at the view's left border (`ov054/surface.cpp`). Fog, snow and leaves are grids that are wide enough (`ov010/scrolling_quad_grid.cpp`), except haze and underwater light at the very start of a zone, see below.

### Camera limits
- `gSlotRectLeftRightFixed`: the view zone. `gSlotLeftBounds`, `gSlotRightBounds`: the zone cut down by camera stops. `UpdateScrollBounds` moves them by 4 pixels per frame plus the camera's speed.
- `gLeftBoundOverrides` (no way back) only stops the camera. It hides nothing, so the wide view ignores it.
- The camera can go back to 1.5 times (`gZoomFactorMax`). There the 512 pixel ring allows 37 instead of 43 more pixels on each side.
- Levels with `COURSE_TABLE_FLAG_WRAP` are rings sideways. Some are only 256 wide.

## What the player sees
| Place | Wide view |
|---|---|
| Middle of a zone | 43 more pixels on both sides |
| Near the end of a zone or a camera stop | The wide view stops at the end, the DS picture goes on inside it. Nothing behind the end is ever shown |
| Zone narrower than the view, rings of 256 pixels | The zone in the middle, darkened mirror picture or black at the sides |
| Title, opening scene, world 1 map | Wide |
| Level card, minigames, menus on a DS layout | DS picture in the middle |
| Screen changes with a shape | The black cover is only 256 wide, it is continued to both sides |
| Counters | In the middle, at the borders, or left out for the new HUD (`WIDE_HUD_*`) |

The player still stops at the DS border where the game says so (auto-scroll). The host can shade the two outer strips there: the DS picture begins at `wide_origin()`.

### Classic graphics in the game (Options > Video > Classic Picture)
`core_view.gd` asks for 342 DS pixels at most and `classic_draw.gd` draws all three looks from the lists, in levels only. Title, maps, minigames and both-screens layouts keep the DS picture.
- **Original Pixels**: one picture of 342 x 192. The finished DS picture is laid over its middle, so that part is exact; only the sides, and the corners where the game writes coins and time, come from the lists.
- Near the end of a zone the DS picture is not in the middle. Scenery that follows the camera only in part is then moved a little against it, as in `wide_compose()`. Without that, hills would slide the wrong way for the first 43 pixels.
- Coins and time of the game are left out, the HUD shows them at the borders.
- Rooms narrower than the window: black beside the room.

## Smooth motion and input delay
All numbers are compared with showing each finished game frame at once, 60 per second.

| Way | Added delay | Quality |
|---|---|---|
| No blending | 0 ms | 60 steps per second |
| Blend the last two frames | 8.3 ms on average, 16.7 ms at most | Always right, but late |
| Continue in a straight line | 0 ms | Wrong at every jump, landing and turn, by up to 4 pixels |
| **Run the game one frame ahead, blend towards it** | **0 ms** | Uses the game's own rules, so landings and walls are right. Only a new button press corrects the picture, by one frame of acceleration |

**Default: run one frame ahead** (`core/platform/state.h`). It costs one more game step per frame. If the PC is too slow for it: no blending. Blending the last two frames should only be a choice for people who ask for it.

Pictures (which tile, which animation picture, what exists) always come from the newer frame, so they are never late. Only positions are blended.

Rules that keep pixel art sharp:
- Layers and sprites sit on whole output pixels and are enlarged by repeating pixels. Colours are never mixed between frames.
- The level has one offset per picture. Tiles, sprites and 3D objects all use it, and an object only adds its own motion. So nothing trembles against the ground.
- `WIDE_CUT` (other zone, door, pipe, jump of the camera), new things and jumps of more than 48 pixels: no blending. `prev_*` are then equal to now.

## For the host
- `wide_wanted` = width in DS pixels, 256 or more. 0 switches everything off. Deluxe asks for 512.
- With run-ahead every list belongs to one picture. A preview that is taken back takes its lists along. Compare tiles and objects with what you have; never add up `change`, because steps can be repeated or skipped.
- `level_tiles` (`core/platform/sys_tiles.cpp`) are the tiles of the same picture. This is the one source for blocks and coins.
- `wide_shown` = 0 for a step that is not displayed. `wide_skip_pass` = 1 when the next displayed step is more than two steps away (`ahead_to_go()`). `host_ahead.cpp` sets both.
- The DS picture does not have to be drawn: `gfx2d_line` with `out = NULL` only notes the registers.
- Free space beside the DS picture: blend `free_left` and `free_right` with their `prev_` values, like the camera.
- `gfx3d_draw_list()` contains the objects outside the DS picture as well, and `gfx3d_model.object` is `WideObject.id`.

## Two players
The lists are made for the view of `gCurrentSlot`. Zone limits, tiles (`wide_tiles` reads any part of the level) and objects (all of them, also far away) do not depend on it. A view that follows both players needs three things: its own middle and width in the renderer, the same limits (`camera.left`, `camera.right`), and a wider `visible_extra()` in `sys_wide.cpp`, because models and sprites are only drawn inside it. The level's map is a ring of 512 pixels, so Classic graphics cannot show more than 496 at once. Deluxe can.

## Hooks
All are marked `PORT`. With the wide picture off they change nothing.

| File | Change |
|---|---|
| `autoload_2/object_lists.cpp`, `UpdateObjectLists` | `wide_draw_pass();` before `gDrawList.RunHandlerOnAllObjects();` |
| `main/view_bounds_checks.cpp`, `IsBoundsOutsideViewPlain`, `IsBoundsOutsideViewWrapped` | view starts `wide_cull_left` earlier and is `wide_cull_left + wide_cull_right` wider |
| `main/main_oam_entries.cpp`, `AddMainOamEntriesUnscaled`, `...WithMatrix`, `...RotatedScaled` | the test of x allows `WIDE_LEFT` and `WIDE_RIGHT` more pixels |
| `main/main_oam_entries.cpp`, `AddMainOamEntriesScrolled` / `AddMainOamEntriesWithScale` | `wide_level_sprites(1);` / `wide_level_sprites(0);` as first statement |
| `core/platform/sys_wide.cpp` | new: the extra pass, reads the game's variables |
| `core/platform/sys_boot.cpp`, `hw_step` | notes the registers of each line without a picture, `wide_frame_done();` after `gfx2d_frame_end();` |
| `core/platform/sys_draw3d.cpp` | object numbers come from the game's own draw loop |
| `core/platform/sys_tiles.cpp` | `level_tiles` belong to the picture |
| `core/platform/ahead.*`, `core/ext/host/host_ahead.cpp` | `ahead_to_go()`, which steps need lists |
| `core/hw/gfx3d` | second list for the extra pass (`gfx3d_twin_begin`, `gfx3d_twin_end`), blending without the camera's motion (`still_x`, `still_y`, `shift_x`, `shift_y`) |

## Enemies near the ends of a zone
There the view shows up to 86 pixels on one side, but the game creates enemies only 48 pixels outside the DS picture. So the extra pass creates those between 48 and 86 pixels itself (`create_early` in `sys_wide.cpp`), lets them live for one step and draws them where they will stand. Then they are taken back like everything else in the pass, and the game creates the real ones when it always does. Their `WideObject.id` begins at 0x40000000. Not in co-op, in levels that are rings and while the camera zooms.

## Known gaps
- Haze and underwater light cover at least 320 pixels from the view's left border. At the start of a zone up to 22 pixels at the right may stay without it.
- Particles that the game spreads over the DS picture (poison bubbles) are not spread wider.
- While the camera zooms, objects can lie up to one output pixel beside the ground.
- Background pictures that do not repeat after 512 pixels would show a seam near the end of a zone. None was seen in World 1.
- Maps of worlds 2 to 8, the ending and boss rooms with fixed cameras have not been looked at in wide.

## Checked
- The 15 World 1 recordings of the original game: 0 values differ, with the lists on and off.
- 6 levels, every step without and with the extra pass: all game memory equal, byte for byte. The lists are the same after going back and running a step again, and with or without a drawn DS picture.
- Every tile column beside the DS picture compared with the level: none wrong.
- Not checked: worlds 2 to 8, rooms with a camera that zooms, the ending.
