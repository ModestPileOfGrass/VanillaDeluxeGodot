class_name HdShapes
extends RefCounted
## The single things of the Deluxe scenery, as meshes built in code. Everything is centred on x = 0, stands on y = 0
## (blocks: centred on 0) and faces +z. Sizes are DS pixels. Colours come from the theme.
##   mesh(name) gives an ArrayMesh with its materials. It is built once.

var look: HdTheme
var files := Callable()  ## reads a file of the player's ROM, for figures of the game
var halls: HdHalls  ## shapes for places under a roof
var reef: HdReef    ## shapes under water
var _made := {}


func _init(theme: HdTheme) -> void:
	look = theme
	halls = HdHalls.new(self)
	reef = HdReef.new(self)


func mesh(name: String) -> ArrayMesh:
	if "@" in name and not _made.has(name):  # a pipe in another colour, "pipe_body@red"
		_tone = "_" + name.get_slice("@", 1)
		_made[name] = call("_" + name.get_slice("@", 0))
		_tone = ""
	if not _made.has(name):
		var from: Object = self if has_method("_" + name) else halls
		_made[name] = from.call("_" + name) if from.has_method("_" + name) else reef.make(name)
		if _made[name] == null: push_error("no shape " + name)
	return _made[name]


func _c(path: String) -> Color:
	return look.colour("colours." + path)


# ---------------------------------------------------------------- blocks, 16 x 16 x 16

func _question() -> ArrayMesh:
	var m := HdMesh.new()
	var r := look.num("blocks.round", 2.0)
	m.tint = _c("gold_dark")
	m.add_plate(_square(16.0, r * 0.9), 11.0, 0.1, 1)  # closes the gaps between neighbours
	m.add_round_box(Vector3(16, 16, 16), r, 4)
	m.tint = _c("gold")
	var frame := look.num("blocks.frame", 1.5)
	m.xf.origin = Vector3(0, 0, 7.6)
	m.add_plate(_square(16.0 - frame * 2, r * 0.8), 1.8, 0.7, 3)
	m.tint = _c("gold_dark")
	for x in [-1, 1]:
		for y in [-1, 1]:
			m.xf.origin = Vector3(x * (6.2 - frame * 0.5), y * (6.2 - frame * 0.5), 8.4)
			m.add_blob(Vector3(0.8, 0.8, 0.45), 24)
	var out := m.build(null, look.material("gold"))
	m = HdMesh.new()
	m.tint = _c("mark_side")
	m.xf.origin = Vector3(0, 0, 8.45)
	_mark(m, 3.6, 1.3)
	m.tint = _c("mark")
	m.xf.origin = Vector3(0, 0, 9.0)
	_mark(m, 2.5, 1.6)
	return m.build(out, look.material("mark"))


func _mark(m: HdMesh, wide: float, deep: float) -> void:
	var line := PackedVector2Array()
	for i in 41:
		var a := deg_to_rad(lerpf(188.0, -62.0, i / 40.0))
		line.append(Vector2(cos(a) * 2.75, 1.75 + sin(a) * 2.55))
	line.append_array([Vector2(0.55, -0.9), Vector2(0.12, -1.45), Vector2(0.0, -1.9), Vector2(0.0, -2.4)])
	m.add_stroke(line, wide, deep, minf(0.6, deep * 0.45))
	var at := m.xf.origin
	m.xf.origin += Vector3(0, -4.55, 0)
	m.add_plate(_square(wide, 0.7), deep, minf(0.6, deep * 0.45), 3)
	m.xf.origin = at


func _used() -> ArrayMesh:
	var m := HdMesh.new()
	var r := look.num("blocks.round", 2.0)
	m.tint = _c("used_dark")
	m.add_round_box(Vector3(16, 16, 16), r, 4)
	m.tint = _c("used")
	m.xf.origin = Vector3(0, 0, 7.6)
	m.add_plate(_square(13.0, r * 0.8), 1.8, 0.7, 3)
	m.tint = _c("used_dark")
	for x in [-1, 1]:
		for y in [-1, 1]:
			m.xf.origin = Vector3(x * 4.7, y * 4.7, 8.4)
			m.add_blob(Vector3(0.9, 0.9, 0.5), 24)
	return m.build(null, look.material("used"))


## Block of the ! switch, solid while it counts: a dark rim and a round red cushion.
func _red_block() -> ArrayMesh:
	var m := HdMesh.new()
	var r := look.num("blocks.round", 2.0)
	m.tint = _c("red_block_edge")
	m.add_round_box(Vector3(16, 16, 16), r, 4)
	m.tint = _c("red_block")
	m.xf.origin = Vector3(0, 0, 7.4)
	m.add_plate(_square(13.4, r * 1.2), 2.4, 1.1, 4)
	m.tint = _c("red_block").lightened(0.22)
	m.xf.origin = Vector3(0, 0, 8.3)
	m.add_plate(_square(8.4, r), 1.6, 0.7, 4)
	return m.build(null, look.material("used"))


## The blocks between the two ends of the green one that runs along a path (small_things.gd draws the ends).
func _runner() -> ArrayMesh:
	var m := HdMesh.new()
	var r := look.num("blocks.round", 2.0)
	m.tint = _c("runner_edge")
	m.add_round_box(Vector3(16, 16, 16), r, 4)
	m.tint = _c("runner")
	m.xf.origin = Vector3(0, 0, 7.6)
	m.add_plate(_square(13.2, r), 2.0, 0.8, 4)
	m.tint = _c("runner_eye")
	m.xf.origin = Vector3(0, 0, 8.7)
	for s: float in [-1.0, 1.0]: m.add_stroke(PackedVector2Array([Vector2(s * 4.0, 1.9), Vector2(s * 1.4, -0.4)]), 1.9, 0.9, 0.4)
	return m.build(null, look.material("used"))


func _brick() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = _c("mortar")
	m.add_round_box(Vector3(15.9, 15.9, 14.6), 0.3, 1)
	var gap := look.num("blocks.brick_gap", 0.55)
	var r := look.num("blocks.brick_round", 0.9)
	var h := 16.0 / 3.0
	var k := 0
	for row in 3:
		var cuts := [[-8.0, 0.0, 8.0], [-8.0, -4.0, 4.0, 8.0], [-8.0, 0.0, 8.0]][row] as Array
		for i in cuts.size() - 1:
			var w: float = cuts[i + 1] - cuts[i]
			var shade := 0.90 + 0.2 * fposmod(sin(k * 12.9 + 4.0) * 437.5, 1.0)
			m.tint = _c("brick") * Color(shade, shade * 0.99, shade * 0.97)
			m.xf.origin = Vector3((cuts[i] + cuts[i + 1]) / 2, 8.0 - h * (row + 0.5), 0.35 * (fposmod(sin(k * 7.7) * 91.3, 1.0) - 0.5))
			m.add_round_box(Vector3(w - gap, h - gap, 15.7), r, 3)
			k += 1
	return m.build(null, look.material("brick"))


