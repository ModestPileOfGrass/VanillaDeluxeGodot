#!/usr/bin/env python3
"""What the players see and feel, from the logs of net_pair.py --log.

Usage: net_report.py DIR [--rates 60,144,240] [--lead STEPS]
For every rate it plays the display again: at each displayed frame the newest pictures that were ready at that moment, moved
from one step to the next as ahead.h describes (show 2). It prints, for each player as viewer:
  own press -> picture       from the moment the button changed until the first displayed frame that has it
  partner's press -> picture the same for a button of the other player: here the connection is part of it
  corrections                how many times a displayed character jumped because a guess was wrong, and how far (DS pixels)
  work per displayed frame   time the game's thread was busy between two displayed frames
"""
import bisect
import math
import sys
from pathlib import Path


def pct(v, p):
    v = sorted(v)
    return v[min(len(v) - 1, int(len(v) * p / 100))] if v else float("nan")


def line(name, v, unit, digits=1):
    if not v:
        return f"    {name}: none"
    f = f"%.{digits}f"
    return f"    {name}: median {f % pct(v, 50)}, 95 of 100 below {f % pct(v, 95)}, most {f % max(v)} {unit} ({len(v)})"


class Log:
    def __init__(self, path):
        self.runs, self.press, self.work = [], [], []
        for text in open(path):
            w = text.split()
            if w[0] == "I":
                self.place, self.ping = int(w[2]), float(w[8])
            elif w[0] == "R":
                self.runs.append((int(w[1]), int(w[2]), int(w[3]), (int(w[4], 16), int(w[5], 16)),
                                  ((int(w[6]) / 4096, int(w[7]) / 4096), (int(w[8]) / 4096, int(w[9]) / 4096)), int(w[10]), w[12] if len(w) > 12 else ''))
            elif w[0] == "P":
                self.press.append((int(w[1]), int(w[2], 16)))
            elif w[0] == "W":
                self.work.append((int(w[1]), int(w[2])))
        self.due, self.final, self.ready, state, used, self.used, self.changes = {}, {}, {}, {}, {}, {}, []
        self.things = {}
        for end, start, step, pads, pos, due, things in self.runs:
            self.things.setdefault(step, []).append(things)
            self.due[step] = due
            state[step] = (pads, pos)
            self.final[step] = pads
            if step - 1 in state:   # the picture made while step k runs shows the state after step k - 1
                self.ready.setdefault(step - 1, []).append((end, *state[step - 1]))
            if step in used and used[step] != pads:
                self.changes.append((end, [a != b for a, b in zip(used[step], pads)]))
            used[step] = pads
            self.used.setdefault(step, []).append((end, pads))
        self.times = {k: [r[0] for r in v] for k, v in self.ready.items()}
        self.steps = sorted(self.due)
        self.dues = [self.due[s] for s in self.steps]

    def at(self, step, t):
        v = self.times.get(step)
        i = bisect.bisect_right(v, t) - 1 if v else -1
        return self.ready[step][i] if i >= 0 else None

    def step_at(self, t):
        i = bisect.bisect_right(self.dues, t) - 1
        return self.steps[i] if i >= 0 else None


def right_from(log, step, place, bit, down):
    """Since when the game of this PC has run the step with the right button, and never again with the wrong one."""
    since = None
    for end, pads in log.used.get(step, []):
        if pads[place] >> bit & 1 == down:
            since = end if since is None else since
        else:
            since = None
    return since


def edges(log, place):
    """Every change of a button of this player: time, bit, down, and the step it counted for."""
    out, before = [], 0
    steps = [s for s in log.steps if s in log.final]
    for t, pad in log.press:
        for b in range(12):
            if (pad ^ before) >> b & 1:
                down = pad >> b & 1
                i = bisect.bisect_left(log.dues, t - 200)
                for k in range(i, min(i + 6, len(steps))):
                    if log.final[steps[k]][place] >> b & 1 == down:
                        out.append((t, b, down, steps[k]))
                        break
        before = pad
    return out


