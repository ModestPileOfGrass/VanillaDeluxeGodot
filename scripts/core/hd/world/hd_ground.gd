class_name HdGround
extends Node3D
## Ground, walls and slopes as solid 3D earth with a grass cover, made from the tile map. The outline at z = 0 is the
## outline the game uses for contact, pixel for pixel: only the front edge is rounded, towards the camera.

const HdRock := preload("hd_rock.gd")
const HdMasonry := preload("hd_masonry.gd")
const CELL := 16.0
const CHUNK := 24  # cells per mesh, sideways
## Height of the surface at the left and right border of a slope tile, from the top of the cell, by slope type
## (low byte of the game's tile value).
const SLOPES := {0: [16, 0], 1: [0, 16], 2: [16, 8], 3: [8, 0], 4: [0, 8], 5: [8, 16],
	11: [16, 12], 12: [12, 8], 13: [8, 4], 14: [4, 0], 15: [0, 4], 16: [4, 8], 17: [8, 12], 18: [12, 16]}
const FULL := [0, 0]
const FRONT_FROM := -6.5   # where characters begin, z
const FRONT_HEIGHT := 1.7  # pixels
const PIECE := 256  # grass is built in pieces of this length

var solid := {}   # Vector2i -> [left, right] surface height inside the cell
var under := {}   # Vector2i -> the same for the lower side, only for slanted ceilings
var top_at := {}  # Vector2i -> pixels of earth above the top of this cell
var look: HdTheme
var shapes: HdShapes


var _job := -1     # task that builds changed pieces
var _worker: HdGround   # what that task builds
var _waiting := {}
var _helper := false
var _chunks := {}  # number -> node with the earth of 24 columns
var _lines := {}   # a stretch of grass (its points) -> its nodes


## is_ground: function(tile id) -> bool. behaviour: tile id -> the game's tile value.
func build(cells: Dictionary, behaviour: Dictionary, is_ground: Callable, theme: HdTheme) -> void:
	for c in get_children(): c.queue_free()
	look = theme
	values = behaviour
	_chunks.clear()
	_lines.clear()
	solid.clear()
	under.clear()
	cut.clear()
	_rooms.clear()
	for c: Vector2i in cells:
		if is_ground.call(cells[c]): _set_solid(c, behaviour.get(cells[c], 0))
	_measure_depth(solid.keys())
	var numbers := {}
	for c: Vector2i in solid: numbers[floori(float(c.x) / CHUNK)] = true
	_earth_chunks(numbers)
	_grass()
	_scatter()
	_hang_lamps()


var values := {}  # tile id -> the game's tile value
var cut := {}  # cells that are not filled completely
var ids := {}  # tile ids, set by HdWorld: walls of cut stone show the stones of the tiles
var pictures: HdPictures  # the original tiles, to find the joints between stones

func _set_solid(c: Vector2i, value: int) -> void:
	_fill_cell(c, value)
	if solid.has(c) and (solid[c] != FULL or under.has(c)): cut[c] = true
	else: cut.erase(c)


func _fill_cell(c: Vector2i, value: int) -> void:
	under.erase(c)
	if one_way(value):
		solid.erase(c)
		return
	if value & 0x400000 and SLOPES.has(value & 0xff):  # ceiling: the same slope, upside down
		solid[c] = FULL
		under[c] = [CELL - SLOPES[value & 0xff][0], CELL - SLOPES[value & 0xff][1]]
	elif value & 0x600000: solid[c] = SLOPES.get(value & 0xff, FULL)   # 10 = the soil beside a slope
	elif value & 0x10000 or value & 0xf000 == 0x9000: solid[c] = FULL
	else: solid.erase(c)  # doors, spikes, rails and the like carry a value, too, but nobody stands on them


## Tiles of one-way platforms: not part of the ground, see HdPictures.cards.
static func one_way(value: int) -> bool: return value & 0x80000000 != 0


# Tiles without a cover of grass, sand or snow: [first, last] pairs in "grass.bare" and "masonry.only".
var _bare := {}

