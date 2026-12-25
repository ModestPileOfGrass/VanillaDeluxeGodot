extends Node3D
## Small things the DS game draws as flat pictures and no file of the player has a 3D model of: coins and blocks that jump, pieces of bricks,
## switches, bubbles, arrows, fireballs, a falling log, the head of a vine, items. All shapes are built here in code. Called by actors.gd:
##   receive(lists)                     new pictures
##   tiles_change(changes, world)       before the scenery takes them: which block was where
##   step(feed, sprites, keys, reader)  after every game step; marks what is drawn here, so that HdSprites leaves it out
##   show_moment(feed, t)
## Blocks, coins and pieces have the shape and the material of the scenery around them, in every style. They stand in `scenery`, which
## HdScene puts beside the level; everything else stands with the characters.

const SOLID := preload("../render/shaders/hd_piece_solid.gdshader")
const BUBBLE := preload("shaders/own_bubble.gdshader")
const FLAME := preload("shaders/own_flame.gdshader")
const C := HdSprites.Col
const F := HdSprites.Flag
const JUMPS := {0xf0: 1, 0xf1: 1, 0xf3: 1, 0xf5: 1, 0xf7: 1}          # classes that are a block of one tile, for a while
const SWITCHES := {0xf2: "switch_question", 0xf4: "switch_p", 0xf6: "switch_mark"}
const BLOCKS := {0x47: "donut", 0x52: "face_yellow", 0xd6: "face_green", 0x56: "target"}   # blocks of one tile
const WATER := {0x32: 1, 0x33: 1, 0x34: 1, 0x35: 1}                    # bubbles of a current
const MEMORY := 90              # steps for which it is known what a block was

var scenery := Node3D.new()
var world: HdWorld
var _look := {}                 # picture -> what can be seen in it, see _study
var _gone := {}                 # cell -> [kind, step]
var _kind := {}                 # object -> kind of its block or piece
var _angle := {}                # object and number -> [now, last]
var _step := 0
var _pool := {}                 # shape -> [node, ...]
var _used := {}                 # shape -> number in use
var _rows := []                 # [node, now, last, basis, spin now, spin last, owner, half size]
var _made := {}                 # shape -> Mesh
var _of: HdWorld                # the scenery shapes in _made are from this one
var _solid: ShaderMaterial
var _flames := {}
var _bubble: ShaderMaterial


func receive(l: Dictionary) -> void:
	var s: PackedInt32Array = l.get("w_sprite", PackedInt32Array())
	var keys: PackedInt64Array = l.get("w_sprite_key", PackedInt64Array())
	for i in keys.size():
		var o := i * C.SIZE
		if s[o + C.PIXELS] >= 0 and not _look.has(keys[i]): _look[keys[i]] = _study(l.w_sprite_pixels, s[o + C.PIXELS], s[o + C.W], s[o + C.H])


## box: the visible part. full: share of the box that is filled. white: white pixels. most: share of the most frequent colour.
## level, plumb: the same upside down, the same from left to right.
static func _study(d: PackedByteArray, at: int, w: int, h: int) -> Dictionary:
	var lo := Vector2i(w, h); var hi := Vector2i(-1, -1); var n := 0; var white := 0; var red := 0; var sum := Vector3.ZERO; var count := {}
	for y in h: for x in w:
		var o := at + (y * w + x) * 4
		if d[o + 3] == 0: continue
		n += 1
		lo = Vector2i(mini(lo.x, x), mini(lo.y, y)); hi = Vector2i(maxi(hi.x, x), maxi(hi.y, y))
		sum += Vector3(d[o], d[o + 1], d[o + 2])
		if mini(d[o], mini(d[o + 1], d[o + 2])) > 200: white += 1
		if d[o] > 150 and d[o + 1] < 90: red += 1
		var c := d[o] << 16 | d[o + 1] << 8 | d[o + 2]
		count[c] = count.get(c, 0) + 1
	if n == 0: return {}
	var level := 0; var plumb := 0
	for y in h: for x in w:
		if d[at + (y * w + x) * 4 + 3] == 0: continue
		var fy := lo.y + hi.y - y; var fx := lo.x + hi.x - x
		if d[at + (fy * w + x) * 4 + 3]: level += 1
		if d[at + (y * w + fx) * 4 + 3]: plumb += 1
	var box := Rect2i(lo, hi - lo + Vector2i.ONE)
	return {"box": box, "full": float(n) / box.get_area(), "white": white, "red": red, "most": float(count.values().max()) / n,
		"level": float(level) / n, "plumb": float(plumb) / n, "colour": Color(sum.x, sum.y, sum.z) / (255.0 * n)}


func tiles_change(changes: Dictionary, of: HdWorld) -> void:
	for c: Vector2i in changes:
		var kind: String = of.things.kind_of.get(of.course.cells.get(c, 0), "")
		if kind != "" and not kind.begins_with("coin"): _gone[c] = [kind, _step]


