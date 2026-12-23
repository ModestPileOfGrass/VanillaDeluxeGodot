class_name HdHalls
extends RefCounted
## Shapes for places under a roof and under water: walls, columns, arches, windows, torches, lamps, rocks, corals.
## Used by HdBackground through HdShapes.mesh(name). Sizes in background pixels, x = middle, y = 0 at the given place.

var s: HdShapes:
	get: return _owner.get_ref()
var _owner: WeakRef  # they know each other, a plain reference would never be freed


func _init(shapes: HdShapes) -> void:
	_owner = weakref(shapes)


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


## Round columns: 256 high, repeat. Origin = middle of the capital. r = radius of the shaft.
func _column(r: float, colour: String) -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = Color(_c(colour), 0.0)
	m.add_lathe(PackedVector2Array([Vector2(r, -r), Vector2(r * 0.94, -120), Vector2(r, -248)]), 36)
	m.tint = Color(_c("column_trim"), 0.0)
	var q := r / 8.6
	var p := PackedVector2Array()
	for k in [[9.5, 8], [10, 5], [14.0, 3.5], [14.4, 0], [12.6, -3], [10.2, -5.5], [10.6, -7], [9.8, -9], [8.6, -10]]: p.append(Vector2(k[0], k[1]) * q)
	m.add_lathe(p, 40)
	return m.build(null, s.look.material("column"))


func _column_castle() -> ArrayMesh: return _column(15.0, "column")
func _column_thick() -> ArrayMesh: return _column(17.5, "column")
func _column_small() -> ArrayMesh: return _column(6.5, "column_back")


## Round niche with a stone frame for a fire, 56 wide, 74 high. Origin = where the flame stands.
func _niche() -> ArrayMesh:
	var m := HdMesh.new()
	var p := PackedVector2Array([Vector2(-18, -12), Vector2(18, -12)])
	for i in 13: p.append(Vector2(cos(PI * i / 12.0) * 18, 14 + sin(PI * i / 12.0) * 18))
	m.tint = Color(0.035, 0.03, 0.02)
	m.add_plate(p, 1.0, 0.2, 1)
	for i in 9:
		var a := PI * (i + 0.5) / 9.0
		m.tint = _c("column_trim").darkened(0.12 * fposmod(i * 0.61, 1.0) + 0.15)
		m.xf = Transform3D(Basis(Vector3.BACK, a - PI / 2), Vector3(cos(a) * 22.5, 14 + sin(a) * 22.5, 2))
		m.add_round_box(Vector3(7.6, 9.0, 7), 1.2, 2)
	for side: float in [-1.0, 1.0]:
		for i in 3:
			m.tint = _c("column_trim").darkened(0.18 + 0.08 * i)
			m.xf = Transform3D(Basis.IDENTITY, Vector3(side * 22.5, 9.4 - i * 9.2, 2))
			m.add_round_box(Vector3(9.4, 8.8, 7), 1.2, 2)
	m.xf.origin = Vector3(0, -17, 3)
	m.add_round_box(Vector3(58, 9.5, 9), 1.4, 2)
	return m.build(null, s.look.material("column"))


## Two gathered curtains between columns 128 apart, 96 high. Origin = middle of the rail.
func _curtain() -> ArrayMesh:
	var m := HdMesh.new()
	for side: float in [-1.0, 1.0]:
		var first := m.v.size()
		for j in 25:
			var t := j / 24.0
			var open := smoothstep(0.0, 0.62, t)
			var inner := lerpf(5.0, 47.0, open) - 5.0 * smoothstep(0.66, 1.0, t)
			var outer := 60.0
			for i in 41:
				var u := i / 40.0
				var fold := sin(u * 30.0 + t * 2.0)
				var x := lerpf(inner, outer, u)
				var deep := (2.6 - 1.2 * open) * fold
				m.vert(Vector3(side * x, -96.0 * t - 6.0 * sin(u * PI) * (1.0 - open), 3.0 + deep), Vector3(side * -cos(u * 30.0 + t * 2.0) * 0.9, 0.12, 0.8), Vector2(u, t), _c("curtain").darkened(0.30 - 0.22 * fold))
		m.grid(first, 25, 41, side < 0)
		m.tint = _c("column_trim")
		m.xf.origin = Vector3(side * 52.0, -62, 5)
		m.add_round_box(Vector3(17, 3.4, 5), 1.0, 2)
		m.xf.origin = Vector3.ZERO
	return m.build(null, s.look.material("cloth"))


## Square pillar of the tower: 128 high, repeats. Origin = top.
func _pillar_tower() -> ArrayMesh:
	var m := HdMesh.new()
	for i in 8:
		HdRock.into(m, "32x16x16x16", i % 5, Transform3D(Basis.IDENTITY, Vector3(0.6 * sin(i * 2.0), -8.0 - i * 16.0, 0)), Color(_c("column").darkened(0.16 * fposmod(i * 0.37, 1.0)), 0.0))
	return m.build(null, s.look.material("back_stones"))


