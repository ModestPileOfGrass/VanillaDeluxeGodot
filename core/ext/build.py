#!/usr/bin/env python3
"""Builds the engine extension (64-bit) and the game's own process (32-bit). Output goes to core/build/.

Usage: build.py [--test] [--copy-to FOLDER] [--core-lib FILE] [--fresh]
  nsmb_core.windows.x86_64.dll   the extension: NsmbCore and NsmbAdapter
  nsmb_core.exe                  the real game, from core/build/core.lib ("core/build.py core.lib" makes it)
  fake_core.exe                  test picture instead of the game, no ROM data needed
  --fresh                        compiles core/hw/gfx*.cpp and wide.cpp anew instead of taking them from core.lib
  --copy-to FOLDER               copies the two files an exported game needs beside its program
  --test                         also builds and runs the tests (adapter with a fake device, link with the fake core)

Needs clang++ with lld and the x86 and x64 libraries of Visual Studio Build Tools. CORE_CLANG can name the folder of
clang++.
"""
import os
import shutil
import subprocess
import sys
from pathlib import Path

EXT = Path(__file__).resolve().parent
sys.path.insert(0, str(EXT))              # python -I leaves it out
CORE = EXT.parent
BUILD = CORE / "build"
PRIORITY = 0x08000000 if os.name == "nt" else 0  # no console window

# Static C runtime, so players need no runtime installer.
FLAGS = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-fno-exceptions", "-fno-rtti", "-fms-runtime-lib=static",
         "-D_CRT_SECURE_NO_WARNINGS", "-DUNICODE", "-D_WIN32_WINNT=0x0A00"]
DISPLAY = ["--target=x86_64-pc-windows-msvc"]
# The game's compiler assumes a stack aligned to 16 bytes.
GAME = ["--target=i686-pc-windows-msvc", f"-I{CORE / 'hw'}", "-mstack-alignment=16", "-mstackrealign"]


def tool(name):
    folder = os.environ.get("CORE_CLANG")
    if folder:
        return str(Path(folder) / name)
    return shutil.which(name) or str(Path(r"C:\Program Files\LLVM\bin") / (name + ".exe"))


