# Response time

How a press gets on the screen, what each part costs, and how it was measured. The code: `core/platform/state.h` (save and
restore), `core/platform/ahead.h` (which step runs when), `core/ext/link_show.h` (what a drawn frame picks up),
`core/input/fast_input.h` (controllers), `scripts/core/step/` (engine side).

## The idea: run-ahead with real steps

- The game takes 60 steps per second, as on the DS. Physics, random numbers, saves and sound come only from these steps.
- The DS shows a step one step late: step N calculates, step N + 1 puts it on the screen. Measured in 13 situations (standing,
  walking, in the air). In 11 of them the game reacts in the same step that reads the button and the picture changes one step
  later. The other two: the ground pound waits 4 more steps on purpose, and pausing already changes the picture in the same step.
- So while the clock is between step N and N + 1, the core has already calculated N + 1 and N + 2 with the buttons that are held
  right now. The screen shows the motion from the state after N to the state after N + 1: the real next position, with landings,
  walls and turns, not a guess.
- When a button changes in between, the core goes back to the saved state after step N, runs the steps again with the new
  button, and the next drawn frame shows the result. Objects that moved by that glide to their new place within two drawn frames.
- When the time of step N + 1 comes and the buttons were right, the preview simply becomes the real step. Nothing runs twice.

Blending the last two pictures, the usual way to more than 60 pictures per second, is always one step late instead.

| Option (`CoreOptions.run_ahead`) | What you see | Cost |
|---|---|---|
| 0 Smooth | blend of the last two pictures | one step (17 ms) later than now |
| 1 As on the DS | the timing of the console, with motion in between | the game's own step of delay |
| **2 Run-ahead (default)** | the state the game has right now | none that can be seen: a press corrects at most the running step |
| 3 Run-ahead + 1 | the state one step in the future, to make up for a slow screen | a press also corrects motion that was shown already, up to one step (3 to 8 DS pixels when jumping). This can be seen |

## Numbers

Time from a press to the first drawn frame that shows it, `core/tests/latency_test.cpp`: 40 presses at random moments, the button
is read 1000 times per second, the time the core needs is the real time on this PC (i9-9900K, busy with other work). Seen =
Mario is at least 1/4 DS pixel away from where he would be without the press. Median in milliseconds. Drawing, driver and monitor
come on top and are the same for all rows.

| Jump while standing | 60 fps | 144 fps | 240 fps | 1000 fps |
|---|---|---|---|---|
| Timing of the DS | 37.1 | 30.7 | 29.5 | 27.4 |
| Blend of two pictures | 37.6 | 30.7 | 30.0 | 28.7 |
| **Run-ahead** | **9.6** | **5.5** | **4.4** | **2.1** |
| Run-ahead + 1 | 9.9 | 6.4 | 4.5 | 2.5 |

| At 240 fps | Jump while walking | Let go of A in the air | Turn while walking |
|---|---|---|---|
| Timing of the DS | 29.5 | 29.5 | 62.8 |
| Blend of two pictures | 30.0 | 42.6 | 71.7 |
| **Run-ahead** | **4.0** | **10.3** | **38.4** |

Turning has a high number in every row because Mario first slows down: 1/4 pixel of difference takes the game that long. These rows
include making the 3D draw list. A step takes about 0.45 ms, a press is in the finished picture after about 1.8 ms of work.

At 60 fps half a frame of waiting for the next frame is left, that is why a higher frame rate still helps.

The whole program in real time: engine with real drawing on an RTX 5070, 1920x1080, on a hidden desktop, Reflex pacing on, core process,
presses as adapter reports from a thread, 27 to 30 changes per number. From the press to the end of the present call, in the first
frame whose picture shows it. Median in milliseconds. Not included: controller, wait for the screen, screen.

| Drawn per second | 60 | 144 | 240 | no limit | V-Sync, 199 Hz |
|---|---|---|---|---|---|
| Classic, 0 Smooth | 30.0 | 31.6 | 30.8 | 27.3 | 31.4 |
| Classic, 1 As on the DS | 18.1 | 15.8 | 11.2 | 9.1 | 14.4 |
| **Classic, 2 Run-ahead** | **9.2** | **6.0** | **4.6** | **3.2** | **4.8** |
| Deluxe, 0 Smooth | 39.9 | 32.8 | 30.6 | 28.1 | 31.5 |
| Deluxe, 1 As on the DS | 25.5 | 15.7 | 11.1 | 10.8 | 12.2 |
| **Deluxe, 2 Run-ahead** | **10.8** | **7.3** | **6.6** | **6.1** | **6.8** |

