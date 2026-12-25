extends StyleWorld
## L Knitted wool: everything knitted, crocheted, felted or wound from yarn. Pattern blankets as earth, a braid along the edge with
## a fringe below it, pompom bushes, hills like woollen hats, clouds of fleece.

var _strand := strand_mesh()


func earth_piece(g: StyleGround, chunk: int) -> Node3D:
	return one(g.earth(chunk, 9.0, -14.0, 4.0), "blanket")


func top_piece(g: StyleGround, part: Dictionary) -> Node3D:
	var m := HdMesh.new()
	m.tint = look.colour("grass.top")
	var pts := g.cover(m, part, 1.0, _border)
	m.col.fill(m.tint)
	var node := one(m.build(), "border")
	var places := []
	var tones := []
	_fringe(pts, part, places, tones)
	node.add_child(many(_strand, look.material("fringe"), places, tones, true))
	var braid := HdMesh.new()
	_braid(braid, pts, part)
	node.add_child(one(braid.build(), "braid"))
	var hairs := HdMesh.new()
	var rng := RandomNumberGenerator.new()
	rng.seed = part.seed + 1
	for i in pts.size() * 3:
		var at := StyleGround.on_cover(pts, rng.randf() * (pts.size() - 1.01), rng.randf_range(0.30, 0.42))
		hairs.tint = look.colour("grass.top").lerp(Color("#d8f0a0"), rng.randf() * 0.6)
		hair(hairs, at[0] + Vector3(0, -0.4, 2.0), Vector3(rng.randfn(0.0, 0.8), rng.randf_range(0.2, 1.0), 0.5).normalized(), rng.randf_range(1.0, 2.0), rng)
	for i in pts.size():
		var at := StyleGround.on_cover(pts, rng.randf() * (pts.size() - 1.01), 0.35)
		hairs.tint = look.colour("grass.top").lerp(Color("#14502c"), rng.randf() * 0.7)
		hair(hairs, at[0] + Vector3(0, -rng.randf_range(7.5, 11.0), 2.2), Vector3(rng.randfn(0.0, 0.7), -1.0, 0.4).normalized(), rng.randf_range(1.0, 2.4), rng)
	node.add_child(one(hairs.build(), "hair"))
	return node


## One loose hair: a thin bent strip.
static func hair(m: HdMesh, at: Vector3, dir: Vector3, length: float, rng: RandomNumberGenerator, wide := 0.13) -> void:
	var side := dir.cross(Vector3.BACK).normalized() * wide * 0.5
	var bend := dir.cross(Vector3.BACK).normalized() * rng.randfn(0.0, 0.85) * length
	var f := m.v.size()
	for i in 4:
		var t := i / 3.0
		var p := at + dir * length * t + bend * t * t
		m.vert(p - side, Vector3.BACK)
		m.vert(p + side, Vector3.BACK)
	m.grid(f, 4, 2)


func _border(_x: float, _y: float, end: float) -> PackedVector2Array:
	var k := minf(1.0, end / 4.0)
	var p := PackedVector2Array([Vector2(-2, -14.5), Vector2(-0.2, -14), Vector2(0.1, -8), Vector2(0.1, 0), Vector2(0.0, 7)])
	for i in 7:
		var a := PI * 0.75 * i / 6.0
		p.append(Vector2(-2.6 + 2.6 * cos(a), 8.0 + 2.6 * k * sin(a)))
	return p


# Three fat strands wound around each other along the front edge. The top of the braid is the line one stands on.
func _braid(m: HdMesh, pts: Array, part: Dictionary) -> void:
	var tones: Array = look.get_at("grass.braid")
	var seg := 8
	for s in 3:
		m.tint = Color.html(tones[s])
		var first := m.v.size()
		var rows := pts.size() * 2 - 1
		for i in rows:
			var c := minf(i * 0.5, pts.size() - 1.001)
			var at: Vector3 = StyleGround.on_cover(pts, c, 0.35)[0]
			var x := part.line[0].x + part.a + c as float
			var end := 1.0
			if part.free_from: end = minf(end, (part.a + c - part.from + 0.3) / 2.5)
			if part.free_to: end = minf(end, (part.to - part.a - c + 0.3) / 2.5)
			var a := x / 13.0 * TAU + s * TAU / 3.0
			var o := Vector3(at.x, at.y - 2.0 + sin(a) * 0.75, 9.8 + sin(a * 2.0) * 0.9)
			var r := 1.25 * sqrt(clampf(end, 0.02, 1.0))
			for k in seg + 1:
				var b := TAU * k / seg
				m.vert(o + Vector3(0, cos(b) * r, sin(b) * r), Vector3(-cos(a) * 0.3, cos(b), sin(b)), Vector2(float(k) / seg, x / 5.0))
		m.grid(first, rows, seg + 1)


