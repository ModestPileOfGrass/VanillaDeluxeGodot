extends Node3D
## Mushroom platforms: every row of cap tiles becomes one cap, every column of stem tiles one stem. The upper side of a cap
## lies exactly at the upper line of its tiles, that is where the game lets characters stand.
## Theme, "mushrooms": caps: [{ids, first, last, colour, spot}], stems: [{ids, wide (tiles), r}]

const CELL := 16.0
# cut through a cap from the middle of the top over the rim to the stem: [distance from the middle, height]
const CAP := [[0.0, 0.0], [7.5, 0.0], [9.5, -0.35], [11.4, -1.2], [13.2, -2.9], [14.5, -5.2], [15.2, -7.8], [15.3, -10.2], [14.8, -12.4], [13.6, -14.2], [11.8, -15.3], [10.0, -15.4], [8.6, -14.2], [6.0, -13.4], [3.5, -13.6]]
const DEEP := 0.85  # depth of a cap in relation to its round ends


static func ids(look: HdTheme) -> Dictionary:
	var out := {}
	for kind in ["caps", "stems"]:
		for d in look.list("mushrooms." + kind):
			for id in d.ids: out[int(id)] = true
	return out


func build(cells: Dictionary, look: HdTheme) -> void:
	for d in look.list("mushrooms.caps"):
		var own := {}
		for id in d.ids: own[int(id)] = true
		var last := {}
		for id in d.last: last[int(id)] = true
		var first := {}
		for id in d.first: first[int(id)] = true
		for c: Vector2i in cells:
			if not own.has(cells[c]): continue
			var left := c + Vector2i.LEFT
			if own.has(cells.get(left, -1)) and not last.has(cells[left]) and not first.has(cells[c]): continue
			var n := 1
			while not last.has(cells[c + Vector2i(n - 1, 0)]) and own.has(cells.get(c + Vector2i(n, 0), -1)) and not first.has(cells[c + Vector2i(n, 0)]): n += 1
			_add(_cap(n * CELL, Color.html(d.colour), Color.html(d.spot), look), Vector3(c.x * CELL, -c.y * CELL, 0))
	for d in look.list("mushrooms.stems"):
		var own := {}
		for id in d.ids: own[int(id)] = true
		for c: Vector2i in cells:
			if not own.has(cells[c]) or own.has(cells.get(c + Vector2i.UP, -1)): continue
			var n := 1
			while own.has(cells.get(c + Vector2i(0, n), -1)): n += 1
			var below: bool = c.y + n >= int(d.get("floor", 63))  # goes on under the screen
			_add(_stem(float(d.r), n * CELL + (64.0 if below else 0.0), look, d.get("colour", "")), Vector3(c.x * CELL + float(d.wide) * CELL * 0.5, -c.y * CELL, -6))


func _add(mesh: ArrayMesh, at: Vector3) -> void:
	var m := MeshInstance3D.new()
	m.mesh = mesh
	m.position = at
	add_child(m)


func _cap(length: float, colour: Color, spot: Color, look: HdTheme) -> ArrayMesh:
	var m := HdMesh.new()
	var under := look.colour("colours.gill")
	var ways := []  # around the cap: [x, z] of the direction, and where its middle is
	for i in 19: ways.append([-cos(PI * i / 18.0 - PI / 2), sin(PI * i / 18.0 - PI / 2), 15.3])
	for i in 19: ways.append([cos(PI * i / 18.0 - PI / 2), -sin(PI * i / 18.0 - PI / 2), length - 15.3])
	ways.append(ways[0])
	for j in CAP.size():
		var t := (Vector2(CAP[mini(j + 1, CAP.size() - 1)][0], CAP[mini(j + 1, CAP.size() - 1)][1]) - Vector2(CAP[maxi(j - 1, 0)][0], CAP[maxi(j - 1, 0)][1])).normalized()
		var c := colour
		if j >= 11: c = under
		elif j >= 8: c = colour.darkened(0.12 * (j - 7))
		elif j < 3: c = colour.lightened(0.08)
		for w in ways:
			var r: float = CAP[j][0]
			m.vert(Vector3(w[2] + w[0] * r, CAP[j][1], w[1] * r * DEEP), Vector3(w[0] * -t.y, t.x, w[1] * -t.y), Vector2.ZERO, c)
	m.grid(0, CAP.size(), ways.size())
	# spots: a row on the shoulder and one below it, moved by half a step
	m.tint = spot
	for row in 2:
		var step := CELL
		var x := 8.0 if row == 0 else 0.0
		while x <= length:
			if x > 3.0 and x < length - 3.0:
				var end := x if x < length * 0.5 else length - x
				var a := 0.0
				var mid := x
				if end < 15.3:  # around the end of the cap
					a = asin(clampf((15.3 - end) / 15.3, 0.0, 0.96)) * (-1.0 if x < length * 0.5 else 1.0)
					mid = 15.3 if x < length * 0.5 else length - 15.3
				var k := 3.2 if row == 0 else 6.7
				var p0 := Vector2(CAP[int(k)][0], CAP[int(k)][1]).lerp(Vector2(CAP[int(k) + 1][0], CAP[int(k) + 1][1]), fposmod(k, 1.0))
				var t := (Vector2(CAP[int(k) + 1][0], CAP[int(k) + 1][1]) - Vector2(CAP[int(k)][0], CAP[int(k)][1])).normalized()
				var way := Vector3(sin(a), 0, cos(a))
				var n := (way * -t.y + Vector3.UP * t.x).normalized()
				m.xf = Transform3D(Basis(Quaternion(Vector3.BACK, n)) * Basis.from_scale(Vector3(1.0, 1.0, 1.0)), Vector3(mid, 0, 0) + Vector3(way.x * p0.x, p0.y, way.z * p0.x * DEEP))
				m.add_blob(Vector3(4.6, 3.7, 0.75) if row == 0 else Vector3(4.0, 2.7, 0.7), 20)
			x += step
	m.xf = Transform3D.IDENTITY
	return m.build(null, look.material("cap") if look.get_at("materials.cap") != null else null)


func _stem(r: float, high: float, look: HdTheme, own := "") -> ArrayMesh:
	var m := HdMesh.new()
	var c := look.colour("colours.mushroom_stem") if own == "" else Color.html(own)
	var line := [[r * 1.35, 5.0, 0.55], [r * 1.12, 0.0, 0.68], [r * 0.98, -7.0, 0.86], [r * 0.93, -18.0, 1.0], [r * 0.93, -maxf(high, 24.0), 1.0]]
	var first := m.v.size()
	for q in line:
		for k in 33:
			var a := TAU * k / 32.0
			var rib := 1.0 + 0.022 * cos(a * 14.0)
			m.vert(Vector3(sin(a) * q[0] * rib, q[1], cos(a) * q[0] * rib * 0.7), Vector3(sin(a + 0.16 * sin(a * 14.0)), 0, cos(a + 0.16 * sin(a * 14.0))), Vector2.ZERO, c * Color(q[2], q[2], q[2]))
	m.grid(first, line.size(), 33)
	return m.build(null, look.material("mushroom_stem"))