func step(feed: HdFeed, s: PackedInt32Array, keys: PackedInt64Array, reader: RefCounted, extras: Dictionary) -> void:
	_step += 1
	_rows.clear()
	_used.clear()
	if world != _of:
		_of = world
		for n: String in _pool.keys():
			if n.begins_with("tile "):
				for m: Node in _pool[n]: m.queue_free()
				_pool.erase(n)
				_made.erase(n)
	if _step % 64 == 0:
		for c in _gone.keys():
			if _step - _gone[c][1] > MEMORY: _gone.erase(c)
	var seen := {}
	for i in keys.size():
		var o := i * C.SIZE
		if s[o + C.FLAGS] & (F.SCREEN | F.WINDOW) or not _look.has(keys[i]): continue
		var q: Dictionary = _look[keys[i]]
		if q.is_empty(): continue
		var owner := s[o + C.OBJECT]
		var made := _what(s, o, q, reader.what(keys[i]), extras.get(owner, 0), feed)
		if made.is_empty(): continue
		s[o + C.FLAGS] |= F.WINDOW
		var node := _take(made[0])
		if node == null: continue
		var flags := s[o + C.FLAGS]
		var turn := Basis.from_scale(Vector3(-1.0 if flags & F.HFLIP else 1.0, -1.0 if flags & F.VFLIP else 1.0, 1.0))
		if flags & F.AFFINE:                           # the DS matrix goes from the screen to the picture
			var m := Transform2D(Vector2(s[o + C.PA], s[o + C.PC]) / 256.0, Vector2(s[o + C.PB], s[o + C.PD]) / 256.0, Vector2.ZERO)
			if absf(m.determinant()) > 0.0001:
				m = m.affine_inverse()
				turn = Basis(Vector3(m.x.x, -m.x.y, 0), Vector3(-m.y.x, m.y.y, 0), Vector3.BACK)
				turn.z *= sqrt(absf(m.determinant()))
		var middle := Vector2(s[o + C.BOX_W], s[o + C.BOX_H]) * 0.5
		var now := Vector2(s[o + C.X], s[o + C.Y]) / 4096.0 + middle
		var last := Vector2(s[o + C.LAST_X], s[o + C.LAST_Y]) / 4096.0 + middle
		if not feed.has_level_lists: now += feed.camera; last += feed.last_camera
		# the shape stands where the visible part of the picture is
		var off := Vector2(q.box.get_center()) + Vector2(q.box.size.x % 2, q.box.size.y % 2) * 0.5 - Vector2(s[o + C.W], s[o + C.H]) * 0.5
		var shift := turn * Vector3(off.x, -off.y, 0)
		var z: float = made[2] if made.size() > 2 else -18.0 if s[o + C.PRIORITY] >= 2 else 1.0
		var place := Vector3(now.x, -now.y, z) + shift
		var id: int = owner << 8 | seen.get(owner, 0)
		seen[owner] = seen.get(owner, 0) + 1
		var spin: float = made[3] if made.size() > 3 else 0.0
		var spun: float = _angle.get(id, spin)
		_angle[id] = spin
		_rows.append([node, place, Vector3(last.x, -last.y, z) + shift, turn * Basis.from_scale(made[1]), spin, spun, owner, Vector2(s[o + C.BOX_W], s[o + C.BOX_H]) * 0.5])
	for id in _angle.keys():
		if not seen.has(id >> 8): _angle.erase(id)
	for id in _kind.keys():
		if not seen.has(id): _kind.erase(id)
	for n: String in _pool:
		for k in range(_used.get(n, 0), _pool[n].size()): _pool[n][k].visible = false


func show_moment(feed: HdFeed, t: float) -> void:
	for r: Array in _rows:
		var p: Vector3 = (r[2] as Vector3).lerp(r[1], t)
		if not feed.moves.is_empty(): p += feed.move_of(r[6], Rect2(Vector2(r[1].x, r[1].y) - r[7], r[7] * 2.0))
		var b: Basis = r[3]
		if r[4] != 0.0 or r[5] != 0.0:
			var a := lerp_angle(r[5], r[4], t)
			b = Basis(Vector3.BACK, a) * Basis(Vector3.RIGHT, a * 2.0) * b
		(r[0] as Node3D).transform = Transform3D(b, p)
	for m: ShaderMaterial in _flames.values(): m.set_shader_parameter("clock", lerpf(feed.last_time, feed.time, t))
	if _bubble: _bubble.set_shader_parameter("clock", lerpf(feed.last_time, feed.time, t))


## Items that stand on the ground, for the soft shadows: [now, last]
func shadow_spots() -> Array:
	var now := PackedVector4Array(); var last := PackedVector4Array()
	for r: Array in _rows:
		if not r[0].get_meta("item", false) or r[1].z < 0.0: continue
		now.append(Vector4(r[1].x, r[1].y - 8.0, 7.0, 1.0)); last.append(Vector4(r[2].x, r[2].y - 8.0, 7.0, 1.0))
	return [now, last]


