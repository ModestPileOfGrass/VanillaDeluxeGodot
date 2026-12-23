class_name HdMesh
extends RefCounted
## Builds the shapes of the Deluxe scenery in code. 1 unit = 1 DS pixel, y up, z towards the camera.
## Collect parts with the add_ functions, then call build().

var v := PackedVector3Array()
var n := PackedVector3Array()
var uv := PackedVector2Array()
var col := PackedColorArray()
var idx := PackedInt32Array()
var tint := Color.WHITE  ## vertex colour of the next parts
var xf := Transform3D.IDENTITY:  ## placement of the next parts
	set(t):
		xf = t
		_nb = t.basis.inverse().transposed()
var _nb := Basis.IDENTITY
var uv_all = null  ## Vector2: the same UV for all next vertices


func vert(p: Vector3, normal: Vector3, t := Vector2.ZERO, c := tint) -> int:
	v.append(xf * p)
	n.append((_nb * normal).normalized())
	uv.append(t if uv_all == null else uv_all)
	col.append(c)
	return v.size() - 1


## Corners in the order top left, top right, bottom right, bottom left, seen from outside.
func quad(a: int, b: int, c: int, d: int) -> void:
	idx.append_array([a, b, c, a, c, d])


## Joins a grid of rows * cols vertices that starts at first. flip turns the faces over.
func grid(first: int, rows: int, cols: int, flip := false) -> void:
	for r in rows - 1:
		for c in cols - 1:
			var a := first + r * cols + c
			if flip:
				quad(a + 1, a, a + cols, a + cols + 1)
			else:
				quad(a, a + 1, a + cols + 1, a + cols)


## Box with round edges, centred on 0. seg = steps per edge.
func add_round_box(size: Vector3, r: float, seg := 3, puff := 0.0) -> void:
	r = minf(r, minf(size.x, minf(size.y, size.z)) * 0.5)
	var h := size * 0.5 - Vector3.ONE * r
	var steps := PackedFloat32Array()
	for i in seg + 1:
		steps.append(-1.0 + float(i) / seg)  # -1..0: first edge
	for face in 6:
		var axis := face >> 1
		var s := 1.0 if face & 1 else -1.0
		var u := (axis + 1) % 3
		var w := (axis + 2) % 3
		var pts := []  # position along the side and the direction it leans
		for i in seg + 1: pts.append([-1.0, steps[i]])
		if puff > 0.0:
			for i in range(1, 4): pts.append([-1.0 + i * 0.5, 0.0])
		for i in seg + 1: pts.append([1.0, float(i) / seg])
		var m := pts.size()
		var first := v.size()
		for j in m:
			for i in m:
				var core := Vector3.ZERO
				core[axis] = s * h[axis]
				core[u] = pts[i][0] * h[u]
				core[w] = pts[j][0] * h[w]
				var d := Vector3.ZERO
				d[axis] = s
				d[u] = tan(pts[i][1] * PI / 4)
				d[w] = tan(pts[j][1] * PI / 4)
				d = d.normalized()
				var p := core + d * r
				if puff > 0.0:
					var bulge := (1.0 - pow(absf(pts[i][0]), 2.0)) * (1.0 - pow(absf(pts[j][0]), 2.0))
					p[axis] += s * puff * bulge
				vert(p, d, Vector2(p[u] / size[u] + 0.5, 0.5 - p[w] / size[w]))
		grid(first, m, m, s > 0)


## Turns a profile (x = radius, y = height, from top to bottom) around the y axis. Angles in radians, 0 = towards +z.
func add_lathe(profile: PackedVector2Array, seg := 24, from := 0.0, to := TAU, smooth := 0.5) -> void:
	# split the profile where it has a hard corner, so round parts are smooth and corners stay sharp
	var pts := PackedVector2Array()
	var nor := PackedVector2Array()
	for i in profile.size() - 1:
		var a := profile[i]
		var b := profile[i + 1]
		var e := (b - a).normalized()
		var here := Vector2(-e.y, e.x)
		var na := here
		var nb := here
		if i > 0:
			var q := (a - profile[i - 1]).normalized()
			if q.dot(e) > smooth: na = (here + Vector2(-q.y, q.x)).normalized()
		if i + 2 < profile.size():
			var q := (profile[i + 2] - b).normalized()
			if q.dot(e) > smooth: nb = (here + Vector2(-q.y, q.x)).normalized()
		pts.append_array([a, b])
		nor.append_array([na, nb])
	for k in range(0, pts.size(), 2):
		var first := v.size()
		for r in 2:
			for s in seg + 1:
				var t := lerpf(from, to, float(s) / seg)
				var d := Vector3(sin(t), 0, cos(t))
				vert(d * pts[k + r].x + Vector3.UP * pts[k + r].y, d * nor[k + r].x + Vector3.UP * nor[k + r].y,
					Vector2(float(s) / seg, pts[k + r].y))
		grid(first, 2, seg + 1)


## Ball, squashed by size (radius per axis). lump = height of the bumps.
func add_blob(size: Vector3, seg := 16, lump := 0.0, seed := 0) -> void:
	var rows := maxi(4, seg / 2) + 1
	var first := v.size()
	for r in rows:
		var a := PI * r / (rows - 1)
		for s in seg + 1:
			var b := TAU * s / seg
			var d := Vector3(sin(a) * sin(b), cos(a), sin(a) * cos(b))
			var k := 1.0
			if lump > 0.0:
				k += lump * (sin(d.x * 5.1 + seed) * sin(d.y * 4.7 + seed * 1.7) * cos(d.z * 5.3 + seed * 0.6))
			vert(d * size * k, d / size, Vector2(float(s) / seg, float(r) / (rows - 1)))
	grid(first, rows, seg + 1)


