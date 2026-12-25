extends StyleWorld
## H Miniature: the level as a model railway layout on a table. Carved plaster rock, static grass, foam bushes, hand painted
## parts, cotton wool clouds on threads, a painted board as sky, a warm lamp and a lens with little depth of focus.


var _tuft := tuft_mesh()


func earth_piece(g: StyleGround, chunk: int) -> Node3D:
	return one(g.earth(chunk, 9.0, -17.0, 2.2), "rock")


func top_piece(g: StyleGround, part: Dictionary) -> Node3D:
	var mat := HdMesh.new()
	var pts := g.cover(mat, part, 1.0, _mat_cut)
	var node := one(mat.build(), "mat")
	var places := []
	var tones := []
	_sow(pts, part, places, tones)
	node.add_child(many(_tuft, look.material("fibre"), places, tones))
	return node


# The mat below the fibres: a torn edge that hangs a little over the rock.
func _mat_cut(x: float, y: float, end: float) -> PackedVector2Array:
	var n := StyleGround.rnd(floorf(x / 3.0), y) * 0.4 + 0.5 + 0.35 * sin(x * 0.21 + y) + 0.25 * sin(x * 0.57)
	var hang := 4.0 + 3.6 * n
	var out := 0.7 + 0.5 * sin(x * 0.4)
	if end < 3.0: out *= end / 3.0
	var p := PackedVector2Array([Vector2(-1.5, -17), Vector2(-0.4, -16), Vector2(-0.5, -12), Vector2(-0.3, -7), Vector2(-0.6, -2), Vector2(-0.3, 4), Vector2(-0.4, 8.0 + out)])
	for i in 7:
		var t := (i + 1) / 7.0
		p.append(Vector2(-0.4 - hang * t, 8.4 + out + 0.8 * sin(t * PI) - 0.7 * t * t))
	return p


func _sow(pts: Array, part: Dictionary, places: Array, tints: Array) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = part.seed
	var per := look.num("fibres.per_pixel", 34.0)
	var size := look.num("fibres.length", 3.6)
	var tones := []
	for c in look.get_at("fibres.tones", ["#7fa038"]): tones.append(Color.html(c))
	var blossoms := []
	for c in look.get_at("fibres.blossoms", []): blossoms.append(Color.html(c))
	for i in int(pts.size() * per):
		var c := rng.randf() * (pts.size() - 1)
		var r := rng.randf()
		var top := r < 0.5
		var t := 0.10 + 0.40 * pow(r * 2.0, 0.6) if top else lerpf(0.47, 0.97, (r - 0.5) * 2.0)
		var at := StyleGround.on_cover(pts, c, t)
		var p: Vector3 = at[0]
		var out: Vector3 = at[1]
		if out.z < 0.0: out = -out
		var dir: Vector3
		var len := size * rng.randf_range(0.6, 1.15)
		if top:
			dir = Vector3(rng.randf_range(-0.45, 0.45), 1.0, rng.randf_range(-0.1, 0.55)).normalized()
			if p.z > 3.0: len *= 0.72  # the line where one stands stays clear
		else:
			dir = (Vector3(rng.randf_range(-0.7, 0.7), rng.randf_range(-0.9, 0.35), 0.0) + out * 0.8).normalized()
			len *= 0.85
		var x := dir.cross(Vector3(0, 0.3, 1).normalized()).normalized()
		var basis := Basis(x, dir, x.cross(dir)).rotated(dir, rng.randf() * TAU) if top else Basis(x, dir, x.cross(dir))
		var patch := sin(p.x * 0.043 + part.y) + sin(p.x * 0.117 + 2.0) * 0.7 + rng.randfn(0.0, 0.75) - (0.0 if top else 0.8)
		var tone: Color = tones[clampi(int((patch + 2.2) / 4.4 * tones.size()), 0, tones.size() - 1)]
		if top and p.z < 2.0 and not blossoms.is_empty() and rng.randf() < 0.012:
			tone = blossoms[rng.randi() % blossoms.size()]
			len *= 1.25
		places.append(Transform3D(basis.scaled_local(Vector3.ONE * len), p - dir * 0.3))
		tints.append(tone)


## A few stiff fibres from one point, 1 high.
static func tuft_mesh(count := 7) -> ArrayMesh:
	var m := HdMesh.new()
	for i in count:
		var a := TAU * i / count + 0.4
		var lean := 0.12 + 0.34 * StyleGround.rnd(i, 3.0)
		var h := 0.7 + 0.35 * StyleGround.rnd(i, 7.0)
		var root := Vector3(cos(a), 0, sin(a)) * 0.10
		var tip := root + Vector3(cos(a) * lean, h, sin(a) * lean)
		var w := Vector3(-sin(a), 0, cos(a)) * 0.055 + Vector3(0.05, 0, 0)
		var f := m.vert(root - w, Vector3(cos(a), 0.4, sin(a)), Vector2(0, 0))
		m.vert(root + w, Vector3(cos(a), 0.4, sin(a)), Vector2(1, 0))
		m.vert(tip + w * 0.35, Vector3(cos(a), 0.7, sin(a)), Vector2(1, 1))
		m.vert(tip - w * 0.35, Vector3(cos(a), 0.7, sin(a)), Vector2(0, 1))
		m.quad(f + 3, f + 2, f + 1, f)
	return m.build()


