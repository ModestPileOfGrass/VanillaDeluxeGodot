#!/usr/bin/env python3
"""Builds the game that players get, from a clean checkout to one folder and one zip.

Usage: py -3.12 tools/package/package.py [options]
  --out FOLDER      where the finished folder and the zip go (default: core/build/package/out)
  --name NAME       name of both (default: VanillaDeluxe-VERSION)
  --start SCENE     first scene: a res:// path, "menus" (scenes/ui/main.tscn, default) or "simple" (choose a ROM, play)
  --version TEXT    version number (default: tools/package/VERSION)
  --rom FILE        your own ROM: the check compares every finished file with the files inside it
  --compare FOLDER  files of another game (for example of a Wii U disc): no piece of them may be in the build. Can be used
                    several times
  --forbid WORD     one more word that must not be in any file, for example a real name (can be used several times)
  --engine FILE     another engine than tools/package/engine.json (fetch.py --pin VERSION writes such a file)
  --jobs N          compile jobs at the same time (default 2)
  --no-zip          only the folder
  --keep-core       uses the native programs of the last run instead of compiling
  --dlss FOLDER     adds DLSS. The folder is core/build/third_party after "core/ext/nv/fetch.py --accept-nvidia-licence": whoever
                    uses it has accepted NVIDIA's RTX SDKs License. Their texts go into Licenses
  --dlss5           also adds NVIDIA's DLSS 5 library (266 MB) from that folder. Only inside the whole game: their licence does
                    not allow to hand it out alone
  --test-build      goes on although nsmb_core.exe holds small packed pictures that are part of the decompiled source.
                    For the project's own testers only. Without it the build stops there, see docs/BUILDING.md

Steps: check the tools, download Godot and its export template (official release, checksums), compile the core
library, the core process and the extension, copy the project, import, export, check the result.
Everything between goes to core/build/package/, which Git ignores. Nothing else on the PC is changed.
See docs/BUILDING.md.
"""
import argparse
import datetime
import hashlib
import importlib.util
import json
import os
import re
import runpy
import shlex
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True
import check
import fetch

ROOT = HERE.parent.parent
CORE = ROOT / "core"
WORK = CORE / "build" / "package"
STAGE = WORK / "stage"
QUIET = 0x08000000 if os.name == "nt" else 0  # no console window

GAME_EXE = "Vanilla Deluxe.exe"
NATIVE = ("nsmb_core.exe", "nsmb_core.windows.x86_64.dll")
# Low delay with Vulkan. The game starts and plays without them. The project loads the first one before Vulkan starts.
GRAPHICS = ("nsmb_gfx.windows.x86_64.dll", "nsmb_vk_layer.dll")
# NVIDIA's part, only with --dlss: our library with their start-up code, their DLSS, and their DLSS 5 with --dlss5
NGX, DLSS, DLSS5 = "nsmb_ngx.windows.x86_64.dll", "nvngx_dlss.dll", "nvngx_dlssnr.dll"
PLACES = {DLSS: "streamline/bin/" + DLSS, DLSS5: "neural/lib/Windows_x86_64/rel/" + DLSS5}
GFX = "scripts/core/gfx/nsmb_gfx.gdextension"
STARTS = {"menus": "res://scenes/ui/main.tscn", "simple": "res://package/start.tscn"}

# What an exported game needs from the project. Everything else (older sources, tools, tests, recordings) stays out.
PARTS = ("project.godot", "export_presets.cfg", "scenes", "scripts", "data")
LEAVE_OUT = re.compile(r"(^|/)(tests?|native|archivo)(/|$)|^scenes/ui/(tests|pictures)\.tscn$|^data/spritedb_cache\.json$"
                       r"|\.import$|~$|\.tmp$")


class Stop(Exception):
    """A problem that the person at the keyboard can solve."""


def say(text):
    print(text, flush=True)


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


