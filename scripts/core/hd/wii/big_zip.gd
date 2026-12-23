extends RefCounted
## Reads single files out of a zip of any size. The engine's own reader stops at 4 GB, and a game zip is larger.
##   var z = BigZip.new(); if z.open(path): z.files() -> names; z.read(name) -> bytes (empty = damaged or not supported)

const CHUNK := 1 << 16

var _f: FileAccess
var _at := {}                             # name -> [place of its header, packed size, size, method, checksum, flags]


func open(path: String) -> bool:
	_f = FileAccess.open(path, FileAccess.READ)
	if _f == null or _f.get_length() < 22: return false
	var length := _f.get_length()
	var from := maxi(length - CHUNK - 22, 0)
	_f.seek(from)
	var tail := _f.get_buffer(length - from)
	var o := tail.size() - 22
	while o >= 0 and tail.decode_u32(o) != 0x06054b50: o -= 1      # the end record is searched from behind
	if o < 0: return false
	var count := tail.decode_u16(o + 10); var size := tail.decode_u32(o + 12); var start := tail.decode_u32(o + 16)
	if o >= 20 and tail.decode_u32(o - 20) == 0x07064b50:           # large zips have a second one with larger numbers
		_f.seek(tail.decode_s64(o - 12))
		var e := _f.get_buffer(56)
		if e.size() == 56 and e.decode_u32(0) == 0x06064b50:
			count = e.decode_s64(32); size = e.decode_s64(40); start = e.decode_s64(48)
	if start < 0 or size < 0 or start + size > length or size > 1 << 28: return false
	_f.seek(start)
	var d := _f.get_buffer(size)
	var p := 0
	for i in count:
		if p + 46 > d.size() or d.decode_u32(p) != 0x02014b50: return false
		var n := d.decode_u16(p + 28); var more := d.decode_u16(p + 30)
		if p + 46 + n + more > d.size(): return false
		var raw := d.slice(p + 46, p + 46 + n)
		var name := (raw.get_string_from_utf8() if d.decode_u16(p + 8) & 0x800 else raw.get_string_from_ascii()).replace("\\", "/")
		var packed := d.decode_u32(p + 20); var whole := d.decode_u32(p + 24); var head := d.decode_u32(p + 42)
		var q := p + 46 + n; var end := q + more
		while q + 4 <= end:
			var id := d.decode_u16(q); var len := d.decode_u16(q + 2)
			if id == 1:                      # numbers that did not fit, in this order, only those that are marked
				var r := q + 4
				if whole == 0xffffffff and r + 8 <= end: whole = d.decode_s64(r); r += 8
				if packed == 0xffffffff and r + 8 <= end: packed = d.decode_s64(r); r += 8
				if head == 0xffffffff and r + 8 <= end: head = d.decode_s64(r)
			q += 4 + len
		_at[name] = [head, packed, whole, d.decode_u16(p + 10), d.decode_u32(p + 16), d.decode_u16(p + 8)]
		p = end + d.decode_u16(p + 32)
	return true


func files() -> PackedStringArray: return PackedStringArray(_at.keys())


func size_of(name: String) -> int: return _at[name][2] if _at.has(name) else 0


func read(name: String) -> PackedByteArray:
	var none := PackedByteArray()
	var a: Array = _at.get(name, [])
	if a.is_empty() or a[5] & 1 or a[1] > 1 << 28 or a[2] > 1 << 28: return none
	_f.seek(a[0])
	var h := _f.get_buffer(30)
	if h.size() < 30 or h.decode_u32(0) != 0x04034b50: return none
	_f.seek(a[0] + 30 + h.decode_u16(26) + h.decode_u16(28))
	var d := _f.get_buffer(a[1])
	if d.size() != a[1]: return none
	if a[3] == 0: return d
	if a[3] != 8: return none
	# the engine unpacks gzip but not bare deflate, so it gets the frame of a gzip file around it
	var g := PackedByteArray([0x1f, 0x8b, 8, 0, 0, 0, 0, 0, 0, 255])
	g.append_array(d)
	var foot := PackedByteArray(); foot.resize(8)
	foot.encode_u32(0, a[4]); foot.encode_u32(4, a[2])
	g.append_array(foot)
	var out := g.decompress(a[2], FileAccess.COMPRESSION_GZIP)
	return out if out.size() == a[2] else none
