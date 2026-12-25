#!/usr/bin/env python3
"""Compile (not link) the game core for wasm32 and summarise the errors.
Run from the repo root:  (needs clang) python3 wasm_probe.py"""
import collections, concurrent.futures as cf, re, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path.cwd() / "core"))
import build as B  # the project's own build settings

OUT = B.CORE / "build/wasm"; OUT.mkdir(parents=True, exist_ok=True)
DROP = {"-gcodeview", "-gline-tables-only", "-mno-stack-arg-probe", "-fno-auto-import", "-fwrapv-pointer", "-fno-lifetime-dse"}
FLAGS = ["--target=wasm32-freestanding", "-O0"] + [  # -O0: older Clang lacks two safety flags
    f for f in B.GAME_FLAGS if f not in DROP and not f.startswith("--target") and f != "-ferror-limit=0"]
for d in ("compat", "hw", "platform", "coop", "deluxe"):
    FLAGS.append(f"-I{B.CORE / d}")
FLAGS.append(f"-I{B.GAME / 'include'}")
FLAGS += [f"-I{p}" for p in sorted(B.GAME.glob("libs/**/include"))]
FLAGS += ["-include", "compat.h", "-ferror-limit=5", "-fshort-wchar", "-Wno-return-type",
          "-D__builtin_return_address(x)=((void *)0)"]  # STUB: wasm has no return addresses

LIBC = ["-isystem", "/usr/include/wasm32-wasi", "-msimd128", f"-I{B.CORE / 'wasm'}",
        f"-I{Path.cwd().parent / 'simde'}"]  # git clone simd-everywhere/simde next to the repo
PFLAGS = ["--target=wasm32-wasi", "-O0", "-ferror-limit=5"] + [
    f for f in B.PLATFORM_FLAGS if f not in DROP and not f.startswith(("--target", "-m", "-ferror"))] + [
    f"-I{B.CORE / d}" for d in ("hw", "platform", "coop", "deluxe")]

def build(f):
    cpp = f.endswith(".cpp") or f in B.AS_CPP
    lang = (["-x", "c++", "-std=c++98", "-fcheck-new", "-Xclang", "-fno-wchar", "-Xclang", "-mno-constructor-aliases"]
            if cpp else ["-x", "c", "-std=c11"])
    lang += B.FILE_FLAGS.get(f, "").split()
    flags = FLAGS
    if f.startswith("../"):  # project code gets the flags build.py gives it, plus a C library
        sys_file = Path(f).name.startswith(("sys_", "coop_", "deluxe_"))
        flags = FLAGS if sys_file else PFLAGS
        lang = ["-x", "c++", "-std=c++14" if sys_file else "-std=c++17", "-fno-sized-deallocation"] + LIBC
    cmd = ["clang++" if cpp else "clang", *flags, *lang,
           "-c", str(B.GAME / f), "-o", str(OUT / (f.replace("../", "").replace("/", "_") + ".o"))]
    p = subprocess.run(cmd, capture_output=True, text=True)
    return f, p.returncode, p.stderr

def read_uleb(data, at):
    value = shift = 0
    while True:
        byte = data[at]
        at += 1
        value |= (byte & 0x7f) << shift
        if byte < 0x80: return value, at
        shift += 7

def read_name(data, at):
    size, at = read_uleb(data, at)
    return data[at:at + size].decode("utf-8", "replace"), at + size

def wasm_imports(path):
    data = path.read_bytes()
    if data[:8] != b"\0asm\x01\0\0\0": raise ValueError(f"not a WebAssembly module: {path}")
    at = 8
    while at < len(data):
        section = data[at]
        size, start = read_uleb(data, at + 1)
        end = start + size
        if section == 2:
            count, pos = read_uleb(data, start)
            imports = []
            for _ in range(count):
                module, pos = read_name(data, pos)
                name, pos = read_name(data, pos)
                kind = data[pos]
                pos += 1
                if kind == 0:
                    _, pos = read_uleb(data, pos)
                elif kind == 1:
                    pos += 1  # element type
                    flags, pos = read_uleb(data, pos)
                    _, pos = read_uleb(data, pos)
                    if flags & 1: _, pos = read_uleb(data, pos)
                elif kind == 2:
                    flags, pos = read_uleb(data, pos)
                    _, pos = read_uleb(data, pos)
                    if flags & 1: _, pos = read_uleb(data, pos)
                elif kind == 3:
                    pos += 2  # value type and mutability
                elif kind == 4:
                    pos += 1  # tag attribute
                    _, pos = read_uleb(data, pos)
                else:
                    raise ValueError(f"unknown WebAssembly import kind {kind}")
                imports.append((module, name, kind))
            return imports
        at = end
    return []

