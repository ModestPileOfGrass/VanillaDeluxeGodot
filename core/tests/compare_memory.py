#!/usr/bin/env python3
"""Compares two files of core_test --memory and names the variables that differ.

Usage: compare_memory.py A B core_test.exe.map [--all]
Pointers into the heap are compared as numbers: both runs use the same program, so equal states have equal addresses.
"""
import re
import struct
import sys


def read(path):
    data, at, out = open(path, "rb").read(), 0, []
    while at < len(data):
        address, size, name = struct.unpack_from("<II16s", data, at)
        out.append((name.split(b"\0")[0].decode(), address, data[at + 24:at + 24 + size]))
        at += 24 + size
    return out


def main():
    a, b = read(sys.argv[1]), read(sys.argv[2])
    names = []
    for line in open(sys.argv[3], errors="replace"):
        m = re.match(r" [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8,16})\s", line)
        if m:
            names.append((int(m.group(2), 16), m.group(1)))
    names.sort()
    import bisect
    keys = [n[0] for n in names]
    for (name, address, x), (_, _, y) in zip(a, b):
        if x == y:
            continue
        found = {}
        for at in range(0, len(x), 4):
            if x[at:at + 4] != y[at:at + 4]:
                i = bisect.bisect_right(keys, address + at) - 1
                is_block = not name.startswith(("data", "bss"))
                who = name if is_block else names[i][1]
                start = address if is_block else names[i][0]
                found.setdefault(who, []).append((address + at - start, x[at:at + 4], y[at:at + 4]))
        for who, places in found.items():
            show = " ".join(f"+{o:x}:{p[::-1].hex()}/{q[::-1].hex()}" for o, p, q in places[:4])
            print(f"{name:8} {who[:60]:60} {len(places):6} {show}")


main()
