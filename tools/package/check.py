"""Checks a finished package: nothing from a Nintendo game, no names, no local paths, no missing runtime.

    check.py FOLDER_OR_ZIP TEMPLATE [--rom FILE] [--forbid WORD ...]     check a finished build again

package.py runs the same check on every build. With a ROM it also compares every file with the files inside that ROM.
"""
import hashlib
import ctypes as C
import getpass
import io
import os
import re
import socket
import struct
import sys
import tempfile
import zipfile
from pathlib import Path

EXPECTED = {"Vanilla Deluxe.exe", "nsmb_core.exe", "nsmb_core.windows.x86_64.dll", "nsmb_gfx.windows.x86_64.dll",
            "nsmb_vk_layer.dll", "Read me.txt"}
# Files by NVIDIA that a package with DLSS holds: exactly these, signed by them, and nobody else's build of the same name
NVIDIA = {"nvngx_dlss.dll": "d00b5b0ab29c3ca101b70c3a5ecb3a01b7ef33766a3383a28a18623083e6123e",
          "nvngx_dlssnr.dll": "2bc19bc09a7b89dd44f73e2ac0108fcc586e2154bdd0830f242f4f040e28789f"}
# Without this file the game cannot find out how it looks from the internet, and two homes do not find each other
ONLINE = "scripts/net/online.cfg"
LICENSES = re.compile(r"Licenses/[\w ]+\.txt$")

# Only these libraries may be needed. All of them are part of Windows 10 and 11, none is the Visual C++ runtime.
WINDOWS = {n + ".dll" for n in """advapi32 avrt bcrypt cfgmgr32 combase comctl32 comdlg32 crypt32 d3d11 d3d12 dbghelp dinput8
    dnsapi dwmapi dwrite dxgi gdi32 hid imm32 iphlpapi kernel32 mfplat mfreadwrite msimg32 msvcrt ntdll ole32 oleaut32 opengl32
    powrprof propsys psapi runtimeobject sapi setupapi shcore shell32 shlwapi user32 usp10 uxtheme uiautomationcore version
    winmm winusb wintrust ws2_32 wsock32 xinput9_1_0 synchronization""".split()} | {"winspool.drv"}
WINDOWS_PARTS = re.compile(r"api-ms-win-(core|security|shcore|eventing)-[\w-]+\.dll$")

# The first bytes of the file kinds inside a DS game, and of a DS ROM and its save.
MAGIC = {
    "packed Wii or Wii U file": b"Yaz0\0", "Wii U archive": b"SARC\0\x14\xfe\xff", "Wii U model": b"FRES\x03", "Wii U texture": b"Gfx2\0\0\0\x20",
    "DS cartridge logo": bytes.fromhex("24ffae51699aa2213d84820a84e409ad"),
    "header of the game": b"NEW MARIO\0\0\0A2D",
    "sound archive": b"SDAT\xff\xfe", "sequence": b"SSEQ\xff\xfe", "instrument bank": b"SBNK\xff\xfe", "wave archive": b"SWAR\xff\xfe",
    "stream": b"STRM\xff\xfe", "file archive": b"NARC\xfe\xff", "model": b"BMD0\xff\xfe", "texture": b"BTX0\xff\xfe",
    "animation": b"BCA0\xff\xfe", "tiles": b"RGCN\xff\xfe", "palette": b"RLCN\xff\xfe", "tile map": b"RCSN\xff\xfe",
    "font": b"RTFN\xff\xfe", "save data": b"Mario2d\0",
}
# File kinds that may be in the game's pack. A picture, a sound or an unknown kind fails the check.
PACKED = re.compile(r"\.(gdc?|gde|gdextension|remap|scn|tscn|gdshader|gdshaderinc|json|uid|cfg|import|glsl|res|fontdata|ttf|binary|txt)$|"
                    r"/uid_cache\.bin$|^project\.binary$|/global_script_class_cache\.cfg$|"
                    r"^\.godot/shader_cache/\w+/[0-9a-f]{64}/[0-9a-f]{40}\.vulkan\.cache$|^data/shaders\.zip$")   # finished shaders of our own and the engine's
SHADER = re.compile(r"^\w+/[0-9a-f]{64}/[0-9a-f]{40}\.vulkan\.cache$")    # all that may be in data/shaders.zip, first bytes GDSC


def words_to_forbid(extra):
    """Names of this PC and its user. Short or common ones would only make false alarms."""
    words = {getpass.getuser(), os.environ.get("USERNAME", ""), os.environ.get("COMPUTERNAME", ""), socket.gethostname(),
             Path.home().name, *extra}
    return {w for w in words if len(w) > 3 and w.lower() not in ("user", "users", "admin", "administrator", "runneradmin", "default")}


