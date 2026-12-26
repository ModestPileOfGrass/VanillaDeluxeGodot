#!/usr/bin/env python3
"""Links the game core for wasm32 with nothing left undefined, in the data layout build.py makes on Windows.
Run from the repo root: python3 tools/wasm_build.py [--smoke | --boot]
Needs what wasm_probe.py needs, and wasm-opt (binaryen)."""
import concurrent.futures as cf, re, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import wasm_probe as P

B, OUT = P.B, P.OUT
LIBS = ["-L/usr/lib/wasm32-wasi", "-lc", "-lm"] + [subprocess.run(
    ["clang", "--target=wasm32-wasi", "-print-libgcc-file-name"], capture_output=True, text=True).stdout.strip()]
# Game assembly that has a C++ replacement, at the same place in the link order.
REPLACEMENTS = {"src/ov129/multi_missile_scene_data.s": "../wasm/game/multi_missile_scene_data.cpp"}

def run(cmd):
    p = subprocess.run([str(c) for c in cmd], capture_output=True, text=True)
    if p.returncode:
        (OUT / "build.log").write_text("$ " + " ".join(str(c) for c in cmd) + "\n" + p.stdout + p.stderr)
        print(p.stderr[-6000:])
        sys.exit(p.returncode)
    return p.stdout

def game_object(f):
    """Compiles a game file. Its static constructors go into its overlay's table instead of the program's."""
    obj = OUT / P.obj_name(f)
    extra = ["-fno-access-control"] if f.startswith("../wasm/") else []
    cpp = f.endswith(".cpp") or f in B.AS_CPP
    lang = (["-x", "c++", "-std=c++98", "-fcheck-new", "-Xclang", "-fno-wchar", "-Xclang", "-mno-constructor-aliases"]
            if cpp else ["-x", "c", "-std=c11"]) + B.FILE_FLAGS.get(f, "").split()
    ll = obj.with_suffix(".ll")
    run(["clang++" if cpp else "clang", *P.FLAGS, *lang, *extra, "-S", "-emit-llvm", B.GAME / f, "-o", ll])
    text, ctors = ll.read_text(), []
    table = re.search(r"^@llvm\.global_ctors = .*\n", text, re.M)
    if table:
        text = text.replace(table[0], "")
        for n, old in enumerate(re.findall(r'i32 65535, ptr @("[^"]+"|[\w.$]+)', table[0])):
            new = "hw_ctor_" + re.sub(r"\W", "_", P.obj_name(f)) + f"_{n}"
            text, found = re.subn(r"^define internal void @%s\(" % re.escape(old), f"define void @{new}(", text, flags=re.M)
            if not found: sys.exit(f"{f}: cannot move the constructor {old}")
            text = re.sub(r"@%s(?![\w.$])" % re.escape(old), "@" + new, text)
            ctors.append(new)
        ll.write_text(text)
    run(["clang", "--target=wasm32-wasi", "-msimd128", "-O0", "-c", ll, "-o", obj])
    return obj, ctors

def marker(group, end):
    src = OUT / f"mark_{group}_{end}.c"
    src.write_text("".join(f"__attribute__((used, aligned(32))) unsigned char hw_{end}_{part}_{group}[4]{value};\n"
                           for part, value in (("data", " = {1}"), ("bss", ""))))
    obj = src.with_suffix(".o")
    run(["clang", "--target=wasm32-wasi", "-c", src, "-o", obj])
    return obj

def plain(f):
    f_, code, err = P.build(f)
    if code: sys.exit(err)
    return OUT / P.obj_name(f)

