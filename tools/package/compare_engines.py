#!/usr/bin/env python3
"""Runs our whole test set with two engine versions and prints what differs.

Usage: compare_engines.py --with FILE --rom ROM --work FOLDER [--runner COMMAND] [--only PART]
  --with FILE     the other engine, written by:  fetch.py --pin VERSION > FILE
  --rom ROM       your own ROM
  --work FOLDER   scratch folder for downloads, builds and pictures (about 1.5 GB)
  --runner CMD    see try_out.py. Without it the game's window opens on your screen for a few minutes
  --only PART     one of: import, core, menus, play

For both engines: import and export (warnings and errors), the tests of scripts/core and of the menus, and the exported
game itself in 1-1, with Forward+ and with OpenGL: pictures of the same steps in Classic and Deluxe, time per picture,
memory. Exit code 0 means: nothing got worse.

Rule for players' builds: official builds only, of any stage, and only after this command ends with CLEAN.
"""
import argparse
import difflib
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True
import fetch
import package
import try_out

RENDERERS = (("forward", ()), ("opengl", ("--rendering-driver", "opengl3")))
SCENES = {"core": "res://scripts/core/tests/core_tests.tscn", "menus": "res://scenes/ui/tests.tscn"}
SLOWER = 1.15       # time per picture: up to 15 percent is noise on a PC that does other things
SLOWER_MS = 0.25    # and differences below a quarter of a millisecond are, too
ROUNDS = 3          # the engines take turns, the best time of each counts
DIFFERENT = 0.002   # part of the pixels that may differ


def tidy(text):
    """Test output without the parts that change with every run."""
    out = []
    for line in text.splitlines():
        line = re.sub(r"\bat [0-9A-F]{8}\b|speed \d\.\d+|0x[0-9a-f]+|\d+\.\d+ ?m?s\b|\b\d+ (ms|usec|FPS)\b", "#", line.strip())
        line = re.sub(r"Godot Engine v\S+|v?4\.\d+(\.\d+)?[.-](stable|dev|beta|rc)\w*(\.official)?(\.\w+)?", "ENGINE", line)
        line = re.sub(r"user://\S+|\(\S+\.(cpp|h):\d+\)", "#", line)
        if line and not re.match(r"(Vulkan|OpenGL|TextServer|WASAPI|ENGINE)", line):
            out.append(line)
    return out


class Side:
    """Everything about one of the two engines."""

    def __init__(self, o, name, pin):
        self.o, self.name, self.engine = o, name, fetch.Engine(o.work / "downloads", pin)
        self.folder = o.work / f"{name}-{self.engine.version}"
        self.folder.mkdir(parents=True, exist_ok=True)
        self.results = {}

    def run_import(self):
        package.STAGE = self.folder / "stage"
        package.stage(package.STARTS["simple"], "0", "compare")
        preset = package.stage_preset(self.engine.template(), "0")
        exe = self.folder / "game" / package.GAME_EXE
        shutil.rmtree(exe.parent, ignore_errors=True)
        exe.parent.mkdir()
        lines = []
        for args in (("--import",), ("--import",), ("--export-release", preset, exe)):
            code, _, text = package.engine(self.engine.editor(), "--path", package.STAGE, *args)
            lines += [l for l in tidy(text) if re.match(r"(SCRIPT )?(ERROR|WARNING)|Parse", l)] + [f"exit code {code}"]
        for f in package.NATIVE:
            shutil.copyfile(package.WORK / "ext" / f, exe.parent / f)
        self.results["import"] = lines

    def run_tests(self, part):
        """The test scenes, with the editor's own runner, in a copy of the project that still has its tests."""
        project = self.folder / "project"
        for name in ("scenes", "scripts", "data", "core"):
            shutil.rmtree(project / name, ignore_errors=True)
        for name in ("scenes", "scripts", "data"):
            shutil.copytree(package.ROOT / name, project / name, ignore=shutil.ignore_patterns("*.import"))
        shutil.copyfile(package.ROOT / "project.godot", project / "project.godot")
        (project / "core" / "build").mkdir(parents=True)
        (project / "core" / ".gdignore").touch()
        for name in (*package.NATIVE, "fake_core.exe"):
            shutil.copyfile(package.WORK / "ext" / name, project / "core" / "build" / name)
        out = self.folder / "tests"
        out.mkdir(exist_ok=True)
        os.environ.update(VD_ROM=str(self.o.rom), VD_OUT=str(out), FIXTURE=str(self.o.rom))
        editor = self.engine.editor()
        if not (project / ".godot").exists():
            package.engine(editor, "--path", project, "--import")
        package.engine(editor, "--path", project, "--import")
        code, _, text = package.engine(editor, "--path", project, SCENES[part])
        (self.folder / f"{part}.txt").write_text(text, encoding="utf-8")
        self.results[part] = tidy(text) + [f"exit code {code}"]

    def play_again(self, renderer, more):
        """One more round for the times only."""
        t = self.game()
        log, _ = t.run("rom level speed close", more=more)
        for m in re.finditer(r"speed (\w+): ([\d.]+) ms middle", log):
            times = self.results["play " + renderer]["times"]
            times[m[1]] = min(times.get(m[1], 9999.0), float(m[2]))

    def game(self):
        self.o.package, work = self.folder / "game", self.o.work
        self.o.work = self.folder / "play"
        t = try_out.Try(self.o)
        self.o.work = work
        return t

    def play(self, renderer, more):
        t = self.game()
        log, most = t.run("rom exact level look speed close", more=more)
        for f in t.out.glob("*.png"):
            shutil.copyfile(f, self.folder / f"{renderer}-{f.name}")
        report = t.user / "reports" / "log.txt"
        report = report.read_text(encoding="utf-8") if report.exists() else "ERROR: no log"
        numbers = {m[1]: float(m[2]) for m in re.finditer(r"speed (\w+): ([\d.]+) ms middle", log)}
        self.results["play " + renderer] = {
            "log": [l[9:] for l in log.splitlines() if re.search(r"FAILED|NOT shown|classic\d|deluxe\d", l)] or ["no log"],
            "errors": [l[10:] for l in report.splitlines() if re.search(r"ERROR|WARNING|graphics: ", l)],
            "times": numbers, "memory": most.get(package.GAME_EXE, (0, 0))[0]}


