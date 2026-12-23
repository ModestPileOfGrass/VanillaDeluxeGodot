#!/usr/bin/env python3
"""The player's save must survive a start of the game.

Usage: save_test.py ROM [core_test.exe]     (default: core/build/core_test.exe)

Makes a save chip with two used files, starts the game with it in four ways, and compares all 8 KB afterwards. Nothing in
these runs saves, so no byte may change. The game must also really have read the file: its lives, coins and score.
Ends with 1 if anything is wrong.
"""
import json
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

NAME = b"Mario2d\0"
HALF = 0x1000
PRIORITY = 0x4000 | 0x08000000  # below normal, no console window
FILES = {0: dict(lives=42, coins=37, score=123450, world=0), 1: dict(lives=7, coins=5, score=900, world=0)}


def block(data):
    s = sum(NAME)
    for b in data:
        s = ((s << 1 | s >> 15) & 0xffff) ^ b
    return struct.pack("<H", s & 0xffff) + NAME + bytes(data)


def used_chip():
    chip = bytearray(b"\xff" * (2 * HALF))

    def put(unit, data):
        b = block(data)
        for half in (0, HALF):
            chip[half + unit * 0x80:half + unit * 0x80 + len(b)] = b

    records = bytearray(244)
    struct.pack_into("<II", records, 0, 0x30303039, 0x80000000)
    put(0, records)
    for i in range(3):
        d = bytearray(584)
        struct.pack_into("<IIII", d, 0, 0x30303037, 0, 0, 5)
        for w in range(8):
            d[0x70 + w * 25] = d[0x138 + w * 30] = 0xd0
        if i in FILES:
            f = FILES[i]
            struct.pack_into("<IIIII", d, 4, 1, 0, f["lives"], f["coins"], f["score"])
        put(i * 5 + 2, d)
    put(17, struct.pack("<IIIII", 0x30303033, 1, 0, 1, 0))
    return bytes(chip)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    exe = Path(sys.argv[2]) if len(sys.argv) > 2 else Path(__file__).resolve().parents[1] / "build" / "core_test.exe"
    chip, bad = used_chip(), 0
    menu = "300 305 A\n430 435 A\n"             # title, Mario Game, file 1
    second = "300 305 A\n400 402 DOWN\n430 435 A\n"
    runs = [  # name, buttons, options, turns, file that must be loaded
        ("start and wait at the title", "", ["--no-align"], 900, None),
        ("file 1 through the menus", menu, ["--no-align"], 1100, 0),
        ("file 2 through the menus", second, ["--no-align"], 1100, 1),
        ("file 1 with core_start", "", ["--map", "0", "0", "0"], 2400, 0),
        ("file 2 with core_start, Luigi", "", ["--map", "1", "1", "0"], 2400, 1),
        ("started twice in one process", menu, ["--no-align", "--boots", "2"], 1100, 0),
    ]
    with tempfile.TemporaryDirectory() as folder:
        for name, buttons, options, turns, file in runs:
            save, keys = Path(folder) / "test.sav", Path(folder) / "keys.txt"
            save.write_bytes(chip)
            keys.write_text(buttons)
            p = subprocess.run([str(exe), sys.argv[1], "--save", str(save), "--input", str(keys), "--turns", str(turns),
                                "--no-draw", *options], creationflags=PRIORITY, capture_output=True, text=True, timeout=300)
            wrong = []
            states = re.findall(r"state (\{.*\})", p.stderr)
            if p.returncode != 0 or not states:
                wrong.append(f"the game ended with {p.returncode}")
            else:
                state = json.loads(states[-1])
                if state["scene"] != ("title" if file is None else "map"):
                    wrong.append(f"scene {state['scene']}")
                if file is not None:
                    wrong += [f"{k} {state[k]} instead of {v}" for k, v in FILES[file].items() if state[k] != v]
            after = save.read_bytes()
            changed = sum(a != b for a, b in zip(after, chip)) + abs(len(after) - len(chip))
            if changed:
                wrong.append(f"{changed} bytes of the save changed")
            print(("FAIL " if wrong else "ok   ") + name + (": " + ", ".join(wrong) if wrong else ""))
            bad += bool(wrong)
    print("save test:", f"{bad} of {len(runs)} FAILED" if bad else "all passed")
    sys.exit(1 if bad else 0)


main()
