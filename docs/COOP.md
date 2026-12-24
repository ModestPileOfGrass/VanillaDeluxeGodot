# Playing together

Mario and Luigi in one game: Mario vs. Luigi (two views, as on two consoles) and the campaign (one picture for both). Code: `core/coop`, hooks in `core/game` marked `PORT: coop`. When it is off, the game is the original, step for step.

## How to start
- On one PC: Select a File, then **Mario & Luigi** on the page Choose a Player. The first controller is Mario, the second one Luigi. With one controller the keyboard is Luigi. A choice on the page Controls, Players always counts.
- Online: Play Together, Online, Game: **Co-op, File 1 to 3**. The host's file travels to the friend, and only the host's file keeps the progress.

## Several consoles: minigames for 2 to 4, and Mario vs. Luigi on one PC
In the minigames for several players every DS also sends what only it knows: its own result, its "ready", what its own board did. So one core cannot stand for all, as it does in Mario vs. Luigi. `core/coop/group.h` runs one core process per console on every PC. The first one leads: it has the display, the scheduler and the network, and tells the others every save, load and step through shared memory. Within a step the consoles exchange their records directly, in place of the radio. Online every PC runs all consoles of the match, so only buttons travel, as always. Several of the players may sit at one PC (docs/ONLINE.md): only their consoles draw there. Everything above the wireless library is the game's own code: lobby, choice of the games, rules, times and points.
- 26 games: 6 action, 6 puzzle, 6 table for 2 to 4 players, 8 only for two. The first player chooses first, then the one who was last.
- `core/build/mini_test.exe ROM --players N --game 0..34` plays them with made-up players. The same number at the end with another `--view` = the same match on all consoles.
- `net_core_test --minigames G` does it between programs (core/net/tests).

## Rules of the campaign (CoopRules in coop.h)
| Rule | Default | Other choices |
|---|---|---|
| Camera | one picture, looks at the middle of both | each PC follows its own player |
| Lives and coins | one supply | separate |
| Touching | bounce on the head, push softly, never hurts | only the bounce, or none |
| Picking up | on | off |
| Map | both can walk | only player 1 |

- A lost player floats beside the other one and comes back with a jump button, or by himself after 5 seconds. The level is lost when both are gone.
- One takes a pipe or door: both go.
- Things written for one player (enemies that look at him, platforms, doors) take the nearest one who plays.

## Picking each other up
Press run beside the other one, both on the ground, and keep it held. Walk, run and jump with him. Let go: he is thrown forwards and slides along the ground like a shell, knocking out what he hits. Let go with Down held: put down gently. The carried one gets free with jump.

With the player's own Wii U files the lifter moves as in New Super Mario Bros. U (`carryP_start`, `_wait`, `_walk`, `_throw`, see `scripts/core/hd/wii/carry_pose.gd`). Without them he has the arms of somebody who hangs from an edge. Heights, speeds and the slide after a throw are those of the later games.

The original already has the carrier's half: `SlotPlayer::TryCarryObject` accepts another player, and the throw animation, the arms and the speeds are those for shells. Nothing in it moves the carried player, so that half is `SlotPlayer::AdvanceCoopCarried` in `core/coop/coop_player.cpp`. Not possible: lifting a Mega Mario, lifting as Mini Mario or Mega Mario. It ends by itself at a pipe, a hit, a loss and the goal, and nobody is put down inside a wall.

## Tests
`core/build/coop_test.exe ROM --mode campaign --p KEYS1 --p KEYS2 ...` plays without a window.
- `--grab SEED`: both pick each other up and throw all the time. Counts it, and players inside walls.
- `--rollback N`: after every step goes back N steps and plays them again. The memory must be the same byte for byte.
- `--twice`: everything a second time, must be the same.
- `scripts/net/tests/net_program.gd` with `VD_CASE=coop`: two whole programs, from the menu into a level.