def picture_difference(a, b):
    """(part of the pixels that differ clearly, largest difference) or None when the sizes differ."""
    import numpy
    from PIL import Image
    a, b = (numpy.asarray(Image.open(f).convert("RGB")).astype(int) for f in (a, b))
    if a.shape != b.shape:
        return None
    d = abs(a - b).max(axis=2)
    return float((d > 12).mean()), int(d.max())


def compare(old, new):
    worse = []

    def say(bad, text):
        print(("  WORSE  " if bad else "  same   ") + text, flush=True)
        if bad:
            worse.append(text)

    for part in old.results:
        print(part + ":")
        a, b = old.results[part], new.results[part]
        if isinstance(a, list):
            diff = [l for l in difflib.unified_diff(a, b, lineterm="", n=0) if not l.startswith(("---", "+++", "@@"))]
            say(bool(diff), f"{len(b)} lines, {a[-1]}" if not diff else f"{len(diff)} lines differ (- {old.engine.version}, + {new.engine.version})")
            for line in diff[:40]:
                print("         " + line[:200])
            continue
        say(a["log"] != b["log"], "steps and positions")
        for x, y in zip(a["log"], b["log"]):
            if x != y:
                print(f"         - {x[:200]}\n         + {y[:200]}")
        extra = [e for e in b["errors"] if e not in a["errors"]]
        say(any(re.search("ERROR|WARNING", e) for e in extra), "messages" + "".join("\n         + " + e[:200] for e in extra))
        renderer = part.split()[1]
        for f in sorted(old.folder.glob(f"{renderer}-*.png")):
            if (new.folder / f.name).exists():
                d = picture_difference(f, new.folder / f.name)
                say(d is None or d[0] > DIFFERENT, f"{f.stem}: " + ("other size" if d is None else f"{d[0] * 100:.2f}% of the pixels differ, at most by {d[1]}"))
            else:
                say(True, f"{f.stem}: no picture")
        for kind, x in a["times"].items():
            y = b["times"].get(kind, 9999.0)
            say(y > x * SLOWER and y > x + SLOWER_MS, f"time per {kind} picture: {x:.3f} ms, now {y:.3f} ms")
        say(b["memory"] > a["memory"] * SLOWER, f"memory: {a['memory']} MB, now {b['memory']} MB")
    return worse


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--with", dest="other", type=Path, required=True)
    p.add_argument("--rom", type=Path, required=True)
    p.add_argument("--work", type=Path, required=True)
    p.add_argument("--runner", default="")
    p.add_argument("--only", choices=("import", "core", "menus", "play"))
    p.add_argument("--jobs", type=int, default=2)
    o = p.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    o.rom, o.work = o.rom.resolve(), o.work.resolve()
    package.check_tools()
    if not all((package.WORK / "ext" / f).exists() for f in (*package.NATIVE, "fake_core.exe")):
        package.build_native(o.jobs)
    sides = Side(o, "now", fetch.PINNED), Side(o, "other", o.other)
    print(f"now {sides[0].engine.version}, other {sides[1].engine.version}", flush=True)
    for part in ("import", "core", "menus", "play"):
        if o.only and part not in (o.only, "import"):
            continue
        for side in sides:
            print(f"running {part} with {side.engine.version}", flush=True)
            if part == "import":
                side.run_import()
            elif part == "play":
                for renderer, more in RENDERERS:
                    side.play(renderer, more)
            else:
                side.run_tests(part)
        if part == "play":
            for _ in range(ROUNDS - 1):
                for renderer, more in RENDERERS:
                    for side in sides:
                        side.play_again(renderer, more)
    worse = compare(*sides)
    print(f"\nNOT CLEAN: {len(worse)} differences" if worse else "\nCLEAN")
    print(f"pictures and logs: {sides[0].folder} and {sides[1].folder}")
    sys.exit(bool(worse))


if __name__ == "__main__":
    try:
        main()
    except (package.Stop, fetch.Problem) as e:
        sys.exit(f"\nSTOPPED: {e}")
