extends RefCounted
## Rock as separate stones with flat faces and worn edges, instead of a surface with a pattern.
##   stone(kind, number)  one stone, as mesh arrays. Rocks are made of flat cuts around a middle. Where two cuts meet the
##                        surface bends in a small radius, so every edge catches the light.
##                        UV.x = how close an edge is (0..1), UV.y = a number for each face (0..1)
##   on_ground(...)       the stones of the level's own rock: slabs along the outline, boulders inside, crystals

const KINDS := 9     # different stones of each kind
const PEAK := 100    # bricks with this number and above have a pyramid on the front
const SHARP := 24.0  # higher = sharper edges

static var _made := {}
static var _lock := Mutex.new()


static func rnd(a: float, b: float) -> float:
	return fposmod(sin(a * 12.9898 + b * 78.233) * 43758.5453, 1.0)


# ---------------------------------------------------------------- one stone

## Cuts [normal, distance] of a stone that fits into a box of size 1 around 0.
## "slab": flat upper side at exactly +0.5, broken front. "boulder": all sides cut at random. "block": a worn brick
static func _cuts(kind: String, seed: int) -> Array:
	var r := RandomNumberGenerator.new()
	r.seed = seed * 977 + 13
	var f := func(a: float, b: float) -> float: return r.randf_range(a, b)
	var out := []
	match kind:
		"slab":
			out = [[Vector3(0, 1, 0), 0.5],
				[Vector3(-1, f.call(-0.32, 0.04), f.call(0.0, 0.25)), 0.5], [Vector3(1, f.call(-0.32, 0.04), f.call(0.0, 0.25)), 0.5],
				[Vector3(f.call(-0.22, 0.22), f.call(0.02, 0.28), 1), 0.47],
				[Vector3(f.call(-0.35, 0.35), f.call(-0.6, -0.25), 1), f.call(0.46, 0.52)],
				[Vector3(f.call(-0.3, 0.3), f.call(1.0, 1.7), 1), f.call(0.57, 0.64)],
				[Vector3(f.call(-0.3, 0.3), -1, f.call(0.0, 0.5)), 0.46],
				[Vector3(f.call(0.7, 1.2), f.call(-0.9, 0.5), 1), f.call(0.54, 0.62)],
				[Vector3(f.call(-1.2, -0.7), f.call(-0.9, 0.5), 1), f.call(0.54, 0.62)]]
		"left", "right":  # flat upper side and one flat side at exactly 0.5
			var s := -1.0 if kind == "left" else 1.0
			out = [[Vector3(0, 1, 0), 0.5], [Vector3(s, 0, 0), 0.5],
				[Vector3(-s, f.call(-0.3, 0.0), f.call(0.0, 0.25)), 0.5], [Vector3(f.call(-0.2, 0.2), -1, f.call(0.0, 0.4)), 0.48],
				[Vector3(f.call(-0.2, 0.2), f.call(-0.2, 0.2), 1), 0.47],
				[Vector3(s, 1, 1), f.call(0.66, 0.72)], [Vector3(f.call(-0.2, 0.2), 1.2, 1), f.call(0.60, 0.66)], [Vector3(s * 1.2, f.call(-0.2, 0.2), 1), f.call(0.60, 0.66)],
				[Vector3(-s, f.call(-1.0, 0.0), 1), f.call(0.54, 0.62)]]
		_:
			out = [[Vector3(f.call(-0.25, 0.25), f.call(-0.25, 0.25), 1), 0.46]]
			var turn: float = f.call(0.0, TAU)
			for i in 6:
				var a: float = turn + TAU * (i + f.call(-0.28, 0.28)) / 6.0
				out.append([Vector3(cos(a), sin(a), f.call(-0.05, 0.4)), f.call(0.42, 0.5)])
			for i in 5:
				var a: float = turn + TAU * (i + f.call(-0.3, 0.3)) / 5.0
				out.append([Vector3(cos(a), sin(a), f.call(0.8, 1.4)), f.call(0.44, 0.55)])
	for c in out: c[0] = c[0].normalized()
	for s in [Vector3.UP, Vector3.DOWN, Vector3.LEFT, Vector3.RIGHT, Vector3.BACK]: out.append([s, 0.62])
	return out


## Surface arrays of a stone (box of size 1 around 0, without its back).
static func stone(kind: String, number: int, steps := 10) -> Array:
	var key := "%s%d_%d" % [kind, number, steps]
	_lock.lock()
	if not _made.has(key): _made[key] = _shape(_cuts(kind, number), steps, number)
	var out: Array = _made[key]
	_lock.unlock()
	return out


