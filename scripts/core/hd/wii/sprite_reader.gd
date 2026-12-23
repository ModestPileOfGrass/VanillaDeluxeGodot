extends RefCounted
## Says what a flat picture of the DS game is: Goomba picture 3, Koopa picture 12, a coin ... It compares the shape of the
## picture with the picture sheets in the player's ROM, so it needs no other knowledge and cannot mix things up.

## [name, file, [[number, first tile (128 bytes each), width, height, middle x, middle y], ...]]. The middle is counted from
## the object's place, y down, for the direction the sheet has (left). A number below 0 is an extra part of picture -1-n.
## Layout numbers from the tables of the decompilation (src/ov011/file_table_slot_oam_entries.cpp).
const SHEETS := [
	["goomba", "/obj/I_kuribo256_ncg.bin", [[0, 0, 32, 32, 1, -16], [1, 8, 32, 32, 0, -16], [2, 16, 32, 32, 0, -16], [3, 24, 32, 32, 0, -16], [4, 32, 32, 32, 0, -16], [5, 40, 32, 32, 0, -16], [6, 48, 32, 32, 0, -16], [7, 56, 32, 32, 0, -16], [8, 64, 32, 32, 0, -16], [9, 72, 32, 32, 0, -16], [10, 80, 32, 32, 0, -16], [11, 88, 32, 32, 0, -16], [13, 96, 32, 32, 0, -16], [14, 104, 32, 32, -1, -13], [15, 112, 32, 32, -1, -13], [16, 120, 32, 32, -1, -13], [17, 128, 32, 32, -1, -13], [18, 136, 8, 8, -21, -9], [-19, 137, 32, 32, -1, -13], [19, 145, 32, 32, -1, -13], [20, 153, 32, 32, -1, -13], [21, 161, 32, 32, -1, -13], [22, 169, 32, 32, -1, -14], [23, 177, 8, 8, 17, -18], [-24, 178, 32, 32, -3, -14], [24, 186, 32, 32, 1, -14], [-27, 194, 32, 16, 0, -19], [-28, 198, 32, 16, 0, -19], [-29, 202, 32, 16, -2, -18], [-30, 206, 32, 16, -1, -18], [-31, 210, 32, 16, -1, -16], [-32, 214, 32, 16, -1, -18], [-33, 218, 32, 16, 0, -19], [-34, 222, 32, 16, 0, -20]]],
	["koopa", "/obj/I_nokonoko256_ncg.bin", [[0, 0, 16, 32, 3, -16], [1, 4, 16, 32, 3, -16], [2, 8, 16, 32, 3, -16], [3, 12, 16, 32, 3, -16], [4, 16, 16, 32, 3, -16], [5, 20, 16, 32, 3, -16], [6, 24, 16, 32, 3, -16], [7, 28, 16, 32, 3, -16], [8, 32, 16, 32, 3, -16], [9, 36, 16, 32, 3, -16], [10, 40, 16, 32, 3, -16], [11, 44, 16, 32, 3, -16], [12, 48, 16, 32, 3, -16], [13, 52, 16, 32, 3, -16], [14, 56, 16, 32, 3, -16], [15, 60, 16, 32, 3, -16], [16, 64, 16, 16, 0, -8], [17, 66, 16, 16, 0, -8], [18, 68, 16, 16, 0, -8], [20, 70, 16, 32, 0, -16], [21, 74, 16, 32, 1, -16], [23, 78, 16, 16, 1, -8], [-24, 80, 8, 16, -11, -8], [24, 81, 32, 16, 0, -8], [25, 85, 32, 16, 0, -8], [26, 89, 16, 16, 4, -22], [-27, 91, 8, 16, -8, -22], [-27, 92, 16, 8, 4, -10], [-27, 93, 8, 8, -8, -10], [27, 94, 16, 32, 5, -18], [-28, 98, 8, 32, -7, -18], [28, 100, 16, 16, 2, -19], [-29, 102, 16, 16, 0, -10], [-29, 104, 16, 8, 0, 2], [29, 105, 16, 16, 3, -21], [-30, 107, 16, 32, -1, -1], [-30, 111, 16, 16, -4, -24], [-31, 113, 16, 32, -1, -2], [-31, 117, 16, 16, -7, -23], [-32, 119, 16, 32, -1, -3], [-32, 123, 16, 8, -7, -18], [-33, 124, 16, 8, -9, -20], [-33, 125, 16, 32, -1, -4], [-34, 129, 16, 32, -1, -3], [-34, 133, 16, 8, -8, -20], [-35, 134, 16, 32, -1, -2], [-35, 138, 16, 16, -4, -24], [-36, 140, 16, 32, -1, -1], [-36, 144, 16, 16, -4, -24], [-37, 146, 16, 32, -1, 0], [-37, 150, 16, 16, -5, -23], [37, 152, 16, 16, 0, -4], [-38, 154, 32, 16, 0, -20], [38, 158, 16, 32, -1, -13], [-39, 162, 32, 8, 0, -16], [-40, 164, 32, 8, 0, -17], [41, 166, 16, 32, 1, -16]]],
	["coin", "/obj/A_block_ncg.bin", [[15, 42, 16, 16, 0, 0], [16, 44, 16, 16, 0, 0], [17, 46, 16, 16, 0, 0], [18, 48, 16, 16, 0, 0]]],
	["item", "/obj/I_item_ncg.bin", [[0, 0, 32, 32, 0, 0], [1, 8, 16, 16, 0, 0], [2, 10, 16, 16, 0, 0], [3, 12, 16, 16, 0, 0], [4, 14, 16, 16, 0, 0], [5, 16, 16, 16, 0, 0], [7, 18, 16, 16, 0, 0], [8, 20, 16, 16, 0, 0], [9, 22, 16, 16, 0, 0], [10, 24, 16, 16, 0, 0], [15, 26, 16, 16, 0, 0], [20, 28, 16, 16, 0, 0]]],
	["piece", "/obj/A_block_hahen_ncg.bin", [[0, 0, 16, 16, 0, 0], [4, 2, 16, 16, 0, 0], [8, 4, 16, 16, 0, 0], [12, 6, 16, 16, 0, 0], [16, 8, 16, 16, 0, 0], [20, 10, 16, 16, 0, 0], [24, 12, 16, 16, 0, 0], [28, 14, 16, 16, 0, 0]]],
	["fireball", "/obj/I_fireball_ncg.bin", [[0, 0, 16, 16, 0, -1], [1, 2, 16, 16, 1, 0], [2, 4, 16, 16, 0, 1], [3, 6, 16, 16, -2, 0], [4, 8, 8, 8, 0, 0], [5, 9, 8, 8, 0, 0], [6, 10, 8, 8, 0, 1], [7, 11, 8, 8, 0, 2]]],
]

