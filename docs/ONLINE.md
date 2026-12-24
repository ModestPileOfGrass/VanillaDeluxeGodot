# Online play

Two to four PCs run the same game and send each other only the buttons. State: works between programs on one PC, also over a simulated bad connection. Mario vs. Luigi can be started from the menu: Play a Friend. **Not yet tried between two homes.**

## The method
Rollback, peer to peer, over a small encrypted UDP protocol of our own.

1. **Your own character has no input delay.** Your buttons count for the next step, as offline.
2. **Early inputs.** The controller is read about 1000 times per second. The first change of a button after a step decides what it is in the next step. That is final, so it is sent at once, together with the number of that step, and it is never taken back (`latch.h`).
3. **Guess and correct.** A partner's missing buttons are taken to be the same as before. When something else arrives, the game goes back to that step and runs again up to now, in the middle of a step if needed.
4. **One scheduler.** Preview of your own buttons, guesses and corrections are all done by `core/platform/ahead.h`. `net_ahead.cpp` feeds it.
5. **Every packet carries everything the other side may still miss**: all buttons it has not confirmed, checksums, the newest early input. A lost packet costs nothing once the next one arrives. Above 1 % loss everything is sent twice, half a step apart.
6. **One clock.** Every packet has a time stamp in both directions. The PCs agree on the time of each step and correct small differences by at most 1 % speed. After a pause a PC goes on where the others are.
7. **Nobody runs too far ahead.** If a partner's buttons are missing for too long (6 to 15 steps, chosen from the measured ping), the game waits with a clear message and goes on by itself. When nothing comes for 30 seconds, the game ends for both with a clear message. In co-op the host's file keeps what was saved last.
8. **Checksums of every step.** At a difference both PCs log the first value that differs, go back to the last equal step and run the same buttons again. If that fails, the game is rebuilt from the start with all buttons. Memory of another PC is never loaded: that would let it take over this one.

### Compared with others
| | This | GGPO, Slippi |
|---|---|---|
| Input delay | 0 | fixed or chosen, Slippi usually 2 steps |
| Buttons are sent | when they change | with the next step |
| A correction starts | when the button arrives | at the next step |
| Clock | time stamps, fractions of a step | whole steps, or every 30 steps |
| Checksums | every step, with repair | the match ends, or goes on different |
| 3 and 4 players | a player passes on what another one cannot send directly | everybody needs a way to everybody |

QUIC was considered. It brings encryption and changing addresses, which the protocol here has in a few hundred lines, but it does not open a way through two routers, and its repeated sending is not wanted for buttons. Learning how long a player holds buttons was built and measured: 5 % fewer wrong steps, but not fewer corrections, so it was removed.

## Measured
Mario vs. Luigi, two copies of the real game on one PC, 160 ms ping, 10 ms jitter, 2 % loss, 60 seconds, a script that presses like a person. "0 ms" is the same without the simulated connection. The display is calculated from the logs, not measured on a screen.

| Player 1's view | 160 ms ping | 0 ms |
|---|---|---|
| Own press to picture, 60 / 144 / 240 Hz (median) | 9.9 / 5.2 / 4.3 ms | 8.5 / 5.0 / 3.4 ms |
| Partner's press to right picture, 60 / 144 / 240 Hz (median) | 93.7 / 87.9 / 86.9 ms | 11.1 / 6.2 / 4.8 ms |
| The same, 95 of 100 below, 144 Hz | 94.1 ms | 9.5 ms |
| Times the game went back, per minute | 398, 5.4 steps on average, at most 9 | 383, 3.0 steps on average (most are previews of own buttons) |
| Visible corrections of the partner, 144 Hz, per minute | 143, median 5.3 pixels, at most 27 | 39, at most 4 |
| Visible corrections of the own character by the partner, 144 Hz, per minute | 5, at most 4 pixels | 0 |
| Work per displayed frame, 144 Hz (6.9 ms), median and 95 of 100 below | 0.3 and 2.6 ms | 0.1 and 1.9 ms |
| Waits, differences between the PCs | 0, 0 | 0, 0 |
| Complete final states, 2.6 MB | equal in every byte | equal in every byte |

The way of the packets takes 80 ms on average, so about 8 ms are added at 144 Hz, most of it the wait for the next displayed frame. In simulated time, without the display and the load of a PC, the partner's button is in the other game after 79 ms on average. Without early inputs it takes 91 ms.

Harder cases, all with equal games at the end:

