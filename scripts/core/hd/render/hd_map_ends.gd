class_name HdMapEnds
extends Node3D
## The world maps stop a little beside the DS picture: soil, cliffs, snow and water are cut off there. A wide window looks past that. Here every open
## end is drawn out to the side: the same face goes on with the same picture, so there is no seam. All of it comes from the running
## game's own pieces. Nobody can walk there.
##
##   update(pieces, feed)     when the list of the map has other pieces, see HdMap._look_again

const FAR := 900.0        # so much is added
const NEAR_END := 66.0    # an open side this close to the outermost one belongs to the end of the map
const WIDE := 590.0       # sheets below and behind the whole map
const SHORE := 140.0      # the ground of a map that is cut off ends at most this much before the sheets below it
const LEAST := 12.0       # shorter open sides belong to stones and bushes
const DEEP := 30.0        # ... and so do small faces

var _made := {}           # what an end is -> MeshInstance3D
var _format := Mesh.ARRAY_FORMAT_VERTEX | Mesh.ARRAY_FORMAT_NORMAL | Mesh.ARRAY_FORMAT_COLOR | Mesh.ARRAY_FORMAT_TEX_UV \
	| Mesh.ARRAY_FORMAT_CUSTOM0 | Mesh.ARRAY_CUSTOM_RGB_FLOAT << Mesh.ARRAY_FORMAT_CUSTOM0_SHIFT | RenderingServer.ARRAY_FLAG_FORMAT_CURRENT_VERSION
var waits := false        # a picture is not there yet: call again


func update(pieces: HdMap.Pieces, feed: HdFeed, number: int) -> void:
	waits = false
	var l := feed.lists
	var b: PackedInt32Array = l.d3_batch
	var names := String(l.get("d3_names", "")).split("\n")
	var place: PackedByteArray = l.d3_place
	var index: PackedByteArray = l.d3_index
	var found := []       # [piece, a, b, c, left, wide]: open side a-b of the face a b c, numbers of corners
	var used := {}
	for i in b.size() / HdFeed.Batch.SIZE:
		var o := i * HdFeed.Batch.SIZE
		var m := b[o + HdFeed.Batch.MODEL]
		var kind := b[o + HdFeed.Batch.KIND]
		if m < 0 or m >= names.size() or names[m].get_slice("\t", 0) != "w%d" % (number + 1): continue
		if kind != HdPieces.Kind.SOLID and kind != HdPieces.Kind.SOFT or pieces.unseen.has(o): continue
		var at := PackedVector3Array()
		for v in b[o + HdFeed.Batch.VERTICES]:
			var q := b[o] + v * 12
			at.append(Vector3(place.decode_float(q), place.decode_float(q + 4), place.decode_float(q + 8)))
		var low := Vector3.ONE * 1e9
		var high := -low
		for p in at:
			low = low.min(p)
			high = high.max(p)
		if HdMapBack.hides(low, high): continue
		var from := b[o + HdFeed.Batch.INDEX]
		for t in range(0, b[o + HdFeed.Batch.INDICES], 3):
			var c := [index.decode_u16(from + t * 2), index.decode_u16(from + t * 2 + 2), index.decode_u16(from + t * 2 + 4)]
			for k in 3:
				var p := at[c[k]]
				var q := at[c[(k + 1) % 3]]
				var r := at[c[(k + 2) % 3]]
				var side := _side(p, q)
				used[side] = used.get(side, 0) + 1
				var up := Vector2(q.y - p.y, q.z - p.z)
				var long := up.length()
				if long < LEAST or absf(q.x - p.x) > long * 1.05: continue
				var off := r.x - lerpf(p.x, q.x, (Vector2(r.y - p.y, r.z - p.z)).dot(up) / (long * long))   # how far the face reaches away from this side
				if absf(off) < DEEP: continue
				var wide := absf(off) > WIDE
				if kind == HdPieces.Kind.SOFT and not (wide or long > 100.0 and absf(q.y - p.y) < 1.0): continue      # only water, no shadows
				found.append([o, c[k], c[(k + 1) % 3], c[(k + 2) % 3], off > 0.0, wide, side, p, q, r])
	found = found.filter(func(f: Array) -> bool: return used[f[6]] == 1)
	var ends := {true: 1e9, false: -1e9}
	var sheets := {true: 1e9, false: -1e9}      # where the sheets below the map end
	for f: Array in found:
		if f[5]: sheets[f[4]] = minf(sheets[true], f[7].x) if f[4] else maxf(sheets[false], f[7].x)
	for f: Array in found:
		if f[5]: continue
		ends[f[4]] = minf(ends[true], minf(f[7].x, f[8].x)) if f[4] else maxf(ends[false], maxf(f[7].x, f[8].x))
	# an open side far from there is the shore of an island
	if absf(sheets[true]) < 1e8 and ends[true] > sheets[true] + SHORE: ends[true] = -1e9
	if absf(sheets[false]) < 1e8 and ends[false] < sheets[false] - SHORE: ends[false] = 1e9
	var per := {}         # piece -> its open sides
	for f: Array in found:
		var here: bool = f[5] or (maxf(f[7].x, f[8].x) < ends[true] + NEAR_END if f[4] else minf(f[7].x, f[8].x) > ends[false] - NEAR_END)
		if here: per.get_or_add(f[0], []).append(f)
	var now := {}
	for o: int in per:
		var t := b[o + HdFeed.Batch.TEXTURE]
		var key := hash([l.d3_tex[t * 3] if t >= 0 else 0, b[o + HdFeed.Batch.KIND], per[o].map(func(f: Array) -> Array: return [f[7], f[8]])])
		now[key] = true
		if t >= 0 and not pieces._pictures.has(l.d3_tex[t * 3]): waits = true
		if not _made.has(key):
			var node := MeshInstance3D.new()
			node.mesh = _build(l, b, o, per[o])
			node.custom_aabb = AABB(Vector3(-20000, -20000, -2000), Vector3(40000, 40000, 4000))
			node.set_instance_shader_parameter("now_place", Vector4(0, 0, 0, 1))
			node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			add_child(node)
			_made[key] = node
		_made[key].material_override = pieces._material(l, b, o)
	for key: int in _made.keys():
		if now.has(key): continue
		_made[key].queue_free()
		_made.erase(key)


