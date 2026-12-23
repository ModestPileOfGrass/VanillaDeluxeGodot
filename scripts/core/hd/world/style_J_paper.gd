extends StyleWorld
## J Papercraft: a stage of cut card. Everything is a real sheet with thickness, folded or glued in layers, and throws a
## real shadow on the sheets behind it.


func build_ground() -> void:
	var g := StyleGround.new(course.cells, course.behaviour, is_ground)
	for mesh in g.earth(8.0, -14.0, 0.4, 6): show_mesh(mesh, look.material("sheets"))
	var tones: Array = look.get_at("fringe.tones")
	var top := HdMesh.new()
	top.tint = Color.html(tones[1])
	var covers := g.cover(top, 0.0, 4.0, func(_x: float, _y: float, _end: float) -> PackedVector2Array:
		return PackedVector2Array([Vector2(-1.0, -14.2), Vector2(0.05, -14.2), Vector2(0.05, -2), Vector2(0.05, 11.6), Vector2(-0.5, 12.0)]))
	for i in top.col.size(): top.col[i] = top.tint
	show_mesh(top.build(), look.material("card"))
	var strips := HdMesh.new()
	for c in covers:
		# hanging strips from the longest behind to the shortest in front, then standing ones at the back
		_fringe(strips, c, 8.7, 11.5, 4.6, Color.html(tones[0]), 0.0)
		_fringe(strips, c, 10.1, 8.4, 4.0, Color.html(tones[1]), 0.35)
		_fringe(strips, c, 11.7, 5.4, 3.4, Color.html(tones[2]), 0.7)
		_fringe(strips, c, -7.0, -2.7, 3.2, Color.html(tones[1]), 0.2)
		_fringe(strips, c, -12.0, -4.3, 3.8, Color.html(tones[0]), 0.5)
	show_mesh(strips.build(), look.material("card"))


# A strip of paper cut into tongues. high > 0: hangs down, < 0: stands up. The tips curl to the front.
func _fringe(m: HdMesh, cover: Array, z: float, high: float, wide: float, tone: Color, shift: float) -> void:
	var pts: Array = cover[0]
	var from: float = pts[0][1].x
	var to: float = pts[-1][1].x
	var step: float = pts[1][1].x - pts[0][1].x
	var x := from
	var i := 0
	while x < to - 0.6:
		var w := minf(wide * (0.8 + 0.45 * StyleGround.rnd(x + shift * 31.0, z)), to - x)
		if to - x - w < 1.2: w = to - x
		var long := high * (0.80 + 0.35 * StyleGround.rnd(x + 3.0, z + shift))
		var lean := (StyleGround.rnd(x + 5.0, z) - 0.5) * 1.4
		var curl := 1.0 + 1.6 * StyleGround.rnd(x + 7.0, z)
		var light := 0.93 + 0.14 * StyleGround.rnd(x + 9.0, z)
		var rows := 9
		var first := m.v.size()
		for r in rows + 1:
			var t := float(r) / rows
			var half := w * 0.5 * (1.0 if t < 0.35 else sqrt(maxf(0.0, 1.0 - pow((t - 0.35) / 0.65, 2.0))) + 0.02)
			for k in 7:
				var s: float = [-1.0, -0.84, -0.80, 0.0, 0.80, 0.84, 1.0][k]
				var px := x + w * 0.5 + s * half + lean * t * t
				var c := clampf((px - from) / step, 0.0, pts.size() - 1.001)
				var y: float = lerpf(pts[int(c)][2].y, pts[int(c) + 1][2].y, c - int(c))
				var bend := curl * t * t
				m.tint = tone * light if absf(s) < 0.82 else (tone * light).lerp(Color.WHITE, 0.50)
				m.vert(Vector3(px, y - long * (t if high > 0.0 else t), z + bend + (0.25 * (1.0 - s * s) * (1.0 - t))), Vector3(s * 0.12, (2.0 * curl * t / absf(long)) * signf(long) * 1.2, 1), Vector2(s, t))
		m.grid(first, rows + 1, 7, high < 0.0)
		x += w
		i += 1


func new_shapes() -> HdShapes: return Shapes.new(look)
func new_back() -> StyleBack: return Back.new()


