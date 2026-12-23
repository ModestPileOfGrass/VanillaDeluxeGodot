extends StyleWorld
## I Handmade clay: everything rolled, pressed and pinched from coloured modelling clay, filmed like stop motion.


func build_ground() -> void:
	var g := StyleGround.new(course.cells, course.behaviour, is_ground)
	for mesh in g.earth(10.0, -14.0, 5.5, 8): show_mesh(mesh, look.material("earth"))
	var m := HdMesh.new()
	m.tint = look.colour("grass.top")
	var covers := g.cover(m, 4.0, 1.0, _roll_cut)
	for i in m.col.size(): m.col[i] = m.tint
	show_mesh(m.build(), look.material("clay"))
	var drop := pinch_mesh()
	for c in covers:
		var places := []
		var tones := []
		_drops(c, places, tones)
		earth_node.add_child(many(drop, look.material("clay_leaf"), places, tones, true))


# A flat sausage of clay laid over the edge.
func _roll_cut(x: float, y: float, end: float) -> PackedVector2Array:
	var n := 0.5 + 0.5 * sin(x * 0.19 + y) + 0.45 * sin(x * 0.43) + 0.25 * sin(x * 0.91 + 1.0)
	var hang := 5.6 + 1.3 * n
	var out := 3.0 + 0.8 * n
	var k := sqrt(clampf(1.0 - pow(1.0 - end / 5.0, 2.0), 0.0, 1.0)) if end < 5.0 else 1.0
	out *= k
	hang *= 0.4 + 0.6 * k
	var p := PackedVector2Array([Vector2(-3, -15), Vector2(-0.6, -14.5), Vector2(0.2, -12), Vector2(0.1, -7), Vector2(0.25, -2), Vector2(0.15, 3)])
	for i in 11:
		var a := PI * i / 10.0
		p.append(Vector2(-hang * 0.5 + cos(a) * hang * 0.5 + 0.2 * (1.0 + cos(a)), 7.0 + (3.0 + out) * sin(a)))
	return p


# Pinched drops of clay hang from the edge like fat blades of grass: a dark row behind, a light one in front.
func _drops(cover: Array, places: Array, tones: Array) -> void:
	var pts: Array = cover[0]
	var palette: Array = look.get_at("grass.tones", ["#6bbf2f"])
	var rng := RandomNumberGenerator.new()
	rng.seed = hash([cover[1], cover[2], pts[0][0].x])
	for row in 2:
		var x := 0.4 + row * 1.7
		while x < pts.size() - 1.2:
			var w := rng.randf_range(3.0, 4.6)
			var long := [rng.randf_range(8.0, 11.0), rng.randf_range(5.5, 7.5)][row] as float
			var at := StyleGround.on_cover(pts, x, 0.80)
			var edge := minf(x, pts.size() - 1 - x)
			if edge < 3.0: long *= 0.65
			var lean := rng.randfn(0.0, 0.13)
			var b := Basis(Vector3.BACK, PI + lean) * Basis(Vector3.RIGHT, [0.04, 0.14][row] + rng.randfn(0.0, 0.05))
			places.append(Transform3D(b.scaled_local(Vector3(w, long, 2.8)), Vector3(at[0].x, at[0].y + [1.4, 2.2][row], [9.6, 11.0][row])))
			tones.append(Color.html(palette[clampi(row * 2 + rng.randi() % 3, 0, palette.size() - 1)]))
			x += w * rng.randf_range(0.62, 0.86)
	# a few pinched tips stand up at the back
	var x := 2.0
	while x < pts.size() - 3.0:
		var at := StyleGround.on_cover(pts, x, 0.17)
		for i in rng.randi_range(2, 3):
			var b := Basis(Vector3.BACK, rng.randfn(0.0, 0.32))
			places.append(Transform3D(b.scaled_local(Vector3(2.0, rng.randf_range(3.0, 5.2), 1.6)), at[0] + Vector3((i - 1) * 1.7, -0.8, 0)))
			tones.append(Color.html(palette[rng.randi() % 4]))
		x += rng.randf_range(10.0, 26.0)