files, asm = [], []
for _, fs in B.read_link_order():
    for f in fs:
        if f.endswith(".s"): asm.append(f)
        elif f not in B.REPLACED: files.append(f)
# The project's replacements for the DS assembly and hardware, plus co-op and power-ups.
# This backend belongs to native Windows builds; the WASI probe must not compile it as target code.
WASM_EXCLUDED = {"snd_out_win.cpp"}
for d in ("platform", "hw", "coop", "deluxe"):
    files += [f"../{d}/{p.relative_to(B.CORE / d).as_posix()}"
              for p in sorted((B.CORE / d).rglob("*")) if p.suffix in (".c", ".cpp") and "tests" not in p.parts and "stubs" not in p.parts and p.name not in WASM_EXCLUDED]
with cf.ThreadPoolExecutor(8) as ex:
    results = list(ex.map(build, files))
bad = [r for r in results if r[1]]
kinds = collections.Counter()
for _, _, err in bad:
    for m in re.findall(r"error: (.*)", err):
        kinds[re.sub(r"'[^']*'", "'X'", m)] += 1
print(f"{len(files) - len(bad)}/{len(files)} compiled, {len(bad)} failed, {len(asm)} original ARM assembly inputs skipped")
for k, n in kinds.most_common(12): print(f"{n:5}  {k}")
(OUT / "errors.log").write_text("\n".join(f"=== {f}\n{e}" for f, _, e in bad))
if bad:
    print("\n".join(f"=== {f}\n{err}" for f, _, err in bad))

# Link the core with WASI libc, then process the fiber switch points with Binaryen Asyncify.
if not bad:
    objs = [str(OUT / (f.replace("../", "").replace("/", "_") + ".o")) for f in files]
    smoke_obj = OUT / "wasm_core_smoke.o"
    smoke_compile = subprocess.run(["clang++", "--target=wasm32-wasi", "-O2", "-fno-exceptions", "-nostdlib++",
                                    "-c", "tools/wasm_core_smoke.cpp", "-o", str(smoke_obj)], capture_output=True, text=True)
    if smoke_compile.returncode:
        (OUT / "link.log").write_text(smoke_compile.stderr)
        print(smoke_compile.stderr)
        sys.exit(smoke_compile.returncode)
    raw = OUT / "game.raw.wasm"
    p = subprocess.run(["clang++", "--target=wasm32-wasi", "-nostdlib++", "-Wl,--export-all", "-Wl,--allow-undefined",
                        "-Wl,--error-limit=0", *objs, str(smoke_obj), "-o", str(raw)], capture_output=True, text=True)
    (OUT / "link.log").write_text(p.stderr)
    if p.stderr: print(p.stderr.rstrip())
    mism = set(re.findall(r"function signature mismatch: (\S+)", p.stderr))
    dup = set(re.findall(r"duplicate symbol: (\S+)", p.stderr))
    print(f"link exit {p.returncode}: {len(mism)} signature mismatches, {len(dup)} duplicate symbols")
    if mism: print("signature mismatch symbols: " + ", ".join(sorted(mism)))
    if dup: print("duplicate symbols: " + ", ".join(sorted(dup)))
    imports = wasm_imports(raw) if p.returncode == 0 else []
    external = sorted((module, name, kind) for module, name, kind in imports
                      if not module.startswith("wasi_") and module != "env")
    unresolved = sorted((module, name, kind) for module, name, kind in imports if module == "env")
    (OUT / "imports.log").write_text("\n".join(f"{module}.{name} kind={kind}" for module, name, kind in external + unresolved))
    print(f"module imports: {len(external)} non-WASI imports, {len(unresolved)} unresolved env imports")
    for module, name, kind in external + unresolved: print(f"  {module}.{name} kind={kind}")
    if p.returncode or mism or dup: sys.exit(p.returncode or 1)
    asyncified = OUT / "game.asyncified.wasm"
    opt = subprocess.run(["wasm-opt", "--asyncify", "-O1", str(raw), "-o", str(asyncified)], capture_output=True, text=True)
    (OUT / "asyncify.log").write_text(opt.stdout + opt.stderr)
    if opt.returncode:
        print(opt.stderr)
        sys.exit(opt.returncode)
    run = subprocess.run(["wasmer", "run", str(asyncified)], capture_output=True, text=True)
    (OUT / "run.log").write_text(run.stdout + run.stderr)
    if run.stdout: print(run.stdout.rstrip())
    if run.stderr: print(run.stderr.rstrip())
    print(f"Wasmer smoke exit {run.returncode}")
    sys.exit(run.returncode)
else:
    sys.exit(1)
