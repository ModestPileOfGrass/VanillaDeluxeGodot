extends StyleWorld
## M Anime sky: flat clean colours with coloured shadows and ink lines, towering summer clouds, sun rays, long grass with waves
## of wind running through it and petals in the air.

var _blade := StylePlants.stroke(1.0, 0.20)
var _petals: MultiMeshInstance3D


func earth_piece(g: StyleGround, chunk: int) -> Node3D:
	return one(g.earth(chunk, 9.0, -14.0, 1.6), "cliff")


func top_piece(g: StyleGround, part: Dictionary) -> Node3D:
	var m := HdMesh.new()
	var pts := g.cover(m, part, 1.0, _turf_cut)
	m.col.fill(look.colour("grass.ground"))
	var node := one(m.build(), "turf")
	var places := []
	var tones := []
	_sow(pts, part, places, tones)
	node.add_child(many(_blade, look.material("blade"), places, tones))
	return node


func _turf_cut(x: float, _y: float, end: float) -> PackedVector2Array:
	var hang := 4.6 + 1.2 * sin(x * 0.31) + 0.9 * sin(x * 0.83)
	var out := 1.6 * minf(1.0, end / 4.0)
	var p := PackedVector2Array([Vector2(-1.5, -14.5), Vector2(0.0, -14), Vector2(0.1, -6), Vector2(0.1, 4), Vector2(0.0, 8.0 + out)])
	for i in 6:
		var t := (i + 1) / 6.0
		p.append(Vector2(-hang * t, 9.0 + out - 0.6 * t * t))
	return p


# Tufts: blades of one tuft share tone and direction, so the grass reads as drawn shapes, not as noise.
func _sow(pts: Array, part: Dictionary, places: Array, tones: Array) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = part.seed
	var palette: Array = look.get_at("grass.tones")
	for row in look.get_at("grass.rows"):  # [t, tufts per pixel, blades, length, width, first tone, tones, stands up]
		var n := int(pts.size() * float(row[1]))
		for i in n:
			var c := (i + rng.randf()) / n * (pts.size() - 1.01)
			var lean := rng.randfn(0.10, 0.22)
			var tone := Color.html(palette[clampi(int(row[5]) + rng.randi() % int(row[6]), 0, palette.size() - 1)])
			var big := rng.randf_range(0.75, 1.25)
			for k in int(row[2]):
				var s: float = (k - (row[2] - 1) * 0.5)
				var at := StyleGround.on_cover(pts, clampf(c + s * float(row[4]) * 0.55, 0.0, pts.size() - 1.01), row[0])
				var up: bool = row[7] > 0.0
				var dir := Vector3(lean + s * 0.16, 1.0 if up else -1.0, 0.22).normalized()
				var len: float = row[3] * big * (1.0 - absf(s) * 0.13)
				var x := dir.cross(Vector3.BACK).normalized() * (1.0 if up else -1.0)
				tone.a = rng.randf()
				places.append(Transform3D(Basis(x * float(row[4]), dir * len, x.cross(dir) * len), at[0] + Vector3(0, 0.0 if up else 0.7, 0.3 + 0.12 * k)))
				tones.append(tone)


func open(from: HdCourse, style := "M_anime") -> void:
	super(from, style)
	if inside: return
	var m := HdMesh.new()
	for i in 6:
		var t := i / 5.0
		var w := 0.5 * sin(PI * pow(t, 0.8)) if i and i < 5 else 0.0
		m.vert(Vector3(-w, t - 0.5, 0.12 * sin(t * PI)), Vector3.BACK)
		m.vert(Vector3(w, t - 0.5, 0.12 * sin(t * PI)), Vector3.BACK)
	m.grid(0, 6, 2)
	var rng := RandomNumberGenerator.new()
	rng.seed = 5
	var places := []
	var tones := []
	var palette: Array = look.get_at("petals.tones")
	for i in int(look.num("petals.count", 26)):
		places.append(Transform3D(Basis.IDENTITY, Vector3(rng.randf() * 400.0, rng.randf() * 230.0, rng.randf_range(-60.0, -18.0))))
		var tone := Color.html(palette[rng.randi() % palette.size()])
		tone.a = rng.randf()
		tones.append(tone)
	_petals = many(m.build(), look.material("petals"), places, tones)
	_petals.custom_aabb = AABB(Vector3(-1e5, -1e5, -100), Vector3(2e5, 2e5, 200))
	add_child(_petals)


func look_at_view(camera: Vector3, time: float) -> void:
	super(camera, time)
	if not inside: (look.material("petals") as ShaderMaterial).set_shader_parameter("camera", camera)


func new_shapes() -> HdShapes: return Shapes.new(look)
func new_back() -> StyleBack: return Back.new()