## A drop: root at 0, round body, pinched tip at y = 1. One wide.
static func pinch_mesh() -> ArrayMesh:
	var m := HdMesh.new()
	var rows := 11
	var seg := 10
	for r in rows + 1:
		var t := float(r) / rows
		var w := 0.5 * sqrt(minf(t * 3.0, 1.0)) * sqrt(maxf(1.0 - pow(maxf(t - 0.30, 0.0) / 0.70, 2.3), 0.0)) if r and r < rows else 0.0
		for s in seg + 1:
			var a := TAU * s / seg
			m.vert(Vector3(sin(a) * w, 1.0 - t, cos(a) * w + 0.10 * sin(t * PI)), Vector3(sin(a), (t - 0.35) * -0.5, cos(a)), Vector2(float(s) / seg, 1.0 - t))
	# rows run from the tip side: turned so that the thin end is at y = 1
	for i in m.v.size(): m.v[i].y = 1.0 - m.v[i].y
	m.grid(0, rows + 1, seg + 1, true)
	return m.build()


func new_shapes() -> HdShapes: return Shapes.new(look)
func new_back() -> StyleBack: return Back.new()


class Shapes extends HdShapes:
	## Balls of clay, covered with pressed on leaves.
	func bush(balls: Array, seed: int, material := "leaf", depth := 1.0, _size := 0.0, _per := 0.0) -> Node3D:
		var node := Node3D.new()
		var far := material != "leaf"
		var tones: Array = look.get_at("bush.far" if far else "bush.near")
		var core := HdMesh.new()
		core.tint = Color.html(tones[0])
		for b in balls:
			core.xf.origin = b[0]
			core.add_blob(Vector3(b[1], b[1], b[1] * depth) * 0.92, 20)
		var mi := MeshInstance3D.new()
		mi.mesh = core.build()
		mi.material_override = look.material("far_clay" if far else "clay")
		node.add_child(mi)
		var rng := RandomNumberGenerator.new()
		rng.seed = seed
		var places := []
		var colours := []
		var size := look.num("bush.leaf", 6.0) * (1.35 if far else 1.0)
		for b in balls:
			var r: float = b[1]
			var count := int(4 * PI * r * r / (size * size * 0.34))
			for i in count:
				var y := 1.0 - 2.0 * (i + 0.5) / count
				var a := i * 2.399963 + rng.randf() * 0.4
				var s := sqrt(1.0 - y * y)
				var d := Vector3(cos(a) * s, y, sin(a) * s)
				if d.z < -0.25: continue
				var p: Vector3 = b[0] + d * Vector3(1, 1, depth) * r * 0.93
				if p.y < 1.0: continue
				var inside := false
				for o in balls:
					if o != b and ((p - o[0]) / Vector3(1, 1, depth)).length() < o[1] * 0.90: inside = true
				if inside: continue
				var down := (Vector3.DOWN - d * d.dot(Vector3.DOWN) + Vector3(rng.randf() - 0.5, 0, rng.randf() - 0.5) * 0.35).normalized()
				var dir := (down + d * 0.38).normalized()
				var x := dir.cross(d).normalized()
				var k := size * rng.randf_range(0.85, 1.15)
				places.append(Transform3D(Basis(x * k * 0.86, dir * k, d * k * 0.34), p - dir * k * 0.45))
				var light := d.y * 0.4 + 0.5 + rng.randfn(0.0, 0.10)
				colours.append(Color.html(tones[clampi(1 + int(light * (tones.size() - 1)), 1, tones.size() - 1)]))
		node.add_child(StyleWorld.many(mesh("pinch"), look.material("far_leaf_clay" if far else "clay_leaf"), places, colours, true))
		return node

	func _pinch() -> ArrayMesh:
		return load("res://scripts/core/hd/world/style_I_clay.gd").pinch_mesh()


class Back extends StyleBack:
	func sky(parent: Node3D) -> void:
		var b := HdMesh.new()
		for q in [[-700, 400], [700, 400], [700, -400], [-700, -400]]:
			b.vert(Vector3(q[0], q[1], 0), Vector3.BACK, Vector2(q[0], 96 - q[1]))
		b.quad(0, 1, 2, 3)
		parent.add_child(one(b.build(), look.material("sky"), false))

	func cloud(item: Dictionary) -> Node3D:
		var c := Color(fposmod(item.x * 0.137 + item.y * 0.311, 1.0), item.get("alpha", 1.0), item.get("haze", 0.0))
		return one(StyleBack.quad(item.w * 1.3, item.h * 1.3, c), look.material("cloud"), false)