## A rounded bar along a line of points (in the x-y plane), wide x deep, for signs and marks.
func add_stroke(line: PackedVector2Array, wide: float, deep: float, r: float, cap := true) -> void:
	var ring := []  # cross section: offset across the line, z
	var hw := wide * 0.5 - r
	var hd := deep * 0.5 - r
	for q in 4:
		for i in 4:
			var a := PI / 2 * q + PI / 6 * i
			var c := Vector2([hw, -hw, -hw, hw][q], [hd, hd, -hd, -hd][q])
			ring.append([c + Vector2(cos(a), sin(a)) * r, Vector2(cos(a), sin(a))])
	ring.append(ring[0])
	var first := v.size()
	var stations := []
	for i in line.size():
		var d := (line[mini(i + 1, line.size() - 1)] - line[maxi(i - 1, 0)]).normalized()
		var side := Vector2(-d.y, d.x)
		stations.append([line[i], side, d])
	for s in stations:
		for k in ring:
			var o: Vector2 = s[0] + s[1] * k[0].x
			var m: Vector2 = s[1] * k[1].x
			vert(Vector3(o.x, o.y, k[0].y), Vector3(m.x, m.y, k[1].y))
	grid(first, stations.size(), ring.size(), true)
	if cap:
		for e in 2:
			var s = stations[0] if e == 0 else stations[-1]
			var m := Vector3(s[2].x, s[2].y, 0) * (-1.0 if e == 0 else 1.0)
			var c := vert(Vector3(s[0].x, s[0].y, 0), m)
			var f := v.size()
			for k in ring:
				var o: Vector2 = s[0] + s[1] * k[0].x
				vert(Vector3(o.x, o.y, k[0].y), m)
			for i in ring.size() - 1:
				if e == 0: idx.append_array([c, f + i, f + i + 1])
				else: idx.append_array([c, f + i + 1, f + i])


## Flat convex shape with thickness and round edges. Points counter clockwise, x-y plane, front at z = deep / 2.
func add_plate(shape: PackedVector2Array, deep: float, r: float, seg := 2) -> void:
	var m := shape.size()
	var out := PackedVector2Array()  # outward direction at each corner
	for i in m:
		var a := (shape[i] - shape[posmod(i - 1, m)]).normalized()
		var b := (shape[(i + 1) % m] - shape[i]).normalized()
		var o := Vector2(a.y + b.y, -a.x - b.x).normalized()
		out.append(o / maxf(0.4, o.dot(Vector2(a.y, -a.x))))
	var rows := []
	for i in seg + 1:
		var t := PI / 2 * i / seg
		rows.append([deep / 2 - r + r * cos(t), r - r * sin(t), cos(t), sin(t)])
	for i in seg + 1:
		var t := PI / 2 * i / seg
		rows.append([-deep / 2 + r - r * sin(t), r - r * cos(t), -sin(t), cos(t)])
	var first := v.size()
	for q in rows:
		for i in m + 1:
			var k := i % m
			var p: Vector2 = shape[k] - out[k] * q[1]
			vert(Vector3(p.x, p.y, q[0]), Vector3(out[k].x * q[3], out[k].y * q[3], q[2]), p)
	grid(first, rows.size(), m + 1)
	for face in 2:
		var f := v.size()
		for i in m:
			var p := shape[i] - out[i] * r
			vert(Vector3(p.x, p.y, deep / 2 if face == 0 else -deep / 2), Vector3(0, 0, 1 if face == 0 else -1), p)
		for i in range(1, m - 1):
			if face == 0: idx.append_array([f, f + i + 1, f + i])
			else: idx.append_array([f, f + i, f + i + 1])


func is_empty() -> bool:
	return idx.is_empty()


## Threads that build something nobody waits for yet. Every new mesh costs the next picture some time, however it was made, so they
## make a pause after each one, until the player wants to go there.
static var patient := {}   # thread id -> [who is waited for: area -> true, area]

static var _lock := Mutex.new()

static func set_patient(who = null) -> void:   # for the thread that calls it, null = no longer
	_lock.lock()
	if who == null: patient.erase(OS.get_thread_caller_id())
	else: patient[OS.get_thread_caller_id()] = who
	_lock.unlock()


static func take_turns() -> void:
	_lock.lock()
	var p = patient.get(OS.get_thread_caller_id())
	_lock.unlock()
	if p != null and not p[0].get(p[1], false): OS.delay_msec(14)


func build(mesh: ArrayMesh = null, material: Material = null) -> ArrayMesh:
	var made := _build(mesh, material)
	take_turns()
	return made


func _build(mesh: ArrayMesh, material: Material) -> ArrayMesh:
	if mesh == null: mesh = ArrayMesh.new()
	if idx.is_empty(): return mesh
	var a := []
	a.resize(Mesh.ARRAY_MAX)
	a[Mesh.ARRAY_VERTEX] = v
	a[Mesh.ARRAY_NORMAL] = n
	a[Mesh.ARRAY_TEX_UV] = uv
	a[Mesh.ARRAY_COLOR] = col
	a[Mesh.ARRAY_INDEX] = idx
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)
	if material: mesh.surface_set_material(mesh.get_surface_count() - 1, material)
	return mesh
