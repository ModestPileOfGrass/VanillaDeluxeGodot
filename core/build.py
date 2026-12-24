#!/usr/bin/env python3
"""Builds the native core and core_test.exe.

Usage: build.py [-j N] [-k N] [--ubsan] [--opt LEVEL] [--stub PART] [--hw DIR] [--out DIR]
                [target ...]
Writes core/build/build.ninja and runs ninja. --ubsan builds core/build/ubsan/core_test.exe,
which reports array overruns, large shifts and divisions by zero while it runs (core/platform/sys_checks.cpp). Targets: core_test.exe (default), core.lib,
or one object file.

Tools can be set with environment variables: CORE_CLANG (folder with clang++, lld-link), CORE_NINJA (ninja program), CORE_CACHE (ccache),
CORE_LIBPATH (';' list of folders with the x86 C runtime and Windows SDK libraries).
"""
import glob
import os
import shutil
import subprocess
import sys
from pathlib import Path

CORE = Path(__file__).resolve().parent
HW_FOLDER = [CORE / "hw"]  # --hw DIR takes the hardware sources from another folder
GAME = CORE / "game"
BUILD = CORE / "build"


def find_clang():
    env = os.environ.get("CORE_CLANG")
    if env:
        return Path(env)
    found = shutil.which("clang++")
    return Path(found).parent if found else Path(r"C:\Program Files\LLVM\bin")


def find_ninja():
    env = os.environ.get("CORE_NINJA") or shutil.which("ninja")
    if env:
        return env
    local = Path(os.environ.get("LOCALAPPDATA", ""))
    hits = sorted(local.glob("Programs/Python/*/Scripts/ninja.exe"))
    if not hits:
        sys.exit("ninja not found: set CORE_NINJA")
    return str(hits[0])


def find_libpaths():
    env = os.environ.get("CORE_LIBPATH")
    if env:
        return env.split(";")
    out = []
    for root in (r"C:\Program Files (x86)\Microsoft Visual Studio", r"C:\Program Files\Microsoft Visual Studio"):
        hits = sorted(glob.glob(root + r"\*\*\VC\Tools\MSVC\*\lib\x86\libcmt.lib"))
        if hits:
            out.append(os.path.dirname(hits[-1]))
            break
    kits = r"C:\Program Files (x86)\Windows Kits\10\Lib"
    for part in ("ucrt", "um"):
        hits = sorted(glob.glob(kits + rf"\*\{part}\x86"))
        if hits:
            out.append(hits[-1])
    return out


# The Itanium C++ ABI with COFF output. The cygwin environment is used only as a compiler setting: unlike
# windows-gnu it passes `this` like a normal argument, which the game code relies on when it calls C++ methods
# through C function pointers.
GAME_TARGET = "i686-pc-cygwin"
GAME_FLAGS = [
    f"--target={GAME_TARGET}", "-nostdlibinc", "-ffreestanding", "-mno-ms-bitfields", "-fwrapv", "-fno-strict-aliasing",
    "-fno-exceptions", "-fno-rtti", "-fsigned-char", "-fno-threadsafe-statics", "-fuse-cxa-atexit",
    "-fno-delete-null-pointer-checks", "-fno-strict-return", "-fno-finite-loops",
    "-fwrapv-pointer",  # a few loops read one element past an array: no conclusions from that
    "-fno-lifetime-dse",  # the game reads objects after their destructor cleared them
    "-ftrivial-auto-var-init=zero",  # a few originals read variables they never set: always the same value
    "-fno-asynchronous-unwind-tables",
    "-fno-stack-protector", "-mno-stack-arg-probe", "-fno-auto-import", "-fno-access-control", "-ferror-limit=0", "-w",
    "-fms-extensions", "-fms-compatibility",  # enums are int, functions convert to void *
    "-Wno-address-of-temporary", "-Wno-return-mismatch",
    "-gcodeview", "-gline-tables-only",
]
PLATFORM_FLAGS = [
    "--target=i686-pc-windows-msvc", "-fwrapv", "-fno-strict-aliasing", "-fno-exceptions", "-fno-rtti",
    "-D_CRT_SECURE_NO_WARNINGS", "-D_HAS_EXCEPTIONS=0", "-Wall", "-Wno-unused-function", "-gcodeview", "-gline-tables-only",
]


