class_name HdProps
extends Node3D
## Single things of the level map that have no place in the theme files: sign doors, logs, birch trees, stairs, columns, rails for lifts,
## the front of the haunted house and so on. All of them are built here in code. Some builders look at the player's own ROM picture of the
## tiles to find out where the stones, lines or outlines are and which colour they have, the shapes are ours.
##
## Tiles of one kind that touch each other are one thing. When the game changes a tile, its thing is built again.

const CELL := 16

## tileset ("*" = all) -> kind -> tile ids. A pair [a, b] means all from a to b.
const KINDS := {
	"*": {"sign_door": [[58, 63]], "iron_door": [[96, 101]], "ring": [28], "outline": [29, 30], "clamp": [102], "vine": [22, 23], "flagpole": [20, 21], "dotted_coin": [38, 39], "outline_coin": [32, 33]},
	"toride": {"bulb": [870], "track": [[834, 837], 849, 854, 865]},
	"yakata": {"sign_door": [334, 335, 350, 351, 366, 367], "molten": [293, 309]},
	"yakata2": {"gate": [[372, 377], [388, 393], [880, 888], [901, 904]]},
	"yakata_nise": {"bulb": [870], "track": [[832, 865]]},
	"yakata_boss": {"studs": [361, 363], "stones": [450, 451]},
	"sabaku_boss": {"stones": [458, 461]},
	"yakata_bossW7": {"turned": [[333, 335], [349, 351]], "tower_wall": [[774, 834], [848, 850]]},
	"koopa_boss": {"stones": [[368, 370]]},
	"toride_boss": {"turned": [451, 452, [460, 461], [465, 468], [476, 479]]},
	"kaigan": {"log": [[320, 323], 325, 327, 336, 337, 341, 343, 356, 357, 359]},
	"kaigan2": {"log": [[320, 323], 325, 327, 341, 343, 356, 357, 359]},
	"kaigan3": {"log": [[320, 323], 325, 327, 341, 343, 356, 357, 359]},
	"mame_bonus": {"stones": [[449, 463]]},
	"nohara": {"stones": [[1473, 1476]], "track": [[768, 789]], "tower": [[1450, 1452], [1485, 1487], [1501, 1503], [1517, 1519]]},
	"obakeyasiki": {"post": [340, 356, 372], "turned": [[344, 345], [360, 361], [376, 377], [392, 393]],
		"stones": [[324, 326], 330, 331, 362, 363, [388, 390], [404, 406], 342], "steps": [436, 447], "board": [421, 430, 437, 446, 455, 456, 459, 471, 472, 475], "strip": [452]},
	"obake_soto": {"house": [[768, 879]]},
	"suichu": {"hole": [[292, 305]]},
	"chika": {"toadstool": [[320, 325], [336, 341], [384, 389], [400, 405]], "turned": [[791, 794]]},
	"kinoko": {"turned": [796, 797], "toadstool": [[320, 325], [332, 333], [336, 341], [348, 349]]},
	"dokannaka": {"brickwork": [[256, 429], [432, 445], [448, 505]], "grate": [430, 431, 446, 447]},
	"kazangake2": {"cliff": [[301, 302], [312, 314], [321, 340]]},
	"jungle": {"dots": [298, 299]},
	"sabaku": {"plates": [[336, 344]]},
	"setsugen": {"birch": [393, 394, [409, 411], [419, 421], [423, 426], 435, [436, 439], 441, 442], "snow": [[432, 434], [444, 447]],
		"track": [[772, 854]], "turned": [496, 497]},
	"kumo": {"track": [[768, 854]], "puff": [[468, 470], [484, 486]]},
	"yougan": {"turned": [288, 289, 304, 305, 320, 321, 336, 337, 290, 291, 306, 307, 322, 323]},
}

## What the game itself says about a tile (its tile value) comes first: one must see what hurts, moves, or can be climbed.
static func kind_of_value(v: int) -> String:
	match v & 0xffffffff:
		0x10010002, 0x10010003, 0x10017000, 0x10017001: return "spikes"
		0x14000, 0x14001, 0x15000, 0x15001: return "belt"
		0x16000: return "rope"
		0xa000: return "pole"
	return "fence" if v & 0xffffff00 == 0x4000000 else ""


var values := {}     # tile id -> the game's value
var turned := false   # a switch of the castle turned the belts around
var _run := 0.0       # seconds the belts have run forward
var _last := 0.0
var _belts := []     # [node with the links, pixels per second]
var look: HdTheme
var pictures: HdPictures
var _kind := {}      # tile id -> kind
var _tiles := {}     # the map
var _thing := {}     # cell -> its node
var _again := {}     # cells to look at again
var _m: HdMesh       # being built
var _meshes := {}    # material -> HdMesh
var _copies := {}    # [material, size of a block] -> [places, colours], for walls of very many blocks
var _copy := false   # _box puts its blocks there
var _node: Node3D    # the thing being built
var _stamps := {}    # name -> mesh, for things that come very often
var _now := ""       # material in use
static var _blocks_made := {}   # size -> mesh. Several levels may be built at the same time
static var _lock := Mutex.new()


static func kinds_of(tileset: String, behaviour := {}) -> Dictionary:
	var out := {}
	for place in ["*", tileset]:
		var all: Dictionary = KINDS.get(place, {})
		for kind: String in all:
			for x in all[kind]:
				for id in (range(x[0], x[1] + 1) if x is Array else [x]): out[id] = kind
	for id: int in behaviour:
		var kind := kind_of_value(behaviour[id])
		if kind != "": out[id] = kind
	return out


## Tiles of the ground that are none in the picture
static func not_ground(behaviour: Dictionary, tileset := "") -> Dictionary:
	var out := {}
	for id in KINDS.get(tileset, {}).get("board", []): out[id] = true
	for id: int in behaviour:
		if kind_of_value(behaviour[id]) != "": out[id] = true
	return out


## The belts run as fast as they carry the player. time: seconds, stands still while the game does.
func look_at_view(time: float) -> void:
	_run += clampf(time - _last, -0.5, 0.5) * (-1.0 if turned else 1.0)
	_last = time
	for b in _belts:
		if is_instance_valid(b[0]): b[0].position.x = fposmod(_run * b[1], 8.0)


func open(cells: Dictionary, theme: HdTheme, tileset: String, from: HdPictures, behaviour := {}) -> void:
	values = behaviour
	look = theme
	pictures = from
	_tiles = cells
	_kind = kinds_of(tileset, behaviour)
	_build(cells.keys())


func knows(id: int) -> bool: return _kind.has(id)


func set_tile(cell: Vector2i, id: int) -> void:
	if not _thing.has(cell) and not _kind.has(id): return
	if _again.is_empty(): _build_again.call_deferred()
	_again[cell] = true


func _build_again() -> void:
	var cells := _again.duplicate()
	_again.clear()
	for c: Vector2i in cells.keys():
		for d in [Vector2i.ZERO, Vector2i.LEFT, Vector2i.RIGHT, Vector2i.UP, Vector2i.DOWN]:
			var node: Node3D = _thing.get(c + d)
			if node == null: continue
			for q in _thing.keys():
				if _thing[q] == node:
					cells[q] = true
					_thing.erase(q)
			node.queue_free()
	_build(cells.keys())


func _build(cells: Array) -> void:
	var left := {}
	for c: Vector2i in cells:
		if _tiles.has(c) and _kind.has(_tiles[c]): left[c] = _kind[_tiles[c]]
	while not left.is_empty():
		var first: Vector2i = left.keys()[0]
		var kind: String = left[first]
		left.erase(first)
		var group := {first: _tiles[first]}
		var list := [first]
		var i := 0
		while i < list.size():
			for d in [Vector2i.LEFT, Vector2i.RIGHT, Vector2i.UP, Vector2i.DOWN]:
				var q: Vector2i = list[i] + d
				if left.get(q, "") == kind and list.size() < 900:
					left.erase(q)
					group[q] = _tiles[q]
					list.append(q)
			i += 1
		var node := Node3D.new()
		var box := Rect2i(first, Vector2i.ONE)
		for c: Vector2i in group: box = box.merge(Rect2i(c, Vector2i.ONE))
		node.position = Vector3(box.position.x * CELL, -box.position.y * CELL, 0)
		_meshes.clear()
		_copies.clear()
		_copy = kind in MANY
		_node = node
		call("_" + kind, group, box)
		for material: String in _meshes:
			var m := MeshInstance3D.new()
			m.mesh = _meshes[material].build()
			m.material_override = look.material(material)
			node.add_child(m)
		for key: Array in _copies: node.add_child(StyleWorld.many(_stamps[key[1]] if key[1] is String else _block(key[1], key[2], key[3]), look.material(key[0]), _copies[key][0], _copies[key][1], true))
		add_child(node)
		for c: Vector2i in group: _thing[c] = node


# ---------------------------------------------------------------- tools. Places are pixels from the upper left corner of the thing, y down.
const MANY := ["brickwork", "cliff", "tower", "stones", "tower_wall", "strip", "fence"]