static func _shape(cuts: Array, steps: int, seed: int) -> Array:
	var v := PackedVector3Array()
	var n := PackedVector3Array()
	var uv := PackedVector2Array()
	var idx := PackedInt32Array()
	var deep := steps / 2
	for face in 5:  # front, right, top, left, bottom
		var rows := steps + 1
		var cols := (steps if face == 0 else deep) + 1
		var first := v.size()
		for j in rows:
			for i in cols:
				var a := tan((2.0 * j / (rows - 1) - 1.0) * PI / 4)
				var b := tan((2.0 * i / (cols - 1) - 1.0) * PI / 4)
				var d: Vector3
				match face:
					0: d = Vector3(b, -a, 1)
					1: d = Vector3(1, -a, -b)
					2: d = Vector3(a, 1, -b)
					3: d = Vector3(-1, a, -b)
					4: d = Vector3(-a, -1, -b)
				d = d.normalized()
				var sum := 0.0
				var most := 0.0
				var all := 0.0
				var face_id := 0.0
				var g := Vector3.ZERO
				for k in cuts.size():
					var q: float = cuts[k][0].dot(d) / cuts[k][1]
					if q <= 0.0: continue
					var w := pow(q, SHARP - 1.0)
					sum += w * q
					all += w
					g += cuts[k][0] * (w / cuts[k][1])
					if w > most:
						most = w
						face_id = rnd(k * 3.7, seed)
				v.append(d * pow(sum, -1.0 / SHARP))
				n.append(g.normalized())
				uv.append(Vector2(clampf((1.0 - most / all) * 2.0, 0, 1), face_id))
		for j in rows - 1:
			for i in cols - 1:
				var p := first + j * cols + i
				idx.append_array([p, p + 1, p + cols + 1, p, p + cols + 1, p + cols])
	var out := []
	out.resize(Mesh.ARRAY_MAX)
	out[Mesh.ARRAY_VERTEX] = v
	out[Mesh.ARRAY_NORMAL] = n
	out[Mesh.ARRAY_TEX_UV] = uv
	out[Mesh.ARRAY_INDEX] = idx
	return out


static func mesh(kind: String, number: int, steps := 10) -> ArrayMesh:
	var m := ArrayMesh.new()
	m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, rail() if kind == "rail" else brick(kind, number) if "x" in kind else stone(kind, number, steps))
	return m


## A cut stone, kind = "width x height x depth x wear" like "32x16x20x10" (wear in tenths of a pixel), around 0. The sides
## are straight and exactly at the given size, the edges to the front are broken off, some corners are missing.
static func brick(kind: String, number: int) -> Array:
	var key := "%s_%d" % [kind, number]
	_lock.lock()
	if not _made.has(key):
		var a := kind.split("x")
		_made[key] = _brick(Vector3(float(a[0]), float(a[1]), float(a[2])) * 0.5, float(a[3]) * 0.1, number)
	var out: Array = _made[key]
	_lock.unlock()
	return out


## Half round bar with a groove on both sides, 16 long, 4 high.
static func rail() -> Array:
	var m := HdMesh.new()
	var line := [[2.0, -9.0], [2.0, 0.2], [1.75, 0.5], [1.45, 0.5], [1.3, 0.3]]
	for i in 9:
		var a := lerpf(1.25, -1.25, i / 8.0)
		line.append([sin(a) * 1.3, 0.3 + cos(a) * 1.7 - 0.5])
	line += [[-1.3, 0.3], [-1.45, 0.5], [-1.75, 0.5], [-2.0, 0.2], [-2.0, -9.0]]
	for i in line.size():
		var p := Vector2(line[maxi(i - 1, 0)][0], line[maxi(i - 1, 0)][1])
		var q := Vector2(line[mini(i + 1, line.size() - 1)][0], line[mini(i + 1, line.size() - 1)][1])
		var t := (q - p).normalized()
		for x: float in [-8.0, 8.0]: m.vert(Vector3(x, line[i][0], line[i][1]), Vector3(0, t.y, -t.x), Vector2(0, 0.5))
	m.grid(0, line.size(), 2)
	return m.build().surface_get_arrays(0)


