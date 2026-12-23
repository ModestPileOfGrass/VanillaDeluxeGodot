class_name HdReef
extends RefCounted
## Shapes under water: rock tables like in the original, branching corals, sponges, sea bed, shells. Sizes in background
## pixels, foot at y = 0. mesh names: table1..4, branch1..3, tubes1..2, brain, starfish, shell, bed.

const FLAT := 0.35  # depth of the things in the background layers

var s: HdShapes:
	get: return _owner.get_ref()
var _owner: WeakRef  # they know each other, a plain reference would never be freed


func _init(shapes: HdShapes) -> void:
	_owner = weakref(shapes)


func _c(name: String) -> Color:
	return s.look.colour("colours." + name)


func make(name: String) -> ArrayMesh:
	var number := int(name.right(1)) if name.right(1).is_valid_int() else 1
	var m := HdMesh.new()
	match name.rstrip("0123456789"):
		"table": _table(m, number)
		"branch": _branch(m, number)
		"tubes": _tubes(m, number)
		"brain":
			m.tint = _c("coral_a")
			m.xf.origin.y = 6
			m.add_blob(Vector3(15, 12, 13), 40, 0.07, 2)
		"anemone": _anemone(m)
		"cups": _cups(m, number)
		"starfish": _starfish(m)
		"shell": _shell(m)
		"bed": _bed(m)
		_: return null
	return m.build()


# Bumpy ring: radius with ribs and dents.
func _ring(m: HdMesh, y: float, r: float, seed: float, ribs: float, dent: float, up: float, seg: int) -> void:
	for k in seg + 1:
		var a := TAU * k / seg
		var w := 1.0 + dent * (sin(a * 2.0 + seed) + 0.6 * sin(a * 5.0 - seed * 1.7) + 0.4 * sin(a * 9.0 + seed * 2.3)) + ribs * absf(sin(a * 12.0 + seed))
		m.vert(Vector3(sin(a) * r * w, y, cos(a) * r * w * FLAT), Vector3(sin(a), up, cos(a)), Vector2(a, y))


## A rock pillar with overgrown plates, each with a thick round rim, ribs below and hanging threads.
func _table(m: HdMesh, n: int) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = n * 77
	var seg := 40
	var high: float = [0.0, 132.0, 92.0, 150.0, 70.0][n]
	var first := m.v.size()
	m.tint = _c("reef_rock")
	for i in 15:  # stem, thicker at foot and top
		var t := i / 14.0
		_ring(m, high * (1.0 - t), 10.0 + 9.0 * pow(absf(t - 0.45) * 1.8, 1.6) + 5.0 * t, n + t * 2.5, 0.05, 0.07, 0.0, seg)
	m.grid(first, 15, seg + 1)
	var plates := 3 + n % 2
	for i in plates:
		var y := high * (1.0 - 0.27 * i) - rng.randf_range(0, 5)
		var r := rng.randf_range(19, 34) * (1.0 if i else 1.15)
		var shift := Vector3(rng.randf_range(-10, 10) * (1.0 if i else 0.3), y, rng.randf_range(-2, 3))
		m.xf.origin = shift
		var top: Color = _c(["reef_green", "reef_violet", "reef_green", "coral_b"][(i + n) % 4])
		first = m.v.size()
		var profile := [[0.0, 5.5, 1.0], [0.45, 5.0, 1.0], [0.80, 4.2, 0.9], [0.95, 2.6, 0.5], [1.0, 0.6, 0.0], [0.97, -1.6, -0.5], [0.85, -3.0, -1.0], [0.6, -5.0, -0.8], [0.38, -9.0, -0.4], [0.25, -15.0, -0.1]]
		for j in profile.size():
			var q: Array = profile[j]
			m.tint = top if j < 5 else top.lerp(_c("reef_rock"), minf((j - 4) * 0.3, 1.0))
			_ring(m, q[1] + 1.2 * sin(q[0] * 7.0 + n + i), maxf(r * q[0], 0.1), n * 3.0 + i * 1.9, 0.0 if j < 5 else 0.05, 0.05, q[2] * 1.5, seg)
		m.grid(first, profile.size(), seg + 1)
		for k in 9:  # threads that hang from the rim
			var a := rng.randf_range(-1.5, 1.5)
			var l := rng.randf_range(5, 17)
			m.xf.origin = shift + Vector3(sin(a) * r * 0.93, -0.5, cos(a) * r * 0.93 * FLAT)
			m.tint = top.darkened(0.25)
			m.add_lathe(PackedVector2Array([Vector2(1.5, 0), Vector2(1.1, -l * 0.5), Vector2(1.3, -l * 0.85), Vector2(0.0, -l)]), 7)
	m.xf.origin = Vector3.ZERO