func _with(material: String) -> HdMesh:
	_now = material
	if not _meshes.has(material): _meshes[material] = HdMesh.new()
	_m = _meshes[material]
	_m.xf = Transform3D.IDENTITY
	return _m


## A box from x, y (w wide, h high). z = its front, deep = how far it goes back.
func _box(x: float, y: float, w: float, h: float, z: float, deep: float, r: float, c: Color, seg := 2) -> void:
	if _copy:
		var size := Vector3(snappedf(w, 0.1), snappedf(h, 0.1), snappedf(deep, 0.1))
		var key := [_now, size, snappedf(r, 0.1), seg]
		if not _copies.has(key): _copies[key] = [[], []]
		_copies[key][0].append(Transform3D(Basis.IDENTITY, Vector3(x + w * 0.5, -y - h * 0.5, z - deep * 0.5)))
		_copies[key][1].append(c)
		return
	_m.tint = c
	_m.xf = Transform3D(Basis.IDENTITY, Vector3(x + w * 0.5, -y - h * 0.5, z - deep * 0.5))
	_m.add_round_box(Vector3(w, h, deep), r, seg)
	_m.xf = Transform3D.IDENTITY


## One more copy of the mesh name, see _stamps.
func _put(name: String, material: String, at: Transform3D, c := Color.WHITE) -> void:
	var key := [material, name, 0.0, 0]
	if not _copies.has(key): _copies[key] = [[], []]
	_copies[key][0].append(at)
	_copies[key][1].append(c)


static func _block(size: Vector3, r: float, seg: int) -> ArrayMesh:
	var key := [size, r, seg]
	_lock.lock()
	if not _blocks_made.has(key):
		var m := HdMesh.new()
		m.add_round_box(size, r, seg)
		_blocks_made[key] = m.build()
	var made: ArrayMesh = _blocks_made[key]
	_lock.unlock()
	return made


func _ball(x: float, y: float, z: float, size: Vector3, c: Color, seg := 12, lump := 0.0) -> void:
	_m.tint = c
	_m.xf = Transform3D(Basis.IDENTITY, Vector3(x, -y, z))
	_m.add_blob(size, seg, lump, int(x * 3.0 + y))
	_m.xf = Transform3D.IDENTITY


## A round bar from a to b (pixels, y down) with the radius ra at a and rb at b.
func _bar(a: Vector2, b: Vector2, z: float, ra: float, rb: float, c: Color, seg := 14) -> void:
	var from := Vector3(a.x, -a.y, z)
	var to := Vector3(b.x, -b.y, z)
	var up := (from - to).normalized()
	var side := up.cross(Vector3.BACK).normalized()
	_m.tint = c
	_m.xf = Transform3D(Basis(side, up, side.cross(up)), to)
	var long := from.distance_to(to)
	_m.add_lathe(PackedVector2Array([Vector2(0, long), Vector2(ra * 0.8, long), Vector2(ra, long - ra * 0.2), Vector2(rb, rb * 0.2), Vector2(rb * 0.8, 0), Vector2(0, 0)]), seg)
	_m.xf = Transform3D.IDENTITY


func _picture(group: Dictionary, box: Rect2i) -> Image:
	var img := Image.create_empty(box.size.x * CELL, box.size.y * CELL, false, Image.FORMAT_RGBA8)
	for c: Vector2i in group: pictures.paint(group[c], img, (c - box.position) * CELL)
	return img


static func _bright(c: Color) -> float: return maxf(c.r, maxf(c.g, c.b)) if c.a > 0.5 else 0.0


# Areas of the picture that belong together: [Rect2i, colour, number of pixels]. same(a, b) decides whether neighbours do.
static func _areas(img: Image, wanted: Callable, same: Callable) -> Array:
	var w := img.get_width()
	var h := img.get_height()
	var seen := PackedByteArray()
	seen.resize(w * h)
	var out := []
	for y in h: for x in w:
		if seen[y * w + x]: continue
		seen[y * w + x] = 1
		var c := img.get_pixel(x, y)
		if not wanted.call(c): continue
		var list := PackedInt32Array([y * w + x])
		var lo := Vector2i(x, y)
		var hi := lo
		var sum := Color(0, 0, 0)
		var i := 0
		while i < list.size():
			var p := Vector2i(list[i] % w, list[i] / w)
			var here := img.get_pixelv(p)
			i += 1
			sum += here
			lo = Vector2i(mini(lo.x, p.x), mini(lo.y, p.y))
			hi = Vector2i(maxi(hi.x, p.x), maxi(hi.y, p.y))
			for d in [Vector2i.LEFT, Vector2i.RIGHT, Vector2i.UP, Vector2i.DOWN]:
				var q: Vector2i = p + d
				if q.x < 0 or q.y < 0 or q.x >= w or q.y >= h or seen[q.y * w + q.x]: continue
				var there := img.get_pixelv(q)
				if not wanted.call(there) or not same.call(here, there): continue
				seen[q.y * w + q.x] = 1
				list.append(q.y * w + q.x)
		var n := float(list.size())
		out.append([Rect2i(lo, hi - lo + Vector2i.ONE), Color(sum.r / n, sum.g / n, sum.b / n), list.size()])
	return out


# The same for everything lighter than light (0..1), much quicker.
static func _light_areas(img: Image, light: float) -> Array:
	var w := img.get_width()
	var data := img.get_data()
	var level := int(light * 255.0)
	var free := PackedByteArray()
	free.resize(data.size() / 4)
	for i in free.size():
		var o := i * 4
		if data[o + 3] > 127 and (data[o] > level or data[o + 1] > level or data[o + 2] > level or level <= 0): free[i] = 1
	var out := []
	var at := free.find(1)
	while at >= 0:
		free[at] = 0
		var list := PackedInt32Array([at])
		var x0 := w
		var x1 := 0
		var y1 := 0
		var r := 0
		var g := 0
		var b := 0
		var k := 0
		while k < list.size():
			var i := list[k]
			k += 1
			var x := i % w
			if x < x0: x0 = x
			if x > x1: x1 = x
			if i > y1: y1 = i
			r += data[i * 4]
			g += data[i * 4 + 1]
			b += data[i * 4 + 2]
			if x > 0 and free[i - 1]:
				free[i - 1] = 0
				list.append(i - 1)
			if x < w - 1 and free[i + 1]:
				free[i + 1] = 0
				list.append(i + 1)
			if i >= w and free[i - w]:
				free[i - w] = 0
				list.append(i - w)
			if i + w < free.size() and free[i + w]:
				free[i + w] = 0
				list.append(i + w)
		var n := 255.0 * k
		out.append([Rect2i(x0, at / w, x1 - x0 + 1, y1 / w - at / w + 1), Color(r / n, g / n, b / n), k])
		at = free.find(1, at)
	return out


# ---------------------------------------------------------------- doors
func _sign_door(group: Dictionary, box: Rect2i) -> void:
	var up: bool = group.values().has(58) or group.values().has(60) or group.values().has(62)
	var w := box.size.x * 16.0
	var h := box.size.y * 16.0
	var gold := Color("#f0b428")
	_with("gold")
	_box(0.5, 0.5, w - 1, h - 0.5, -1.5, 9, 2.2, Color("#d99a18"))
	_with("wood")
	for i in 3: _box(3.5 + i * (w - 7) / 3.0, 3.5, (w - 7) / 3.0 - 0.6, h - 6.5, -0.4, 4, 0.9, [gold, Color("#e8a820"), gold][i])
	_with("gold")
	for e in [[0.5, 0.5, w - 1, 3.4], [0.5, h - 3.6, w - 1, 3.4], [0.5, 0.5, 3.4, h - 1], [w - 3.9, 0.5, 3.4, h - 1]]: _box(e[0], e[1], e[2], e[3], 0.6, 5, 1.2, Color("#ffd55a"))
	# the cross of buttons with the arrow that says what to press
	_with("iron")
	var x := w * 0.5
	var y := 21.0 if up else 13.0
	var dark := Color("#20384a")
	var blue := Color("#4f8296")
	for k in 2:
		var g := 1.1 if k == 0 else 0.0
		var c := gold.lightened(0.35) if k == 0 else dark
		_box(x - 10 - g, y - 3.6 - g, 20 + g * 2, 7.2 + g * 2, 1.4 + (1 - g) * 1.0, 3, 1.4, c)
		_box(x - 3.6 - g, y - 10 - g, 7.2 + g * 2, 20 + g * 2, 1.4 + (1 - g) * 1.0, 3, 1.4, c)
	_ball(x, y, 2.4, Vector3(2.6, 2.6, 1.1), blue)
	for d in [Vector2(-7.4, 0), Vector2(7.4, 0), Vector2(0, -7.4), Vector2(0, 7.4)]: _box(x + d.x - 1.4, y + d.y - 1.4, 2.8, 2.8, 2.9, 1.4, 0.6, blue)
	var tip := y - 16.0 if up else y + 16.0
	var foot := y - 11.6 if up else y + 11.6
	_m.tint = dark
	_m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, 1.2))
	_m.add_plate(PackedVector2Array([Vector2(x - 5, -foot), Vector2(x + 5, -foot), Vector2(x, -tip)] if up else [Vector2(x - 5, -foot), Vector2(x, -tip), Vector2(x + 5, -foot)]), 2.4, 0.5)
	_m.xf = Transform3D.IDENTITY
	if h > 40: _box(4.5, h - 20, 6.5, 8.5, 1.6, 2.4, 1.6, dark); _box(5.9, h - 18.4, 3.7, 4.4, 2.3, 2.0, 1.0, blue)


