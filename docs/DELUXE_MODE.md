# The Deluxe mode

The same game with more power-ups. Choose the tab **Deluxe** where you select a file. It has its own three files, so a Vanilla file never changes. Do not confuse it with the Deluxe graphics: both modes can be played with both.

| Power-up | What it does |
|---|---|
| Fire Flower | As in the original |
| Ice Flower | Run throws ice balls. What they hit is frozen for seven seconds. Touch it and it breaks. Bosses take an ice ball like a fire ball |
| Propeller Mushroom | Press jump again in the air to fly up. Hold jump to float down, press down to drill |
| Super Acorn | Hold jump to glide. Press run in the air for one more push up |

Blocks that hold a Fire Flower in the original hold one of the four. Which one depends only on where the block is, so a level is the same every time. The reserve box keeps the kind.

## How it is made
`core/deluxe/deluxe_powers.cpp`. A new power is worn like the fire suit (power 2), so hits, doors, saves and the reserve box work as in the original. The hooks in `core/game` are marked `PORT: Deluxe mode` and do nothing in Vanilla. After loading a file, a new suit is a fire suit again, because the original's save has no place for it.

Test: `core/build/coop_test.exe ROM --mode campaign --deluxe N ...` (N = 1 ice, 2 propeller, 3 acorn), also with `--rollback`.
