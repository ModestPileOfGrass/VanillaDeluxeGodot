extends RefCounted
## Scenery of Worlds 2 to 8 for the background layers: dunes, pyramids, palms, pines, dead trees, rock needles, lava, pipes,
## wooden halls. Sizes in background pixels. Used by HdBackground: make(item) reads the sizes from the theme's list.
## Colours: item.colour, item.colour2 = names in "colours" of the theme.

const HdRock := preload("hd_rock.gd")
const NAMES := ["ridge", "pyramid", "palm", "pine", "thorn", "needle", "crag", "pipe", "wheel", "gauge", "lava_fall", "wood_beam",
	"pane_wall", "ghost_window", "basalt", "ice_dome", "toad_column", "rock_shelf", "vines", "sun_flower"]

var s: HdShapes


func _init(shapes: HdShapes) -> void:
	s = shapes


func _c(item: Dictionary, key := "colour") -> Color:
	return s.look.colour("colours." + str(item.get(key, "far_ground")), Color(0.6, 0.6, 0.6))


func make(item: Dictionary) -> ArrayMesh:
	var m := HdMesh.new()
	m.uv_all = null
	call("_" + item.shape, m, item, float(item.get("w", 40)), float(item.get("h", 100)), int(item.get("seed", 1)))
	return m.build(null, s.look.material(item.get("look", "wild")))