func _is_bare(c: Vector2i) -> bool:
	if _bare.is_empty():
		_bare[-1] = true
		for r in look.list("grass.bare") + look.list("masonry.only"):
			for id in range(int(r[0]), int(r[1]) + 1): _bare[id] = true
	return _bare.has(ids.get(c, 0))


# Pixels of earth above each cell, needed for the shadow under the grass.
func _measure_depth(list: Array) -> void:
	list.sort_custom(func(a, b): return a.y < b.y)
	for c: Vector2i in list:
		var above := c + Vector2i.UP
		top_at[c] = top_at.get(above, 0.0) + CELL - (solid[above][0] + solid[above][1]) * 0.5 if solid.has(above) else 0.0


func _earth_chunks(numbers: Dictionary) -> void:
	var parts := {}
	for c: Vector2i in solid:
		var k := floori(float(c.x) / CHUNK)
		if not numbers.has(k): continue
		if not parts.has(k): parts[k] = HdMesh.new()
		_earth(parts[k], c)
	for k in numbers:
		if _chunks.has(k): _chunks[k].queue_free()
		_chunks.erase(k)
		if parts.has(k):
			_chunks[k] = _show(parts[k].build(), look.material("earth"))
			_rim(k)


## The game changed some ground: cells -> tile value (0 = nothing there any more). The new pieces are built on a worker
## thread, the old ones stay until then.
func change(values: Dictionary) -> void:
	_waiting.merge(values, true)
	if _worker == null: _begin()


func _begin() -> void:
	var numbers := {}
	var columns := {}
	for c: Vector2i in _waiting:
		_set_solid(c, _waiting[c])
		for x in [c.x - 1, c.x, c.x + 1]: numbers[floori(float(x) / CHUNK)] = true
		columns[c.x] = true
	_waiting = {}
	var w := HdGround.new()  # does the work outside the scene
	w.look = look
	w.shapes = shapes
	w.solid = solid.duplicate()
	w.top_at = top_at.duplicate()
	w.under = under.duplicate()
	w.cut = cut.duplicate()
	w.ids = ids.duplicate()
	w.values = self.values
	w.pictures = pictures
	w._lines = _lines.duplicate()
	w._helper = true
	_worker = w
	_job = WorkerThreadPool.add_task(func() -> void:
		w._measure_depth(w.solid.keys().filter(func(q): return columns.has(q.x)))
		w._earth_chunks(numbers)
		w._grass()
		_take.call_deferred(w, numbers))


func _take(w: HdGround, numbers: Dictionary) -> void:
	_wait()
	_worker = null
	for k in numbers:
		if _chunks.has(k): _chunks[k].queue_free()
		_chunks.erase(k)
	_chunks.merge(w._chunks)
	for t in _lines:
		if not w._lines.has(t):
			for n in _lines[t]: n.queue_free()
	_lines = w._lines
	top_at = w.top_at
	for n in w.get_children():
		w.remove_child(n)
		add_child(n)
	w.free()
	if not _waiting.is_empty(): _begin()


func _wait() -> void:
	if _job >= 0: WorkerThreadPool.wait_for_task_completion(_job)
	_job = -1


func _exit_tree() -> void: _wait()


func _notification(what: int) -> void:   # also when it goes while it is not in the scene: the task still uses it
	if what != NOTIFICATION_PREDELETE: return
	_wait()
	if _worker and is_instance_valid(_worker): _worker.free()


func _show(mesh: Mesh, material: Material) -> MeshInstance3D:
	var m := MeshInstance3D.new()
	m.mesh = mesh
	m.material_override = material
	add_child(m)
	return m


func _surface(c: Vector2i, x: float) -> float:  # x in pixels inside the cell
	var s: Array = solid[c]
	return lerpf(s[0], s[1], x / CELL)


