extends RefCounted
## Makes low detail models round: adds corners along curves that follow the surface directions the artist gave. Flat parts
## and hard edges stay what they are, the original corners do not move, and no gaps can open, because every edge decides
## once for all the triangles that share it. Works on model_data.gd in the bind pose, any thread.

## fine: smallest bulge that is worth a new corner, as a share of the model's size. rounds: each can halve every edge.
static func run(data: RefCounted, fine := 0.0012, rounds := 3, most := 60000) -> void:
	var size := 0.0
	var box := AABB(); var first := true
	for s in data.surfaces:
		for p in s.pos:
			if first: box = AABB(p, Vector3.ZERO); first = false
			else: box = box.expand(p)
	size = maxf(box.size.x, maxf(box.size.y, box.size.z))
	if size <= 0.0: return
	for r in rounds:
		var count := 0
		for s in data.surfaces: count += s.idx.size() / 3
		if count > most or _round(data.surfaces, size, fine * size) == 0: return


static func _round(surfaces: Array, size: float, least: float) -> int:
	# corners at the same place are one point
	var points := {}
	var ids: Array[PackedInt32Array] = []
	var grid := 20000.0 / size
	for s in surfaces:
		var id := PackedInt32Array()
		id.resize(s.pos.size())
		var pos: PackedVector3Array = s.pos
		for i in pos.size():
			var key := Vector3i((pos[i] * grid).round())
			var n = points.get(key)
			if n == null:
				n = points.size()
				points[key] = n
			id[i] = n
		ids.append(id)
	# every edge with the surface directions at its two ends (a hard edge has two at each end)
	var edges := {}                       # key -> number
	var ends := PackedVector3Array()      # 6 per edge: place, direction, other direction, for both ends
	for k in surfaces.size():
		var s: Dictionary = surfaces[k]
		var id := ids[k]
		var idx: PackedInt32Array = s.idx
		var pos: PackedVector3Array = s.pos; var nrm: PackedVector3Array = s.nrm
		if nrm.size() != pos.size(): continue
		for t in range(0, idx.size(), 3):
			for e in 3:
				var a := idx[t + e]; var b := idx[t + (e + 1) % 3]
				if id[a] == id[b]: continue
				if id[a] > id[b]:
					var x := a; a = b; b = x
				var key := id[a] << 24 | id[b]
				var n = edges.get(key)
				if n == null:
					edges[key] = edges.size()
					ends.append_array([pos[a], nrm[a], Vector3.ZERO, pos[b], nrm[b], Vector3.ZERO])
				else:
					var at: int = n * 6
					if ends[at + 1].dot(nrm[a]) < 0.95 and ends[at + 2] == Vector3.ZERO: ends[at + 2] = nrm[a]
					if ends[at + 4].dot(nrm[b]) < 0.95 and ends[at + 5] == Vector3.ZERO: ends[at + 5] = nrm[b]
	var bulge := PackedVector3Array()
	bulge.resize(edges.size())
	var split := PackedByteArray()
	split.resize(edges.size())
	var total := 0
	for i in edges.size():
		var at := i * 6
		var d := ends[at + 3] - ends[at]
		var off := (_rise(ends[at + 1], ends[at + 2], d) + _rise(ends[at + 4], ends[at + 5], -d)) * -0.125
		var l := off.length()
		var most := d.length() * 0.2
		if l > most: off *= most / l; l = most
		# directions that disagree strongly are a fold, not a curve
		if ends[at + 1].dot(ends[at + 4]) < -0.2 and ends[at + 2] == Vector3.ZERO and ends[at + 5] == Vector3.ZERO: continue
		if l > least:
			bulge[i] = off
			split[i] = 1
			total += 1
	if total == 0: return 0
	for k in surfaces.size():
		if surfaces[k].nrm.size() == surfaces[k].pos.size(): _split(surfaces[k], ids[k], edges, bulge, split)
	return total


# How far an edge leaves the plane(s) at one of its ends.
static func _rise(n: Vector3, other: Vector3, d: Vector3) -> Vector3:
	var out := n * d.dot(n)
	if other != Vector3.ZERO:
		var m := other - n * other.dot(n)
		var l := m.length()
		if l > 0.2: out += m / l * d.dot(m / l)
	return out