func _stone() -> ArrayMesh:
	var m := HdMesh.new()
	var r := look.num("blocks.round", 2.0) * 0.8
	m.tint = _c("block_dark")
	m.add_round_box(Vector3(16, 16, 12), 0.1, 1)  # closes the gaps between neighbours
	m.add_round_box(Vector3(16, 16, 15.8), r, 4)
	m.tint = _c("block")
	m.xf.origin = Vector3(0, 0, 7.2)
	m.add_plate(_square(11.6, 1.0), 2.8, 0.9, 3)
	m.xf = Transform3D(Basis(Vector3.RIGHT, -PI / 2), Vector3(0, 7.2, 0))
	m.add_plate(_square(11.6, 1.0), 2.0, 0.8, 2)
	return m.build(null, look.material("block"))


func _square(size: float, r: float) -> PackedVector2Array:
	var out := PackedVector2Array()
	var h := size / 2 - r
	for q in 4:
		for i in 5:
			var a := PI / 2 * q + PI / 8 * i
			out.append(Vector2([h, -h, -h, h][q], [h, h, -h, -h][q]) + Vector2(cos(a), sin(a)) * r)
	return out


## Solid gold: a full disc with a raised rim and a raised bar, 13 wide, 15 high.
func _coin() -> ArrayMesh: return _coin_in("coin", "coin_mark")
func _coin_blue() -> ArrayMesh: return _coin_in("coin_blue", "coin_blue_mark")

func _coin_in(colour: String, mark: String) -> ArrayMesh:
	var m := HdMesh.new()
	m.xf = Transform3D(Basis(Vector3.RIGHT, PI / 2).scaled(Vector3(1, 1.13, 1)), Vector3.ZERO)
	var p := PackedVector2Array()
	for q in [[0, 0.80], [3.0, 0.78], [4.9, 0.70], [5.15, 0.80], [5.35, 1.10], [5.65, 1.25], [6.1, 1.20], [6.45, 0.95], [6.6, 0.5]]: p.append(Vector2(q[0], q[1]))
	for i in range(p.size() - 1, -1, -1): p.append(Vector2(p[i].x, -p[i].y))
	m.tint = _c(colour)
	m.add_lathe(p, 48, 0.0, TAU, 0.3)
	m.xf = Transform3D.IDENTITY
	m.tint = _c(mark)
	m.add_round_box(Vector3(2.0, 7.4, 2.5), 0.55, 4)
	return m.build(null, look.material("coin"))


# ---------------------------------------------------------------- pipes, 32 wide. The mouth is at y = 0 and looks up.

const PIPE_MOUTH := 12.0  # height of the thick end

var _tone := ""

func _pipe_colour(dark := false) -> Color:
	var c := look.colour("colours.pipe" + _tone, _c("pipe"))
	return (c.darkened(0.65) if _tone != "" else _c("pipe_dark")) if dark else c


## Where pipes are joined: a riveted steel box. 32 x 32, origin = middle of the lower edge.
func _pipe_joint() -> ArrayMesh:
	var m := HdMesh.new()
	var steel := look.colour("colours.pipe_box", Color("#a4b3ad"))
	m.tint = steel.darkened(0.28)
	m.xf.origin = Vector3(0, 16, 0)
	m.add_round_box(Vector3(31.4, 31.4, 31.4), 2.0, 3)
	m.tint = steel
	m.xf.origin = Vector3(0, 16, 1.0)
	m.add_round_box(Vector3(26.0, 26.0, 32.4), 2.4, 3)
	m.tint = steel.lightened(0.35)
	for x in [-9.4, 9.4]: for y in [6.6, 25.4]:
		m.xf.origin = Vector3(x, y, 17.2)
		m.add_blob(Vector3(1.9, 1.9, 1.5), 14)
	return m.build(null, look.material("iron"))


## Two pipes that cross. The one in front goes on, the other one passes behind it.
func _pipe_cross_up() -> ArrayMesh: return _cross(0.0)
func _pipe_cross_lying() -> ArrayMesh: return _cross(PI / 2)

func _cross(turn: float) -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = _pipe_colour()
	m.xf = Transform3D(Basis(Vector3.BACK, turn), Vector3(0, 16, 0))
	m.add_lathe(PackedVector2Array([Vector2(15.2, 16), Vector2(15.2, -16)]), 48)
	m.tint = _pipe_colour().darkened(0.12)
	m.xf = Transform3D(Basis(Vector3.BACK, turn + PI / 2), Vector3(0, 16, -3.0))
	m.add_lathe(PackedVector2Array([Vector2(15.1, 16), Vector2(15.1, -16)]), 48)
	return m.build(null, look.material("pipe"))


func _pipe_mouth() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = _pipe_colour()
	var p := PackedVector2Array()
	p.append_array([Vector2(12.2, -9), Vector2(12.2, -1.2)])
	for i in 6:
		var a := PI * (1.0 - i / 5.0)
		p.append(Vector2(14.1 + 1.9 * cos(a), -1.5 + 1.5 * sin(a)))
	for i in 5:
		var a := PI / 2 * i / 4.0
		p.append(Vector2(14.6 + 1.4 * cos(a), -PIPE_MOUTH + 2.0 - 2.0 * sin(a)))
	p.append(Vector2(13.0, -PIPE_MOUTH))
	m.add_lathe(p, 48)
	m.tint = Color(0.01, 0.03, 0.02)
	m.add_lathe(PackedVector2Array([Vector2(0.0, -8.9), Vector2(12.3, -8.9)]), 32)
	m.tint = _pipe_colour(true)
	m.add_lathe(PackedVector2Array([Vector2(15.25, -PIPE_MOUTH + 0.4), Vector2(15.15, -16.0)]), 48)
	return m.build(null, look.material("pipe"))


## 1 pixel high, stretched to the length of the pipe.
func _pipe_body() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = _pipe_colour()
	m.add_lathe(PackedVector2Array([Vector2(15.2, 0), Vector2(15.2, -1)]), 48)
	return m.build(null, look.material("pipe"))


# ---------------------------------------------------------------- plants

