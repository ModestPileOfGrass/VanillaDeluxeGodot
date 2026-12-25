extends RefCounted
## The hall of a Toad's house: papered wall with stars and bare bricks, keyhole windows, turned columns, a beam of stones with an
## arch and the large star, a dark roof. Sizes in background pixels. Used by HdBackground: make(item) reads the theme's list.
## Colours: item.colour, item.colour2, item.colour3 = names in "colours" of the theme.

const HdRock := preload("hd_rock.gd")
const NAMES := ["house_wall", "house_window", "house_sky", "house_column", "house_beam", "house_arch", "house_star", "house_roof"]

var s: HdShapes


func _init(shapes: HdShapes) -> void:
	s = shapes


func _c(item: Dictionary, key := "colour") -> Color:
	return s.look.colour("colours." + str(item.get(key, "toad_wall")), Color(0.7, 0.7, 0.7))


func make(item: Dictionary) -> ArrayMesh:
	var m := HdMesh.new()
	call("_" + item.shape, m, item)
	return m.build(null, s.look.material(item.get("look", "paint")))


func _at(m: HdMesh, x: float, y: float, z: float, turn := 0.0) -> void:
	m.xf = Transform3D(Basis(Vector3.BACK, turn), Vector3(x, y, z))


# 128 x 140, repeats. Origin = upper left corner. The window stands in the middle of the seam (x = 0).
func _house_wall(m: HdMesh, i: Dictionary) -> void:
	var c := _c(i)
	m.tint = c
	var f := m.v.size()
	for q in [[0, 0], [128, 0], [128, -140], [0, -140]]: m.vert(Vector3(q[0], q[1], 0), Vector3.BACK, Vector2.ZERO, c if q[1] == 0 else c.darkened(0.08))
	m.quad(f, f + 1, f + 2, f + 3)
	for r in 6:                                     # stars of the wallpaper
		for k in 4:
			var x := 16.0 + k * 32.0 - (16.0 if r % 2 else 0.0)
			var y := -30.0 - r * 16.0
			if minf(x, 128.0 - x) < 27.0 and y < -28.0 and y > -100.0: continue
			m.tint = _c(i, "colour2")
			_at(m, x, y, 0.4, 0.16 * sin(k * 2.4 + r))
			s._star(m, 6.2, 1.3)
	for r in 19:                                    # bare bricks: all under the arch, some below
		var high := r < 3
		if not high and r < 13: continue
		for k in 8:
			var x := 8.0 + k * 16.0 + (8.0 if r % 2 else 0.0)
			var rnd := HdRock.rnd(k + r * 9.0, 4.0)
			if not high and rnd > 0.16 + (r - 13) * 0.10: continue
			m.tint = _c(i, "colour3") * (0.86 + 0.26 * HdRock.rnd(k, r))
			_at(m, x, -4.0 - r * 7.6, 0.6)
			m.add_round_box(Vector3(15.2, 6.8, 3.0), 1.0, 2)


# The hole of a window: round above, narrow below. Origin = middle of the round part.
func _house_sky(m: HdMesh, _i: Dictionary) -> void:
	var low := s.look.colour("colours.house_sky_low", Color("#9cc8ee"))
	var high := s.look.colour("colours.house_sky", Color("#4e94dc"))
	var p := PackedVector2Array()
	for k in 25: p.append(Vector2(sin(PI * 2.0 * k / 24.0), cos(PI * 2.0 * k / 24.0)) * 18.0)
	var f := m.vert(Vector3(0, 0, 0), Vector3.BACK, Vector2.ZERO, high.lerp(low, 0.5))
	for q in p: m.vert(Vector3(q.x, q.y, 0), Vector3.BACK, Vector2.ZERO, high.lerp(low, clampf(0.5 - q.y / 40.0, 0, 1)))
	for k in 24: m.idx.append_array([f, f + k + 1, f + k + 2])
	f = m.v.size()
	for q in [[-12, -8], [12, -8], [12, -26], [-12, -26]]: m.vert(Vector3(q[0], q[1], 0), Vector3.BACK, Vector2.ZERO, high.lerp(low, clampf(0.5 - q[1] / 40.0, 0, 1)))
	m.quad(f, f + 1, f + 2, f + 3)
	m.tint = Color(0.80, 0.86, 0.94)                 # a small cloud
	for q in [[-6.0, -4.0, 6.0, 2.4], [0.0, -2.6, 6.5, 3.6], [7.0, -4.2, 5.5, 2.2]]:
		_at(m, q[0], q[1], 0.1)
		m.add_blob(Vector3(q[2], q[3], 0.3), 16)