## Free borders near a cell as lines [from, to, outward normal], in level pixels, y down.
func _borders(c: Vector2i) -> Array:
	var out := []
	for y in range(c.y - 1, c.y + 2):
		for x in range(c.x - 1, c.x + 2):
			var q := Vector2i(x, y)
			if solid.has(q): out.append_array(_own_borders(q))
	return out


func _side(q: Vector2i, right: int) -> Array:  # from where to where the cell is solid at its left or right border
	return [solid[q][right], under[q][right] if under.has(q) else CELL]


func _own_borders(q: Vector2i) -> Array:
	var out := []
	var o := Vector2(q) * CELL
	var s: Array = solid[q]
	if not solid.has(q + Vector2i.UP) or s != FULL or under.has(q + Vector2i.UP):
		var a := o + Vector2(0, s[0])
		var b := o + Vector2(CELL, s[1])
		var d := (b - a).normalized()
		out.append([a, b, Vector2(d.y, -d.x)])
	if not solid.has(q + Vector2i.DOWN) or under.has(q) or solid[q + Vector2i.DOWN] != FULL:
		var a := o + Vector2(0, _side(q, 0)[1])
		var b := o + Vector2(CELL, _side(q, 1)[1])
		var d := (b - a).normalized()
		out.append([a, b, Vector2(-d.y, d.x)])
	for side in 2:
		var x := CELL * side
		var next := q + Vector2i(1 if side else -1, 0)
		var own := _side(q, side)
		var other := _side(next, 1 - side) if solid.has(next) else [CELL, CELL]
		var n := Vector2(1 if side else -1, 0)
		if own[0] < other[0]: out.append([o + Vector2(x, own[0]), o + Vector2(x, minf(own[1], other[0])), n])
		if own[1] > other[1] and other[1] > other[0]: out.append([o + Vector2(x, maxf(own[0], other[1])), o + Vector2(x, own[1]), n])
	return out


var _rooms := {}

func _room(corner: Vector2i) -> float:
	if not _rooms.has(corner): _rooms[corner] = HdRock.room(self, Vector2(corner) * CELL) / 56.0
	return _rooms[corner]


# The front face with a round edge, and the sides that lead back from it.
func _earth(m: HdMesh, c: Vector2i) -> void:
	var front: float = look.num("ground.front")
	var back: float = look.num("ground.back")
	var r: float = look.num("ground.round")
	var o := Vector2(c) * CELL
	var near := _borders(c)
	var covered := look.num("grass.cover", 1.0) > 0.0
	var steps := 1 if near.is_empty() else 8
	var first := m.v.size()
	var above: float = top_at[c]
	var far := [1.0, 1.0, 1.0, 1.0]  # distance to the outline at the four corners / 56, only for rock
	if look.get_at("rock") is Dictionary: far = [Vector2i(0, 0), Vector2i(1, 0), Vector2i(0, 1), Vector2i(1, 1)].map(func(q): return _room(c + q))
	for j in steps + 1:
		for i in steps + 1:
			var x := CELL * i / steps
			var top := _surface(c, x)
			var p := o + Vector2(x, lerpf(top, lerpf(_side(c, 0)[1], _side(c, 1)[1], x / CELL), float(j) / steps))
			var d := 99.0
			var side := Vector2.ZERO
			for b in near:
				var q := Geometry2D.get_closest_point_to_segment(p, b[0], b[1])
				var l := p.distance_to(q)
				if l < d - 0.001:
					d = l
					side = b[2] if l < 0.01 else (q - p) / l
			var k := clampf(1.0 - d / r, 0.0, 1.0)
			var bend := sin(k * PI * 0.5) * 0.96
			var z := front - r * (1.0 - sqrt(1.0 - k * k))
			var under := above + p.y - o.y - top if above == 0.0 else above + p.y - o.y
			m.vert(Vector3(p.x, -p.y, z), Vector3(side.x * bend, -side.y * bend, sqrt(1.0 - bend * bend)), p,
				Color(minf(under / 128.0, 1.0), minf(d / 16.0, 1.0), 0, lerpf(lerpf(far[0], far[1], x / CELL), lerpf(far[2], far[3], x / CELL), (p.y - o.y) / CELL)))
	m.grid(first, steps + 1, steps + 1)
	var less := 0.8 if look.get_at("rock") is Dictionary or look.get_at("masonry") is Dictionary else 0.0  # stones cover it
	for b in _own_borders(c):
		if b[2].y < -0.5 and covered and not _is_bare(c): continue  # under the grass
		var nor := Vector3(b[2].x, -b[2].y, 0)
		var a: Vector2 = b[0] - b[2] * less
		var e: Vector2 = b[1] - b[2] * less
		var u0 := minf((above + a.y - o.y) / 128.0, 1.0)
		var u1 := minf((above + e.y - o.y) / 128.0, 1.0)
		var i0 := m.vert(Vector3(a.x, -a.y, front - r), nor, Vector2(a.x + front, a.y), Color(u0, 0, 0))
		m.vert(Vector3(e.x, -e.y, front - r), nor, Vector2(e.x + front, e.y), Color(u1, 0, 0))
		m.vert(Vector3(e.x, -e.y, back), nor, Vector2(e.x + back, e.y), Color(u1, 0, 1))
		m.vert(Vector3(a.x, -a.y, back), nor, Vector2(a.x + back, a.y), Color(u0, 0, 1))
		if b[2].y < -0.3 or (b[2].y < 0.3 and b[2].x < 0): m.quad(i0 + 3, i0 + 2, i0 + 1, i0)
		else: m.quad(i0, i0 + 1, i0 + 2, i0 + 3)


