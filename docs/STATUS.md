# Status

_Updated 2026-12-22_

| Step | State |
|---|---|
| Decompilation checked against measured values | Done. Jump, acceleration, Mega and Goomba values match |
| Godot 4.8 | Started |
| Core compiles for PC | Started. Many files compile unchanged. Most failures so far are compiler differences |
| 1-1 on the original code | Not started |
| World 1 | Not started on the core |
| Worlds 2 to 8 | Not started on the core |

## Known about the current tests
- `tools/regresion.sh` compares animation names with the port's own earlier output. It does not check physics.
- `tools/finales.sh` moves Mario next to the goal and triggers the boss hits. It checks that endings work, not that a level can be played through.

## Next
Get every level, player and enemy file compiling, then link the core and load 1-1.