## Leaves on a group of balls: [centre, radius] each. Gives a node with the dark core and all leaves.
## Keep these parameters: styles H, I and J have their own version of this function.
func bush(balls: Array, seed: int, material := "leaf", depth := 1.0, size := 0.0, per := 0.0, hangs := false) -> Node3D:
	var node := Node3D.new()
	var core := HdMesh.new()
	core.tint = _c("leaf_core") if material == "leaf" else _c("far_leaf_core")
	for b in balls:
		core.xf.origin = b[0]
		core.add_blob(Vector3(b[1], b[1], b[1] * depth) * 0.84, 14)
	var mi := MeshInstance3D.new()
	mi.mesh = core.build()
	mi.material_override = look.material(material + "_core")
	node.add_child(mi)
	if size == 0.0: size = look.num("leaf.size", 5.0)
	if per == 0.0: per = look.num("leaf.density", 0.14)
	var rng := RandomNumberGenerator.new()
	rng.seed = seed
	var places := []
	for b in balls:
		var r: float = b[1]
		var count := int(4 * PI * r * r * per)
		var squash := Vector3(1, 1, depth)
		var close := []  # only balls that can reach this one
		for o in balls:
			if o != b and ((b[0] - o[0]) / squash).length() < r + o[1]: close.append([o[0], pow(o[1] * 0.93, 2.0)])
		for i in count:
			var y := 1.0 - 2.0 * (i + 0.5) / count
			var a := i * 2.399963 + rng.randf() * 0.5
			var s := sqrt(1.0 - y * y)
			var d := Vector3(cos(a) * s, y, sin(a) * s)
			if d.z < -0.35: continue
			var p: Vector3 = b[0] + d * Vector3(1, 1, depth) * r
			if p.y < -0.5 and not hangs: continue      # the ground is there
			var inside := false
			for o in close:
				if ((p - o[0]) / squash).length_squared() < o[1]:
					inside = true
					break
			if inside: continue
			var tangent := (Vector3.DOWN - d * d.dot(Vector3.DOWN) + Vector3(rng.randf() - 0.5, rng.randf() - 0.5, rng.randf() - 0.5) * look.num("leaf.messy", 0.9)).normalized()
			var dir := (tangent + d * look.num("leaf.lift", 0.45)).normalized()
			var x := dir.cross(d).normalized()
			var z := x.cross(dir).normalized()
			var k := size * (0.75 + 0.5 * rng.randf()) * clampf(r / 11.0, 0.7, 1.3)
			var up := (d + Vector3(0, 0.15, 0)).normalized()
			places.append([p - dir * k * 0.45, Basis(x * k * look.num("leaf.wide", 0.8), dir * k, z * k), Color(up.x * 0.5 + 0.5, up.y * 0.5 + 0.5, up.z * 0.5 + 0.5, rng.randf())])
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.use_colors = true
	mm.mesh = mesh("leaf")
	mm.instance_count = places.size()
	mm.buffer = HdGround.pack(places.map(func(p): return Transform3D(p[1], p[0])), places.map(func(p): return p[2]))
	var mmi := MultiMeshInstance3D.new()
	mmi.multimesh = mm
	mmi.material_override = look.material(material)
	node.add_child(mmi)
	return node


# One blade, 1 high, 1 wide, bends towards +z.
func _blade() -> ArrayMesh:
	var m := HdMesh.new()
	var steps := 4
	for i in steps + 1:
		var t := float(i) / steps
		var w := 0.5 * pow(1.0 - pow(t, 2.2), 0.8) * (0.6 + 0.4 * minf(t * 3.0, 1.0)) if i < steps else 0.0
		var p := Vector3(0, t, 0.16 * sin(PI * t) - 0.10 * t * t)
		m.vert(p + Vector3(-w, 0, 0), Vector3(-0.45, 0.2, 1), Vector2(0, t))
		m.vert(p + Vector3(w, 0, 0), Vector3(0.45, 0.2, 1), Vector2(1, t))
		if i: m.quad((i - 1) * 2 + 2, (i - 1) * 2 + 3, (i - 1) * 2 + 1, (i - 1) * 2)
	return m.build()


func _leaf() -> ArrayMesh:
	var m := HdMesh.new()
	var steps := 5
	for i in steps + 1:
		var t := float(i) / steps
		var w := 0.5 * sin(PI * pow(t, 0.8)) if i < steps else 0.0
		if i == 0: w = 0.08
		var bow := 0.16 * sin(PI * t)
		m.vert(Vector3(-w, t, bow - w * 0.3), Vector3(-0.5, 0.1, 1), Vector2(0.5 - w, t))
		m.vert(Vector3(0, t, bow), Vector3(0, 0.1, 1), Vector2(0.5, t))
		m.vert(Vector3(w, t, bow - w * 0.3), Vector3(0.5, 0.1, 1), Vector2(0.5 + w, t))
		if i:
			for k in 2: m.quad(i * 3 + k, i * 3 + k + 1, i * 3 + k - 2, i * 3 + k - 3)
	return m.build()


## A petal or a long leaf: from the origin along +y, bowed towards +z at the tip.
func _petal(m: HdMesh, length: float, wide: float, bow: float, inner: Color, outer: Color, point := 0.8) -> void:
	var first := m.v.size()
	var rows := 8
	for i in rows + 1:
		var t := float(i) / rows
		var w := wide * 0.5 * (sin(PI * pow(t, point)) if i < rows else 0.0) + 0.05
		for k in 5:
			var s := (k - 2) / 2.0
			var c := inner.lerp(outer, smoothstep(0.0, 0.8, t))
			m.vert(Vector3(w * s, length * (sin(t * 1.35) / sin(1.35)), bow * t * t + absf(s) * w * 0.35), Vector3(-s * 0.55, -bow * t / length, 1), Vector2(s, t), c)
	m.grid(first, rows + 1, 5, true)


func _flower_leaves(m: HdMesh, count: int, size: float) -> void:
	for i in count:
		var s := -1.0 if i % 2 else 1.0
		var tilt := s * (0.75 + 0.22 * (i / 2))
		m.xf = Transform3D(Basis(Vector3.BACK, -tilt) * Basis(Vector3.UP, s * 0.5), Vector3(s * 0.6, 0.3 + (i / 2) * 1.2, 1.5 - i * 0.5))
		_petal(m, size * (1.0 - 0.18 * (i / 2)), size * 0.36, size * 0.35, _c("stem_dark"), _c("stem"), 0.9)


func _stem(m: HdMesh, from: Vector2, to: Vector2, z: float) -> void:
	m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, z))
	m.tint = _c("stem_dark")
	var line := PackedVector2Array()
	for i in 7:
		var t := i / 6.0
		line.append(Vector2(lerpf(from.x, to.x, t * t), lerpf(from.y, to.y, t)))
	m.add_stroke(line, 1.0, 1.0, 0.45)
	m.tint = Color.WHITE