# ---------------------------------------------------------------- tools
def check_tools(rom=None):
    missing = []
    if sys.version_info < (3, 11):
        missing.append("Python 3.11 or newer: https://www.python.org/downloads/")
    if os.name != "nt":
        raise Stop("The core process can only be built on Windows for now. docs/BUILDING.md lists what Linux still needs.")
    core = load(CORE / "build.py", "core_build")
    clang = core.find_clang()
    for tool in ("clang++.exe", "lld-link.exe", "llvm-ar.exe"):
        if not (clang / tool).exists():
            missing.append(f"{tool}: install LLVM 23 or newer (winget install LLVM.LLVM), or set CORE_CLANG to its bin folder")
            break
    try:
        core.find_ninja()
    except SystemExit:
        missing.append("ninja: py -m pip install ninja, or set CORE_NINJA to ninja.exe")
    libs = [Path(p) for p in core.find_libpaths()]
    for file, what in (("libcmt.lib", "MSVC x64/x86 build tools"), ("libucrt.lib", "Windows SDK"), ("kernel32.lib", "Windows SDK")):
        found = [p for p in libs if (p / file).exists()]
        if not found or not any((p.parent / "x64" / file).exists() for p in found):
            missing.append(f'{file} for x86 and x64: Visual Studio Build Tools with "Desktop development with C++" ({what})')
    if not shutil.which("git"):
        missing.append("Git, for the Vulkan headers: winget install Git.Git")
    if rom and not importlib.util.find_spec("numpy"):
        missing.append("numpy, for --rom: py -m pip install numpy")
    if missing:
        raise Stop("These tools are missing:\n  - " + "\n  - ".join(missing))


def free_space(folder, need):
    folder.mkdir(parents=True, exist_ok=True)
    free = shutil.disk_usage(folder).free
    if free < need:
        raise Stop(f"Not enough room on the disk of {folder}: {free >> 20} MB free, {need >> 20} MB needed.")


# ---------------------------------------------------------------- native code
def build_native(jobs, dlss=None):
    """The same build scripts that developers use, in a folder of their own, with source paths left out of the result."""
    paths = f"-ffile-prefix-map={CORE}=core"
    core = load(CORE / "build.py", "core_build")
    quoted = '"%s"' % paths.replace("$", "$$")
    core.GAME_FLAGS.append(quoted)
    core.PLATFORM_FLAGS.append(quoted)
    write_ninja = core.write_ninja

    def write_for_spaces(*a):
        """core/build.py writes "$in", but Ninja already puts quotes around a path with spaces."""
        write_ninja(*a)
        file = core.BUILD / "build.ninja"
        file.write_text(file.read_text().replace('"$in"', "$in"))
    core.write_ninja = write_for_spaces
    folder = WORK / "core"
    sys.argv = ["build.py", "-j", str(jobs), "--out", str(folder), "core.lib"]
    try:
        core.main()
    except SystemExit as e:
        if e.code:
            raise Stop(f"The core library was not built ({e.code}).")
    ext = load(CORE / "ext" / "build.py", "ext_build")
    ext.BUILD = WORK / "ext"
    ext.FLAGS += [paths, "-Wno-unused-command-line-argument", "-Wl,/pdbaltpath:%_PDB%", "-Wl,/Brepro"]
    # --fresh takes the picture code from the sources, core.lib may not have all of its files
    sys.argv = ["build.py", "--fresh", "--core-lib", str(folder / "core.lib")]
    try:
        ext.main()
    except SystemExit as e:
        if e.code:
            raise Stop(f"The core process or the extension was not built ({e.code}).")
    build_graphics(ext, dlss)