def find_words(data, words):
    """The words in 8-bit and 16-bit text, upper and lower case alike."""
    low, out = data.lower(), []
    for w in words:
        for kind, code in (("", "utf-8"), (" (16-bit)", "utf-16-le")):
            for part in {w, w.replace("\\", "/")}:
                at = low.find(part.lower().encode(code))
                if at >= 0:
                    near = data[max(0, at - 30):at + 60]
                    out.append(f'"{w}"{kind} at {at:#x}: {near.decode("latin-1").encode("ascii", "replace").decode()!r}')
                    break
    return out


def read_pack(exe):
    """Files of the pack at the end of an exported game: {name: bytes}. Knows the formats of Godot 4."""
    if exe[-4:] != b"GDPC":
        raise ValueError("no pack at the end of the program")
    size, = struct.unpack("<Q", exe[-12:-4])
    start = len(exe) - 12 - size
    pack = exe[start:-12]
    magic, form, *_ = struct.unpack("<4s4I", pack[:20])
    if magic != b"GDPC" or form not in (2, 3, 4):
        raise ValueError(f"unknown pack format {form}")
    flags, base = struct.unpack("<IQ", pack[20:32])
    if flags & 1:
        raise ValueError("the pack is encrypted and cannot be checked")
    if not flags & 2:
        base -= start
    at = 32 + 64
    if form >= 3:
        at, = struct.unpack("<Q", pack[32:40])
        if not flags & 2:
            at -= start
    count, = struct.unpack("<I", pack[at:at + 4])
    at += 4
    out = {}
    for _ in range(count):
        n, = struct.unpack("<I", pack[at:at + 4])
        name = pack[at + 4:at + 4 + n].rstrip(b"\0").decode()
        offset, length = struct.unpack("<QQ", pack[at + 4 + n:at + 20 + n])
        out[name.removeprefix("res://")] = pack[base + offset:base + offset + length]
        at += 4 + n + 16 + 16 + 4
    return out, start


def imports(data):
    """Names of the libraries a Windows program needs (normal and delayed)."""
    pe, = struct.unpack("<I", data[60:64])
    sections, = struct.unpack("<H", data[pe + 6:pe + 8])
    opt, wide = pe + 24, struct.unpack("<H", data[pe + 24:pe + 26])[0] == 0x20b
    first = opt + struct.unpack("<H", data[pe + 20:pe + 22])[0]
    table = [struct.unpack("<4I", data[first + i * 40 + 8:first + i * 40 + 24]) for i in range(sections)]

    def file(address):
        for size, va, raw_size, raw in table:
            if va <= address < va + max(size, raw_size):
                return raw + address - va
        raise ValueError("bad address in the program")

    def text(address):
        at = file(address)
        return data[at:data.index(b"\0", at)].decode("ascii").lower()

    out, folders = set(), opt + (112 if wide else 96)
    for index, step, field in ((1, 20, 12), (13, 32, 4)):
        address, = struct.unpack("<I", data[folders + index * 8:folders + index * 8 + 4])
        at = file(address) if address else None
        while at:
            name, = struct.unpack("<I", data[at + field:at + field + 4])
            if not name:
                break
            out.add(text(name))
            at += step
    return out