## The two blue tulips, 32 wide.
func _flower_blue() -> ArrayMesh:
	var m := HdMesh.new()
	for f in [[-4.0, 17.0, 1.25, 0.12, 0.0], [6.5, 12.5, 0.95, -0.35, 1.5]]:
		_stem(m, Vector2(f[0] * 0.25, 0), Vector2(f[0], f[1]), f[4])
		for i in 7:
			var a := TAU * i / 7.0 + 0.3
			var open := 0.42 if i % 2 else 0.26
			m.xf = Transform3D(Basis(Vector3.BACK, f[3]) * Basis(Vector3.UP, a) * Basis(Vector3.RIGHT, open), Vector3(f[0], f[1] - 1.0, f[4]))
			m.xf.basis = m.xf.basis.scaled_local(Vector3.ONE * f[2])
			_petal(m, 9.5, 6.5, -1.5, _c("blue_dark"), _c("blue"), 0.95)
	_flower_leaves(m, 4, 13.0)
	return m.build(null, look.material("petal"))


## The two pink blossoms, 32 wide.
func _flower_pink() -> ArrayMesh:
	var m := HdMesh.new()
	for f in [[-6.0, 17.0, 0.92, 0.25, 0.5], [6.0, 23.0, 1.12, -0.2, 0.0]]:
		_stem(m, Vector2(f[0] * 0.15, 0), Vector2(f[0], f[1]), f[4] - 1.0)
		var face := Basis(Vector3.BACK, f[3]) * Basis(Vector3.RIGHT, -0.25)
		for i in 5:
			m.xf = Transform3D((face * Basis(Vector3.BACK, TAU * i / 5.0)).scaled_local(Vector3.ONE * f[2]), Vector3(f[0], f[1], f[4] + 1.0))
			_petal(m, 6.6, 6.2, 1.5, _c("pink_dark"), _c("pink"), 1.25)
		m.xf = Transform3D(face, Vector3(f[0], f[1], f[4] + 1.6))
		m.tint = _c("pollen")
		m.add_blob(Vector3(1.6, 1.6, 1.1), 12)
		m.tint = Color.WHITE
	_flower_leaves(m, 4, 12.0)
	return m.build(null, look.material("petal"))


## White bells over leaves, 32 wide. The leaves come from bush().
func _bells() -> ArrayMesh:
	var m := HdMesh.new()
	for f in [[-10.0, 13.0], [-3.0, 17.5], [3.0, 11.0], [10.5, 16.5], [-6.5, 7.5]]:
		_stem(m, Vector2(f[0] * 0.8, 0), Vector2(f[0], f[1]), 6.0)
		for i in 6:
			m.xf = Transform3D(Basis(Vector3.UP, TAU * i / 6.0) * Basis(Vector3.RIGHT, PI - 0.5), Vector3(f[0], f[1] + 1.0, 7.0))
			_petal(m, 4.6, 3.4, 1.0, _c("bell_dark"), _c("bell"), 1.1)
	return m.build(null, look.material("petal"))


## Two small brown mushrooms, 32 wide.
func _toadstools() -> ArrayMesh:
	var m := HdMesh.new()
	for f in [[-6.5, 9.0, 7.6, 0.0], [6.5, 7.2, 6.6, 2.0]]:
		m.xf = Transform3D(Basis.IDENTITY, Vector3(f[0], 0, f[3]))
		m.tint = _c("toadstool_stem")
		m.add_lathe(PackedVector2Array([Vector2(1.3, f[1] - 1.0), Vector2(1.5, 3.0), Vector2(2.3, 0.0)]), 16)
		m.tint = _c("toadstool")
		var p := PackedVector2Array()
		for i in 9:
			var a := PI / 2 * i / 8.0
			p.append(Vector2(f[2] * sin(a), f[1] - 3.0 + (6.0 - 1.0) * cos(a)))
		p.append_array([Vector2(f[2] * 0.93, f[1] - 3.9), Vector2(1.2, f[1] - 2.6)])
		m.add_lathe(p, 28)
		m.tint = _c("toadstool_spot")
		for k in 5:
			var d := Vector3(sin(k * 1.35 - 2.7) * 0.75, 0.62, cos(k * 1.35 - 2.7) * 0.75 + 0.15).normalized()
			m.xf = Transform3D(Basis.IDENTITY, Vector3(f[0], f[1] - 3.0, f[3]) + d * Vector3(f[2], 5.0, f[2]) * 0.97)
			m.add_blob(Vector3(1.0, 0.75, 0.8), 8)
	return m.build(null, look.material("matte"))


## Wooden fence, 32 wide.
func _fence() -> ArrayMesh:
	var m := HdMesh.new()
	var tones := ["wood", "wood_light", "wood", "wood_light"]
	for row in 2:
		m.tint = _c("wood_dark")
		m.xf = Transform3D(Basis(Vector3.BACK, 0.03 - 0.05 * row), Vector3(0, 6.0 + row * 7.5, -1.2))
		m.add_round_box(Vector3(31.5, 2.6, 1.6), 0.6, 2)
	for i in 4:
		m.tint = _c(tones[i])
		var h: float = [19.0, 20.5, 18.5, 20.0][i]
		var w := 6.4
		m.xf = Transform3D(Basis(Vector3.BACK, [0.04, -0.03, 0.05, -0.05][i]), Vector3(-12.0 + i * 8.0, 0, 0.6))
		m.add_plate(PackedVector2Array([Vector2(-w / 2, 0), Vector2(w / 2, 0), Vector2(w / 2 - 0.2, h - 3.4), Vector2(0.4, h), Vector2(-w / 2 + 0.2, h - 3.0)]), 2.2, 0.6, 2)
		m.tint = _c("nail")
		for row in 2:
			m.xf.origin = Vector3(-12.0 + i * 8.0, 6.0 + row * 7.5, 1.8)
			m.add_blob(Vector3(0.6, 0.6, 0.4), 8)
	return m.build(null, look.material("wood"))


# ---------------------------------------------------------------- buildings

func _roof(m: HdMesh, at: Vector3, r: float, y0: float, y1: float, steps := 4, end := 0.0, seg := 28) -> void:
	m.xf.origin = at
	m.tint = _c("roof_trim")
	m.add_lathe(PackedVector2Array([Vector2(r * 0.7, y0 + 0.5), Vector2(r, y0 + 0.4), Vector2(r, y0 - 0.5), Vector2(r * 0.8, y0 - 0.8)]), seg)
	m.tint = _c("roof")
	for i in steps:
		var a := lerpf(r * 0.94, end, pow(float(i) / steps, 0.92))
		var b := lerpf(r * 0.94, end, pow(float(i + 1) / steps, 0.92))
		var h0 := lerpf(y0 + 0.4, y1, float(i) / steps)
		var h1 := lerpf(y0 + 0.4, y1, float(i + 1) / steps)
		m.add_lathe(PackedVector2Array([Vector2(b, h1), Vector2(a, h0 + 0.12), Vector2(a - 0.25, h0 - 0.12)]), seg)