func _iron_door(_group: Dictionary, box: Rect2i) -> void:
	var w := box.size.x * 16.0
	var h := box.size.y * 16.0
	_with("iron")
	_box(0.5, 0.5, w - 1, h - 0.5, -1.5, 9, 1.6, Color("#6d6a78"))
	for i in 3: _box(3.2 + i * (w - 6.4) / 3.0, 3.2, (w - 6.4) / 3.0 - 0.7, h - 5.6, -0.2, 4, 1.0, [Color("#a5a2ae"), Color("#96939f"), Color("#8a8794")][i])
	for y in [7.0, h - 7.0]: for i in 6: _ball(5.6 + i * (w - 11.2) / 5.0, y, 0.0, Vector3(1.1, 1.1, 0.9), Color("#c8c6d2"), 8)
	for x in [0.4, w - 3.2]: _box(x, 0.4, 2.8, h - 0.4, 0.8, 5, 1.0, Color("#bdbac8"))
	_box(0.4, 0.4, w - 0.8, 2.8, 0.8, 5, 1.0, Color("#bdbac8"))


func _gate(_group: Dictionary, _box_: Rect2i) -> void:
	var stone := Color("#6f8580")
	_with("stone")
	_box(-0.5, 0, 81, 9, 2, 20, 1.6, stone.lightened(0.08))
	_box(3, 9, 74, 6, 0, 17, 1.4, stone.darkened(0.1))
	for x in [2.0, 64.0]:
		for i in 6: _box(x + (0.4 if i % 2 else 0.0), 15 + i * 10.8, 14 - (0.8 if i % 2 else 0.0), 10.4, 1, 16, 1.8, stone.darkened(0.12 if i % 2 else 0.0).lightened(0.06 if i == 0 else 0.0))
	_with("wood")
	for x in [16.0, 40.3]:
		_box(x, 15, 23.7, 65, -5, 6, 1.2, Color("#8e1410"))
		_box(x + 3, 18, 17.7, 59, -3.8, 4, 1.4, Color("#c4201a"))
	_with("gold")
	for x in [27.8, 52.2]: for i in 5: _ball(x, 25 + i * 11.4, -3.6, Vector3(3.6, 3.6, 2.8), Color("#ff9a34"), 14)


# ---------------------------------------------------------------- small things, tile by tile
func _each(group: Dictionary, box: Rect2i, what: Callable) -> void:
	for c: Vector2i in group:
		var o := Vector2((c - box.position) * CELL)
		what.call(o.x, o.y, group[c], c)


func _ring(group: Dictionary, box: Rect2i) -> void:
	_with("gold")
	_each(group, box, func(x: float, y: float, _id: int, _c: Vector2i) -> void:
		var line := PackedVector2Array()
		for i in 25:
			var a := TAU * i / 24.0
			var p := Vector2(cos(a), sin(a))
			line.append(Vector2(x + 8.0 + signf(p.x) * pow(absf(p.x), 0.6) * 5.6, -y - 7.0 + signf(p.y) * pow(absf(p.y), 0.6) * 4.6))
		_m.tint = Color("#ffb21e")
		_m.add_stroke(line, 4.2, 5.0, 1.9, false))


func _outline(group: Dictionary, box: Rect2i) -> void:
	_with("pane")
	_each(group, box, func(x: float, y: float, _id: int, _c: Vector2i) -> void:
		for i in 3:
			for q in [[1.4 + i * 4.9, 0.6, 3.2, 1.1], [1.4 + i * 4.9, 14.3, 3.2, 1.1], [0.6, 1.4 + i * 4.9, 1.1, 3.2], [14.3, 1.4 + i * 4.9, 1.1, 3.2]]:
				_box(x + q[0], y + q[1], q[2], q[3], 0.6, 1.2, 0.4, Color(0.86, 0.88, 0.95), 1))


func _clamp(group: Dictionary, box: Rect2i) -> void:
	_each(group, box, func(x: float, y: float, _id: int, _c: Vector2i) -> void:
		_with("wood")
		_box(x + 0.4, y + 2.5, 15.2, 11, 2, 9, 1.5, Color("#c0803c"))
		_with("iron")
		_box(x + 2.4, y + 0.2, 11.2, 15.6, 6, 13, 2.2, Color("#4c5662"))
		for k in [4.0, 12.0]: _ball(x + 8, y + k, 6.0, Vector3(1.6, 1.6, 1.3), Color("#b8c4cc"), 10))


func _bulb(group: Dictionary, box: Rect2i) -> void:
	_with("gold")
	_each(group, box, func(x: float, y: float, _id: int, _c: Vector2i) -> void: _ball(x + 8, y + 0.5, 2, Vector3(4, 4, 4), Color("#e02a24"), 14))


func _vine(group: Dictionary, box: Rect2i) -> void:
	_with("leafy")
	var h := box.size.y * 16.0
	for k in 2:
		var line := PackedVector2Array()
		for i in int(h / 2.0) + 1: line.append(Vector2(8.0 + sin(i * 2.0 / 16.0 * TAU + k * PI) * 1.9, -i * 2.0))
		_m.tint = [Color("#2fae35"), Color("#1f8a2a")][k]
		_m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, 1.0 - k * 2.0))
		_m.add_stroke(line, 3.4, 3.4, 1.6)
	_m.xf = Transform3D.IDENTITY
	for i in range(0, int(h / 8.0)):
		var s := 1.0 if i % 2 else -1.0
		_m.tint = Color("#4fd444") if i % 3 else Color("#3cbf3c")
		_m.xf = Transform3D(Basis(Vector3.BACK, s * -0.6), Vector3(8.0 + s * 4.6, -4.0 - i * 8.0, 1.5))
		_m.add_blob(Vector3(3.4, 2.1, 1.0), 10)
	_m.xf = Transform3D.IDENTITY


func _puff(_group: Dictionary, box: Rect2i) -> void:
	_with("wild")
	var w := box.size.x * 16.0
	for b in [[0.18, 9, 9], [0.42, 12, 12], [0.66, 10, 11], [0.86, 8, 8.5]]: _ball(w * b[0], b[1], -4, Vector3(b[2] * 1.15, b[2], 7), Color("#f4f8ff"), 18, 0.05)


func _snow(group: Dictionary, box: Rect2i) -> void:
	_with("wild")
	_each(group, box, func(x: float, y: float, _id: int, c: Vector2i) -> void:
		var edge := 1.0
		if not group.has(c + Vector2i.LEFT) or not group.has(c + Vector2i.RIGHT): edge = 0.62
		_ball(x + 8, y + 16.5, -5, Vector3(11, 9.5 * edge + (c.x * 7 % 3) * 0.7, 8), Color("#eef4ff"), 18, 0.05))


# ---------------------------------------------------------------- stones: every light part of the picture is one block, the dark lines are the gaps
func _stones(group: Dictionary, box: Rect2i) -> void: _blocks(group, box, 0.36, 7.0, 12.0, true)
# A wall of bricks behind the level, 16 x 8 each, every second course moved. Where they are and how bright comes from the picture.
var _parts_of := {}   # tile id -> colour of its four quarters, null = empty

func _quarters(id: int) -> Array:
	if not _parts_of.has(id):
		var img := Image.create_empty(CELL, CELL, false, Image.FORMAT_RGBA8)
		pictures.paint(id, img, Vector2i.ZERO)
		var out := []
		for q in 4:
			var sum := Color(0, 0, 0)
			var n := 0
			for y in 8: for x in 8:
				var c := img.get_pixel((q & 1) * 8 + x, (q >> 1) * 8 + y)
				if c.a < 0.5: continue
				sum += c
				n += 1
			out.append(Color(sum.r / n, sum.g / n, sum.b / n) if n > 20 else null)
		_parts_of[id] = out
	return _parts_of[id]


func _brickwork(group: Dictionary, box: Rect2i) -> void:
	_with("block")
	for c: Vector2i in group:
		var o := Vector2((c - box.position) * CELL)
		var own := _quarters(group[c])
		for row in 2:
			var from := row * 2
			var y := o.y + row * 8.0
			if own[from] == null and own[from + 1] == null: continue
			_box(o.x, y - 0.2, 16.0, 8.4, -9.5, 3, 0.1, Color("#16201a"), 1)
			var bricks := []   # [x, wide, colour]
			if row == 0: bricks.append([0, 16, own[0] if own[0] != null else own[1]])
			else:
				if own[2] != null and not group.has(c + Vector2i.LEFT): bricks.append([0, 8, own[2]])
				if own[3] != null: bricks.append([8, 16 if group.has(c + Vector2i.RIGHT) and _quarters(group[c + Vector2i.RIGHT])[2] != null else 8, own[3]])
			for b in bricks:
				var k := absi(c.x * 7 + c.y * 13 + row * 5) % 5
				_box(o.x + b[0] + 0.4, y + 0.4, b[1] - 0.8, 7.2, -8.2 + k * 0.25, 3.4, 1.1, (b[2] as Color).lightened(0.05 + k * 0.025))