def build_graphics(ext, dlss=None):
    """core/ext/nv/build.py with the same compiler settings. It gets NVIDIA's own SDK only with --dlss."""
    headers = CORE / "build" / "third_party" / "vulkan-headers"
    if not (headers / "include").exists():
        p = subprocess.run([sys.executable, str(CORE / "ext" / "nv" / "fetch.py"), "vulkan-headers"], creationflags=QUIET, capture_output=True, text=True)
        if p.returncode:
            raise Stop("The Vulkan headers could not be fetched. Git and an internet connection are needed once.\n" + p.stderr[-500:])
    shutil.copytree(headers, ext.BUILD / "third_party" / "vulkan-headers", dirs_exist_ok=True, ignore=shutil.ignore_patterns(".git"))
    for part in ("ngx-sdk", "neural"):
        shutil.rmtree(ext.BUILD / "third_party" / part, ignore_errors=True)
        if dlss:
            shutil.copytree(dlss / part, ext.BUILD / "third_party" / part, ignore=shutil.ignore_patterns(DLSS5))
    sys.modules["build"] = ext
    sys.argv = ["build.py"]
    try:
        runpy.run_path(str(CORE / "ext" / "nv" / "build.py"))
    except SystemExit as e:
        if e.code:
            raise Stop(f"The graphics extension was not built ({e.code}).")
    for name in GRAPHICS + ((NGX,) if dlss else ()):
        if not (ext.BUILD / name).exists():
            raise Stop(f"{name} was not built.")


def yaz0_library():
    """The unpacker that the comparison with Wii U files needs, for this Python."""
    path = WORK / "tools" / "yaz0.dll"
    if not path.exists() or path.stat().st_mtime < (HERE / "yaz0.c").stat().st_mtime:
        ext = load(CORE / "ext" / "build.py", "ext_build")
        p = subprocess.run([ext.tool("clang++"), "--target=x86_64-pc-windows-msvc", "-O2", "-shared", "-fuse-ld=lld", "-x", "c",
                            str(HERE / "yaz0.c"), "-o", str(path)], creationflags=QUIET, capture_output=True, text=True)
        if p.returncode:
            raise Stop("The unpacker for the check was not built:\n" + p.stdout + p.stderr)
    return path


# ---------------------------------------------------------------- the project
def files_to_stage():
    for part in PARTS:
        base = ROOT / part
        if base.is_file():
            yield base, part
            continue
        for f in sorted(base.rglob("*")):
            name = f.relative_to(ROOT).as_posix()
            if f.is_file() and not LEAVE_OUT.search(name):
                yield f, name
    for f in sorted((HERE / "game").glob("*")):
        if f.name not in ("licenses.gd", "load_all.gd"):
            yield f, "package/" + f.name


CODE = (".gd", ".tscn", ".gdshader", ".gdshaderinc")


def needed(start, names):
    """The files that the start scene uses, directly or through others. A name of a class or an autoload counts as use, a
    path in quotes too. Only the older port is sorted out this way, its scripts would cost more than a second at every
    start. The rest is always needed, because it builds some of its paths at run time."""
    texts = {n: (STAGE / n).read_text(encoding="utf-8") for n in names if n.endswith(CODE)}
    owner = {m[1]: n for n, t in texts.items() if (m := re.search(r"^class_name (\w+)", t, re.M))}
    owner |= dict(re.findall(r'^(\w+)="\*?res://([^"]+)"', (STAGE / "project.godot").read_text(encoding="utf-8"), re.M))
    found = set()
    todo = [start.removeprefix("res://"), "package/report.gd", *(n for n in names if n.startswith(("scripts/core/", "scenes/core/", "data/")))]
    if not start.startswith("res://package/"):
        todo += [n for n in names if not n.startswith(("scripts/port/", "scenes/port/"))]
    while todo:
        name = todo.pop()
        if name in found:
            continue
        found.add(name)
        text = texts.get(name, "")
        if name.endswith(".gd"):
            text = re.sub(r"(^|\s)#.*", "", text)
        todo += [owner[w] for w in set(re.findall(r"\b[A-Z]\w+", text)) if w in owner]
        for path in re.findall(r'"([^"\n]+\.\w+)"', text):
            path = path[6:] if path.startswith("res://") else (Path(name).parent / path).as_posix()
            if path in names:
                todo.append(path)
    return found


