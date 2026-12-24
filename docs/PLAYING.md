# Vanilla Deluxe: how to play

By Seimy and Hero88go.

New Super Mario Bros. DS as a PC program. You need Windows 10 or 11 (64-bit) and **your own ROM of the USA version** (`.nds`, a zip with it is fine). No game files are included. This is a free fan project. It will never be sold.

## Start
1. Unzip the whole folder anywhere, for example to your games folder. Do not start the game from inside the zip.
2. Start `Vanilla Deluxe.exe`. Nothing is installed.
3. Drop your ROM on the window or choose it. Or put it beside the program before you start. This is only needed once.

Windows may say "Windows protected your PC", because this program is not signed. Click "More info", then "Run anyway".

Keep `nsmb_core.exe` and `nsmb_core.windows.x86_64.dll` in the same folder. The game does not start without them.

## Better models from your own Wii U game (optional)
With your own dump of New Super Mario Bros. U, Deluxe graphics use its characters and objects. Without it, Deluxe uses the DS ones.

1. On the first start, or later in Options, Game, choose the folder or the zip of the dump. Any folder of it is fine, also the one above it. No need to unzip.
2. That is all. The game remembers the place, so leave the files there.

It has to be an extracted dump (folders named `code`, `content`, `meta`). Encrypted `.wux`, `.wud` and `.app` files cannot be read. Online, each player sees their own look: it does not matter if only one of you has the files.

## NVIDIA DLSS and DLSS 5 (optional)
There are two downloads. They hold the same game and play together online.

- **VanillaDeluxe-1.0.zip** is for everybody. On an NVIDIA RTX card you can turn on DLSS in Options, Video.
- **VanillaDeluxe-1.0-DLSS5.zip** also has NVIDIA's own DLSS 5 library. It is a bigger download. DLSS 5 is off until you turn it on.

Without an RTX card, take the first one. Everything else works the same.

## Vanilla and Deluxe
**Vanilla** is the original game. **Deluxe** is the same game with three more power-ups: the Ice Flower (freezes enemies), the Propeller Mushroom (press jump again in the air) and the Super Acorn (hold jump to glide, press run in the air for one push up). Each has its own files.

## Two players
- **On one PC:** choose a file, then **Mario & Luigi**. The first controller is Mario, the second one Luigi. With only one controller, the keyboard is Luigi. A keyboard alone is not enough for two.
- **Mario vs. Luigi and minigames on one PC:** Select a Game, **Play Together**, then **Mario Vs. Luigi** or **Minigames**.
- **Online:** Select a Game, **Play Together**, **Online**. Choose the game there: co-op (and the file you want to go on with), Mario vs. Luigi or minigames for up to four players. Then:
  1. One of you takes **Create a Room**, then **Copy**, and sends the copied text to the other one, for example in a chat.
  2. The other one takes **Join a Room** and copies that text. The game takes it.
  3. The other one's game then shows an **answer**. Send it back the same way. The first one copies it, and you are connected.
  4. Both press **Ready**, and the one who made the room starts.

  Both need the same version of the program. Windows may ask about the firewall: allow Vanilla Deluxe. If you cannot connect, the game says what helps. In co-op the progress is kept on the PC of the one who made the room.
- **Pick up and throw your friend:** stand beside each other, press and hold run. Let go to throw. Hold Down while letting go to put your friend down gently. The one who is held gets free with jump.

## Keys
| Key | Does |
|---|---|
| Arrow keys or W A S D | Move, duck, look up |
| Space or Z | B: jump |
| Shift or X | Y: run, throw fireballs |
| C / V | A / X |
| Comma / period | L / R |
| Enter / Backspace | Start / Select |
| Esc | Menu over the game: options, back to the title, quit |
| Q | Use the stored item |
| Tab | Show the other DS screen |
| F8 | Switch between Classic (the start) and Deluxe graphics |
| F1 | Report a bug: type what happened, press Enter |
| F11 or Alt + Enter | Full screen and back |
| Mouse | The stylus |

Xbox, PlayStation, Switch Pro and other controllers work when you plug them in. A GameCube adapter works too, when it has the WinUSB driver (the one Dolphin uses).

On a controller, Select (Back, View, Minus) opens the menu over the game.

## Saving
The game saves by itself when the original game saves. Your files are here, paste this into the Explorer's address bar:

`%APPDATA%\VanillaDeluxe`

A new version of the game uses the same folder, so your progress stays. Delete the folder to start from zero.

## Good to know about version 1.0
- This is the first full version. Programs played it from the first screen to the credits and compared every level with the DS. Nobody has played it from start to finish by hand yet.
- Online was tested between two copies on one PC with made-up delay and loss, not between two homes yet.
- The game starts with Classic graphics. Deluxe is one press of F8 away. On a PC without a graphics card of its own it can still be slow.
- Controllers were tested with simulated devices only.
- The first use of Deluxe graphics takes longer, because the graphics driver prepares everything once.

## When something goes wrong
In the folder above, open `reports`:

| File | What it is |
|---|---|
| `crash-....txt` | Written after a crash. Please send this one |
| `log.txt` | The last session. Useful for all other problems |

Both list the version, Windows, the processor and the graphics card. They hold no names and no folders. Please also write what you did just before, and the version (in the title of the window).

If the game closes at once, or the picture is wrong: update the graphics driver first. If that does not help, make a shortcut to `Vanilla Deluxe.exe` and add ` --rendering-driver opengl3` at the end of its target. This uses the older OpenGL renderer.