func _flagpole(_group: Dictionary, box: Rect2i) -> void:
	_with("pole")
	_bar(Vector2(8, 3), Vector2(8, box.size.y * 16), 0, 1.7, 1.7, Color("#eef0ff"))
	_with("gold")
	_ball(8, 4, 0, Vector3(4, 4, 4), Color("#2fd02c"), 18)


# A coin that is only there while the P switch counts
func _outline_coin(group: Dictionary, box: Rect2i) -> void:
	_with("pane")
	_each(group, box, func(x: float, y: float, _id: int, _c: Vector2i) -> void:
		for i in 12:
			var a := TAU * (i + 0.5) / 12.0
			_ball(x + 8 + cos(a) * 5.9, y + 8 + sin(a) * 6.9, 0, Vector3(0.95, 0.95, 0.95), Color(0.9, 0.92, 0.98), 6))


func _dotted_coin(group: Dictionary, box: Rect2i) -> void:
	_with("pane")
	_each(group, box, func(x: float, y: float, _id: int, _c: Vector2i) -> void:
		for i in 14:
			var a := TAU * i / 14.0
			_ball(x + 8 + cos(a) * 6.6, y + 8 + sin(a) * 7.2, 0, Vector3(0.9, 0.9, 0.9), Color("#ffce4a"), 6))


func _molten(group: Dictionary, box: Rect2i) -> void:
	_with("lava")
	_each(group, box, func(x: float, y: float, _id: int, c: Vector2i) -> void:
		var f := _m.v.size()
		for q in [[0, 0], [16, 0], [16, 16], [0, 16]]: _m.vert(Vector3(x + q[0], -y - q[1], 9), Vector3.BACK, Vector2(c.x * 16 + q[0], c.y * 16 + q[1]))
		_m.quad(f, f + 1, f + 2, f + 3)
		if group.has(c + Vector2i.UP): return
		f = _m.v.size()
		for q in [[0, -14], [16, -14], [16, 9], [0, 9]]: _m.vert(Vector3(x + q[0], -y, q[1]), Vector3.UP, Vector2(c.x * 16 + q[0], c.y * 16 - 9 + q[1]))
		_m.quad(f, f + 1, f + 2, f + 3))


# A round lid with bars
func _grate(_group: Dictionary, box: Rect2i) -> void:
	_with("iron")
	var middle := Vector2(box.size) * CELL * 0.5
	_m.xf = Transform3D(Basis(Vector3.RIGHT, PI / 2), Vector3(middle.x, -middle.y, -6))
	_m.tint = Color("#2f8a55")
	_m.add_lathe(PackedVector2Array([Vector2(11.4, 0.5), Vector2(11.4, 3.2), Vector2(12.2, 4), Vector2(14.6, 4), Vector2(15.4, 3.2), Vector2(15.4, -4)]), 36)
	_m.tint = Color("#0c1a14")
	_m.add_lathe(PackedVector2Array([Vector2(0, 0.6), Vector2(12, 0.6)]), 36)
	_m.xf = Transform3D.IDENTITY
	for i in 4:
		var x := (i - 1.5) * 5.4
		var h := sqrt(144.0 - x * x)
		_bar(middle + Vector2(x, -h), middle + Vector2(x, h), -3.6, 1.3, 1.3, Color("#3aa066"), 10)


func _is_step(c: Vector2i) -> bool: return _tiles.get(c, 0) in [436, 447]


# Stones of a hidden stair. A single one next to a beam cannot be seen in the game: the stair is out when there is a row of them.
func _steps(group: Dictionary, box: Rect2i) -> void:
	if box.size.x > 1: _blocks(group, box, 0.36, 7.0, 12.0, true)


# Slanted beams of a stair, two rows down for one tile to the side. Where they lie comes from the dark part of the picture. The light part
# is a step: like in the game it is only there while the switch is pressed, then the game also lays the stones 436 or 447 beside it.
func _board(group: Dictionary, box: Rect2i) -> void:
	var img := _picture(group, box)
	var lean := 0.5
	for id in [430, 446, 459, 475]: if group.values().has(id): lean = -0.5
	var w := img.get_width()
	var h := img.get_height()
	var lines := {}   # place across the beams -> [number of pixels, first and last row]
	var sum := Color(0, 0, 0)
	var n := 0.0
	for y in h: for x in w:
		var c := img.get_pixel(x, y)
		if c.a < 0.5 or _bright(c) > 0.55: continue
		var u := floori(x + y * lean)
		var line: Array = lines.get(u, [0, y, y])
		lines[u] = [line[0] + 1, line[1], y]
		sum += c
		n += 1.0
	_with("wood")
	var tone := Color(sum.r / maxf(n, 1.0), sum.g / maxf(n, 1.0), sum.b / maxf(n, 1.0)).lightened(0.16)
	var all := lines.keys()
	all.sort()
	var full := func(k: int) -> bool: return lines[all[k]][0] > (lines[all[k]][2] - lines[all[k]][1] + 1) * 0.62
	var from := 0
	while from < all.size():   # neighbours that are mostly filled are one beam
		if not full.call(from):
			from += 1
			continue
		var to := from
		while to + 1 < all.size() and all[to + 1] == all[to] + 1 and full.call(to + 1): to += 1
		if to - from >= 2:
			var top := h
			var low := 0
			for k in range(from, to + 1):
				top = mini(top, lines[all[k]][1])
				low = maxi(low, lines[all[k]][2] + 1)
			var a: float = all[from]
			var b: float = all[to] + 1
			_m.tint = tone
			_m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, -6))
			_m.add_plate(PackedVector2Array([Vector2(a - low * lean, -low), Vector2(b - low * lean, -low), Vector2(b - top * lean, -top), Vector2(a - top * lean, -top)]), 6.0, 0.8, 2)
			_m.xf = Transform3D.IDENTITY
		from = to + 1
	_each(group, box, func(x: float, y: float, id: int, cell: Vector2i) -> void:
		var steps := false
		for k in range(-4, 4):
			for row in 2: steps = steps or _is_step(cell + Vector2i(k, row)) and _is_step(cell + Vector2i(k + 1, row))
		if not steps: return
		var one := Image.create_empty(CELL, CELL, false, Image.FORMAT_RGBA8)
		pictures.paint(id, one, Vector2i.ZERO)
		_with("block")
		for a in _light_areas(one, 0.55):
			var r: Rect2i = a[0]
			if a[2] > 12: _box(x + r.position.x, y + r.position.y, r.size.x, r.size.y, 5, 12, 1.2, a[1]))


# A free standing wall of large blocks, 32 x 16 each
func _tower(group: Dictionary, box: Rect2i) -> void:
	_with("block")
	for c: Vector2i in group:
		var o := Vector2((c - box.position) * CELL)
		_box(o.x, o.y - 0.2, 16, 16.4, 5.5, 13, 0.1, Color("#3a3444"), 1)
		var first := (c.x - box.position.x + c.y) % 2 == 0
		if not first and group.has(c + Vector2i.LEFT): continue   # the left one reaches over it
		var wide := 32.0 if first and group.has(c + Vector2i.RIGHT) else 16.0
		var tone: Color = _quarters(group[c]).filter(func(q) -> bool: return q != null)[0]
		var k := absi(c.x * 7 + c.y * 13) % 5
		_box(o.x + 0.5, o.y + 0.5, wide - 1.0, 15.0, 7, 15, 2.0, tone.lightened(0.14 + k * 0.03), 3)


func _dots(group: Dictionary, box: Rect2i) -> void:
	_with("pane")
	_each(group, box, func(x: float, y: float, _id: int, _c: Vector2i) -> void:
		for q in [[1, 1], [9, 1], [1, 9], [9, 9]]:
			for e in [[0, 0, 6, 1], [0, 5, 6, 1], [0, 0, 1, 6], [5, 0, 1, 6]]: _box(x + q[0] + e[0], y + q[1] + e[1], e[2], e[3], 0.5, 1.0, 0.3, Color(0.8, 0.88, 0.95), 1))


# A striped board along the wall
func _strip(_group: Dictionary, box: Rect2i) -> void:
	_with("wood")
	var h := box.size.y * 16.0
	_box(0, 0, 3, h, -2, 8, 0.8, Color("#3c2a4c"))
	_box(13.6, 0, 2.4, h, -2, 8, 0.8, Color("#b4a8a0"))
	for i in int(h / 8.0): _box(3, i * 8.0 + 0.2, 10.6, 7.6, -3, 6, 0.8, Color("#8c8286") if i % 2 else Color("#9d9396"))


