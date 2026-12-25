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
	c.behaviour[2001] = 0x80000   # HdFeed.RED_BLOCK
	c.behaviour[2002] = 0x20004   # HdFeed.BLUE_COIN
	if c.tileset == "obakeyasiki":   # steps that only a switch brings: the game takes them away at the start
		for at: Vector2i in c.cells.keys():
			if c.cells[at] in [436, 447]: c.cells.erase(at)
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
		if type == 0x1fff: continue
		var at := Vector2i(list.decode_s16(i + 2), list.decode_s16(i + 4))   # may begin left of the level or above it
		var size := Vector2i(list.decode_u16(i + 6), list.decode_u16(i + 8))
		if size.x >= 0x1000 or size.y >= 0x1000: continue
		var kind := mini(type >> 12, 2)
		if type & 0xfff >= _objects[kind].size(): continue
		var o: Dictionary = _objects[kind][type & 0xfff]
		if o.head: _put_slope(o, Rect2i(at, size))
		else: _put_block(o.rows[0], Rect2i(at, size))


# An object is a list of rows, a row a list of [flags, id]. Flag 1: this part repeats sideways, 2: this row repeats downwards,
# 4: stands once. head 0x80 to 0x83 is a slope: rows[0] are its steps, rows[1] what lies on one side of a step, rows[2] on the other.
static func _read_objects(data: PackedByteArray, starts: PackedByteArray) -> Array:
	var out := []
	for o in starts.size() / 4:
		var i := starts.decode_u16(o * 4)
		var head := data[i] if i < data.size() and data[i] >= 0x80 and data[i] < 0x84 else 0
		var rows := [[], [], []]
		var part := 0
		var row := []
		while i < data.size() and data[i] != 0xff:
			if data[i] == 0xfe:
				rows[part].append(row)
				row = []
				i += 1
			elif data[i] & 0x80:
				part = {0x84: 1, 0x85: 2}.get(data[i], 0)
				rows[part] = []
				row = []
				i += 1
			else:
				row.append([data[i], data[i + 1] | data[i + 2] << 8])
				i += 3
		out.append({"head": head, "rows": rows})
	return out


func _put(at: Vector2i, id: int) -> void:
	if at.x < 0 or at.y < 0 or at.x >= 0x200 or at.y >= 0x100: return
	if id >= 1 and id <= 6: return   # only marks the place, the tile stays
	cells[at] = id


# One row, count tiles wide from x on. from_right: what stands once is counted from the right end.
func _put_row(row: Array, x: int, y: int, count: int, from_right := false) -> void:
	var n := row.size()
	if n == 0: return
	var first := 0
	while first < n and row[first][0] & 1 == 0: first += 1
	if first < n:   # a repeating part, with a start and an end
		var last := first
		while last < n and row[last][0] & 1: last += 1
		for k in count:
			var t: int
			if k < first: t = k
			elif k < count - (n - last) or last == n: t = first + (k - first) % (last - first)
			else: t = last + (k - maxi(first, count - (n - last))) % (n - last)
			_put(Vector2i(x + k, y), row[t][1])
		return
	var tiles := row.duplicate()
	if from_right: tiles.reverse()
	var start := 0
	while start < n and tiles[start][0] == 4: start += 1
	var end := start   # tiles between start and end repeat
	while end < n and tiles[end][0] != 4: end += 1
	var stop := count - (n - end)
	for k in count:
		var t := k
		if k >= start:
			if start == n: break
			t = start + (k - start) % (end - start) if end == n or k < stop else end + k - maxi(start, stop)
		if t >= n: break
		_put(Vector2i(x + (count - 1 - k if from_right else k), y), tiles[t][1])


func _put_block(rows: Array, box: Rect2i) -> void:
	var n := rows.size()
	var again := func(r: Array) -> bool: return r.is_empty() or r[0][0] & 2 != 0
	var first := 0
	while first < n and not again.call(rows[first]): first += 1
	var last := first
	while last < n and again.call(rows[last]): last += 1
	for y in box.size.y:
		var r := y % maxi(n, 1)
		if first < n:
			if y < first: r = y
			elif y < box.size.y - (n - last): r = first + (y - first) % (last - first)
			else: r = last + y - maxi(first, box.size.y - (n - last))
		if r < n: _put_row(rows[r], box.position.x, box.position.y + y, box.size.x)


# head 0x80: climbs from the lower left, 0x81 from the lower right, 0x82 falls from the upper left, 0x83 from the upper right.
func _put_slope(o: Dictionary, box: Rect2i) -> void:
	var step: Array = o.rows[0]
	if step.is_empty() or step[-1].is_empty(): return
	var wide: int = step[-1].size()
	var up: bool = o.head < 0x82
	var from_right: bool = o.head & 1
	var x := box.size.x - wide if from_right else 0
	var done := 0
	while done < box.size.y:
		for i in step.size():   # counted from the end the slope starts at
			var y := box.size.y - 1 - done - i if up else done + i
			if y < 0 or y >= box.size.y: break
			var row: Array = step[step.size() - 1 - i if up else i]
			for k in row.size():
				if x + k >= 0 and x + k < box.size.x: _put(box.position + Vector2i(x + k, y), row[k][1])
			for side in 2:   # 1: where the slope began, 2: ahead of it
				var rows: Array = o.rows[side + 1]
				if rows.is_empty(): continue
				var fill: Array = rows[posmod(-1 - i, rows.size()) if up else i % rows.size()]
				var left := (side == 1) == from_right
				var count := x if left else box.size.x - x - wide
				if count > 0: _put_row(fill, box.position.x if left else box.position.x + maxi(x + wide, 0), box.position.y + y, mini(count, box.size.x), side == 1 and from_right)
		x += -wide if from_right else wide
		done += step.size()