def main():
    resident = ("main", "itcm", "dtcm", "autoload_2", "autoload_3")
    order = B.read_link_order()
    blocks = [("main", [f for m, fs in order if m in resident for f in fs])]
    blocks += [(m, fs) for m, fs in order if m not in resident]
    blocks = [(g, [REPLACEMENTS.get(f, f) for f in fs
                   if f in REPLACEMENTS or (not f.endswith(".s") and f not in B.REPLACED)]) for g, fs in blocks]
    with cf.ThreadPoolExecutor(8) as ex:
        built = dict(zip(*(lambda fs: (fs, ex.map(game_object, fs)))([f for _, fs in blocks for f in fs])))
    objs, ranges = [], {}
    for group, fs in blocks:
        part = [built[f][0] for f in fs]
        objs += [marker(group, "begin"), *part, marker(group, "end")]
        ranges[group] = part
    # Our own parts, as in build.py.
    names = lambda d, pat: [f"../{d}/{p.name}" for p in sorted((B.CORE / d).glob(pat))]
    own = [f for f in names("platform", "sys_*.cpp") + names("coop", "coop_*.cpp") + names("deluxe", "deluxe_*.cpp")
           if Path(f).stem not in B.NOT_STATE] + ["../hw/snd.cpp", "../hw/snd_spu.cpp"]
    rest = []
    for d in ("platform", "hw", "coop", "deluxe"):
        rest += [f"../{d}/{p.relative_to(B.CORE / d).as_posix()}" for p in sorted((B.CORE / d).rglob("*.cpp"))
                 if not {"tests", "stubs"} & set(p.parts) and p.name != "snd_out_win.cpp"]
    rest = [f for f in rest if f not in own]
    with cf.ThreadPoolExecutor(8) as ex:
        own_objs, rest_objs = list(ex.map(plain, own)), list(ex.map(plain, rest))
    objs += [marker("own", "begin"), *own_objs, marker("own", "end"), *rest_objs]
    ranges["own"] = own_objs
    # The table of overlays (platform.h, OverlayGroup).
    L = ['#include "platform.h"', 'extern "C" {']
    for group, fs in blocks:
        ctors = [c for f in fs for c in built[f][1]]
        for part in ("data", "bss"):
            L += [f"extern unsigned char hw_{end}_{part}_{group}[];" for end in ("begin", "end")]
        L += [f"void {c}(void);" for c in ctors]
        L += [f"static void (*ctors_{group}[])(void) = {{{', '.join(ctors + ['0'])}}};"]
    L.append("extern const OverlayGroup hw_groups[] = {")
    for group, fs in blocks:
        num, count = int(group[2:]) if group.startswith("ov") else -1, sum(len(built[f][1]) for f in fs)
        L.append(f"    {{{num}, hw_begin_data_{group}, hw_end_data_{group}, hw_begin_bss_{group}, hw_end_bss_{group}, "
                 f"ctors_{group}, ctors_{group} + {count}}},")
    L += ["};", f"extern const int hw_group_count = {len(blocks)};", "}"]
    groups = OUT / "groups.cpp"
    groups.write_text("\n".join(L) + "\n")
    run(["clang++", *P.PFLAGS, "-std=c++17", *P.LIBC, "-c", groups, "-o", OUT / "groups.o"])
    wasm, mapfile = OUT / "core.wasm", OUT / "core.map"
    link = ["--no-entry", "--export=__wasm_call_ctors"]
    start = []
    test = "smoke" if "--smoke" in sys.argv else "boot" if "--boot" in sys.argv else None
    if test:  # a program around the test instead of a library for the host
        source = "tools/wasm_core_smoke.cpp" if test == "smoke" else "tools/wasm_boot_test.cpp"
        run(["clang++", "--target=wasm32-wasi", "-O2", "-fno-exceptions", f"-I{B.CORE / 'hw'}", "-c", source, "-o", OUT / "test.o"])
        link, start = [], [OUT / "test.o", "/usr/lib/wasm32-wasi/crt1-command.o"]
    run(["wasm-ld", *link, "--export-all", "--no-gc-sections", "--global-base=65536", f"-Map={mapfile}",
         *start, *objs, OUT / "groups.o", *LIBS, "-o", wasm])
    check_layout(mapfile.read_text(), ranges)
    final = OUT / "core.asyncified.wasm"
    run(["wasm-opt", "--enable-simd", "--enable-bulk-memory", "--enable-sign-ext", "--enable-mutable-globals",
         "--enable-nontrapping-float-to-int", "--asyncify", "-O1", "-g", wasm, "-o", final])
    print(f"built {final} ({final.stat().st_size >> 20} MB), {sum(len(c) for _, c in built.values())} overlay constructors")
    if "--smoke" in sys.argv:
        smoke = subprocess.run(["wasmer", "run", str(final)], capture_output=True, text=True)
        (OUT / "smoke.log").write_text(smoke.stdout + smoke.stderr)
        if smoke.stdout: print(smoke.stdout.rstrip())
        if smoke.stderr: print(smoke.stderr.rstrip())
        if smoke.returncode or "hw_step returned through host_run" not in smoke.stdout:
            sys.exit(smoke.returncode or 1)

def check_layout(text, ranges):
    """Every variable of a group's files must lie between that group's markers."""
    pieces = {}
    for line in text.splitlines():
        m = re.match(r"\s*([0-9a-f]+|-)\s+[0-9a-f]+\s+([0-9a-f]+)\s+(?:\S+\s+)?(\S+):\((\.(?:data|bss))[^)]*\)\s*$", line)
        if m and m[1] != "-":
            pieces.setdefault((Path(m[3]).name, m[4]), []).append((int(m[1], 16), int(m[2], 16)))
    bad = total = 0
    for group, objs in ranges.items():
        for part in (".data", ".bss"):
            lo, hi = (pieces[(f"mark_{group}_{end}.o", part)][0][0] for end in ("begin", "end"))
            for o in objs:
                for start, size in pieces.get((o.name, part), []):
                    total += 1
                    bad += not (lo <= start and start + size <= hi)
    print(f"layout: {total} pieces checked, {bad} outside their block")
    if bad or not total: sys.exit(1)

if __name__ == "__main__":
    main()