# Rough rock behind the level: standing pillars, no two alike. It lies well behind everything one can walk on.
func _cliff(group: Dictionary, box: Rect2i) -> void:
	_with("wild")
	var tones := [Color("#4d4a40"), Color("#444138"), Color("#565247"), Color("#49463c")]
	for x in box.size.x:
		var y := 0
		while y < box.size.y:
			var c := box.position + Vector2i(x, y)
			if not group.has(c):
				y += 1
				continue
			var n := 1
			while group.has(c + Vector2i(0, n)): n += 1
			_box(x * 16, y * 16, 16, n * 16, -13, 4, 0.1, Color("#26241e"), 1)
			var at := y * 16.0
			var k := absi(c.x * 11 + c.y * 5)
			while at < (y + n) * 16.0 - 1.0:
				var high := minf(20.0 + (k * 7) % 7 * 4, (y + n) * 16.0 - at)
				if (y + n) * 16.0 - at - high < 8.0: high = (y + n) * 16.0 - at
				_box(x * 16 - 0.6, at, 17.2, high + 0.6, -8.5 + (k * 5 % 5) * 0.8, 9, 4.2, tones[k % 4], 3)
				at += high
				k += 3
			y += n


func _studs(group: Dictionary, box: Rect2i) -> void: _blocks(group, box, 0.4, 6.0, 9.0, true, true)

func _blocks(group: Dictionary, box: Rect2i, light: float, front: float, deep: float, back: bool, by_colour := false) -> void:
	var img := _picture(group, box)
	_with("block")
	if not by_colour:   # what is light depends on the picture: the stones of some walls are all dark
		var mean := 0.0
		for a in _light_areas(img, 0.0): mean = maxf(mean, _bright(a[1]))
		light = mean * 0.8
	var all := _light_areas(img, light)
	if by_colour: all = _areas(img, func(c: Color) -> bool: return _bright(c) > light, func(p: Color, q: Color) -> bool: return absf(p.h - q.h) < 0.2 or absf(p.h - q.h) > 0.8 or minf(p.s, q.s) < 0.25)
	for a in all:
		var r: Rect2i = a[0]
		if a[2] < 5: continue
		if a[2] < r.get_area() * 0.5 and r.size.x > 14 and r.size.y > 14:   # a line of blocks around a corner: one by one
			for y in range(r.position.y / 8, r.end.y / 8 + 1): for x in range(r.position.x / 8, r.end.x / 8 + 1):
				var c: Color = img.get_pixel(mini(x * 8 + 3, img.get_width() - 1), mini(y * 8 + 3, img.get_height() - 1))
				if c.a > 0.5 and _bright(c) > light: _box(x * 8 + 0.3, y * 8 + 0.3, 7.4, 7.4, front, deep, 1.4, a[1])
			continue
		_box(r.position.x - 0.4, r.position.y - 0.3, r.size.x + 0.8, r.size.y + 0.9, front, deep, minf(1.5, minf(r.size.x, r.size.y) * 0.3), a[1])
	if not back: return
	# what holds them together: a dark core behind, in the outline of the picture
	for a in _light_areas(img, 0.0):
		var r: Rect2i = a[0]
		if a[2] < r.get_area() * 0.6: continue
		_box(r.position.x + 0.4, r.position.y + 0.4, r.size.x - 0.8, r.size.y - 0.8, front - 1.2, deep - 2.4, 0.6, (a[1] as Color).darkened(0.62), 1)


func _plates(group: Dictionary, box: Rect2i) -> void:
	_with("iron")
	for c: Vector2i in group:
		if group[c] != 336: continue
		var w := 1
		while group.get(c + Vector2i(w, 0), 0) in [337, 338] and w < 6:
			w += 1
			if group[c + Vector2i(w - 1, 0)] == 338: break
		var h := 1
		while group.get(c + Vector2i(0, h), 0) in [339, 342] and h < 6:
			h += 1
			if group[c + Vector2i(0, h - 1)] == 342: break
		var o := Vector2((c - box.position) * CELL)
		_box(o.x + 0.2, o.y, w * 16 - 0.4, h * 16 - 0.2, 7, 16, 2.4, Color("#7f8560"), 3)
		_box(o.x + 3, o.y + 3, w * 16 - 6, h * 16 - 6, 7.9, 4, 1.6, Color("#969c74"), 3)
		for x in [6.5, w * 16 - 6.5]: for y in [6.5, h * 16 - 6.5]: _ball(o.x + x, o.y + y, 7.9, Vector3(1.9, 1.9, 1.5), Color("#c6caa2"), 10)


# ---------------------------------------------------------------- what hurts, moves or can be climbed
# Two steel points per tile. They stand on the side their value names.
func _spikes(group: Dictionary, box: Rect2i) -> void:
	if not _stamps.has("spikes"):
		var m := HdMesh.new()
		for x in [-4.0, 4.0]:
			m.xf = Transform3D(Basis.IDENTITY, Vector3(x, -8, 0))
			m.tint = Color("#eef6ff")
			m.add_lathe(PackedVector2Array([Vector2(0, 15.6), Vector2(0.5, 15.0), Vector2(3.7, 2.2), Vector2(3.9, 1.2)]), 14)
			m.tint = Color("#5c6a78")
			m.add_lathe(PackedVector2Array([Vector2(3.9, 1.2), Vector2(4.3, 0.9), Vector2(4.3, 0)]), 14)
		_stamps["spikes"] = m.build()
	const TURN := {0x10010002: 0.0, 0x10010003: PI, 0x10017000: PI / 2, 0x10017001: -PI / 2}
	for c: Vector2i in group:
		var o := (c - box.position) * CELL
		var turn: float = TURN.get(int(values.get(group[c], 0)) & 0xffffffff, 0.0)
		for z in [4.0, -5.0]:
			_put("spikes", "pole", Transform3D(Basis(Vector3.BACK, turn), Vector3(o.x + 8, -o.y - 8, z)), Color.WHITE if z > 0 else Color(0.72, 0.76, 0.82))


# A chain of plates around two drums. The game carries whoever stands on it 0.5 or 1 pixel per step to one side.
func _belt(group: Dictionary, box: Rect2i) -> void:
	const SPEED := {0x14000: 30.0, 0x14001: 60.0, 0x15000: -30.0, 0x15001: -60.0}
	if not _stamps.has("link"):
		var m := HdMesh.new()
		m.add_round_box(Vector3(6.6, 3.6, 17), 1.0, 2)
		m.xf = Transform3D(Basis.IDENTITY, Vector3(4, 0, 0))
		m.tint = Color(0.35, 0.3, 0.32)
		m.add_round_box(Vector3(3.0, 1.8, 12), 0.6, 1)
		_stamps["link"] = m.build()
	for c: Vector2i in group:
		if group.has(c + Vector2i.LEFT): continue
		var n := 1
		while group.has(c + Vector2i(n, 0)): n += 1
		var o := Vector2((c - box.position) * CELL)
		var long := n * 16.0
		_with("iron")
		_box(o.x + 5, o.y + 3.4, long - 10, 9.2, 5, 11, 1.0, Color("#3c3a44"))
		for i in n: _ball(o.x + 8 + i * 16, o.y + 8, 5.2, Vector3(3.0, 3.0, 1.6), Color("#8c8a98"), 14)
		for x in [o.x + 7.2, o.x + long - 7.2]:
			_m.tint = Color("#c46a2c")
			_m.xf = Transform3D(Basis(Vector3.RIGHT, PI / 2), Vector3(x, -o.y - 8, 0))
			_m.add_lathe(PackedVector2Array([Vector2(0, 8.8), Vector2(2.2, 8.8), Vector2(2.6, 8.2), Vector2(6.4, 8.2), Vector2(7.2, 7.4), Vector2(7.2, -8)]), 28)
			_m.xf = Transform3D.IDENTITY
		for lower in 2:   # the upper plates run one way, the lower ones back
			var places := []
			var tones := []
			for i in range(0, int((long - 16.0) / 8.0) + 1):
				places.append(Transform3D(Basis.IDENTITY, Vector3(o.x + 4.5 + i * 8.0, -o.y - (14.0 if lower else 2.0), 0)))
				tones.append(Color("#f08a3c") if i % 2 else Color("#d8702c"))
			var links := StyleWorld.many(_stamps["link"], look.material("used"), places, tones, true)
			_node.add_child(links)
			_belts.append([links, float(SPEED.get(int(values.get(group[c], 0)), 30.0)) * (-1.0 if lower else 1.0)])


func _rope(group: Dictionary, box: Rect2i) -> void:
	_with("wood")
	for c: Vector2i in group:
		if group.has(c + Vector2i.LEFT): continue
		var n := 1
		while group.has(c + Vector2i(n, 0)): n += 1
		var o := Vector2((c - box.position) * CELL)
		for k in 3:
			var line := PackedVector2Array()
			for i in range(-1, n * 8 + 2): line.append(Vector2(o.x + i * 2.0, -o.y - 11.5 + sin(i * 2.0 / 12.0 * TAU + k * TAU / 3) * 1.1))
			_m.tint = [Color("#e8b440"), Color("#d09a2c"), Color("#f4c85c")][k]
			_m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, cos(k * TAU / 3) * 1.2))
			_m.add_stroke(line, 2.4, 2.4, 1.1)
		_m.xf = Transform3D.IDENTITY


