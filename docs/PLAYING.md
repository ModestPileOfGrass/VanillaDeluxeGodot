# Vanilla Deluxe: how to play

New Super Mario Bros. DS as a PC program. You need Windows 10 or 11 (64-bit) and **your own ROM of the USA version** (`.nds`). No game files are included. This is a free fan project. It will never be sold.

## Start
1. Unzip the whole folder anywhere, for example to your games folder. Do not start the game from inside the zip.
2. Start `Vanilla Deluxe.exe`. Nothing is installed.
3. Drop your ROM on the window or choose it. Or put it beside the program before you start. This is only needed once.

Windows may say "Windows protected your PC", because this program is not signed. Click "More info", then "Run anyway".

Keep `nsmb_core.exe` and `nsmb_core.windows.x86_64.dll` in the same folder. The game does not start without them.

## Keys
| Key | Does |
|---|---|
| Arrow keys or W A S D | Move, duck, look up |
| Space or Z | B: jump |
| Shift or X | Y: run, throw fireballs |
| C / V | A / X |
| Comma / period | L / R |
| Enter / Backspace | Start / Select |
| Q | Use the stored item |
| Tab | Show the other DS screen |
| F8 | Switch between Classic and Deluxe graphics (Deluxe is not finished) |
| F11 or Alt + Enter | Full screen and back |
| Mouse | The stylus |

Xbox, PlayStation, Switch Pro and other controllers work when you plug them in. A GameCube adapter works too, when it has the WinUSB driver (the one Dolphin uses).

## Saving
The game saves by itself when the original game saves. Your files are here, paste this into the Explorer's address bar:

`%APPDATA%\VanillaDeluxe`

A new version of the game uses the same folder, so your progress stays. Delete the folder to start from zero.

## When something goes wrong
In the folder above, open `reports`:

| File | What it is |
|---|---|
| `crash-....txt` | Written after a crash. Please send this one |
| `log.txt` | The last session. Useful for all other problems |

Both list the version, Windows, the processor and the graphics card. They hold no names and no folders. Please also write what you did just before, and the version (in the title of the window).

If the game closes at once, or the picture is wrong: update the graphics driver first. If that does not help, make a shortcut to `Vanilla Deluxe.exe` and add ` --rendering-driver opengl3` at the end of its target. This uses the older OpenGL renderer.