static func _brick(h: Vector3, wear: float, seed: int) -> Array:
	var r := RandomNumberGenerator.new()
	r.seed = seed * 613 + int(h.x * 31.0 + h.y * 7.0)
	var cuts := [[Vector3.RIGHT, h.x], [Vector3.LEFT, h.x], [Vector3.UP, h.y], [Vector3.DOWN, h.y]]
	var cut := func(n: Vector3, off: float) -> void:  # off: how far the plane lies inside the corner it points at
		n = n.normalized()
		cuts.append([n, absf(n.x) * h.x + absf(n.y) * h.y + absf(n.z) * h.z - off])
	var lean := 0.05 * minf(1.0, 16.0 / h.x)
	if seed >= PEAK:  # the front is a pyramid
		for s: Vector3 in [Vector3(1, 0, 1.5), Vector3(-1, 0, 1.5), Vector3(0, 1, 1.5), Vector3(0, -1, 1.5)]: cut.call(s, 4.8)
	else: cut.call(Vector3(r.randf_range(-lean, lean), r.randf_range(-0.05, 0.05), 1), 0.0)
	for s: Vector3 in [Vector3(1, 0, 1), Vector3(-1, 0, 1), Vector3(0, 1, 1), Vector3(0, -1, 1)]:
		cut.call(s + Vector3(0, 0, r.randf_range(-0.25, 0.5)), wear * r.randf_range(0.75, 1.5))
	for s: Vector3 in [Vector3(1, 1, 0), Vector3(-1, 1, 0), Vector3(1, -1, 0), Vector3(-1, -1, 0)]:
		cut.call(s, wear * r.randf_range(0.3, 0.7))
		cut.call(s + Vector3(0, 0, 1), wear * r.randf_range(1.5, 2.6))
	for i in 2 if seed < PEAK else 0:  # flat pieces broken off the face
		var a := r.randf_range(0, TAU)
		cut.call(Vector3(cos(a) * 0.5, sin(a) * 0.5, 1.6), minf(wear * r.randf_range(1.0, 2.1), 2.4))
	var line := func(half: float) -> PackedFloat32Array:  # many steps at the edges, few in the middle
		var o := PackedFloat32Array()
		for d in [0.0, 0.5, 1.0, 1.6, 2.4, 3.6]:
			if d < half - 0.6: o.append(-half + d)
		var both := o.duplicate()
		both.append(0.0)
		for i in range(o.size() - 1, -1, -1): both.append(-o[i])
		return both
	var lx: PackedFloat32Array = line.call(h.x)
	var ly: PackedFloat32Array = line.call(h.y)
	var lz := PackedFloat32Array([h.z, h.z - 0.5, h.z - 1.0, h.z - 1.6, h.z - 2.6, h.z - 5.0, -h.z])
	var v := PackedVector3Array()
	var n := PackedVector3Array()
	var uv := PackedVector2Array()
	var idx := PackedInt32Array()
	for face in 5:  # front, right, top, left, bottom
		var rows := lx if face == 2 or face == 4 else ly
		var cols := lx if face == 0 else lz
		var first := v.size()
		for j in rows.size():
			for i in cols.size():
				var d: Vector3
				match face:
					0: d = Vector3(cols[i], -rows[j], h.z)
					1: d = Vector3(h.x, -rows[j], cols[i])
					2: d = Vector3(rows[j], h.y, cols[i])
					3: d = Vector3(-h.x, rows[j], cols[i])
					4: d = Vector3(-rows[j], -h.y, cols[i])
				var sum := 0.0
				var most := 0.0
				var all := 0.0
				var id := 0.0
				var g := Vector3.ZERO
				for k in cuts.size():
					var q: float = cuts[k][0].dot(d) / cuts[k][1]
					if q <= 0.5: continue
					var w := pow(q, 59.0)
					sum += w * q
					all += w
					g += cuts[k][0] * (w / cuts[k][1])
					if w > most:
						most = w
						id = rnd(k * 3.7, seed)
				v.append(d * pow(sum, -1.0 / 60.0))
				n.append(g.normalized())
				uv.append(Vector2(clampf((1.0 - most / all) * 2.0, 0, 1), id))
		for j in rows.size() - 1:
			for i in cols.size() - 1:
				var p := first + j * cols.size() + i
				idx.append_array([p, p + 1, p + cols.size() + 1, p, p + cols.size() + 1, p + cols.size()])
	var out := []
	out.resize(Mesh.ARRAY_MAX)
	out[Mesh.ARRAY_VERTEX] = v
	out[Mesh.ARRAY_NORMAL] = n
	out[Mesh.ARRAY_TEX_UV] = uv
	out[Mesh.ARRAY_INDEX] = idx
	return out


## Adds a stone to a bigger mesh.
static func into(m: HdMesh, kind: String, number: int, at: Transform3D, colour: Color, steps := 10) -> void:
	var s := brick(kind, number) if "x" in kind else stone(kind, number, steps)
	var first := m.v.size()
	m.v.append_array(at * (s[Mesh.ARRAY_VERTEX] as PackedVector3Array))
	var b := at.basis.inverse().transposed()
	var normals: PackedVector3Array = Transform3D(b, Vector3.ZERO) * (s[Mesh.ARRAY_NORMAL] as PackedVector3Array)
	for i in normals.size(): normals[i] = normals[i].normalized()
	m.n.append_array(normals)
	m.uv.append_array(s[Mesh.ARRAY_TEX_UV])
	var c := PackedColorArray()
	c.resize(normals.size())
	c.fill(colour)
	m.col.append_array(c)
	for i in s[Mesh.ARRAY_INDEX]: m.idx.append(first + i)


## Many stones: places = {"kind number": [transforms, colours]}.
static func _put(places: Dictionary, kind: String, number: int, at: Transform3D, colour: Color) -> void:
	var key := "%s %d" % [kind, number]
	if not places.has(key): places[key] = [[], []]
	places[key][0].append(at)
	places[key][1].append(colour)


static func nodes(places: Dictionary, material: Material) -> Array:
	var out := []
	for key: String in places:
		var mm := MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		mm.use_colors = true
		mm.mesh = mesh(key.get_slice(" ", 0), int(key.get_slice(" ", 1)))
		mm.instance_count = places[key][0].size()
		mm.buffer = HdGround.pack(places[key][0], places[key][1])
		var node := MultiMeshInstance3D.new()
		node.multimesh = mm
		node.material_override = material
		out.append(node)
	return out


# ---------------------------------------------------------------- the rock of the level