## Stone beam on the pillars: 128 wide, repeats, with a capital in the middle. Origin = middle.
func _beam_stone() -> ArrayMesh:
	var m := HdMesh.new()
	for i in 4:
		var c := Color(_c("column_trim").darkened(0.12 * fposmod(i * 0.61, 1.0)), 0.0)
		HdRock.into(m, "32x26x14x18", i, Transform3D(Basis.IDENTITY, Vector3(-48.0 + i * 32.0, 5.0, 3)), c)
		HdRock.into(m, "32x9x14x12", i, Transform3D(Basis.IDENTITY, Vector3(-48.0 + i * 32.0, -13.0, 2)), c.darkened(0.1))
	return m.build(null, s.look.material("back_stones"))


func _capital() -> ArrayMesh:
	var m := HdMesh.new()
	HdRock.into(m, "40x7x20x14", 1, Transform3D(Basis.IDENTITY, Vector3(0, 0, 1)), Color(_c("column_trim"), 0.0))
	HdRock.into(m, "36x7x20x14", 2, Transform3D(Basis.IDENTITY, Vector3(0, -7, 1)), Color(_c("column_trim").darkened(0.08), 0.0))
	return m.build(null, s.look.material("back_stones"))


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


const HdRock := preload("hd_rock.gd")
const HdStatue := preload("hd_statue.gd")

## Bowser as a statue on its foot, 48 wide, 64 high, as in the boss room of the original: roaring, seen from the side. The
## figure is that of the game itself. Without it only the foot stands there. Origin = middle of the lower edge.
func _statue_bowser() -> ArrayMesh:
	var stone := HdMesh.new()
	var c := _c("statue_foot")
	for b in [["36x6x24x10", Vector3(36, 6, 24), 0.0], ["28x8x20x8", Vector3(28, 8, 20), 5.0], ["32x4x24x8", Vector3(34, 4, 24), 12.6]]:
		HdRock.into(stone, b[0], 1, Transform3D(Basis.IDENTITY, Vector3(8, b[2] + b[1].y * 0.5, 0)), c)
	var out := stone.build(null, s.look.material("stones"))
	if not HdStatue.possible(): return _crest(out)
	var high := s.look.num("statue.high", 46.0)
	var turn := s.look.num("statue.turn", -70.0)
	var colour := _c("statue")
	var files := s.files
	var material := s.look.material("statue")
	var put := func(a: Array) -> void:
		if a.is_empty():
			_crest(out)
			return
		a[Mesh.ARRAY_VERTEX] = Transform3D(Basis.IDENTITY, Vector3(4, 16, 0)) * (a[Mesh.ARRAY_VERTEX] as PackedVector3Array)
		out.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)
		out.surface_set_material(out.get_surface_count() - 1, material)
	var had := HdStatue.kept("koopa", [], 0.0, high, colour, turn)
	if not had.is_empty(): put.call(had)
	else:  # the first time ever: the room does not wait, the figure comes as soon as it is made
		HdStatue.later(func() -> void:
			var figure := HdStatue.figure("koopa", [], 0.0, high, colour, turn, files)
			put.call_deferred(figure))
	return out


## The spiked shell of the lord of the castle as a stone shield, on the foot of the statue.
func _crest(out: ArrayMesh) -> ArrayMesh:
	var m := HdMesh.new()
	var mid := Vector3(8, 39, 2)
	m.uv_all = Vector2(0, 0.5)
	m.tint = _c("statue_foot")  # two arms that hold it
	m.xf.origin = Vector3(8, 17.5, 0)
	m.add_round_box(Vector3(20, 6, 14), 1.6, 3)
	m.tint = _c("statue")
	m.xf = Transform3D(Basis(Vector3.RIGHT, PI / 2), mid)  # a round shield, seen from the front
	var dome := PackedVector2Array()
	for i in 13:
		var a := PI / 2 * i / 12.0
		dome.append(Vector2(17.0 * sin(a), 9.0 * cos(a)))
	m.add_lathe(dome, 48)
	m.tint = _c("statue").lightened(0.18)
	m.add_lathe(PackedVector2Array([Vector2(16.0, 1.5), Vector2(17.2, 3.6), Vector2(19.6, 4.2), Vector2(21.4, 2.8), Vector2(22.0, 0.0), Vector2(21.0, -3.0)]), 48)
	var place := func(x: float, y: float) -> Transform3D:  # upright on the dome
		var z := 9.0 * sqrt(maxf(0.0, 1.0 - (x * x + y * y) / 289.0))
		var n := Vector3(x / 289.0, y / 289.0, z / 81.0).normalized()
		return Transform3D(Basis(Quaternion(Vector3.UP, n)), mid + Vector3(x, y, z - 0.4))
	var spots := [Vector2.ZERO]
	for i in 6: spots.append(Vector2.from_angle(TAU * (i + 0.5) / 6.0) * 11.2)
	for p: Vector2 in spots:
		var r := 4.4 if p == Vector2.ZERO else 3.7
		m.xf = place.call(p.x, p.y)
		m.tint = _c("statue").lightened(0.10)
		m.add_lathe(PackedVector2Array([Vector2(r * 0.7, 1.5), Vector2(r * 0.98, 1.3), Vector2(r * 1.12, 0.6), Vector2(r * 1.15, -0.8)]), 24)
		m.tint = _c("statue").lightened(0.42)
		m.add_lathe(PackedVector2Array([Vector2(0.0, r * 1.9), Vector2(r * 0.22, r * 1.55), Vector2(r * 0.45, r * 0.95), Vector2(r * 0.62, r * 0.45), Vector2(r * 0.68, 0.8)]), 20)
	for i in 10:  # spikes around the rim
		var a := TAU * (i + 0.5) / 10.0
		m.xf = Transform3D(Basis(Vector3.BACK, a - PI / 2), mid + Vector3(cos(a), sin(a), 0) * 20.6)
		m.tint = _c("statue").lightened(0.30)
		if i == 7 : continue  # where it stands
		m.add_lathe(PackedVector2Array([Vector2(0.0, 6.0), Vector2(0.8, 4.4), Vector2(1.8, 2.0), Vector2(2.4, 0.0)]), 16)
	return m.build(out, s.look.material("statue"))