# The stones around it.
func _house_window(m: HdMesh, i: Dictionary) -> void:
	var n := 13
	for k in n:
		var a := lerpf(-0.68, PI + 0.68, (k + 0.5) / n)
		m.tint = _c(i) * (0.93 + 0.12 * HdRock.rnd(k, 3))
		_at(m, cos(a) * 20.0, sin(a) * 20.0, 1.0, a - PI / 2)
		m.add_round_box(Vector3(20.0 * (PI + 1.36) / n - 0.5, 5.6, 6.0), 1.3, 3)
	for side: float in [-1.0, 1.0]:
		m.tint = _c(i) * 1.04
		_at(m, side * 16.6, -15.4, 1.6)
		m.add_round_box(Vector3(10.0, 5.6, 7.0), 1.3, 3)
		m.tint = _c(i) * 0.95
		_at(m, side * 14.6, -21.6, 1.0)
		m.add_round_box(Vector3(5.6, 6.4, 6.0), 1.3, 3)
	for k in 3:
		m.tint = _c(i) * (1.02 if k == 1 else 0.94)
		_at(m, (k - 1) * 12.2, -27.6, 2.2)
		m.add_round_box(Vector3(11.8, 6.0, 8.0), 1.4, 3)


# Origin = middle of the foot, 113 high: turned bands with stars in them, a thick ring above and below.
func _house_column(m: HdMesh, i: Dictionary) -> void:
	var c := _c(i)
	var rows := 64
	var seg := 48
	var r0 := 15.0
	var first := m.v.size()
	var shape := func(a: float, y: float) -> float:
		var w := sin(a * 2.0 - y * 0.105)
		return r0 + 0.9 * smoothstep(-0.9, -0.35, w) - 0.9
	for j in rows + 1:
		var y := 101.0 - 98.0 * j / rows
		for k in seg + 1:
			var a := TAU * k / seg
			var r: float = shape.call(a, y)
			var da: float = (shape.call(a + 0.05, y) - shape.call(a - 0.05, y)) / 0.1 / r
			var dy: float = (shape.call(a, y + 1.0) - shape.call(a, y - 1.0)) * 0.5
			var nor := Vector3(sin(a), 0, cos(a)) - Vector3(cos(a), 0, -sin(a)) * da - Vector3.UP * dy
			var groove := (r0 - r) / 0.9
			m.vert(Vector3(sin(a) * r, y, cos(a) * r), nor, Vector2.ZERO, c * (1.0 - 0.38 * groove) * lerpf(0.72, 1.0, smoothstep(0.0, 14.0, 101.0 - y)))
	m.grid(first, rows + 1, seg + 1)
	m.tint = c * 0.80
	for y: float in [86.0, 74.0, 53.0, 32.0, 12.0]:       # the middle of the band there
		var a := fposmod((y * 0.105 + PI / 2) / 2.0 + PI / 2, PI) - PI / 2
		if absf(a) > 1.15: continue
		m.xf = Transform3D(Basis(Vector3.UP, a), Vector3(sin(a), 0, cos(a)) * (r0 - 0.35) + Vector3(0, y, 0)) * Transform3D(Basis(Vector3.BACK, 0.35), Vector3.ZERO)
		s._star(m, 5.0, 1.5)
	m.xf = Transform3D.IDENTITY
	m.tint = c * 1.08
	m.xf.origin.y = 13.0
	m.add_lathe(PackedVector2Array([Vector2(0, 100), Vector2(18.0, 100), Vector2(18.9, 98.8), Vector2(18.9, 92.5), Vector2(18.0, 91), Vector2(16.6, 90), Vector2(16.4, 86.5), Vector2(15.2, 85)]), 48)
	m.xf.origin.y = 0.0
	m.add_lathe(PackedVector2Array([Vector2(15, 7), Vector2(16.6, 6), Vector2(17.4, 4.5), Vector2(17.4, 0)]), 48)


