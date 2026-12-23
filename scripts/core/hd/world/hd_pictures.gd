class_name HdPictures
extends RefCounted
## The original pictures of tiles that have no own shape yet, read from the player's ROM files at run time. Neighbouring
## tiles become one picture, so there are no seams. The list of such tiles goes to `missing`.

const SETS := ["ncg", "ncl", "pnl"]
const COMMON := ["/BG_ncg/d_2d_A_J_jyotyu_ncg.bin", "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin", "/BG_pnl/d_2d_PA_A_J_jyotyu.bin"]
const EXTRA := ["/BG_ncg/d_2d_I_S_tikei_nohara_ncg.bin", "/BG_ncl/d_2d_I_S_tikei_nohara_ncl.bin", "/BG_pnl/d_2d_PA_I_S_nohara.bin"]
# palette slot -> [tileset, half of its colours]
const SLOTS := {0: [0, 0], 1: [0, 1], 2: [1, 0], 3: [1, 1], 6: [2, 0], 7: [2, 1], 8: [2, 1]}

static var missing := {}  ## tileset -> tile ids that were drawn from the original picture

var _tiles := PackedByteArray()
var _colours := []
var _maps := []


func _init(files: Callable, own: Array) -> void:
	for set in [COMMON, own, EXTRA]:
		_tiles.append_array(NdsRom.lz77(files.call(set[0])))
		_colours.append(NdsRom.lz77(files.call(set[1])))
		_maps.append(NdsRom.lz77(files.call(set[2])))


## Draws tile id into img at the pixel at. Returns false when the tile is empty.
func paint(id: int, img: Image, at: Vector2i) -> bool:
	var set := 0 if id < 256 else 1 if id < 1024 else 2
	var entry: int = (id - [0, 256, 1024][set]) * 8
	if entry + 8 > _maps[set].size(): return false
	var some := false
	for k in 4:
		var e: int = _maps[set].decode_u16(entry + k * 2)
		var t := (e & 1023) * 64
		if t == 0 or t + 64 > _tiles.size(): continue
		var slot: Array = SLOTS.get(e >> 12, SLOTS[0])
		var pal: PackedByteArray = _colours[slot[0]]
		for i in 64:
			var c := _tiles[t + i]
			var o: int = (slot[1] * 256 + c) * 2
			if c == 0 or o + 2 > pal.size(): continue
			var v := pal.decode_u16(o)
			var x := i & 7
			var y := i >> 3
			if e & 0x400: x = 7 - x
			if e & 0x800: y = 7 - y
			img.set_pixel(at.x + x + (k & 1) * 8, at.y + y + (k >> 1) * 8, Color8((v & 31) * 255 / 31, (v >> 5 & 31) * 255 / 31, (v >> 10 & 31) * 255 / 31))
			some = true
	return some


# Front with the picture and an upper side in the colour of its first row, 14 deep. Origin = middle of the front.
static func _slab(img: Image, group: Array, box: Rect2i) -> ArrayMesh:
	var m := HdMesh.new()
	var w := float(img.get_width())
	var h := float(img.get_height())
	var at := func(x: float, y: float, z: float) -> Vector3: return Vector3(x - w * 0.5, h * 0.5 - y, z)
	m.quad(m.vert(at.call(0, 0, 0), Vector3.BACK, Vector2(0, 0)), m.vert(at.call(w, 0, 0), Vector3.BACK, Vector2(1, 0)), m.vert(at.call(w, h, 0), Vector3.BACK, Vector2(1, 1)), m.vert(at.call(0, h, 0), Vector3.BACK, Vector2(0, 1)))
	for c: Vector2i in group:
		var o := (c - box.position) * 16 + Vector2i(2, 2)
		for half in 2:
			var x := o.x + half * 8
			var y := 0
			while y < 16 and img.get_pixel(x + 4, o.y + y).a < 0.5: y += 1
			if y > 14 or (y == 0 and o.y > 2 and img.get_pixel(x + 4, o.y - 1).a > 0.5): continue
			var v := (o.y + y + 1.5) / h
			var top := float(o.y + y)
			m.quad(m.vert(at.call(x, top, -14), Vector3.UP, Vector2((x + 0.5) / w, v)), m.vert(at.call(x + 8, top, -14), Vector3.UP, Vector2((x + 7.5) / w, v)), m.vert(at.call(x + 8, top, 0), Vector3.UP, Vector2((x + 7.5) / w, v)), m.vert(at.call(x, top, 0), Vector3.UP, Vector2((x + 0.5) / w, v)))
	return m.build()


## cells: cell -> tile id. Returns one flat picture per group of neighbours.
## platform: the picture stands in front and gets an upper side, for one-way platforms.
func cards(cells: Dictionary, look: HdTheme, tileset: String, platform := false) -> Array[Node3D]:
	var out: Array[Node3D] = []
	var left := cells.duplicate()
	while not left.is_empty():
		var group := [left.keys()[0]]
		left.erase(group[0])
		var box := Rect2i(group[0], Vector2i.ONE)
		var i := 0
		while i < group.size():
			var c: Vector2i = group[i]
			i += 1
			box = box.merge(Rect2i(c, Vector2i.ONE))
			for d in [Vector2i.LEFT, Vector2i.RIGHT, Vector2i.UP, Vector2i.DOWN]:
				if left.has(c + d):
					left.erase(c + d)
					group.append(c + d)
		var img := Image.create_empty(box.size.x * 16 + 4, box.size.y * 16 + 4, false, Image.FORMAT_RGBA8)
		var some := false
		for c: Vector2i in group:
			if paint(cells[c], img, (c - box.position) * 16 + Vector2i(2, 2)):
				some = true
				if not missing.has(tileset): missing[tileset] = {}
				missing[tileset][cells[c]] = true
		if not some: continue
		var m := MeshInstance3D.new()
		m.mesh = QuadMesh.new()
		m.mesh.size = Vector2(img.get_size())
		m.material_override = look.material("pixels").duplicate()
		m.material_override.set_shader_parameter("picture", ImageTexture.create_from_image(img))
		m.position = Vector3(box.position.x * 16 - 2 + img.get_width() * 0.5, -(box.position.y * 16 - 2 + img.get_height() * 0.5), 7 if platform else -7)
		if platform: m.mesh = _slab(img, group, box)
		out.append(m)
	return out