## Stones for the ground in columns k * CHUNK .. The outline stays exactly where the tiles are: slabs end at the line.
static func on_ground(ground: HdGround, k: int) -> Array:
	var look := ground.look
	var d: Dictionary = look.get_at("rock")
	var front := look.num("ground.front") + float(d.get("out", 5.0))  # as far as the slabs reach towards the camera
	var places := {}
	var pale := (d.slab_colours as Array).map(func(c): return Color.html(c))
	for run in _runs(ground, k):
		var a: Vector2 = run[0]
		var length := a.distance_to(run[1])
		var way: Vector2 = (run[1] - a) / length
		var out: Vector2 = run[2]
		var basis := Basis(Vector3(way.x, -way.y, 0), Vector3(out.x, -out.y, 0), Vector3.BACK)
		if basis.determinant() < 0.0: basis.x = -basis.x
		var u := 0.0
		var n := 0
		for end in 2:  # one stone that belongs to both sides at an outer corner
			var e: Vector2 = run[end]
			var on: Vector2 = way if end else -way
			if ground._is_wall(e + on * 3.0 - out * 4.0) or ground._is_wall(e + on * 3.0 + out * 2.0) or absf(out.x * out.y) > 0.01: continue
			var salt := e.x * 1.7 + e.y * 5.3
			var size := Vector2(lerpf(9, 13, rnd(salt, 41.0)), lerpf(9, 12.5, rnd(salt, 42.0)))
			var along := size.x if absf(out.y) > 0.5 else size.y
			if length < along * 1.6: along = minf(along, length)
			if end: length -= along
			else: u += along
			if absf(out.y) < 0.5: continue
			var middle := e - on * size.x * 0.5 - out * size.y * 0.5
			var c: Color = pale[int(rnd(salt, 5.0) * 0.999 * pale.size())]
			_put(places, "right" if Vector3(on.x, -on.y, 0).dot(basis.x) > 0.0 else "left", int(rnd(salt, 4.0) * 0.999 * KINDS),
				Transform3D(basis * Basis.from_scale(Vector3(size.x, size.y, front * 2.0)), Vector3(middle.x, -middle.y, 0)), Color(c, 1.0 if out.y < -0.5 else 0.3))
		while u < length - 0.5:
			var salt := a.x * 3.1 + a.y * 7.7 + n * 13.3
			var w := lerpf(d.slab[0], d.slab[1], rnd(salt, 1.0))
			if length - u - w < float(d.slab[0]) * 0.75: w = length - u
			var h := lerpf(d.high[0], d.high[1], rnd(salt, 2.0)) * (0.8 + 0.2 * w / float(d.slab[1]))
			var deep := front * 2.1 - 2.5 * rnd(salt, 3.0)
			var at := a + way * (u + w * 0.5) - out * h * 0.5
			var size := Vector3(w + 0.8, h, deep)
			var c: Color = pale[int(rnd(salt, 5.0) * 0.999 * pale.size())]
			_put(places, "slab", int(rnd(salt, 4.0) * 0.999 * KINDS), Transform3D(basis * Basis.from_scale(size), Vector3(at.x, -at.y, 0)), Color(c, 1.0 if out.y < -0.5 else 0.3))
			# broken pieces behind the slabs
			if rnd(salt, 6.0) < float(d.chips):
				var r := lerpf(3.5, 8.0, pow(rnd(salt, 7.0), 1.6))
				var q := a + way * (u + w * rnd(salt, 8.0)) - out * (h + r * 0.35 + 5.0 * rnd(salt, 9.0))
				if room(ground, q) > r * 0.5: _put(places, "boulder", int(rnd(salt, 10.0) * 0.999 * KINDS), _lying(q, r, look.num("ground.front"), 0.55, salt), Color(c.lerp(Color.html(d.near), 0.35 + 0.4 * rnd(salt, 11.0)), 0.1))
			u += w
			n += 1
	# boulders in the rock, larger and darker further inside
	var grid: float = d.grid
	var x0 := k * HdGround.CHUNK * HdGround.CELL
	var top := 1e9
	var low := -1e9
	for c: Vector2i in ground.solid:
		if floori(float(c.x) / HdGround.CHUNK) != k: continue
		top = minf(top, c.y * 16.0)
		low = maxf(low, c.y * 16.0 + 16.0)
	if d.cover[0] <= 0.0 and d.cover[1] <= 0.0: low = -1e9
	var y := floorf(top / grid)
	while y * grid < low:
		var x := floorf(x0 / grid)
		while x * grid < x0 + HdGround.CHUNK * HdGround.CELL:
			var salt := x * 17.0 + y * 131.0
			var p := Vector2(x + rnd(salt, 21.0), y + rnd(salt, 22.0)) * grid
			x += 1.0
			if p.x < x0 or p.x >= x0 + HdGround.CHUNK * HdGround.CELL: continue
			var free := room(ground, p)
			if free <= 3.0: continue
			var inside := clampf((free - 8.0) / 44.0, 0.0, 1.0)
			if rnd(salt, 23.0) > lerpf(d.cover[0], d.cover[1], inside): continue
			var r := minf(lerpf(d.boulder[0], d.boulder[1], pow(rnd(salt, 24.0), 1.3)) * lerpf(0.7, 1.15, inside), free * 0.95)
			if r < 3.0: continue
			var c := Color.html(d.near).lerp(Color.html(d.deep), smoothstep(0.0, 0.8, inside + 0.25 * (rnd(salt, 25.0) - 0.5)))
			_put(places, "boulder", int(rnd(salt, 26.0) * 0.999 * KINDS), _lying(p, r, look.num("ground.front"), lerpf(0.42, 0.26, inside), salt), Color(c, 0.0))
		y += 1.0
	return nodes(places, look.material("rock")) + _crystals(ground, k, d)