# C files that write 3D command ports: compiled as C++, where the write can be caught (see registers.h).
AS_CPP = {
    "libs/NitroSDK/gx/src/background_pointer_getters.c",
    "libs/NitroSDK/gx/src/geometry_clear_fog_and_matrix_stack.c",
    "libs/NitroSDK/gx/src/geometry_engine_setup.c",
    "libs/autoload_2/src/draw_opcodes_and_render_init.c",
    "libs/autoload_2/src/geometry_render_state_2.c",
    "libs/autoload_2/src/matrix_rotation_z.c",
    "libs/autoload_2/src/particle_system.c",
    "libs/autoload_2/src/vram_load_2d_graphics.c",
    "libs/itcm/src/geometry_buffer_op_write.c",
}
# Files whose work is done in core/platform instead (every .s file is, too).
REPLACED = {
    # DMA start, card block reads, reset
    "libs/itcm/src/card_block_read_and_reset_boot.cpp", "libs/NitroSDK/card/src/card_rom_backup_access.c",
    # helpers the original compiler called for array new/delete; Clang writes the loops itself
    "libs/autoload_2/src/array_cleanup.cpp", "libs/autoload_2/src/array_construct.cpp",
    "libs/autoload_2/src/array_elements_reverse_call.cpp", "libs/autoload_2/src/array_new.cpp",
    "libs/autoload_2/src/range_backwards_call.cpp",
    # C++ exceptions of the original compiler: never thrown
    "libs/autoload_2/src/swi_runtime_support.c", "libs/autoload_2/src/swi_runtime_support_3.c",
    "libs/autoload_2/src/swi_runtime_support_4.c", "libs/autoload_2/src/exception_record_header_skip.c",
    "libs/autoload_2/src/exception_frame_record_parse.c", "libs/autoload_2/src/callback_stream_run.c",
    "libs/autoload_2/src/exception_table_find.c", "libs/autoload_2/src/exit_abort_and_flush.c",
    "libs/autoload_2/src/array_delete.c",
}
# Parts of core/platform that only watch the game: their variables are not saved with it.
NOT_STATE = {"sys_draw3d"}
# Extra flags for single files.
FILE_FLAGS = {
    "src/main/main_entry.cpp": "-DCORE_DONT_INLINE -Dmain=game_main",
}


def esc(p):
    return str(p).replace("\\", "/").replace("$", "$$").replace(":", "$:").replace(" ", "$ ")


def read_link_order():
    modules, cur = [], None
    for line in (GAME / "link_order.txt").read_text().splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("["):
            cur = (line[1:-1], [])
            modules.append(cur)
        else:
            cur[1].append(line)
    return modules


def obj_name(src):
    return "obj/" + str(src).replace("\\", "/").replace("/", "_") + ".obj"