# Fringe: strands hang from the braid in three layers, a few loose ends stand up behind.
func _fringe(pts: Array, part: Dictionary, places: Array, tones: Array) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = part.seed
	var palette: Array = look.get_at("grass.tones")
	for row in 3:
		var x := 0.2 + row * 0.6
		while x < pts.size() - 1.0:
			var at: Vector3 = StyleGround.on_cover(pts, x, 0.35)[0]
			var long: float = [11.0, 8.6, 6.0][row] * rng.randf_range(0.85, 1.12)
			var b := Basis(Vector3.BACK, PI + rng.randfn(0.0, 0.07)) * Basis(Vector3.RIGHT, 0.05)
			places.append(Transform3D(b.scaled_local(Vector3(1.9, long, 1.9)), Vector3(at.x, at.y - 1.6, [8.8, 9.7, 10.6][row])))
			var tone := Color.html(palette[clampi(row * 2 + rng.randi() % 2, 0, palette.size() - 1)])
			tone.a = rng.randf()
			tones.append(tone)
			x += rng.randf_range(1.45, 1.9)
	var x := 3.0
	while x < pts.size() - 3.0:
		for i in 3:
			var at: Vector3 = StyleGround.on_cover(pts, x + i * 0.8, 0.12)[0]
			var b := Basis(Vector3.BACK, (1 - i) * 0.42 + rng.randfn(0.0, 0.1))
			places.append(Transform3D(b.scaled_local(Vector3(1.4, rng.randf_range(3.2, 5.0), 1.4)), at))
			var tone := Color.html(palette[2 + rng.randi() % 3])
			tone.a = rng.randf()
			tones.append(tone)
		x += rng.randf_range(9.0, 20.0)


## A strand with a round, slightly thicker end, 1 high, 1 wide.
static func strand_mesh(plain := false) -> ArrayMesh:
	var m := HdMesh.new()
	var line := [[0.0, 0.40], [0.2, 0.45], [0.45, 0.46], [0.7, 0.47], [0.86, 0.50], [0.95, 0.38], [1.0, 0.0]]
	if plain: line = [[0.25, 0.42], [0.82, 0.50], [0.95, 0.36], [1.0, 0.0]]  # for pompoms, where only the ends show
	var sides := 5 if plain else 7
	for r in line:
		for s in sides + 1:
			var a := TAU * s / sides
			m.vert(Vector3(sin(a) * r[1], r[0], cos(a) * r[1]), Vector3(sin(a), 0.1 if r[0] < 0.9 else 0.7, cos(a)), Vector2(float(s) / sides, r[0]))
	m.grid(0, line.size(), sides + 1, true)
	return m.build()


func new_shapes() -> HdShapes: return Shapes.new(look)
func new_back() -> StyleBack: return Back.new()


## Short ends of yarn standing out from balls: pompoms. tones from dark to light.
static func pompom(balls: Array, seed: int, tones: Array, length: float, wide: float, dense: float, places: Array, colours: Array, depth := 1.0) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = seed
	for b in balls:
		var r: float = b[1]
		var count := int(4 * PI * r * r * dense)
		for i in count:
			var y := 1.0 - 2.0 * (i + 0.5) / count
			var a := i * 2.399963 + rng.randf() * 0.5
			var s := sqrt(1.0 - y * y)
			var d := Vector3(cos(a) * s, y, sin(a) * s)
			if d.z < -0.35: continue
			var tip: Vector3 = b[0] + d * Vector3(1, 1, depth) * r * rng.randf_range(0.94, 1.05)
			if tip.y < 0.2: continue
			var inside := false
			for o in balls:
				if o != b and ((tip - o[0]) / Vector3(1, 1, depth)).length() < o[1] * 0.88: inside = true
			if inside: continue
			var dir := (d + Vector3(rng.randf() - 0.5, rng.randf() - 0.5, rng.randf() - 0.5) * 0.35).normalized()
			var x := dir.cross(Vector3.UP if absf(dir.y) < 0.9 else Vector3.RIGHT).normalized()
			var k := length * clampf(r / 10.0, 0.6, 1.4)
			places.append(Transform3D(Basis(x * wide, dir * k, x.cross(dir) * wide), tip - dir * k))
			var tone := StylePlants.tone(tones, d, rng.randf(), 0.35)
			tone.a = rng.randf()
			colours.append(tone)