func _flag(m: HdMesh, at: Vector3) -> void:
	m.xf.origin = at
	m.tint = _c("roof_trim")
	m.add_lathe(PackedVector2Array([Vector2(0.0, 6.6), Vector2(0.22, 6.4), Vector2(0.28, 0)]), 8)
	m.tint = _c("flag")
	m.add_plate(PackedVector2Array([Vector2(-4.4, 4.4), Vector2(-0.2, 3.0), Vector2(-0.2, 6.0)]), 0.4, 0.1, 1)


func _tower(m: HdMesh, at: Vector3, r: float, h: float, wall := "wall") -> void:
	m.xf.origin = at
	m.tint = _c(wall)
	m.add_lathe(PackedVector2Array([Vector2(r, h), Vector2(r, 0)]), 28)
	m.tint = _c("wall_trim")
	for y in [h - 0.5, h * 0.5, 0.8]:
		m.add_lathe(PackedVector2Array([Vector2(r, y + 0.6), Vector2(r + 0.35, y + 0.4), Vector2(r + 0.35, y - 0.4), Vector2(r, y - 0.6)]), 28)


func _window(m: HdMesh, at: Vector3, w: float, h: float, tilt := 0.0) -> void:
	m.xf = Transform3D(Basis(Vector3.UP, tilt), at)
	var p := PackedVector2Array([Vector2(-w / 2, 0), Vector2(w / 2, 0)])
	for i in 7:
		var a := PI * i / 6.0
		p.append(Vector2(cos(a) * w / 2, h - w / 2 + sin(a) * w / 2))
	m.tint = _c("wall_trim")
	var big := PackedVector2Array()
	for q in p: big.append((q - Vector2(0, h / 2)) * 1.3 + Vector2(0, h / 2))
	m.add_plate(big, 0.5, 0.1, 1)
	m.xf.origin += m.xf.basis.z * 0.22
	m.tint = _c("window")
	m.add_plate(p, 0.4, 0.1, 1)
	m.xf.basis = Basis.IDENTITY


## The castle on the hill, 97 wide, 81 high.
func _castle() -> ArrayMesh:
	var m := HdMesh.new()
	# main house
	m.tint = _c("wall")
	m.xf.origin = Vector3(0, 9.5, -6)
	m.add_round_box(Vector3(60, 21, 14), 0.8, 2)
	m.xf.origin = Vector3(0, 10.5, 1)
	m.add_round_box(Vector3(29, 21, 9), 0.8, 2)
	m.tint = _c("roof")
	m.xf.origin = Vector3.ZERO
	for s: float in [-1.0, 1.0]:  # roof of the house
		var first := m.v.size()
		for i in 7:
			var t := i / 6.0
			var x := lerpf(31.0, 6.0, t) * s
			var y := 20.5 + 9.5 * pow(t, 1.25)
			for q in [[y, -8.0], [20.0 - 0.8 * (1 - t), 4.0 + 3.5 * t]]:
				m.vert(Vector3(x, q[0], q[1]), Vector3(0.35 * s, 0.75, 0.6), Vector2(t, 0))
		m.grid(first, 7, 2, s > 0)
		m.xf.origin = Vector3(8.3 * s, 21.0, 5.5)
		m.tint = _c("roof_trim")
		m.xf.basis = Basis.IDENTITY
		m.add_round_box(Vector3(12, 1.2, 2.0), 0.4, 2)
		m.xf.origin = Vector3.ZERO
		m.tint = _c("roof")
	# gable with the coloured window
	m.tint = _c("wall")
	m.xf.origin = Vector3(0, 0, 6.2)
	m.add_plate(PackedVector2Array([Vector2(-6.4, 13.5), Vector2(6.4, 13.5), Vector2(6.4, 21.5), Vector2(0, 30.0), Vector2(-6.4, 21.5)]), 3.0, 0.4, 2)
	m.tint = _c("glass_frame")
	m.xf.origin = Vector3(0, 0, 7.7)
	m.add_plate(PackedVector2Array([Vector2(-4.6, 14.8), Vector2(4.6, 14.8), Vector2(4.6, 21.2), Vector2(0, 27.4), Vector2(-4.6, 21.2)]), 0.8, 0.2, 2)
	var glass := ["glass_a", "glass_b", "glass_c", "glass_d", "glass_e"]
	for i in 5:  # panes around a round middle
		m.tint = _c(glass[i])
		m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 0, 8.2))
		var a0 := PI / 2 + TAU * i / 5.0
		var a1 := PI / 2 + TAU * (i + 1) / 5.0
		var c := Vector2(0, 20.0)
		var reach := func(a: float) -> Vector2:
			var d := Vector2(cos(a), sin(a))
			var k := minf(3.8 / maxf(absf(d.x), 0.01), (4.4 if d.y < 0 else 6.0 - 2.4 * absf(d.x)) / maxf(absf(d.y), 0.01))
			return c + d * k
		m.add_plate(PackedVector2Array([c + Vector2(cos(a0 + 0.1), sin(a0 + 0.1)) * 1.8, reach.call(a0 + 0.06), reach.call((a0 + a1) / 2), reach.call(a1 - 0.06), c + Vector2(cos(a1 - 0.1), sin(a1 - 0.1)) * 1.8]), 0.5, 0.1, 1)
	m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 20.0, 8.2))
	m.tint = _c("flag")
	m.add_blob(Vector3(1.6, 1.6, 0.6), 14)
	# door
	_window(m, Vector3(0, 0.0, 5.9), 12.4, 12.4)
	m.tint = _c("door")
	for s: float in [-1.0, 1.0]:
		m.xf.origin = Vector3(2.6 * s, 4.6, 6.4)
		m.add_round_box(Vector3(4.9, 9.2, 1.0), 0.4, 2)
	for s: float in [-1.0, 1.0]:
		_window(m, Vector3(10.4 * s, 9.5, 5.7), 2.6, 5.0)
	# towers at the corners
	for s: float in [-1.0, 1.0]:
		_tower(m, Vector3(38.9 * s, -3, -4), 6.9, 21.8)
		_roof(m, Vector3(38.9 * s, 0, -4), 8.7, 19.0, 31.0, 5)
		_flag(m, Vector3(38.9 * s, 30.5, -4))
		_tower(m, Vector3(25.3 * s, -2, 4), 7.1, 18.8)
		_roof(m, Vector3(25.3 * s, 0, 4), 8.9, 17.0, 26.8, 5)
		_flag(m, Vector3(25.3 * s, 26.2, 4))
		for t in [-0.35, 0.35]:
			for y in [3.0, 9.8]:
				_window(m, Vector3(25.3 * s + sin(t) * 7.1, y, 4 + cos(t) * 7.1), 2.3, 3.4, t)
		_window(m, Vector3(38.9 * s + sin(0.1 * s) * 6.9, 10.5, -4 + 6.9), 2.4, 4.2, 0.1 * s)
	# the high tower in the middle
	_tower(m, Vector3(0, 28, -4), 9.0, 12.4)
	_window(m, Vector3(0, 32.0, 5.1), 4.6, 5.4)
	for s: float in [-1.0, 1.0]: _window(m, Vector3(5.6 * s, 32.4, -4 + 7.1), 2.2, 4.2, 0.67 * s)
	_roof(m, Vector3(0, 0, -4), 10.6, 40.6, 48.0, 3, 5.6)
	_tower(m, Vector3(0, 47, -4), 5.6, 14.6)
	m.tint = _c("wall_trim")
	for i in 10:
		var a := TAU * i / 10.0
		m.xf = Transform3D(Basis(Vector3.UP, a), Vector3(sin(a) * 6.1, 54.6, -4 + cos(a) * 6.1))
		m.add_round_box(Vector3(2.0, 1.8, 0.9), 0.25, 1)
	m.xf.basis = Basis.IDENTITY
	for a in [-0.75, 0.0, 0.75]:
		_window(m, Vector3(sin(a) * 5.6, 56.0, -4 + cos(a) * 5.6), 2.2, 4.0, a)
	_roof(m, Vector3(0, 0, -4), 7.5, 61.8, 75.0, 6, 0.4)
	m.tint = _c("roof_trim")
	m.xf.origin = Vector3(0, 75.2, -4)
	m.add_blob(Vector3(0.9, 0.9, 0.9), 10)
	m.add_lathe(PackedVector2Array([Vector2(0.0, 7.0), Vector2(0.3, 0)]), 8)
	return m.build(null, look.material("castle"))