static func _side(p: Vector3, q: Vector3) -> Array:
	var a := Vector3i((p * 2.0).round())
	var b := Vector3i((q * 2.0).round())
	return [a, b] if a < b else [b, a]


## One face for each open side: from there to the side, with the picture as it lies on the old face. Bytes as the core sends them.
func _build(l: Dictionary, b: PackedInt32Array, o: int, sides: Array) -> ArrayMesh:
	var place: PackedByteArray = l.d3_place
	var look: PackedByteArray = l.d3_look
	var normals := b[o] + b[o + HdFeed.Batch.VERTICES] * 12
	var v := PackedByteArray()
	var nor := PackedByteArray()
	var att := PackedByteArray()
	for f: Array in sides:
		var go := Vector3(-FAR if f[4] else FAR, 0, 0)
		var uv := []
		for k in 3: uv.append(Vector2(look.decode_float(b[o + HdFeed.Batch.LOOK] + f[k + 1] * 24 + 4), look.decode_float(b[o + HdFeed.Batch.LOOK] + f[k + 1] * 24 + 8)))
		# go in shares of the two sides of the old face
		var s: Vector3 = f[8] - f[7]
		var r: Vector3 = f[9] - f[7]
		var ss := s.dot(s)
		var rr := r.dot(r)
		var sr := s.dot(r)
		var all := ss * rr - sr * sr
		if all < 0.01: continue
		var x := (go.dot(s) * rr - go.dot(r) * sr) / all
		var y := (go.dot(r) * ss - go.dot(s) * sr) / all
		var more: Vector2 = (uv[1] - uv[0]) * x + (uv[2] - uv[0]) * y
		for c in [[0, false], [1, false], [1, true], [0, false], [1, true], [0, true]]:
			var n: int = f[1 + c[0]]
			var p: Vector3 = f[7 + c[0]] + (go if c[1] else Vector3.ZERO)
			var t: Vector2 = uv[c[0]] + (more if c[1] else Vector2.ZERO)
			var from := b[o + HdFeed.Batch.LOOK] + n * 24
			v.append_array(PackedFloat32Array([p.x, p.y, p.z]).to_byte_array())
			nor.append_array(place.slice(normals + n * 4, normals + n * 4 + 4))
			att.append_array(look.slice(from, from + 4))
			att.append_array(PackedFloat32Array([t.x, t.y, p.x, p.y, p.z]).to_byte_array())
	var m := ArrayMesh.new()
	if nor.is_empty(): return m
	var n := nor.size() / 4
	v.append_array(nor)
	RenderingServer.mesh_add_surface(m.get_rid(), {"primitive": Mesh.PRIMITIVE_TRIANGLES, "format": _format, "vertex_count": n,
		"vertex_data": v, "attribute_data": att, "aabb": AABB(Vector3(-20000, -20000, -2000), Vector3(40000, 40000, 4000))})
	return m


func forget() -> void:
	for key: int in _made: _made[key].queue_free()
	_made.clear()
	waits = false