## Groups of glowing crystals that stick in the rock, well inside. One for some of the pieces.
static func _crystals(ground: HdGround, k: int, d: Dictionary) -> Array:
	var out := []
	var tries := 0
	while tries < 60 and out.size() < int(d.get("crystals", 0)):
		tries += 1
		var salt := k * 71.0 + tries * 3.3
		var c := Vector2i(k * HdGround.CHUNK + int(rnd(salt, 61.0) * HdGround.CHUNK), int(rnd(salt, 62.0) * 64.0))
		if not ground.solid.has(c): continue
		var p := Vector2(c) * 16.0 + Vector2(8, 8)
		var free := room(ground, p)
		if free < 15.0 or free > 40.0: continue
		var m := HdMesh.new()
		var colour := ground.look.colour("colours.crystal_a" if rnd(salt, 63.0) < 0.6 else "colours.crystal_b")
		var turn := (rnd(salt, 64.0) - 0.5) * 2.4
		for i in 6:
			var a := turn + (i - 2.5) * 0.42 + 0.2 * (rnd(salt, i) - 0.5)
			var l := lerpf(8.0, 19.0, rnd(salt, i + 10.0)) * (1.0 - 0.10 * absf(i - 2.5))
			crystal(m, Transform3D(Basis(Vector3.BACK, -a) * Basis(Vector3.RIGHT, 0.35 + 0.5 * rnd(salt, i + 20.0)), Vector3((i - 2.5) * 1.3, 0, 0)), l * 0.2, l, colour)
		var node := MeshInstance3D.new()
		node.mesh = m.build(null, ground.look.material("crystal"))
		node.position = Vector3(p.x, -p.y, ground.look.num("ground.front") + 1.0)
		var light := OmniLight3D.new()
		light.light_color = colour
		light.light_energy = float(d.get("crystal_light", 2.0))
		light.omni_range = 46.0
		light.position = Vector3(0, 0, 16)
		node.add_child(light)
		out.append(node)
	return out


## Six sided crystal with a point, foot at the origin, h high along y.
static func crystal(m: HdMesh, at: Transform3D, r: float, h: float, colour: Color) -> void:
	m.xf = at
	for i in 6:
		var a := TAU * i / 6.0
		var b := TAU * (i + 1) / 6.0
		var p := Vector3(sin(a), 0, cos(a)) * r
		var q := Vector3(sin(b), 0, cos(b)) * r
		var side := (p + q).normalized()
		var tint := colour * (0.75 + 0.5 * fposmod(i * 0.37, 1.0))
		var neck := Vector3(0, h * (0.72 + 0.06 * (i % 3)), 0)
		var neck2 := Vector3(0, h * (0.72 + 0.06 * ((i + 1) % 3)), 0)
		m.quad(m.vert(p * 1.15 + neck, side, Vector2(1, 0), tint), m.vert(q * 1.15 + neck2, side, Vector2(1, 0), tint), m.vert(q, side, Vector2(0, 0), tint * 0.6), m.vert(p, side, Vector2(0, 0), tint * 0.6))
		var slant := (side + Vector3(0, 0.9, 0)).normalized()
		var t := m.vert(Vector3(0, h, 0), slant, Vector2(1, 1), tint * 1.2)
		m.vert(q * 1.15 + neck2, slant, Vector2(1, 0), tint)
		m.vert(p * 1.15 + neck, slant, Vector2(1, 0), tint)
		m.idx.append_array([t, t + 1, t + 2])
	m.xf = Transform3D.IDENTITY


# ---------------------------------------------------------------- caves in the background

## Natural spike with flat sides, foot at the origin of at, h high. Added to m.
static func spike(m: HdMesh, at: Transform3D, r: float, h: float, seed: int, colour: Color) -> void:
	var rows := 11
	var seg := 34
	var sides := 5 + seed % 3
	var cut := []
	for i in sides: cut.append([TAU * (i + 0.6 * (rnd(i, seed) - 0.5)) / sides, 0.80 + 0.25 * rnd(i + 9.0, seed)])
	var lean := Vector2(rnd(seed, 1.0) - 0.5, rnd(seed, 2.0) - 0.5) * r * 0.9
	var knee := lerpf(0.3, 0.6, rnd(seed, 3.0))
	var wide := lerpf(0.42, 0.62, rnd(seed, 4.0))  # width at the knee
	var first := m.v.size()
	var nb := at.basis.inverse().transposed()
	for j in rows + 1:
		var t := float(j) / rows
		var w := r * (lerpf(1.0, wide, t / knee) if t < knee else lerpf(wide, 0.03, (t - knee) / (1.0 - knee)))
		var steep := r * ((1.0 - wide) / knee if t < knee else wide / (1.0 - knee)) / h
		for k in seg + 1:
			var a := TAU * k / seg
			var sum := 0.0
			var most := 0.0
			var all := 0.0
			var g := Vector2.ZERO
			var id := 0.0
			for i in sides:
				var q := cos(a - cut[i][0]) / float(cut[i][1])
				if q <= 0.0: continue
				var f := pow(q, 17.0)
				sum += f * q
				all += f
				g += Vector2(sin(cut[i][0]), cos(cut[i][0])) * f
				if f > most:
					most = f
					id = rnd(i * 3.7 + (5.0 if t < knee else 0.0), seed)
			var l := w * pow(sum, -1.0 / 18.0)
			var bend := lean * t * t
			g = g.normalized()
			m.v.append(at * Vector3(sin(a) * l + bend.x, h * t, cos(a) * l * 0.7))
			m.n.append((nb * Vector3(g.x, steep, g.y)).normalized())
			m.uv.append(Vector2(clampf((1.0 - most / all) * 2.0, 0, 1), id))
			m.col.append(colour * (0.45 + 0.65 * smoothstep(0.0, 0.8, t)))
	m.grid(first, rows + 1, seg + 1, at.basis.determinant() > 0.0)