| Case | Result |
|---|---|
| 275 ms ping, 15 ms jitter, 20 % measured loss with bursts, breaks of 0.4 s | goes on by itself, 6 short waits in 40 s |
| Four PCs, 100 ms ping, wild buttons | no waits |
| Four PCs, two of them without a way to each other (small test game) | no waits, the others pass it on |
| 500 ms ping, 20 % loss (small test game) | 2 to 3 waits in a minute |
| One PC stands still for 6 s (small test game) | goes on, clocks level again within 3 s |

### 48 connections
Mario vs. Luigi, two real cores, 30 seconds each: every ping with 0, 2, 5 and 10 % loss and with 10 and 30 ms jitter, 2 % doubled and 3 % overtaken packets. **All 48 passed**: equal checksums at every step and equal complete states at the end. The PC was busy with other work, so the times are a little too high.

| Ping | Passed | Steps back | Own press, 144 Hz | Partner's press, 144 Hz |
|---|---|---|---|---|
| 0 ms | 8 of 8 | 3.2 | 5.7 ms | 17.9 ms |
| 40 ms | 8 of 8 | 3.5 | 6.1 ms | 26.5 ms |
| 80 ms | 8 of 8 | 4.1 | 5.6 ms | 46.7 ms |
| 120 ms | 8 of 8 | 4.7 | 6.2 ms | 68.5 ms |
| 160 ms | 8 of 8 | 5.4 | 5.7 ms | 89.1 ms |
| 220 ms | 8 of 8 | 6.3 | 6.3 ms | 121.2 ms |

Early inputs at 160 ms, measured one after the other: the partner's press is right on the other screen after 89 ms with them and 101 ms without, and 112 corrections per minute are visible instead of 207.

### Which routers can connect
Made-up routers in simulated time, core/net/tests/net_test.cpp: 0 to 5 % loss, 40 to 250 ms ping, 200 tries for each pair, answer after 12 seconds. Number connected, and seconds from the answer until connected (half of them, 95 of 100).

| Host down, friend across | easy (any of 4 kinds) | difficult, ports go up by 1 or 2 | difficult, any port of a block of 2048 | difficult, any port |
|---|---|---|---|---|
| open or full cone | all, 0.3 / 0.4 | all, 0.3 / 0.4 | all, 0.3 / 0.4 | all, 0.3 / 0.4 |
| restricted | all, 0.4 / 0.6 | all, 0.5 / 0.6 | all, 0.5 / 0.6 | all, 0.5 / 0.8 |
| port restricted (most homes) | all, 0.4 / 0.6 | all, 0.6 / 0.7 | all, 0.5 / 0.7 | all, 0.9 / 1.9 |
| difficult, ports go up by 1 or 2 | all, 0.5 / 0.6 | all, 0.8 / 1.1 | **no** | **no** |
| difficult, any port of a block | all, 0.5 / 0.7 | **no** | **no** | **no** |
| difficult, any port | all, 0.6 / 0.7 | **no** | **no** | **no** |

"Difficult" = the router uses another door for every friend (symmetric). Where the table says no, one of these on **one** side makes it work: UPnP, PCP or NAT-PMP, one port forwarded by hand (every pair, 2560 of 2560 tries), or IPv6 on both sides. Without the answer only a host whose router lets everybody in can be reached.

## What players will still notice at 160 ms
- The partner's jump starts about a tenth of a second late. The display lets it start on the ground and catch up (`partner_view.h`).
- When both reach for the same thing (a star, a stomp), a guess can show it wrong for a moment, a few times per minute. `core/platform/partner_view.h` holds such results back until they are certain.
- A sound that belongs to a wrong guess can stop early, and one that starts late lacks its beginning.

## Playing with a friend
1. Host: Play Together, Online, Create a Room, then Copy. Send the invitation: one word that begins with `VD`, about 30 letters, up to 60 with IPv6 and a VPN.
2. Friend: Join a Room, then copy the invitation in the chat. The game asks once whether it may take the text from the clipboard. It looks only while this page waits, and leaves everything alone that is not an invitation. The answer is copied at once: send it back.
3. Host: copy the answer in the chat. Both are in the room.
4. Both press Ready, the host presses Start.

The menu over the game does not stop a match. Mario vs. Luigi starts with an empty save memory and never touches the player's save file. In co-op the host's file goes on.

## Playing (minigames)
Play Together, Online, Game: Minigames. As above, for 2 to 4 players: with invitations as text every friend needs his own (Copy gives the next one). When one leaves, the match ends for all, as on the DS.

