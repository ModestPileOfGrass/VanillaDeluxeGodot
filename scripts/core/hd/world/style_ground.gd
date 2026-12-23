class_name StyleGround
extends RefCounted
## The outline of the ground, read from the tile map, and helpers to build surfaces on it. The outline at z = 0 is the one
## the game uses for contact. Used by all style worlds, holds no looks of its own.

const CELL := 16.0
const CHUNK := 24  # cells per mesh, sideways
## Height of the surface at the left and right border of a slope tile, from the top of the cell, by slope type.
const SLOPES := {0: [16, 0], 1: [0, 16], 2: [16, 8], 3: [8, 0], 4: [0, 8], 5: [8, 16],
	11: [16, 12], 12: [12, 8], 13: [8, 4], 14: [4, 0], 15: [0, 4], 16: [4, 8], 17: [8, 12], 18: [12, 16]}
const FULL := [0, 0]

var solid := {}   # cell -> [left, right] surface height inside the cell
var top_at := {}  # cell -> pixels of earth above the top of this cell
var _columns := {}  # x -> cells


func _init(cells: Dictionary, behaviour: Dictionary, is_ground: Callable) -> void:
	for c: Vector2i in cells:
		var id: int = cells[c]
		if not is_ground.call(id): continue
		var value: int = behaviour.get(id, 0)
		if value & 0x200000: solid[c] = SLOPES.get(value & 0xff, FULL)
		elif value: solid[c] = FULL
	var order := solid.keys()
	order.sort_custom(func(a, b): return a.y < b.y)
	for c: Vector2i in order:
		if not _columns.has(c.x): _columns[c.x] = []
		_columns[c.x].append(c)
		var above := c + Vector2i.UP
		top_at[c] = top_at[above] + CELL - (solid[above][0] + solid[above][1]) * 0.5 if solid.has(above) else 0.0


static func rnd(a: float, b := 0.0) -> float:
	return fposmod(sin(a * 12.9898 + b * 78.233) * 43758.5453, 1.0)


func surface(c: Vector2i, x: float) -> float:
	var s: Array = solid[c]
	return lerpf(s[0], s[1], x / CELL)


## Free borders of one cell as lines [from, to, outward normal], in level pixels, y down.
func own_borders(q: Vector2i) -> Array:
	var out := []
	var o := Vector2(q) * CELL
	var s: Array = solid[q]
	if not solid.has(q + Vector2i.UP) or s != FULL:
		var a := o + Vector2(0, s[0])
		var b := o + Vector2(CELL, s[1])
		var d := (b - a).normalized()
		out.append([a, b, Vector2(d.y, -d.x)])
	if not solid.has(q + Vector2i.DOWN):
		out.append([o + Vector2(0, CELL), o + Vector2(CELL, CELL), Vector2.DOWN])
	for side in 2:
		var x := CELL * side
		var next := q + Vector2i(1 if side else -1, 0)
		var from: float = s[side]
		var to: float = solid[next][1 - side] if solid.has(next) else CELL
		if to > from: out.append([o + Vector2(x, from), o + Vector2(x, to), Vector2(1 if side else -1, 0)])
	return out


## Numbers of the chunks that hold earth, each with a key that changes when anything in it or beside it changes.
func chunks() -> Dictionary:
	var out := {}
	for c: Vector2i in solid:
		var k := floori(float(c.x) / CHUNK)
		var h := hash([c, solid[c], top_at[c]])
		out[k] = out.get(k, 0) ^ h
		for side in [-1, 1]:  # the border cells shape the neighbour's edge
			var n := floori(float(c.x + side) / CHUNK)
			if n != k: out[n] = out.get(n, 0) ^ hash(h)
	for k in out.keys():
		if not range(k * CHUNK, (k + 1) * CHUNK).any(func(x): return _columns.has(x)): out.erase(k)
	return out


## The earth of one chunk. front, back: z. r: roundness of the front edge. fine: steps per cell near a border.
## UV = level position, colour: r = pixels below the surface / 128, g = distance to the border / 16, b = 1 at the back of
## the sides.
func earth(chunk: int, front: float, back: float, r: float, fine := 8, coarse := 1) -> ArrayMesh:
	var m := HdMesh.new()
	for x in range(chunk * CHUNK, (chunk + 1) * CHUNK):
		for c: Vector2i in _columns.get(x, []):
			_face(m, c, front, r, fine, coarse)
			_sides(m, c, front - r, back)
	return m.build()