## The dark wall of the front background layer with three openings, 512 x 256, repeats in both directions. The openings are
## those of the original picture. Origin = upper left corner.
static func cave_wall(look: HdTheme) -> ArrayMesh:
	var rock := HdMesh.new()
	var wall := HdMesh.new()
	var lit := look.colour("cave.ring")
	var dark := look.colour("cave.ring_dark")
	var number := 0
	for o in [[0.0, 216.0, 122.0, 128.0, 90.0], [216.0, 308.0, 258.0, 3.0, 45.0], [308.0, 512.0, 402.0, 200.0, 90.0]]:
		number += 1
		var mid := Vector2(o[2], o[3])
		var edge := PackedVector2Array()  # the opening, a crooked polygon
		var sides := 11 if o[4] > 60.0 else 8
		for i in sides:
			var a := TAU * (i + 0.5 * (rnd(i, number) - 0.5)) / sides
			edge.append(Vector2(cos(a), sin(a) * 1.04) * float(o[4]) * (0.88 + 0.22 * rnd(i + 20.0, number)))
		# the wall between the opening and the borders of its field
		var angles := []
		for c in [Vector2(o[0], o[3] - 128.0), Vector2(o[1], o[3] - 128.0), Vector2(o[0], o[3] + 128.0), Vector2(o[1], o[3] + 128.0)]: angles.append(fposmod((c - mid).angle(), TAU))
		for i in 40: angles.append(TAU * i / 40.0)
		angles.sort()
		angles.append(angles[0] + TAU)
		var first := wall.v.size()
		for row in 4:
			for a: float in angles:
				var d := Vector2.from_angle(a)
				var inner := _ray(edge, d)
				var far := minf(((o[1] if d.x > 0 else o[0]) - mid.x) / d.x if absf(d.x) > 1e-5 else 1e9, 128.0 / absf(d.y) if absf(d.y) > 1e-5 else 1e9)
				var l: float = [inner - 3.0, inner + 2.0, minf(inner + 34.0, lerpf(inner, far, 0.6)), far][row]
				var p := mid + d * l
				wall.vert(Vector3(p.x, -p.y, [-40.0, -4.0, 0.0, 0.0][row]), Vector3.BACK if row > 0 else Vector3(-d.x, d.y, 0.3), p, Color([0.45, 0.8, 0.45, 0.22][row], 0, 0))
		wall.grid(first, 4, angles.size(), true)
		# broken rock around it: large flat faces that rise from the depth, lit at the edge and lost in the dark further out
		var cols := 23 if o[4] > 60.0 else 15
		var net := []
		var tints := []
		for row in 6:
			var line := []
			var line2 := []
			for i in cols:
				var a := TAU * (i + 0.5 * (row % 2) + 0.55 * (rnd(i + row * 31.0, number) - 0.5)) / cols
				var d := Vector2.from_angle(a)
				var l := _ray(edge, d) + float([-7, -1, 9, 21, 36, 52][row]) + float([3, 3, 5, 9, 12, 8][row]) * (rnd(i + row * 13.0, number + 4) - 0.5)
				var p := mid + d * l
				line.append(Vector3(p.x, -p.y, float([-46, -6, 9, 7, 0, -9][row]) + float([6, 7, 9, 13, 11, 2][row]) * (rnd(i + row * 57.0, number + 8) - 0.5)))
				line2.append(dark.lerp(lit, [0.0, 0.75, 1.0, 0.75, 0.25, 0.0][row]) * [0.5, 1.0, 1.0, 0.9, 0.7, 0.35][row])
			net.append(line)
			tints.append(line2)
		facets(rock, net, tints, number)
		var round_ := 0.0
		for i in sides: round_ += edge[i].distance_to(edge[(i + 1) % sides])
		for ring: int in [2]:  # single stones in front of it
			var u := 0.0
			var n := 0
			while u < round_:
				var salt := number * 100.0 + ring * 37.0 + n * 7.3
				var w: float = lerpf([18, 20, 26][ring], [36, 46, 50][ring], rnd(salt, 1.0)) * (0.75 if o[4] < 60.0 else 1.0)
				if round_ - u < 12.0: break
				if round_ - u - w < 12.0: w = round_ - u
				var at := _along(edge, u + w * 0.5)
				var p: Vector2 = at[0]
				var out := (-p).normalized().lerp(at[1], 0.6).normalized()  # towards the middle of the opening
				var h: float = lerpf(15, 26, rnd(salt, 2.0)) * (0.8 if o[4] < 60.0 else 1.0)
				var away: float = [2.0, 5.0, 6.0][ring] + 34.0 * rnd(salt, 3.0)
				var q := mid + p - out * away
				var b := Basis(Vector3(-out.y, -out.x, 0), Vector3(out.x, -out.y, 0), Vector3.BACK)
				b = b * Basis(Vector3.BACK, (rnd(salt, 4.0) - 0.5) * 0.5) * Basis.from_scale(Vector3(w * 1.12, h * 1.1, 26))
				var c: Color = [dark, lit, lit.lerp(dark, 0.35)][ring]
				c = c * (0.85 + 0.3 * rnd(salt, 5.0))
				if rnd(salt, 6.0) < 0.55: into(rock, "slab" if ring == 1 else "boulder", int(rnd(salt, 8.0) * 0.999 * KINDS), Transform3D(b, Vector3(q.x, -q.y, [-26.0, 2.0, -1.0][ring])), Color(c, 0), 14)
				u += w
				n += 1
	var out := rock.build(null, look.material("cave_rock"))
	return wall.build(out, look.material("cave_wall"))