# ---------------------------------------------------------------- comparison with a ROM
def rom_files(rom):
    """{name or number: bytes} of the files inside a DS ROM. The program code is not one of them."""
    fat, fat_size = struct.unpack("<II", rom[0x48:0x50])
    arm9_overlays = struct.unpack("<I", rom[0x54:0x58])[0] // 32  # overlays are the first files: program code
    out = {}
    for i in range(arm9_overlays, fat_size // 8):
        a, b = struct.unpack("<II", rom[fat + i * 8:fat + i * 8 + 8])
        out[i] = rom[a:b]
    return out


class RomCompare:
    """Finds pieces of 32 bytes that also exist in a file of the ROM. Pieces with little in them (zeros, ramps) do not
    count. Program code is not compared: the core contains the decompiled program, see docs/BUILDING.md."""
    PIECE = 32
    FACTORS = (0x9E3779B97F4A7C15, 0xC2B2AE3D27D4EB4F, 0x165667B19E3779F9, 0xD6E8FEB86659FD93)

    def __init__(self, path):
        import numpy
        self.np = numpy
        rom = Path(path).read_bytes()
        self.names, rows, owner = [], [], []
        files = list(rom_files(rom).items()) + [("banner", self._banner(rom))]
        # The files inside the archive are packed (LZ77), so unpacked data would look different: compare that as well.
        for number, data in files:
            self.names.append(number)
            for piece in {bytes(data), unpack_lz77(data)}:
                n = len(piece) // self.PIECE
                if n:
                    a = numpy.frombuffer(piece[:n * self.PIECE], numpy.uint8).reshape(n, self.PIECE)
                    good = self._rich(a)
                    rows.append(a[good])
                    owner.append(numpy.full(int(good.sum()), len(self.names) - 1))
        keys, owner = self._keys(numpy.concatenate(rows).reshape(-1).view(numpy.uint64))[::4], numpy.concatenate(owner)
        self.keys, first = numpy.unique(keys, return_index=True)
        self.owner = owner[first]

    def _keys(self, words):
        """One 64-bit number for each piece of four words, for every place where a piece can start."""
        out = self.np.zeros(max(0, len(words) - 3), self.np.uint64)
        for i, factor in enumerate(self.FACTORS):
            out += words[i:len(words) - 3 + i] * self.np.uint64(factor)
        return out ^ out >> self.np.uint64(29)

    @staticmethod
    def _banner(rom):
        at, = struct.unpack("<I", rom[0x68:0x6c])
        return rom[at:at + 0x840]

    def _rich(self, a):
        """More than 12 different bytes in the piece, not only numbers that count up and no 16-bit text."""
        np = self.np
        s, words = np.sort(a, axis=1), np.ascontiguousarray(a).view(np.uint16)
        up = words[:, 1:] - words[:, :-1]
        text = ((a[:, ::2] == 0).all(axis=1)) | ((a[:, 1::2] == 0).all(axis=1))   # 16-bit text, such as the game's title
        return ((s[:, 1:] != s[:, :-1]).sum(axis=1) > 11) & (up != up[:, :1]).any(axis=1) & ~text

    def find(self, data):
        """[(place, file)] of all pieces, at every place of the data."""
        out = []
        for shift in range(8):
            words = self.np.frombuffer(data, self.np.uint64, (len(data) - shift) // 8, shift) if len(data) >= shift + self.PIECE else []
            if not len(words):
                continue
            keys = self._keys(words)
            place = self.np.searchsorted(self.keys, keys)
            place[place == len(self.keys)] = 0
            for i in self.np.nonzero(self.keys[place] == keys)[0]:
                out.append((shift + int(i) * 8, self.names[self.owner[place[i]]]))
        return sorted(out)


class FolderCompare(RomCompare):
    """The same for a folder with the files of another game, of any size: the package is kept in memory and the folder is
    read once. Yaz0 files (.szs) are compared packed and unpacked."""

    def __init__(self, pieces, library):
        import numpy
        self.np, self.pieces, self.library, self.read = numpy, [(n, d) for n, d in pieces.items() if len(d) >= 40], library, 0
        keys, owner = [], []
        for number, (_, data) in enumerate(self.pieces):
            for shift in range(8):
                k = self._keys(numpy.frombuffer(data, numpy.uint64, (len(data) - shift) // 8, shift))
                keys.append(k)
                owner.append(numpy.full(len(k), number, numpy.int32))
        keys, owner = numpy.concatenate(keys), numpy.concatenate(owner)
        self.keys, first = numpy.unique(keys, return_index=True)
        self.owner = owner[first]

    def _unpack(self, data):
        if data[:4] != b"Yaz0":
            return None
        size = int.from_bytes(data[4:8], "big")
        out = C.create_string_buffer(size)
        self.library.yaz0.restype = C.c_uint64
        done = self.library.yaz0(data, C.c_uint64(len(data)), out, C.c_uint64(size))
        return self.np.frombuffer(out, self.np.uint8)[:done]

    def against(self, folder):
        """{name of a piece: [file of the folder, ...]}"""
        np, out = self.np, {}
        for file in sorted(p for p in Path(folder).rglob("*") if p.is_file()):
            packed = file.read_bytes()
            for data in (np.frombuffer(packed, np.uint8), self._unpack(packed)):
                if data is None:
                    continue
                self.read += len(data)
                for at in range(0, len(data), 1 << 24):
                    rows = data[at:at + (1 << 24)]
                    rows = rows[:len(rows) // 32 * 32].reshape(-1, 32)
                    if not len(rows):
                        continue
                    words = np.ascontiguousarray(rows).view(np.uint64)
                    keys = np.zeros(len(rows), np.uint64)
                    for i, factor in enumerate(self.FACTORS):
                        keys += words[:, i] * np.uint64(factor)
                    keys ^= keys >> np.uint64(29)
                    place = np.searchsorted(self.keys, keys)
                    place[place == len(self.keys)] = 0
                    same = np.nonzero(self.keys[place] == keys)[0]
                    if len(same):
                        for i in same[self._rich(rows[same])]:
                            out.setdefault(self.pieces[self.owner[place[i]]][0], []).append(file.relative_to(folder).as_posix())
        return out


def _lz77(data, at, size):
    """(unpacked bytes, bytes read). Stops early when the data is not packed that way."""
    out = bytearray()
    try:
        while len(out) < size:
            flags = data[at]
            at += 1
            for bit in range(8):
                if len(out) >= size:
                    break
                if flags & 0x80 >> bit:
                    a, b = data[at], data[at + 1]
                    at += 2
                    back, count = ((a & 15) << 8 | b) + 1, (a >> 4) + 3
                    piece = out[-back:len(out) - back + count] if back <= len(out) else out[len(out) + 1]  # stops here
                    while len(piece) < count:
                        piece = piece + piece
                    out += piece[:count]
                else:
                    out.append(data[at])
                    at += 1
    except IndexError:
        pass
    return bytes(out[:size]), at


def unpack_lz77(data):
    at = 4 if data[:4] == b"LZ77" else 0
    if len(data) < at + 4 or data[at] != 0x10:
        return bytes(data)
    size = int.from_bytes(data[at + 1:at + 4], "little")
    plain, _ = _lz77(data, at + 4, size)
    return plain if len(plain) == size else bytes(data)


def packed_blocks(data):
    """Places of data in the DS's own packing (LZ77, type 0x10) that unpack to whole tiles: pictures in a program."""
    out, end = [], 0
    for m in re.finditer(rb"\x10[\x00-\xff]{2}\x00", data):
        at, size = m.start(), int.from_bytes(m[0][1:4], "little")
        if at % 4 or at < end or size < 1024 or size % 32:
            continue
        piece = data[at:at + size + size // 8 + 4]
        plain, used = _lz77(piece, 4, size)
        if len(plain) == size and used < size * 0.9 and len(set(plain)) > 12:
            out.append((at, size))
            end = at + used
    return out


# ---------------------------------------------------------------- all together
def folder(path, template, staged=None, rom=None, forbid=(), project=None, compare_with=(), yaz0=None, theirs=()):
    """(problems, open points, notes) of a finished folder. staged: names of the project files that may be in the pack.
    compare_with: folders with files of other games, yaz0: the library made of yaz0.c.
    project: their folder. Scripts are compressed in the pack, so their text is checked there.
    theirs: names of the files for DLSS that belong in this package.
    Open points are game data that comes with the decompiled source in nsmb_core.exe. Only a test build may have them."""
    path, problems, open_points, notes = Path(path), [], [], []
    words = words_to_forbid(forbid)
    paths = {":\\Users\\", ":\\\\Users\\\\", "/home/", str(Path(__file__).resolve().parents[2])}
    official = Path(template).read_bytes()
    known = {w for w in paths if not find_words(official, {w})}
    compare = RomCompare(rom) if rom else None
    pieces = {}
    names = {f.relative_to(path).as_posix(): f for f in path.rglob("*") if f.is_file()}
    for name in sorted((EXPECTED | set(theirs)) - set(names)):
        problems.append(f"{name} is missing")
    for name, file in names.items():
        if name not in EXPECTED and name not in theirs and not LICENSES.match(name):
            problems.append(f"{name} does not belong in the package")
        data = file.read_bytes()
        if name in NVIDIA:
            if hashlib.sha256(data).hexdigest() != NVIDIA[name]:
                problems.append(f"{name} is not the file that NVIDIA published")
            notes.append(f"{name}: NVIDIA's own file, {len(data) >> 20} MB")
            continue  # their text, not ours
        if data[:2] == b"MZ":
            wrong = sorted(n for n in imports(data) - WINDOWS if not WINDOWS_PARTS.match(n))
            if wrong:
                problems.append(f"{name} needs libraries that are not part of Windows: {', '.join(wrong)}")
        if name == "Vanilla Deluxe.exe":
            try:
                pack, start = read_pack(data)
            except (ValueError, struct.error) as e:
                problems.append(f"{name}: {e}")
                continue
            same = sum(1 for a, b in zip(range(0, start, 4096), range(0, len(official), 4096)) if data[a:a + 4096] == official[b:b + 4096])
            if same < 0.97 * (len(official) // 4096):
                problems.append(f"{name} is not the official engine ({same} of {len(official) // 4096} blocks are the same)")
            notes.append(f"{name}: official engine, {len(pack)} project files, {sum(map(len, pack.values())) >> 10} KB")
            if staged is None or ONLINE in staged:
                if not re.search(rb'^stun=\["[^"]+:\d+"', pack.get(ONLINE, b""), re.M):
                    problems.append(f"the pack has no {ONLINE} with a server for connections between two homes")
            for inner, content in pack.items():
                if not PACKED.search(inner):
                    problems.append(f"the pack holds {inner}, a kind of file that is not allowed")
                if re.search(r"(^|/)(tests?|port_tests|legado|pruebas_melonds|core/(game|hw|build))(/|_|\.|$)", inner):
                    problems.append(f"the pack holds {inner}, which is test data or source")
                pieces[f"{name}: {inner}"] = content
                if inner == "data/shaders.zip":     # looked into like everything else
                    with zipfile.ZipFile(io.BytesIO(content)) as z:
                        for part in z.namelist():
                            if part.endswith("/"):
                                continue
                            if not SHADER.search(part) or z.read(part)[:4] != b"GDSC":
                                problems.append(f"{inner} holds {part}, which is not a finished shader")
                            pieces[f"{name}: {inner}: {part}"] = z.read(part)
            if staged is not None:
                bases = {re.sub(r"\.(gd|tscn|json|gdextension|gdshader|gdshaderinc|ttf|glsl|cfg)$", "", s) for s in staged}
                for inner in pack:
                    plain = re.sub(r"\.(remap|import|uid)$", "", inner)
                    if not inner.startswith(".godot/") and inner not in ("project.binary", "data/shaders.zip") and re.sub(r"\.\w+$", "", plain) not in bases:
                        problems.append(f"the pack holds {inner}, which is not one of the project's files")
            pieces[name + " (end of the program)"] = data[min(start, max(0, start - (64 << 10))):start]
        else:
            pieces[name] = data
    for name in staged if project else ():
        if name != "export_presets.cfg":     # never exported, and it names the folder of the export template
            pieces["project file " + name] = (Path(project) / name).read_bytes()
    for name, data in pieces.items():
        if name.startswith("Licenses/Godot"):
            continue  # the engine's own text, names its authors
        problems += [f"{name} has {hit}" for hit in find_words(data, words | known)]
        for kind, magic in MAGIC.items():
            if data.count(magic) > (3 if kind == "save data" else 0):  # our programs write that word, a save has it 10 times
                problems.append(f"{name} has the mark of game data: {kind}")
        if compare:
            hits = compare.find(data)
            if hits:
                where = ", ".join(f"file {n} at {a:#x}" for a, n in hits[:4])
                many = len(hits)
                if name == "nsmb_core.exe":
                    open_points.append(f"{name}: {many} pieces of 32 bytes are also in files of the ROM ({where})")
                else:
                    problems.append(f"{name} has {many} pieces of game files: {where}")
        packed = packed_blocks(data)
        if packed:
            text = f"{len(packed)} packed pictures ({sum(s for _, s in packed) >> 10} KB unpacked), the first at {packed[0][0]:#x}"
            if name == "nsmb_core.exe":
                open_points.append(f"{name} holds {text}. They are part of the decompiled source")
            else:
                problems.append(f"{name} holds {text}")
    for other in compare_with:
        mine = FolderCompare({n: d for n, d in pieces.items() if not n.startswith("Licenses/Godot")}, C.CDLL(str(yaz0)))
        hits = mine.against(other)
        for name, where in hits.items():
            problems.append(f"{name} has {len(where)} pieces of files of another game: {', '.join(sorted(set(where))[:4])}")
        notes.append(f"compared with the folder {Path(other).name}: {mine.read >> 20} MB")
    notes.append("compared with the files of the ROM" if compare else "no --rom given: only marks and file kinds were checked, not a full comparison")
    return problems, open_points, notes


def main():
    a = sys.argv[1:]
    if len(a) < 2:
        sys.exit(__doc__)
    rom = a[a.index("--rom") + 1] if "--rom" in a else None
    forbid = [a[i + 1] for i, x in enumerate(a) if x == "--forbid"]
    with tempfile.TemporaryDirectory() as t:
        path = Path(a[0])
        if path.suffix == ".zip":
            zipfile.ZipFile(path).extractall(t)
            path = next(Path(t).iterdir())
        problems, open_points, notes = folder(path, a[1], None, rom, forbid)
    print("\n".join(notes + ["OPEN: " + p for p in open_points] + ["PROBLEM: " + p for p in problems]) +
          ("\nFAILED" if problems else "\nOK for tests only" if open_points else "\nOK"))
    sys.exit(bool(problems))


if __name__ == "__main__":
    main()
