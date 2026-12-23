class_name HdCourse
extends RefCounted
## Reads one area of a course from the player's ROM files into a map of tile ids (16 x 16 pixel cells, y down, the ids of
## the game itself). The live game delivers the same ids, so the scenery does not care where the map comes from.
## files: a function that takes a path like "/course/A01_1.bin" and returns the bytes as stored in the ROM.
## tables: per kind ("unt", "unt_hd", "chk") the file names by tileset number, see RomStore.level_table.

const COMMON := ["/BG_unt/A_J_jyotyu.bin", "/BG_unt/A_J_jyotyu_hd.bin", ""]
const EXTRA := ["/BG_unt/I_S_nohara.bin", "/BG_unt/I_S_nohara_hd.bin", "/BG_chk/NoHaRaSubUnitChangeData.bin"]
const FIRST_ID := [0, 256, 1024]

var cells := {}          ## Vector2i -> tile id
var behaviour := {}      ## tile id -> the game's tile value (0 = not solid)
var tileset := ""        ## name of the ground tileset, "nohara" for grassland
var views: Array[Rect2i] = []  ## camera areas in level pixels
var back := -1           ## picture numbers of the two backgrounds
var front := -1
var pictures: HdPictures  ## for tiles without an own shape
var files := Callable()   ## reads a file of the player's ROM
var _objects := []


static func open(area: String, files: Callable, tables: Callable) -> HdCourse:
	var c := HdCourse.new()
	c.files = files
	var data: PackedByteArray = files.call("/course/%s.bin" % area)
	if data.size() < 112: return null
	var block := func(i: int) -> PackedByteArray:
		var at := data.decode_u32(i * 8)
		return data.slice(at, at + data.decode_u32(i * 8 + 4))
	var ground: PackedByteArray = block.call(3)
	var number := ground.decode_u16(4)
	var unit: String = tables.call("unt", number)
	c.tileset = unit.get_file().get_basename().get_slice("_M_", 1)
	var sets := [COMMON, [unit, tables.call("unt_hd", number), tables.call("chk", number)], EXTRA]
	for i in 3:
		c._objects.append(_read_objects(NdsRom.lz77(files.call(sets[i][0])), NdsRom.lz77(files.call(sets[i][1]))))
		if sets[i][2] == "": continue
		var values := NdsRom.lz77(files.call(sets[i][2]))
		for k in values.size() / 4:
			var x := values.decode_u32(k * 4)
			if x: c.behaviour[FIRST_ID[i] + k] = x
	c.pictures = HdPictures.new(files, HdPictures.SETS.map(func(k): return tables.call(k, number)))
	c.back = (block.call(2) as PackedByteArray).decode_u16(2)
	c.front = (block.call(4) as PackedByteArray).decode_u16(2)
	var view: PackedByteArray = block.call(7)
	for k in range(0, view.size() - 15, 16):
		c.views.append(Rect2i(view.decode_u16(k), view.decode_u16(k + 2), view.decode_u16(k + 4), view.decode_u16(k + 6)))
	c._place(files.call("/course/%s_bgdat.bin" % area))
	return c


## The same from the running game: tileset = name like "nohara", ids and values row by row from the cell at, as in
## WideTile.tile and WideTile.behaviour of core/hw/wide.h.
static func from_tiles(name: String, at: Vector2i, cols: int, ids: PackedInt32Array, values: PackedInt32Array, view: Rect2i) -> HdCourse:
	var c := HdCourse.new()
	c.tileset = name
	c.views = [view]
	for i in ids.size():
		if ids[i] == 0: continue
		c.cells[at + Vector2i(i % cols, i / cols)] = ids[i]
		if values[i]: c.behaviour[ids[i]] = values[i]
	return c


## A level that is a ring sideways: its ends are laid on again on the other side, as far as a wide picture can look.
const BEYOND := 40
var ring := 0

func make_ring(width: int) -> void:
	ring = width
	for c: Vector2i in cells.keys():
		if c.x < 0 or c.x >= width: continue
		if c.x < BEYOND: cells[c + Vector2i(width, 0)] = cells[c]
		if c.x >= width - BEYOND: cells[c - Vector2i(width, 0)] = cells[c]


