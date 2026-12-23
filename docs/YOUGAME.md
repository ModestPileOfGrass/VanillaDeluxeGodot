# Playing online through YouGame

One page for the owner of the listing. Written against the YouGame SDK reference of December 2026 (`sdk.md`, `sdk.js`). Nothing here has talked to the real YouGame yet: the tests use a stand-in on one PC.

## What YouGame does here, and what not
YouGame brings the players together: the private room, names, the invitation link, leaving. The game's own netcode does the rest: the PCs exchange their addresses through the room and then send the buttons directly to each other ([ONLINE.md](ONLINE.md)). The rollback part does not know YouGame.

## Steps
1. **Make the listing.** On YouGame create a game with `platform: desktop_app`. Its page is `https://yougame.co/g/<id>`; the last part is the game id.
2. **Put the id into the game.** In `scripts/net/online.cfg`:
   ```ini
   [yougame]
   game_id="<id>"
   ```
   This is the only change in the game. An empty id switches YouGame off completely: nothing is sent.
3. **Add the start file** beside the program in the Windows build, `yougame-native.json`:
   ```json
   { "version": 1, "net": "internet" }
   ```
   `"internet"` is needed. With `"yougame"` the app allows no connection between the PCs, and everything would have to go through its text relay (at most 120 messages per second); the game does not support that.
4. **Upload the build** under Manage, Desktop builds, as a **test build**, not as a release. Do not put the ROM or anything made from it into the build.
5. **Try it alone first**: start the test build from the YouGame app, choose Online, YouGame, Create room. You must see your own YouGame name and an invitation link.
6. **Try it with a friend**: send the link. Your friend starts the same test build from the YouGame app and joins with the link. Both press Ready, then you press Start. Under Connection the game shows `direct` or `relay` and the ping.
7. **Publish** only after 6 worked between two homes.

**Before step 5 for the first time:** that is the first contact with the real service. Agents have to ask first.

## Rules that are built in
- Rooms are always private. There is no code in the game that enters a public queue, and a room that turns out to be public is left at once.
- The version is part of every room (`compatibility`). YouGame keeps different versions apart, and the game checks core and game file again before the start.
- Automatic tests use the separate mode `vd-test` and the stand-in, never the service.

## What does not work today
| Wish | Why | Way out |
|---|---|---|
| Starting the game without the YouGame app and still using YouGame rooms | The app holds the account and gives out the tickets. A game outside of it gets none | Use a direct code or invitation. Another way in needs an agreement with YouGame |
| Guests without a YouGame account | Decided by YouGame. The game takes the name it gets, also "Player" | |
| YouGame's TURN relay when two routers allow no direct way | The game reads the STUN servers from the ticket, but speaks no TURN | The own meeting server ([ONLINE.md](ONLINE.md)) passes packets on |
| Public matchmaking and ranked | Left out on purpose. Playing with friends comes first | |

## Not known until the first real test
- Whether the app's sandbox lets UDP packets of the other PC in after the game sent one out.
- The exact words and codes with which the real rooms refuse another version, a full room or an old ticket.
- Whether the ticket has `ice` (STUN servers) for a native build with `"internet"`. If not, set `stun` in `online.cfg`.

## What the game sends to YouGame
| Message | When |
|---|---|
| `hello` | when the player opens a YouGame room for the first time |
| `mpTicket` with players, mode, room code, version | create or join a room |
| room: `state` | ready, the host's settings |
| room: `msg` to the other players | own addresses, the room's key, places |
| room: `ping`, `probe-ack`, `begin`, `leave` | as the SDK does |

The addresses and the key go through YouGame's server. It could read them, as with every service that brings people together.

Files: `scripts/net/providers/provider_yougame.gd` (the rooms), `yougame_bridge.gd` (the app), `scripts/net/tests/` (tests and the stand-in).