# ---------------------------------------------------------------- what is it? [shape, size, z, turn], [] = something else
func _what(s: PackedInt32Array, o: int, q: Dictionary, w: Array, extra: int, feed: HdFeed) -> Array:
	var kind := s[o + C.KIND]
	var box: Rect2i = q.box
	var name: String = w[0] if not w.is_empty() else ""
	if name == "coin": return ["tile coin", Vector3.ONE, 3.0] if world else []
	if name == "piece":
		if world == null: return []
		var id := s[o + C.OBJECT] << 8 | s[o + C.PART]
		if not _kind.has(s[o + C.OBJECT]): _kind[s[o + C.OBJECT]] = _near(s, o, feed, 40.0)
		var was: String = _kind[s[o + C.OBJECT]]
		if was == "" and w[4].b < w[4].r * 1.5 and (w[4].r < w[4].g * 1.25 or w[4].g < w[4].b * 1.1):   # bricks are brown or blue on the DS, this is a piece of something else, in its own colour
			return ["piece #" + (w[4] as Color).to_html(false), Vector3.ONE, 10.0, 0.001 - TAU * w[1] / 32.0]
		return ["tile piece_" + (was if was != "" else "brick") + str(absi(id) % 3), Vector3.ONE, 10.0, 0.001 - TAU * w[1] / 32.0]
	if name == "fireball":
		var hot := "blue" if w[4].b > w[4].r else "red"
		return ["fire " + hot, Vector3.ONE * (box.size.x + box.size.y) * 0.25]
	if name == "item":
		var shape: String = {0: "mushroom_green" if w[7] == "green" else "mushroom", 1: "star", 2: "flower_ice" if extra == 1 else "flower" if extra == 0 else "", 20: "mushroom_mini"}.get(w[1], "")
		if shape != "": return [shape, Vector3.ONE]      # the head of the vine is on the same sheet, see below
	elif name != "": return []
	if JUMPS.has(kind) and box.size.x >= 14 and box.size.y >= 14:
		if world == null: return []
		var id := s[o + C.OBJECT]
		if not _kind.has(id): _kind[id] = _near(s, o, feed, 28.0) if kind < 0xf3 else "brick"
		var was: String = _kind[id]
		if was != "brick" and was != "question":
			was = "question" if q.white > 12 else "used" if q.most > 0.4 else "brick"
			_kind[id] = was
		return ["tile " + was, Vector3.ONE, 0.0]
	if SWITCHES.has(kind) and box.size.x >= 12 and box.size.y >= 3 and box.size.y <= 18: return [SWITCHES[kind], Vector3(1, box.size.y / 15.8, 1)]
	if WATER.has(kind) and box.size.x <= 10: return ["bubble", Vector3.ONE * box.size.x * 0.5]
	if kind == 0x42 and box.size.x >= 20:      # around a coin: the DS shows a filled picture and its outline in turn, one in every step
		return ["bubble", Vector3.ONE * box.size.x * 0.5, 4.0]
	if kind == 0x29 and box.size.x >= 16: return ["boo_shy" if q.red < 12 else "boo", Vector3.ONE]
	if kind == 0xd6 and world and box.size.x >= 14: return ["tile runner", Vector3.ONE, 0.0]
	if BLOCKS.has(kind) and box.size.x >= 14: return [BLOCKS[kind], Vector3(1, box.size.y / (14.0 if kind == 0x47 else 16.0), 1), 0.0]
	if kind == 0x39: return ["fire red", Vector3.ONE * (box.size.x + box.size.y) * 0.25]
	if kind == 0x79 and box.size.x >= 20: return ["magma", Vector3.ONE * (box.size.x + box.size.y) * 0.25]
	if kind == 0xfc and box.size.x >= 16: return ["spiked", Vector3.ONE, 0.0]
	if kind == 0x109 and box.size.x >= 20: return ["skull", Vector3(1, box.size.y / 23.0, 1)]
	if kind == 0x101 and box.size.x >= 20 and q.full < 0.5: return ["glass", Vector3.ONE * box.size.x / 22.0, 4.0]
	if kind == 0x7d and box.size.x >= 18:
		return ["arrow", Vector3.ONE * 1.1] if q.level > 0.95 else ["arrow_up", Vector3.ONE * 1.1] if q.plumb > 0.95 else ["arrow_slant", Vector3.ONE * 1.1]
	if kind == 0x48 and box.size.x >= 24: return ["log", Vector3(box.size.x / 32.0, box.size.y / 15.2, box.size.y / 15.2)]
	if s[o + C.W] == 16 and s[o + C.H] == 16 and kind == 0x1f and _is_vine_head(q): return ["vine_%d" % (2 if box.size.y < 14 else 1 if box.size.y < 16 else 0), Vector3.ONE]
	return []


# Red below, light above, wide at the lower edge: the head of a growing vine.
static func _is_vine_head(q: Dictionary) -> bool:
	return q.plumb > 0.85 and q.box.size.x >= 13 and q.box.size.y >= 10 and q.colour.r > q.colour.g and q.colour.r > q.colour.b * 1.3 and q.white < 40


## The flying Boo: [name, 0 follows / 1 hides its face, ...] in the order of Reader.what(), [] = something else.
func boo(key: int) -> Array:
	var q: Dictionary = _look.get(key, {})
	if q.is_empty() or q.box.size.x < 16: return []
	return ["boo", 1 if q.red < 12 else 0, 0, 0, Color.WHITE, 32, 32, ""]


# Which block stood there a moment ago?
func _near(s: PackedInt32Array, o: int, feed: HdFeed, far: float) -> String:
	var p := Vector2(s[o + C.X], s[o + C.Y]) / 4096.0 + Vector2(s[o + C.BOX_W], s[o + C.BOX_H]) * 0.5
	if not feed.has_level_lists: p += feed.camera
	var best := ""; var d := far
	for c: Vector2i in _gone:
		if _step - _gone[c][1] > MEMORY: continue
		var here: float = (Vector2(c) * 16.0 + Vector2(8, 8)).distance_to(p) + (_step - _gone[c][1]) * 0.05
		if here < d: d = here; best = _gone[c][0]
	return best