def main():
    args = sys.argv[1:]
    jobs, keep, opt, targets, ubsan, stubs, out = "2", "1", "2", [], False, set(), None
    it = iter(args)
    for a in it:
        if a == "-j":
            jobs = next(it)
        elif a == "-k":
            keep = next(it)
        elif a == "--opt":
            opt = next(it)
        elif a == "--hw":
            HW_FOLDER[0] = Path(next(it)).resolve()
        elif a == "--out":
            out = next(it)
        elif a == "--stub":
            stubs.add(next(it))
        elif a == "--ubsan":
            ubsan = True
        else:
            targets.append(a)
    global BUILD
    if out:
        BUILD = Path(out).resolve()
        (BUILD / "obj").mkdir(parents=True, exist_ok=True)
    elif ubsan:
        BUILD = CORE / "build" / "ubsan"  # its own folder: every file is compiled differently
        BUILD.mkdir(parents=True, exist_ok=True)
        (BUILD / "obj").mkdir(exist_ok=True)
    write_ninja(opt, ubsan, stubs)
    # 0x4000 = below-normal priority, 0x08000000 = no console window
    flags = 0x08000000 if os.name == "nt" else 0
    cmd = [find_ninja(), "-C", str(BUILD), "-j", jobs, "-k", keep] + targets
    p = subprocess.run(cmd, creationflags=flags, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    sys.stdout.buffer.write(p.stdout)
    sys.exit(p.returncode)


def write_if_changed(path, text):
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def write_groups(names):
    """The table of overlay data blocks (OverlayGroup in platform.h)."""
    L = ['// Written by build.py.', '#include "platform.h"', "extern \"C\" {"]
    for n in names:
        for part, kind in (("data", "unsigned char "), ("bss", "unsigned char "), ("ctors", "void (*")):
            for end in ("begin", "end"):
                sym = f"hw_{end}_{part}_{n}"
                L.append(f"extern {kind}{sym}[]" + (")(void);" if part == "ctors" else ";"))
    L.append("extern const OverlayGroup hw_groups[] = {")
    for n in names:
        num = int(n[2:]) if n.startswith("ov") else -1
        L.append(f"    {{{num}, hw_begin_data_{n}, hw_end_data_{n}, hw_begin_bss_{n}, hw_end_bss_{n},\n"
                 f"     hw_begin_ctors_{n}, hw_end_ctors_{n}}},")
    L += ["};", f"extern const int hw_group_count = {len(names)};", "}"]
    write_if_changed(BUILD / "groups.cpp", "\n".join(L) + "\n")


def write_ninja(opt, ubsan, stubs):
    BUILD.mkdir(exist_ok=True)
    clang = find_clang()
    incs = [GAME / "include"] + [Path(p) for p in sorted(glob.glob(str(GAME / "libs/**/include"), recursive=True))]
    game_inc = " ".join(f'"-I{p}"' for p in incs)
    game_flags = GAME_FLAGS + [f"-O{opt}"]
    if ubsan:
        game_flags += ["-fsanitize=shift-exponent,integer-divide-by-zero,return,array-bounds,null,unreachable",
                       "-fsanitize-minimal-runtime"]
    plat_flags = PLATFORM_FLAGS + [f"-O{opt}"]
    plat_inc = " ".join(f'"-I{p}"' for p in [HW_FOLDER[0], CORE / "platform", CORE / "coop", CORE / "deluxe"])
    libpath = " ".join(f'"/libpath:{p}"' for p in find_libpaths())
    cache = f'"{os.environ["CORE_CACHE"]}" ' if os.environ.get("CORE_CACHE") else ""    # a compiler cache like ccache, optional
    L = ["# Generated by build.py", "ninja_required_version = 1.5", "builddir = .",
         f"clang = {clang / 'clang++.exe'}", f"lld = {clang / 'lld-link.exe'}",
         f"gflags = {' '.join(game_flags)} \"-I{CORE / 'compat'}\" \"-I{CORE / 'hw'}\" \"-I{CORE / 'platform'}\" \"-I{CORE / 'coop'}\" \"-I{CORE / 'deluxe'}\" {game_inc} -include compat.h",
         f"pflags = {' '.join(plat_flags)} {plat_inc}",
         "rule gcc", f'  command = {cache}"$clang" $gflags $lang -MMD -MF $out.d -c "$in" -o $out', "  depfile = $out.d",
         "  deps = gcc", "  description = CC $short",
         "rule pcc", f'  command = {cache}"$clang" $pflags $lang -MMD -MF $out.d -c "$in" -o $out', "  depfile = $out.d",
         "  deps = gcc", "  description = CC $short",
         "rule asm", f'  command = "$clang" --target={GAME_TARGET} $defs -c "$in" -o $out', "  description = AS $short",
         "rule lib", '  command = "$lld" /lib /nologo /ignore:4221 /out:$out @$out.rsp', "  rspfile = $out.rsp",
         "  rspfile_content = $in_newline", "  description = LIB $out",
         "rule link", '  command = "$lld" /nologo /out:$out /pdb:$out.pdb /map:$out.map /debug /machine:x86 /safeseh:no /nodefaultlib:libclang_rt.ubsan_standalone.a /nodefaultlib:libclang_rt.ubsan_standalone_cxx.a '
         '/opt:noref /opt:noicf /subsystem:console /errorlimit:0 /threads:1 /base:0x10000000 /dynamicbase:no /largeaddressaware:no $libs @$out.rsp', "  rspfile = $out.rsp",
         "  rspfile_content = $in_newline", "  description = LINK $out", ""]

    def compile_one(rule, src, out, short, **vars):
        L.append(f"build {esc(out)}: {rule} {esc(src)}")
        L.append(f"  short = {short}")
        for k, v in vars.items():
            L.append(f"  {k} = {v}")

    # The game, one group of data per overlay. The parts that are always loaded form one group.
    game_objs, groups = [], []
    resident = ("main", "itcm", "dtcm", "autoload_2", "autoload_3")
    blocks = [("main", [f for m, fs in read_link_order() if m in resident for f in fs])]
    blocks += [(m, fs) for m, fs in read_link_order() if m not in resident]
    for module, files in blocks:
        groups.append(module)
        for end in ("BEGIN", "END"):
            compile_one("asm", CORE / "platform/marker.S", f"obj/mark_{module}_{end}.obj", f"{module} {end}",
                        defs=f"-DMARK_{end} -DGROUP={module}")
        game_objs.append(f"obj/mark_{module}_BEGIN.obj")
        for f in files:
            pc = GAME / (f[:-2] + "_pc.S")
            if f.endswith(".s") and pc.exists():
                compile_one("asm", pc, obj_name(f), f, defs="")
            elif f.endswith(".s") or f in REPLACED:
                continue
            else:
                cpp = f.endswith(".cpp") or f in AS_CPP
                lang = "-x c++ -std=c++98 -fcheck-new -Xclang -fno-wchar -Xclang -mno-constructor-aliases" if cpp else "-x c -std=c11"
                compile_one("gcc", GAME / f, obj_name(f), f, lang=lang + " " + FILE_FLAGS.get(f, ""))
            game_objs.append(obj_name(f))
        game_objs.append(f"obj/mark_{module}_END.obj")
    write_groups(groups)

    # Our own parts: sys_* like the game, host_* and core/hw like a normal program. The variables of sys_* and of the
    # sound belong to the state of the game (platform/state.cpp), so they lie between two markers, too.
    def parts(names):
        out = []
        for part, files in names:
            real = [HW_FOLDER[0] / (f + ".cpp") for f in files]
            out += real if part not in stubs and all(p.exists() for p in real) else [CORE / f"platform/stubs/{part}_stub.cpp"]
        return out

    for end in ("BEGIN", "END"):
        compile_one("asm", CORE / "platform/marker.S", f"obj/mark_own_{end}.obj", f"own {end}", defs=f"-DMARK_{end} -DGROUP=own")
    own = ["obj/mark_own_BEGIN.obj"]
    for src in sorted((CORE / "platform").glob("sys_*.cpp")) + sorted((CORE / "coop").glob("coop_*.cpp")) + sorted((CORE / "deluxe").glob("deluxe_*.cpp")):
        compile_one("gcc", src, f"obj/{src.stem}.obj", src.name, lang="-x c++ -std=c++14 -fno-sized-deallocation")
        if src.stem not in NOT_STATE:
            own.append(f"obj/{src.stem}.obj")
    sound = parts([("snd", ["snd", "snd_spu"])])
    own += [f"obj/{src.stem}.obj" for src in sound] + ["obj/mark_own_END.obj"]
    compile_one("pcc", BUILD / "groups.cpp", "obj/groups.obj", "groups.cpp", lang="-std=c++17")
    own.append("obj/groups.obj")
    rest = sorted((CORE / "platform").glob("host_*.cpp")) + [p for p in (CORE / "platform/state.cpp", CORE / "platform/ahead.cpp", CORE / "platform/ahead_view.cpp",
                                                                            CORE / "platform/partner_view.cpp") if p.exists()]
    rest += parts([("gfx2d", ["gfx2d"]), ("gfx3d", ["gfx3d"])])
    rest += [p for p in (HW_FOLDER[0] / "wide.cpp",) if p.exists()]
    rest += [CORE / "coop/group_host.cpp"]   # the other consoles of the minigames, outside the saved state, too
    # Online play. Not part of the saved state: its memory must not go back with the game.
    net = [CORE / "net" / f"{n}.cpp" for n in ("timeline", "session", "secure", "udp", "hub", "ports", "card", "room", "upnp", "check", "net_ahead", "net_api", "net_host")]
    net = net if all(p.exists() for p in net) else []
    rest += net
    if net:
        compile_one("pcc", CORE / "net/third_party/monocypher/monocypher.c", "obj/monocypher.obj", "monocypher.c", lang="-x c -w")
        own += ["obj/monocypher.obj"]
    own += [f"obj/{name}.obj" for name in sorted(NOT_STATE)]
    own += [f"obj/{src.stem}.obj" for src in rest]
    for src in sound + rest:
        compile_one("pcc", src, f"obj/{src.stem}.obj", src.name, lang="-std=c++17")
    compile_one("pcc", CORE / "tests/core_test.cpp", "obj/core_test.obj", "core_test.cpp", lang="-std=c++17")

    compile_one("pcc", CORE / "coop/tests/coop_test.cpp", "obj/coop_test.obj", "coop_test.cpp", lang="-std=c++17")
    compile_one("pcc", CORE / "coop/tests/mini_test.cpp", "obj/mini_test.obj", "mini_test.cpp", lang="-std=c++17")
    compile_one("pcc", CORE / "net/tests/net_core_test.cpp", "obj/net_core_test.obj", "net_core_test.cpp", lang="-std=c++17")

    everything = " ".join(game_objs + own)
    L += [f"build core.lib: lib {everything}",
          f"build core_test.exe | core_test.exe.map core_test.exe.pdb: link {everything} obj/core_test.obj",
          f"  libs = {libpath} libcmt.lib libucrt.lib libvcruntime.lib kernel32.lib dbghelp.lib oldnames.lib ws2_32.lib bcrypt.lib iphlpapi.lib user32.lib",
          f"build coop_test.exe | coop_test.exe.map coop_test.exe.pdb: link {everything} obj/coop_test.obj",
          f"  libs = {libpath} libcmt.lib libucrt.lib libvcruntime.lib kernel32.lib dbghelp.lib oldnames.lib ws2_32.lib bcrypt.lib iphlpapi.lib user32.lib",
          f"build mini_test.exe | mini_test.exe.map mini_test.exe.pdb: link {everything} obj/mini_test.obj",
          f"  libs = {libpath} libcmt.lib libucrt.lib libvcruntime.lib kernel32.lib dbghelp.lib oldnames.lib ws2_32.lib bcrypt.lib iphlpapi.lib user32.lib",
          f"build net_core_test.exe | net_core_test.exe.map net_core_test.exe.pdb: link {everything} obj/net_core_test.obj",
          f"  libs = {libpath} libcmt.lib libucrt.lib libvcruntime.lib kernel32.lib dbghelp.lib oldnames.lib ws2_32.lib bcrypt.lib iphlpapi.lib user32.lib winmm.lib",
          "build game: phony " + " ".join(game_objs), "default core_test.exe"]
    (BUILD / "build.ninja").write_text("\n".join(L) + "\n")


if __name__ == "__main__":
    main()