def set_key(text, section, key, value):
    """Sets one line of a Godot settings file. value is written as it is."""
    head = re.search(rf"^\[{re.escape(section)}\]\n", text, re.M)
    if not head:
        return f"{text.rstrip()}\n\n[{section}]\n\n{key}={value}\n"
    end = re.search(r"^\[[^\]\"]+\]\n", text[head.end():], re.M)
    end = head.end() + end.start() if end else len(text)
    body = text[head.end():end]
    line = re.compile(rf"^{re.escape(key)}=.*\n", re.M)
    body = line.sub(lambda _: f"{key}={value}\n", body, count=1) if line.search(body) else f"\n{key}={value}{body}"
    return text[:head.end()] + body + text[end:]


def stage(start, version, build, shaders=None):
    if STAGE.exists():
        # The import cache is kept, it only depends on the files.
        for p in STAGE.iterdir():
            if p.name != ".godot":
                shutil.rmtree(p) if p.is_dir() else p.unlink()
    names, q = [], json.dumps
    for source, name in files_to_stage():
        target = STAGE / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)
        names.append(name)
    if shaders:
        shutil.copyfile(shaders, STAGE / "data" / "shaders.zip")
    for folder in {f.parent for f in STAGE.rglob(".gdignore") if ".godot" not in f.parts}:
        shutil.rmtree(folder)
    if start.startswith("res://") and not (STAGE / start[6:]).exists():
        raise Stop(f"The start scene {start} does not exist.")

    text = (STAGE / "project.godot").read_text(encoding="utf-8").replace("\r\n", "\n")
    if start in STARTS.values():
        keep = needed(start, set(names)) | {"project.godot", "export_presets.cfg"}
        for name in names:
            if name.removesuffix(".uid") not in keep:
                (STAGE / name).unlink()
        names = [n for n in names if (STAGE / n).exists()]
        text = re.sub(r'^\w+="\*?res://([^"]+)"\n', lambda m: m[0] if m[1] in keep else "", text, flags=re.M)
    if start == STARTS["simple"]:
        for key, value in (("viewport_width", 1056), ("viewport_height", 792), ("window_width_override", 0), ("window_height_override", 0)):
            text = set_key(text, "display", "window/size/" + key, value)
        text = set_key(text, "display", "window/stretch/mode", q("disabled"))
    text = re.sub(r"^\[editor_plugins\]\n(?:(?!\[)[^\n]*\n)*", "", text, flags=re.M)
    for section, key, value in (
            ("application", "run/main_scene", q(start)),
            ("application", "config/name", q("Vanilla Deluxe")),
            ("application", "config/version", q(f"{version} ({build})")),
            ("application", "config/use_custom_user_dir", "true"),
            ("application", "config/custom_user_dir_name", q("VanillaDeluxe")),
            # The engine's own log would hold folders with the player's user name. package/report.gd writes a clean one.
            ("debug", "file_logging/enable_file_logging.pc", "false"),
            ("debug", "file_logging/enable_file_logging", "false"),
            ("autoload", "VdReport", q("*res://package/report.gd"))):
        text = set_key(text, section, key, value)
    (STAGE / "project.godot").write_text(text, encoding="utf-8", newline="\n")
    return names


