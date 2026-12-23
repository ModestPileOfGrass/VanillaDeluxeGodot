#!/usr/bin/env python3
"""Checks that every struct member lies where the original compiler put it.

The game's headers carry the offset of each member as a comment, for example `/* 3f4 */ s32 mTimer;`. This script
turns the comments into static_asserts and lets the compiler check them. Usage: layout_check.py [-j N] [filter]
"""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

CORE = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(CORE))
sys.dont_write_bytecode = True
import build  # noqa: E402

MEMBER = re.compile(r"^\s*/\*\s*([0-9a-f]+)\s*\*/\s*(.+?);")
TYPE = re.compile(r"^\s*(?:typedef\s+)?(struct|class|union)\s+(?:__attribute__\(\([^)]*\)+\s*)?(\w+)?\s*(?::[^{;]*)?\{")


def member_name(decl):
    if re.search(r":\s*\d+\s*$", decl):
        return None  # bit field
    m = re.search(r"\(\s*(?:\w+::)?\*\s*(?:volatile\s+|const\s+)?(\w+)\s*(?:\[[^\]]*\]\s*)*\)\s*\(", decl)
    if m:
        return m[1]
    if "(" in decl:
        return None
    m = re.search(r"(\w+)\s*((?:\[[^\]]*\]\s*)*)$", decl)
    return m[1] if m and " " in decl.strip() else None


def parse(path):
    """[(type, member, offset, line)] of the members directly inside a named type."""
    out, stack = [], []
    text = re.sub(r"//[^\n]*", "", path.read_text(encoding="utf-8"))
    for number, line in enumerate(text.splitlines(), 1):
        plain = re.sub(r"/\*.*?\*/", "", line)
        t = TYPE.match(plain)
        opens, closes = plain.count("{"), plain.count("}")
        if t and opens > closes:
            stack.append(t[2] or "")
            stack.extend(["{"] * (opens - closes - 1))
            continue
        m = MEMBER.match(line)
        if m and stack and stack[-1] not in ("", "{") and "{" not in stack and opens == 0:
            name = member_name(m[2])
            if name:
                out.append(("::".join(s for s in stack), name, int(m[1], 16), number))
        for _ in range(opens - closes):
            stack.append("{")
        for _ in range(closes - opens):
            if stack:
                stack.pop()
    return out


def main():
    args = sys.argv[1:]
    jobs = int(args[args.index("-j") + 1]) if "-j" in args else 2
    filters = [a for a in args if not a.startswith("-") and not a.isdigit()]
    roots = [build.GAME / "include"] + sorted(build.GAME.glob("libs/**/include"))
    headers = sorted(h for r in roots for h in r.rglob("*.h"))
    if filters:
        headers = [h for h in headers if any(f in h.as_posix() for f in filters)]
    out = build.BUILD / "layout"
    out.mkdir(parents=True, exist_ok=True)
    clang = str(build.find_clang() / "clang++.exe")
    flags = [f for f in build.GAME_FLAGS if not f.startswith("-g")]
    inc = [f"-I{CORE / 'compat'}", f"-I{CORE / 'hw'}"] + [f"-I{r}" for r in roots]
    priority = 0x4000 | 0x08000000 if os.name == "nt" else 0

    def check(header):
        members = parse(header)
        if not members:
            return header, 0, [], ""
        lines = [f'#include "{header.as_posix()}"']
        for i, (t, m, off, line) in enumerate(members):
            lines.append(f'#line {line} "{header.name}"')
            lines.append(f'static_assert(__builtin_offsetof({t}, {m}) == 0x{off:x}, "{t}::{m}");')
        src = out / (header.relative_to(build.GAME).as_posix().replace("/", "_") + ".cpp")
        src.write_text("\n".join(lines) + "\n")
        p = subprocess.run([clang, *flags, *inc, "-include", "compat.h", "-std=c++11", "-Xclang", "-fno-wchar",
                            "-Wno-invalid-offsetof", "-Wno-c++11-narrowing", "-fsyntax-only", str(src)],
                           capture_output=True, text=True, creationflags=priority)
        src.unlink()
        wrong = re.findall(r"static assertion failed[^\n]*?: ([^\n]*)\n(?:.*\n)*?.*?note: expression evaluates to '(\d+) == (\d+)'", p.stderr)
        other = [l for l in p.stderr.splitlines() if "error:" in l and "static assertion" not in l]
        return header, len(members), wrong, "\n".join(other[:3])

    total = bad = 0
    with ThreadPoolExecutor(jobs) as pool:
        for header, count, wrong, other in pool.map(check, headers):
            total += count
            if wrong or other:
                print(header.relative_to(build.GAME).as_posix())
            for name, got, want in wrong:
                bad += 1
                print(f"    {name}: 0x{int(got):x}, should be 0x{int(want):x}")
            if other:
                print("    " + other)
    print(f"{total} members checked, {bad} wrong")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