# ---------------------------------------------------------------- nodes
func _take(shape: String) -> MeshInstance3D:
	var list: Array = _pool.get_or_add(shape, [])
	var n: int = _used.get(shape, 0)
	if n == list.size():
		if not _made.has(shape): _made[shape] = _mesh(shape)
		if _made[shape] == null: return null
		var m := MeshInstance3D.new()
		m.mesh = _made[shape]
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		if shape.begins_with("tile "): m.layers = HdLight.SCENERY
		if shape.begins_with("mushroom") or shape.begins_with("flower") or shape == "star": m.set_meta("item", true)
		(scenery if shape.begins_with("tile ") else self as Node3D).add_child(m)
		list.append(m)
	_used[shape] = n + 1
	list[n].visible = true
	return list[n]


func _mesh(shape: String) -> Mesh:
	if shape.begins_with("tile piece_"): return _piece(shape.trim_prefix("tile piece_"))
	if shape.begins_with("tile "): return world.things.shapes.mesh(shape.trim_prefix("tile "))
	if shape.begins_with("piece #"):
		var m := HdMesh.new()
		_chunk(m, Color.html(shape.trim_prefix("piece ")), 0)
		return m.build(null, _paint())
	if shape == "bubble":
		if _bubble == null: _bubble = ShaderMaterial.new(); _bubble.shader = BUBBLE
		var m := HdMesh.new()
		m.add_blob(Vector3.ONE, 40)
		return m.build(null, _bubble)
	if shape.begins_with("fire "):
		var how := shape.trim_prefix("fire ")
		if not _flames.has(how):
			var f := ShaderMaterial.new(); f.shader = FLAME
			if how == "blue":
				f.set_shader_parameter("core", Color("#f4ffff")); f.set_shader_parameter("body", Color("#62d6ff")); f.set_shader_parameter("rim", Color("#1f6cf0"))
			_flames[how] = f
		var m := HdMesh.new()
		m.add_blob(Vector3.ONE, 28)
		return m.build(null, _flames[how])
	var m := HdMesh.new()
	call("_" + shape.get_slice("_", 0), m, shape.get_slice("_", 1) if "_" in shape else "")
	return m.build(null, _paint())


func _paint() -> ShaderMaterial:
	if _solid == null:
		_solid = ShaderMaterial.new()
		_solid.shader = SOLID
		_solid.set_shader_parameter("rough", 0.42)
		_solid.set_shader_parameter("shine", 0.25)
	return _solid


# A broken corner of a block, in its material.
func _piece(what: String) -> Mesh:
	var kind := what.left(-1); var look: HdTheme = world.look
	var paint: String = {"brick": "brick", "question": "gold", "used": "used"}.get(kind, "block")
	var m := HdMesh.new()
	_chunk(m, look.colour("colours." + {"brick": "brick", "question": "gold", "used": "used"}.get(kind, "block")), int(what.right(1)))
	return m.build(null, look.material(paint))


static func _chunk(m: HdMesh, c: Color, n: int) -> void:
	m.tint = c
	m.xf = Transform3D(Basis(Vector3.BACK, 0.35 + n), Vector3(-1.0, -0.8, 0))
	m.add_round_box(Vector3(8.6, 6.4, 6.6), 1.3, 2)
	m.tint = c.darkened(0.14)
	m.xf = Transform3D(Basis(Vector3.BACK, -0.5 + n) * Basis(Vector3.UP, 0.4), Vector3(2.0, 2.2 - n * 0.7, 0.6))
	m.add_round_box(Vector3(6.4, 5.6, 5.4), 1.2, 2)
	m.xf = Transform3D.IDENTITY


# ---------------------------------------------------------------- shapes. The middle is the middle of the visible picture, sizes are DS pixels
const INK := Color("#1a1414")

static func _bow(m: HdMesh, at: Vector2, r: Vector2, from: float, to: float) -> PackedVector2Array:
	var line := PackedVector2Array()
	for i in 17:
		var a := deg_to_rad(lerpf(from, to, i / 16.0))
		line.append(at + Vector2(cos(a), sin(a)) * r)
	return line