class Shapes extends HdShapes:
	func bush(balls: Array, seed: int, material := "leaf", depth := 1.0, _size := 0.0, _per := 0.0, _hangs := false) -> Node3D:
		var far := material != "leaf"
		var tones: Array = look.get_at("bush.far" if far else "bush.near")
		var node := MeshInstance3D.new()
		node.mesh = StylePlants.core(balls, Color.html(tones[0]), 0.80, depth)
		node.material_override = look.material("far_felt" if far else "felt")
		var places := []
		var colours := []
		load("res://scripts/core/hd/world/style_L_wool.gd").pompom(balls, seed, tones, 4.5, 1.5 if far else 1.05, 0.38 if far else 0.85, places, colours, depth)
		node.add_child(StyleWorld.many(mesh("strand"), look.material("far_yarn" if far else "yarn"), places, colours, not far))
		if not far: node.add_child(_halo(balls, seed, Color.html(tones[-1]), 1.6, 1.9))
		return node

	# Hairs around a group of balls.
	func _halo(balls: Array, seed: int, tone: Color, dense: float, long: float, depth := 1.0) -> MeshInstance3D:
		var m := HdMesh.new()
		m.tint = tone
		var rng := RandomNumberGenerator.new()
		rng.seed = seed
		for b in balls:
			for i in int(b[1] * b[1] * dense):
				var d := Vector3(rng.randfn(), rng.randfn(), absf(rng.randfn()) * 0.5).normalized()
				var p: Vector3 = b[0] + d * Vector3(1, 1, depth) * b[1] * 1.0
				if p.y > 0.5: load("res://scripts/core/hd/world/style_L_wool.gd").hair(m, p, (d + Vector3(rng.randfn(), rng.randfn(), 0) * 0.45).normalized(), long * rng.randf_range(0.5, 1.2), rng)
		var node := MeshInstance3D.new()
		node.mesh = m.build()
		node.material_override = look.material("hair")
		node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		return node

	# Hairs along the edges of a block.
	func _fuzzy(mesh: ArrayMesh, tone: String) -> ArrayMesh:
		var m := HdMesh.new()
		var rng := RandomNumberGenerator.new()
		rng.seed = 3
		for i in 150:
			var s := rng.randf_range(-7.0, 7.0)
			var k := i % 4
			var d := [Vector3.UP, Vector3.DOWN, Vector3.LEFT, Vector3.RIGHT][k] as Vector3
			m.tint = _c(tone).lerp(Color.WHITE, rng.randf() * 0.3)
			var at := d * 7.6 + (Vector3.RIGHT if k < 2 else Vector3.UP) * s + Vector3(0, 0, rng.randf_range(4.5, 7.5))
			load("res://scripts/core/hd/world/style_L_wool.gd").hair(m, at, (d + Vector3(rng.randfn(), rng.randfn(), 0.8) * 0.45).normalized(), rng.randf_range(0.7, 1.6), rng, 0.11)
		return m.build(mesh, look.material("hair"))

	func _question() -> ArrayMesh: return _fuzzy(super(), "gold")
	func _brick() -> ArrayMesh: return _fuzzy(super(), "brick")
	func _stone() -> ArrayMesh: return _fuzzy(super(), "block")
	func _used() -> ArrayMesh: return _fuzzy(super(), "used")

	func _strand() -> ArrayMesh: return load("res://scripts/core/hd/world/style_L_wool.gd").strand_mesh(true)


class Back extends StyleBack:
	func sky(parent: Node3D) -> void:
		var m: ShaderMaterial = look.material("sky")
		var tones := PackedColorArray()
		for c in look.get_at("sky.tones"): tones.append(Color.html(c))
		m.set_shader_parameter("tones", tones)
		parent.add_child(one(StyleBack.screen_quad(), m, false))

	func dome(item: Dictionary) -> Node3D:  # not so deep, so that no hat pokes through the bushes in front of it
		var m := super(item)
		m.scale.z = 0.42
		return m

	## Fleece: pompoms of white wool on a felt body, held by a stitched border of blue thread.
	func cloud(item: Dictionary) -> Node3D:
		var far: bool = item.get("haze", 0.0) > 0.0
		var key := "cloud%s_%s_%d" % [item.w, item.h, int(item.x) % 3]
		if not _kept.has(key):
			var balls := []
			var seed := item.x + item.y * 3.0 as float
			var n := maxi(4, int(item.w / item.h * 1.7))
			for i in n:
				var f := (i + 0.5) / n * 2.0 - 1.0
				var arch := sqrt(1.0 - f * f)
				var r: float = item.h * (0.22 + 0.24 * arch) * (0.85 + 0.35 * StyleGround.rnd(i, seed))
				balls.append([Vector3(f * (item.w * 0.5 - item.h * 0.2), r * 0.8 + item.h * 0.22 * arch * StyleGround.rnd(i, seed + 5.0), 0), r])
			var tones: Array = look.get_at("cloud.far" if far else "cloud.near")
			var places := []
			var colours := []
			load("res://scripts/core/hd/world/style_L_wool.gd").pompom(balls, int(seed), tones, 6.5, 1.15, 0.95, places, colours, 0.7)
			var body := one(StylePlants.core(balls, Color.html(tones[1]), 0.82, 0.7), look.material("far_felt"))
			body.add_child(StyleWorld.many(shapes.mesh("strand"), look.material("fleece"), places, colours, true))
			body.add_child(shapes._halo(balls, int(seed), Color.html(tones[-1]), 2.6, 2.1, 0.7))
			_kept[key] = body
		var node := Node3D.new()
		var m: Node3D = _kept[key].duplicate()
		m.position.y = -item.h * 0.45
		node.add_child(m)
		return node