## Loose boulders in front of darkness, 256 x 256, repeats. Origin = upper left corner.
static func rubble(look: HdTheme) -> ArrayMesh:
	var m := HdMesh.new()
	var a := look.colour("cave.ring")
	var b := look.colour("cave.ring_dark")
	for j in 9:
		for i in 8:
			var salt := i * 7.0 + j * 31.0
			if rnd(salt, 6.0) < 0.12: continue
			var r := lerpf(9, 21, pow(rnd(salt, 1.0), 1.5))
			var p := Vector2((i + 0.5 * (j % 2) + 0.7 * rnd(salt, 2.0)) * 32.0, (j + 0.7 * rnd(salt, 3.0)) * 28.4)
			var z := lerpf(-24, 0, rnd(salt, 4.0))
			var at := _lying(p, r, 0.0, 0.5, salt)
			at.origin.z = z
			into(m, "boulder", int(rnd(salt, 7.0) * 0.999 * KINDS), at, Color(b.lerp(a, (z + 24.0) / 24.0 * lerpf(0.5, 1.0, rnd(salt, 5.0))), 0), 14)
	var first := m.v.size()
	for q in [[0, 0], [256, 0], [256, -256], [0, -256]]: m.vert(Vector3(q[0], q[1], -26), Vector3.BACK, Vector2.ZERO, Color(0.05, 0.06, 0.10, 0))
	m.quad(first, first + 1, first + 2, first + 3)
	return m.build(null, look.material("cave_rock"))


## Net of points as broken rock: every triangle is a flat face with a light, slightly rounded edge. net: rows of points
## that run around (the last joins the first), tints: a colour for each point.
static func facets(m: HdMesh, net: Array, tints: Array, seed: float, closed := true) -> void:
	var cols: int = net[0].size()
	var faces := []
	var soft := {}  # normal of each point
	for j in net.size() - 1:
		for i in cols if closed else cols - 1:
			var i2 := (i + 1) % cols
			var q := [[j, i], [j, i2], [j + 1, i2], [j + 1, i]]
			var two := [[q[0], q[1], q[2]], [q[0], q[2], q[3]]] if rnd(i * 3.0 + j * 17.0, seed + 21.0) < 0.5 else [[q[0], q[1], q[3]], [q[1], q[2], q[3]]]
			for t in two:
				var a: Vector3 = net[t[0][0]][t[0][1]]
				var b: Vector3 = net[t[1][0]][t[1][1]]
				var c: Vector3 = net[t[2][0]][t[2][1]]
				var n := (b - a).cross(c - a)
				if n.z < 0.0:
					n = -n
					t = [t[0], t[2], t[1]]
				n = n.normalized()
				faces.append([t, n])
				for p in t: soft[p] = soft.get(p, Vector3.ZERO) + n
	for f in faces:
		var t: Array = f[0]
		var p := []
		for k in t: p.append(net[k[0]][k[1]])
		var mid: Vector3 = (p[0] + p[1] + p[2]) / 3.0
		var id := rnd(mid.x * 0.37 + mid.y * 0.91, seed)
		var first := m.v.size()
		for ring in 2:
			for k in 3:
				var at: Vector3 = p[k]
				if ring: at = at.move_toward(mid, minf(1.7, at.distance_to(mid) * 0.35))
				m.vert(at, f[1] if ring else (soft[t[k]] as Vector3).normalized(), Vector2(0.0 if ring else 0.55, id), Color(tints[t[k][0]][t[k][1]], 0))
		m.idx.append_array([first + 3, first + 5, first + 4])
		for k in 3:
			var k2 := (k + 1) % 3
			m.idx.append_array([first + k, first + 3 + k, first + 3 + k2, first + k, first + 3 + k2, first + k2])


## Distance from the middle to a polygon around it in direction d.
static func _ray(edge: PackedVector2Array, d: Vector2) -> float:
	for i in edge.size():
		var hit = Geometry2D.segment_intersects_segment(Vector2.ZERO, d * 1000.0, edge[i], edge[(i + 1) % edge.size()])
		if hit != null: return hit.length()
	return edge[0].length()


## Place and inner normal at length u along a closed polygon.
static func _along(edge: PackedVector2Array, u: float) -> Array:
	for i in edge.size():
		var a := edge[i]
		var b := edge[(i + 1) % edge.size()]
		var l := a.distance_to(b)
		if u <= l or i == edge.size() - 1:
			var d := (b - a) / l
			return [a + d * u, Vector2(-d.y, d.x)]
		u -= l
	return []