class Shapes extends HdShapes:
	func bush(balls: Array, seed: int, material := "leaf", depth := 1.0, _size := 0.0, _per := 0.0, _hangs := false) -> Node3D:
		var far := material != "leaf"
		var palette: Array = look.get_at("bush.far" if far else "bush.near")
		var node := MeshInstance3D.new()
		node.mesh = StylePlants.core(balls, Color.html(palette[0]), 0.90, depth)
		node.material_override = look.material("far_body" if far else "body")
		var places := []
		var tones := []
		for leaf in StylePlants.spread(balls, seed, look.num("bush.leaf", 5.0) * (1.4 if far else 1.0), look.num("bush.dense", 0.2) * (0.5 if far else 1.0), 0.9, 0.55, depth):
			places.append((leaf[0] as Transform3D).scaled_local(Vector3(0.55, 1.0, 1.0)))
			var tone := StylePlants.tone(palette, leaf[1], leaf[2], 0.16)
			tone.a = leaf[2]
			tones.append(tone)
		node.add_child(StyleWorld.many(mesh("leaflet"), look.material("far_leaflet" if far else "leaflet"), places, tones, not far))
		return node

	func _leaflet() -> ArrayMesh: return StylePlants.stroke(0.6, 0.12, 4)


class Back extends StyleBack:
	func sky(parent: Node3D) -> void: parent.add_child(one(StyleBack.screen_quad(), look.material("sky"), false))

	# A heap of puffs. shape: function(x -1..1) -> height 0..1
	func _heap(w: float, h: float, size: float, seed: int, shape: Callable) -> ArrayMesh:
		var m := HdMesh.new()
		var rng := RandomNumberGenerator.new()
		rng.seed = seed
		var x := -w * 0.5 + size * 0.6
		while x < w * 0.5 - size * 0.5:
			var top: float = h * shape.call(x / (w * 0.5))
			var y := size * 0.2
			while y < maxf(top - size * 0.5, size * 0.3):
				var r := size * rng.randf_range(0.75, 1.2) * lerpf(1.1, 0.75, y / h)
				var c := Vector3(x + rng.randfn(0.0, size * 0.25), y, rng.randf_range(-0.3, 0.5) * size)
				var lean := Vector3(c.x / (w * 0.5) * 0.8, (y / maxf(top, 1.0)) * 1.4 - 0.5, 0.55).normalized()
				_puff(m, c, r, lean, y / h)
				for k in 7:  # smaller ones on the outside
					var a := rng.randf_range(-0.4, PI + 0.4)
					var d := Vector3(cos(a), sin(a), rng.randf_range(0.0, 0.7)).normalized()
					_puff(m, c + d * r * 0.78, r * rng.randf_range(0.34, 0.60), (lean + d * 0.7).normalized(), (y + d.y * r) / h)
				y += r * 1.05
			x += size * rng.randf_range(0.65, 0.95)
		return m.build()

	func _puff(m: HdMesh, c: Vector3, r: float, lean: Vector3, high: float) -> void:
		m.tint = Color(lean.x * 0.5 + 0.5, lean.y * 0.5 + 0.5, lean.z * 0.5 + 0.5, clampf(high, 0.0, 1.0))
		m.xf.origin = c
		m.add_blob(Vector3(r, r * 0.92, r * 0.8), 22 if r > 5.0 else 16)

	func cloud(item: Dictionary) -> Node3D:
		var far: bool = item.get("haze", 0.0) > 0.0
		var key := "cloud%s_%s_%d" % [item.w, item.h, int(item.x) % 3]
		if not _kept.has(key):
			var bump := fposmod(item.x * 0.37, 1.0) * 0.5 - 0.25
			_kept[key] = _heap(item.w * 0.96, item.h * 0.95, item.h * (0.30 if not far else 0.34), int(item.x),
				func(x: float) -> float: return sqrt(maxf(0.0, 1.0 - x * x)) * (0.62 + 0.38 * cos((x - bump) * 5.0)))
		var node := Node3D.new()
		var m := one(_kept[key], look.material("cloud_far" if far else "cloud"), false)
		m.position.y = -item.h * 0.42
		node.add_child(m)
		return node

	## Towers of cloud far behind the hills.
	func more(width: float) -> void:
		var node := layer(0.045, 0.02, look.num("stage.towers", -390))
		var shapes_ := []
		for i in 3:
			shapes_.append(_heap([250.0, 180.0, 210.0][i], [128.0, 84.0, 104.0][i], [17.0, 14.0, 15.0][i], 11 + i, [
				func(x: float) -> float: return maxf(0.32 * sqrt(maxf(0.0, 1.0 - x * x)), exp(-pow((x + 0.12) * 2.5, 2.0))) * (0.90 + 0.10 * sin(x * 19.0)),
				func(x: float) -> float: return sqrt(maxf(0.0, 1.0 - x * x)) * (0.72 + 0.28 * sin(x * 6.0 + 1.0)),
				func(x: float) -> float: return maxf(0.40 * sqrt(maxf(0.0, 1.0 - x * x)), exp(-pow((x - 0.25) * 2.2, 2.0))) * (0.88 + 0.12 * sin(x * 15.0))][i]))
		for t in look.get_at("sky.towers", []):  # [which, x, y of the foot, size]
			for n in range(-1, int((width * 0.045 + 500.0) / 640.0) + 1):
				var m := one(shapes_[int(t[0])], look.material("tower"), false)
				m.position = Vector3(t[1] + n * 640.0, t[2], -6.0 * t[0])
				m.scale = Vector3(t[3], absf(t[3]), absf(t[3]))
				node.add_child(m)