# ---------------------------------------------------------------- grass

## Walks along the top of the ground from left to right. Each entry: points, free left end, free right end.
func _tops() -> Array:
	var from := {}
	for c: Vector2i in solid:
		for b in _own_borders(c):
			if b[2].y < -0.5 and not _is_bare(c): from[Vector2i(b[0])] = b[1]
	var starts := from.duplicate()
	for p in from: starts.erase(Vector2i(from[p]))
	var out := []
	for s: Vector2i in starts:
		var line := PackedVector2Array([Vector2(s)])
		var p := s
		while from.has(p):
			line.append(from[p])
			p = Vector2i(from[p])
		out.append([line, not _is_wall(Vector2(s) + Vector2(-2, -2)), not _is_wall(Vector2(p) + Vector2(2, -2))])
	out.sort_custom(func(a, b): return a[0][0].x < b[0][0].x)
	return out


## The same in pieces of at most PIECE pixels, cut at fixed places of the level: [points, free left, free right, joined left,
## joined right]. A joined piece has one more point on that side, so that both sides of the cut look the same.
func _pieces() -> Array:
	var out := []
	for t in _tops():
		var line: PackedVector2Array = t[0]
		var i := 0
		while i < line.size() - 1:
			var j := i + 1
			while j < line.size() - 1 and int(line[j].x) % PIECE: j += 1
			out.append([line.slice(maxi(i - 1, 0), mini(j + 2, line.size())), t[1] and i == 0, t[2] and j == line.size() - 1, i > 0, j < line.size() - 1])
			i = j
	return out


func _is_wall(p: Vector2) -> bool:
	var c := Vector2i((p / CELL).floor())
	return solid.has(c) and p.y - c.y * CELL >= _surface(c, p.x - c.x * CELL)


static func _at(line: PackedVector2Array, u: float) -> Array:
	for i in line.size() - 1:
		var l := line[i].distance_to(line[i + 1])
		if u <= l or i == line.size() - 2:
			var d := (line[i + 1] - line[i]) / l
			return [line[i] + d * u, d]
		u -= l
	return []


static func _rnd(a: float, b: float) -> float:
	return fposmod(sin(a * 12.9898 + b * 78.233) * 43758.5453, 1.0)