## A chamber of the far background layer: spikes that hang down and stand up around an opening where light falls in.
## About 180 x 125, origin = upper middle. far: only a few, wider ones, as a silhouette.
static func chamber(look: HdTheme, seed: int, material: String, far := false) -> ArrayMesh:
	var m := HdMesh.new()
	var c := look.colour("cave.chamber")
	if far:
		for i in 9:
			var x := lerpf(-128, 128, (i + 0.5) / 9.0) + 14.0 * (rnd(i, seed) - 0.5)
			var down := i % 2 == 0
			spike(m, Transform3D(Basis.from_scale(Vector3(1, -1 if down else 1, 1)), Vector3(x, 14.0 if down else -138.0, 0)), 15.0 + 9.0 * rnd(i, seed + 3), 42.0 + 40.0 * rnd(i, seed + 4), seed * 10 + i, c)
		return m.build(null, look.material(material))
	var fill := HdMesh.new()  # the rock between this chamber and the one below
	for q in [[-129, -118], [129, -118], [129, -176], [-129, -176]]: fill.vert(Vector3(q[0], q[1], -9), Vector3.BACK, Vector2(q[0], -q[1]), Color(0.12, 0, 0))
	fill.quad(0, 1, 2, 3)
	var net := []
	var tints := []
	for j in 5:
		var line := []
		var line2 := []
		for i in 13:  # both ends are the same, the chambers stand side by side
			var side := 0.0 if i == 0 or i == 12 else 1.0
			line.append(Vector3(-128.0 + 256.0 * i / 12.0 + 14.0 * side * (rnd(i + j * 19.0, seed) - 0.5) + (6.0 * side if j % 2 else 0.0),
				-114.0 - 16.0 * j + 11.0 * (rnd(i % 12 + j * 7.0, 3.0) - 0.5), [-4, 7, 9, 6, -5][j] + 9.0 * (rnd(i % 12 + j * 23.0, 5.0) - 0.5)))
			line2.append(c * [0.85, 0.75, 0.45, 0.3, 0.2][j])
		net.append(line)
		tints.append(line2)
	facets(m, net, tints, seed, false)
	for i in 7:  # walls at both sides
		var x: float = [-128, -118, -106, 98, 108, 119, 128][i]
		spike(m, Transform3D(Basis.IDENTITY, Vector3(x, -132, 2)), 17.0, 78.0 + 50.0 * rnd(i, seed + 11.0), seed * 20 + 80 + i, c * 0.7)
		spike(m, Transform3D(Basis.from_scale(Vector3(1, -1, 1)), Vector3(x, 12, 0)), 17.0, 70.0 + 50.0 * rnd(i, seed + 12.0), seed * 20 + 90 + i, c * 0.7)
	for i in 12:  # hanging: [x, length] as in the original, the longest a little right of the middle
		var f: Array = [[-84, 46], [-70, 30], [-54, 24], [-41, 34], [-28, 40], [-13, 24], [3, 26], [18, 62], [31, 34], [44, 26], [60, 34], [78, 48]][i]
		spike(m, Transform3D(Basis.from_scale(Vector3(1, -1, 1)), Vector3(f[0], 8.0 - 6.0 * rnd(i, seed), 7.0 * rnd(i, seed + 1.0) - 4.0)), 11.0 + 6.0 * rnd(i, seed + 2.0), f[1] * (0.9 + 0.25 * rnd(i, seed + 3.0)) + 6.0, seed * 20 + i, c * (0.85 + 0.3 * rnd(i, seed + 4.0)))
	for i in 12:
		var f: Array = [[-88, 34], [-74, 44], [-60, 30], [-47, 13], [-34, 9], [-20, 14], [-6, 30], [7, 48], [22, 26], [38, 20], [54, 42], [74, 32]][i]
		spike(m, Transform3D(Basis.IDENTITY, Vector3(f[0], -128.0 + 5.0 * rnd(i, seed + 5.0), 8.0 * rnd(i, seed + 6.0) - 4.0)), 12.0 + 6.0 * rnd(i, seed + 7.0), f[1] * (0.9 + 0.25 * rnd(i, seed + 8.0)) + 6.0, seed * 20 + 50 + i, c * (0.85 + 0.3 * rnd(i, seed + 9.0)))
	return fill.build(m.build(null, look.material(material)), look.material("cave_wall"))


## A boulder of radius r sunk into the front of the rock. out: how much of it looks out.
static func _lying(p: Vector2, r: float, front: float, out: float, salt: float) -> Transform3D:
	var turn := Basis(Vector3.BACK, TAU * rnd(salt, 31.0))
	var size := Vector3(r * lerpf(2.0, 2.9, rnd(salt, 32.0)), r * lerpf(1.5, 2.0, rnd(salt, 33.0)), r * 1.5)
	var tilt := Basis(Vector3.BACK, (rnd(salt, 34.0) - 0.5) * 0.7)
	return Transform3D(tilt * Basis.from_scale(size) * turn, Vector3(p.x, -p.y, front + size.z * (out - 0.5)))


## Straight pieces of the outline in one chunk: [from, to, outward].
static func _runs(ground: HdGround, k: int) -> Array:
	var at := {}
	for c: Vector2i in ground.solid:
		if floori(float(c.x) / HdGround.CHUNK) != k: continue
		for b in ground._own_borders(c):
			if b[0].distance_to(b[1]) < 0.1: continue
			at[[Vector2i((b[0] * 4.0).round()), Vector2i((b[2] * 100.0).round())]] = b
	var ends := {}
	for key in at: ends[[Vector2i((at[key][1] * 4.0).round()), key[1]]] = true
	var out := []
	for key in at:
		if ends.has(key): continue  # not the start of a run
		var b: Array = at[key].duplicate()
		while true:
			var next = at.get([Vector2i((b[1] * 4.0).round()), key[1]])
			if next == null: break
			b[1] = next[1]
		out.append(b)
	return out


## Distance from p to the nearest free place, at most 56 pixels.
static func room(ground: HdGround, p: Vector2) -> float:
	var c := Vector2i((p / 16.0).floor())
	var best := 56.0
	for ring in 4:
		if best < ring * 16.0 - 16.0: break  # nothing nearer further out
		for y in range(-ring, ring + 1):
			for x in range(-ring, ring + 1, 1 if absi(y) == ring else maxi(ring * 2, 1)):
				var q := c + Vector2i(x, y)
				if ground.solid.has(q) and not ground.cut.has(q): continue
				var o := Vector2(q) * 16.0
				best = minf(best, p.distance_to(p.clamp(o, o + Vector2(16, 16))))
	return best
