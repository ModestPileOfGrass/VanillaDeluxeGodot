class_name HdHalls
extends RefCounted
## Shapes for places under a roof and under water: walls, columns, arches, windows, torches, lamps, rocks, corals.
## Used by HdBackground through HdShapes.mesh(name). Sizes in background pixels, x = middle, y = 0 at the given place.

var s: HdShapes


func _init(shapes: HdShapes) -> void:
	s = shapes


func _c(name: String) -> Color:
	return s.look.colour("colours." + name)


## Flat wall with its place in pixels as UV, upper left corner at the origin.
static func wall(w: float, h: float) -> ArrayMesh:
	var m := HdMesh.new()
	for q in [[0, 0], [w, 0], [w, h], [0, h]]: m.vert(Vector3(q[0], -q[1], 0), Vector3.BACK, Vector2(q[0], q[1]))
	m.quad(0, 1, 2, 3)
	return m.build()


## Rectangle for the glow shader, middle of the upper edge at the origin. slant: how far the lower edge is moved.
static func pane(w: float, h: float, slant := 0.0, wider := 1.0) -> ArrayMesh:
	var m := HdMesh.new()
	m.vert(Vector3(-w / 2, 0, 0), Vector3.BACK, Vector2(0, 0))
	m.vert(Vector3(w / 2, 0, 0), Vector3.BACK, Vector2(1, 0))
	m.vert(Vector3(w / 2 * wider + slant, -h, 0), Vector3.BACK, Vector2(1, 1))
	m.vert(Vector3(-w / 2 * wider + slant, -h, 0), Vector3.BACK, Vector2(0, 1))
	m.quad(0, 1, 2, 3)
	return m.build()


## Round column of the castle: 256 high, repeats. Origin = middle of the capital.
func _column_castle() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = Color(_c("column"), 0.0)
	m.add_lathe(PackedVector2Array([Vector2(8.6, -8), Vector2(8.0, -120), Vector2(8.6, -248)]), 28)
	m.tint = Color(_c("column_trim"), 0.0)
	m.add_lathe(PackedVector2Array([Vector2(9.5, 9), Vector2(10, 5), Vector2(14.5, 3.5), Vector2(15, 0), Vector2(13.0, -3), Vector2(10.4, -6), Vector2(9.8, -9), Vector2(8.6, -10)]), 32)
	return m.build(null, s.look.material("column"))


## Square pillar of the tower: 128 high, repeats. Origin = top.
func _pillar_tower() -> ArrayMesh:
	var m := HdMesh.new()
	for i in 8:
		m.tint = Color(_c("column").darkened(0.14 * fposmod(i * 0.37, 1.0)), 0.0)
		m.xf.origin = Vector3(0.6 * sin(i * 2.0), -8.0 - i * 16.0, 0)
		m.add_round_box(Vector3(32, 15.6, 16), 1.6, 2)
	return m.build(null, s.look.material("column"))


## Stone beam on the pillars: 128 wide, repeats, with a capital in the middle. Origin = middle.
func _beam_stone() -> ArrayMesh:
	var m := HdMesh.new()
	for i in 4:
		m.tint = Color(_c("column_trim").darkened(0.10 * fposmod(i * 0.61, 1.0)), 0.0)
		m.xf.origin = Vector3(-48.0 + i * 32.0, 5.0, 3)
		m.add_round_box(Vector3(31.4, 26, 14), 1.8, 2)
		m.xf.origin = Vector3(-48.0 + i * 32.0, -13.0, 2)
		m.add_round_box(Vector3(31.4, 9, 14), 1.4, 2)
	return m.build(null, s.look.material("column"))


func _capital() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = Color(_c("column_trim"), 0.0)
	for q in [[0.0, 40.0], [-7.0, 36.0]]:
		m.xf.origin = Vector3(0, q[0], 1)
		m.add_round_box(Vector3(q[1], 7, 20), 1.6, 2)
	return m.build(null, s.look.material("column"))


