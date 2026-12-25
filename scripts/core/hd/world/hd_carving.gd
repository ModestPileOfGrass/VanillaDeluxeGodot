extends RefCounted
## Blocks of 2 x 2 tiles with a carved skull over crossed bones in the walls of the castles. The stone itself is built by
## hd_masonry.gd, this puts the relief on it. Theme: "carved": {"up": upper left tile, "down": upper left tile of the one that
## stands on its head}.

static func build(cells: Dictionary, solid: Dictionary, look: HdTheme) -> Array[Node3D]:
	var out: Array[Node3D] = []
	var d = look.get_at("carved")
	if not d is Dictionary: return out
	var places := []
	for c: Vector2i in cells:
		var id: int = cells[c]
		if solid.has(c) and (id == int(d.up) or id == int(d.down)):
			places.append(Transform3D(Basis(Vector3.BACK, 0.0 if id == int(d.up) else PI), Vector3(c.x * 16.0 + 16.0, -c.y * 16.0 - 16.0, look.num("ground.front", 10.0) + look.num("masonry.out", 6.5) - 0.6)))
	if places.is_empty(): return out
	var many := MultiMesh.new()
	many.transform_format = MultiMesh.TRANSFORM_3D
	many.mesh = _relief(look)
	many.instance_count = places.size()
	for i in places.size(): many.set_instance_transform(i, places[i])
	var node := MultiMeshInstance3D.new()
	node.multimesh = many
	out.append(node)
	return out


# 32 x 32, middle at the origin.
static func _relief(look: HdTheme) -> ArrayMesh:
	var m := HdMesh.new()
	var light := look.colour("colours.carving", Color("#a3b8ac"))
	var dark := look.colour("colours.carving_deep", Color("#34433e"))
	var ball := func(x: float, y: float, z: float, r: Vector3, c: Color, turn := 0.0) -> void:
		m.tint = c
		m.xf = Transform3D(Basis(Vector3.BACK, turn), Vector3(x, y, z))
		m.add_blob(r, 20)
	m.tint = light * 0.92                                 # frame
	for side: float in [-1.0, 1.0]:
		m.xf = Transform3D(Basis.IDENTITY, Vector3(0, side * 14.2, 0.4))
		m.add_round_box(Vector3(30.4, 1.8, 2.2), 0.7, 2)
		m.xf = Transform3D(Basis.IDENTITY, Vector3(side * 14.2, 0, 0.4))
		m.add_round_box(Vector3(1.8, 26.8, 2.2), 0.7, 2)
	for side: float in [-1.0, 1.0]:                        # bones
		m.tint = light * (0.9 if side > 0.0 else 1.0)
		m.xf = Transform3D(Basis.IDENTITY, Vector3(0, -7.6, 1.2 if side > 0.0 else 1.8))
		m.add_stroke(PackedVector2Array([Vector2(-8.4 * side, 4.2), Vector2(8.4 * side, -4.2)]), 2.4, 2.2, 0.9)
		for q: float in [-1.0, 1.0]:
			ball.call(9.0 * q * side + 0.7, -7.6 - 4.4 * q + 1.1, 1.6, Vector3(1.9, 1.8, 1.4), light)
			ball.call(9.0 * q * side - 0.5, -7.6 - 4.4 * q - 1.1, 1.6, Vector3(1.9, 1.8, 1.4), light)
	ball.call(0.0, 5.6, 1.0, Vector3(8.4, 7.0, 3.4), light)  # skull
	ball.call(0.0, 0.2, 1.0, Vector3(5.6, 4.0, 3.0), light)
	for x: float in [-1.0, 1.0]:
		ball.call(x * 3.6, 4.0, 3.2, Vector3(2.5, 2.8, 1.5), dark, x * 0.3)
		ball.call(x * 6.4, 0.6, 1.6, Vector3(1.6, 1.8, 1.6), light)
	ball.call(0.0, 0.8, 3.4, Vector3(0.9, 1.3, 0.9), dark)
	for x: float in [-2.7, -0.9, 0.9, 2.7]:                # teeth
		m.tint = light.lightened(0.15)
		m.xf = Transform3D(Basis.IDENTITY, Vector3(x, -3.2, 2.6))
		m.add_round_box(Vector3(1.4, 2.4, 1.8), 0.5, 2)
	return m.build(null, look.material("block"))
