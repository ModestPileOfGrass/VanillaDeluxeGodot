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


# The picture as a solid body: its outline goes `deep` pixels back, all around. Origin = middle of the front.
static func _body(img: Image, deep: float) -> ArrayMesh:
	var m := HdMesh.new()
	var w := img.get_width()
	var h := img.get_height()
	var size := Vector2(w, h)
	var full := _cover(img)
	var at := func(x: float, y: float, z: float) -> Vector3: return Vector3(x - w * 0.5, h * 0.5 - y, z)
	m.quad(m.vert(at.call(0, 0, 0), Vector3.BACK, Vector2(0, 0)), m.vert(at.call(w, 0, 0), Vector3.BACK, Vector2(1, 0)), m.vert(at.call(w, h, 0), Vector3.BACK, Vector2(1, 1)), m.vert(at.call(0, h, 0), Vector3.BACK, Vector2(0, 1)))
	for way: Vector2i in [Vector2i.UP, Vector2i.DOWN, Vector2i.LEFT, Vector2i.RIGHT]:
		var along := Vector2i(0, 1) if way.x else Vector2i(1, 0)
		var normal := Vector3(way.x, -way.y, 0)
		for line in (w if way.x else h):
			var from := -1
			for k in (h if way.x else w) + 1:
				var p := Vector2i(line, k) if way.x else Vector2i(k, line)
				var edge := false
				if p.x < w and p.y < h and full[p.y * w + p.x]:
					var q := p + way
					edge = q.x < 0 or q.y < 0 or q.x >= w or q.y >= h or not full[q.y * w + q.x]
				if edge and from < 0: from = k
				if edge or from < 0: continue
				var a := Vector2(line, from) if way.x else Vector2(from, line)
				var b := a + Vector2(along) * (k - from)
				var out := Vector2(maxi(way.x, 0), maxi(way.y, 0))
				var into := Vector2(0.5, 0.5) * Vector2(absi(way.x), absi(way.y)) - Vector2(way) * 0.6   # colour of the outermost pixels
				var ua := (a + into + Vector2(along) * 0.5) / size
				var ub := (b + into - Vector2(along) * 0.5) / size
				var va := a + out
				var vb := b + out
				if way == Vector2i.DOWN or way == Vector2i.LEFT:
					var t := va; va = vb; vb = t
					t = ua; ua = ub; ub = t
				m.quad(m.vert(at.call(va.x, va.y, -deep), normal, ua), m.vert(at.call(vb.x, vb.y, -deep), normal, ub), m.vert(at.call(vb.x, vb.y, 0), normal, ub), m.vert(at.call(va.x, va.y, 0), normal, ua))
				from = -1
	return m.build()


static func _cover(img: Image) -> PackedByteArray:
	var data := img.get_data()
	var full := PackedByteArray()
	full.resize(data.size() / 4)
	for i in full.size(): full[i] = 1 if data[i * 4 + 3] > 127 else 0
	return full


# How far the front of the body comes out, 0 at the outline: trunks, logs and stems are round, everything thicker is a slab with
# a soft edge. As a picture, so that the light can follow it.
static func _swell(img: Image) -> Image:
	const FAR := 24.0
	var w := img.get_width()
	var h := img.get_height()
	var full := _cover(img)
	var d := PackedFloat32Array()
	d.resize(w * h)
	for y in h: for x in w:
		var i := y * w + x
		if full[i] == 0: continue
		d[i] = minf(1.0 + minf(d[i - 1] if x else 0.0, d[i - w] if y else 0.0), 1.41 + minf(d[i - w - 1] if x and y else 0.0, d[i - w + 1] if y and x < w - 1 else 0.0))
		d[i] = minf(d[i], FAR)
	var most := 0.0
	for y in range(h - 1, -1, -1): for x in range(w - 1, -1, -1):
		var i := y * w + x
		if full[i] == 0: continue
		var right := d[i + 1] if x < w - 1 else 0.0
		var below := d[i + w] if y < h - 1 else 0.0
		d[i] = minf(d[i], minf(1.0 + minf(right, below), 1.41 + minf(d[i + w + 1] if x < w - 1 and y < h - 1 else 0.0, d[i + w - 1] if x and y < h - 1 else 0.0)))
		most = maxf(most, d[i])
	var solid := 0   # whole tiles without a hole: blocks and boards
	for y in range(2, h - 15, 16): for x in range(2, w - 15, 16):
		if d[(y + 8) * w + x + 8] >= 8.0 and full[y * w + x] and full[y * w + x + 15] and full[(y + 15) * w + x] and full[(y + 15) * w + x + 15]: solid += 1
	var r := 2.5 if most > 9.0 or solid > 0 else most
	var out := PackedByteArray()
	out.resize(w * h)
	for i in d.size():
		var k := 1.0 - clampf((d[i] - 0.5) / maxf(r, 1.0), 0.0, 1.0)
		out[i] = int(sqrt(1.0 - k * k) * minf(r, 8.0) * 30.0) if full[i] else 0
	var o := Image.create_from_data(w, h, false, Image.FORMAT_L8, out)
	return o


## cells: cell -> tile id. Returns one body per group of neighbours, with the original picture on it.
## platform: it stands in front and is deeper, for one-way platforms.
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
		m.material_override = look.material("pixels").duplicate()
		m.material_override.set_shader_parameter("picture", ImageTexture.create_from_image(img))
		m.position = Vector3(box.position.x * 16 - 2 + img.get_width() * 0.5, -(box.position.y * 16 - 2 + img.get_height() * 0.5), 7 if platform else -4)
		m.mesh = _body(img, 14.0 if platform else 7.0)
		m.material_override.set_shader_parameter("swell", ImageTexture.create_from_image(_swell(img)))
		out.append(m)
	return out