## Wall piece with a round arch, 128 wide, repeats. Origin = middle of the arch's foot line.
func _arch() -> ArrayMesh:
	var m := HdMesh.new()
	var r := 47.0
	var deep := 5.0
	var top := 62.0
	m.tint = Color(_c("arch"), 0.0)
	var pts := []
	for i in 25: pts.append(Vector2(-cos(PI * i / 24.0) * r, sin(PI * i / 24.0) * r))
	var line: Array = [Vector2(-64, 0)] + pts + [Vector2(64, 0)]
	var first := m.v.size()
	for y in 2:
		for p: Vector2 in line: m.vert(Vector3(p.x, top if y == 0 else p.y, deep), Vector3.BACK, Vector2(p.x, -p.y))
	m.grid(first, 2, line.size())
	first = m.v.size()
	for z: float in [deep, -deep]:
		for p: Vector2 in pts: m.vert(Vector3(p.x, p.y, z), Vector3(-p.x, -p.y, 0) / r, Vector2(p.x, z))
	m.grid(first, 2, pts.size())
	m.tint = Color(_c("column_trim"), 0.0)
	for i in 13:  # stones of the arch
		var a := PI * (i + 0.5) / 13.0
		m.xf = Transform3D(Basis(Vector3.BACK, a - PI / 2), Vector3(cos(a), sin(a), 0) * (r + 3.0) + Vector3(0, 0, deep))
		m.add_round_box(Vector3(PI * (r + 3.0) / 13.0 - 0.6, 6.0, 3.0), 0.8, 2)
	return m.build(null, s.look.material("column"))


## Window with evening light behind it, 26 wide, 44 high. Origin = middle of the lower edge.
func _window_evening() -> ArrayMesh:
	var shape := func(w: float, h: float) -> PackedVector2Array:
		var p := PackedVector2Array([Vector2(-w / 2, 0), Vector2(w / 2, 0)])
		for i in 9: p.append(Vector2(cos(PI * i / 8.0) * w / 2, h - w * 0.62 + sin(PI * i / 8.0) * w * 0.62))
		return p
	var m := HdMesh.new()
	m.tint = Color(_c("column_trim"), 0.0)
	m.add_plate(shape.call(26.0, 44.0), 3.0, 0.8, 2)
	var out := m.build(null, s.look.material("column"))
	m = HdMesh.new()
	m.xf.origin.z = 1.7
	m.add_plate(shape.call(20.0, 40.0), 0.2, 0.05, 1)
	for i in m.v.size(): m.col[i] = _c("dusk_low").lerp(_c("dusk_high"), clampf(m.v[i].y / 40.0, 0, 1))
	m.build(out, s.look.material("pane"))
	m = HdMesh.new()
	m.tint = _c("iron")
	for x: float in [-3.4, 3.4]:
		m.xf.origin = Vector3(x, 19, 2.2)
		m.add_round_box(Vector3(1.1, 38, 1), 0.3, 1)
	for y: float in [10.0, 20.0, 29.0]:
		m.xf.origin = Vector3(0, y, 2.2)
		m.add_round_box(Vector3(20, 1.1, 1), 0.3, 1)
	return m.build(out, s.look.material("iron"))


## Iron holder for a flame. Origin = where the flame begins.
func _torch() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = _c("iron")
	m.add_lathe(PackedVector2Array([Vector2(3.2, 1.0), Vector2(4.4, 1.0), Vector2(4.4, -0.6), Vector2(3.0, -4.5), Vector2(1.2, -9.0), Vector2(0, -10.5)]), 18)
	return m.build(null, s.look.material("iron"))


## Miner's lamp on a rope. Origin = middle of the glass.
func _lamp() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = _c("iron")
	m.add_lathe(PackedVector2Array([Vector2(0.0, 8.5), Vector2(1.5, 8.0), Vector2(4.8, 4.6), Vector2(4.8, 3.8), Vector2(3.0, 3.8)]), 18)
	m.add_lathe(PackedVector2Array([Vector2(3.0, -4.0), Vector2(4.6, -4.0), Vector2(4.6, -5.6), Vector2(0, -6.0)]), 18)
	for i in 4:
		var a := TAU * i / 4.0 + 0.4
		m.xf.origin = Vector3(sin(a) * 4.0, 0, cos(a) * 4.0)
		m.add_round_box(Vector3(0.7, 8.4, 0.7), 0.2, 1)
	m.xf.origin = Vector3(0, 48, 0)
	m.add_round_box(Vector3(0.7, 80, 0.7), 0.2, 1)
	var out := m.build(null, s.look.material("iron"))
	m = HdMesh.new()
	m.tint = Color(1.0, 0.86, 0.5)
	m.add_blob(Vector3(3.0, 3.9, 3.0), 14)
	return m.build(out, s.look.material("pane"))