# ---------------------------------------------------------------- goal

## Goal pole: ball, one tile of the pole, foot. All 32 wide, the pole stands in the middle.
func _pole_ball() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = _c("pole_ball")
	m.xf.origin = Vector3(0, 12, 0)
	m.add_blob(Vector3(4.2, 4.2, 4.2), 28)
	m.tint = _c("pole")
	m.xf.origin = Vector3.ZERO
	m.add_lathe(PackedVector2Array([Vector2(1.9, 9.4), Vector2(1.9, 8.4), Vector2(1.5, 8.2), Vector2(1.5, 0)]), 20)
	return m.build(null, look.material("pole"))


func _pole() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = _c("pole")
	m.add_lathe(PackedVector2Array([Vector2(1.5, 16), Vector2(1.5, 0)]), 20)
	return m.build(null, look.material("pole"))


func _pole_foot() -> ArrayMesh:
	var m := HdMesh.new()
	_wall_ring(m, 13.0, 0.0, 9.0, "fort")
	_wall_ring(m, 15.0, 9.0, 16.0, "fort_light")
	m.tint = Color(_c("fort_light"), 0)
	m.add_lathe(PackedVector2Array([Vector2(0, 14.5), Vector2(13.4, 14.5)]), 28)
	_teeth(m, 14.2, 15.6, 7, 3.6, 2.6, 2.4)
	return m.build(null, look.material("fort"))


# A round wall. Its texture place follows the wall.
func _wall_ring(m: HdMesh, r: float, y0: float, y1: float, colour: String, joints := true, seg := 36) -> void:
	m.tint = Color(_c(colour), 1.0 if joints else 0.0)
	var first := m.v.size()
	for y in [y1, y0]:
		for i in seg + 1:
			var a := TAU * i / seg
			m.vert(Vector3(sin(a) * r, y, cos(a) * r), Vector3(sin(a), 0, cos(a)), Vector2(wrapf(a + PI, 0, TAU) * r if i < seg / 2 else (a - PI) * r, -y))
	m.grid(first, 2, seg + 1)
	m.tint = Color(_c(colour), 0.0)
	m.add_lathe(PackedVector2Array([Vector2(maxf(r - 5.0, 0), y1), Vector2(r, y1)]), seg)
	m.add_lathe(PackedVector2Array([Vector2(r, y0), Vector2(maxf(r - 5.0, 0), y0)]), seg)


func _teeth(m: HdMesh, r: float, y: float, count: int, wide: float, high: float, deep: float) -> void:
	var keep := m.xf
	m.tint = Color(_c("fort_light"), 0.0)
	for i in count:
		var a := TAU * (i + 0.5) / count
		m.xf = keep * Transform3D(Basis(Vector3.UP, a), Vector3(sin(a) * r, y, cos(a) * r))
		m.add_round_box(Vector3(wide, high, deep), 0.5, 2)
	m.xf = keep


## The fort at the end of a level, 96 x 96. The door is left of the middle, like in the original.
func _fort() -> ArrayMesh:
	var m := HdMesh.new()
	var flat := Basis.from_scale(Vector3(1, 1, 0.45))
	m.xf = Transform3D(flat, Vector3.ZERO)
	_wall_ring(m, 44.0, 0, 47, "fort", true, 72)
	_wall_ring(m, 45.5, 0, 9, "fort", true, 72)
	_wall_ring(m, 48.0, 46, 57, "fort_light", true, 72)
	_wall_ring(m, 45.4, 42.5, 46, "fort_dark", false, 72)
	_wall_ring(m, 32.0, 57, 78, "fort", true, 60)
	_wall_ring(m, 37.0, 74.5, 78, "fort_dark", false, 60)
	_wall_ring(m, 39.0, 78, 87, "fort_light", true, 60)
	_teeth(m, 36.6, 91.0, 14, 9.0, 9.0, 7.0)
	for x in [-20.0, 0.0, 20.0]:  # windows of the upper part
		var z := sqrt(32.0 * 32.0 - x * x) * 0.45
		m.xf = Transform3D(Basis(Vector3.UP, asin(x / 32.0) * 0.55), Vector3(x, 58.5, z + 0.2))
		m.tint = Color(_c("fort_light"), 0.0)
		m.add_round_box(Vector3(10.5, 15.0, 1.6), 0.6, 2)
		m.tint = Color(0.05, 0.05, 0.06, 0)
		m.xf.origin += Vector3(0, 0.8, 0.6)
		m.add_round_box(Vector3(6.2, 11.0, 1.2), 0.3, 1)
	# door
	var p := PackedVector2Array([Vector2(-11, -0.5), Vector2(11, -0.5)])
	var q := PackedVector2Array([Vector2(-14, -0.5), Vector2(14, -0.5)])
	for i in 9:
		var a := PI * i / 8.0
		p.append(Vector2(cos(a) * 11, 26 + sin(a) * 9))
		q.append(Vector2(cos(a) * 14, 26 + sin(a) * 12.4))
	m.xf = Transform3D(Basis.IDENTITY, Vector3(-11, 0, 44.0 * 0.45 - 0.4))
	m.tint = Color(_c("fort_light"), 0.0)
	m.add_plate(q, 3.0, 0.8, 2)
	m.tint = Color(0.03, 0.03, 0.035, 0)
	m.xf.origin.z += 1.7
	m.add_plate(p, 0.4, 0.1, 1)
	return m.build(null, look.material("fort"))


