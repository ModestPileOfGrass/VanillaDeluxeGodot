class_name MenuTrace
## Turns a small picture into smooth outlines: finds the line where a value passes one half between the pixels, lays the
## longest straight pieces along it that stay close enough, and rounds the joints that are not real corners (the method is
## the one Peter Selinger describes in "Potrace: a polygon-based tracing algorithm", written new for soft edges).

const NEAR := 0.42           # how far a straight piece may leave the line, in pixels
const LONGEST := 160         # points one straight piece may cover


## `f`: values 0..1, row by row. Returns [[area, path of an SVG], ...]. Area above 0: filled part, below 0: hole.
static func trace(f: PackedFloat32Array, w: int, h: int) -> Array:
	var out := []
	for l in _lines(f, w, h):
		if l.size() < 6:
			continue
		var area := 0.0
		for i in l.size():
			area += l[i - 1].cross(l[i]) / 2.0
		if absf(area) > 1.5:
			out.append([area, _path(_sharpen(_corners(l)))])
	return out


## The closed lines at one half, with the filled part always on the same side.
static func _lines(f: PackedFloat32Array, w: int, h: int) -> Array:
	var next := {}
	var row := w + 2
	var at := func(x: int, y: int) -> float: return f[y * w + x] - 0.5 if x >= 0 and y >= 0 and x < w and y < h else -0.5
	for y in range(-1, h):
		for x in range(-1, w):
			var a: float = f[y * w + x] - 0.5 if x >= 0 and y >= 0 else -0.5
			var b: float = f[y * w + x + 1] - 0.5 if y >= 0 and x + 1 < w else -0.5
			var c: float = f[(y + 1) * w + x + 1] - 0.5 if x + 1 < w and y + 1 < h else -0.5
			var d: float = f[(y + 1) * w + x] - 0.5 if x >= 0 and y + 1 < h else -0.5
			var kind := (1 if a > 0.0 else 0) | (2 if b > 0.0 else 0) | (4 if c > 0.0 else 0) | (8 if d > 0.0 else 0)
			if kind == 0 or kind == 15:
				continue
			# Edges of this cell: top and bottom are numbered 2n, left and right 2n + 1
			var id := ((y + 1) * row + x + 1) * 2
			var e := [id, id + 3, id + row * 2, id + 1]        # top, right, bottom, left
			for s in CELLS[kind if a + b + c + d > 0.0 or not kind in [5, 10] else kind + 11]:
				next[e[s[0]]] = e[s[1]]
	var out := []
	while not next.is_empty():
		var first: int = next.keys()[0]
		var line := PackedVector2Array()
		var e := first
		while next.has(e):
			var n := e / 2
			var x := n % row - 1
			var y := n / row - 1
			var a: float = at.call(x, y)
			var b: float = at.call(x, y + 1) if e & 1 else at.call(x + 1, y)
			var t := a / (a - b)
			line.append(Vector2(x + 0.5, y + 0.5 + t) if e & 1 else Vector2(x + 0.5 + t, y + 0.5))
			var following: int = next[e]
			next.erase(e)
			e = following
		out.append(line)
	return out


## For each kind of cell the edges a line enters and leaves by. 16 and 21 are the crossings of 5 and 10 the other way.
const CELLS := {1: [[0, 3]], 2: [[1, 0]], 3: [[1, 3]], 4: [[2, 1]], 5: [[0, 1], [2, 3]], 6: [[2, 0]], 7: [[2, 3]], 8: [[3, 2]], 9: [[0, 2]],
	10: [[1, 2], [3, 0]], 11: [[1, 2]], 12: [[3, 1]], 13: [[0, 1]], 14: [[3, 0]], 16: [[0, 3], [2, 1]], 21: [[1, 0], [3, 2]]}