func new_shapes() -> HdShapes: return Shapes.new(look)
func new_back() -> StyleBack: return Back.new()


class Shapes extends HdShapes:
	## Foam: a dark lump with a thick layer of crumbs.
	func bush(balls: Array, seed: int, material := "leaf", depth := 1.0, _size := 0.0, _per := 0.0, _hangs := false) -> Node3D:
		var node := Node3D.new()
		var far := material != "leaf"
		var core := HdMesh.new()
		core.tint = look.colour("foam.core")
		for b in balls:
			core.xf.origin = b[0]
			core.add_blob(Vector3(b[1], b[1], b[1] * depth) * 0.86, 16, 0.10, seed)
		var mi := MeshInstance3D.new()
		mi.mesh = core.build()
		mi.material_override = look.material("foam_core")
		node.add_child(mi)
		var tones := []
		for c in look.get_at("foam.far" if far else "foam.near"): tones.append(Color.html(c))
		var rng := RandomNumberGenerator.new()
		rng.seed = seed
		var places := []
		var colours := []
		for b in balls:
			var r: float = b[1]
			for i in int(4 * PI * r * r * look.num("foam.crumbs", 0.8) * (0.45 if far else 1.0)):
				var d := Vector3(rng.randfn(), rng.randfn(), rng.randfn()).normalized()
				if d.z < -0.3: continue
				var lump := 1.0 + 0.10 * sin(d.x * 7.0 + seed) * sin(d.y * 6.0 + r)
				var p: Vector3 = b[0] + d * Vector3(1, 1, depth) * r * (lump * 0.93 + 0.07 * rng.randf())
				if p.y < 0.0: continue
				var k := rng.randf_range(0.55, 1.25) * look.num("foam.size", 1.1) * (1.5 if far else 1.0)
				places.append(Transform3D(Basis(Vector3(rng.randfn(), rng.randfn(), rng.randfn()).normalized(), rng.randf() * TAU).scaled_local(Vector3(k * rng.randf_range(0.7, 1.3), k, k)), p))
				var light := d.y * 0.32 + 0.45 + rng.randfn(0.0, 0.17)
				colours.append(tones[clampi(int(light * tones.size()), 0, tones.size() - 1)])
		node.add_child(StyleWorld.many(mesh("crumb"), look.material("crumb"), places, colours, true))
		return node

	# Triangles around a few points (each triple with nothing outside of it).
	static func _hull(q: PackedVector3Array) -> Array:
		var out := []
		for a in q.size():
			for b in q.size():
				for c in q.size():
					if a == b or b == c or a == c or a > b or a > c: continue
					var n := (q[c] - q[a]).cross(q[b] - q[a])
					var free := true
					for d in q.size():
						if d != a and d != b and d != c and n.dot(q[d] - q[a]) > 0.0: free = false
					if free: out.append([a, b, c])
		return out

	func _crumb() -> ArrayMesh:
		var m := HdMesh.new()
		var q := PackedVector3Array()  # twenty uneven faces
		for i in 12:
			var y := 1.0 - 2.0 * (i + 0.5) / 12.0
			var a := i * 2.399963
			q.append(Vector3(cos(a) * sqrt(1.0 - y * y), y, sin(a) * sqrt(1.0 - y * y)) * (0.8 + 0.4 * StyleGround.rnd(i, 1.0)))
		for t in _hull(q):
			var nor: Vector3 = (q[t[2]] - q[t[0]]).cross(q[t[1]] - q[t[0]]).normalized()
			var f := m.v.size()
			for k in t: m.vert(q[k], (nor + q[k]).normalized(), Vector2(0, 0.7 + 0.3 * q[k].y))
			m.idx.append_array([f, f + 1, f + 2])
		return m.build()


