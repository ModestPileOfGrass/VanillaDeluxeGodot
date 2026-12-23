# Seimy: start here

Read this, then `docs/PLAN.md`. `docs/STATUS.md` always has the latest progress.

## What changed
A complete decompilation of the DS game exists, and we have permission to use it. The plan is to run the original game code inside Godot, so physics, enemies, bosses and all 8 worlds come from the real code.

## Please stop
- Adjusting Mario or enemy physics to match recordings.
- Adding enemies, platforms or bosses by hand for worlds 2 to 8.

The core is meant to replace that work. Everything you built for reading the ROM, drawing, sound, menus and saves stays.

## Work on this instead
Open issues marked `seimy`, in this order. Each one says which files to touch and how to know it is done.
1. One-screen widescreen HUD
2. Vanilla / Deluxe choice
3. Menus that work with only the DS ROM
4. Texture animations (`.nsbta`)
5. Particles
6. Widescreen visual bugs

None of these depend on the core, so you do not have to wait for me.

## Set up
1. `git pull` on `avances-limpio`.
2. Use **Godot 4.8 stable**. Get the normal version for editing. The 32-bit version (`win32`) is needed once the core lands.
3. Open the project once so Godot rebuilds its cache.

## Working together
- Comment on an issue before starting it, so we never do the same thing twice.
- One branch per issue, small pull requests into `avances-limpio`.
- `core/` is mine, `scripts/port/` is yours. If you need something from the other side, open an issue.
- To pick up my work, use branch `core-source-port`. I push it after every step that works.

## Message for your agent
> Read `docs/SEIMY_START_HERE.md`, `docs/PLAN.md`, `docs/STATUS.md` and `docs/CORE_INTERFACE.md`. Do not tune physics and do not add enemies by hand. Take the first open issue marked `seimy` that nobody has claimed, comment on it, and work on it in its own branch. Follow the "done when" list in the issue. Never commit anything taken from a ROM or another game. Open a small pull request into `avances-limpio`.