func _switch(m: HdMesh, sign: String) -> void:
	var c: Color = {"p": Color("#1f6fe0"), "question": Color("#f08a18"), "mark": Color("#e02424")}[sign]
	m.tint = Color("#c9ccd6")
	m.xf.origin = Vector3(0, -8, 0)
	m.add_lathe(PackedVector2Array([Vector2(0, 3.2), Vector2(7.6, 3.2), Vector2(8, 2.8), Vector2(8, 0.4), Vector2(7.6, 0), Vector2(0, 0)]), 36, 0.0, TAU, 0.5)
	m.tint = c
	var p := PackedVector2Array()
	for i in 9: p.append(Vector2(sin(PI / 2 * i / 8.0) * 6.9, 9.6 + cos(PI / 2 * i / 8.0) * 6.2))
	p.append(Vector2(6.9, 3.0))
	m.add_lathe(p, 40)
	m.tint = Color.WHITE
	m.xf.origin = Vector3(0, 0.6, 6.3)
	match sign:
		"p":
			var line := PackedVector2Array([Vector2(-1.7, 2.9), Vector2(0.3, 2.9)])
			line.append_array(_bow(m, Vector2(0.3, 1.2), Vector2(1.9, 1.7), 90.0, -90.0))
			line.append_array([Vector2(0.2, -0.5), Vector2(-1.7, -0.5)])
			m.add_stroke(line, 1.5, 2.2, 0.5)
			m.add_stroke(PackedVector2Array([Vector2(-1.7, 3.6), Vector2(-1.7, -3.4)]), 1.6, 2.2, 0.5)
		"question":
			var line := _bow(m, Vector2(0, 1.5), Vector2(2.1, 2.0), 185.0, -60.0)
			line.append_array([Vector2(0.2, -0.9), Vector2(0, -1.6)])
			m.add_stroke(line, 1.6, 2.2, 0.5)
			m.xf.origin += Vector3(0, -3.6, 0)
			m.add_blob(Vector3(1.05, 1.05, 1.1), 14)
		"mark":
			m.add_stroke(PackedVector2Array([Vector2(0, 3.8), Vector2(0, -0.9)]), 1.9, 2.2, 0.6)
			m.xf.origin += Vector3(0, -3.3, 0)
			m.add_blob(Vector3(1.15, 1.1, 1.1), 14)
	m.xf = Transform3D.IDENTITY


# Two heads one behind the other, yellow on dark brown.
func _arrow(m: HdMesh, way: String) -> void:
	var turn := Basis(Vector3.BACK, {"": 0.0, "up": PI / 2, "slant": PI / 4}[way])
	for k in 2:
		var o := 0.0 if k == 0 else 1.5
		m.tint = Color("#5e3208") if k == 0 else Color("#ffe600")
		for x: float in [-13.0, -1.0]:
			m.xf = Transform3D(turn, turn * Vector3(x, 0, 0.0 if k == 0 else 1.2))
			m.add_plate(PackedVector2Array([Vector2(o, 10.5 - o * 1.9), Vector2(o, -10.5 + o * 1.9), Vector2(13.6 - o * 1.7, -0.6), Vector2(13.6 - o * 1.7, 0.6)]), 3.4, 0.7, 2)
	m.xf = Transform3D.IDENTITY


func _log(m: HdMesh, _n: String) -> void:
	var bark := Color("#a8686c")
	m.tint = bark
	m.xf = Transform3D(Basis(Vector3.BACK, PI / 2), Vector3.ZERO)
	m.add_lathe(PackedVector2Array([Vector2(0, 15.6), Vector2(6.8, 15.6), Vector2(7.6, 14.8), Vector2(7.6, -14.8), Vector2(6.8, -15.6), Vector2(0, -15.6)]), 28)
	for i in 10:
		var a: float = [0.2, 0.9, -0.5, 1.3, 0.5][i % 5]
		m.tint = Color("#efc9b4") if i % 3 else Color("#7c4450")
		m.xf = Transform3D(Basis(Vector3.LEFT, a), Vector3(-12.6 + i * 2.8, sin(a) * 7.4, cos(a) * 7.4))
		m.add_round_box(Vector3(3.4, 1.3, 0.8), 0.4, 1)
	for x: float in [-15.6, 15.6]:
		m.tint = Color("#f2dcae")
		m.xf = Transform3D(Basis(Vector3.BACK, PI / 2), Vector3(x, 0, 0))
		m.add_lathe(PackedVector2Array([Vector2(0, 0.4), Vector2(6.0, 0.4), Vector2(6.4, 0), Vector2(6.0, -0.4), Vector2(0, -0.4)]), 20)
	m.xf = Transform3D.IDENTITY


# The mouth of the vine: a red bowl, two light lips. open 0 closed, 1 half, 2 wide.
func _vine(m: HdMesh, how: String) -> void:
	var open := int(how)
	var low: float = [-8.0, -7.5, -6.5][open]
	m.tint = Color("#e0201c")
	m.xf.origin = Vector3(0, low + 7.4, 0)
	var p := PackedVector2Array([Vector2(0, -1.6), Vector2(4.4, -1.2), Vector2(6.8, 0.4), Vector2(7.2, -0.2)])
	for i in 8: p.append(Vector2(cos(PI / 2 * i / 7.0) * 7.2, -0.2 - sin(PI / 2 * i / 7.0) * 7.0))
	m.add_lathe(p, 32)
	m.tint = Color("#f4f0cc")
	for side: float in [-1.0, 1.0]:
		var a: float = side * [0.12, 0.42, 0.8][open]
		m.xf = Transform3D(Basis(Vector3.BACK, -a), Vector3(side * [3.0, 3.9, 5.0][open], low + 11.2 - open * 0.9, 0))
		m.add_blob(Vector3(3.3, 5.0, 5.6), 20)
	m.xf = Transform3D.IDENTITY


static func _slab(m: HdMesh, size: float, r: float, z: float, deep: float, c: Color) -> void:
	var p := PackedVector2Array(); var h := size * 0.5 - r
	for k in 4:
		for i in 5:
			var a := PI / 2 * k + PI / 8 * i
			p.append(Vector2([h, -h, -h, h][k], [h, h, -h, -h][k]) + Vector2(cos(a), sin(a)) * r)
	m.tint = c
	m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, z))
	m.add_plate(p, deep, minf(0.7, deep * 0.4), 3)


