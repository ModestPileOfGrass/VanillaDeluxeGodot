extends Node3D
## Mushrooms that tilt, grow, sink or throw the player up. The game draws them as flat pictures on polygons; here each of them gets a
## round cap with spots and a round stem, exactly as wide, high and slanted as the polygons of the same step. Called by hd_scene.gd:
##   step(feed, pictures, world) -> Array   after every game step: numbers of the objects that are drawn here
##   show_moment(feed, t)
## Colours are read from the player's own pictures while the game runs.

const HdMushrooms := preload("hd_mushrooms.gd")
const KINDS := {0x69: 1, 0xbd: 1, 0xbe: 1, 0xbf: 1, 0xc0: 1, 0xc1: 1, 0xc2: 1, 0xc3: 1}
const B := HdFeed.Batch

var _colours := {}       # picture -> [cap, spots]
var _slim := {}          # picture of a stem -> [how much of its width is filled, colour]
var _made := {}          # shape -> Mesh
var _nodes := {}         # object and part -> [node, now, last, step, seen]
var _of: HdWorld


func step(feed: HdFeed, pictures: Dictionary, world: HdWorld) -> Array:
	if world != _of:
		_of = world
		for n: Array in _nodes.values(): n[0].queue_free()
		_nodes.clear()
		_made.clear()
	for n: Array in _nodes.values(): n[4] = false
	var out := {}
	var b: PackedInt32Array = feed.lists.get("d3_batch", PackedInt32Array())
	if world:
		var groups := {}                                  # object -> {picture -> its corners}
		for o in range(0, b.size(), B.SIZE):
			if not KINDS.has(b[o + B.OBJECT_KIND]) or b[o + B.OBJECT] == 0 or b[o + B.TEXTURE] < 0 or b[o + B.VERTICES] < 4: continue
			var key: int = feed.lists.d3_tex[b[o + B.TEXTURE] * 3]
			if not pictures.has(key): continue
			var id := b[o + B.OBJECT]
			if not groups.has(id): groups[id] = {}
			if not groups[id].has(key): groups[id][key] = PackedVector2Array()
			var place: PackedByteArray = feed.lists.d3_place
			var list: PackedVector2Array = groups[id][key]
			for i in b[o + B.VERTICES]: list.append(Vector2(place.decode_float(b[o] + i * 12), place.decode_float(b[o] + i * 12 + 4)))
			groups[id][key] = list
		var move := feed.piece_offset(false)
		for id: int in groups:
			var caps := []
			var stems := []
			for key: int in groups[id]:
				if _is_cap(pictures[key], key): caps.append(key)
				else: stems.append(key)
			if caps.is_empty(): continue                  # only a part of it is in the picture: the original stays
			out[id] = true
			for key: int in caps: _cap(feed, id, key, groups[id][key], move)
			for key: int in stems: _stem(feed, id, key, groups[id][key], move)
	for k in _nodes.keys():
		var n: Array = _nodes[k]
		n[0].visible = n[4]
		if not n[4] and feed.step - n[3] > 600:
			n[0].queue_free()
			_nodes.erase(k)
	return out.keys()


func show_moment(feed: HdFeed, t: float) -> void:
	for k in _nodes:
		var n: Array = _nodes[k]
		if not n[4]: continue
		var at: Transform3D = n[2].interpolate_with(n[1], t) if n[2].basis.determinant() != 0.0 else n[1]
		at.origin += feed.moves.get(k[0], Vector3.ZERO)
		n[0].transform = at


func _put(feed: HdFeed, id: int, part: String, mesh: ArrayMesh, at: Transform3D) -> void:
	var k := [id, part]
	if not _nodes.has(k):
		var node := MeshInstance3D.new()
		node.layers = HdLight.SCENERY
		add_child(node)
		_nodes[k] = [node, at, at, feed.step, true]
	var n: Array = _nodes[k]
	n[0].mesh = mesh
	if feed.step != n[3]:
		n[2] = n[1] if feed.step - n[3] < 4 and n[1].origin.distance_to(at.origin) < 24.0 else at
		n[3] = feed.step
	n[1] = at
	n[4] = true


# The stem is one pale colour with darker edges, a cap has strong colours or two of them.
func _is_cap(picture: ImageTexture, key: int) -> bool:
	if _colours.has(key): return not _colours[key].is_empty()
	var img := picture.get_image()
	var bins := {}
	var n := 0
	for y in img.get_height() if img.get_height() <= 16 else img.get_height() * 3 / 4:
		for x in img.get_width():
			var c := img.get_pixel(x, y)
			if c.a < 0.5: continue
			n += 1
			var k := -1 if c.s < 0.22 else int(fposmod(c.h * 360.0 + 15.0, 360.0) / 30.0)      # 0 red, 1 orange, 2 yellow ..
			if not bins.has(k): bins[k] = [0, Vector3.ZERO, 0.0]
			bins[k][0] += 1
			if c.v > 0.62:
				bins[k][1] += Vector3(c.r, c.g, c.b)
				bins[k][2] += 1.0
	var order := bins.keys()
	order.sort_custom(func(p: int, q: int) -> bool: return bins[p][0] > bins[q][0])
	var found := []
	for k in order:
		if bins[k][2] > 0.0 and bins[k][0] > n * 0.03:
			var s: Vector3 = bins[k][1] / bins[k][2]
			found.append(Color(s.x, s.y, s.z))
	var strong := found.any(func(c: Color) -> bool: return c.s > (0.80 if c.h * 360.0 > 25.0 and c.h * 360.0 < 75.0 else 0.50))      # stems are pale yellow
	if not strong or found.is_empty(): found = []
	elif found.size() == 1: found.append((found[0] as Color).lightened(0.45))
	else:                                                # spots are lighter than the cap, if there is anything lighter
		var spot: Color = found[1]
		for c: Color in found.slice(1): if c.get_luminance() > maxf(spot.get_luminance(), (found[0] as Color).get_luminance()): spot = c
		found = [found[0], spot]
	_slim[key] = _share(img)
	_colours[key] = found
	return not found.is_empty()