class Shapes extends HdShapes:
	## Near: folded leaves glued in rows. Far: sheets cut like a tree crown, three deep.
	func bush(balls: Array, seed: int, material := "leaf", depth := 1.0, _size := 0.0, _per := 0.0) -> Node3D:
		var node := Node3D.new()
		var rng := RandomNumberGenerator.new()
		rng.seed = seed
		if material != "leaf":
			var tones: Array = look.get_at("bush.far")
			for layer in 3:
				var m := HdMesh.new()
				m.tint = Color.html(tones[layer])
				Cut.crown(m, balls, [1.0, 0.76, 0.52][layer], 0.9, seed + layer)
				var sheet := MeshInstance3D.new()
				sheet.mesh = m.build()
				sheet.material_override = look.material("card_far")
				sheet.position.z = layer * 5.0
				node.add_child(sheet)
			return node
		var tones: Array = look.get_at("bush.near")
		var core := HdMesh.new()
		core.tint = Color.html(tones[0])
		for b in balls:
			core.xf.origin = b[0]
			core.add_blob(Vector3(b[1], b[1], b[1] * depth) * 0.85, 14)
		var mi := MeshInstance3D.new()
		mi.mesh = core.build()
		mi.material_override = look.material("card")
		node.add_child(mi)
		var places := []
		var colours := []
		var size := look.num("bush.leaf", 6.0)
		for b in balls:
			var r: float = b[1]
			var count := int(4 * PI * r * r / (size * size * 0.26))
			for i in count:
				var y := 1.0 - 2.0 * (i + 0.5) / count
				var a := i * 2.399963 + rng.randf() * 0.5
				var s := sqrt(1.0 - y * y)
				var d := Vector3(cos(a) * s, y, sin(a) * s)
				if d.z < -0.25: continue
				var p: Vector3 = b[0] + d * Vector3(1, 1, depth) * r * 0.9
				if p.y < 0.5: continue
				var inside := false
				for o in balls:
					if o != b and ((p - o[0]) / Vector3(1, 1, depth)).length() < o[1] * 0.86: inside = true
				if inside: continue
				var down := (Vector3.DOWN - d * d.dot(Vector3.DOWN) + Vector3(rng.randf() - 0.5, rng.randf() - 0.5, rng.randf() - 0.5) * 0.7).normalized()
				var dir := (down + d * 0.62).normalized()
				var x := dir.cross(d).normalized()
				var k := size * rng.randf_range(0.8, 1.2)
				places.append(Transform3D(Basis(x * k * 0.62, dir * k, x.cross(dir) * k * 0.62), p - dir * k * 0.35))
				colours.append(Color.html(tones[clampi(1 + int((d.y * 0.4 + 0.5 + rng.randfn(0.0, 0.18)) * (tones.size() - 1)), 1, tones.size() - 1)]))
		node.add_child(StyleWorld.many(mesh("folded"), look.material("card_leaf"), places, colours, true))
		return node

	## A leaf with a fold along the middle, 1 high.
	func _folded() -> ArrayMesh:
		var m := HdMesh.new()
		for s: float in [-1.0, 1.0]:
			var first := m.v.size()
			for i in 7:
				var t := i / 6.0
				var w := 0.5 * pow(sin(PI * pow(t, 0.85)), 0.85) if i and i < 6 else 0.0
				var nor := Vector3(s * 0.95, 0, 1)
				m.vert(Vector3(0, t, 0.10 * sin(PI * t)), nor, Vector2(0, t))
				m.vert(Vector3(s * w, t, 0.10 * sin(PI * t) - w * 0.55), nor, Vector2(1, t))
			m.grid(first, 7, 2, s > 0)
		return m.build()


## Flat shapes with a cut border.
class Cut:
	## Sheet between two lines (same x values), front at z = deep.
	static func sheet(m: HdMesh, high: PackedVector2Array, low: PackedVector2Array, deep: float) -> void:
		var n := high.size()
		var f := m.v.size()
		var tone := m.tint
		for i in n:
			m.vert(Vector3(high[i].x, high[i].y, deep), Vector3.BACK, Vector2(0, 0))
			m.vert(Vector3(low[i].x, low[i].y, deep), Vector3.BACK, Vector2(0, 1))
		for i in n - 1: m.quad(f + i * 2, f + i * 2 + 2, f + i * 2 + 3, f + i * 2 + 1)
		m.tint = tone.lerp(Color.WHITE, 0.55)
		for k in 2:
			var line := high if k == 0 else low
			var up := k == 0
			f = m.v.size()
			for i in n:
				var d := (line[mini(i + 1, n - 1)] - line[maxi(i - 1, 0)]).normalized()
				var nor := Vector3(-d.y, d.x, 0.35) * (1.0 if up else -1.0)
				nor.z = 0.35
				m.vert(Vector3(line[i].x, line[i].y, deep), nor)
				m.vert(Vector3(line[i].x, line[i].y, 0), nor)
			for i in n - 1:
				if up: m.quad(f + i * 2 + 1, f + i * 2 + 3, f + i * 2 + 2, f + i * 2)
				else: m.quad(f + i * 2, f + i * 2 + 2, f + i * 2 + 3, f + i * 2 + 1)
		m.tint = tone

	## Outline of a group of balls, with small scallops along the border.
	static func crown(m: HdMesh, balls: Array, size: float, deep: float, seed: int) -> void:
		var x0 := 1e9
		var x1 := -1e9
		for b in balls:
			x0 = minf(x0, b[0].x - b[1] * size)
			x1 = maxf(x1, b[0].x + b[1] * size)
		var high := PackedVector2Array()
		var low := PackedVector2Array()
		var steps := int((x1 - x0) / 0.4)
		for i in steps + 1:
			var x := lerpf(x0, x1, float(i) / steps)
			var y := 0.0
			for b in balls:
				var r: float = b[1] * size
				var d: float = absf(x - b[0].x)
				if d < r:
					var a := acos(clampf((x - b[0].x) / r, -1.0, 1.0))
					var leaf := absf(sin(a * r / 5.2 * PI + seed)) * 1.7
					y = maxf(y, (b[0].y - (1.0 - size) * 8.0) + sqrt(r * r - d * d) + leaf)
			high.append(Vector2(x, maxf(y, 0.0)))
			low.append(Vector2(x, -14.0))
		sheet(m, high, low, deep)

	## Cloud: humps on top, a flat wavy base.
	static func cloud(m: HdMesh, w: float, h: float, seed: float, deep: float, grow := 0.0) -> void:
		var humps := []
		for i in 6:
			var f := (i + 0.5) / 6.0 * 2.0 - 1.0
			var arch := sqrt(1.0 - f * f)
			var r := h * (0.24 + 0.24 * arch) * (0.8 + 0.4 * StyleGround.rnd(i, seed))
			humps.append([f * (w * 0.5 - h * 0.26), -h * 0.28 + h * 0.34 * arch * (0.5 + 0.5 * StyleGround.rnd(i, seed + 3.0)), r + grow])
		var high := PackedVector2Array()
		var low := PackedVector2Array()
		var steps := int(w / 0.35)
		for i in steps + 1:
			var x := lerpf(-w * 0.5 - grow, w * 0.5 + grow, float(i) / steps)
			var up := -99.0
			var down := 99.0
			for b in humps:
				var d: float = absf(x - b[0])
				if d < b[2]:
					up = maxf(up, b[1] + sqrt(b[2] * b[2] - d * d))
					down = minf(down, maxf(b[1] - sqrt(b[2] * b[2] - d * d), -h * 0.42 - grow + 0.6 * sin(x * 0.5 + seed)))
			if up < -90.0: continue
			high.append(Vector2(x, up))
			low.append(Vector2(x, minf(down, up)))
		sheet(m, high, low, deep)


