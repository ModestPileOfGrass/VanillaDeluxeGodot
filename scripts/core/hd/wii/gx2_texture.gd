extends RefCounted
## Decodes Wii U pictures (GX2 surfaces). The graphics chip keeps them in tiles that are spread over 2 pipes and 4 banks;
## this puts the pieces back in order. Written from public descriptions of the chip's addressing.

const BC1 := 0x31; const BC2 := 0x32; const BC3 := 0x33; const BC4 := 0x34; const BC5 := 0x35
const BANK_ORDER: Array[int] = [0, 1, 3, 2]


## Bits per element (a pixel, or a block of 4 x 4 pixels for the BC formats).
static func element_bits(fmt: int) -> int:
	match fmt & 0x3f:
		0x01, 0x02: return 8
		0x05, 0x06, 0x07, 0x08, 0x0a, 0x0b, 0x0c: return 16
		0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x19, 0x1a, 0x1b, 0x1c: return 32
		0x1d, 0x1e, 0x1f, 0x20: return 64
		0x22, 0x23: return 128
		BC1, BC4: return 64
		BC2, BC3, BC5: return 128
	return 0


## Order of the 64 elements inside a tile of 8 x 8.
static func _in_tile(bpp: int) -> PackedInt32Array:
	var out := PackedInt32Array()
	out.resize(64)
	for y in 8:
		for x in 8:
			var x0 := x & 1; var x1 := x >> 1 & 1; var x2 := x >> 2; var y0 := y & 1; var y1 := y >> 1 & 1; var y2 := y >> 2
			var b: Array
			match bpp:
				8: b = [x0, x1, x2, y1, y0, y2]
				16: b = [x0, x1, x2, y0, y1, y2]
				64: b = [x0, y0, x1, x2, y1, y2]
				128: b = [y0, x0, x1, x2, y1, y2]
				_: b = [x0, x1, y0, x2, y1, y2]
			out[y * 8 + x] = (b[0] | b[1] << 1 | b[2] << 2 | b[3] << 3 | b[4] << 4 | b[5] << 5) * bpp / 8
	return out


## Elements in reading order. w, h, pitch in elements.
static func untile(d: PackedByteArray, at: int, w: int, h: int, pitch: int, bpp: int, mode: int, swizzle: int) -> PackedByteArray:
	var size := bpp / 8
	var out := PackedByteArray()
	out.resize(w * h * size)
	if mode == 0 or mode == 1:            # plain lines
		for y in h:
			var line := d.slice(at + y * pitch * size, at + (y * pitch + w) * size)
			for i in line.size(): out[y * w * size + i] = line[i]
		return out
	var inside := _in_tile(bpp)
	var tile_bytes := 8 * bpp
	var pipe_turn := swizzle >> 8 & 1; var bank_turn := swizzle >> 9 & 3
	var ratio := 2 if mode in [5, 9] else 4 if mode in [6, 10] else 1
	var macro_w := 32 / ratio; var macro_h := 16 * ratio
	var macro_bytes := bpp * macro_h * macro_w / 8
	var per_row := maxi(pitch / macro_w, 1)
	var swap := _swap_width(mode, bpp, pitch, ratio) if mode in [8, 9, 10, 11, 14, 15] else 0
	for ty in range(0, h, 8):
		for tx in range(0, w, 8):
			var low := 0; var base := 0
			if mode >= 4:
				var pipe := (ty >> 3 ^ tx >> 3) & 1
				var bank := (ty / 32 ^ tx >> 3) & 1 | ((ty / 16 ^ tx >> 4) & 1) << 1
				var both := (pipe + 2 * bank ^ (pipe_turn + 2 * bank_turn)) & 7
				pipe = both & 1; bank = both >> 1
				if swap: bank ^= BANK_ORDER[(macro_w * (tx / macro_w) / swap) & 3]
				base = (tx / macro_w + per_row * (ty / macro_h)) * macro_bytes >> 3
				low = bank << 9 | pipe << 8
			else: base = tile_bytes * ((tx >> 3) + (ty >> 3) * (pitch >> 3))
			for y in mini(8, h - ty):
				var o := ((ty + y) * w + tx) * size
				for x in mini(8, w - tx):
					var a: int = base + inside[y * 8 + x]
					if mode >= 4: a = (a & ~255) << 3 | low | a & 255
					a += at
					if a + size > d.size(): continue
					match size:
						8: out.encode_u64(o, d.decode_u64(a))
						16:
							out.encode_u64(o, d.decode_u64(a))
							out.encode_u64(o + 8, d.decode_u64(a + 8))
						4: out.encode_u32(o, d.decode_u32(a))
						2: out.encode_u16(o, d.decode_u16(a))
						1: out[o] = d[a]
					o += size
	return out