# A block that falls when one stands on it: a ring lying flat, one looks into its hole.
func _donut(m: HdMesh, _how: String) -> void:
	var line := PackedVector2Array()
	for i in 41:
		var a := TAU * i / 40.0
		line.append(Vector2(signf(cos(a)) * pow(absf(cos(a)), 0.7) * 5.6, signf(sin(a)) * pow(absf(sin(a)), 0.7) * 4.6))
	m.tint = Color("#e8201a")
	m.add_stroke(line, 4.9, 13.0, 2.2, false)
	m.tint = Color("#4a0806")
	m.xf.origin = Vector3(0, 0, -5.0)
	m.add_round_box(Vector3(9.0, 6.4, 2.0), 0.6, 1)
	m.xf = Transform3D.IDENTITY


# The block that runs along a path and leaves others behind it.
func _face(m: HdMesh, how: String) -> void:
	var c: Color = Color("#f0b81c") if how == "yellow" else Color("#12b81e")
	m.tint = c.darkened(0.28)
	m.add_round_box(Vector3(16, 16, 16), 1.8, 4)
	_slab(m, 13.2, 1.8, 7.6, 2.0, c)
	if how == "yellow":
		_eyes(m, 2.6, 1.8, 8.8, 1.7)
		m.tint = INK
		m.xf.origin = Vector3(0, -3.4, 8.7)
		m.add_round_box(Vector3(4.2, 1.1, 0.8), 0.4, 2)
	else:
		m.tint = Color("#043a08")
		m.xf.origin = Vector3(0, 0, 8.7)
		for s: float in [-1.0, 1.0]: m.add_stroke(PackedVector2Array([Vector2(s * 4.0, 1.9), Vector2(s * 1.4, -0.4)]), 1.9, 0.9, 0.4)
	m.xf = Transform3D.IDENTITY


func _target(m: HdMesh, _how: String) -> void:
	m.tint = Color("#a80f0a")
	m.add_round_box(Vector3(16, 16, 16), 1.8, 4)
	_slab(m, 13.4, 1.4, 7.6, 2.0, Color("#f03018"))
	_slab(m, 8.2, 0.6, 8.6, 1.4, Color("#ffe000"))
	_slab(m, 5.6, 0.4, 9.0, 1.3, Color("#f03018"))
	_slab(m, 3.6, 0.4, 9.4, 1.3, Color("#ffe000"))
	m.xf = Transform3D.IDENTITY


# A lump of hot stone, radius 1.
func _magma(m: HdMesh, _how: String) -> void:
	m.add_blob(Vector3(1.0, 1.04, 0.95), 34, 0.16, 5)
	for i in m.v.size():
		var p := m.v[i]
		var crack := absf(sin(p.x * 5.0 + sin(p.y * 4.0) * 1.6) * cos(p.y * 4.4 + sin(p.z * 5.0 + p.x * 2.0) * 1.4))
		m.col[i] = Color("#5a0f50").lerp(Color("#c0143a"), clampf(0.35 + p.y * 0.6 - p.x * 0.35, 0.0, 1.0)).lerp(Color("#ff8a1c"), smoothstep(0.16, 0.03, crack))


# A red ? block with three spikes, it turns as a whole.
func _spiked(m: HdMesh, _how: String) -> void:
	m.tint = Color("#b01410")
	m.xf.origin = Vector3(0, -3.5, 0)
	m.add_round_box(Vector3(19, 19, 17), 1.8, 4)
	for s: float in [-6.0, 0.0, 6.0]:
		m.tint = Color("#e0a838")
		m.xf.origin = Vector3(s, 5.6, 0)
		m.add_lathe(PackedVector2Array([Vector2(0, 7.4), Vector2(0.5, 6.6), Vector2(2.6, 0.4), Vector2(2.6, 0)]), 20)
	m.tint = Color("#f2402c")
	m.xf.origin = Vector3(0, -3.5, 8.2)
	m.add_round_box(Vector3(15.6, 15.6, 2.2), 0.9, 3)
	_question_mark(m, Vector3(0, -2.2, 9.4), 1.35)


static func _question_mark(m: HdMesh, at: Vector3, size: float) -> void:
	m.tint = Color.WHITE
	var line := PackedVector2Array()
	for i in 17:
		var a := deg_to_rad(lerpf(185.0, -60.0, i / 16.0))
		line.append(Vector2(cos(a) * 2.1, 1.5 + sin(a) * 2.0))
	line.append_array([Vector2(0.2, -0.9), Vector2(0, -1.6)])
	m.xf = Transform3D(Basis.from_scale(Vector3(size, size, 1)), at)
	m.add_stroke(line, 1.6, 1.8, 0.5)
	m.xf = Transform3D(Basis.IDENTITY, at + Vector3(0, -3.6 * size, 0))
	m.add_blob(Vector3(1.05 * size, 1.05 * size, 0.9), 14)
	m.xf = Transform3D.IDENTITY


