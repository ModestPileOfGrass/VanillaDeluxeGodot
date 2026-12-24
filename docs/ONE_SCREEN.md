# One-screen play

What the original bottom screen shows and accepts in each situation, and where that goes when everything is in one view. Read from the original source, file names are under `core/game/src/`. The UI for this is in `scripts/ui/`.

## Level (`ov000/sub_screen_panel.cpp`, `ov000/course_scene.cpp`)
| Bottom screen | Original rule | One screen |
|---|---|---|
| World and level (`W1-1`, tower, castle, ghost house, pipe, cannon) | `DrawWorldAndNodeKindEntries` | Bottom left, above the course strip |
| Course strip: start, castle, player's head, checkpoint flag | Head at progress x 212 pixels, blinks when Mario is lost. Not in ghost houses, cannons and Toad Houses | Bottom left |
| Lives | `DrawLivesDigits` | Top left |
| Score, 8 digits | `DrawScoreDigits` | Top right |
| 3 Star Coins | A new one pulses 4 times in 20 frames each. Not in Toad Houses | Top left, below the lives. Same pulses |
| Stored item in a ring, or "No Item" | Wobbles now and then, with "Touch!" for 60 frames | Bottom right in a round frame. Same movements |
| Wallpaper, 5 kinds | Chosen by the save | Beside a 4:3 picture and around two pictures, and behind the world list of the map. Options, Side Picture: Wallpaper (the scenery of the menu until one is chosen in the game), Black, Scenery. Read from the ROM by scripts/port/menu/menu_wall.gd. A picture that fills the window has no room for it, and Mario vs. Luigi has none on the DS, too |
| Challenge mode arrow | Shown when Challenge mode is on | Above the course strip |
| Coins and time | Not on the bottom screen: `CourseScene::DrawCounters` draws them on top | Stay in the picture. The HUD draws them (top left and top right) when the core leaves them out (`hud_in_picture = false`) and with Deluxe graphics |

The corners are those of the window. A wide picture has the HUD on top of it, a 4:3 picture has it in the free space on both sides, never on the picture. On nearly square windows it is over the picture.

**Accepts:** one touch-only action. A touch in the 72 x 72 box around (220, 156) drops the stored item. It works while `IsBoxActive` is true and Mario can act, otherwise the game plays its warning sound. A touch anywhere else does nothing.
**One screen:** the Touch button or a click on the ring. Both send a real touch at (220, 156), so the game decides, with its own sound.

**Bonus rooms:** the game swaps the screens: the action is on the lower one and the item cannot be used. One Screen follows the action and sends no touch then.

**Original pause menu (Start):** on the top screen, buttons only. Its Options page is on the bottom screen: Sound (Surround, Stereo, Headphones), Controls (two layouts), OK. All of it works with the D-pad, A and B, or by touch. One Screen shows both pictures while it is open (`sub = "menu"`).

## World map (`ov008/world_map_scene.cpp`, `ov008/world_map.cpp`)
| Bottom screen | One screen |
|---|---|
| World name, lives, score state, map of the current world with its paths | World, lives and Star Coins top left, score top right. The small map repeats the main picture: Screens button |
| 8 world buttons, lines between worlds that were opened, bouncing arrow on the current one, "Tap a world to travel there." | World list with a small view of each world, in a window at the bottom |

**Accepts:** touching a world that was entered before travels there. **No button does this in the original.**
**One screen:** the Touch button opens the list, left and right choose, A goes. Or one click. Both send a touch at the centre of that world's button.
Everything else on the map uses buttons: D-pad, A, Start, L and R to look around, L R L R X X Y Y for Challenge mode after the game was finished.

## Title, file select, original options (`ov009/title_menu.cpp`)
Everything is on the bottom screen and works by touch or with D-pad, A and B. The corner (224, 160) to (255, 191) is Back. Holding L and R while choosing a file plays as Luigi, by touch or with A.
**One screen:** both pictures side by side, the top one larger. The mouse touches the bottom picture directly.

## Minigames (`ov126` to `ov130`)
The game scenes read **no buttons at all**, only the stylus. The lists before them too, except B for Back. Start pauses. At least one game also listens to the microphone (`ov128/climb_scene.cpp`, `ComputeMicLevel`).
**One screen:** both pictures, the bottom one larger. Mouse, or a pointer moved with either stick, with A or the Touch button held as the stylus. The Screens button switches between large bottom, same size and stacked. Stacked suits games in which things move from one screen to the other.
**Blowing:** hold X, Y, L or R, a line on the screen names the button. Or a real microphone: Options, Audio, Microphone. It is off at first, only open while such a game runs or during the test in the options, and nothing is stored or sent. `scripts/core/mic` decides by the original's own rules whether it is a breath. The game gets a strength from 0 to 7 with the buttons of the step (bits 12 to 14).
**Several players on this PC:** Minigames, 2 to 4 Players. Everybody has both screens and a pointer in the colour of his player (stick or D-pad, A or B touches). The mouse touches any of the lower screens. In the card games everybody can see the hand of the others: play those online if that matters. Mario vs. Luigi for two on this PC: Play Together, two views side by side or one above the other (Options, Game, Two Views). `scripts/ui/play/consoles_view.gd`.