Deluxe reached about 200 pictures per second here, also in the columns 240 and no limit (other programs were using the processor).

Option 1 is faster here than "timing of the DS" above because the motion towards the new state begins at once here, and is complete
where the DS shows it. Classic shows whole pictures without motion in between.

## The whole chain

| Part | Time | Notes |
|---|---|---|
| Controller | 1 to 8 ms | GameCube adapter 1 ms (1000 reports per second) with a fast one, 8 ms with Nintendo's own. Xbox pads 4 to 8 ms by cable |
| Reading | under 1 ms | `core/input/fast_input.cpp`, own thread. Adapter: every report when it arrives, 4 reads always waiting. Xbox pads and keyboard: once per millisecond. PlayStation, Switch and others: once per drawn frame, by the engine |
| Hand-over to the core | about 0.01 ms | shared memory and an event |
| Going back and running again | 1 to 3 ms | save and load together well below 0.3 ms, the rest is two steps of the game |
| Waiting for the next drawn frame | half a frame | 8 ms at 60, 2 ms at 240 fps |
| Drawing | one frame of CPU and GPU time | the picture is chosen after all waiting, as late as possible |
| Queue in engine and driver | 0 to 2 frames | see below |
| Monitor | scan-out: half a refresh in the middle of the screen, plus the pixels | 8 ms at 60 Hz, 2.5 ms at 200 Hz |

### Queue, V-Sync, variable refresh
- V-Sync at a fixed rate makes finished frames wait. The engine keeps up to 2 frames in work (`rendering/rendering_device/vsync/
  frame_queue_size`, 3 pictures in the swap chain): up to 2 refreshes of delay when the graphics card is faster than the screen.
- With a variable refresh rate (G-Sync, FreeSync) and a frame limit a little below the refresh rate no frame ever waits. The usual
  rule: refresh - refresh^2 / 3600, for example 138 at 144 Hz, 188 at 200 Hz, 224 at 240 Hz.
- No V-Sync and no limit has the least delay on a screen without variable refresh, with tearing.
- Which moment a frame shows: without V-Sync the moment its drawing starts. With V-Sync `CoreFrameClock` goes on by exactly one
  refresh per frame, because starts of frames are uneven but the screen is not.

### Who paces the frames (NVIDIA Reflex and others, `scripts/core/gfx/low_delay.gd`)
Only one side may wait. Agreed rule:
- `LowDelay.is_pacing()` true: LowDelay does all the waiting. `Engine.max_fps` is 0, the limit is `LowDelay.limit`, `late_input` is off.
- `LowDelay.pace = false`: our side paces with `Engine.max_fps`, LowDelay only sends markers and measures. This is the switch.
- The core process sleeps by itself between steps. That never paces the drawn frames.

Order in one drawn frame (`CorePlayer._draw_ahead`):
1. the only waiting place: LowDelay's sleep, or the engine's frame limit
2. `LowDelay.note_input()`
3. `CoreRunAhead.frame()` -> `NsmbCore.moment()`: takes the newest finished picture. Nobody waits for the core here. **This is the moment
   where input counts for the frame.** Presses do not have to be read here, the controller thread sent them long before
4. draw and present

`AheadPicture.input_time` is the time (QueryPerformanceCounter) of the newest press inside a picture, `CoreRunAhead.press_ms` its age in
the first frame that shows it. Press to screen = `press_ms` + from there to the present + the monitor.

### Sound
- Sound comes only from steps that are due. A step's sound is ready before its time, because the step ran as a preview, so it is handed
  over at once.
- The engine's mixer needs a buffer: 45 ms at first (`CoreAudio.TARGET`) plus the driver. That is by far the largest part. Windows gives the
  default device here pieces of 10 ms in shared mode and 3 ms in exclusive mode (IAudioClient3, asked without playing anything).
  The largest gain left would be an own output thread (WASAPI, event driven, pieces of 10 ms or less) in the core process: about
  25 to 30 ms less. Not done.
- Starting a jump sound early, inside the running step: possible, but not clean. The sound driver starts notes at its own ticks (192
  per second) and the music goes on in the same mix. The new mix would have to replace a running one in the middle: either the
  first milliseconds of the jump sound are missing or the music jumps. Rejected.