## Corner points of the shape made of the fewest straight pieces.
static func _corners(l: PackedVector2Array) -> PackedVector2Array:
	var n := l.size()
	# Begin where the line turns most, so that place becomes a corner.
	var start := 0
	var sharp := -2.0
	for i in n:
		var c := (l[i - 3] - l[i]).normalized().dot((l[(i + 3) % n] - l[i]).normalized())
		if c > sharp:
			sharp = c
			start = i
	var p := PackedVector2Array()
	for i in n + 1:
		p.append(l[(start + i) % n])
	# Sums for the distance of points to a line through them
	var sx := PackedFloat64Array([0.0])
	var sy := PackedFloat64Array([0.0])
	var xx := PackedFloat64Array([0.0])
	var xy := PackedFloat64Array([0.0])
	var yy := PackedFloat64Array([0.0])
	for i in n + 1:
		sx.append(sx[i] + p[i].x)
		sy.append(sy[i] + p[i].y)
		xx.append(xx[i] + p[i].x * p[i].x)
		xy.append(xy[i] + p[i].x * p[i].y)
		yy.append(yy[i] + p[i].y * p[i].y)
	var cost := PackedFloat64Array()
	var from := PackedInt32Array()
	cost.resize(n + 1)
	from.resize(n + 1)
	cost.fill(1e18)
	cost[0] = 0.0
	for i in n:
		# The directions from point i in which every point so far is close enough
		var left := Vector2.ZERO
		var right := Vector2.ZERO
		var o := p[i]
		for j in range(i + 1, mini(n, i + LONGEST) + 1):
			var v := p[j] - o
			if left == Vector2.ZERO or (left.cross(v) <= 0.0 and right.cross(v) >= 0.0):
				var m := float(j - i + 1)
				var ax := (sx[j + 1] - sx[i]) / m
				var ay := (sy[j + 1] - sy[i]) / m
				var side := Vector2(-v.y, v.x).normalized()
				var off := side.dot(Vector2(ax, ay) - o)
				var spread := side.x * side.x * ((xx[j + 1] - xx[i]) / m - ax * ax) + 2.0 * side.x * side.y * ((xy[j + 1] - xy[i]) / m - ax * ay) + side.y * side.y * ((yy[j + 1] - yy[i]) / m - ay * ay)
				var total := cost[i] + 1.0 + 0.9 * sqrt(maxf(0.0, spread + off * off)) / NEAR
				if total < cost[j]:
					cost[j] = total
					from[j] = i
			var far := v.length()
			if far > NEAR:
				var turn := asin(NEAR / far)
				var a := v.rotated(turn)
				var b := v.rotated(-turn)
				if left == Vector2.ZERO:
					left = a
					right = b
				else:
					if left.cross(a) < 0.0:
						left = a
					if right.cross(b) > 0.0:
						right = b
				if left.cross(right) > 0.0:
					break
	var cuts := [n]
	while cuts[0] > 0:
		cuts.push_front(from[cuts[0]])
	# Lines through the points of each piece; the corners are where they meet.
	var mid := []
	var dir := []
	for s in cuts.size() - 1:
		var i: int = cuts[s]
		var j: int = cuts[s + 1]
		var inner := 1 if j - i > 5 else 0       # the ends of long pieces are already part of the turn
		i += inner
		j -= inner
		var m := float(j - i + 1)
		var c := Vector2(sx[j + 1] - sx[i], sy[j + 1] - sy[i]) / m
		var a := (xx[j + 1] - xx[i]) / m - c.x * c.x
		var b := (xy[j + 1] - xy[i]) / m - c.x * c.y
		var d := (yy[j + 1] - yy[i]) / m - c.y * c.y
		var angle := 0.5 * atan2(2.0 * b, a - d)
		var u := Vector2.from_angle(angle)
		if absf(u.x) > 0.999:                       # nearly straight up or across: exactly so
			u = Vector2(signf(u.x), 0)
		elif absf(u.y) > 0.999:
			u = Vector2(0, signf(u.y))
		mid.append(c)
		dir.append(u)
	var out := PackedVector2Array()
	for s in mid.size():
		var q := p[cuts[s]]
		var cross: float = dir[s - 1].cross(dir[s])
		if absf(cross) > 0.05:
			var x: Vector2 = mid[s - 1] + dir[s - 1] * ((mid[s] - mid[s - 1]).cross(dir[s]) / cross)
			q = x if x.distance_to(q) < 1.3 else q.move_toward(x, 0.5)
		out.append(q)
	return out


## A very short piece between two long ones is a corner that the small picture could not show: the long ones meet there.
static func _sharpen(v: PackedVector2Array) -> PackedVector2Array:
	var i := 0
	while i < v.size() and v.size() > 4:
		var n := v.size()
		var a := v[posmod(i - 1, n)]
		var b := v[i]
		var c := v[(i + 1) % n]
		var d := v[(i + 2) % n]
		var cross := (b - a).cross(d - c)
		if b.distance_to(c) < 2.4 and a.distance_to(b) > 3.6 and c.distance_to(d) > 3.6 and absf(cross) > 0.3 * a.distance_to(b) * c.distance_to(d):
			var x := a + (b - a) * ((c - a).cross(d - c) / cross)
			if x.distance_to(b) < 2.2 and x.distance_to(c) < 2.2:
				v[i] = x
				v.remove_at((i + 1) % n)
				continue
		i += 1
	return v


## The shape with round joints, as the path of an SVG. A joint only bends the ends of long pieces, so these stay straight.
static func _path(v: PackedVector2Array) -> String:
	var n := v.size()
	if n < 3:
		return ""
	var out := ""
	for i in n:
		var before := v[i - 1]
		var after := v[(i + 1) % n]
		var here := v[i]
		var la := here.distance_to(before) / 2.0
		var lb := here.distance_to(after) / 2.0
		var most := 2.2 * minf(la, lb) + 0.4
		var start := here.move_toward(before, minf(la, most))
		var end := here.move_toward(after, minf(lb, most))
		out += "%s%.3f %.3f" % ["M" if i == 0 else "L", start.x, start.y]
		var chord := (after - before).abs()
		var far := absf((here - before).cross(after - before)) / maxf(0.001, chord.x + chord.y)
		var turn := absf((here - before).angle_to(after - here))
		if (far > 2.6 and turn > 1.0) or (turn > 1.35 and minf(la, lb) > 1.5) or (turn > 0.45 and minf(la, lb) > 3.0):
			out += "L%.3f %.3fL%.3f %.3f" % [here.x, here.y, end.x, end.y]
		else:
			var a := start.lerp(here, 0.62)
			var b := end.lerp(here, 0.62)
			out += "C%.3f %.3f %.3f %.3f %.3f %.3f" % [a.x, a.y, b.x, b.y, end.x, end.y]
	return out + "Z"
