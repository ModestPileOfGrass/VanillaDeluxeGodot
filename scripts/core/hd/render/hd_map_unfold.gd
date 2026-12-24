class_name HdMapUnfold
extends RefCounted
## Lays the faces of the world map flat into pages, so that every face has a place of its own. Runs on a worker thread.
## A face is seen from the front, from the left or from the right, whichever shows most of it. Faces that hang together and do not
## cover each other from there stay together.

## data: [{place: PackedFloat32Array, index: PackedByteArray (16 bit), cut, lit}]. eye: where the camera is and how it looks.
## dots: dots of a page for one unit at distance 1. Returns [[middle x of the part, [{slot, cut, corners, places (0..1 of the page)}], dots used from the top], ..]
static func pages(data: Array, eye: Transform3D, dots: float, part: float, page: int, pad: float) -> Array:
	var ways := []                      # the three directions: right, up
	for turn: float in [0.0, -0.45, 0.45]:
		var b := Basis(Vector3.UP, turn) * eye.basis
		ways.append([b.x, b.y, b.z])
	var parts := {}                     # number of the part -> faces [slot, way, corners.., place on the way 3 x Vector2]
	for slot in data.size():
		var d: Dictionary = data[slot]
		var p: PackedFloat32Array = d.place
		var index: PackedByteArray = d.index
		for t in index.size() / 6:
			var c := [index.decode_u16(t * 6), index.decode_u16(t * 6 + 2), index.decode_u16(t * 6 + 4)]
			var q := [Vector3(p[c[0] * 3], p[c[0] * 3 + 1], p[c[0] * 3 + 2]), Vector3(p[c[1] * 3], p[c[1] * 3 + 1], p[c[1] * 3 + 2]), Vector3(p[c[2] * 3], p[c[2] * 3 + 1], p[c[2] * 3 + 2])]
			var n: Vector3 = (q[1] - q[0]).cross(q[2] - q[0])
			var long := maxf((q[1] - q[0]).length(), maxf((q[2] - q[1]).length(), (q[0] - q[2]).length()))
			if long < 1e-4: continue
			# The game closes gaps with faces as thin as a hair. Their direction means nothing: they go along with a neighbour
			var thin := n.length() / long < 0.25
			n = n.normalized() if n.length_squared() > 1e-12 else Vector3.UP
			var best := 0
			var most := 0.0
			for w in 3:
				var see := absf(n.dot(ways[w][2])) + (0.12 if w == 0 else 0.0)
				if see > most:
					most = see
					best = w
			var k := floori((q[0].x + q[1].x + q[2].x) / 3.0 / part)
			var a := [Vector2(q[0].dot(ways[best][0]), -q[0].dot(ways[best][1])), Vector2(q[1].dot(ways[best][0]), -q[1].dot(ways[best][1])), Vector2(q[2].dot(ways[best][0]), -q[2].dot(ways[best][1]))]
			parts.get_or_add(k, []).append([slot, best, c, a, q, thin])
	var out := []
	var keys := parts.keys()
	keys.sort()
	for k: int in keys: _part(parts[k], ways, (k + 0.5) * part, data, eye, dots, page, pad, out)
	return out