func _face(m: HdMesh, c: Vector2i, front: float, r: float, fine: int, coarse: int) -> void:
	var o := Vector2(c) * CELL
	var near := []
	for y in range(c.y - 1, c.y + 2):
		for x in range(c.x - 1, c.x + 2):
			if solid.has(Vector2i(x, y)): near.append_array(own_borders(Vector2i(x, y)))
	var steps := coarse if near.is_empty() else fine
	var first := m.v.size()
	var above: float = top_at[c]
	for j in steps + 1:
		for i in steps + 1:
			var x := CELL * i / steps
			var top := surface(c, x)
			var p := o + Vector2(x, lerpf(top, CELL, float(j) / steps))
			var d := 99.0
			var side := Vector2.ZERO
			for b in near:
				var q := Geometry2D.get_closest_point_to_segment(p, b[0], b[1])
				var l := p.distance_to(q)
				if l < d - 0.001:
					d = l
					side = b[2] if l < 0.01 else (q - p) / l
			var k := clampf(1.0 - d / maxf(r, 0.01), 0.0, 1.0)
			var bend := sin(k * PI * 0.5) * 0.96
			var under := above + p.y - o.y - top if above == 0.0 else above + p.y - o.y
			m.vert(Vector3(p.x, -p.y, front - r * (1.0 - sqrt(1.0 - k * k))), Vector3(side.x * bend, -side.y * bend, sqrt(1.0 - bend * bend)), p,
				Color(minf(under / 128.0, 1.0), minf(d / 16.0, 1.0), 0))
	m.grid(first, steps + 1, steps + 1)


func _sides(m: HdMesh, c: Vector2i, z0: float, z1: float) -> void:
	var o := Vector2(c) * CELL
	var above: float = top_at[c]
	for b in own_borders(c):
		if b[2].y < -0.5: continue  # below the cover
		var nor := Vector3(b[2].x, -b[2].y, 0)
		var a: Vector2 = b[0]
		var e: Vector2 = b[1]
		var u0 := minf((above + a.y - o.y) / 128.0, 1.0)
		var u1 := minf((above + e.y - o.y) / 128.0, 1.0)
		var i0 := m.vert(Vector3(a.x, -a.y, z0), nor, Vector2(a.x + z0, a.y), Color(u0, 0, 0))
		m.vert(Vector3(e.x, -e.y, z0), nor, Vector2(e.x + z0, e.y), Color(u1, 0, 0))
		m.vert(Vector3(e.x, -e.y, z1), nor, Vector2(e.x + z1, e.y), Color(u1, 0, 1))
		m.vert(Vector3(a.x, -a.y, z1), nor, Vector2(a.x + z1, a.y), Color(u0, 0, 1))
		if b[2].y < 0 or b[2].x < 0: m.quad(i0 + 3, i0 + 2, i0 + 1, i0)
		else: m.quad(i0, i0 + 1, i0 + 2, i0 + 3)


## Walks along the top of the ground from left to right. Each entry: points, free left end, free right end.
func tops() -> Array:
	var from := {}
	for c: Vector2i in solid:
		for b in own_borders(c):
			if b[2].y < -0.5: from[Vector2i(b[0])] = b[1]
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


func _is_wall(p: Vector2) -> bool:
	var c := Vector2i((p / CELL).floor())
	return solid.has(c) and p.y - c.y * CELL >= surface(c, p.x - c.x * CELL)


static func length_of(line: PackedVector2Array) -> float:
	var l := 0.0
	for i in line.size() - 1: l += line[i].distance_to(line[i + 1])
	return l


## Place on a line (it may lie beyond the ends) and the normal there, bent softly around corners. Level pixels.
static func frame(line: PackedVector2Array, at: float, length: float) -> Array:
	var a := clampf(at, 0, length)
	var p := _at(line, a)
	var d: Vector2 = (_at(line, maxf(a - 3.0, 0))[1] + p[1] + _at(line, minf(a + 3.0, length))[1]).normalized()
	return [p[0] + p[1] * (at - a), Vector2(d.y, -d.x)]


static func _at(line: PackedVector2Array, u: float) -> Array:
	for i in line.size() - 1:
		var l := line[i].distance_to(line[i + 1])
		if u <= l or i == line.size() - 2:
			var d := (line[i + 1] - line[i]) / l
			return [line[i] + d * u, d]
		u -= l
	return [Vector2.ZERO, Vector2.RIGHT]