# Soft hills or dunes, w wide, repeat without a seam. amp: height of the waves, sharp: 0 round, 1 with a crest like dunes.
func _ridge(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	var amp: float = i.get("amp", 20.0)
	var sharp: float = i.get("sharp", 0.0)
	var n: int = i.get("waves", 3)
	var cols := 72
	var top := func(x: float) -> float:
		var y := 0.0
		for k in 3:
			var a := TAU * (n + k * 2 - (1 if k == 2 else 0)) * x / w + seed * 1.7 * (k + 1)
			y += lerpf(sin(a), 1.0 - 2.0 * absf(fposmod(a / TAU, 1.0) * 2.0 - 1.0), sharp * 0.8) * amp * [0.55, 0.28, 0.17][k]
		return y
	var a := _c(i)
	var b := _c(i, "colour2")
	var rows := [[0.0, 0.0], [2.0, 5.0], [7.0, 11.0], [18.0, 18.0], [40.0, 24.0], [h, 28.0]]
	for r in rows.size():
		for k in cols + 1:
			var x := w * k / cols
			var y: float = top.call(x) * (1.0 - float(r) / rows.size() * 0.5)
			var slope: float = (top.call(x + 1.0) - top.call(x - 1.0)) * 0.5
			m.vert(Vector3(x, y - rows[r][0], rows[r][1]), Vector3(-slope * 1.6, 1.0 - 0.16 * r, 0.35 + 0.22 * r), Vector2(x, r), a.lerp(b, clampf(r / 5.0, 0, 1)))
	m.grid(0, rows.size(), cols + 1)


# Stepped courses, turned a little so that a lit and a shaded side are seen. Foot at y = 0.
func _pyramid(m: HdMesh, i: Dictionary, w: float, h: float, _seed: int) -> void:
	var step: float = i.get("step", 7.0)
	var n := int(h / step)
	var turn := 0.52
	for k in n:
		var r0 := w * 0.5 * (1.0 - float(k) / n) / (cos(turn) + sin(turn)) * 1.02
		var y := k * step
		for side in 2:
			var a := turn - PI / 2 * side
			var out := Vector3(sin(a), 0, cos(a))
			var along := Vector3(cos(a), 0, -sin(a))
			var tone := _c(i, "colour" if side else "colour2").darkened(0.10 * HdRock.rnd(k, side))
			var bricks := maxi(1, int(r0 * 2.0 / 16.0))
			for q in bricks:  # every stone with its own tone and a small gap
				var x0 := -r0 + 2.0 * r0 * q / bricks + (0.35 if bricks > 1 else 0.0)
				var x1 := -r0 + 2.0 * r0 * (q + 1) / bricks - (0.35 if bricks > 1 else 0.0)
				var c := tone * (0.92 + 0.16 * HdRock.rnd(q + k * 7.0, side + 3.0))
				var p := out * r0
				var f := func(x: float, yy: float, d: float) -> Vector3: return p + out * d + along * x + Vector3(0, yy, 0)
				m.quad(m.vert(f.call(x0, y + step - 0.8, -0.5), (out + Vector3.UP).normalized(), Vector2.ZERO, c * 1.15), m.vert(f.call(x1, y + step - 0.8, -0.5), (out + Vector3.UP).normalized(), Vector2.ZERO, c * 1.15), m.vert(f.call(x1, y, 0), out, Vector2.ZERO, c), m.vert(f.call(x0, y, 0), out, Vector2.ZERO, c))
			var t := out * r0
			var u := Vector3.UP
			var back := out * (r0 - 6.0)
			m.quad(m.vert(back + along * -r0 + u * (y + step), u, Vector2.ZERO, tone * 1.2), m.vert(back + along * r0 + u * (y + step), u, Vector2.ZERO, tone * 1.2), m.vert(t + along * r0 + u * (y + step - 0.8), u, Vector2.ZERO, tone * 1.2), m.vert(t + along * -r0 + u * (y + step - 0.8), u, Vector2.ZERO, tone * 1.2))


# Palm, h high, foot at y = 0. w = reach of the leaves.
func _palm(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	palm(m, h, w * 0.5, seed, _c(i), _c(i, "colour2"), s)


static func palm(m: HdMesh, h: float, reach: float, seed: int, leaf: Color, bark: Color, s: HdShapes) -> void:
	var lean := h * 0.10 * (1.0 if seed % 2 else -1.0)
	var path := func(t: float) -> Vector3: return Vector3(lean * sin(t * PI * 0.8), h * t, 0)
	var r := maxf(h * 0.040, 2.6)
	var n := int(h / 6.0)
	for k in n:  # rings of old leaves
		m.xf = Transform3D(Basis.IDENTITY, path.call(float(k) / n))
		m.tint = bark * (0.85 + 0.2 * HdRock.rnd(k, seed))
		var a := r * lerpf(1.35, 0.85, float(k) / n)
		m.add_lathe(PackedVector2Array([Vector2(a * 0.86, 6.6), Vector2(a * 1.12, 5.6), Vector2(a * 0.95, 2.0), Vector2(a * 0.86, 0)]), 14)
	var top: Vector3 = path.call(1.0)
	m.xf = Transform3D.IDENTITY
	for k in 11:
		var a := TAU * (k + 0.35 * HdRock.rnd(k, seed)) / 11.0
		var dir := Vector3(cos(a), 0, sin(a) * 0.75)
		var l := reach * lerpf(0.8, 1.1, HdRock.rnd(k, seed + 2.0))
		var up := lerpf(0.25, 0.75, HdRock.rnd(k, seed + 4.0))
		var side := dir.cross(Vector3.UP).normalized()
		var first := m.v.size()
		var rows := 13
		for j in rows:  # one leaf: a bent strip with a ridge and a toothed edge
			var t := float(j) / (rows - 1)
			var p := top + dir * l * t + Vector3(0, l * (up * t - (0.55 + up) * t * t), 0)
			var wide := reach * 0.17 * sin(PI * pow(t, 0.55)) * (1.0 if j % 2 else 0.62) + 0.15
			var c := leaf * lerpf(0.55, 1.15, t) * (0.9 + 0.2 * HdRock.rnd(k, 7.0))
			m.vert(p - side * wide - Vector3(0, wide * 0.55, 0), (Vector3.UP - side * 0.7).normalized(), Vector2(0, t), c * 0.8)
			m.vert(p, (Vector3.UP + dir * t).normalized(), Vector2(0.5, t), c * 1.1)
			m.vert(p + side * wide - Vector3(0, wide * 0.55, 0), (Vector3.UP + side * 0.7).normalized(), Vector2(1, t), c * 0.8)
		m.grid(first, rows, 3)
		m.grid(first, rows, 3, true)
	for k in 3:
		m.xf.origin = top + Vector3((k - 1) * r * 0.9, -r * 0.8, r * 0.9)
		m.tint = bark * 0.55
		m.add_blob(Vector3.ONE * r * 0.75, 12)
	m.xf = Transform3D.IDENTITY


# Pine with snow (colour2) on its branches. h high, w wide.
func _pine(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	var leaf := _c(i)
	var snow := _c(i, "colour2")
	var tiers := 7
	m.tint = s.look.colour("colours.bark")
	m.add_lathe(PackedVector2Array([Vector2(w * 0.05, h * 0.15), Vector2(w * 0.07, 0)]), 10)
	for k in tiers:
		var t := float(k) / tiers
		var y0 := h * (0.05 + 0.95 * t * 0.93)
		var r := w * 0.5 * pow(1.0 - t, 0.85) + 1.5
		var high := h * 0.27 * (1.0 - t * 0.35)
		var first := m.v.size()
		var seg := 40
		var rows := [[0.05, 1.0, 1.0, 0.0], [0.45, 0.56, 1.0, 0.05], [0.80, 0.20, 0.95, 0.4], [1.0, 0.0, 0.75, 1.0], [0.95, -0.03, 0.0, 1.0], [0.4, 0.10, 0.0, 0.8]]
		for q in rows:
			for a0 in seg + 1:
				var a := TAU * a0 / seg
				var teeth: float = absf(sin(a * 5.0 + k * 1.3 + seed)) * q[3]
				var rr: float = r * q[0] * (1.0 - 0.16 * teeth)
				var c: Color = snow.lerp(leaf, clampf((q[0] - 0.42) * 2.6 + 0.35 * sin(a * 7.0 + k), 0.0, 1.0)) if q[2] > 0.0 else leaf * (0.7 if q[0] > 0.5 else 0.45)
				m.vert(Vector3(sin(a) * rr, y0 + high * q[1] - teeth * r * 0.05, cos(a) * rr * 0.5), Vector3(sin(a), 0.75 if q[2] > 0.0 else -0.6, cos(a)), Vector2(a, q[0]), c)
		m.grid(first, rows.size(), seg + 1)


# Dead tree with bare, pointed branches and a thick foot. h high.
func _thorn(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	var c := _c(i)
	var tip := _c(i, "colour2")
	var rng := RandomNumberGenerator.new()
	rng.seed = seed * 17
	var todo := [[Vector3.ZERO, Vector3(rng.randf_range(-0.12, 0.12), 1, 0).normalized(), w * 0.20, h * 0.42, 0]]
	while not todo.is_empty():
		var b: Array = todo.pop_back()
		var from: Vector3 = b[0]
		var dir: Vector3 = b[1]
		var l: float = b[3]
		var bend := Vector3(rng.randf_range(-0.35, 0.35), 0.12, 0) * l
		var last: bool = b[4] >= 3
		m.tint = c.lerp(tip, clampf(b[4] * 0.33, 0, 1))
		var foot: float = 1.9 if b[4] == 0 else 1.0
		s._limb(m, func(t: float) -> Vector3: return from + dir * l * t + bend * sin(t * PI * 0.9) * 0.5, b[2] * foot, 0.25 if last else b[2] * 0.55, 8, 10)
		if last: continue
		var end := from + dir * l + bend * sin(PI * 0.9) * 0.5
		for k in 2 + (1 if b[4] < 2 and rng.randf() < 0.6 else 0):
			var side := (-1.0 if k % 2 else 1.0) * rng.randf_range(0.35, 1.15)
			todo.append([end - dir * b[2] * 0.3, (dir + Vector3(side, 0.15, rng.randf_range(-0.2, 0.2))).normalized(), b[2] * 0.52, l * rng.randf_range(0.55, 0.8), b[4] + 1])


# Tall rock with belts of wear, foot at y = 0.
func _needle(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	var c := _c(i)
	var tip := _c(i, "colour2")
	var seg := 36
	var rows := 34
	for j in rows + 1:
		var t := float(j) / rows
		var r := w * 0.5 * (lerpf(1.0, 0.30, pow(t, 0.85)))
		if t > 0.94: r *= sqrt(maxf(0.0, 1.0 - pow((t - 0.94) / 0.062, 2.0))) * 0.75 + 0.2
		var belt := absf(fposmod(t * h / 13.0 + 0.25 * sin(seed), 1.0) - 0.5) * 2.0
		r *= 1.0 - 0.05 * smoothstep(0.75, 1.0, belt)
		for k in seg + 1:
			var a := TAU * k / seg
			var rib := pow(absf(sin(a * 6.0 + seed + t * 1.3)), 0.6)
			var rr := r * (0.93 + 0.09 * rib)
			var col := c * (0.72 + 0.34 * rib) * (1.0 - 0.28 * smoothstep(0.8, 1.0, belt))
			m.vert(Vector3(sin(a) * rr, h * t, cos(a) * rr * 0.6), Vector3(sin(a + 0.35 * cos(a * 6.0 + seed)), 0.22 + (0.8 if t > 0.94 else 0.0), cos(a)), Vector2(0, 0.5), col.lerp(tip, smoothstep(0.86, 0.97, t)))
	m.grid(0, rows + 1, seg + 1, true)


# Broken rock that leans to one side.
func _crag(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	var lean: float = i.get("lean", 0.5)
	var c := _c(i)
	for k in 5:
		var q := float(k) / 4.0
		var b := Basis(Vector3.BACK, -lean * lerpf(0.4, 1.25, HdRock.rnd(k, seed)))
		HdRock.spike(m, Transform3D(b, Vector3((q - 0.5) * w * 0.7, -4, 6.0 * HdRock.rnd(k, seed + 1.0) - 3.0)), w * lerpf(0.20, 0.30, HdRock.rnd(k, seed + 2.0)), h * lerpf(0.45, 1.0, HdRock.rnd(k, seed + 3.0)), seed * 9 + k, c * (0.85 + 0.3 * HdRock.rnd(k, seed + 4.0)))


# Pipe from the origin to the right (w) or, with "up", upwards (h). r = radius. Rings every 64 pixels.
func _pipe(m: HdMesh, i: Dictionary, w: float, h: float, _seed: int) -> void:
	var up: bool = i.get("up", false)
	var r: float = i.get("r", 9.0)
	var l := h if up else w
	m.tint = _c(i)
	m.xf.basis = Basis.IDENTITY if up else Basis(Vector3.BACK, -PI / 2)
	m.add_lathe(PackedVector2Array([Vector2(r, l), Vector2(r, 0)]), 24)
	var y := 0.0
	while y <= l + 0.1:
		m.add_lathe(PackedVector2Array([Vector2(r, y + r * 0.45), Vector2(r * 1.22, y + r * 0.38), Vector2(r * 1.25, y), Vector2(r * 1.22, y - r * 0.38), Vector2(r, y - r * 0.45)]), 24)
		y += 64.0


# Hand wheel, r = radius.
func _wheel(m: HdMesh, i: Dictionary, _w: float, _h: float, _seed: int) -> void:
	var r: float = i.get("r", 12.0)
	var ring := PackedVector2Array()
	for k in 11: ring.append(Vector2(r + cos(TAU * k / 10.0) * r * 0.13, sin(TAU * k / 10.0) * r * 0.13))
	m.tint = _c(i)
	m.xf.basis = Basis(Vector3.RIGHT, PI / 2)
	m.add_lathe(ring, 36)
	for k in 3:
		m.xf = Transform3D(Basis(Vector3.BACK, PI * k / 3.0), Vector3.ZERO)
		m.add_round_box(Vector3(r * 2.0, r * 0.16, r * 0.14), r * 0.05, 1)
	m.xf = Transform3D.IDENTITY
	m.add_blob(Vector3(r * 0.24, r * 0.24, r * 0.22), 14)


func _gauge(m: HdMesh, i: Dictionary, _w: float, _h: float, _seed: int) -> void:
	var r: float = i.get("r", 7.0)
	m.xf.basis = Basis(Vector3.RIGHT, PI / 2)
	m.tint = _c(i)
	m.add_lathe(PackedVector2Array([Vector2(r * 0.8, r * 0.4), Vector2(r, r * 0.45), Vector2(r * 1.05, 0)]), 28)
	m.tint = _c(i, "colour2")
	m.add_lathe(PackedVector2Array([Vector2(0, r * 0.3), Vector2(r * 0.84, r * 0.3)]), 28)
	m.xf = Transform3D(Basis(Vector3.BACK, 0.7), Vector3(0, 0, r * 0.36))
	m.tint = Color(0.7, 0.1, 0.08)
	m.add_round_box(Vector3(r * 0.10, r * 1.1, r * 0.06), 0.02, 1)


# Falling lava, upper middle at the origin. Shader: lava.
func _lava_fall(m: HdMesh, _i: Dictionary, w: float, h: float, _seed: int) -> void:
	var seg := 8
	for j in 2:
		for k in seg + 1:
			var a := PI * k / seg - PI / 2
			m.vert(Vector3(sin(a) * w * 0.5, -h * j, cos(a) * w * 0.18), Vector3(sin(a), 0, cos(a)), Vector2((float(k) / seg - 0.5) * w, h * j), Color(w, h, 0))
	m.grid(0, 2, seg + 1)


# Wooden beam between two points: x0, y0, x1, y1 relative to the item, thick.
func _wood_beam(m: HdMesh, i: Dictionary, _w: float, _h: float, seed: int) -> void:
	for q in i.beams:
		var a := Vector2(q[0], -q[1])
		var b := Vector2(q[2], -q[3])
		m.tint = _c(i) * (0.88 + 0.2 * HdRock.rnd(q[0] + q[1], seed))
		m.xf = Transform3D(Basis(Vector3.BACK, (b - a).angle()), Vector3((a + b).x * 0.5, (a + b).y * 0.5, float(q[5]) if q.size() > 5 else 0.0))
		m.add_round_box(Vector3(a.distance_to(b), q[4], q[4] * 0.8), 0.9, 2)


# Wall of boards w x h, upper left corner at the origin.
func _pane_wall(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	var board: float = i.get("board", 16.0)
	var n := int(w / board)
	for k in n:
		m.tint = _c(i) * (0.85 + 0.28 * HdRock.rnd(k, seed))
		m.xf.origin = Vector3((k + 0.5) * board, -h * 0.5, 0.6 * HdRock.rnd(k, seed + 1.0))
		m.add_round_box(Vector3(board - 0.7, h, 5), 0.8, 1)


# High window with bars and moonlight behind it, w x h, middle of the lower edge at the origin.
func _ghost_window(m: HdMesh, i: Dictionary, w: float, h: float, _seed: int) -> void:
	var glass := _c(i, "colour2")
	var f := m.v.size()
	for q in [[-0.5, 1.0, 1.25], [0.5, 1.0, 1.25], [0.5, 0.0, 0.75], [-0.5, 0.0, 0.75]]: m.vert(Vector3(q[0] * w, q[1] * h, 0.5), Vector3.BACK, Vector2(9, 0), Color(glass * q[2], 1.0))
	m.quad(f, f + 1, f + 2, f + 3)
	m.tint = _c(i)
	for x: float in [-0.5, -0.17, 0.17, 0.5]:
		m.xf.origin = Vector3(x * w, h * 0.5, 2)
		m.add_round_box(Vector3(5.0 if absf(x) > 0.4 else 1.8, h + 5, 4), 0.7, 2)
	for y: float in [0.0, 0.3, 0.62, 1.0]:
		m.xf.origin = Vector3(0, y * h, 2)
		m.add_round_box(Vector3(w + 5, 5.0 if y == 0.0 or y == 1.0 else 1.8, 4), 0.7, 2)


# Wall of rock columns side by side, w wide, upper edge uneven, h high. Upper left corner at the origin.
func _basalt(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	var n := int(w / float(i.get("board", 13.0)))
	var c := _c(i)
	var top := _c(i, "colour2")
	var step: float = i.get("amp", 10.0)
	for k in n:
		var x := (k + 0.5) * w / n
		var r := w / n * lerpf(0.55, 0.72, HdRock.rnd(k, seed))
		var y := -step * HdRock.rnd(floorf(k / 3.0), seed + 1.0) - step * 0.35 * HdRock.rnd(k, seed + 2.0)
		var tone := c * (0.78 + 0.4 * HdRock.rnd(k, seed + 3.0))
		m.xf.origin = Vector3(x, y, -3.0 * HdRock.rnd(k, seed + 4.0))
		for q in 2:
			m.tint = top if q == 0 else tone
			m.add_lathe(PackedVector2Array([Vector2(0, 0), Vector2(r * 0.6, -0.5), Vector2(r * 0.92, -2.5), Vector2(r, -6)]) if q == 0 else PackedVector2Array([Vector2(r, -6), Vector2(r * 0.97, -h * 0.4), Vector2(r, -h - y)]), 9)


# Round hill of ice with snow on top.
func _ice_dome(m: HdMesh, i: Dictionary, w: float, h: float, _seed: int) -> void:
	var r := w * 0.5
	var seg := 48
	for part in 2:
		var first := m.v.size()
		var rows := 16
		for j in rows + 1:
			var t := float(j) / rows
			for k in seg + 1:
				var a := TAU * k / seg
				var x: float
				var y: float
				var n: Vector3
				var c: Color
				if part == 0:  # snow cap with drops
					var drop := 0.30 + 0.26 * absf(sin(a * 5.0))
					var u := t * (PI / 2 + drop)
					x = sin(minf(u, PI / 2)) * r * 1.035
					y = cos(minf(u, PI / 2)) * r * 0.95 - maxf(0.0, u - PI / 2) * r - (1.0 if t < 1.0 else 0.0)
					x *= 1.0 if t < 1.0 else 0.96
					n = Vector3(sin(a) * sin(u), cos(u) if u < PI / 2 else -0.1, cos(a) * sin(u))
					c = _c(i, "colour2")
				else:
					x = r
					y = -t * h
					n = Vector3(sin(a), 0, cos(a))
					var d := int(floorf(a / TAU * 16.0) + floorf(t * rows * 0.5)) % 2
					c = _c(i) * (1.12 if d else 0.88)
				m.vert(Vector3(sin(a) * x, y + (r * 0.0), cos(a) * x * 0.3), n, Vector2.ZERO, c)
		m.grid(first, rows + 1, seg + 1)


# Column of a Toad house: thick foot, turned band with stars. h high.
func _toad_column(m: HdMesh, i: Dictionary, w: float, h: float, _seed: int) -> void:
	var r := w * 0.5
	m.tint = _c(i)
	m.add_lathe(PackedVector2Array([Vector2(r * 0.8, h), Vector2(r * 0.8, h * 0.48)]), 32)
	m.add_lathe(PackedVector2Array([Vector2(r * 0.8, h * 0.50), Vector2(r * 1.0, h * 0.485), Vector2(r * 1.1, h * 0.46), Vector2(r * 1.02, h * 0.43), Vector2(r, 0)]), 32)
	m.add_lathe(PackedVector2Array([Vector2(r * 0.8, h - 14), Vector2(r * 1.05, h - 10), Vector2(r * 1.15, h - 4), Vector2(r * 1.15, h)]), 32)
	m.tint = _c(i, "colour2")
	var y := h * 0.55
	while y < h - 16.0:
		m.xf.origin = Vector3(0, y, r * 0.8)
		s._star(m, r * 0.34, 1.6)
		y += r * 1.5


# Shelf of the wild cliffs: leafy top and ribbed rock below, w x h, repeats. Upper left corner at the origin.
func _rock_shelf(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	if i.get("worn", false):
		_worn_cliff(m, i, w, h, seed)
		return
	var cols := 96
	var rows := 10
	for j in rows + 1:
		var t := float(j) / rows
		for k in cols + 1:
			var a := TAU * k / cols
			var rib := 0.5 + 0.5 * sin(a * 24.0 + seed) * (0.7 + 0.3 * sin(a * 7.0))
			var big := sin(a * 3.0 + seed)
			var d := cos(a * 24.0 + seed) * 0.9
			var col := _c(i) * (0.62 + 0.45 * rib) * (1.0 + 0.10 * big)
			m.vert(Vector3(w * k / cols, -h * t, rib * 3.0 + big * 5.0), Vector3(-d, 0.05, 1), Vector2.ZERO, col.lerp(_c(i, "colour2"), smoothstep(0.35, 1.0, t)))
	m.grid(0, rows + 1, cols + 1)


# The same as an old wall of rock: ribs of different width, ledges and shadows across them.
func _worn_cliff(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	var cols := 192
	var rows := 48
	var deep := func(k: int, y: float) -> float:
		var a := TAU * k / cols
		var ribs := sin(a * 17.0 + 1.9 * sin(a * 3.0 + seed) + 0.5 * sin(y * 0.06)) + 0.55 * sin(a * 31.0 + 1.3 * sin(a * 5.0))
		var step := fposmod(y + 7.0 * sin(a * 2.0 + seed) + 4.0 * sin(a * 5.0), 34.0) / 34.0
		return ribs * 1.7 + 4.0 * sin(a * 2.0 + seed) + 3.2 * smoothstep(0.0, 0.85, step) * (1.0 - smoothstep(0.9, 1.0, step))
	for j in rows + 1:
		var y := h * j / rows
		for k in cols + 1:
			var q := posmod(k, cols)
			var z: float = deep.call(q, y)
			var n := Vector3((deep.call(posmod(q - 1, cols), y) - deep.call(posmod(q + 1, cols), y)) * 0.32, (deep.call(q, y + 2.0) - deep.call(q, y - 2.0)) * 0.2, 1.0)
			var c := _c(i).lerp(_c(i, "colour2"), clampf(0.42 - z * 0.075, 0.0, 1.0) * 0.8)
			m.vert(Vector3(w * k / cols, -y, z), n, Vector2.ZERO, c)
	m.grid(0, rows + 1, cols + 1)


# Hanging plants, h long, upper middle at the origin.
func _vines(m: HdMesh, i: Dictionary, w: float, h: float, seed: int) -> void:
	for k in 5:
		var x := (float(k) / 4.0 - 0.5) * w
		var l := h * lerpf(0.45, 1.0, HdRock.rnd(k, seed))
		m.tint = _c(i) * (0.8 + 0.3 * HdRock.rnd(k, seed + 1.0))
		s._limb(m, func(t: float) -> Vector3: return Vector3(x + 3.0 * sin(t * 6.0 + k), -l * t, 0), 1.3, 0.8, 9, 7)
		for q in int(l / 7.0):
			m.xf = Transform3D(Basis(Vector3.BACK, 0.8 * (1.0 if q % 2 else -1.0)), Vector3(x + 3.0 * sin(q * 7.0 / l * 6.0 + k) + (2.5 if q % 2 else -2.5), -q * 7.0 - 4.0, 1))
			m.add_blob(Vector3(3.4, 1.7, 0.8), 8)
		m.xf = Transform3D.IDENTITY


# Large wood flower, middle at the origin, r = radius.
func _sun_flower(m: HdMesh, i: Dictionary, _w: float, _h: float, seed: int) -> void:
	var r: float = i.get("r", 11.0)
	for ring in 2:
		for k in 8 - ring * 2:
			var a := TAU * (k + 0.5 * ring) / (8 - ring * 2) + seed
			m.tint = _c(i).lerp(_c(i, "colour2"), 0.35 * ring)
			m.xf = Transform3D(Basis(Vector3.BACK, a), Vector3(cos(a), sin(a), 0) * r * (0.62 - 0.22 * ring) + Vector3(0, 0, ring * 1.4))
			m.add_blob(Vector3(r * 0.42, r * 0.27, r * 0.12), 12)
	m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, 2.6))
	m.tint = _c(i, "colour2")
	m.add_blob(Vector3(r * 0.24, r * 0.24, r * 0.16), 12)