static func _share(img: Image) -> Array:
	var n := 0; var s := Vector3.ZERO; var k := 0
	for y in img.get_height(): for x in img.get_width():
		var c := img.get_pixel(x, y)
		if c.a < 0.5: continue
		n += 1
		if c.v > 0.6 or c.v > 0.4 and k == 0: s += Vector3(c.r, c.g, c.b); k += 1
	s /= maxi(k, 1)
	return [clampf(float(n) / (img.get_width() * img.get_height()), 0.3, 1.0), Color(s.x, s.y, s.z)]


func _cap(feed: HdFeed, id: int, key: int, p: PackedVector2Array, move: Vector3) -> void:
	var up := (p[0] - p[1]).normalized()
	var way := Vector2(up.y, -up.x)
	var lo := Vector2(1e9, 1e9); var hi := -lo
	for q in p:
		var r := Vector2(q.dot(way), q.dot(up))
		lo = lo.min(r); hi = hi.max(r)
	var size := hi - lo
	var c: Array = _colours[key]
	var ball := size.x < size.y * 1.3
	var long := snappedf(size.x, 1.0)
	var shape := [key, long, ball]
	if not _made.has(shape): _made[shape] = _round(c) if ball else _flat(long, c)
	var top := way * (lo.x + hi.x) * 0.5 + up * hi.y
	var high := size.y / (30.0 if ball else 15.4 if size.y < 20.0 else 18.5)
	var wide := size.x / 32.0 if ball else size.x / long
	_put(feed, id, "cap%d" % key, _made[shape], Transform3D(Basis(Vector3(way.x, way.y, 0) * wide, Vector3(up.x, up.y, 0) * high, Vector3.BACK), Vector3(top.x + move.x, top.y + move.y, 0)))


func _stem(feed: HdFeed, id: int, key: int, p: PackedVector2Array, move: Vector3) -> void:
	var line := []                                        # its middle from top to bottom, two corners each
	var wide := 0.0
	for i in range(0, p.size() - 1, 2):
		var a := p[i]; var c := p[i + 1]
		line.append((a + c) * 0.5)
		wide = maxf(wide, minf(a.distance_to(c), 32.0))
	line.sort_custom(func(a: Vector2, c: Vector2) -> bool: return a.y > c.y)
	if line.size() < 2 or wide < 4.0: return
	var parts := clampi(line.size() - 1, 1, 4)
	var shape := ["stem", key]
	if not _made.has(shape): _made[shape] = _pillar(_slim[key][1])
	var half: float = wide * _slim[key][0] * 0.5
	line[0] += (line[0] - line[-1]).normalized() * 5.0          # up into the cap
	for i in parts:
		var a: Vector2 = line[(line.size() - 1) * i / parts]
		var c: Vector2 = line[(line.size() - 1) * (i + 1) / parts]
		var down := a - c
		if down.length() < 0.5: continue
		var up := down.normalized()
		_put(feed, id, "stem%d_%d" % [key, i], _made[shape], Transform3D(Basis(Vector3(up.y, -up.x, 0) * half, Vector3(down.x, down.y, 0), Vector3.BACK * half * 0.6), Vector3(c.x + move.x, c.y + move.y, -7.0)))


# ---------------------------------------------------------------- shapes. Origin = middle of the upper side

func _look(m: HdMesh) -> ArrayMesh:
	return m.build(null, _of.look.material("cap" if _of.look.get_at("materials.cap") != null else "matte"))


func _flat(long: float, c: Array) -> ArrayMesh:
	var maker := HdMushrooms.new()
	var cap := maker._cap(long, c[0], c[1], _of.look)
	maker.free()
	var m := HdMesh.new()                                 # moved to the middle, a little higher than the caps of the ground
	var a := cap.surface_get_arrays(0)
	m.v = a[Mesh.ARRAY_VERTEX]; m.n = a[Mesh.ARRAY_NORMAL]; m.uv = a[Mesh.ARRAY_TEX_UV]; m.col = a[Mesh.ARRAY_COLOR]; m.idx = a[Mesh.ARRAY_INDEX]
	for i in m.v.size(): m.v[i] = Vector3(m.v[i].x - long * 0.5, m.v[i].y, m.v[i].z)
	return _look(m)


# A ball on a ring, 32 wide, 30 high
func _round(c: Array) -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = c[0]
	var p := PackedVector2Array([Vector2(0, 0)])
	for i in range(1, 15):
		var a := PI * 0.62 * i / 14.0
		p.append(Vector2(sin(a) * 15.8, -15.8 + cos(a) * 15.8))
	m.add_lathe(p, 40)
	m.tint = c[1]
	m.add_lathe(PackedVector2Array([Vector2(12, -20.0), Vector2(14.6, -20.6), Vector2(15.2, -22.4), Vector2(14.2, -24.6), Vector2(10.5, -28), Vector2(7, -30), Vector2(0, -30)]), 40)
	return _look(m)


# 1 high, radius 1, origin = middle of the foot. Pieces join.
func _pillar(c: Color) -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = c
	m.add_lathe(PackedVector2Array([Vector2(0, 1.03), Vector2(1, 1.0), Vector2(1, 0), Vector2(0, -0.03)]), 28, 0.0, TAU, 0.9)
	return m.build(null, _of.look.material("matte"))