class Back extends StyleBack:
	## Sheets of blue paper, each lower and lighter than the one in front of it, like waves.
	func sky(parent: Node3D) -> void:
		var tones: Array = look.get_at("sky.tones")
		for i in tones.size():
			var m := HdMesh.new()
			m.tint = Color.html(tones[i])
			var high := PackedVector2Array()
			var low := PackedVector2Array()
			var edge := lerpf(74.0, -52.0, pow(i / float(tones.size() - 1), 0.9))
			for k in 281:
				var x := -420.0 + k * 3.0
				high.append(Vector2(x, 260))
				low.append(Vector2(x, edge + 7.0 * sin(x * 0.021 + i * 1.9) + 4.0 * sin(x * 0.047 + i * 4.1) if i < tones.size() - 1 else -300.0))
			Cut.sheet(m, high, low, 0.8)
			var s := one(m.build(), look.material("card_sky"))
			s.position.z = -i * look.num("sky.gap", 7.0)
			parent.add_child(s)

	func cloud(item: Dictionary) -> Node3D:
		var node := Node3D.new()
		var far: bool = item.get("haze", 0.0) > 0.0
		var seed := fposmod(item.x * 0.137 + item.y * 0.311, 1.0) * 50.0
		var tones: Array = look.get_at("cloud.far" if far else "cloud.near")
		for i in 2:
			var m := HdMesh.new()
			m.tint = Color.html(tones[i])
			Cut.cloud(m, item.w * (0.98 - 0.10 * i), item.h * (0.92 - 0.22 * i), seed + i * 9.0, 0.9)
			var s := one(m.build(), look.material("card_far"))
			s.position = Vector3([0.0, 3.0][i], [0.0, -item.h * 0.10][i], i * 4.5)
			node.add_child(s)
		return node

	func dome(item: Dictionary) -> Node3D:
		var key := "dome%s_%s" % [item.w, item.h]
		if not _kept.has(key):
			var m := HdMesh.new()
			var r: float = item.w * 0.5
			var high := PackedVector2Array()
			var low := PackedVector2Array()
			for i in 49:
				var x := -r * cos(PI * i / 48.0)
				high.append(Vector2(x, -r * 0.92 + r * 0.92 * sqrt(maxf(0.0, 1.0 - x * x / (r * r)))))
				low.append(Vector2(x, -float(item.h)))
			Cut.sheet(m, high, low, 1.2)
			_kept[key] = m.build()
		return one(_kept[key], look.material(item.look))

	func hill(item: Dictionary) -> Node3D:
		var m := HdMesh.new()
		var high := PackedVector2Array()
		var low := PackedVector2Array()
		for i in 121:
			var x := (i / 60.0 - 1.0) * float(item.w) * 0.5
			high.append(Vector2(x, float(item.h) * (sqrt(maxf(0.0, 1.0 - pow(x / (item.w * 0.5), 2.0))) - 1.0)))
			low.append(Vector2(x, -float(item.h) - 10.0))
		m.xf.origin = Vector3.ZERO
		Cut.sheet(m, high, low, 1.2)
		var plain := super(item) as MeshInstance3D  # sets the path on the material
		plain.mesh = m.build()
		return plain