## Rock cone. length below 0: grows upwards from the origin, else it hangs down.
func spike(r: float, length: float, seed: int, material: String) -> ArrayMesh:
	var m := HdMesh.new()
	var rows := 14
	var seg := 18
	var up := length < 0.0
	for j in rows + 1:
		var t := float(j) / rows
		var w := r * pow(1.0 - t, 0.75) + 0.4
		for k in seg + 1:
			var a := TAU * k / seg
			var bump := 1.0 + 0.16 * sin(a * 3.0 + seed + t * 5.0) + 0.10 * sin(a * 7.0 - seed * 2.0 + t * 11.0)
			m.vert(Vector3(sin(a) * w * bump + r * 0.25 * sin(t * 4.0 + seed) * t, absf(length) * t * (1.0 if up else -1.0), cos(a) * w * bump * 0.5),
				Vector3(sin(a), 0.25 if up else -0.25, cos(a)), Vector2(a * r, absf(length) * t))
	m.grid(0, rows + 1, seg + 1, up)
	return m.build(null, s.look.material(material))


## Natural pillar of rock, h high, thin in the middle. Repeats without a seam. Origin = top.
func rock_column(r: float, h: float, seed: int, material: String) -> ArrayMesh:
	var m := HdMesh.new()
	var rows := 26
	var seg := 26
	for j in rows + 1:
		var t := float(j) / rows
		var w := r * (0.58 + 0.42 * cos(TAU * t))
		for k in seg + 1:
			var a := TAU * k / seg
			var bump := 1.0 + 0.13 * sin(a * 3.0 + seed + TAU * t) + 0.08 * sin(a * 7.0 - seed * 2.0 + TAU * 2.0 * t)
			m.vert(Vector3(sin(a) * w * bump, -h * t, cos(a) * w * bump * 0.4), Vector3(sin(a), 0.4 * sin(TAU * t), cos(a)), Vector2(a * r * 0.6, h * t))
	m.grid(0, rows + 1, seg + 1)
	return m.build(null, s.look.material(material))


## Table coral: a stem with plates. Origin = foot.
func coral(high: float, seed: int, material: String) -> ArrayMesh:
	var m := HdMesh.new()
	var rng := RandomNumberGenerator.new()
	rng.seed = seed
	m.tint = _c("coral_stem")
	var p := PackedVector2Array()
	for i in 13: p.append(Vector2(6.0 + 7.0 * i / 12.0 + 1.5 * sin(i * 0.75 + seed), high * (1.0 - i / 12.0)))
	m.add_lathe(p, 20)
	for i in 4:
		var r := rng.randf_range(15, 27) * (0.75 + 0.12 * i)
		m.tint = _c(["coral_a", "coral_b", "coral_c"][(i + seed) % 3])
		m.xf.origin = Vector3(rng.randf_range(-9, 9), high * (1.0 - 0.21 * i) - 2.0, rng.randf_range(-3, 3))
		m.add_lathe(PackedVector2Array([Vector2(0, 2.6), Vector2(r * 0.6, 2.3), Vector2(r * 0.93, 1.3), Vector2(r, 0), Vector2(r * 0.9, -1.4), Vector2(r * 0.4, -3.4), Vector2(4, -7)]), 26)
	for i in m.v.size(): m.v[i].z *= 0.3
	return m.build(null, s.look.material(material))


## Three water plants, 26 wide, 40 high.
func _seaweed() -> ArrayMesh:
	var m := HdMesh.new()
	for f in [[-7.0, 34.0], [0.0, 42.0], [7.5, 28.0]]:
		m.xf.origin = Vector3(f[0], 0, f[0] * 0.2)
		var first := m.v.size()
		for i in 15:
			var t := i / 14.0
			var w: float = 3.0 * (1.0 - pow(t, 3.0)) * (0.7 + 0.3 * absf(sin(t * 14.0)))
			var bend: float = sin(t * 6.0 + f[0]) * 3.0 * t
			var c := _c("weed_low").lerp(_c("weed"), t)
			m.vert(Vector3(bend - w, t * f[1], 0), Vector3(-0.5, 0, 1), Vector2(0, t), c)
			m.vert(Vector3(bend + w, t * f[1], 0), Vector3(0.5, 0, 1), Vector2(1, t), c)
		m.grid(first, 15, 2, true)
	return m.build(null, s.look.material("leafy"))