class Back extends StyleBack:
	func sky(parent: Node3D) -> void:
		parent.add_child(one(StyleBack.quad(1400, 700), look.material("board"), false))

	func cloud(item: Dictionary) -> Node3D:
		var node := super(item)
		if item.get("haze", 0.0) == 0.0:  # hangs on two threads
			for x in [-0.27, 0.22]:
				var b := HdMesh.new()
				b.tint = Color("#e9e4d6")
				b.xf.origin = Vector3(item.w * x, 60, -1)
				b.add_round_box(Vector3(0.28, 120, 0.28), 0.05, 1)
				node.add_child(one(b.build(), look.material("thread"), false))
		return node

	## A single track with a small train at the foot of the hills. It must never look like something to stand on: it is
	## small, pale, far out of focus and lies deep between the hill and the meadow.
	func more(width: float) -> void:
		var k := 0.203125
		var node := Node3D.new()
		layer(k, 0.06, look.num("stage.track", -70)).add_child(node)
		var small := look.num("track.size", 0.7)
		node.scale = Vector3.ONE * small
		var long := (width * k + 700.0) / small
		var m := HdMesh.new()
		m.tint = look.colour("track.bed")
		m.xf.origin = Vector3(long / 2 - 350, 0.0, 0)
		m.add_round_box(Vector3(long, 3.0, 15), 1.2, 2)
		m.tint = look.colour("track.wood")
		for i in int(long / 4.0):
			m.xf.origin = Vector3(i * 4.0 - 350, 1.8, 0)
			m.add_round_box(Vector3(1.8, 1.0, 11), 0.2, 1)
		m.tint = look.colour("track.rail")
		for z in [-3.2, 3.2]:
			m.xf.origin = Vector3(long / 2 - 350, 2.9, z)
			m.add_round_box(Vector3(long, 1.3, 0.8), 0.2, 1)
		var y := look.num("track.y", -84.0) / small
		var track := one(m.build(), look.material("track"))
		track.position.y = y
		node.add_child(track)
		var train := Node3D.new()
		train.add_child(one(_train(), look.material("train")))
		node.add_child(train)
		train.position = Vector3(look.num("track.train_x", 60.0), y + 3.5, 0)
		_moving.append([train, train.position.x, look.num("track.speed", -9.0), long])

	func _wheels(m: HdMesh, at: float, xs: Array, r: float) -> void:
		var keep := m.xf
		m.tint = look.colour("track.wheel")
		for x in xs:
			m.xf = Transform3D(Basis(Vector3.RIGHT, PI / 2), Vector3(at + x, r, 4.0))
			m.add_lathe(PackedVector2Array([Vector2(0, 0.6), Vector2(r * 0.6, 0.35), Vector2(r * 0.8, 0.7), Vector2(r, 0.6), Vector2(r, -0.6)]), 18)
		m.xf = keep

	func _train() -> ArrayMesh:
		var m := HdMesh.new()
		var engine := look.colour("track.engine")
		# engine: boiler, cab, chimney, dome
		_wheels(m, 0, [-7.5, -1.5, 4.5], 2.6)
		_wheels(m, 0, [9.5], 1.7)
		m.xf = Transform3D(Basis.IDENTITY, Vector3(0, 4.4, 0))
		m.tint = look.colour("track.wheel")
		m.add_round_box(Vector3(24, 1.6, 8), 0.4, 2)
		m.tint = engine
		m.xf = Transform3D(Basis(Vector3.BACK, PI / 2), Vector3(3, 8.6, 0))
		m.add_lathe(PackedVector2Array([Vector2(0, 9.0), Vector2(3.2, 8.8), Vector2(3.6, 8.2), Vector2(3.6, -9.0)]), 24)
		m.tint = look.colour("track.brass")
		for x in [-3.0, 3.0, 8.5]:
			m.xf = Transform3D(Basis(Vector3.BACK, PI / 2), Vector3(x + 3, 8.6, 0))
			m.add_lathe(PackedVector2Array([Vector2(3.6, 0.4), Vector2(3.85, 0.3), Vector2(3.85, -0.3), Vector2(3.6, -0.4)]), 24)
		m.xf = Transform3D(Basis.IDENTITY, Vector3(2.5, 12.0, 0))
		m.add_blob(Vector3(1.5, 1.7, 1.5), 14)
		m.tint = engine
		m.xf.origin = Vector3(-8.0, 10.4, 0)
		m.add_round_box(Vector3(7.5, 10.5, 8.2), 0.6, 2)
		m.tint = look.colour("track.wheel")
		m.xf.origin = Vector3(-8.0, 16.2, 0)
		m.add_round_box(Vector3(9.4, 1.3, 9.6), 0.5, 2)
		m.xf.origin = Vector3(9.0, 11.8, 0)
		m.add_lathe(PackedVector2Array([Vector2(0.9, 5.2), Vector2(1.7, 5.0), Vector2(1.3, 3.0), Vector2(1.0, 0)]), 16)
		m.tint = look.colour("track.glass")
		m.xf.origin = Vector3(-8.0, 12.4, 4.0)
		m.add_round_box(Vector3(4.2, 3.6, 0.6), 0.3, 2)
		var tones := ["track.car_a", "track.car_b", "track.car_a"]
		for i in 3:
			var x := -25.0 - i * 24.0
			_wheels(m, x, [-7.5, -4.0, 4.0, 7.5], 1.7)
			m.xf = Transform3D(Basis.IDENTITY, Vector3(x, 8.4, 0))
			m.tint = look.colour(tones[i])
			m.add_round_box(Vector3(21, 8.6, 8.4), 0.8, 3)
			m.tint = look.colour("track.cream")
			m.xf.origin = Vector3(x, 9.9, 0)
			m.add_round_box(Vector3(21.2, 3.6, 8.6), 0.4, 2)
			m.tint = look.colour("track.roof")
			m.xf.origin = Vector3(x, 13.2, 0)
			m.add_round_box(Vector3(22, 1.7, 9.4), 0.8, 3)
			m.tint = look.colour("track.glass")
			for w in 5:
				m.xf.origin = Vector3(x - 8.0 + w * 4.0, 10.0, 4.3)
				m.add_round_box(Vector3(2.7, 2.6, 0.5), 0.3, 2)
		return m.build()