## Turns a place in the cut (x = height over the edge, y = z) into 3D. The hanging part points straight down on slopes too.
static func place(here: Array, k: Vector2) -> Vector3:
	var up: Vector2 = here[1] if k.x > -0.01 else (here[1] as Vector2).lerp(Vector2.UP, 0.7)
	var p: Vector2 = here[0] + up * k.x
	return Vector3(p.x, -p.y, k.y)


## The top lines cut into parts of about SPAN pixels. overlap: how far a cover reaches into a wall. A part holds line,
## length, from and to (ends of the whole cover along the line), free_from, free_to, a and b (this part), y, seed and key.
const SPAN := 192

func parts(overlap: float) -> Array:
	var out := []
	for t in tops():
		var line: PackedVector2Array = t[0]
		var length := length_of(line)
		var from := 0.0 if t[1] else -overlap
		var to := length if t[2] else length + overlap
		var a := from
		var first := 0
		var at := 0.0
		for i in range(1, line.size()):
			at += line[i - 1].distance_to(line[i])
			var last := i == line.size() - 1
			if not last and int(line[i].x) % SPAN: continue
			var near := PackedVector2Array()
			for k in range(maxi(first - 1, 0), mini(i + 2, line.size())): near.append(line[k])
			var key := hash([near, a == from and t[1], last and t[2], a == from, last])
			out.append({line = line, length = length, from = from, to = to, free_from = t[1], free_to = t[2], a = a, b = to if last else at,
				y = line[first].y, seed = hash([int(line[first].x), int(line[first].y)]), key = key})
			a = at
			first = i
	return out


## A cover over one part of the top edge. cut(level x, y, end) gives the points of the cut from back to front lip (always the
## same number); end = distance to a free end, 99 where there is none. Adds the surface to mesh: UV = (level x, 0 back .. 1 lip),
## colour: g = depth below the edge / 12, b = random by place. Returns the columns of points, one every step pixels.
func cover(mesh: HdMesh, part: Dictionary, step: float, cut: Callable) -> Array:
	var count := int(ceil((part.b - part.a) / step)) + 1
	var pts := []
	var cuts := []
	for c in range(-1, count + 1):  # one more on both sides, so that the light has no seam
		var at := clampf(part.a + minf(c * step, part.b - part.a) if c < count else part.b + step, part.from, part.to)
		var end := minf(at - part.from if part.free_from else 99.0, part.to - at if part.free_to else 99.0)
		var here := frame(part.line, at, part.length)
		var line: PackedVector2Array = cut.call(here[0].x, part.y, end)
		var row := PackedVector3Array()
		for k in line.size(): row.append(place(here, line[k]))
		pts.append(row)
		cuts.append(line)
	var rows: int = pts[0].size()
	var first := mesh.v.size()
	for k in rows:
		for c in range(1, count + 1):
			var nor: Vector3 = (pts[c][maxi(k - 1, 0)] - pts[c][mini(k + 1, rows - 1)]).cross(pts[c - 1][k] - pts[c + 1][k])
			if nor.length_squared() < 1e-6: nor = Vector3.UP
			var p: Vector3 = pts[c][k]
			mesh.vert(p, nor.normalized(), Vector2(p.x, float(k) / (rows - 1)), Color(1, clampf(-cuts[c][k].x / 12.0, 0, 1), rnd(floorf(p.x / 9.0), part.y)))
	mesh.grid(first, rows, count)
	return pts.slice(1, count + 1)


## Place and direction (outwards) on a cover: c = column with fraction, t = 0 back .. 1 lip.
static func on_cover(pts: Array, c: float, t: float) -> Array:
	var i := clampi(int(c), 0, pts.size() - 2)
	var f := clampf(c - i, 0.0, 1.0)
	var rows: int = pts[0].size()
	var k := clampf(t, 0.0, 0.999) * (rows - 1)
	var j := int(k)
	var a: Vector3 = pts[i][j].lerp(pts[i][j + 1], k - j)
	var b: Vector3 = pts[i + 1][j].lerp(pts[i + 1][j + 1], k - j)
	var down: Vector3 = (pts[i][j + 1] - pts[i][j]).normalized()
	return [a.lerp(b, f), down.cross((pts[i + 1][j] - pts[i][j]).normalized()).normalized(), down]