static func _swap_width(mode: int, bpp: int, pitch: int, ratio: int) -> int:
	var tile := 8 * bpp
	var parts := maxi(1, 1 / maxi(2048 / tile, 1))
	var wide := maxi(1, 128 / bpp) * 32
	var most := 2 * 4 * 2048 / (ratio * 2 * bpp / parts)
	var least := 256 * 32 / (tile / parts)
	var out := mini(most, maxi(least, wide))
	while out >= 2 * pitch: out >>= 1
	return maxi(out, 1)


## Picture of the first level. comp: which channel feeds r, g, b, a (0..3 = r g b a, 4 = zero, 5 = one).
static func decode(d: PackedByteArray, at: int, w: int, h: int, pitch: int, fmt: int, mode: int, swizzle: int, comp := PackedByteArray([0, 1, 2, 3])) -> Image:
	var bpp := element_bits(fmt)
	if bpp == 0: return null
	var kind := fmt & 0x3f
	var block := kind >= BC1 and kind <= BC5
	var ew := (w + 3) / 4 if block else w
	var eh := (h + 3) / 4 if block else h
	var raw := untile(d, at, ew, eh, maxi(pitch, ew), bpp, mode, swizzle)
	# Signed pictures (the bumps of Bowser's skin): -1 to 1 becomes 0 to 1, as the others are. In the block formats only the
	# two ends of every block are numbers, moving both by half keeps their order and everything between them.
	if fmt & 0x200:
		if kind == BC4 or kind == BC5:
			for i in range(0, raw.size(), 8): raw[i] ^= 0x80; raw[i + 1] ^= 0x80
		elif kind == 0x01 or kind == 0x07 or kind == 0x1a:
			for i in raw.size(): raw[i] ^= 0x80
	var img: Image
	if block:
		var f: int = {BC1: Image.FORMAT_DXT1, BC2: Image.FORMAT_DXT3, BC3: Image.FORMAT_DXT5, BC4: Image.FORMAT_RGTC_R, BC5: Image.FORMAT_RGTC_RG}[kind]
		img = Image.create_from_data(ew * 4, eh * 4, false, f, raw)
		img.decompress()
	else:
		match kind:
			0x01: img = Image.create_from_data(w, h, false, Image.FORMAT_R8, raw)
			0x07: img = Image.create_from_data(w, h, false, Image.FORMAT_RG8, raw)
			0x1a: img = Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, raw)
			0x08:
				var o := PackedInt32Array(); o.resize(w * h)
				for i in w * h:
					var v := raw.decode_u16(2 * i)   # red in the low bits
					var r := v & 31; var g := v >> 5 & 63; var b := v >> 11
					o[i] = 0xff000000 | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2)
				img = Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, o.to_byte_array())
			0x0a:
				var o := PackedInt32Array(); o.resize(w * h)
				for i in w * h:
					var v := raw.decode_u16(2 * i)
					o[i] = (v >> 15) * 255 << 24 | (v >> 10 & 31) * 255 / 31 << 16 | (v >> 5 & 31) * 255 / 31 << 8 | (v & 31) * 255 / 31
				img = Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, o.to_byte_array())
			0x0b:
				var o := PackedInt32Array(); o.resize(w * h)
				for i in w * h:
					var v := raw.decode_u16(2 * i)
					o[i] = (v >> 12) * 17 << 24 | (v >> 8 & 15) * 17 << 16 | (v >> 4 & 15) * 17 << 8 | (v & 15) * 17
				img = Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, o.to_byte_array())
			_: return null
	img.convert(Image.FORMAT_RGBA8)
	if img.get_width() != w or img.get_height() != h: img.crop(w, h)
	if comp != PackedByteArray([0, 1, 2, 3]) and comp.size() == 4:
		var px := img.get_data()
		for i in range(0, px.size(), 4):
			var s := [px[i], px[i + 1], px[i + 2], px[i + 3], 0, 255]
			for k in 4: px[i + k] = s[mini(comp[k], 5)]
		img = Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, px)
	return img