static func _part(faces: Array, ways: Array, middle: float, data: Array, eye: Transform3D, dots: float, page: int, pad: float, out: Array) -> void:
	var turned := {}
	for f: Array in faces:
		if not f[5]:
			for v: Vector3 in f[4]: turned[[f[0], (v * 16.0).round()]] = f[1]
	for f: Array in faces:
		if not f[5]: continue
		for v: Vector3 in f[4]:
			var way = turned.get([f[0], (v * 16.0).round()])
			if way == null: continue
			f[1] = way
			for i in 3: f[3][i] = Vector2(f[4][i].dot(ways[way][0]), -f[4][i].dot(ways[way][1]))
			break
	# faces that share a corner (at the same place, same piece, same way) hang together
	var group := PackedInt32Array()
	for i in faces.size(): group.append(i)
	var find := func(x: int) -> int:
		while group[x] != x:
			group[x] = group[group[x]]
			x = group[x]
		return x
	var at := {}
	for i in faces.size():
		var f: Array = faces[i]
		for v: Vector3 in f[4]:
			var key := [f[0], f[1], (v * 16.0).round()]
			if at.has(key): group[find.call(i)] = find.call(at[key])
			else: at[key] = i
	var charts := {}
	for i in faces.size(): charts.get_or_add(find.call(i), []).append(faces[i])
	var rects := []                     # [faces, box, scale]
	for g in charts:
		for one: Array in _flat(charts[g]):
			var box := Rect2(one[0][3][0], Vector2.ZERO)
			var near := 1e9
			for f: Array in one:
				for v: Vector2 in f[3]: box = box.expand(v)
				for v: Vector3 in f[4]: near = minf(near, (eye.origin - v).dot(eye.basis.z))
			var scale := dots / clampf(near, 150.0, 2000.0)
			scale = minf(scale, (page - pad * 2.0 - 1.0) / maxf(box.size.x, box.size.y))
			rects.append([one, box, scale, (box.size * scale).ceil() + Vector2.ONE * pad * 2.0])
	rects.sort_custom(func(a: Array, b: Array) -> bool: return a[3].y > b[3].y)
	while rects.size():                 # rows of boxes, highest first
		var left := []
		var x := 0.0
		var y := 0.0
		var row := 0.0
		var pieces := {}
		for r: Array in rects:
			if x + r[3].x > page:
				x = 0.0
				y += row
				row = 0.0
			if y + r[3].y > page or x + r[3].x > page:
				left.append(r)
				continue
			row = maxf(row, r[3].y)
			var o := Vector2(x + pad, y + pad)
			for f: Array in r[0]:
				if not pieces.has(f[0]): pieces[f[0]] = {slot = f[0], cut = data[f[0]].cut, corners = PackedInt32Array(), places = PackedVector2Array()}
				for i in 3:
					pieces[f[0]].corners.append(f[2][i])
					pieces[f[0]].places.append((o + (f[3][i] - r[1].position) * r[2]) / page)
			x += r[3].x
		out.append([middle, pieces.values(), mini(ceili(y + row), page)])
		if left.size() == rects.size(): break
		rects = left


## Splits faces that hang together into sheets in which none covers another.
static func _flat(faces: Array) -> Array:
	var sheets := []
	var rest := faces
	while rest.size():
		var taken := []
		var left := []
		var grid := {}
		for f: Array in rest:
			var a: Vector2 = f[3][0]
			var b: Vector2 = f[3][1]
			var c: Vector2 = f[3][2]
			var low := (a.min(b).min(c) / 12.0).floor()
			var high := (a.max(b).max(c) / 12.0).floor()
			var free := true
			var cells := []
			for gx in range(int(low.x), int(high.x) + 1):
				for gy in range(int(low.y), int(high.y) + 1): cells.append(Vector2i(gx, gy))
			for g in cells:
				if f[5]: break
				for o: Array in grid.get(g, []):
					if o[5]: continue
					if _cross(f[3], o[3]):
						free = false
						break
				if not free: break
			if free:
				taken.append(f)
				for g in cells: grid.get_or_add(g, []).append(f)
			else: left.append(f)
		sheets.append(taken)
		rest = left
	return sheets


## Do two triangles share more than an edge?
static func _cross(a: Array, b: Array) -> bool:
	for pair: Array in [[a, b], [b, a]]:
		var p: Array = pair[0]
		var q: Array = pair[1]
		for i in 3:
			var e: Vector2 = p[(i + 1) % 3] - p[i]
			var n := Vector2(-e.y, e.x).normalized()
			var own: float = n.dot(p[(i + 2) % 3] - p[i])
			if own < 0.0:
				n = -n
				own = -own
			var most := -1e9
			for v: Vector2 in q: most = maxf(most, n.dot(v - p[i]))
			if most < 0.03: return false
	return own_area(a) > 1e-4 and own_area(b) > 1e-4


static func own_area(a: Array) -> float: return absf((a[1] - a[0]).cross(a[2] - a[0]))