def stage_preset(template, version):
    """The repository's Windows preset, with the parts that belong to one build filled in."""
    text = (STAGE / "export_presets.cfg").read_text(encoding="utf-8").replace("\r\n", "\n")
    number = re.search(r'^\[preset\.(\d+)\]\n(?:(?!\[)[^\n]*\n)*?platform="Windows Desktop"', text, re.M)
    if not number:
        raise Stop("export_presets.cfg has no Windows preset.")
    n = number.group(1)
    parts = re.split(r"(?m)^(?=\[preset\.)", text)
    mine = "".join(p for p in parts if p.startswith((f"[preset.{n}]", f"[preset.{n}.options]")))
    mine = mine.replace(f"[preset.{n}]", "[preset.0]").replace(f"[preset.{n}.options]", "[preset.0.options]")
    numbers = (re.findall(r"\d+", version) + ["0"] * 4)[:4]
    for key, value in (
            ("custom_template/release", json.dumps(str(template).replace("\\", "/"))),
            ("shader_baker/enabled", "true"),       # finished shaders in the pack: a much shorter first start
            ("application/modify_resources", "true"),
            ("application/file_version", json.dumps(".".join(numbers))),
            ("application/product_version", json.dumps(".".join(numbers))),
            ("application/product_name", json.dumps("Vanilla Deluxe")),
            ("application/company_name", json.dumps("Seimy and Hero88go")),
            ("application/file_description", json.dumps("Vanilla Deluxe"))):
        mine = set_key(mine, "preset.0.options", key, value)
    filter_ = re.search(r'^include_filter="([^"]*)"', mine, re.M).group(1)
    mine = set_key(mine, "preset.0", "include_filter", json.dumps(filter_ + ",data/shaders.zip"))
    (STAGE / "export_presets.cfg").write_text(mine, encoding="utf-8", newline="\n")
    return re.search(r'^name="([^"]*)"', mine, re.M).group(1)


# Lines of the engine that do not mean that something is wrong with the package.
HARMLESS = re.compile(r"ObjectDB instances leaked|resources still in use at exit|Blender|blend|RID allocations|editor_settings"
                      r"|Leaked instance|orphan|vkEnumerate|Condition \"!EditorSettings", re.I)


def engine(exe, *args, timeout=900, screen=None):
    """Runs the editor without a window, with a settings folder of its own, away from controllers and sound.
    screen: a command put in front that gives it a screen (one nobody sees). Then it runs with the graphics card."""
    home = WORK / "home"
    home.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, APPDATA=str(home), LOCALAPPDATA=str(home), VD_MUTE="1", VD_NO_USB="1", SDL_JOYSTICK_HIDAPI="0")
    how = ["--headless"] if screen is None else ["--rendering-driver", "vulkan"]
    p = subprocess.run([*(screen or []), str(exe), *how, *map(str, args)], env=env, creationflags=QUIET, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, timeout=timeout)
    text = p.stdout.decode("utf-8", "replace")
    lines = text.splitlines()
    bad = []
    for i, line in enumerate(lines):
        if re.match(r"\s*(SCRIPT ERROR|ERROR|Parse Error)", line) and not HARMLESS.search(line):
            bad.append(line.strip() + ("  " + lines[i + 1].strip() if i + 1 < len(lines) else ""))
    return p.returncode, bad, text


def export(godot, preset, target, screen):
    say("importing the project")
    engine(godot, "--path", STAGE, "--import")          # the first pass makes the list of classes
    code, bad, text = engine(godot, "--path", STAGE, "--import")
    if not bad:
        code, bad, text = engine(godot, "--path", STAGE, "--script", HERE / "game" / "load_all.gd")
        if not bad and "loaded " not in text:
            bad = text.splitlines()[-10:]
    if bad:
        raise Stop("The project has errors:\n  " + "\n  ".join(bad[:20]))
    say("exporting")
    target.unlink(missing_ok=True)
    # Without a graphics card the engine leaves the finished shaders out and says nothing. Then every player's PC has to make
    # them at the first start, and the picture stands still for seconds. So this step needs a screen, and its result is checked.
    code, bad, text = engine(godot, "--path", STAGE, "--export-release", preset, target, screen=screen)
    if code or bad or not target.exists():
        raise Stop("The export failed:\n  " + "\n  ".join(bad[:20] or text.splitlines()[-20:]))
    baked = target.read_bytes().count(b".vulkan.cache")
    if baked < 40:
        raise Stop(f"Only {baked} finished shaders are in the program. The export needs a graphics card with Vulkan and --screen.")
    say(f"{baked} finished shaders in the program")


