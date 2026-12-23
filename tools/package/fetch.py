"""Gets the engine (Godot editor and Windows export template) from the official release and checks it.

    from fetch import Engine            used by package.py and compare_engines.py
    fetch.py --pin 4.9-dev1             prints a new engine.json for another official build. It reads the whole template
                                        archive once (more than 1 GB, nothing of it is kept)

engine.json is the only place with the version, the addresses and the checksums. Only official builds may go in there.
The template archive holds the templates of every system. Only the one file that is needed is taken out of it, with range
requests, and checked against template_sha256. That number comes from --pin, which compares the whole archive with the
checksum that the release publishes in SHA512-SUMS.txt.
"""
import hashlib
import io
import json
import struct
import sys
import time
import urllib.error
import urllib.request
import zipfile
import zlib
from pathlib import Path

PINNED = Path(__file__).resolve().parent / "engine.json"
# Development and beta builds are published in a second repository of the same project.
ADDRESSES = ("https://github.com/godotengine/godot/releases/download/",
             "https://github.com/godotengine/godot-builds/releases/download/")


class Problem(Exception):
    pass


def _open(url, first=None, last=None):
    head = {"User-Agent": "curl/8"}
    if first is not None:
        head["Range"] = f"bytes={first}-{last}"
    for attempt in range(4):
        try:
            answer = urllib.request.urlopen(urllib.request.Request(url, headers=head), timeout=60)
            if first is not None and answer.status != 206:
                raise Problem("the server does not send parts of a file")
            return answer
        except (urllib.error.URLError, TimeoutError) as e:
            if attempt == 3 or getattr(e, "code", 0) == 404:
                raise Problem(f"could not download {url}: {e}\nCheck the internet connection and start again.")
            time.sleep(2 + attempt * 3)


def _entry(url, wanted):
    """Finds a file in an archive's list: (start of its header, packed size, size, method, crc, size of the archive)."""
    total = int(_open(url, 0, 0).headers["Content-Range"].split("/")[1])
    base = total - 70000
    tail = _open(url, base, total - 1).read()
    end = tail.rfind(b"PK\5\6")
    count, size, start = struct.unpack("<HII", tail[end + 10:end + 20])
    if start < base:
        tail, base = _open(url, start, total - 1).read(), start
    at = start - base
    for _ in range(count):
        c = struct.unpack("<4s6H3I5H2I", tail[at:at + 46])
        if tail[at + 46:at + 46 + c[10]].decode() == wanted:
            return c[16], c[8], c[9], c[4], c[7], total
        at += 46 + c[10] + c[11] + c[12]
    raise Problem(f"{wanted} is not in {url}")


def _unpack(raw, method, size, crc):
    names, extra = struct.unpack("<HH", raw[26:30])
    body = raw[30 + names + extra:]
    data = body[:size] if method == 0 else zlib.decompressobj(-15).decompress(body)
    if len(data) != size or zlib.crc32(data) != crc:
        raise Problem("the template arrived damaged")
    return data


def _sha256(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


class Engine:
    """One official engine build, described by a file like engine.json. folder keeps the downloads."""

    def __init__(self, folder, pinned=PINNED):
        self.folder, self.pin = Path(folder), json.loads(Path(pinned).read_text())
        self.version = self.pin["version"]
        if not self.pin["release"].startswith(ADDRESSES):
            raise Problem(f"{pinned} does not name an official release")

    def template(self):
        """The Windows template, downloaded when it is not there yet."""
        path = self.folder / f"windows_release_x86_64_{self.version}.exe"
        if path.exists() and _sha256(path) == self.pin["template_sha256"]:
            return path
        print(f"  downloading the export template of Godot {self.version} (about 40 MB)", flush=True)
        url = self.pin["release"] + self.pin["templates"]
        start, packed, size, method, crc, _ = _entry(url, self.pin["template"])
        data = _unpack(_open(url, start, start + packed + 1000).read(), method, size, crc)
        if hashlib.sha256(data).hexdigest() != self.pin["template_sha256"]:
            raise Problem("the export template has a wrong checksum and was not used")
        self.folder.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        return path

    def editor(self):
        """The editor. It is only used without a window or on a hidden desktop, to import, export and test."""
        name = self.pin["editor_zip"].removesuffix(".zip")
        path, mark = self.folder / name, self.folder / (name + ".sha256")
        if path.exists() and mark.exists() and mark.read_text().strip() == _sha256(path):
            return path
        print(f"  downloading Godot {self.version} (about 70 MB)", flush=True)
        data = _open(self.pin["release"] + self.pin["editor_zip"]).read()
        if hashlib.sha512(data).hexdigest() != self.pin["editor_sha512"]:
            raise Problem("the Godot editor has a wrong checksum and was not used")
        self.folder.mkdir(parents=True, exist_ok=True)
        path.write_bytes(zipfile.ZipFile(io.BytesIO(data)).read(name))
        mark.write_text(_sha256(path))
        return path


def pin(version):
    """The text of engine.json for another official build, made from the checksums of its release."""
    for address in ADDRESSES:
        release = f"{address}{version}/"
        try:
            lines = _open(release + "SHA512-SUMS.txt").read().decode().splitlines()
            break
        except Problem:
            lines = None
    if lines is None:
        raise Problem(f"there is no official build {version} with a checksum file")
    sums = {name.strip(" *"): number for number, name in (line.split(None, 1) for line in lines if line.strip())}
    editor, archive = f"Godot_v{version}_win64.exe.zip", f"Godot_v{version}_export_templates.tpz"
    if editor not in sums or archive not in sums:
        raise Problem(f"the release {version} has no Windows editor or no templates")
    wanted = "templates/windows_release_x86_64.exe"
    start, packed, size, method, crc, total = _entry(release + archive, wanted)
    print(f"{archive}: reading all of its {total >> 20} MB", file=sys.stderr, flush=True)
    whole, keep, at, answer = hashlib.sha512(), bytearray(), 0, _open(release + archive)
    while block := answer.read(1 << 20):
        whole.update(block)
        lo, hi = max(start, at), min(start + packed + 1000, at + len(block))
        if lo < hi:
            keep += block[lo - at:hi - at]
        at += len(block)
    if at != total or whole.hexdigest() != sums[archive]:
        raise Problem(f"{archive} does not have the published checksum")
    return json.dumps({"version": version, "release": release, "editor_zip": editor, "editor_sha512": sums[editor],
                       "templates": archive, "templates_sha512": sums[archive], "template": wanted,
                       "template_sha256": hashlib.sha256(_unpack(bytes(keep), method, size, crc)).hexdigest()}, indent=1)


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] != "--pin":
        sys.exit(__doc__)
    try:
        print(pin(sys.argv[2]))
    except Problem as e:
        sys.exit(str(e))
