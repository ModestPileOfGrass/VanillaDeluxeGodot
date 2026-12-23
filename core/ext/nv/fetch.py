#!/usr/bin/env python3
"""Gets the files from outside that are needed for building or running the NVIDIA features. See versions.json.

Usage: fetch.py [--accept-nvidia-licence] [--from FILE] [name ...]
  names: the entries of versions.json, default all
  --accept-nvidia-licence   you have read and accept NVIDIA's RTX SDKs License (https://github.com/NVIDIA/DLSS/blob/main/LICENSE.txt)
  --from FILE               use this already downloaded archive (its checksum is tested all the same)

Everything goes to core/build/third_party/, which git ignores. Nothing of it may be committed.
"""
import hashlib
import json
import shutil
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
TARGET = HERE.parent.parent / "build" / "third_party"


def by_git(entry, folder):
    shutil.rmtree(folder, ignore_errors=True)
    run = lambda *a, cwd=None: subprocess.run(["git", *a], cwd=cwd, check=True)
    run("clone", "-q", "--depth", "1", "-b", "v" + entry["version"], "--filter=blob:none", "--sparse", entry["git"], str(folder))
    run("sparse-checkout", "set", "--no-cone", *entry["take"], cwd=folder)


def by_zip(entry, folder, local):
    archive = Path(local) if local else TARGET / Path(entry["url"]).name
    if not archive.exists():
        print("downloading", entry["url"])
        with urllib.request.urlopen(entry["url"]) as r, open(archive, "wb") as f:
            shutil.copyfileobj(r, f)
    digest = hashlib.sha256()
    with open(archive, "rb") as f:
        while block := f.read(1 << 20):
            digest.update(block)
    if digest.hexdigest() != entry["sha256"]:
        sys.exit(f"{archive.name}: wrong checksum {digest.hexdigest()}, nothing was installed")
    shutil.rmtree(folder, ignore_errors=True)
    if "seven_zip" in entry:
        program = shutil.which("7z") or r"C:\Program Files\7-Zip\7z.exe"
        subprocess.run([program, "x", "-y", f"-o{folder}", str(archive), *entry["seven_zip"]], check=True, stdout=subprocess.DEVNULL)
        if not local:
            archive.unlink()
        return
    with zipfile.ZipFile(archive) as z:
        for name in z.namelist():
            if name.endswith("/") or ".." in name:
                continue
            for start, to in entry["build"].items():
                if name.startswith(start):
                    write(z, name, folder / to / name[len(start):])
            if name in entry["beside_the_program"]:
                write(z, name, folder / "bin" / Path(name).name)
    if not local:
        archive.unlink()


def by_file(entry, folder):
    shutil.rmtree(folder, ignore_errors=True)
    for name, wanted in entry["files"].items():
        with urllib.request.urlopen(entry["raw"] + name) as r:
            data = r.read()
        if hashlib.sha256(data).hexdigest() != wanted:
            sys.exit(f"{name}: wrong checksum, stopped")
        (folder / name).parent.mkdir(parents=True, exist_ok=True)
        (folder / name).write_bytes(data)


def write(z, name, to):
    to.parent.mkdir(parents=True, exist_ok=True)
    with z.open(name) as a, open(to, "wb") as b:
        shutil.copyfileobj(a, b)


def main():
    args = sys.argv[1:]
    local = args[args.index("--from") + 1] if "--from" in args else None
    names = [a for a in args if not a.startswith("--") and a != local]
    versions = {k: v for k, v in json.loads((HERE / "versions.json").read_text()).items() if isinstance(v, dict)}
    TARGET.mkdir(parents=True, exist_ok=True)
    for name, entry in versions.items():
        if names and name not in names:
            continue
        if "NVIDIA" in entry["licence"] and "--accept-nvidia-licence" not in args:
            print(f"{name}: left out. Read NVIDIA's licence first, then add --accept-nvidia-licence")
            continue
        folder = TARGET / name
        by_git(entry, folder) if "git" in entry else by_file(entry, folder) if "files" in entry else by_zip(entry, folder, local)
        (folder / "VERSION").write_text(entry["version"])
        print(name, entry["version"], "is in", folder.name)


if __name__ == "__main__":
    main()