def run(cmd):
    p = subprocess.run([str(c) for c in cmd], creationflags=PRIORITY, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if p.stdout.strip():
        print(p.stdout.strip())
    if p.returncode:
        sys.exit(f"failed: {Path(cmd[-1]).name if cmd else ''}")


def make_room(out):
    """A file that a running program has open cannot be overwritten, but it can be renamed."""
    for old in out.parent.glob(out.name + ".old*"):
        try:
            old.unlink()
        except OSError:
            pass
    if out.exists():
        try:
            out.unlink()
        except OSError:
            out.rename(out.with_name(f"{out.name}.old{os.getpid()}"))


def build(out, target, sources, libs=(), extra=()):
    """Links in core/build/link and moves the result when it is complete, so a failed build keeps the old file."""
    (BUILD / "link").mkdir(exist_ok=True)
    new = BUILD / "link" / out.name
    kind = ["-shared"] if out.suffix == ".dll" else []
    run([tool("clang++"), *target, *FLAGS, *kind, "-fuse-ld=lld", *sources, *extra, *[f"-l{l}" for l in libs], "-o", new])
    make_room(out)
    new.replace(out)
    print("built", out.name)


HOST = [EXT / "host" / f for f in ("core_host.cpp", "host_step.cpp", "host_lists.cpp")] + [EXT / "link_win.cpp"]
QUIET = ["-Wl,/subsystem:windows", "-Wl,/entry:mainCRTStartup"]  # a program that never gets a console window


def version_file():
    """What Windows shows about nsmb_core.exe, for example when the firewall asks whether it may use the network."""
    from version_info import version_resource
    version = (CORE.parent / "tools/package/VERSION").read_text(encoding="utf-8").strip()
    out = BUILD / "link" / "nsmb_core.res"
    out.write_bytes(version_resource("Vanilla Deluxe", "nsmb_core.exe", version))
    return out


def build_game(lib):
    """Links the objects listed in core.lib one by one, with the same settings and in the same order as core_test.exe in
    core/build.py. The game finds its modules by their place between marker objects, and a linker that takes the files
    straight out of a library uses another order."""
    folder = BUILD / "link" / "objects"
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    # Taken out of the library, because the loose files in core/build/obj may belong to another build by now.
    archive = tool("llvm-ar")
    names = subprocess.run([archive, "t", str(lib)], creationflags=PRIORITY, capture_output=True, text=True, check=True).stdout.split()
    names = [Path(n.replace("\\", "/")).name for n in names]
    if len(set(names)) != len(names):
        sys.exit("core.lib has two objects with the same name")
    # Libraries in this format list their objects backwards. The marker objects tell which way is right.
    first, last = "mark_main_BEGIN.obj", "mark_main_END.obj"
    if first not in names or last not in names:
        sys.exit("core.lib has no marker objects")
    if names.index(first) > names.index(last):
        names.reverse()
    subprocess.run([archive, "x", str(lib)], cwd=folder, creationflags=PRIORITY, check=True)
    fresh = []
    if "--fresh" in sys.argv:
        fresh = [CORE / "hw" / f for f in ("gfx2d.cpp", "gfx3d.cpp", "wide.cpp")]
        names = [n for n in names if Path(n).stem not in ("gfx2d", "gfx3d", "wide")]
    listing = BUILD / "link" / "nsmb_core.rsp"
    listing.write_text("\n".join(f'"{folder / n}"' for n in names))
    build(BUILD / "nsmb_core.exe", GAME, [*HOST, EXT / "host" / "host_ahead.cpp", EXT / "host" / "host_partner.cpp", EXT / "host" / "classic_feed.cpp", *fresh, version_file()], ("dbghelp", "oldnames", "ws2_32", "bcrypt", "iphlpapi", "user32"), [f"-Wl,@{listing}", "-Wl,/debug", *QUIET,
          "-Wl,/base:0x10000000", "-Wl,/dynamicbase:no", "-Wl,/largeaddressaware:no", "-Wl,/safeseh:no", "-Wl,/opt:noref",
          "-Wl,/opt:noicf"])


def argument(name):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv[:-1] else None


def main():
    BUILD.mkdir(exist_ok=True)
    pads = [CORE / "input" / f for f in ("gc_protocol.cpp", "gc_adapter.cpp", "usb_win.cpp", "fast_input.cpp")]
    usb = ("setupapi", "hid", "winusb", "ole32", "advapi32", "user32")
    link = [EXT / f for f in ("link_client.cpp", "link_show.cpp", "link_win.cpp")] + [CORE / "platform" / f for f in ("ahead_view.cpp", "partner_view.cpp")]
    build(BUILD / "nsmb_core.windows.x86_64.dll", DISPLAY, [EXT / "nsmb_core.cpp", EXT / "gd.cpp",
          CORE / "platform" / "host_save.cpp", CORE / "hw" / "snd_out.cpp", CORE / "hw" / "snd_out_win.cpp", *link, *pads], usb)
    build(BUILD / "fake_core.exe", GAME, [EXT / "fake_core.cpp", *HOST], extra=QUIET)
    lib = Path(argument("--core-lib") or BUILD / "core.lib")
    if lib.exists():
        build_game(lib)
    else:
        print("core.lib is not there yet: nsmb_core.exe was not built")
    if argument("--copy-to"):
        folder = Path(argument("--copy-to"))
        for name in ("nsmb_core.windows.x86_64.dll", "nsmb_core.exe"):
            if (BUILD / name).exists():
                shutil.copy2(BUILD / name, folder / name)
                print("copied", name)
    if "--test" in sys.argv:
        build(BUILD / "test_gc.exe", DISPLAY, [CORE / "input" / "tests" / "test_gc.cpp", *pads[:2]])
        run([BUILD / "test_gc.exe"])
        build(BUILD / "test_link.exe", DISPLAY, [EXT / "tests" / "test_link.cpp", *link])
        run([BUILD / "test_link.exe", BUILD / "fake_core.exe"])


if __name__ == "__main__":
    main()