def view(me, logs, rate, out):
    log, period = logs[me], 1e6 / rate
    begin, end = log.dues[120], log.dues[-200]
    ticks = [begin + i * period for i in range(int((end - begin) / period))]
    if len(ticks) < 10:
        return
    minutes = (end - begin) / 60e6
    jumps, own_jumps, last = {0: [], 1: []}, {0: 0, 1: 0}, None
    changed, own = [c[0] for c in log.changes], logs[me].place
    # Smoothed as smooth.h does it: the largest step that the fading offset makes between two frames
    offset, slide = {0: [0, 0], 1: [0, 0]}, {0: [], 1: []}
    shown = []
    for t in ticks:
        k = log.step_at(t)
        a, b = log.at(k, t), log.at(k + 1, t)
        if a is None:
            continue
        f = min(1, (t - log.due[k]) / 16667) if b else 0
        b = b or a
        shown.append((t, k, a, b))
        if last and last[0] in (k, k - 1):
            # The same moment with the pictures of the frame before
            la, lb = (last[1], last[2]) if last[0] == k else (last[2], None)
            for p in (0, 1):
                fade = math.exp(-period / 1000 / (4 if p == logs[me].place else 35))
                was = offset[p]
                offset[p] = [x * fade for x in was]
                slide[p].append(max(abs(x - y) for x, y in zip(was, offset[p])))
                old = la[2][p] if lb is None else tuple(x + (y - x) * f for x, y in zip(la[2][p], lb[2][p]))
                new = a[2][p] if lb is None else tuple(x + (y - x) * f for x, y in zip(a[2][p], b[2][p]))
                d = max(abs(new[0] - old[0]), abs(new[1] - old[1]))
                # Another part of the level (it is a ring in Mario vs. Luigi) is no jump
                if 0.5 <= d < 64:
                    window = log.changes[bisect.bisect_right(changed, t - 2 * period):bisect.bisect_right(changed, t)]
                    if p != own or any(any(x for i, x in enumerate(c[1]) if i != own) for c in window):
                        jumps[p].append(d)
                    else:
                        own_jumps[p] += 1       # an own button moved a preview: the same without a network
                if 0 < d < 64:
                    offset[p] = [o + a - b for o, a, b in zip(offset[p], old, new)]
        last = (k, a, b)
    times = [s[0] for s in shown]
    for who in range(len(logs)):
        delay = []
        for t, b, down, step in edges(logs[who], logs[who].place):
            if not (begin + 1e6 < t < end - 2e6):
                continue
            since = right_from(log, step, logs[who].place, b, down)
            if since is None:
                continue
            # The first displayed frame made of a state that was computed from the right button
            for i in range(bisect.bisect_left(times, since), len(shown)):
                T, k, sa, sb = shown[i]
                if (k >= step and sa[0] >= since) or (k + 1 >= step and sb[0] >= since and k + 1 > step - 1 and sb is not sa):
                    delay.append((T - t) / 1000)
                    break
        out.append(line("own press -> picture" if who == me else "partner's press -> right picture", delay, "ms"))
    for p in (0, 1):
        if jumps[p] or p == 0:
            out.append(f"    character {p + 1}: {len(jumps[p]) / minutes:.0f} visible corrections per minute because of the partner, {own_jumps[p] / minutes:.0f} by own buttons (also offline)" +
                       (f", size median {pct(jumps[p], 50):.1f}, 95 of 100 below {pct(jumps[p], 95):.1f}, most {max(jumps[p]):.1f} DS pixels; smoothed: most {max(slide[p]):.1f} per displayed frame" if jumps[p] else ""))
    starts = [w[0] for w in log.work]
    busy = []
    for t in ticks:
        i, total = bisect.bisect_left(starts, t - 30000), 0
        while i < len(starts) and starts[i] < t + period:
            total += max(0, min(log.work[i][1], t + period) - max(log.work[i][0], t))
            i += 1
        busy.append(total / 1000)
    out.append(line("work per displayed frame", busy, "ms", 2) + f" of {period / 1000:.1f} ms")


def main():
    folder, rates = Path(sys.argv[1]), [60, 144, 240]
    if "--rates" in sys.argv:
        rates = [int(x) for x in sys.argv[sys.argv.index("--rates") + 1].split(",")]
    logs = [Log(f) for f in sorted(folder.glob("p?.log"))]
    for me, log in enumerate(logs):
        back, depth, newest = 0, [], -1
        for r in log.runs:
            if r[2] <= newest:
                back += 1
                depth.append(newest - r[2] + 1)
            newest = r[2]
        first = {}
        minutes = (log.runs[-1][0] - log.runs[0][0]) / 60e6
        cost = [(r[0] - r[1]) / 1000 for r in log.runs]
        print(f"player {me + 1}: ping {log.ping:.0f} ms, {len(log.steps)} steps, went back {back / minutes:.0f} times per minute, "
              f"{sum(depth) / max(1, back):.1f} steps on average, most {max(depth or [0])}; one step costs median {pct(cost, 50):.2f}, 99 of 100 below {pct(cost, 99):.2f} ms")
        wrong = [k for k, v in log.things.items() if any(x != v[-1] for x in v[:-1])]
        groups = sum(1 for i, k in enumerate(wrong) if i == 0 or k > wrong[i - 1] + 3)
        print(f"  a guess showed something that was not there, or left something out: {groups / minutes:.1f} times per minute, {len(wrong)} steps")
        for rate in rates:
            out = [f"  display {rate} Hz"]
            view(me, logs, rate, out)
            print("\n".join(out))


if __name__ == "__main__":
    main()
