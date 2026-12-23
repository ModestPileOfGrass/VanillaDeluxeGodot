extends RefCounted
## Decodes Wii pictures (GX texture formats) to engine images. Plain functions, safe to call from any thread.
## d = file bytes, off = first byte of the picture.

enum { I4, I8, IA4, IA8, RGB565, RGB5A3, RGBA8, C4 = 8, C8 = 9, C14 = 10, CMPR = 14 }
const TILE_W := {I4: 8, I8: 8, IA4: 8, IA8: 4, RGB565: 4, RGB5A3: 4, RGBA8: 4, C4: 8, C8: 8, C14: 4, CMPR: 8}
const TILE_H := {I4: 8, I8: 4, IA4: 4, IA8: 4, RGB565: 4, RGB5A3: 4, RGBA8: 4, C4: 8, C8: 4, C14: 4, CMPR: 8}

static var _i4 := PackedInt32Array()
static var _i8 := PackedInt32Array()
static var _ia4 := PackedInt32Array()
static var _flip := PackedByteArray()  # order of the four 2-bit numbers in a byte turned around
static var _made := false
static var _lock := Mutex.new()


static func _tables() -> void:
	_lock.lock()
	if not _made:
		_i4.resize(16); _i8.resize(256); _ia4.resize(256); _flip.resize(256)
		for i in 16: _i4[i] = i * 17 * 0x01010101
		for i in 256:
			_i8[i] = i * 0x01010101
			_ia4[i] = (i & 15) * 17 * 0x010101 | (i >> 4) * 17 << 24
			_flip[i] = (i & 3) << 6 | (i & 12) << 2 | (i & 48) >> 2 | i >> 6
		_made = true
	_lock.unlock()


## 0xAABBGGRR of one 16 bit value.
static func rgb565(v: int) -> int:
	var r := v >> 11 & 31; var g := v >> 5 & 63; var b := v & 31
	return 0xff000000 | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2)


static func rgb5a3(v: int) -> int:
	if v & 0x8000:
		var r := v >> 10 & 31; var g := v >> 5 & 31; var b := v & 31
		return 0xff000000 | (b << 3 | b >> 2) << 16 | (g << 3 | g >> 2) << 8 | (r << 3 | r >> 2)
	var a := v >> 12 & 7
	return (a << 5 | a << 2 | a >> 1) << 24 | (v & 15) * 17 << 16 | (v >> 4 & 15) * 17 << 8 | (v >> 8 & 15) * 17


static func ia8(v: int) -> int:
	return (v >> 8) << 24 | (v & 255) * 0x010101


## Colours of a palette (format 0 IA8, 1 RGB565, 2 RGB5A3).
static func palette(d: PackedByteArray, off: int, count: int, fmt: int) -> PackedInt32Array:
	var out := PackedInt32Array()
	out.resize(count)
	for i in count:
		var v := d[off + 2 * i] << 8 | d[off + 2 * i + 1]
		out[i] = ia8(v) if fmt == 0 else rgb565(v) if fmt == 1 else rgb5a3(v)
	return out


static func byte_size(w: int, h: int, fmt: int) -> int:
	var tw: int = TILE_W.get(fmt, 4); var th: int = TILE_H.get(fmt, 4)
	return ((w + tw - 1) / tw) * ((h + th - 1) / th) * (64 if fmt == RGBA8 else 32)


static func decode(d: PackedByteArray, off: int, w: int, h: int, fmt: int, pal := PackedInt32Array()) -> Image:
	if not TILE_W.has(fmt) or off + byte_size(w, h, fmt) > d.size():
		return null
	if not _made: _tables()
	if fmt == CMPR: return _cmpr(d, off, w, h)
	var tw: int = TILE_W[fmt]; var th: int = TILE_H[fmt]
	var pw := (w + tw - 1) / tw * tw; var ph := (h + th - 1) / th * th
	var out := PackedInt32Array()
	out.resize(pw * ph)
	var p := off
	for ty in range(0, ph, th):
		for tx in range(0, pw, tw):
			for y in range(ty, ty + th):
				var o := y * pw + tx
				match fmt:
					I4, C4:
						var lut := _i4 if fmt == I4 else pal
						for i in 4:
							var v := d[p + i]
							out[o + 2 * i] = lut[v >> 4]
							out[o + 2 * i + 1] = lut[v & 15]
						p += 4
					I8, IA4, C8:
						var lut := _i8 if fmt == I8 else _ia4 if fmt == IA4 else pal
						for i in 8: out[o + i] = lut[d[p + i]]
						p += 8
					IA8:
						for i in 4: out[o + i] = d[p + 2 * i] << 24 | d[p + 2 * i + 1] * 0x010101
						p += 8
					RGB565:
						for i in 4: out[o + i] = rgb565(d[p + 2 * i] << 8 | d[p + 2 * i + 1])
						p += 8
					RGB5A3:
						for i in 4: out[o + i] = rgb5a3(d[p + 2 * i] << 8 | d[p + 2 * i + 1])
						p += 8
					C14:
						for i in 4: out[o + i] = pal[(d[p + 2 * i] << 8 | d[p + 2 * i + 1]) & 0x3fff]
						p += 8
					RGBA8:
						for i in 4:
							out[o + i] = d[p + 2 * i] << 24 | d[p + 2 * i + 1] | d[p + 32 + 2 * i] << 8 | d[p + 33 + 2 * i] << 16
						p += 8
			if fmt == RGBA8: p += 32
	var img := Image.create_from_data(pw, ph, false, Image.FORMAT_RGBA8, out.to_byte_array())
	if pw != w or ph != h: img.crop(w, h)
	return img


# CMPR is DXT1 with big-endian numbers and tiles of 2 x 2 blocks: put in the usual order, the engine does the rest.
static func _cmpr(d: PackedByteArray, off: int, w: int, h: int) -> Image:
	var pw := (w + 7) / 8 * 8; var ph := (h + 7) / 8 * 8
	var out := PackedByteArray()
	out.resize(pw * ph / 2)
	var row := pw * 2  # bytes per line of blocks
	var p := off
	for ty in range(0, ph / 4, 2):
		for tx in range(0, pw / 4, 2):
			for k in 4:
				var o := (ty + (k >> 1)) * row + (tx + (k & 1)) * 8
				out[o] = d[p + 1]; out[o + 1] = d[p]
				out[o + 2] = d[p + 3]; out[o + 3] = d[p + 2]
				out[o + 4] = _flip[d[p + 4]]; out[o + 5] = _flip[d[p + 5]]
				out[o + 6] = _flip[d[p + 6]]; out[o + 7] = _flip[d[p + 7]]
				p += 8
	var img := Image.create_from_data(pw, ph, false, Image.FORMAT_DXT1, out)
	img.decompress()
	img.convert(Image.FORMAT_RGBA8)
	if pw != w or ph != h: img.crop(w, h)
	return img