# One stone of the beam, 32 wide, 32 high, a lip below. Origin = its middle.
func _house_beam(m: HdMesh, i: Dictionary) -> void:
	var c := _c(i)
	m.tint = c * 1.06
	_at(m, 0, 4.4, 0)
	m.add_round_box(Vector3(31.3, 22.6, 16), 2.0, 3)
	m.tint = c * 0.84
	_at(m, 0, -11.4, 1.6)
	m.add_round_box(Vector3(31.3, 9.4, 17), 2.2, 3)
	if i.get("star", false):
		m.tint = c * 0.86
		_at(m, 2, 4.6, 8.1, 0.2)
		s._star(m, 7.0, 1.2)


# Origin = the middle of the line on which its feet stand, 128 wide.
func _house_arch(m: HdMesh, i: Dictionary) -> void:
	var c := _c(i)
	var n := 6
	# height over the feet, for x from -64 to 64: outer edge, step, inner edge
	var top := func(x: float) -> float: return sqrt(104.0 * 104.0 - x * x) - 51.0
	var mid := func(x: float) -> float: return sqrt(101.5 * 101.5 - x * x) - 68.2
	var low := func(x: float) -> float: return sqrt(100.5 * 100.5 - x * x) - 77.5
	for k in n:
		var a := -64.0 + 128.0 * k / n
		var b := a + 128.0 / n
		var lean0 := a * 0.10
		var lean1 := b * 0.10
		for part in 2:
			var up: Callable = top if part == 0 else mid
			var down: Callable = mid if part == 0 else low
			var g := 0.35
			var e0 := lean0 if part == 0 else 0.0
			var e1 := lean1 if part == 0 else 0.0
			if absf(a) > 63.0: e0 = 0.0
			if absf(b) > 63.0: e1 = 0.0
			var p := PackedVector2Array([Vector2(a + g, down.call(a)), Vector2(b - g, down.call(b))])
			for q in 4:
				var x := lerpf(b + e1 - g, a + e0 + g, q / 3.0)
				p.append(Vector2(x, up.call(clampf(x, -66, 66)) - 0.3))
			m.tint = c * (1.06 if part == 0 else 0.84)
			m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, 0.0 if part == 0 else 1.6))
			m.add_plate(p, 16.0 if part == 0 else 17.0, 1.8, 3)
		if k != 2 and k != 3:
			var x := (a + b) * 0.5
			m.tint = c * 0.86
			_at(m, x * 1.04, (top.call(x) + mid.call(x)) * 0.5, 8.1, -x * 0.008)
			s._star(m, 5.6, 1.2)


# The large star, middle at the origin.
func _house_star(m: HdMesh, i: Dictionary) -> void:
	m.tint = _c(i)
	_at(m, 0, 0, 0)
	s._star(m, i.get("r", 16.5), 5.0)
	m.tint = Color("#4a2a10")
	for x: float in [-2.7, 2.7]:
		_at(m, x, 0.6, 4.2)
		m.add_blob(Vector3(1.1, 2.9, 1.0), 12)


# Boards of the roof, 128 wide, 74 high, repeat. Origin = upper left corner.
func _house_roof(m: HdMesh, i: Dictionary) -> void:
	for k in 8:
		m.tint = _c(i) * (0.88 + 0.22 * HdRock.rnd(k, 8))
		_at(m, 8 + k * 16, -37, 0)
		m.add_round_box(Vector3(15.6, 74, 5), 1.6, 3)
