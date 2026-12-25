extends RefCounted
## Ivy that hangs over the soil of the jungle. The original paints it on the tiles of the ground: here every painted strand is followed
## from the grass down and grows as a real one with leaves, at the same place and of the same length.

const FRONT := 1.6     # before the soil
const CHUNK := 24      # columns in one mesh


static func build(cells: Dictionary, solid: Dictionary, pictures: HdPictures, look: HdTheme) -> Array[MeshInstance3D]:
	var out: Array[MeshInstance3D] = []
	var masks := {}
	var ivy := {}
	for c: Vector2i in cells:
		var id: int = cells[c]
		if id < 256 or not solid.has(c) or not solid.has(c + Vector2i.UP): continue
		if [Vector2i.LEFT, Vector2i.RIGHT].any(func(d: Vector2i) -> bool: return solid.has(c + d) and not solid.has(c + d + Vector2i.UP)): continue      # grass that ends at a wall
		if not masks.has(id): masks[id] = _green(pictures, id)
		if not (masks[id] as Array).is_empty(): ivy[c] = masks[id]
	var chunks := {}
	for c: Vector2i in ivy:
		if ivy.has(c + Vector2i.UP): continue
		var rows := []                                # what is green in each row, all tiles below each other
		var at := c
		while ivy.has(at):
			rows.append_array(ivy[at])
			at += Vector2i.DOWN
		var k := floori(float(c.x) / CHUNK)
		if not chunks.has(k): chunks[k] = HdMesh.new()
		for line: PackedVector3Array in _strands(rows): _grow(chunks[k], line, Vector3(c.x * 16.0, -c.y * 16.0, look.num("ground.front", 10.0) + FRONT), look)
	for k in chunks:
		if chunks[k].is_empty(): continue
		var node := MeshInstance3D.new()
		node.mesh = chunks[k].build(null, look.material("matte"))
		out.append(node)
	return out


# For each of the 16 rows the green pieces: [middle, width]
static func _green(pictures: HdPictures, id: int) -> Array:
	var img := Image.create_empty(16, 16, false, Image.FORMAT_RGBA8)
	pictures.paint(id, img, Vector2i.ZERO)
	var out := []
	var n := 0
	for y in 16:
		var row := []
		var from := -1
		for x in 17:
			var q := img.get_pixel(x, y) if x < 16 else Color(0, 0, 0, 0)
			var yes := q.a > 0.5 and q.g > q.r * 1.12 and q.g > q.b * 1.1
			if yes and from < 0: from = x
			if not yes and from >= 0:
				row.append(Vector2((from + x) * 0.5, x - from))
				n += x - from
				from = -1
		out.append(row)
	return out if n > 9 else []


# Lines from the first rows down: x, y, width
static func _strands(rows: Array) -> Array:
	var open := []
	var done := []
	for y in rows.size():
		var free: Array = rows[y].duplicate()
		var next := []
		for line: Array in open:
			var last: Vector3 = line[-1]
			var best := -1
			for i in free.size():
				if absf(free[i].x - last.x) < 3.6 and (best < 0 or absf(free[i].x - last.x) < absf(free[best].x - last.x)): best = i
			if best < 0:
				done.append(line)
				continue
			line.append(Vector3(free[best].x, y + 0.5, free[best].y))
			free.remove_at(best)
			next.append(line)
		for f: Vector2 in free: next.append([Vector3(f.x, y + 0.5, f.y)])
		open = next
	done.append_array(open)
	var out := []
	for line: Array in done:
		if line.size() < 7: continue
		var p := PackedVector3Array()
		if line[0].y < 4.0: p.append(Vector3(line[0].x, -7.0, line[0].z))      # out of the grass
		for i in range(0, line.size(), 3): p.append(line[i])
		p.append(line[-1])
		out.append(p)
	return out


static func _grow(m: HdMesh, line: PackedVector3Array, at: Vector3, look: HdTheme) -> void:
	var stem := look.colour("colours.ivy_stem", Color("#2f7a2c"))
	var leaf := look.colour("colours.ivy", Color("#5cb83c"))
	var path := PackedVector2Array()
	var wide := 0.0
	for p in line:
		path.append(Vector2(p.x, -p.y))
		wide += p.z
	wide = clampf(wide / line.size(), 1.5, 6.0)
	m.tint = stem
	m.xf = Transform3D(Basis.IDENTITY, at)
	m.add_stroke(path, 1.0 + wide * 0.22, 1.4, 0.5)
	var side := 1.0
	var way := 0.0
	for i in range(1, path.size()):
		way += path[i].distance_to(path[i - 1])
		if way < 2.6: continue
		way = 0.0
		side = -side
		var small := lerpf(1.0, 0.6, float(i) / path.size())
		var size := (1.5 + wide * 0.42) * small
		var r := fposmod(at.x * 0.37 + path[i].y * 0.71 + i * 0.618, 1.0)
		m.tint = leaf * lerpf(0.72, 1.12, r)
		m.xf = Transform3D(Basis(Vector3.BACK, side * (0.9 + 0.5 * r) + PI) * Basis(Vector3.RIGHT, -0.45), at + Vector3(path[i].x + side * size * 0.75, path[i].y - size * 0.5, 0.9 + r * 0.8))
		m.add_plate(PackedVector2Array([Vector2(0, -size), Vector2(size * 0.62, -size * 0.25), Vector2(size * 0.55, size * 0.45), Vector2(0, size * 1.05), Vector2(-size * 0.55, size * 0.45), Vector2(-size * 0.62, -size * 0.25)]), 0.7, 0.3, 1)