## Door to the boss, 48 x 48: two leaves of red planks, iron at the corners and in the middle, golden rings. Origin = middle of
## the lower edge.
func _boss_door() -> ArrayMesh:
	var m := HdMesh.new()
	var iron := HdMesh.new()
	var gold := HdMesh.new()
	m.tint = _c("door_red").darkened(0.6)
	m.xf.origin = Vector3(0, 24, -2)
	m.add_round_box(Vector3(47, 47.5, 4), 0.6, 1)
	for side: float in [-1.0, 1.0]:
		for i in 3:
			m.tint = _c("door_red").lerp(_c("door_orange"), [0.75, 0.45, 0.15][i])
			m.xf.origin = Vector3(side * (4.0 + i * 7.1), 24, 0.6 - 0.25 * i)
			m.add_round_box(Vector3(6.9, 46, 5), 1.1, 3)
	iron.tint = _c("door_iron")
	for y: float in [0.6, 47.4]:
		iron.xf.origin = Vector3(0, y, 1.6)
		iron.add_round_box(Vector3(48, 3.0, 8), 0.8, 2)
	for x: float in [-22.9, 22.9]:
		iron.xf.origin = Vector3(x, 24, 1.6)
		iron.add_round_box(Vector3(2.8, 47, 8), 0.8, 2)
	for sx: float in [-1.0, 1.0]:
		for sy: float in [-1.0, 1.0]:  # plates over the corners
			iron.xf = Transform3D(Basis.IDENTITY, Vector3(sx * 22.0, 24 + sy * 22.6, 3.4))
			var p := PackedVector2Array([Vector2(0, 0), Vector2(-sx * 13, 0), Vector2(-sx * 9, -sy * 3.5), Vector2(-sx * 3.8, -sy * 8.5), Vector2(0, -sy * 13)])
			if sx * sy > 0.0: p.reverse()
			iron.add_plate(p, 2.0, 0.5, 2)
	for y: float in [16.0, 24.0]:
		iron.xf = Transform3D(Basis.IDENTITY, Vector3(0, y + 4.0, 3.2))
		iron.add_round_box(Vector3(46, 2.4, 1.8), 0.6, 2)
	iron.tint = _c("door_iron").lightened(0.5)
	for q in [[-19.5, 44.0], [19.5, 44.0], [-19.5, 4.0], [19.5, 4.0], [-14.0, 28.0], [14.0, 28.0], [-14.0, 20.0], [14.0, 20.0]]:
		iron.xf = Transform3D(Basis.IDENTITY, Vector3(q[0], q[1], 4.4))
		iron.add_blob(Vector3(1.5, 1.5, 1.0), 14)
	gold.tint = Color.WHITE
	for x: float in [-5.2, 5.2]:
		var ring := PackedVector2Array()
		for i in 13:
			var a := TAU * i / 12.0
			ring.append(Vector2(4.0 + cos(a) * 0.95, sin(a) * 0.95))
		gold.xf = Transform3D(Basis(Vector3.RIGHT, PI / 2 - 0.25), Vector3(x, 19.5, 6.0))
		gold.add_lathe(ring, 32)
		gold.xf = Transform3D(Basis.IDENTITY, Vector3(x, 23.8, 5.2))
		gold.add_blob(Vector3(1.9, 1.9, 1.6), 16)
	var out := m.build(null, s.look.material("wood"))
	iron.build(out, s.look.material("iron"))
	return gold.build(out, s.look.material("rail"))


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
