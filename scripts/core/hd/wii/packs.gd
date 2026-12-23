extends RefCounted
## Opens the archives and squeezed files of the Wii and the Wii U: U8 (.arc), SARC (.sarc, .szs), LZ77 types 10 and 11,
## Yaz0. Plain functions, safe on worker threads. Only reads files that are already extracted and not encrypted.


static func _be32(d: PackedByteArray, o: int) -> int: return d[o] << 24 | d[o + 1] << 16 | d[o + 2] << 8 | d[o + 3]


## Undoes the squeezing if there is any.
static func unpack(d: PackedByteArray) -> PackedByteArray:
	if d.size() < 8: return d
	if _be32(d, 0) == 0x59617a30: return _yaz0(d)
	if _be32(d, 0) == 0x4c5a3737: return _lz(d, 4)       # "LZ77" in front
	if (d[0] == 0x10 or d[0] == 0x11) and d[1] | d[2] | d[3]:
		var size := d[1] | d[2] << 8 | d[3] << 16
		if size > d.size() / 2: return _lz(d, 0)
	return d


static func _yaz0(d: PackedByteArray) -> PackedByteArray:
	var out := PackedByteArray()
	if d.size() < 17: return out
	var size := _be32(d, 4)
	if size > 1 << 28: return out             # damaged
	out.resize(size)
	var p := 16; var o := 0; var n := d.size()
	var more := PackedByteArray(); more.resize(32)
	d.append_array(more)                      # a file that ends too early
	while o < size and p < n:
		var flags := d[p]
		p += 1
		if flags == 0xff and o + 8 <= size and p + 8 <= n:
			for i in 8: out[o + i] = d[p + i]
			o += 8; p += 8
			continue
		var bit := 0x80
		while bit and o < size:
			if flags & bit:
				out[o] = d[p]
				o += 1; p += 1
			else:
				var a := d[p]; var from := o - ((a & 15) << 8 | d[p + 1]) - 1
				var len := (a >> 4) + 2
				p += 2
				if len == 2: len = d[p] + 18; p += 1
				len = mini(len, size - o)
				if from < 0: return PackedByteArray()
				for i in len: out[o + i] = out[from + i]
				o += len
			bit >>= 1
	return out


static func _lz(d: PackedByteArray, at: int) -> PackedByteArray:
	var type := d[at]
	var size := d[at + 1] | d[at + 2] << 8 | d[at + 3] << 16
	var p := at + 4
	if size == 0: size = d[p] | d[p + 1] << 8 | d[p + 2] << 16 | d[p + 3] << 24; p += 4
	var out := PackedByteArray()
	out.resize(size)
	var o := 0; var n := d.size()
	while o < size and p < n:
		var flags := d[p]
		p += 1
		var bit := 0x80
		while bit and o < size:
			if flags & bit == 0:
				out[o] = d[p]
				o += 1; p += 1
			else:
				var len: int; var back: int
				var a := d[p]
				if type == 0x10:
					len = (a >> 4) + 3; back = ((a & 15) << 8 | d[p + 1]) + 1; p += 2
				elif a >> 4 == 0:
					len = ((a & 15) << 4 | d[p + 1] >> 4) + 0x11; back = ((d[p + 1] & 15) << 8 | d[p + 2]) + 1; p += 3
				elif a >> 4 == 1:
					len = ((a & 15) << 12 | d[p + 1] << 4 | d[p + 2] >> 4) + 0x111; back = ((d[p + 2] & 15) << 8 | d[p + 3]) + 1; p += 4
				else: len = (a >> 4) + 1; back = ((a & 15) << 8 | d[p + 1]) + 1; p += 2
				len = mini(len, size - o)
				for i in len: out[o + i] = out[o - back + i]
				o += len
			bit >>= 1
	return out


## Files of an archive: path inside -> bytes. An unknown file gives an empty result.
static func files(raw: PackedByteArray) -> Dictionary:
	var d := unpack(raw)
	if d.size() < 0x20: return {}
	if _be32(d, 0) == 0x55aa382d: return _u8(d)
	if _be32(d, 0) == 0x53415243: return _sarc(d)
	return {}


static func _text(d: PackedByteArray, o: int) -> String:
	return d.slice(o, d.find(0, o)).get_string_from_utf8()


static func _u8(d: PackedByteArray) -> Dictionary:
	var out := {}
	var root := _be32(d, 4)
	var count := _be32(d, root + 8)
	var names := root + count * 12
	var dirs := [["", count]]             # [path, first entry after it]
	for i in range(1, count):
		while dirs.size() > 1 and i >= dirs[-1][1]: dirs.pop_back()
		var e := root + 12 * i
		var n := _text(d, names + (_be32(d, e) & 0xffffff))
		var path: String = dirs[-1][0] + n
		if d[e]: dirs.append(["" if n == "." else path + "/", _be32(d, e + 8)])
		else:
			var at := _be32(d, e + 4)
			out[path] = d.slice(at, at + _be32(d, e + 8))
	return out


static func _sarc(d: PackedByteArray) -> Dictionary:
	var out := {}
	var big := d[6] == 0xfe
	var u16 := func(o: int) -> int: return d[o] << 8 | d[o + 1] if big else d[o] | d[o + 1] << 8
	var u32 := func(o: int) -> int: return _be32(d, o) if big else d.decode_u32(o)
	var data: int = u32.call(12)
	var t: int = u16.call(4)              # SFAT
	var count: int = u16.call(t + 6)
	var nodes := t + 12
	var names := nodes + 16 * count + 8
	for i in count:
		var e := nodes + 16 * i
		var attr: int = u32.call(e + 4)
		var n := "%08x" % u32.call(e) if attr >> 24 == 0 else _text(d, names + (attr & 0xffffff) * 4)
		out[n] = d.slice(data + u32.call(e + 8), data + u32.call(e + 12))
	return out