# ---------------------------------------------------------------- the result
def build_id():
    """Eight characters that stand for the exact content of everything that goes into the build."""
    h = hashlib.sha256()
    files = [(p, n) for p, n in files_to_stage()]
    for p in sorted(CORE.rglob("*")):
        name = p.relative_to(ROOT).as_posix()
        if p.is_file() and not name.startswith("core/build/") and "__pycache__" not in name:
            files.append((p, name))
    for p, name in files:
        h.update(name.encode() + b"\0" + hashlib.sha256(p.read_bytes()).digest())
    return h.hexdigest()[:8]


def commit():
    """The commit this checkout is at, with a + when files were changed after it. Empty without Git."""
    try:
        run = lambda *a: subprocess.run(["git", "-C", str(ROOT), *a], creationflags=QUIET, capture_output=True, text=True, check=True).stdout
        return run("rev-parse", "--short=12", "HEAD").strip() + ("+" if run("status", "--porcelain").strip() else "")
    except (OSError, subprocess.CalledProcessError):
        return ""


def read_me(version, build):
    """docs/PLAYING.md as plain text for the package."""
    text = (ROOT / "docs" / "PLAYING.md").read_text(encoding="utf-8")
    text = re.sub(r"<!--.*?-->\n?", "", text, flags=re.S)
    text = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", r"\1 (\2)", text)
    text = re.sub(r"^(#+) (.*)$", lambda m: m[2].upper() if len(m[1]) == 1 else m[2] + "\n" + "-" * len(m[2]), text, flags=re.M)
    text = re.sub(r"^\|[-| ]+\|\n", "", text, flags=re.M)
    text = re.sub(r"^\| (.*?) \| (.*?) \|$", lambda m: f"  {m[1]:<34}{m[2]}", text, flags=re.M)
    return f"Version {version}, build {build}\n\n" + text.replace("**", "").replace("`", "")


MIT = """Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation
files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy,
modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software
is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE."""


def write_licenses(godot, folder):
    folder.mkdir()
    (folder / "Vanilla Deluxe.txt").write_bytes((ROOT / "LICENSE").read_bytes() + b"\n" + (HERE / "CREDITS.txt").read_bytes())
    engine(godot, "--script", HERE / "game" / "licenses.gd", "--", folder / "Godot Engine.txt")
    if not (folder / "Godot Engine.txt").exists():
        raise Stop("The licences of the engine could not be written.")
    nv = CORE / "ext" / "nv"
    (folder / "Graphics.txt").write_text("nsmb_gfx.windows.x86_64.dll and nsmb_vk_layer.dll are our own code. They contain parts of these:\n\n"
        "1. Numbers and structures of NVAPI (Reflex), https://github.com/NVIDIA/nvapi\n"
        "Copyright (c) 2024 NVIDIA CORPORATION & AFFILIATES. All rights reserved. MIT licence:\n\n" + MIT +
        "\n\n2. AMD Anti-Lag 2, header of the SDK\n\n" + (nv / "amd" / "LICENSE.txt").read_text(encoding="utf-8", errors="replace") +
        "\n\n3. Vulkan-Headers, https://github.com/KhronosGroup/Vulkan-Headers, used under the MIT licence\n"
        "Copyright 2015-2026 The Khronos Group Inc.\n\n" + MIT + "\n", encoding="utf-8")
    for f in sorted((ROOT / "scripts").rglob("OFL.txt")):
        shutil.copyfile(f, folder / f"Font {f.parent.name}.txt")