# Bowser's switch: a red dome with a white skull on a golden foot.
func _skull(m: HdMesh, _how: String) -> void:
	m.tint = Color("#d9a21c")
	m.xf.origin = Vector3(0, -11.5, 0)
	m.add_lathe(PackedVector2Array([Vector2(0, 5.6), Vector2(11.2, 5.6), Vector2(12, 4.8), Vector2(12, 0.8), Vector2(11.2, 0), Vector2(0, 0)]), 40)
	m.tint = Color("#ffe48a")
	for i in 12:
		var a := TAU * i / 12.0
		m.xf.origin = Vector3(sin(a) * 11.8, -8.7, cos(a) * 11.8)
		m.add_blob(Vector3(1.2, 1.2, 1.2), 10)
	m.tint = Color("#e01c18")
	m.xf.origin = Vector3(0, -6.2, 0)
	var p := PackedVector2Array()
	for i in 11: p.append(Vector2(sin(PI / 2 * i / 10.0) * 9.8, 9.4 + cos(PI / 2 * i / 10.0) * 8.2))
	p.append(Vector2(9.8, 0))
	m.add_lathe(p, 44)
	m.tint = Color("#fff4ee")
	m.xf.origin = Vector3(0, 4.0, 8.6)
	m.add_blob(Vector3(6.4, 5.2, 2.2), 28)
	m.xf.origin = Vector3(0, -1.4, 9.1)
	m.add_round_box(Vector3(6.4, 5.2, 2.6), 1.2, 3)
	m.tint = Color("#b81410")
	for s: float in [-1.0, 1.0]:
		m.xf = Transform3D(Basis(Vector3.BACK, s * 0.35), Vector3(s * 2.8, 3.2, 10.2))
		m.add_blob(Vector3(1.9, 1.7, 1.0), 16)
		m.xf = Transform3D(Basis.IDENTITY, Vector3(s * 1.1, -2.6, 10.3))
		m.add_round_box(Vector3(0.6, 2.6, 0.6), 0.25, 1)
	m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0.4, 10.4))
	m.add_blob(Vector3(0.9, 0.8, 0.6), 10)
	m.xf = Transform3D.IDENTITY


# Frame of the block whose content changes.
func _glass(m: HdMesh, _how: String) -> void:
	var line := PackedVector2Array()
	for k in 4:
		for i in 5:
			var a := PI / 2 * k + PI / 8 * i
			line.append(Vector2([7.6, -7.6, -7.6, 7.6][k], [7.6, 7.6, -7.6, -7.6][k]) + Vector2(cos(a), sin(a)) * 2.2)
	line.append(line[0]); line.append(line[1])
	m.tint = Color("#1f8cf4")
	m.add_stroke(line, 2.2, 14.0, 0.9, false)
	m.tint = Color("#a8ecff")
	m.xf.origin = Vector3(0, 0, 7.0)
	m.add_stroke(line, 0.8, 0.8, 0.3, false)
	m.xf = Transform3D.IDENTITY


# A small ghost that looks to the left and a little at the viewer, like its picture.
func _boo(m: HdMesh, how: String) -> void:
	var turn := Basis(Vector3.UP, -0.62)
	var on := func(x: float, y: float, out := 1.0) -> Vector3:      # a place on the front of the body
		return turn * Vector3(x, y, 9.6 * sqrt(maxf(0.02, 1.0 - x * x / 100.0 - y * y / 88.0)) * out)
	m.tint = Color("#fbfbff")
	m.xf = Transform3D(turn, Vector3.ZERO)
	m.add_blob(Vector3(10.0, 9.4, 9.6), 36)
	m.xf = Transform3D(turn * Basis(Vector3.RIGHT, 0.5), turn * Vector3(0, -2.5, -9.4))      # its tail
	m.add_blob(Vector3(3.6, 3.2, 5.0), 18)
	for s: float in [-1.0, 1.0]:      # arms: spread, or before the face
		var at: Vector3 = turn * (Vector3(s * 9.6, 1.8, 2.5) if how == "" else Vector3(s * 5.8, -1.6, 8.6))
		m.xf = Transform3D(turn * Basis(Vector3.BACK, s * (0.5 if how == "" else -0.6)), at)
		m.add_blob(Vector3(3.2, 2.1, 2.2), 16)
	if how == "":
		m.tint = Color("#7e0f16")
		m.xf = Transform3D(turn * Basis(Vector3.RIGHT, 0.34), on.call(0.0, -3.4, 0.99))
		m.add_blob(Vector3(5.2, 3.9, 1.0), 28)
		m.tint = Color("#f0506a")
		m.xf = Transform3D(turn * Basis(Vector3.RIGHT, 0.4), on.call(0.0, -5.0, 1.04))
		m.add_blob(Vector3(2.8, 1.9, 1.0), 20)
		m.tint = Color.WHITE
		for s: float in [-1.0, 1.0]:
			m.xf = Transform3D(turn * Basis(Vector3.RIGHT, PI), on.call(s * 2.7, -0.4, 1.0) + turn * Vector3(0, 0, 0.7))
			m.add_lathe(PackedVector2Array([Vector2(0, 2.6), Vector2(1.05, 0.2), Vector2(0, 0)]), 12)
		for s: float in [-1.0, 1.0]:
			m.tint = INK
			m.xf = Transform3D(turn * Basis(Vector3.BACK, s * 0.12), on.call(s * 2.5, 3.6, 1.0))
			m.add_blob(Vector3(1.25, 2.1, 0.6), 16)
			m.xf = Transform3D(turn, on.call(s * 2.9, 6.0, 1.0) + turn * Vector3(0, 0, 0.1))
			m.add_stroke(PackedVector2Array([Vector2(-s * 1.7, -0.9), Vector2(s * 1.9, 1.0)]), 1.1, 1.2, 0.5)
	else:
		for s: float in [-1.0, 1.0]:
			m.tint = Color("#ff9fb6")
			m.xf = Transform3D(turn, on.call(s * 3.9, 0.6, 0.98))
			m.add_blob(Vector3(1.9, 1.4, 0.6), 16)
			m.tint = INK
			m.xf = Transform3D(turn, on.call(s * 2.7, 3.5, 1.0) + turn * Vector3(0, 0, 0.2))
			m.add_stroke(PackedVector2Array([Vector2(-s * 1.4, -0.7), Vector2(s * 1.5, 0.7)]), 1.0, 1.1, 0.45)
	m.xf = Transform3D.IDENTITY