func _pole(group: Dictionary, box: Rect2i) -> void:
	for x in box.size.x:
		for y in box.size.y:
			var c := box.position + Vector2i(x, y)
			if not group.has(c) or group.has(c + Vector2i.UP): continue
			var n := 1
			while group.has(c + Vector2i(0, n)): n += 1
			var o := Vector2(x * 16 + 8, y * 16)
			_with("gold")
			_bar(o + Vector2(0, 3), o + Vector2(0, n * 16), -3, 3.4, 3.4, Color("#ffb820"), 18)
			_with("pole")
			for i in int(n * 16 / 8.0) - 1:   # white band around it
				_m.xf = Transform3D(Basis(Vector3.BACK, 0.5), Vector3(o.x, -o.y - 9 - i * 8.0, -3))
				_m.tint = Color("#fff6dc")
				_m.add_lathe(PackedVector2Array([Vector2(3.3, 1.6), Vector2(4.1, 1.0), Vector2(4.1, -1.0), Vector2(3.3, -1.6)]), 20)
			_m.xf = Transform3D.IDENTITY
			_with("gold")
			_ball(o.x, o.y + 3, -3, Vector3(5.6, 5.0, 5.6), Color("#e02a24"), 18)


# Wire fence to climb on, in a steel frame, with gates in it.
func _fence(group: Dictionary, box: Rect2i) -> void:
	if not _stamps.has("wire"):
		var m := HdMesh.new()
		for way in [-1.0, 1.0]:
			for i in 2:
				for part in 2:
					var a := Vector2(-8, (-8 + i * 8 + 4) * way)
					m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, way * 0.5))
					var from := Vector2(-8.0 + (i * 8.0 if part == 0 else 0.0), -8.0 + (0.0 if part == 0 else i * 8.0))
					if part == 1 and i == 0: continue
					var long := minf(8.0 - from.x, 8.0 - from.y)
					m.add_stroke(PackedVector2Array([from * Vector2(1, way), (from + Vector2(long, long)) * Vector2(1, way)]), 1.3, 1.3, 0.6, false)
		_stamps["wire"] = m.build()
	const SIDES := {0x2: "LT", 0x3: "T", 0x4: "RT", 0x5: "L", 0x7: "R", 0x8: "LB", 0x9: "B", 0xa: "RB", 0xb: "LT", 0xc: "T", 0xd: "RT", 0xe: "L", 0x10: "R", 0x11: "LB", 0x12: "B", 0x13: "RB"}
	_with("iron")
	for c: Vector2i in group:
		var o := Vector2((c - box.position) * CELL)
		var v := int(values.get(group[c], 0)) & 0xff
		if v < 0xb or group[c] >= 800: _put("wire", "iron", Transform3D(Basis.IDENTITY, Vector3(o.x + 8, -o.y - 8, -7)), Color("#a8b0be"))
		var inner := v >= 0xb
		var thick := 2.6 if inner else 5.0
		var tone := Color("#dfe6f2") if inner else Color("#aeb8c8")
		for side in SIDES.get(v, ""):
			match side:
				"L": _box(o.x, o.y, thick, 16, -4.5, 5, 0.8, tone, 1)
				"R": _box(o.x + 16 - thick, o.y, thick, 16, -4.5, 5, 0.8, tone, 1)
				"T": _box(o.x, o.y, 16, thick, -4.4, 5, 0.8, tone, 1)
				"B": _box(o.x, o.y + 16 - thick, 16, thick, -4.4, 5, 0.8, tone, 1)
		if not inner and v != 6 and (c.x + c.y) % 2 == 0: _ball(o.x + (2.5 if v in [2, 5, 8] else 13.5 if v in [4, 7, 0xa] else 8.0), o.y + (2.5 if v in [2, 3, 4] else 13.5 if v in [8, 9, 0xa] else 8.0), -4.3, Vector3(1.3, 1.3, 1.0), Color("#eef2fa"), 8)


# ---------------------------------------------------------------- turned things: columns, posts, stems and stone teeth, from the outline of their picture
func _turned(group: Dictionary, box: Rect2i) -> void:
	var img := _picture(group, box)
	var w := img.get_width()
	var h := img.get_height()
	var rows := []   # [middle, half, colour]
	for y in h:
		var a := -1
		var b := -1
		var sum := Color(0, 0, 0)
		var n := 0.0
		for x in w:
			var c := img.get_pixel(x, y)
			if c.a < 0.5: continue
			if a < 0: a = x
			b = x
			sum += c
			n += 1.0
		rows.append(null if a < 0 else [(a + b + 1) * 0.5, (b + 1 - a) * 0.5, Color(sum.r / n, sum.g / n, sum.b / n).lightened(0.08)])
	_with("column")
	var y := 0
	while y < h:
		if rows[y] == null:
			y += 1
			continue
		var end := y
		while end + 1 < h and rows[end + 1] != null and absf(rows[end + 1][0] - rows[y][0]) < 3.0: end += 1
		_lathe_rows(rows, y, end)
		y = end + 1


func _lathe_rows(rows: Array, from: int, to: int) -> void:
	var middle: float = rows[(from + to) / 2][0]
	const SEG := 26
	var first := _m.v.size()
	var count := 0
	for y in range(from, to + 2):
		var a: Array = rows[mini(y, to)]
		var b: Array = rows[maxi(y - 1, from)]
		var r: float = (a[1] + b[1]) * 0.5
		var lean: float = clampf(b[1] - a[1], -1.5, 1.5)
		var c: Color = (a[2] as Color).lerp(b[2], 0.5)
		for s in SEG + 1:
			var t := TAU * s / SEG
			_m.vert(Vector3(middle + sin(t) * r, -y, -8.0 + cos(t) * minf(r, 13.0)), Vector3(sin(t), -lean, cos(t)), Vector2(float(s) / SEG, y), c)
		count += 1
	_m.grid(first, count, SEG + 1)
	for end in 2:   # lids
		var y := from if end == 0 else to + 1
		var row: Array = rows[from if end == 0 else to]
		var up := Vector3.UP if end == 0 else Vector3.DOWN
		var o := _m.vert(Vector3(middle, -y, -8), up, Vector2.ZERO, row[2])
		var f := _m.v.size()
		for s in SEG + 1: _m.vert(Vector3(middle + sin(TAU * s / SEG) * row[1], -y, -8.0 + cos(TAU * s / SEG) * minf(row[1], 13.0)), up, Vector2.ZERO, row[2])
		for s in SEG: _m.idx.append_array([o, f + s + 1, f + s] if end == 0 else [o, f + s, f + s + 1])


func _post(group: Dictionary, box: Rect2i) -> void:
	_with("column")
	for x in box.size.x:
		var y := 0
		while y < box.size.y:
			var c := box.position + Vector2i(x, y)
			if not group.has(c):
				y += 1
				continue
			var n := 1
			while group.has(c + Vector2i(0, n)): n += 1
			var o := Vector2(x * 16 + 8, y * 16)
			_bar(o + Vector2(0, 1), o + Vector2(0, n * 16 - 2), -8, 3.2, 3.2, Color("#4a4a78"))
			_bar(o, o + Vector2(0, 5), -8, 5.6, 3.6, Color("#5c5c90"))
			_box(o.x - 5.4, o.y + n * 16 - 4, 10.8, 4, -2.6, 10.8, 1.0, Color("#5c5c90"))
			y += n


# ---------------------------------------------------------------- birch wood
const BARK := Color("#a9736c")
const MARK := Color("#f0d2c0")

# short light lines across the bark of an upright trunk
func _marks(x: float, from: float, to: float, z: float, r: float, seed: int) -> void:
	var y := from + 3.0
	var k := seed
	while y < to - 2.0:
		var t := [-0.9, 0.5, -0.2, 1.0, 0.1, -0.6][absi(k) % 6] as float
		_m.tint = MARK
		_m.xf = Transform3D(Basis(Vector3.UP, t), Vector3(x + sin(t) * (r - 0.25), -y, z + cos(t) * (r - 0.25)))
		_m.add_round_box(Vector3(r * 0.62, 1.1, 1.0), 0.45, 1)
		y += 4.0 + absi(k * 7) % 4
		k += 1
	_m.xf = Transform3D.IDENTITY