## The same change of a tile at every place that shows it.
func all_around(changes: Dictionary) -> Dictionary:
	if ring == 0: return changes
	var out := {}
	for c: Vector2i in changes:
		var x := posmod(c.x, ring)
		for at: int in [x, x + ring, x - ring]:
			if at >= -BEYOND and at < ring + BEYOND: out[Vector2i(at, c.y)] = changes[c]
	return out


func _place(list: PackedByteArray) -> void:
	for i in range(0, list.size() - 9, 10):
		var type := list.decode_u16(i)
		if type == 0xffff: break
		var at := Vector2i(list.decode_u16(i + 2), list.decode_u16(i + 4))
		var size := Vector2i(list.decode_u16(i + 6), list.decode_u16(i + 8))
		if at.x >= 0x8000 or at.y >= 0x8000 or size.x >= 0x1000 or size.y >= 0x1000: continue  # the game skips these
		var kind := type >> 12 & 3
		if type & 0xfff >= _objects[kind].size(): continue
		var rows: Array = _objects[kind][type & 0xfff]
		if rows.any(func(r): return not r.is_empty() and r[0] is int):
			_put_slope(rows, at, size)
		else:
			_put_block(rows, at, size)


# An object is a list of rows. A row holds [flags, id] pairs. Flag 1: repeat sideways, 2: repeat downwards.
# A single number at the start of a row begins a slope part.
static func _read_objects(data: PackedByteArray, starts: PackedByteArray) -> Array:
	var out := []
	for o in starts.size() / 4:
		var i := starts.decode_u16(o * 4)
		var rows := []
		var row := []
		while i < data.size() and data[i] != 0xff:
			if data[i] == 0xfe:
				rows.append(row)
				row = []
				i += 1
			elif data[i] & 0x80:
				row.append(data[i])
				i += 1
			else:
				row.append([data[i], data[i + 1] | data[i + 2] << 8])
				i += 3
		if not row.is_empty(): rows.append(row)
		out.append(rows)
	return out


## Start, repeated middle and end of a list, stretched to count entries.
static func _stretch(items: Array, count: int, flag: Callable) -> Array:
	var from := -1
	var to := -1
	for i in items.size():
		if flag.call(items[i]):
			if from < 0: from = i
			to = i
	var out := []
	for k in count:
		if from < 0: out.append(items[k % items.size()])
		elif k < from: out.append(items[k])
		elif k >= count - (items.size() - 1 - to): out.append(items[items.size() - (count - k)])
		else: out.append(items[from + (k - from) % (to - from + 1)])
	return out


func _put_block(rows: Array, at: Vector2i, size: Vector2i) -> void:
	rows = rows.filter(func(r): return not r.is_empty())
	if rows.is_empty(): return
	var lines := _stretch(rows, size.y, func(r): return r.any(func(t): return t[0] & 2))
	for y in size.y:
		var line := _stretch(lines[y], size.x, func(t): return t[0] & 1)
		for x in size.x:
			cells[at + Vector2i(x, y)] = line[x][1]


func _put_slope(rows: Array, at: Vector2i, size: Vector2i) -> void:
	var parts := []
	for r in rows:
		if not r.is_empty() and r[0] is int: parts.append([r[0], []])
		if not parts.is_empty(): parts[-1][1].append(r.filter(func(t): return t is Array))
	var head: Array = parts[0][1]
	var fill: Array = parts[1][1] if parts.size() > 1 else []
	var high := head.size()
	var wide := 1
	for r in head: wide = maxi(wide, r.size())
	var falls: bool = parts[0][0] & 1
	var ceiling: bool = parts[0][0] & 2
	for s in maxi(1, (size.x + wide - 1) / wide):
		var x0 := s * wide
		var y0 := s * high if falls != ceiling else size.y - high - s * high
		for y in high:
			for x in head[y].size():
				var c := Vector2i(x0 + x, y0 + y)
				if Rect2i(Vector2i.ZERO, size).has_point(c): cells[at + c] = head[y][x][1]
		if fill.is_empty(): continue
		var from := 0 if ceiling else y0 + high
		var to := y0 if ceiling else size.y
		for y in range(from, to):
			var r: Array = fill[(y - from) % fill.size()]
			for x in r.size():
				if x0 + x < size.x: cells[at + Vector2i(x0 + x, y)] = r[x][1]