def add_dlss(new, dlss, with_five):
    """NVIDIA's libraries beside the game, and everything their licence asks for."""
    shutil.copyfile(WORK / "ext" / NGX, new / NGX)
    shutil.copyfile(dlss / PLACES[DLSS], new / DLSS)
    if with_five:
        shutil.copyfile(dlss / PLACES[DLSS5], new / DLSS5)
    (new / "Licenses" / "NVIDIA RTX.txt").write_text(
        "NVIDIA RTX(TM). This game uses the NVIDIA DLSS SDK and the NVIDIA NGX SDK.\n"
        "This software contains source code provided by NVIDIA Corporation.\n\n"
        f"{DLSS}{' and ' + DLSS5 if with_five else ''}, and parts of {NGX}, are (c) NVIDIA Corporation and are used under the\n"
        "licence below. The same terms count for you: these files belong to this game, for use with NVIDIA graphics cards. You may\n"
        "not hand them out alone, change them or take them apart. The licence of the game's own code does not cover them.\n"
        "NVIDIA, GeForce, RTX and DLSS are trademarks of NVIDIA Corporation. NVIDIA did not make or approve this game.\n\n"
        + (dlss / "ngx-sdk" / "LICENSE.txt").read_text(encoding="utf-8", errors="replace") + "\n\n"
        + (HERE / "nvidia-dlss-third-party.txt").read_text(encoding="utf-8"), encoding="utf-8")


def write_zip(folder, path):
    path.unlink(missing_ok=True)
    now = datetime.datetime.now().timetuple()[:6]
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for f in sorted(folder.rglob("*")):
            if f.is_file():
                info = zipfile.ZipInfo(f"{folder.name}/{f.relative_to(folder).as_posix()}", now)
                info.compress_type = zipfile.ZIP_DEFLATED
                info.external_attr = 0o644 << 16
                z.writestr(info, f.read_bytes(), compresslevel=9)