func _log(group: Dictionary, box: Rect2i) -> void:
	const UPRIGHT := [327, 341, 343, 357, 359]
	_with("wood")
	for c: Vector2i in group:
		var o := Vector2((c - box.position) * CELL)
		var id: int = group[c]
		if id in UPRIGHT:
			if group.get(c + Vector2i.UP, 0) in UPRIGHT: continue
			var n := 1
			while group.get(c + Vector2i(0, n), 0) in UPRIGHT: n += 1
			_bar(o + Vector2(8, -4), o + Vector2(8, n * 16), -9, 3.1, 3.0, BARK)
			_marks(o.x + 8, o.y, o.y + n * 16, -9, 3.1, c.x + c.y)
			continue
		var before: int = group.get(c + Vector2i.LEFT, 0)
		if id == 325 and not before and not group.get(c + Vector2i.RIGHT, 0):   # only the top of a post
			_bar(o + Vector2(8, 1), o + Vector2(8, 17), -9, 3.1, 3.1, BARK)
			continue
		if before and not before in UPRIGHT and not id in [320, 336] and not before in [323, 337]: continue
		var n := 1
		while true:
			var next: int = group.get(c + Vector2i(n, 0), 0)
			if next == 0 or next in UPRIGHT or next in [320, 336] or group[c + Vector2i(n - 1, 0)] in [323, 337]: break
			n += 1
		var long := n * 16.0
		_bar(o + Vector2(0.6, 7.6), o + Vector2(long - 0.6, 7.6), 0, 7.6, 7.6, BARK, 20)
		for i in int(long / 5.0):   # light marks along the upper and the front side
			var t := [0.35, 1.0, -0.15, 0.7, 1.35][(i * 3 + c.x) % 5] as float
			_m.tint = MARK
			_m.xf = Transform3D(Basis(Vector3.LEFT, t), Vector3(o.x + 3.0 + i * 5.0, -o.y - 7.6 + sin(t) * 7.35, cos(t) * 7.35))
			_m.add_round_box(Vector3(1.5, 4.0 + (i * 5 + c.y) % 3, 1.0), 0.45, 1)
		for x in [o.x + 0.4, o.x + long - 0.4]:   # cut ends
			_m.tint = Color("#f2dc9c")
			_m.xf = Transform3D(Basis(Vector3.BACK, PI / 2), Vector3(x, -o.y - 7.6, 0))
			_m.add_lathe(PackedVector2Array([Vector2(0, 0.5), Vector2(6.2, 0.5), Vector2(6.7, 0), Vector2(6.2, -0.5), Vector2(0, -0.5)]), 18)
		for i in n:
			if group[c + Vector2i(i, 0)] != 325: continue   # here a post is joined, one sees its cut end
			_m.tint = Color("#e8cf84")
			_m.xf = Transform3D(Basis(Vector3.RIGHT, PI / 2), Vector3(o.x + i * 16 + 8, -o.y - 11.5, 0))
			_m.add_lathe(PackedVector2Array([Vector2(0, 9.4), Vector2(2.0, 9.4), Vector2(2.2, 9.0), Vector2(4.6, 9.0), Vector2(5.3, 8.3), Vector2(5.3, 0)]), 20)
	_m.xf = Transform3D.IDENTITY


# The tiles of a tree: trunk pieces below each other, a fork on top, branches with snow to both sides.
func _birch(group: Dictionary, box: Rect2i) -> void:
	var white := Color("#f2f6ff")
	for c: Vector2i in group:
		var o := Vector2((c - box.position) * CELL)
		var id: int = group[c]
		if id in [419, 435] and not group.get(c + Vector2i.UP, 0) in [419, 435]:
			var n := 1
			while group.get(c + Vector2i(0, n), 0) in [419, 435]: n += 1
			_with("wood")
			_bar(o + Vector2(8, -22), o + Vector2(8, n * 16 + 6), -8, 6.6, 8.2, BARK, 20)
			_marks(o.x + 8, o.y - 18, o.y + n * 16 + 4, -8, 7.4, c.x)
		elif id == 393:   # the fork: tiles 393 394 / 409 410 411 / 425 426 / 441 442
			_with("wood")
			_bar(o + Vector2(7, 9), o + Vector2(20, 40), -8, 3.2, 5.4, BARK)
			_bar(o + Vector2(34, 17), o + Vector2(20, 40), -8, 3.2, 5.4, BARK)
			_with("wild")
			_ball(o.x + 17, o.y + 23, -6, Vector3(5.5, 3.6, 4), white)
			_ball(o.x + 25, o.y + 20, -6, Vector3(6.5, 2.6, 4), white)
			_ball(o.x + 32, o.y + 15.5, -6, Vector3(3.8, 2.0, 3.2), white)
		elif id in [420, 438]:   # to the right
			_with("wood")
			_bar(o + Vector2(20, 7), o + Vector2(-2, 14), -7, 2.0, 3.4, BARK)
			_with("wild")
			_ball(o.x + 11, o.y + 5.5, -7, Vector3(9.5, 4.4, 5), white, 16, 0.05)
			_ball(o.x + 5, o.y + 7, -6, Vector3(6, 3.6, 4.4), white)
		elif id in [424, 437]:   # to the left
			_with("wood")
			_bar(o + Vector2(-4, 7), o + Vector2(18, 14), -7, 2.0, 3.4, BARK)
			_with("wild")
			_ball(o.x + 5, o.y + 5.5, -7, Vector3(9.5, 4.4, 5), white, 16, 0.05)
			_ball(o.x + 11, o.y + 7, -6, Vector3(6, 3.6, 4.4), white)


# ---------------------------------------------------------------- mushrooms with a high, round cap
const HdMushrooms := preload("hd_mushrooms.gd")

func _toadstool(group: Dictionary, box: Rect2i) -> void:
	const TOP := [320, 321, 322, 323, 324, 325, 332, 333, 384, 385, 386, 387, 388, 389]
	const START := [320, 332, 384]
	const END := [325, 389]
	var h := HdMushrooms.new()
	for c: Vector2i in group:
		if not group[c] in TOP: continue
		var before: int = group.get(c + Vector2i.LEFT, 0)
		if before in TOP and not before in END and not group[c] in START: continue
		var n := 1
		while group.get(c + Vector2i(n, 0), 0) in TOP and not group[c + Vector2i(n, 0)] in START and not group[c + Vector2i(n - 1, 0)] in END: n += 1
		var green: bool = group[c] >= 384 or group[c] in [332, 333]
		var cap := h._cap(n * 16.0, Color("#35a83a" if green else "#e8402a"), Color("#f2ee6a" if green else "#ffd24a"), look)
		var m := _with("matte")
		var o := (c - box.position) * CELL
		for s in cap.get_surface_count():
			var a := cap.surface_get_arrays(s)
			var first := m.v.size()
			for i in a[Mesh.ARRAY_VERTEX].size():
				var p: Vector3 = a[Mesh.ARRAY_VERTEX][i]
				m.vert(Vector3(p.x + o.x, p.y * 2.0 - o.y, p.z), a[Mesh.ARRAY_NORMAL][i] * Vector3(1, 0.5, 1), Vector2.ZERO, a[Mesh.ARRAY_COLOR][i])
			for i in a[Mesh.ARRAY_INDEX]: m.idx.append(first + i)
	h.free()


# ---------------------------------------------------------------- rails for lifts: the dark line of the picture becomes a steel tube, the red dots its ends
func _track(group: Dictionary, box: Rect2i) -> void:
	var img := _picture(group, box)
	var w := img.get_width()
	var h := img.get_height()
	var dark := {}
	for y in h: for x in w:
		var c := img.get_pixel(x, y)
		if c.a > 0.5 and not (c.r > 0.35 and c.r > c.g * 1.6): dark[Vector2i(x, y)] = true   # black lines, white ones in dark places
	var ends := _areas(img, func(c: Color) -> bool: return c.a > 0.5 and c.r > 0.35 and c.r > c.g * 1.6, func(_p: Color, _q: Color) -> bool: return true)
	for e in ends:   # the outline of a dot is dark, too
		var r: Rect2i = (e[0] as Rect2i).grow(2)
		for p: Vector2i in dark.keys():
			if r.has_point(p): dark.erase(p)
	_with("rail")
	_m.tint = Color("#ffffff")
	while not dark.is_empty():
		var start: Vector2i = dark.keys()[0]
		for p: Vector2i in dark:   # better at an end of the line
			if _near(p, dark).size() == 1:
				start = p
				break
		var line := [start]
		dark.erase(start)
		while true:
			var next := _near(line[-1], dark)
			if next.is_empty(): break
			for q in next: dark.erase(q)
			line.append(next[0])
		if line.size() < 3: continue
		if (line[0] as Vector2i).distance_to(line[-1]) < 4.0 and line.size() > 20: line.append(line[0])
		var smooth := PackedVector2Array()
		for i in range(0, line.size(), 3):
			var sum := Vector2.ZERO
			var n := 0
			var reach := mini(4, mini(i, line.size() - 1 - i))
			for k in range(-reach, reach + 1):
				sum += Vector2(line[i + k])
				n += 1
			smooth.append(Vector2(0.5, -0.5) + sum / n * Vector2(1, -1))
		smooth.append(Vector2(line[-1]) * Vector2(1, -1) + Vector2(0.5, -0.5))
		_m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, -5))
		_m.tint = Color("#ffffff")
		_m.add_stroke(smooth, 2.4, 2.4, 1.15)
	_m.xf = Transform3D.IDENTITY
	_with("gold")
	for e in ends:
		if e[2] < 6: continue
		var at: Vector2 = Vector2(e[0].position) + Vector2(e[0].size) * 0.5
		_ball(at.x, at.y, -4, Vector3(4.2, 4.2, 4.2), Color("#e03028"), 16)


