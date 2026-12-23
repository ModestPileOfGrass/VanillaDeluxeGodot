#!/usr/bin/env python3
"""Builds the parts of core/net that need no game: net_test (tests) and net_relay (the meeting server).

Usage: build.py [--out DIR] [net_test] [net_relay]      default: both, in core/build/net
Works with clang++ on Windows (CORE_CLANG = its folder) and Linux. The game itself takes the same sources, see core/build.py.
"""
import os
import shutil
import subprocess
import sys
from pathlib import Path

NET = Path(__file__).resolve().parent
COMMON = ["timeline.cpp", "session.cpp", "secure.cpp", "udp.cpp", "hub.cpp", "room.cpp", "upnp.cpp", "check.cpp", "third_party/monocypher/monocypher.c"]
TARGETS = {"net_test": COMMON + ["tests/net_test.cpp"], "net_relay": ["udp.cpp", "secure.cpp", "relay/relay.cpp", "third_party/monocypher/monocypher.c"]}


def main():
    args, out = sys.argv[1:], NET.parent / "build" / "net"
    if "--out" in args:
        i = args.index("--out")
        out = Path(args[i + 1]).resolve()
        del args[i:i + 2]
    out.mkdir(parents=True, exist_ok=True)
    folder = os.environ.get("CORE_CLANG")
    clang = str(Path(folder) / "clang++") if folder else shutil.which("clang++") or r"C:\Program Files\LLVM\bin\clang++.exe"
    windows = os.name == "nt"
    flags = ["-O2", "-g", "-Wall", "-Wextra", "-fno-exceptions", "-fno-rtti"]
    if windows:
        flags += ["--target=x86_64-pc-windows-msvc", "-D_CRT_SECURE_NO_WARNINGS", "-D_HAS_EXCEPTIONS=0"]
    done = {}
    for name in args or TARGETS:
        objects = []
        for src in TARGETS[name]:
            obj = out / (src.replace("/", "_") + ".o")
            objects.append(str(obj))
            if src in done:
                continue
            done[src] = True
            newest = max(f.stat().st_mtime for f in [NET / src, *NET.glob("*.h")])
            if obj.exists() and obj.stat().st_mtime > newest:
                continue
            lang = ["-x", "c", "-w"] if src.endswith(".c") else ["-std=c++17"]
            f = [x for x in flags if not (src.endswith(".c") and x in ("-fno-rtti", "-Wall", "-Wextra"))]
            if subprocess.run([clang, *f, *lang, "-c", str(NET / src), "-o", str(obj)]).returncode:
                sys.exit("failed: " + src)
        libs = ["-lws2_32", "-lbcrypt", "-liphlpapi"] if windows else ["-lpthread"]
        exe = out / (name + (".exe" if windows else ""))
        if subprocess.run([clang, *[x for x in flags if x.startswith("--target")], "-g", *objects, "-o", str(exe), *libs]).returncode:
            sys.exit("failed: " + name)
        print(exe)


if __name__ == "__main__":
    main()
