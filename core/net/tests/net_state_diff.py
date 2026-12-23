#!/usr/bin/env python3
"""Names what differs between two complete states of net_core_test --state.

Usage: net_state_diff.py A.state B.state PROGRAM.map
"""
import bisect
import re
import struct
import sys


def pages(path):
    d = open(path, "rb").read()
    count, stacks = struct.unpack_from("<5I3I", d)[5:7]
    at, out = 32, {}
    for _ in range(count):
        index, *flags = struct.unpack_from("<33I", d, at)
        at += 132
        words = {}
        for i, f in enumerate(flags):
            for b in range(32):
                if f >> b & 1:
                    words[i * 32 + b] = struct.unpack_from("<I", d, at)[0]
                    at += 4
        out[index] = words
    return out, d[at:at + stacks]


def main():
    (a, sa), (b, sb) = pages(sys.argv[1]), pages(sys.argv[2])
    where = [int(x, 16) for x in open(sys.argv[1] + ".pages")]
    names = sorted((int(m[2], 16), m[1]) for m in re.finditer(r"^ [0-9a-f]{4}:[0-9a-f]{8} +(\S+) +([0-9a-f]{8})", open(sys.argv[3], errors="replace").read(), re.M))
    keys = [n[0] for n in names]
    n = 0
    for p in sorted(set(a) | set(b)):
        for w in sorted(set(a.get(p, {})) | set(b.get(p, {}))):
            x, y = a.get(p, {}).get(w, 0), b.get(p, {}).get(w, 0)
            if x != y:
                n += 1
                at = where[p] + w * 4
                i = bisect.bisect_right(keys, at) - 1
                if n <= 40:
                    print(f"{at:08x} {names[i][1]}+0x{at - names[i][0]:x}: {x:08x} {y:08x}")
    print(n, "words differ, stacks", "equal" if sa == sb else f"differ in {sum(x != y for x, y in zip(sa, sb))} bytes")


main()