## Antler coral.
func _branch(m: HdMesh, n: int) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = n * 31
	var colour := _c(["coral_a", "coral_b", "coral_c"][n % 3])
	var todo := []
	for i in 4 + n: todo.append([Vector3(rng.randf_range(-6, 6), 0, 0), Vector3(rng.randf_range(-0.7, 0.7), 1, rng.randf_range(-0.3, 0.3)).normalized(), 4.6, rng.randf_range(12, 17), 0])
	while not todo.is_empty():
		var b: Array = todo.pop_back()
		var from: Vector3 = b[0]
		var dir: Vector3 = b[1]
		var l: float = b[3]
		var bend := Vector3(rng.randf_range(-0.25, 0.25), 0.18, 0) * l
		m.tint = colour.darkened(0.30 - 0.14 * b[4])
		s._limb(m, func(t: float) -> Vector3: return from + dir * l * t + bend * t * t, b[2], b[2] * 0.80, 6, 12)
		var end := from + dir * l + bend
		if b[4] < 2:
			for k in 2 + (1 if rng.randf() < 0.2 else 0):
				todo.append([end - dir * b[2] * 0.4, (dir + Vector3(rng.randf_range(-0.9, 0.9), 0.25, rng.randf_range(-0.4, 0.4))).normalized(), b[2] * 0.78, l * rng.randf_range(0.66, 0.9), b[4] + 1])
		else:
			m.tint = colour.lightened(0.22)
			m.xf.origin = end
			m.add_blob(Vector3.ONE * b[2] * 0.98, 12)
			m.xf.origin = Vector3.ZERO


## Tube sponges, open at the top.
func _tubes(m: HdMesh, n: int) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = n * 13
	for i in 5 + n:
		var h := rng.randf_range(12, 34)
		var r := rng.randf_range(3.2, 5.2)
		m.xf = Transform3D(Basis(Vector3.BACK, rng.randf_range(-0.28, 0.28)), Vector3(rng.randf_range(-13, 13), 0, rng.randf_range(-3, 3)))
		m.tint = _c(["coral_b", "reef_violet", "reef_violet", "coral_b", "coral_c"][n]).darkened(rng.randf_range(0.0, 0.2))
		m.add_lathe(PackedVector2Array([Vector2(r * 0.66, h - 6), Vector2(r * 0.72, h - 0.6), Vector2(r * 0.95, h + 0.4), Vector2(r * 1.15, h - 0.6), Vector2(r * 1.06, h - 3), Vector2(r * 0.86, h * 0.5), Vector2(r, 0)]), 18)
	m.xf = Transform3D.IDENTITY


## Groups of tube corals in one tile, like in the original, middle of the lower edge at the origin. Each: x, y of the foot,
## height, radius, lean to the side, lean to the viewer.
const CUPS := {
	1: ["cup_teal", [[-3.5, 0, 6, 1.9, 0.35, 0.3], [1.0, 0, 9, 2.1, -0.05, 0.25], [4.8, 0, 5, 1.7, -0.45, 0.35]]],
	2: ["cup_orange", [[-2.0, -2, 11, 3.6, 0.08, 0.3], [4.5, -2, 6.5, 3.0, -0.35, 0.4]]],
	3: ["cup_orange", [[1.0, -4, 18, 3.8, -0.04, 0.3], [-4.6, -4, 8.5, 2.9, 0.4, 0.4]]],
	4: ["cup_green", [[-3.6, 9, 6, 3.2, 0.25, 1.0], [3.8, 4.5, 6, 3.4, -0.5, 1.0], [-3.8, 2, 5, 2.7, 0.7, 1.0]]],
	5: ["cup_pink", [[-3.4, 7, 7, 2.6, 0.2, 0.95], [2.0, 8.5, 7, 2.8, -0.15, 0.95], [-0.8, 2.0, 6, 2.6, 0.2, 1.05], [4.8, 3.2, 5, 2.2, -0.5, 1.0]]],
	6: ["cup_teal", [[-3.6, 8, 6, 2.6, 0.45, 0.95], [3.0, 3.6, 6, 2.8, -0.35, 1.0], [4.8, 9.4, 4.5, 1.9, -0.3, 1.0]]],
	7: ["cup_orange", [[-4, 6, 8, 3.2, 0.2, 0.6], [4, 7, 7, 2.9, -0.35, 0.7]]]}

func _cups(m: HdMesh, n: int) -> void:
	for c in CUPS[n][1]:
		var tint := _c(CUPS[n][0])
		var h: float = c[2]
		var r: float = c[3]
		m.xf = Transform3D(Basis(Vector3.BACK, c[4]) * Basis(Vector3.RIGHT, c[5]), Vector3(c[0], c[1], 0))
		var line := [[0.0, 0.45, 0.25], [0.55, 0.52, 0.3], [0.66, 0.85, 0.5], [0.74, 0.97, 1.25], [0.92, 1.03, 1.45], [1.10, 0.98, 1.3], [1.12, 0.88, 1.1], [0.98, 0.72, 1.0], [0.88, 0.45, 0.85], [0.92, 0.2, 0.7], [1.0, 0.0, 0.5]]
		for i in line.size() - 1:  # piece by piece, so that the colour can change along it
			var a: Array = line[i]
			var b: Array = line[i + 1]
			var first := m.v.size()
			for e in 2:
				var q: Array = b if e else a
				var before: Array = line[maxi(i + e - 1, 0)]
				var after: Array = line[mini(i + e + 1, line.size() - 1)]
				var t := Vector2((after[0] - before[0]) * r, (after[1] - before[1]) * h).normalized()
				for k in 19:
					var w := TAU * k / 18.0
					m.vert(Vector3(sin(w) * q[0] * r, q[1] * h, cos(w) * q[0] * r), Vector3(t.y * sin(w), -t.x, t.y * cos(w)), Vector2(w, q[1]), tint * q[2])
			m.grid(first, 2, 19)
	m.xf = Transform3D.IDENTITY