## Credits (`ov008/fixed_orthographic_camera.cpp`)
Touching the letters makes ripples. Both pictures are shown, touch works.

## Screens that need nothing
Course intro, game over and the save messages use the top screen only.

## Buttons this adds
Set on the controls screen like all others. `CoreNames` calls them `use_item`, `swap_screens` and `menu`.
| Button | Level | Map | Touch parts |
|---|---|---|---|
| Touch | use the stored item | open the world list | stylus at the pointer |
| Screens | show the original bottom screen and back | same | change the sizes |
| Menu | menu of this port. The core stops, the original pause is not touched | same | same |

Select has no function in the original game, so it opens the menu as long as Menu has no button.

## State the UI needs
`scripts/ui/game_state.gd` is the only reader. The keys of `docs/CORE_INTERFACE.md` are enough to run. These extra keys make it exact. Without them the UI uses the value in the last column.
| Key | From the game | Without it |
|---|---|---|
| `sub` | `menu` on the title screens and while `gSelectionScreenState` is 1 to 10, `touch` in minigames and credits, `map`, `panel` in levels, else `none` | by `scene`. The pause Options page is then not shown by itself |
| `node` | `gNodeKind` (1 to 8, 9 A, 10 B, 11 C, 12 ghost house, 13 tower, 14 castle, 15 pipe, 16 cannon, 21 second tower, 22 second castle, 0, 17 to 19 and 23 Toad Houses) | `level` |
| `bonus` | `gSceneStateFlags & 0x20` | by `node` |
| `progress` | `gSlotProgress[0] / 4096.0`, below 0 when not on the course | 0 |
| `checkpoint` | `gRememberedProgress / 4096.0` when `IsRememberedCourseCurrent()`, else -1 | no flag |
| `players[0].reserve` | `GetSlotStoredPower(0)`: 1 mushroom, 2 flower, 3 shell, 4 mini, 5 mega | none |
| `players[0].character` | `gCharacterIndex` | Mario |
| `reserve_ready` | `IsBoxActive(0) && AreActionsOpenForKind()` | there is an item and Mario is alive |
| `worlds` | 8 x `gSaveCache.mWorldFlags.mWords[i] & WORLD_FLAG_MAP_ENTERED` | only the current world |
| `star_total` | `ComputeTotalsDifference()` | not shown |
| `wallpaper` | `gSaveCache.mUnk_38` | 0 |
| `challenge` | `gStuckWatchMode != 0` | off |
| `paused` | `gMenuOpen` | off |
| `hud_in_picture` | false when the core leaves out `CourseScene::DrawCounters` | true |

| `left` | `core_left()`: the game started from the menu went back to its title | the game shows its own title |

## Connecting a core
`scripts/ui/game_source.gd` lists every call the UI makes. `scripts/ui/play/runner_source.gd` does it for the real game (the runner of `scripts/core`), `scripts/ui/play/fake_game.gd` for tests.
- A picture wider than 256 pixels needs no change: it fills the window and the HUD moves onto it.
- With Deluxe graphics the runner draws the whole window behind the UI (`draws_itself()`), and the UI only adds the HUD.
- When the game's process ends by itself, `on_crash` is called and the UI asks: Start Again or Back to Menu.
- Straight start from the menu needs `start_file(file, character, mode)` on `NsmbCore` (`core_start` in `core/platform/platform.h`). Until then the game begins at its own title.

## The look
One design for all screens, the one of `scripts/port/menu/main_menu.gd` (New Super Mario Bros. Wii style): sky band, golden separators, hills out of focus, ground. Sizes are units of a 1280 x 720 picture and are drawn at the resolution of the window.

| File in `scripts/port/menu/` | What it does |
|---|---|
| `menu_draw.gd` | Shapes with colour ramps, soft shadows and smooth edges, letters at their exact size, buttons, cards, help bar |
| `menu_icons.gd` | Pictures drawn from shapes |
| `menu_back.gd` | Background, the eight small world views, the scenery beside the game |
| `menu_logo.gd`, `menu_trace.gd` | Title logo of the player's ROM, traced into smooth shapes when it is first needed |

The font is Mochiy Pop One (SIL OFL 1.1, `scripts/ui/fonts/`).

### Files read from the player's New Super Mario Bros. Wii
All of them are optional. When one is missing, the picture or font of this project takes its place. The list is also in `scripts/ui/data/wii_files.gd`.
| File below `DATA/files` | For |
|---|---|
| `Layout/gameScene/gameScene.arc` | `im_marioIcon_01`, `im_luijiIcon_01`, `im_coin_01`, `im_collectionCoin_01`, `im_collectionOff_00`, `im_timer_00`: heads, coins, Star Coins, clock |
| `Layout/stockItem/stockItem.arc` | `im_kinoko_02`, `im_fireFlower_02`, `im_mameKinoko_02`, `im_star_02`: items |
| `US/EngUS/Font/mj2d01_marioFont_64_IA4.brfnt` | Letters and numbers |