func _eyes(m: HdMesh, x: float, y: float, z: float, h: float) -> void:
	m.tint = INK
	for s: float in [-1.0, 1.0]:
		m.xf.origin = Vector3(s * x, y, z)
		m.add_blob(Vector3(0.85, h, 0.6), 12)
	m.xf = Transform3D.IDENTITY


func _mushroom(m: HdMesh, how: String) -> void:
	var c: Color = {"": Color("#e8281e"), "green": Color("#27ad3a"), "mini": Color("#3a7af0")}[how]
	var k := 0.56 if how == "mini" else 1.0
	m.tint = Color("#fbe6c0")
	m.xf = Transform3D(Basis.from_scale(Vector3.ONE * k), Vector3.ZERO)
	m.add_lathe(PackedVector2Array([Vector2(0, 1), Vector2(4.4, 0.6), Vector2(4.9, -3.6), Vector2(4.7, -6.6), Vector2(3.8, -7.8), Vector2(0, -8)]), 28)
	m.tint = c
	var p := PackedVector2Array()
	for i in 10: p.append(Vector2(sin(PI / 2 * i / 9.0) * 8.0, -0.6 + cos(PI / 2 * i / 9.0) * 8.4))
	p.append_array([Vector2(7.7, -1.9), Vector2(6.4, -2.4), Vector2(0, -1.8)])
	m.add_lathe(p, 36)
	m.tint = Color.WHITE
	for q in [[0.0, 0.35, 3.0], [1.25, 0.75, 2.2], [-1.25, 0.75, 2.2], [0.0, 1.55, 2.0], [PI, 0.5, 3.0]]:      # around, up, size
		var d := Vector3(sin(q[0]) * cos(q[1]), sin(q[1]), cos(q[0]) * cos(q[1]))
		var b := Basis.looking_at(-d, Vector3.UP if absf(d.y) < 0.95 else Vector3.BACK)
		m.xf = Transform3D(Basis.from_scale(Vector3.ONE * k) * b, (Vector3(d.x * 7.7, d.y * 8.0 - 0.6, d.z * 7.7)) * k)
		m.add_blob(Vector3(q[2], q[2], 0.7), 18)
	_eyes(m, 1.7 * k, -4.6 * k, 4.6 * k, 1.7 * k)


func _star(m: HdMesh, _how: String) -> void:
	m.tint = Color("#ffcf1c")
	for face: float in [1.0, -1.0]:
		for i in 10:
			var a := PI / 2 + TAU * i / 10.0; var b := PI / 2 + TAU * (i + 1) / 10.0
			var p := Vector3(cos(a), sin(a), 0) * (8.6 if i % 2 == 0 else 4.7); var q := Vector3(cos(b), sin(b), 0) * (4.7 if i % 2 == 0 else 8.6)
			var top := Vector3(0, 0, 4.2 * face)
			var n := (p - top).cross(q - top).normalized()
			if n.z * face < 0.0: n = -n
			var soft := (n + Vector3(0, 0, face) * 0.8).normalized()
			var f := m.vert(top, Vector3(0, 0, face)); m.vert(q, soft); m.vert(p, soft)
			m.idx.append_array([f, f + 1, f + 2] if face > 0.0 else [f, f + 2, f + 1])
	_eyes(m, 1.4, 0.4, 4.1, 1.8)


func _flower(m: HdMesh, how: String) -> void:
	var c := [Color("#f0381a"), Color("#ffb01c"), Color("#fff6d8")] if how == "" else [Color("#2a86f0"), Color("#8fe0ff"), Color("#f4ffff")]
	m.tint = Color("#22a03a")
	m.add_stroke(PackedVector2Array([Vector2(0, 0), Vector2(0.2, -4), Vector2(0, -8)]), 1.8, 1.8, 0.8)
	for s: float in [-1.0, 1.0]:
		m.xf = Transform3D(Basis(Vector3.BACK, s * 0.55), Vector3(s * 3.4, -5.4, 0.6))
		m.add_blob(Vector3(3.7, 1.7, 1.1), 16)
	for i in 3:
		m.tint = c[i]
		m.xf.basis = Basis.IDENTITY
		m.xf.origin = Vector3(0, 2.8, 0.4 + i * 1.0)
		m.add_blob([Vector3(8.0, 5.3, 2.0), Vector3(6.0, 3.9, 1.7), Vector3(4.0, 2.7, 1.5)][i], 30)
	_eyes(m, 1.3, 2.8, 3.8, 1.4)