static func _split(s: Dictionary, id: PackedInt32Array, edges: Dictionary, bulge: PackedVector3Array, split: PackedByteArray) -> void:
	var idx: PackedInt32Array = s.idx
	var out := PackedInt32Array()
	var made := {}
	var mid := [-1, -1, -1]
	for t in range(0, idx.size(), 3):
		var n := 0
		for e in 3:
			var a := idx[t + e]; var b := idx[t + (e + 1) % 3]
			mid[e] = -1
			if id[a] == id[b]: continue
			var i: int = edges[mini(id[a], id[b]) << 24 | maxi(id[a], id[b])]
			if split[i] == 0: continue
			n += 1
			var key := mini(a, b) << 24 | maxi(a, b)
			var m = made.get(key)
			if m == null:
				m = _add(s, a, b, bulge[i])
				made[key] = m
			mid[e] = m
		var a := idx[t]; var b := idx[t + 1]; var c := idx[t + 2]
		if n == 0: out.append_array([a, b, c])
		elif n == 3: out.append_array([a, mid[0], mid[2], mid[0], b, mid[1], mid[2], mid[1], c, mid[0], mid[1], mid[2]])
		else:
			var r := 0                    # turn so that the first edge is split, and with two the third is not
			if n == 1: r = 0 if mid[0] >= 0 else 1 if mid[1] >= 0 else 2
			else: r = 0 if mid[2] < 0 else 1 if mid[0] < 0 else 2
			var v := [a, b, c]
			var p: int = v[r]; var q: int = v[(r + 1) % 3]; var w: int = v[(r + 2) % 3]
			var m0: int = mid[r]
			if n == 1: out.append_array([p, m0, w, m0, q, w])
			else:
				var m1: int = mid[(r + 1) % 3]
				out.append_array([m0, q, m1])
				if s.pos[p].distance_squared_to(s.pos[m1]) < s.pos[m0].distance_squared_to(s.pos[w]): out.append_array([p, m0, m1, p, m1, w])
				else: out.append_array([p, m0, w, m0, m1, w])
	s.idx = out


static func _add(s: Dictionary, a: int, b: int, off: Vector3) -> int:
	var at: int = s.pos.size()
	var pa: Vector3 = s.pos[a]; var pb: Vector3 = s.pos[b]
	var na: Vector3 = s.nrm[a]; var nb: Vector3 = s.nrm[b]
	s.pos.append((pa + pb) * 0.5 + off)
	var d := pb - pa
	var sum := na + nb
	var turn := (sum - d * (2.0 * d.dot(sum) / maxf(d.length_squared(), 1e-12))).normalized()
	s.nrm.append((sum + 2.0 * turn).normalized())
	for k in s.uv.size(): s.uv[k].append((s.uv[k][a] + s.uv[k][b]) * 0.5)
	if s.col.size() == at: s.col.append((s.col[a] + s.col[b]) * 0.5)
	if s.has("col2") and s.col2.size() == at: s.col2.append((s.col2[a] + s.col2[b]) * 0.5)
	# bones of both ends, the four strongest
	var same := true
	for i in 4:
		if s.bones[4 * a + i] != s.bones[4 * b + i] or s.weights[4 * a + i] != s.weights[4 * b + i]: same = false
	if same:
		for i in 4:
			s.bones.append(s.bones[4 * a + i])
			s.weights.append(s.weights[4 * a + i])
		return at
	var w := {}
	for v in [a, b]:
		for i in 4:
			var x: int = s.weights[4 * v + i]
			if x: w[s.bones[4 * v + i]] = w.get(s.bones[4 * v + i], 0) + x
	var order := w.keys()
	order.sort_custom(func(x, y): return w[x] > w[y])
	order.resize(mini(4, order.size()))
	var all := 0
	for i in order: all += w[i]
	var left := 255
	var wn := PackedByteArray([0, 0, 0, 0]); var bn := PackedByteArray([0, 0, 0, 0])
	for i in range(order.size() - 1, -1, -1):
		var x: int = left if i == 0 else roundi(w[order[i]] * 255.0 / all)
		wn[i] = x; bn[i] = order[i]
		left -= x
	s.bones.append_array(bn)
	s.weights.append_array(wn)
	return at