## Sea anemone, 32 wide, 36 high with its foot.
func _anemone(m: HdMesh) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = 5
	var foot := _c("coral_a").lerp(_c("reef_violet"), 0.45)
	var line := [[7.0, 9.5, 0.6], [11.5, 9.2, 1.1], [12.9, 7.6, 1.1], [12.4, 6.0, 0.75], [11.6, 5.4, 0.7], [12.2, 4.2, 1.0], [11.6, 2.6, 0.75], [10.9, 2.0, 0.7], [11.4, 0.8, 0.95], [10.8, -1.0, 0.7], [10.2, -4.0, 0.5]]
	var first := m.v.size()
	for i in line.size():
		var t := (Vector2(line[mini(i + 1, line.size() - 1)][0], line[mini(i + 1, line.size() - 1)][1]) - Vector2(line[maxi(i - 1, 0)][0], line[maxi(i - 1, 0)][1])).normalized()
		for k in 37:
			var w := TAU * k / 36.0
			m.vert(Vector3(sin(w) * line[i][0], line[i][1], cos(w) * line[i][0] * 0.8), Vector3(-t.y * sin(w), t.x, -t.y * cos(w)), Vector2.ZERO, foot * Color(line[i][2], line[i][2], line[i][2]))
	m.grid(first, line.size(), 37)
	for i in 70:
		var r := sqrt((i + 0.5) / 70.0)
		var a := i * 2.399963
		var from := Vector3(cos(a) * r * 9.5, 7, sin(a) * r * 6.0)
		var reach := Vector3(cos(a) * r * 8.0 + rng.randf_range(-2, 2), rng.randf_range(15, 21) * (1.0 - 0.35 * r * r), sin(a) * r * 5.0)
		m.tint = _c("reef_violet").lerp(_c("coral_a"), 0.35 + 0.4 * rng.randf())
		s._limb(m, func(t: float) -> Vector3: return from + reach * t + Vector3(sin(a) * 1.6 * sin(t * PI), 0, 0), 1.45, 1.05, 5, 8)
		m.tint = _c("coral_a").lightened(0.45)
		m.xf.origin = from + reach
		m.add_blob(Vector3.ONE * 1.5, 9)
		m.xf.origin = Vector3.ZERO


func _starfish(m: HdMesh) -> void:
	m.tint = _c("coral_b")
	m.xf.basis = Basis(Vector3.RIGHT, -1.0)
	for i in 5:
		var a := TAU * i / 5.0
		m.add_stroke(PackedVector2Array([Vector2.ZERO, Vector2.from_angle(a) * 3.5, Vector2.from_angle(a + 0.12) * 6.5]), 2.6, 1.8, 0.85)


func _shell(m: HdMesh) -> void:
	m.tint = _c("shell")
	var first := m.v.size()
	for j in 7:
		var t := j / 6.0
		for k in 25:
			var a := lerpf(-1.25, 1.25, k / 24.0)
			var rib := 1.0 + 0.05 * cos(k * PI * 0.75)
			m.vert(Vector3(sin(a) * 7.0 * t * rib, 0.6 + cos(a) * 7.5 * t * rib * 0.8, 3.0 * sin(t * PI * 0.8)), Vector3(sin(a) * 0.5, 0.6, 1.0 + 0.4 * sin(k * PI * 0.75)), Vector2(a, t))
	m.grid(first, 7, 25)


## Sea bed: soft dunes, 1024 wide, repeats. The surface leads from the horizon at y = 0 down towards the viewer.
func _bed(m: HdMesh) -> void:
	m.tint = _c("sand")
	var cols := 128
	for j in 9:
		var t := j / 8.0
		for i in cols + 1:
			var a := TAU * i / cols
			var y := 5.0 * sin(a * 3.0) + 3.0 * sin(a * 7.0 + 1.0) + 1.6 * sin(a * 13.0 + 2.0)
			var slope := (15.0 * cos(a * 3.0) + 21.0 * cos(a * 7.0 + 1.0) + 20.8 * cos(a * 13.0 + 2.0)) * TAU / 1024.0
			m.vert(Vector3(i * 1024.0 / cols - 512.0, y * (1.0 - t * 0.5) - 90.0 * t * t, 34.0 * t), Vector3(-slope, 0.9 - 0.45 * t, 0.35 + t * 0.6), Vector2(i, j))
	m.grid(0, 9, cols + 1)
