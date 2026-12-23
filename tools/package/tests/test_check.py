"""Proves that check.py finds what it must find: spoils copies of a good package and expects a complaint each time.

    test_check.py FOLDER TEMPLATE ROM
"""
import getpass
import shutil
import struct
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
sys.dont_write_bytecode = True
import check

GOOD, TEMPLATE, ROM = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3])
rom = ROM.read_bytes()
files = check.rom_files(rom)
some = next(d for d in files.values() if len(d) > 20000 and d[0] == 0x10)
plain = check.unpack_lz77(some)


def add(name, data):
    return lambda folder: (folder / name).open("ab").write(data)


def in_pack(data):
    """Puts data in place of a script inside the exported pack, without changing any size."""
    def change(folder):
        exe = folder / "Vanilla Deluxe.exe"
        whole = bytearray(exe.read_bytes())
        pack, _ = check.read_pack(bytes(whole))
        victim = max((c for n, c in pack.items() if n.endswith((".gdc", ".gd"))), key=len)
        at = whole.rindex(victim)
        whole[at + 100:at + 100 + len(data)] = data
        exe.write_bytes(whole)
    return change


CASES = {
    "nothing changed": (None, True),
    "a ROM in the folder": (add("game.nds", rom), False),
    "a ROM with a harmless name": (lambda f: (f / "Licenses" / "Font x.txt").write_bytes(rom[:0x300000]), False),
    "save data behind the core": (add("nsmb_core.exe", b"".join(b"xy" + b"Mario2d\0" + bytes(600) for _ in range(10))), False),
    "an extra file": (add("notes.txt", b"hello"), False),
    "game data behind the extension": (add("nsmb_core.windows.x86_64.dll", b"abc" + plain[:4096]), False),
    "a packed picture behind the extension": (add("nsmb_core.windows.x86_64.dll", bytes(-(GOOD / "nsmb_core.windows.x86_64.dll").stat().st_size % 4) + some), False),
    "a piece of a game file in the pack": (in_pack(plain[4096:4096 + 256]), False),
    "the user's name in the pack": (in_pack(b"by " + getpass.getuser().encode()), False),
    "the user's name in 16-bit text": (add("nsmb_core.exe", getpass.getuser().upper().encode("utf-16-le")), False),
    "a local path": (add("Read me.txt", str(Path(__file__).resolve()).encode()), False),
    "another program instead of the engine": (lambda f: shutil.copyfile(f / "nsmb_core.exe", f / "Vanilla Deluxe.exe"), False),
    "a missing file": (lambda f: (f / "nsmb_core.exe").unlink(), False),
}
failed = 0
for name, (change, good) in CASES.items():
    with tempfile.TemporaryDirectory() as t:
        folder = Path(t) / "p"
        shutil.copytree(GOOD, folder)
        if change:
            change(folder)
        problems, _, _ = check.folder(folder, TEMPLATE, None, ROM)
        right = (not problems) == good
        failed += not right
        print("ok   " if right else "WRONG", name + ":", (problems or ["no complaint"])[0][:110].encode("ascii", "replace").decode())
print("FAILED" if failed else "OK")
sys.exit(bool(failed))
