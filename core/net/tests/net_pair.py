#!/usr/bin/env python3
"""Starts 2 to 4 copies of net_core_test on this PC and compares how they end.

Usage: net_pair.py EXE ROM KEYS [--out DIR] [--players N] [--p1 "OPTIONS"] [--p2 "OPTIONS"] ... [options for all]
Prints what each copy said and whether the final states are equal, byte by byte. With --log it writes DIR/p1.log and so on
for net_report.py.
"""
import os
import random
import shlex
import subprocess
import sys
from pathlib import Path


def main():
    exe, rom, keys, rest = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4:]
    out, players, own, log = Path("."), 2, {}, False
    common = []
    while rest:
        a = rest.pop(0)
        if a == "--out":
            out = Path(rest.pop(0))
        elif a == "--players":
            players = int(rest.pop(0))
        elif a in ("--p1", "--p2", "--p3", "--p4"):
            own[int(a[3]) - 1] = shlex.split(rest.pop(0))
        elif a == "--log":
            log = True
        else:
            common.append(a)
    out.mkdir(parents=True, exist_ok=True)
    base = random.randrange(20000, 50000)
    ports = [base + i for i in range(players)]
    running = []
    for p in range(players):
        cmd = [exe, rom, "--place", str(p), "--players", str(players), "--port", str(ports[p]), "--keys", keys, "--state", str(out / f"p{p + 1}.state")]
        for k in range(players):
            if k != p:
                cmd += ["--peer", str(ports[k])]
        if log:
            cmd += ["--log", str(out / f"p{p + 1}.log")]
        (out / f"p{p + 1}.state").unlink(missing_ok=True)
        flags = 0x08004000 if os.name == "nt" else 0  # no window, below normal priority
        running.append(subprocess.Popen(cmd + common + own.get(p, []), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, creationflags=flags))
    for p in running:
        text = p.communicate()[0].rstrip()[:6000]
        print(text + (f"\n  exit code {p.returncode & 0xffffffff:#x}" if p.returncode else ""))
    states = [(out / f"p{p + 1}.state").read_bytes() if (out / f"p{p + 1}.state").exists() else b"" for p in range(players)]
    if not all(states):
        print("RESULT: a final state is missing")
        return 1
    for p in range(1, players):
        a, b = states[0], states[p]
        different = sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b))
        first = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)
        print(f"RESULT: complete final states of player 1 and {p + 1}: {len(a)} bytes, " + ("EQUAL" if a == b else f"{different} DIFFERENT, first at {first}"))
    return 0 if all(s == states[0] for s in states) else 1


if __name__ == "__main__":
    sys.exit(main())