func _grass() -> void:
	if look.num("grass.cover", 1.0) <= 0.0: return
	var front: float = look.num("ground.front")
	var back: float = look.num("ground.back")
	var drop: float = look.num("grass.drop")
	var lobe: float = look.num("grass.lobe")
	var puff: float = look.num("grass.puff")
	var thick: float = look.num("grass.thick")
	var overlap: float = look.num("grass.overlap")
	var kept := {}
	for t in _pieces():
		var line: PackedVector2Array = t[0]
		if _lines.has(t):
			kept[t] = _lines[t]
			continue
		var mesh := HdMesh.new()
		var blades := {}  # chunk -> [transforms, colours]
		var length := 0.0
		for i in line.size() - 1: length += line[i].distance_to(line[i + 1])
		var from := 0.0 if t[1] else -overlap
		var to := length if t[2] else length + overlap
		if t[3]: from = line[0].distance_to(line[1])
		if t[4]: to = length - line[-1].distance_to(line[-2])
		var cols := int(ceil((to - from) / 1.0)) + 1
		var first := mesh.v.size()
		var rows := 15
		var cell_rows := []
		for c in cols:
			var at := minf(from + c, to)
			var here := _frame(line, at, length)
			var s := 0.0  # 1 in the middle of a cushion, 0 between two
			var extra := 0.0
			var px: float = here[0].x
			for i in range(floori(px / lobe) - 1, floori(px / lobe) + 2):
				var q := absf(px / lobe - i - 0.5 - 0.5 * (_rnd(i, 1.0) - 0.5)) / (0.50 + 0.28 * _rnd(i, 2.0))
				if q < 1.0 and sqrt(1.0 - q * q) > s:
					s = sqrt(1.0 - q * q)
					extra = _rnd(i, 3.0)
			var cut := 1.0  # the ends are round and get thinner
			var end := minf(99.0 if t[3] else at - from, 99.0 if t[4] else to - at)
			if end < 5.0: cut = sqrt(1.0 - pow(1.0 - end / 5.0, 2.0))
			var hang := (drop * (0.45 + 0.35 * s + 0.35 * extra * s)) * (0.35 + 0.65 * cut)
			var out := thick * (0.35 + 0.65 * s) * (0.3 + 0.7 * cut)
			var ring := []
			for k in rows:
				ring.append(_profile(float(k) / (rows - 1), front, back, hang, out, puff * s))
			cell_rows.append([here, ring, s, hang, at])
		for k in rows:
			for c in cols:
				var e: Array = cell_rows[c]
				var p: Vector3 = _place(e[0], e[1][k])
				var pl: Vector3 = _place(cell_rows[maxi(c - 1, 0)][0], cell_rows[maxi(c - 1, 0)][1][k])
				var pr: Vector3 = _place(cell_rows[mini(c + 1, cols - 1)][0], cell_rows[mini(c + 1, cols - 1)][1][k])
				var pu: Vector3 = _place(e[0], e[1][maxi(k - 1, 0)])
				var pd: Vector3 = _place(e[0], e[1][mini(k + 1, rows - 1)])
				var nor := (pu - pd).cross(pl - pr)
				if nor.length_squared() < 1e-6: nor = Vector3.UP
				mesh.vert(p, nor.normalized(), Vector2(p.x, float(k) / (rows - 1)), Color(e[2], clampf(-e[1][k].y / 12.0, 0, 1), _rnd(floorf(p.x / lobe), 4.0)))
		mesh.grid(first, rows, cols)
		_plant(blades, cell_rows, rows, roundf(line[0].x + from))
		kept[t] = [_show(mesh.build(), look.material("grass"))] + _show_blades(blades)
	for t in _lines:
		if not kept.has(t) and not _helper:
			for n in _lines[t]: n.queue_free()
	_lines = kept


func _show_blades(blades: Dictionary) -> Array:
	var out := []
	for k in blades:
		var mm := MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		mm.use_colors = true
		mm.mesh = shapes.mesh("blade")
		mm.instance_count = blades[k][0].size()
		mm.buffer = pack(blades[k][0], blades[k][1])
		var node := MultiMeshInstance3D.new()
		node.multimesh = mm
		node.material_override = look.material("blade")
		node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(node)
		out.append(node)
	return out