## Tall tree, about 230 high, for the open background: bent trunk with branches, leaves in bunches.
func tree(seed: int, leaves: String) -> Node3D:
	var rng := RandomNumberGenerator.new()
	rng.seed = seed
	var m := HdMesh.new()
	m.tint = _c("bark")
	var lean := rng.randf_range(-14, 14)
	var balls := []
	var path := func(t: float) -> Vector3: return Vector3(lean * t * t + 5.0 * sin(t * 5.0 + seed), 175.0 * t, 0)
	_limb(m, path, 9.0, 4.5, 14, 14)
	var crown: Vector3 = path.call(1.0) + Vector3(0, 12, 0)
	for i in 7:
		var from: Vector3 = path.call(0.62 + 0.06 * i)
		var side := -1.0 if (i + seed) % 2 else 1.0
		var reach := Vector3(side * rng.randf_range(24, 58), rng.randf_range(16, 34), rng.randf_range(-20, 14))
		_limb(m, func(t: float) -> Vector3: return from + reach * t + Vector3(0, 7.0 * sin(t * PI), 0), 3.0, 1.0, 8, 8)
		for k in 3: balls.append([from + reach * rng.randf_range(0.7, 1.1) + Vector3(rng.randf_range(-11, 11), rng.randf_range(-4, 9), rng.randf_range(-9, 9)), rng.randf_range(8, 14)])
	for i in 22:  # a wide, loose crown
		var a := i * 2.399963
		var r := sqrt((i + 0.5) / 22.0)
		balls.append([crown + Vector3(cos(a) * r * 66.0, sin(a) * r * 24.0 - 10.0 * r * r, rng.randf_range(-16, 16)), rng.randf_range(11, 18)])
	var node := bush(balls, seed, leaves, 1.0, 5.4, 0.13)
	var trunk := MeshInstance3D.new()
	trunk.mesh = m.build(null, look.material("bark"))
	node.add_child(trunk)
	return node


func _limb(m: HdMesh, path: Callable, r0: float, r1: float, rows: int, seg: int) -> void:
	var first := m.v.size()
	for i in range(rows, -1, -1):
		var t := float(i) / rows
		var p: Vector3 = path.call(t)
		var along: Vector3 = (path.call(minf(t + 0.05, 1.0)) - path.call(maxf(t - 0.05, 0.0))).normalized()
		var x := Vector3.BACK.cross(along).normalized() * -1.0
		var z := x.cross(along)
		var r := lerpf(r0, r1, pow(t, 0.7)) * (1.0 + 0.5 * exp(-t * 14.0))
		for k in seg + 1:
			var a := TAU * k / seg
			var d := x * sin(a) + z * cos(a)
			m.vert(p + d * r * (1.0 + 0.06 * sin(a * 5.0 + t * 7.0)), d, Vector2(a, t))
	m.grid(first, rows + 1, seg + 1, z_flip(m, first, seg))


# True when the faces between two rings would look inwards.
static func z_flip(m: HdMesh, first: int, seg: int) -> bool:
	var a := m.v[first]
	var n := (m.v[first + 1] - a).cross(m.v[first + seg + 1] - a)
	return n.dot(m.n[first]) > 0.0


# ---------------------------------------------------------------- small plants that a style may scatter on the ground

func _fern() -> ArrayMesh:
	var m := HdMesh.new()
	for f in 9:
		var turn := -1.35 + 2.7 * f / 8.0
		var long := 15.0 - 3.5 * absf(turn)
		var face := Basis(Vector3.UP, turn * 0.8 + 0.35 * sin(f * 2.3)) * Basis(Vector3.BACK, -turn * 0.75)
		for i in 13:
			var t := (i + 1.0) / 13.0
			var at := Vector3(0, long * sin(t * 1.5) * 0.95, long * (1.0 - cos(t * 1.5)) * 0.55)
			var up := Vector3(0, cos(t * 1.5), 0.55 * sin(t * 1.5)).normalized()
			var wide := 3.6 * sin(PI * pow(t, 0.6)) + 0.4
			for side: float in [-1.0, 1.0]:
				m.xf = Transform3D(face * Basis(Vector3(side * 0.85, 0.5, 0).normalized(), up.cross(Vector3.RIGHT).normalized(), Vector3.BACK), Vector3(0, 0, 0))
				var o := face * at
				var tip := o + face * (Vector3(side * wide, 0, 0) + up * wide * 0.45)
				var c := _c("stem_dark").lerp(_c("stem"), 0.45 + 0.55 * t)
				m.xf = Transform3D.IDENTITY
				var q := face * up * 0.75
				var nor := (face * Vector3(side * 0.25, -0.5 * sin(t * 1.5), 1)).normalized()
				var i0 := m.vert(o - q, nor, Vector2.ZERO, c.darkened(0.25))
				m.vert(tip, nor, Vector2.ONE, c)
				m.vert(o + q, nor, Vector2.ZERO, c.darkened(0.15))
				if side > 0: m.idx.append_array([i0, i0 + 2, i0 + 1])
				else: m.idx.append_array([i0, i0 + 1, i0 + 2])
	return m.build(null, look.material("leafy"))


func _daisy() -> ArrayMesh:
	var m := HdMesh.new()
	for f in [[-2.0, 7.0, 0.8], [2.4, 5.0, 0.65]]:
		_stem(m, Vector2(f[0] * 0.4, 0), Vector2(f[0], f[1]), 0)
		for i in 9:
			m.xf = Transform3D((Basis(Vector3.RIGHT, -0.45) * Basis(Vector3.BACK, TAU * i / 9.0)).scaled_local(Vector3.ONE * f[2]), Vector3(f[0], f[1], 0.5))
			_petal(m, 2.6, 1.25, 0.4, Color(0.96, 0.96, 1.0), Color.WHITE, 1.2)
		m.xf = Transform3D(Basis.IDENTITY, Vector3(f[0], f[1], 0.9))
		m.tint = _c("pollen")
		m.add_blob(Vector3(0.75, 0.75, 0.5) * f[2] * 1.3, 8)
		m.tint = Color.WHITE
	return m.build(null, look.material("petal"))


func _pebble() -> ArrayMesh:
	var m := HdMesh.new()
	for f in [[-2.2, 2.0, 1.5], [1.6, 1.4, 1.1], [3.8, 0.9, 0.7]]:
		m.tint = _c("pebble").lerp(Color.WHITE, 0.06 * f[0])
		m.xf.origin = Vector3(f[0], f[2] * 0.4, 0)
		m.add_blob(Vector3(f[1], f[2], f[1]), 14, 0.12, int(f[0] * 7))
	return m.build(null, look.material("stone"))