## Save and restore
`state_save()` and `state_load()` work on everything the game can see: variables of all overlays, heaps, video memory, registers, sound, 3D
unit, save chip, thread stacks. 3000 memory pages (12 MB), about 30 of them change per step. Pages that rest are write protected; the
first write is caught and the page is compared from then on. Finished polygon lists are kept, not copied.

| On the busy PC, microseconds | best 10 % | median | average |
|---|---|---|---|
| Save | 25 | 50 | 90 to 180 |
| Load | 16 to 25 | 40 to 45 | 100 to 180 |
| `state_checksum()` | 1 | 2 | 3 |
| `state_export()`, `state_import()` (1.6 to 2.7 MB) | 2400 | 4000 | 5500 |

The averages contain the moments when Windows gave the processor to another program. The game's reset of the console on the way to
the minigames and back empties the history (`state_restart()`): nothing from before it can be loaded.

## Proofs
Run from the repository with the ROM; the recordings and references come from the oracle tool (`core/tests/README-ORACLE.md`).
- `state_test ROM --input ... --compare ...`: before every step save, 0 to 10 random steps with random buttons, load; the trace must still
  equal the original. `--verify 1` compares all memory after every load, `--again 9` runs steps twice, `--exchange 50` sends the game
  through bytes (`state_export`) and back.
- `ahead_test ROM --input ... --compare ... --rate 240`: the scheduler with presses at random moments. Compares the steps that became real
  with the original, all memory with a plain run (`--same-as`), the sound sample by sample, and every shown position with the line
  between its two real steps.
- `latency_test ROM RECORDING --study --response`: the numbers above.

| Recording | Real steps | Runs | Corrections | Trace | Memory | Sound | Shown places on the line at 240 fps |
|---|---|---|---|---|---|---|---|
| 1-1 to the goal | 5428 | 13666 | 2912 | 0 differences | 339 of 339 equal | equal | 99.73 %, most 3.0 px off |
| 1-1 giant Mario | 4436 | 11183 | 2385 | 0 differences | 277 of 277 equal | equal | 99.66 %, most 3.5 px off |
| 1-1 pipe and bonus room | 4829 | 12140 | 2585 | 0 differences | 301 of 301 equal | equal | 99.62 %, most 1.9 px off |
| 1-1 enemies | 5618 | 14156 | 3015 | 0 differences | 351 of 351 equal | equal | 99.79 %, most 2.3 px off |
| Title into a minigame (console reset) | 1468 | 3562 | 736 | no reference | 91 of 91 equal | equal | not checked |

The places off the line come from corrections after a press. A partner whose buttons arrive 7 or 15 steps late: 0 differences to the
original in the final steps (1-1 to the goal, 1-1 enemies), and equal memory through a console reset with 9 steps. What is on the screen until the late buttons
arrive is a guess: with 7 steps 2.3 % of the places were off the line, up to 35 pixels.
Random bytes below all stack pointers before every step (`--poison`) change nothing. After every load all 12 MB were equal (4436 checks
in one recording, with 880 more loads in between).

## How a partner far away is drawn
`core/platform/partner_view.h`, display only. The game guesses a partner's buttons until they arrive, so the newest steps can still
change. Drawing the newest guess shows every correction: at 160 ms ping a jump is seen 80 ms late and pops up by 20 pixels or more.

1. **By distance.** Above 128 DS pixels from the own character a thing is drawn from confirmed steps only (about 110 ms in the past at
   160 ms ping): nothing is ever corrected there. Below 56 pixels it is drawn in the present, like the own character: what you see
   is what you hit. In between the delay changes slowly, a thing runs at most 25 % faster or slower for that.
2. **Catching up.** When a correction changes something that is drawn, the thing goes back to where its new way begins and catches up
   in about 120 ms: a late jump starts on the ground, with the right pose. Sideways the motion goes on without a break.
3. **Holding back.** A thing that the guess took away or made, close to a partner, stays (or stays away) until that step is confirmed.
   Counters and damage too, when a partner is near enough to have a part in it.
4. The own character always shows the present. A bump by the partner glides instead of jumping.