var _shapes := {}                         # shape -> [name, number, middle x, middle y, width, height]
var _known := {}                          # picture key -> [name, number, middle x, middle y, colour, w, h], or []


## file: func(path) -> bytes as in the ROM.
func open(file: Callable, unpack: Callable) -> void:
	for s in SHEETS:
		var d: PackedByteArray = unpack.call(file.call(s[1]))
		for p in s[2]:
			var w: int = p[2]; var h: int = p[3]
			var o: int = p[1] * 128
			if o + w * h > d.size(): continue
			var mask := PackedByteArray()
			mask.resize(w * h)
			for i in w * h:
				if d[o + i]: mask[(i >> 6) / (w >> 3) * 8 * w + (i >> 3 & 7) * w + (i >> 6) % (w >> 3) * 8 + (i & 7)] = 1
			var key := _key(mask, w)
			if not _shapes.has(key): _shapes[key] = [s[0], p[0], p[4], p[5], w, h]


static func _key(mask: PackedByteArray, w: int) -> int: return hash(mask) * 1000 + w


## Looks at the new pictures of this step. All later sprites with the same key are known then.
func learn(s: PackedInt32Array, keys: PackedInt64Array, pixels: PackedByteArray) -> void:
	for i in keys.size():
		var o := i * 24
		var at := s[o + 22]
		if at < 0 or _known.has(keys[i]): continue
		var w := s[o + 9]; var h := s[o + 10]
		var mask := PackedByteArray()
		mask.resize(w * h)
		var sum := Vector3.ZERO; var n := 0; var green := 0; var red := 0
		for k in w * h:
			var q := at + k * 4
			if pixels[q + 3] == 0: continue
			mask[k] = 1
			var r := pixels[q]; var g := pixels[q + 1]; var b := pixels[q + 2]
			sum += Vector3(r, g, b); n += 1
			if g > r + 24 and g > b + 24: green += 1
			elif r > g * 2 and r > 90: red += 1
		var hit: Array = _shapes.get(_key(mask, w), [])
		_known[keys[i]] = [] if hit.is_empty() else [hit[0], hit[1], hit[2], hit[3], Color(sum.x, sum.y, sum.z) / maxf(n * 255.0, 1.0), w, h, "red" if red > green else "green"]


## [name, number, middle x, middle y, average colour, width, height, "red" or "green"], empty = something else.
func what(key: int) -> Array: return _known.get(key, [])
