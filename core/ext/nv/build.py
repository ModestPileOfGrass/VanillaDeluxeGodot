#!/usr/bin/env python3
"""Builds the graphics card features into core/build/ (64-bit Windows).

Usage: build.py [--out FOLDER]
  nsmb_gfx.windows.x86_64.dll   the extension: low delay modes. Needs nothing from outside
  nsmb_vk_layer.dll             our Vulkan layer (vk_hook.h): low delay with Vulkan needs it. Gets the free Vulkan headers with
                                fetch.py when they are not there yet (needs git and the internet once)
  nsmb_ngx.windows.x86_64.dll   DLSS and its relatives, after "fetch.py --accept-nvidia-licence".
                                Contains NVIDIA's start-up code, so it is covered by their licence and never committed

What is not there is left out, and the game says so in its options.
"""
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import build as ext  # core/ext/build.py: compiler settings shared with the other extension

out = Path(sys.argv[sys.argv.index("--out") + 1]) if "--out" in sys.argv else ext.BUILD
out.mkdir(parents=True, exist_ok=True)
ext.BUILD.mkdir(exist_ok=True)
third = ext.BUILD / "third_party"
headers, ngx = third / "vulkan-headers" / "include", third / "ngx-sdk"
if not headers.exists():
    if subprocess.run([sys.executable, str(HERE / "fetch.py"), "vulkan-headers"]).returncode:
        print("the Vulkan headers could not be fetched (git and the internet are needed): core/ext/nv/fetch.py vulkan-headers")
common = [HERE / "vk_hook.cpp", HERE.parent / "gd.cpp"]

ext.build(out / "nsmb_gfx.windows.x86_64.dll", ext.DISPLAY, [HERE / "nv_ext.cpp", HERE / "low_delay.cpp", HERE / "low_delay_vk.cpp", *common],
          ("dxguid", "advapi32", "user32"), [f"-I{headers}"] if headers.exists() else ())
if headers.exists():
    vulkan = [f"-I{headers}", "-Wno-missing-field-initializers"]
    ext.build(out / "nsmb_vk_layer.dll", ext.DISPLAY, [HERE / "layer" / "vk_layer.cpp"], (), vulkan)
    if (ngx / "include").exists():
        # rtx agent: C++ files in core/ext/rtx/ngx/ are built into the same DLL
        sources = sorted((HERE / "ngx").glob("*.cpp")) + sorted((HERE.parent / "rtx" / "ngx").glob("*.cpp"))
        if sources:
            lib = ngx / "lib" / "Windows_x86_64" / "x64" / "nvsdk_ngx_s.lib"
            ext.build(out / "nsmb_ngx.windows.x86_64.dll", ext.DISPLAY, [*sources, *common],
                      ("advapi32", "user32", "shell32", "shlwapi", "version", "ole32"),
                      [*vulkan, f"-I{ngx / 'include'}", f"-I{third / 'neural' / 'include'}", f"-I{HERE}", "-Wno-unused-function", "-Wno-unused-parameter", str(lib)])
    else:
        print("no NGX SDK: DLSS was not built")
else:
    print("no Vulkan headers: the Vulkan layer was not built")