Measured with `core/tests/partner_test.cpp`: recorded two-player matches replayed through the scheduler, the partner's buttons late
by half the ping plus 5 ms jitter, 144 pictures per second, against what really happened. "Wild" = the online test's match (60 s, players mostly
apart). "Hunt" = two players who chase each other (90 s, 37 % of the time within 64 pixels, seen by player 2).

| | Ping | Moves faster than real, per minute | Biggest, pixels per picture | Wrong results per minute | Partner's picture behind | Gap at a hit wrong by |
|---|---|---|---|---|---|---|
| Wild, newest guess | 80 | 46 | 15.6 | 0 | 0 ms | 1.7 px |
| Wild, partner view | 80 | **3** | **2.2** | 0 | 72 ms | 1.6 px |
| Wild, newest guess | 160 | 73 | 28.3 | 2 | 0 ms | 1.7 px |
| Wild, partner view | 160 | **2** | **3.6** | **0** | 111 ms | 1.5 px |
| Wild, newest guess | 220 | 85 | 44.2 | 4 | 0 ms | 9.7 px |
| Wild, partner view | 220 | **1** | **3.2** | **0** | 141 ms | 5.9 px |
| Hunt, newest guess | 80 | 45 | 17.0 | 0 | 0 ms | median 0.4, 95 % 2.0 px |
| Hunt, partner view | 80 | 52 | **2.1** | 0 | 37 ms | median 0.4, 95 % 2.8 px |
| Hunt, newest guess | 160 | 92 | 32.3 | 0.7 | 0 ms | median 0.4, 95 % 2.0 px |
| Hunt, partner view | 160 | **31** | **2.0** | **0** | 59 ms | median 0.3, 95 % 3.8 px |
| Hunt, newest guess | 220 | 121 | 45.0 | 2 | 0 ms | median 0.3, 95 % 2.0 px |
| Hunt, partner view | 220 | **45** | **2.4** | **0.7** | 78 ms | median 0.4, 95 % 13.2 px |

"Moves faster than real" counts pictures with more than 1 pixel beyond the real speed. With the partner view these are catch-ups of 2 to 4 pixels,
with the newest guess pops of 15 to 45.

Two real programs against each other (core process, network code, shared memory, `core/ext/tests/test_online.cpp`), simulated line with 75 ms one way,
5 ms jitter, 2 % loss, 60 s of the wild match: the biggest move beyond the real speed was 22 and 31 pixels with the newest guess, 4 and 5 with the
partner view (players 1 and 2). The PC was fully busy: the game itself stood still about 70 times per minute there, that is to be repeated on a quiet one.

How it reaches the screen: the core writes every run of every step into `LinkMemory.past` (`core/ext/host/host_partner.cpp`), `link_partner()`
works out the places for each drawn frame, `CoreRunAhead.partner` gives them to the scene: `move` per object id, `step` for the pose.

What did not help, or has a price:
- Fading the offset in 35 ms (the old way): the biggest move falls to 4 to 8 pixels, but fast moves happen 2 to 4 times as often.
- Drawing the partner in the past everywhere: no correction at all, but the gap at a hit is wrong by 13 pixels in the middle and up to
  31, he would be stomped where he is not. Rejected.
- In a close fight at 220 ms one hit in twenty shows a gap that is up to 13 pixels wrong while a catch-up runs. The newest guess is better there.
- A longer catch-up (200 ms) is smoother still, but makes such hits worse. 120 ms is the compromise.
- Holding back alone makes no difference where the partner is drawn in the past anyway. It does when he is close: 5 wrong results per minute became 0.
- The view never puts the partner into solid ground more often than the game itself does (176 against 180 pictures, all platforms one can jump through).

Not done yet: sounds that depend on a partner. They still come from the guess when their step is due. They need a second mix in the sound driver.

## For online play
The same scheduler takes a partner's buttons at any moment (`ahead_partner`), also in the middle of a step's time, goes back up to 24
steps and runs again. `ahead_next_stamp()` gives every local change once, with the step it counts for and the time it was read; it is
never moved to another step. `state_checksum()` compares two PCs, `state_export()` and `state_import()` repair or join.

## Needs the owner's hands and monitor
- The feel: options 1, 2 and 3 on the real screen with the real controller, jumping, turning, wall jumps, at the usual frame rate.
- Tearing, V-Sync and G-Sync on the 200 Hz screen, and a measurement from the button to the light of the screen.
- Whether the short glide after a press (two drawn frames) is really invisible.