## Places and colours in the layout of MultiMesh.buffer. Much faster than one call per instance.
static func pack(places: Array, colours: Array) -> PackedFloat32Array:
	var out := PackedFloat32Array()
	out.resize(places.size() * 16)
	var o := 0
	for i in places.size():
		var t: Transform3D = places[i]
		var b := t.basis
		var c: Color = colours[i]
		out[o] = b.x.x; out[o + 1] = b.y.x; out[o + 2] = b.z.x; out[o + 3] = t.origin.x
		out[o + 4] = b.x.y; out[o + 5] = b.y.y; out[o + 6] = b.z.y; out[o + 7] = t.origin.y
		out[o + 8] = b.x.z; out[o + 9] = b.y.z; out[o + 10] = b.z.z; out[o + 11] = t.origin.z
		out[o + 12] = c.r; out[o + 13] = c.g; out[o + 14] = c.b; out[o + 15] = c.a
		o += 16
	return out


# Position on the edge, direction and normal, bent softly around corners of the line.
func _frame(line: PackedVector2Array, at: float, length: float) -> Array:
	var a := clampf(at, 0, length)
	var p: Array = _at(line, a)
	var d: Vector2 = (_at(line, maxf(a - 3.0, 0))[1] + p[1] + _at(line, minf(a + 3.0, length))[1]).normalized()
	return [p[0] + p[1] * (at - a), Vector2(d.y, -d.x)]


# Cut through the cover: x = height above the edge line, y = z. t 0: back, 1: tip of the front lip.
func _profile(t: float, front: float, back: float, hang: float, out: float, puff: float) -> Vector2:
	var r := minf(4.0, hang * 0.6)
	if t < 0.25: return Vector2(-3.0 * (1.0 - minf(t * 60.0, 1.0)), lerpf(back - 1.0, front + out - r, t * 4))
	if t < 0.6:
		var a := (t - 0.25) / 0.35 * PI / 2
		return Vector2(-r + r * cos(a), front + out - r + r * sin(a) + puff * sin(a) * 0.5)
	var q := (t - 0.6) / 0.4
	var y := -r - (hang - r) * sin(q * PI / 2)
	return Vector2(y, front + (out + puff * 0.5) * sqrt(maxf(0.0, 1.0 - pow(q, 2.6))) - 1.0 * q)


func _place(here: Array, k: Vector2) -> Vector3:
	var p: Vector2 = here[0] - here[1] * 0.0
	# the hanging part points straight down, also on slopes
	var up: Vector2 = here[1] if k.x > -0.01 else here[1].lerp(Vector2.UP, 0.7)
	p += up * k.x
	return Vector3(p.x, -p.y, k.y)


