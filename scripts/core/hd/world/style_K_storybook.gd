extends StyleWorld
## K Storybook: a picture book page in watercolour. Thin uneven paint on rough paper, grass and leaves in single strokes of the
## brush, a soft pencil line around everything one can touch, warm light and violet shadows.

var _blade := StylePlants.stroke(1.0, 0.16)


func earth_piece(g: StyleGround, chunk: int) -> Node3D:
	return one(g.earth(chunk, 9.0, -14.0, 3.0), "earth")


func top_piece(g: StyleGround, part: Dictionary) -> Node3D:
	var m := HdMesh.new()
	var pts := g.cover(m, part, 1.0, _wash_cut)
	m.col.fill(look.colour("grass.ground"))
	var node := one(m.build(), "meadow")
	var places := []
	var tones := []
	_strokes(pts, part, places, tones)
	node.add_child(many(_blade, look.material("stroke"), places, tones))
	return node


# The wet green wash below the strokes, running down in tongues.
func _wash_cut(x: float, y: float, end: float) -> PackedVector2Array:
	var hang := 6.0 + 2.2 * sin(x * 0.23 + y) + 1.7 * sin(x * 0.61) + 1.0 * sin(x * 1.37 + 2.0)
	var out := 1.4 * minf(1.0, end / 4.0)
	hang *= 0.45 + 0.55 * minf(1.0, end / 5.0)
	var p := PackedVector2Array([Vector2(-1.5, -14.5), Vector2(0.0, -14), Vector2(0.1, -6), Vector2(0.1, 4), Vector2(0.0, 8.5 + out)])
	for i in 6:
		var t := (i + 1) / 6.0
		p.append(Vector2(-hang * t, 9.2 + out - 0.5 * t))
	return p


# Rows of strokes from back to front and from the edge downwards, dark ones first, light ones on top.
func _strokes(pts: Array, part: Dictionary, places: Array, tones: Array) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = part.seed
	var palette: Array = look.get_at("grass.tones")
	var rows: Array = look.get_at("grass.rows")
	for row in rows:  # [t on the cover, strokes per pixel, length, width, first tone, tones, stands up]
		for i in int(pts.size() * float(row[1])):
			var c := rng.randf() * (pts.size() - 1.01)
			var at := StyleGround.on_cover(pts, c, row[0] + rng.randf_range(-0.03, 0.03))
			var len: float = row[2] * rng.randf_range(0.7, 1.2)
			var up: bool = row[6] > 0.0
			var swing := sin(at[0].x * 0.09 + part.y) * 0.25
			var dir := Vector3(rng.randfn(swing, 0.28), 1.0, 0.25) if up else Vector3(rng.randfn(swing, 0.30), -1.0, 0.22)
			dir = dir.normalized()
			var x := dir.cross(Vector3(0, 0, 1)).normalized()
			if not up: x = -x
			var wide: float = row[3] * rng.randf_range(0.7, 1.3)
			var tone := Color.html(palette[clampi(int(row[4]) + rng.randi() % int(row[5]), 0, palette.size() - 1)])
			tone.a = rng.randf()
			var basis := Basis(x * wide, dir * len, x.cross(dir) * len)
			places.append(Transform3D(basis, at[0] + Vector3(0, 0.4 if up else 0.9, rng.randf_range(0.2, 1.0))))
			tones.append(tone)


func look_at_view(camera: Vector3, time: float) -> void:
	super(camera, time)
	(look.material("finish") as ShaderMaterial).set_shader_parameter("scroll", Vector2(fposmod(camera.x, 7140.0), fposmod(-camera.y, 7140.0)))


func new_shapes() -> HdShapes: return Shapes.new(look)
func new_back() -> StyleBack: return Back.new()


class Shapes extends HdShapes:
	func bush(balls: Array, seed: int, material := "leaf", depth := 1.0, _size := 0.0, _per := 0.0, _hangs := false) -> Node3D:
		var far := material != "leaf"
		var palette: Array = look.get_at("bush.far" if far else "bush.near")
		var node := MeshInstance3D.new()
		node.mesh = StylePlants.core(balls, Color.html(palette[0]), 0.93, depth)
		node.material_override = look.material("far_wash" if far else "wash")
		var places := []
		var tones := []
		for leaf in StylePlants.spread(balls, seed, look.num("bush.leaf", 6.0) * (1.5 if far else 1.0), look.num("bush.dense", 0.10) * (0.45 if far else 1.0), 1.0, 0.35, depth):
			places.append((leaf[0] as Transform3D).scaled_local(Vector3(0.62, 1.0, 1.0)))
			var tone := StylePlants.tone(palette, leaf[1], leaf[2], 0.40)
			tone.a = leaf[2]
			tones.append(tone)
		node.add_child(StyleWorld.many(mesh("dab"), look.material("far_dab" if far else "dab"), places, tones, not far))
		return node

	func _dab() -> ArrayMesh: return StylePlants.stroke(0.25, 0.10)


class Back extends StyleBack:
	func sky(parent: Node3D) -> void: parent.add_child(one(StyleBack.screen_quad(), look.material("sky"), false))

	func cloud(item: Dictionary) -> Node3D:
		var c := Color(fposmod(item.x * 0.137 + item.y * 0.311, 1.0), item.get("alpha", 1.0), item.get("haze", 0.0))
		return one(StyleBack.quad(item.w * 1.35, item.h * 1.5, c), look.material("cloud"), false)