**Several players at one PC:** left and right in the room, or the arrows below "Players on This PC", add and remove players of this PC, up to three. Every split of four works: 2 + 1, 2 + 2, 3 + 1, 2 + 1 + 1. The cards show who has which number and, for the own PC, whose controller it is. The first controller belongs to the first player of the PC, and so on; who has none takes the keyboard and the mouse. A choice on the page Controls, Players counts first. Everybody has both screens and a pointer in his own colour.
- Four players at most: a fifth one is refused, and a friend who comes into a full room is told so.
- Leaving frees all seats of that PC.
- When a controller is pulled out, the match goes on, also for the others at that PC. It has its old place when it is back; until then the keyboard or a new controller takes over.
- Mario vs. Luigi and the campaign stay at one player per PC.

## Getting connected
The PCs talk only to each other. There is no server of ours, no account and nothing in between.

| Step | What it does |
|---|---|
| Own address | Two public STUN servers say how the PC looks from outside, only when somebody opens a room or tests the connection. Two answers also show what kind of router it is, three more questions whether its ports go up in steps |
| Own router | PCP, NAT-PMP and UPnP are asked to let the game in, also a second router behind the first. PCP opens the firewall for IPv6, too. Renewed while the game is open, taken back at the end |
| Two texts | Invitation and answer carry the addresses, the kind of router, and the secret of the room (80 bits). The answer is needed because most routers let nobody in whom their own PC has not called first |
| Knocking | Both PCs send to all addresses of the other one at the same time: home network, IPv6, internet, and the game's own port 47653 in case it was forwarded by hand |
| Many ports | One difficult router: its PC opens 256 sockets, the other one tries 300 ports per second, after 10 seconds 64 per second. Two difficult ones whose ports go up in steps: both calculate the next ports (`ports.cpp`) |
| Ways out | No connection after 20 to 45 seconds: the game says which router is the difficult one and what helps, with the port and the address for forwarding |

**When it breaks in the middle of a game:** a break of up to 30 seconds is waited for. A router that is started again and then uses another port is found again in 4 to 8 seconds (made-up routers, an event every five minutes for hours). It cannot be found again when that router gives out random ports and the friend's router is a difficult one, or when the provider also gives a new address and the friend's router lets only known addresses in: then the game ends with a message, and a new invitation is needed.

The fastest way is used, the others stay ready in case it breaks. Everything is set in `scripts/net/online.cfg`.

**Windows' firewall** asks once about "Vanilla Deluxe" (`nsmb_core.exe`). Who refuses can still play when both texts were exchanged: Windows lets the answers to own packets in. This follows from how the firewall is documented, it was not tried here. Only a forwarded port or an invitation without an answer needs the permission.

First test between two homes: [FIRST_ONLINE_TEST.md](FIRST_ONLINE_TEST.md).

## Security and privacy
- All packets are encrypted and authenticated with a fresh key per connection (X25519, XChaCha20-Poly1305). Changed, invented and repeated packets are refused. The key comes from the secret in the invitation, which is never sent over the connection.
- **A direct connection shows the players' IP addresses to each other.**
- Everybody needs the same game file and the same core program. This is checked before the start, and the message says what differs.

## For programmers
| File in `core/net` | |
|---|---|
| `session` | the protocol, the clock, start, checksums, leaving |
| `latch.h`, `net_ahead`, `timeline` | early inputs; the scheduler of the real game; the scheduler of the tests |
| `hub`, `udp`, `secure` | ways to the others, sockets, encryption |
| `ports` | difficult routers |
| `card` | the two texts |
| `upnp` | PCP, NAT-PMP and UPnP |
| `room` | rooms without a service |
| `net_api` | commands as text for the core process |
| Several players at one PC | the session, the hub and the packets know only PCs. An `Input` holds the buttons of all players of its PC, `net_ahead` gives each his own (`GameHooks::seats`). `Room` gives the seats: a PC says how many it wants, the host how many it has. With one player per PC every game packet is byte for byte the same as before |
| `net_host` | the same inside the game's process: `LINK_NET` in `core/ext/link.h`, status in `net_status` |

Tests without the game: `python core/net/build.py`, then `core/build/net/net_test`. With the game: `core/net/tests/net_pair.py`, then `net_report.py`. `net_state_diff.py` names every variable that differs between two final states. Providers: `scripts/net/tests/net_tests.gd`. The whole program from the menu to the result: `scripts/net/tests/net_program.tscn`, started twice.

Two whole programs behind made-up routers: `core/net/tests/net_lab.cpp`. Home with PCP, NAT-PMP, UPnP and two routers: `core/net/tests/fake_home.py`.

A new service is one script that extends `scripts/net/net_provider.gd`.

Not built: replays and spectators (the complete buttons of a game are already kept in `Session::log`), joining a running game.