static func _near(p: Vector2i, all: Dictionary) -> Array:
	var out := []
	for d in [Vector2i(1, 0), Vector2i(-1, 0), Vector2i(0, 1), Vector2i(0, -1), Vector2i(1, 1), Vector2i(-1, 1), Vector2i(1, -1), Vector2i(-1, -1)]:
		if all.has(p + d): out.append(p + d)
	return out


# ---------------------------------------------------------------- walls behind the level
# A dark opening in the rock with a rough rim.
func _hole(group: Dictionary, box: Rect2i) -> void:
	_with("wild")
	for c: Vector2i in group:
		var o := Vector2((c - box.position) * CELL)
		_box(o.x - 0.5, o.y - 0.5, 17, 17, -9, 2, 0.1, Color("#0c0908"), 1)
		for d in [Vector2i.LEFT, Vector2i.RIGHT, Vector2i.UP, Vector2i.DOWN]:
			if _tiles.has(c + d) and _kind.get(_tiles[c + d], "") == "hole": continue
			for i in 3:
				var along := -5.0 + i * 5.2
				var p := o + Vector2(8, 8) + Vector2(d) * 6.8 + Vector2(absi(d.y), absi(d.x)) * along
				var k := absi(c.x * 5 + c.y * 3 + i * 7) % 4
				_ball(p.x, p.y, -6, Vector3(4.0 + k * 0.5, 4.2 + (k * 3 % 4) * 0.4, 4.5), [Color("#5a3a28"), Color("#4a2e20"), Color("#664430"), Color("#523424")][k], 10, 0.16)


func _house(_group: Dictionary, _box_: Rect2i) -> void:
	var board := [Color("#566076"), Color("#4e586c"), Color("#5f6a80"), Color("#525c70")]
	var beam := Color("#5a4a30")
	_with("wood")
	_box(0, 0, 122, 192, -10, 6, 0.5, Color("#232838"), 1)
	for row in 10:   # boards, 16 pixels high, joints not above each other
		var y := row * 16.0 - 8.0
		if y > 72 and y < 88: continue
		var x := -14.0 - (row % 2) * 20
		var k := 0
		while x < 104:
			var a := maxf(x, 0)
			_box(a + 0.3, maxf(y, 0) + 0.35, minf(x + 40, 104) - a - 0.6, y + 16 - maxf(y, 0) - 0.7, -5.5 + (row * 3 + k) % 3 * 0.4, 5, 0.9, board[(row * 5 + k * 3) % 4])
			x += 40
			k += 1
	_box(104, 0, 16, 161, 0, 10, 1.6, beam)
	_box(0, 72, 122, 16, 1.5, 11, 1.8, beam.lightened(0.07))
	_box(0, 151, 122, 10, 0.5, 10, 1.4, beam.darkened(0.08))
	for q in [[-9.0, 0.0], [44.0, 0.0]]:   # two windows, the left one is cut by the edge
		var left: float = maxf(q[0], 0.0)
		_with("pane")
		_box(left, -2, q[0] + 24 - left, 35, -3.4, 1, 0.3, Color("#1c1a30"), 1)
		_with("wood")
		if q[0] >= 0: _box(q[0] - 4, -1, 4.6, 36, 0.8, 8, 1.0, beam.lightened(0.12))
		_box(q[0] + 23.4, -1, 4.6, 36, 0.8, 8, 1.0, beam.lightened(0.12))
		_box(maxf(q[0] - 8, 0), 35, q[0] + 32 - maxf(q[0] - 8, 0), 5, 3.5, 12, 1.4, beam.lightened(0.2))
	# the door
	_box(24, 128, 48, 5.5, 4, 14, 1.6, beam.lightened(0.24))
	_box(27, 133, 42, 9, 1.6, 10, 1.2, beam.lightened(0.05))
	for x in [27.0, 64.5]: _box(x, 141, 5, 51, 2, 11, 1.1, beam.lightened(0.14))
	for i in 4: _box(32 + i * 8.15, 142, 7.8, 50, -1.5, 5, 0.8, [Color("#4a3a20"), Color("#42341c"), Color("#524124"), Color("#46371e")][i])
	for y in [146.0, 164.0, 185.0]: _box(32, y, 32.5, 3.2, -0.6, 4, 0.7, Color("#5c4828"))
	_with("iron")
	var line := PackedVector2Array()
	for i in 17: line.append(Vector2(37 + cos(TAU * i / 16.0) * 3.4, -170 + sin(TAU * i / 16.0) * 3.8))
	_m.tint = Color("#9ab4d0")
	_m.add_stroke(line, 1.4, 1.6, 0.6, false)
	_with("stone")
	for q in [[0.0, 21.5], [73.5, 20.5], [98.0, 26.0]]: _box(q[0], 162, q[1], 31, 4, 16, 5, Color("#8a92c0"), 4)
	_box(0, 160, 122, 32, -4, 8, 0.6, Color("#33304a"), 1)


# Wall of the sky tower: courses of bricks, two sills and a window with a round middle.
func _tower_wall(group: Dictionary, box: Rect2i) -> void:
	_with("block")
	for y in range(box.position.y, box.end.y):   # one long box per row of tiles, bricks in front
		var x := box.position.x
		while x < box.end.x:
			if not group.has(Vector2i(x, y)):
				x += 1
				continue
			var n := 1
			while group.has(Vector2i(x + n, y)): n += 1
			var o := Vector2((Vector2i(x, y) - box.position) * CELL)
			_box(o.x, o.y - 0.5, n * 16, 17, -14, 4, 0.1, Color("#262b4c"), 1)
			for half in 2:
				var at := o.x - (8.0 if half else 0.0)
				while at < o.x + n * 16:
					var a := maxf(at, o.x)
					var b := minf(at + 16, o.x + n * 16)
					if b - a > 2: _box(a + 0.5, o.y + half * 8 + 0.5, b - a - 1, 7, -12.4, 3, 0.8, [Color("#36507c"), Color("#324a74"), Color("#3c5886"), Color("#34486e")][absi(int(at) / 8 * 5 + y * 3 + half) % 4])
					at += 16
			x += n
	for a in _areas(_picture(group, box), func(c: Color) -> bool: return _bright(c) > 0.62 and c.s > 0.3, func(_p: Color, _q: Color) -> bool: return true):
		var r: Rect2i = a[0]
		if r.size.x < 5 or r.size.y < 4 or r.size.y > 9 or a[2] < r.get_area() * 0.6: continue   # the light stones that stick out
		_box(r.position.x - 0.5, r.position.y - 0.5, r.size.x + 1, r.size.y + 1.5, -6, 8, 1.4, a[1])
	for c: Vector2i in group:
		var o := Vector2((c - box.position) * CELL)
		var id: int = group[c]
		if id in [774, 775, 776] or id in [784, 785, 786]: _box(o.x - 0.2, o.y + 8, 16.4, 8, -9, 6, 1.2, Color("#4c4c80"))
		if id == 780:
			var middle := o + Vector2(24, 24)
			_with("stone")
			_box(middle.x - 17, middle.y + 26, 34, 5, -7, 8, 1.2, Color("#4a5a8c"))
			_with("pane")
			_box(middle.x - 13, middle.y - 8, 26, 34, -11, 1, 0.3, Color("#b4d8f4"), 1)
			_ball(middle.x, middle.y - 8, -11.4, Vector3(13, 13, 0.6), Color("#b4d8f4"), 24)
			_with("iron")
			_m.tint = Color("#3a5c9c")
			var arch := PackedVector2Array([Vector2(middle.x - 14, -middle.y - 26)])
			for i in 17: arch.append(Vector2(middle.x - cos(PI * i / 16.0) * 14, -middle.y + 8 + sin(PI * i / 16.0) * 15))
			arch.append_array([Vector2(middle.x + 14, -middle.y - 26), Vector2(middle.x - 14, -middle.y - 26)])
			var ring := PackedVector2Array()
			for i in 25: ring.append(Vector2(middle.x + cos(TAU * i / 24.0) * 7.5, -middle.y + 1 + sin(TAU * i / 24.0) * 7.5))
			_m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, -9.6))
			for line in [arch, ring, PackedVector2Array([Vector2(middle.x, -middle.y + 22), Vector2(middle.x, -middle.y + 8)]), PackedVector2Array([Vector2(middle.x, -middle.y - 7), Vector2(middle.x, -middle.y - 26)]), PackedVector2Array([Vector2(middle.x - 14, -middle.y - 14), Vector2(middle.x + 14, -middle.y - 14)]), PackedVector2Array([Vector2(middle.x - 8, -middle.y + 18), Vector2(middle.x - 8, -middle.y - 26)]), PackedVector2Array([Vector2(middle.x + 8, -middle.y + 18), Vector2(middle.x + 8, -middle.y - 26)])]:
				_m.add_stroke(line, 1.5, 2.0, 0.6)
			_m.xf = Transform3D.IDENTITY
			_with("block")