def replace_folder(new, old):
    """Puts the finished folder in place. A game that still runs from the old one stops this with a clear message."""
    if old.exists():
        gone = old.with_name(old.name + ".old")
        shutil.rmtree(gone, ignore_errors=True)
        try:
            old.rename(gone)
        except OSError:
            raise Stop(f"{old} is in use. Close the game (or the folder) and start again.")
        shutil.rmtree(gone, ignore_errors=True)
    new.rename(old)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--out", type=Path, default=WORK / "out")
    p.add_argument("--name")
    p.add_argument("--start", default="menus")
    p.add_argument("--version", default=(HERE / "VERSION").read_text().strip())
    p.add_argument("--rom", type=Path)
    p.add_argument("--compare", type=Path, action="append", default=[])
    p.add_argument("--forbid", action="append", default=[])
    p.add_argument("--engine", type=Path, default=fetch.PINNED)
    p.add_argument("--jobs", type=int, default=2)
    p.add_argument("--screen", default="", help="a command that starts the program behind it on a screen of its own, for the export. "
                   "Without it the editor's window is seen for a moment")
    p.add_argument("--shaders", type=Path, help="zip of the folder user://shader_cache of a run of this very version: "
                   "what the game has made there is there from the first start on (scripts/core/gfx/gfx_shaders.gd)")
    p.add_argument("--no-zip", action="store_true")
    p.add_argument("--keep-core", action="store_true")
    p.add_argument("--dlss", type=Path)
    p.add_argument("--dlss5", action="store_true")
    p.add_argument("--test-build", action="store_true")
    o = p.parse_args()
    if o.dlss5 and not o.dlss:
        raise Stop("--dlss5 needs --dlss FOLDER.")
    for f in [PLACES[DLSS], "ngx-sdk/LICENSE.txt", "neural/include"] + ([PLACES[DLSS5]] if o.dlss5 else []):
        if o.dlss and not (o.dlss / f).exists():
            raise Stop(f"{o.dlss} has no {f}.")
    if o.rom and not o.rom.is_file():
        raise Stop(f"The ROM {o.rom} does not exist.")
    for folder in o.compare:
        if not folder.is_dir():
            raise Stop(f"The folder {folder} does not exist.")
    out, start = o.out.resolve(), STARTS.get(o.start, o.start)
    name = o.name or f"VanillaDeluxe-{o.version}"

    say("1/6 tools")
    check_tools(o.rom or o.compare)
    free_space(WORK, 1500 << 20)
    free_space(out, 400 << 20)
    official = fetch.Engine(WORK / "tools", o.engine)
    godot, template = official.editor(), official.template()

    say("2/6 native code")
    if not (o.keep_core and all((WORK / "ext" / f).exists() for f in NATIVE + GRAPHICS + ((NGX,) if o.dlss else ()))):
        build_native(o.jobs, o.dlss)

    build, here = build_id(), commit()
    say(f"3/6 project, version {o.version}, build {build}")
    names = stage(start, o.version, build, o.shaders)
    preset = stage_preset(template, o.version)
    if (STAGE / GFX).exists():
        target = STAGE / "core" / "build"
        target.mkdir(parents=True)
        (STAGE / "core" / ".gdignore").touch()
        shutil.copyfile(WORK / "ext" / GRAPHICS[0], target / GRAPHICS[0])       # the export puts it beside the program
    else:
        raise Stop(f"{GFX} is missing.")

    say("4/6 engine")
    new = WORK / "new"
    shutil.rmtree(new, ignore_errors=True)
    new.mkdir(parents=True)
    export(godot, preset, new / GAME_EXE, shlex.split(o.screen))
    for f in NATIVE + GRAPHICS:
        shutil.copyfile(WORK / "ext" / f, new / f)
    (new / "Read me.txt").write_text(read_me(o.version, build), encoding="utf-8-sig", newline="\r\n")
    write_licenses(godot, new / "Licenses")
    theirs = ()
    if o.dlss:
        add_dlss(new, o.dlss, o.dlss5)
        theirs = (NGX, DLSS, DLSS5) if o.dlss5 else (NGX, DLSS)

    say("5/6 check")
    problems, open_points, notes = check.folder(new, template, names, o.rom, o.forbid, STAGE, o.compare, yaz0_library() if o.compare else None, theirs)
    for note in notes + open_points:
        say("  " + note)
    if not o.test_build:
        problems += open_points
    if problems:
        raise Stop("This build must not be given to anyone:\n  " + "\n  ".join(problems[:40]))

    say("6/6 finish")
    out.mkdir(parents=True, exist_ok=True)
    replace_folder(new, out / name)
    if not o.no_zip:
        write_zip(out / name, out / f"{name}.zip")
    # For the people who read crash notes. This folder has local paths in it and is never given away.
    symbols = WORK / "symbols" / build
    symbols.mkdir(parents=True, exist_ok=True)
    for f in ("nsmb_core.exe", "nsmb_core.pdb"):
        source = WORK / "ext" / "link" / f if f.endswith("pdb") else WORK / "ext" / f
        if source.exists():
            shutil.copyfile(source, symbols / f)
    files = {f.relative_to(out / name).as_posix(): [f.stat().st_size, hashlib.sha256(f.read_bytes()).hexdigest()]
             for f in sorted((out / name).rglob("*")) if f.is_file()}
    (symbols / "build.json").write_text(json.dumps({"version": o.version, "build": build, "commit": here, "start": start,
        "date": datetime.datetime.now().isoformat(timespec="seconds"), "files": files}, indent=1))
    say(f"\nfolder: {out / name}  ({sum(s for s, _ in files.values()) >> 20} MB)")
    if not o.no_zip:
        say(f"zip:    {out / name}.zip  ({(out / (name + '.zip')).stat().st_size >> 20} MB)")


if __name__ == "__main__":
    try:
        main()
    except (Stop, fetch.Problem) as e:
        sys.exit(f"\nSTOPPED: {e}")