## Rough stone for the rims of rock ground, 2 wide, scaled by whoever places it.
func _lump() -> ArrayMesh:
	var m := HdMesh.new()
	m.add_blob(Vector3.ONE, 12, 0.30, 3)
	return m.build(null, look.material("rim_stone"))


## Smooth toy block of the bonus rooms: a frame around a sunk square.
func _toy() -> ArrayMesh:
	var m := HdMesh.new()
	_toy_block(m, 16.0, _c("toy"), _c("toy_inner"))
	return m.build(null, look.material("toy"))


## The large one with a star, 32 x 32, origin = middle of the lower edge.
func _toy_star() -> ArrayMesh:
	var m := HdMesh.new()
	m.xf.origin = Vector3(0, 16, 0)
	_toy_block(m, 32.0, _c("toy_red"), _c("toy_red_inner"))
	m.tint = _c("toy_red_star")
	m.xf.origin = Vector3(0, 15.4, 7.4)
	_star(m, 9.5, 2.0)
	return m.build(null, look.material("toy"))


func _toy_block(m: HdMesh, size: float, c: Color, inner: Color) -> void:
	var at := m.xf.origin
	m.tint = inner
	m.xf.origin = at + Vector3(0, 0, -1.2)
	m.add_round_box(Vector3(size - 1.0, size - 1.0, 15.0), 1.0, 2)
	m.tint = c
	var w := 2.6 if size < 20.0 else 3.4
	for side: float in [-1.0, 1.0]:
		m.xf.origin = at + Vector3(0, side * (size - w) * 0.5, 0)
		m.add_round_box(Vector3(size - 0.3, w - 0.15, 17), 0.8, 3)
		m.xf.origin = at + Vector3(side * (size - w) * 0.5, 0, 0)
		m.add_round_box(Vector3(w - 0.15, size - 0.3, 17), 0.8, 3)
	m.xf.origin = at


## Star with a ridge from the middle to every point, radius r, deep towards the viewer.
func _star(m: HdMesh, r: float, deep: float) -> void:
	for i in 10:
		var a := PI / 2 + TAU * i / 10.0
		var b := PI / 2 + TAU * (i + 1) / 10.0
		var p := Vector3(cos(a), sin(a), 0) * (r if i % 2 == 0 else r * 0.50)
		var q := Vector3(cos(b), sin(b), 0) * (r * 0.50 if i % 2 == 0 else r)
		var top := Vector3(0, 0, deep)
		var n := (p - top).cross(q - top).normalized()
		if n.z < 0.0: n = -n
		var f := m.vert(top, n)
		m.vert(q, n)
		m.vert(p, n)
		m.idx.append_array([f, f + 1, f + 2])
		var out := (p + q).normalized()
		m.quad(m.vert(q, out), m.vert(p, out), m.vert(p - Vector3(0, 0, 2), out), m.vert(q - Vector3(0, 0, 2), out))


## Wall of the bonus rooms: a chequered pattern of padded squares, every second one with a star. 256 x 256, repeats. Origin =
## upper left corner.
func _star_wall() -> ArrayMesh:
	var m := HdMesh.new()
	for y in 8:
		for x in 8:
			var star := (x + y) % 2 == 0
			m.tint = _c("quilt_a") if star else _c("quilt_b")
			m.xf.origin = Vector3(16 + x * 32, -16 - y * 32, 0.0 if star else -1.5)
			m.add_round_box(Vector3(31.6, 31.6, 8), 1.8, 3)
			if star:
				m.tint = _c("quilt_star")
				m.xf.origin.z = 4.0
				_star(m, 13.0, 1.8)
	m.xf = Transform3D.IDENTITY
	m.tint = _c("quilt_b").darkened(0.5)
	var f := m.v.size()
	for q in [[0, 0], [256, 0], [256, -256], [0, -256]]: m.vert(Vector3(q[0], q[1], -3), Vector3.BACK)
	m.quad(f, f + 1, f + 2, f + 3)
	return m.build(null, look.material("quilt"))


## Half high ledge of two stones in the upper half of a tile.
func _ledge() -> ArrayMesh:
	var m := HdMesh.new()
	for i in 2:
		m.tint = _c("ledge") if i else _c("ledge").darkened(0.12)
		m.xf.origin = Vector3(-4.0 + i * 8.0, 4.2, 0)
		m.add_round_box(Vector3(7.7, 7.6, 14), 1.2, 3)
	return m.build(null, look.material("block"))


## Hard grey block with a sunk, slanted frame around a raised square.
func _metal() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = _c("metal").darkened(0.25)
	m.add_round_box(Vector3(16, 16, 15), 1.0, 2)
	m.xf.origin.z = 1.0
	for i in 4:  # four slanted sides, each with its own light
		var a := PI / 2 * i + PI / 4
		var p := Vector2.from_angle(a) * 10.6
		var q := Vector2.from_angle(a + PI / 2) * 10.6
		var n := Vector3((p + q).x, (p + q).y, 13).normalized()
		m.tint = _c("metal") * (1.1 if i == 0 else 0.95)
		m.quad(m.vert(Vector3(p.x, p.y, 7) * Vector3(0.55, 0.55, 1) + Vector3(0, 0, 3.4), n), m.vert(Vector3(p.x, p.y, 7), n), m.vert(Vector3(q.x, q.y, 7), n), m.vert(Vector3(q.x, q.y, 7) * Vector3(0.55, 0.55, 1) + Vector3(0, 0, 3.4), n))
	m.tint = _c("metal").lightened(0.15)
	m.xf.origin.z = 9.0
	m.add_round_box(Vector3(8.6, 8.6, 5.4), 0.7, 2)
	return m.build(null, look.material("used"))


## Block with a pyramid on its front.
func _pyramid() -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = _c("pyramid").darkened(0.35)
	m.add_round_box(Vector3(16, 16, 14), 0.8, 2)
	for i in 4:
		var a := Vector2.from_angle(PI / 2 * i + PI / 4) * 10.6
		var b := Vector2.from_angle(PI / 2 * i + PI * 0.75) * 10.6
		var n := Vector3((a + b).x, (a + b).y, 16).normalized()
		var f := m.vert(Vector3(0, 0, 11.5), n, Vector2.ZERO, _c("pyramid"))
		m.vert(Vector3(a.x, a.y, 7), n, Vector2.ZERO, _c("pyramid"))
		m.vert(Vector3(b.x, b.y, 7), n, Vector2.ZERO, _c("pyramid"))
		m.idx.append_array([f, f + 2, f + 1])
	return m.build(null, look.material("block"))