# Blades in rows, like tiles on a roof: each row hangs over the next lower one. Short upright ones on the top.
func _plant(blades: Dictionary, cols: Array, rows: int, y0: float) -> void:  # y0: number that makes the pieces differ
	var per: float = look.num("grass.blades")  # per pixel of edge and row
	if per <= 0.0: return
	var size: float = look.num("grass.blade_length")
	var wide: float = look.num("grass.blade_width")
	var hanging := int(look.num("grass.rows"))
	var upright := int(look.num("grass.top_rows"))
	var messy: float = look.num("grass.messy")
	for row in upright + hanging:
		var on_top := row < upright
		var share := float(row) / maxf(upright - 1, 1) if on_top else float(row - upright) / maxf(hanging - 1, 1)
		for i in int(cols.size() * per):
			var r0 := _rnd(i + row * 17.3, y0)
			var r1 := _rnd(i * 3.1 + row * 5.0, y0 + 5.0)
			var r2 := _rnd(i * 4.7 + row * 9.0, y0 + 9.0)
			var f := clampf((i + 0.5 + (r0 - 0.5) * 1.6) / per, 0.0, cols.size() - 1.001)
			var c := int(f)
			# upright ones: two thirds behind the play plane, the rest short on the way to the front
			var t := lerpf(0.31, 0.90, share)
			if on_top: t = lerpf(0.022, 0.075, share * 1.5) if share < 0.67 else lerpf(0.09, 0.27, (share - 0.67) * 3.0)
			t += (r1 - 0.5) * (0.012 if on_top and share < 0.67 else 0.06)
			var k := clampf(t, 0.018, 0.98) * (rows - 1)
			var k0 := int(k)
			var e: Array = cols[c]
			var e2: Array = cols[mini(c + 1, cols.size() - 1)]
			var a: Vector3 = _place(e[0], e[1][k0]).lerp(_place(e[0], e[1][k0 + 1]), k - k0)
			var b: Vector3 = _place(e2[0], e2[1][k0]).lerp(_place(e2[0], e2[1][k0 + 1]), k - k0)
			var p := a.lerp(b, f - c)
			var down := (_place(e[0], e[1][k0 + 1]) - _place(e[0], e[1][k0])).normalized()
			var nor := down.cross(Vector3.RIGHT).normalized()
			var len := size * (0.7 + 0.6 * r2)
			var dir: Vector3
			var x: Vector3
			if on_top:
				len *= look.num("grass.top_length") * (0.55 if e[4] < 1.5 else 1.0)
				dir = Vector3((r1 - 0.5) * messy * 1.4, 1.0, 0.35 + 0.3 * r2).normalized()
				x = Vector3(1, 0, 0.6 * (r0 - 0.5)).normalized()
				nor = Vector3(0, 0.4, 1)
				# Never hide the shoes: beside and in front of the play plane at most FRONT_HEIGHT above the ground line.
				if p.z > FRONT_FROM: len = minf(len, (FRONT_HEIGHT - (e[1][k0].x)) / dir.y)
			else:
				dir = (down + nor * look.num("grass.lift") * (1.0 - 0.4 * share) + Vector3((r1 - 0.5) * messy, 0, 0)).normalized()
				x = nor.cross(dir).normalized()
			var z := x.cross(dir).normalized()
			if z.dot(nor) < 0.0:
				x = -x
				z = -z
			var place := Transform3D(Basis(x * wide * (0.8 + 0.5 * r1), dir * len, z * len), p - nor.normalized() * (0.4 if on_top else 0.9) - dir * len * 0.12)
			var key := floori(p.x / (CHUNK * CELL))
			if not blades.has(key): blades[key] = [[], []]
			blades[key][0].append(place)
			blades[key][1].append(Color(clampf(maxf(t, 0.1), 0, 1), r1, r2, e[2]))


## Small plants and stones that an art direction puts on the ground: behind the play plane, low, never in the way.
func _scatter() -> void:
	for kind in look.list("scatter"):
		var places := []
		var salt := float(hash(kind.shape) % 1000)
		for t in _tops():
			var line: PackedVector2Array = t[0]
			var length := 0.0
			for i in line.size() - 1: length += line[i].distance_to(line[i + 1])
			var u := 6.0 + 30.0 * _rnd(line[0].x, salt)
			while u < length - 6.0:
				var p: Array = _at(line, u)
				var r := _rnd(p[0].x, salt + 3.0)
				var size := lerpf(kind.size[0], kind.size[1], r)
				places.append(Transform3D(Basis(Vector3.UP, (r - 0.5) * 1.2).scaled(Vector3.ONE * size), Vector3(p[0].x, -p[0].y - 0.5, lerpf(kind.z[0], kind.z[1], _rnd(p[0].x, salt + 5.0)))))
				u += float(kind.every) * (0.35 + 1.3 * _rnd(p[0].x, salt + 9.0))
		var mm := MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		mm.mesh = shapes.mesh(kind.shape)
		mm.instance_count = places.size()
		for i in places.size(): mm.set_instance_transform(i, places[i])
		var node := MultiMeshInstance3D.new()
		node.multimesh = mm
		add_child(node)


