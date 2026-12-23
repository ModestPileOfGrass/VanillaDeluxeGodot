#!/usr/bin/env python3
"""Mario vs. Luigi, two real cores, over many simulated connections. One line per connection, pass or fail.

Usage: net_matrix.py EXE ROM KEYS1 KEYS2 OUT [--seconds S] [--pings 0,40,80,160,220] [--loss 0,2,5] [--jitter 10,30]
Every run also has 2 % doubled and 3 % late (overtaken) packets. Pass: both ended at the same step with the same complete state,
no step differed, and no wait was longer than a second.
"""
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


def option(name, default):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def median(text, what):
    m = re.search(what + r".*?median ([0-9.]+)", text)
    return float(m[1]) if m else float("nan")


def main():
    exe, rom, k1, k2, out = sys.argv[1:6]
    seconds = option("--seconds", "40")
    bad = 0
    print("| ping | loss | jitter | result | went back per min | steps back | own press 144 Hz | partner's press 144 Hz | corrections seen per min | waits | worst wait |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")
    for ping in option("--pings", "0,40,80,160,220").split(","):
        for loss in option("--loss", "0,2,5").split(","):
            for jitter in option("--jitter", "10,30").split(","):
                way, j = float(ping) / 2, float(jitter) / 2       # jitter: of the whole round trip
                folder = Path(out) / f"{ping}_{loss}_{jitter}"
                r = subprocess.run([sys.executable, str(HERE / "net_pair.py"), exe, rom, k1, "--keys", k2, "--versus", "--same-view", "--out", str(folder), "--log",
                                    "--seconds", seconds, "--bad", f"{max(0, way - j)},{j},{float(loss) / 100},0,0.02,0.03"], capture_output=True, text=True)
                text = r.stdout
                equal = "EQUAL" in text and not re.search(r"different [1-9]", text)
                waits = sum(int(x) for x in re.findall(r"stalls (\d+)", text)) // 2
                worst = max([0] + [int(x) for x in re.findall(r"stood still for (\d+) ms", text)])
                ok = equal and worst < 1000
                bad += not ok
                rep = subprocess.run([sys.executable, str(HERE / "net_report.py"), str(folder), "--rates", "144"], capture_output=True, text=True).stdout.split("player 2")[0]
                m = re.search(r"went back (\d+) times per minute, ([0-9.]+) steps", rep)
                seen = re.search(r"character 2: (\d+) visible", rep)
                print(f"| {ping} | {loss} % | {jitter} | {'pass' if ok else 'FAIL'} | {m[1] if m else '?'} | {m[2] if m else '?'} | {median(rep, 'own press'):.1f} ms | "
                      f"{median(rep, 'right picture'):.1f} ms | {seen[1] if seen else 0} | {waits} | {worst} ms |", flush=True)
                if ok:
                    for f in folder.iterdir():
                        f.unlink()
                else:
                    (folder / "said.txt").write_text(text)
    print(f"{bad} failed")
    sys.exit(bad != 0)


main()
