#!/usr/bin/env python3
"""Builds core/build/nsmb_gfx.windows.x86_64.dll: low delay modes and NVIDIA features. Needs nothing of NVIDIA.

Usage: build.py [--out FOLDER]
"""
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import build as ext  # core/ext/build.py: compiler settings shared with the other extension

out = Path(sys.argv[sys.argv.index("--out") + 1]) if "--out" in sys.argv else ext.BUILD
out.mkdir(parents=True, exist_ok=True)
ext.BUILD.mkdir(exist_ok=True)
sources = sorted(HERE.glob("*.cpp")) + [HERE.parent / "gd.cpp"]
ext.build(out / "nsmb_gfx.windows.x86_64.dll", ext.DISPLAY, sources, ("dxguid", "advapi32", "user32", "wintrust", "crypt32"))