## Stones along all borders of rock ground. They stick out less than one pixel, so the outline stays true.
var _ice := -1   # not known yet

func _has_ice() -> bool:
	if _ice < 0:
		_ice = 0
		for c in solid:
			if int(values.get(ids.get(c, 0), 0)) & 0x1f000 == HdMasonry.SLIPPERY: _ice = 1
	return _ice == 1


func _rim(k: int) -> void:
	if look.get_at("rock") is Dictionary:
		for n in HdRock.on_ground(self, k): _chunks[k].add_child(n)
	if look.get_at("masonry") is Dictionary or _has_ice():
		for n in HdMasonry.on_ground(self, k): _chunks[k].add_child(n)
	var rim = look.get_at("rim")
	if not rim is Dictionary: return
	var places := []
	var colours := []
	for c: Vector2i in solid:
		if floori(float(c.x) / CHUNK) != k: continue
		for b in _own_borders(c):
			var a: Vector2 = b[0]
			var e: Vector2 = b[1]
			var count := maxi(1, roundi(a.distance_to(e) / float(rim.every)))
			for i in count:
				var salt := a.x * 3.1 + a.y * 7.7 + i * 13.3
				var r := lerpf(rim.size[0], rim.size[1], pow(_rnd(salt, 1.0), 1.5))
				var at: Vector2 = a.lerp(e, (i + 0.2 + 0.6 * _rnd(salt, 2.0)) / count) - b[2] * (r - 0.7)
				var turn := Basis(Vector3(_rnd(salt, 3.0) - 0.5, _rnd(salt, 4.0) - 0.5, _rnd(salt, 5.0)).normalized(), TAU * _rnd(salt, 6.0))
				var size := Vector3(r * lerpf(1.0, 1.35, _rnd(salt, 7.0)), r, r)
				if absf(b[2].x) > 0.5: size = Vector3(r, size.x, r)
				places.append(Transform3D(Basis.from_scale(size) * turn, Vector3(at.x, -at.y, look.num("ground.front") - r * 0.25 - 1.5 * _rnd(salt, 8.0))))
				colours.append(Color.html(rim.colours[int(_rnd(salt, 9.0) * 0.999 * rim.colours.size())]))
	if places.is_empty(): return
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.use_colors = true
	mm.mesh = shapes.mesh("lump")
	mm.instance_count = places.size()
	mm.buffer = pack(places, colours)
	var node := MultiMeshInstance3D.new()
	node.multimesh = mm
	_chunks[k].add_child(node)


## Lamps under ceilings with enough room below, behind the play plane. Real light, with a glow.
func _hang_lamps() -> void:
	var lamp = look.get_at("lamps")
	if not lamp is Dictionary: return
	var every := int(lamp.every)
	var last := {}  # one lamp per stretch and height
	for c: Vector2i in solid:
		if solid.has(c + Vector2i.DOWN) or posmod(c.x * 7 + c.y * 3, 5) != 0: continue
		var free := 1
		while free < 8 and not solid.has(c + Vector2i(0, free)): free += 1
		var key := Vector2i(floori(float(c.x) / every), floori(c.y / 9.0))
		if free < 5 or last.has(key): continue
		last[key] = true
		var node := Node3D.new()
		node.position = Vector3(c.x * CELL + 8, -(c.y + 1) * CELL - 22, -12)
		var body := MeshInstance3D.new()
		body.mesh = shapes.mesh("lamp")
		body.scale = Vector3.ONE * 0.9
		node.add_child(body)
		var glow := MeshInstance3D.new()
		glow.mesh = HdHalls.pane(120, 120)
		glow.position = Vector3(0, 60, 2)
		glow.material_override = look.material("lamp_glow")
		node.add_child(glow)
		var light := OmniLight3D.new()
		light.light_color = Color.html(lamp.colour)
		light.light_energy = lamp.power
		light.omni_range = lamp.range
		light.omni_attenuation = 0.9
		light.position = Vector3(0, 0, 26)
		node.add_child(light)
		add_child(node)
