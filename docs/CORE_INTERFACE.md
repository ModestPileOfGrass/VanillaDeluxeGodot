# Core interface (draft 1)

How Godot and the native core talk to each other. The core is a Godot extension with one class, `NsmbCore`. This is the design. **It is not built yet**, and the drawing part may change once 1-1 runs.

## Calls
| Call | What it does |
|---|---|
| `load_rom(bytes) -> bool` | Gives the core the player's ROM. False if it is not the USA version |
| `step(pads, touch)` | Runs one original frame. Call it 60 times per second |
| `get_state() -> Dictionary` | Game state after the last step |
| `get_draw_list() -> Dictionary` | Everything to draw after the last step |
| `take_sounds() -> Array` | Music and sound effects started or stopped since the last call |
| `get_save() / set_save(bytes)` | The DS save data |

- `pads`: one number per player, one bit per DS button.
- `touch`: position on the DS bottom screen (256 x 192), or none. The mouse uses this.

## State (safe to build on)
| Key | Meaning |
|---|---|
| `scene` | `title`, `map`, `level`, `minigame`, `ending` |
| `world`, `level`, `area` | Where the player is |
| `lives`, `coins`, `score`, `time` | HUD numbers |
| `star_coins` | Three true/false values for this level |
| `players` | Per player: position, power-up, reserve item, alive |
| `progress` | 0 to 1, how far through the level |
| `camera` | Original camera position |

The HUD should read only these keys. Until the core exists, fill the same dictionary from the current code, so switching later is a small change in one place.

## Drawing (may change)
Each entry has an `id` that stays the same between frames, so Godot can blend movement at high frame rates. `cut = true` means do not blend this frame (teleport, pipe, respawn).
- `sprites`: 2D pieces with graphic, palette, position, flip, order
- `layers`: tile layers with scroll position
- `models`: ROM model name, animation name, animation frame, position, rotation, scale

## Rules
- Godot never changes game state directly. It sends input and draws the result.
- Positions are in DS pixels, y down. Raw values are whole numbers, 4096 = 1 pixel.
- Deluxe hooks will be added here when World 1 works in Vanilla.
