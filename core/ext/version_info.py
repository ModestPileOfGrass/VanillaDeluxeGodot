"""Writes a small .res file with the version information of a program: name and version that Windows shows, for example when the
firewall asks. No resource compiler is needed."""
import struct


def _pad(b):
    return b + bytes(-len(b) % 4)


def _block(key, value=b"", children=(), text=False):
    head = key.encode("utf-16-le") + b"\0\0"
    body = _pad(b"\0" * 6 + head)[6:] + value
    for c in children:
        body = _pad(b"\0" * 6 + body)[6:] + c
    return struct.pack("<HHH", len(body) + 6, len(value) // 2 if text else len(value), text) + body


def version_resource(name, file, version):
    n = ([int(x) for x in version.split(".") if x.isdigit()] + [0] * 4)[:4]
    ms, ls = n[0] << 16 | n[1], n[2] << 16 | n[3]
    fixed = struct.pack("<13I", 0xFEEF04BD, 0x10000, ms, ls, ms, ls, 0x3F, 0, 0x40004, 1, 0, 0, 0)
    strings = [_block(k, v.encode("utf-16-le") + b"\0\0", text=True) for k, v in (
        ("CompanyName", "Seimy and Hero88go"), ("FileDescription", name), ("FileVersion", version), ("InternalName", file), ("OriginalFilename", file),
        ("ProductName", name), ("ProductVersion", version))]
    data = _block("VS_VERSION_INFO", fixed, [_block("StringFileInfo", children=[_block("040904b0", children=strings, text=True)], text=True),
                                            _block("VarFileInfo", children=[_block("Translation", struct.pack("<HH", 0x409, 1200))], text=True)])
    empty = struct.pack("<IIHHHHIHHII", 0, 32, 0xFFFF, 0, 0xFFFF, 0, 0, 0, 0, 0, 0)
    return empty + _pad(struct.pack("<IIHHHHIHHII", len(data), 32, 0xFFFF, 16, 0xFFFF, 1, 0, 0x30, 0x409, 0, 0) + data)
