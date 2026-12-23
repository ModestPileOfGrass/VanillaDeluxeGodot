extends RefCounted
## The third source: the 3D models of the DS game itself (read by scripts/port/nitro_model.gd), with smooth shading and a
## rounder shape. Always there, so every object has something to draw.

const Data := preload("model_data.gd")
const Clip := preload("clip.gd")
const Round := preload("round_shape.gd")

var data: Data
var _images: Array[Image] = []
var _anims := []                          # NitroAnim
var paths := []                           # their files: clips can also be asked for as "path#number"
var _rests := []
var _depth: PackedInt32Array


## nitro: a parsed NitroModel. anims: parsed NitroAnim files that belong to it. crease: edges sharper than this (degrees) stay.
static func make(n: String, nitro: RefCounted, anims: Array, crease := 62.0, rounds := 2) -> RefCounted:
	var r = load("res://scripts/core/hd/wii/ds_model.gd").new()
	r._anims = anims
	r._build(n, nitro, crease, rounds)
	return r


func _build(n: String, nitro: RefCounted, crease: float, rounds: int) -> void:
	var m := Data.new()
	data = m
	m.name = n
	m.source = "ds"
	m.texture_source = self
	for b in nitro.bones:
		var t: Transform3D = b.rest
		m.bone_name.append(b.name)
		m.bone_parent.append(b.parent)
		m.bone_scale.append(t.basis.get_scale())
		m.bone_rot.append(Vector3.ZERO)
		m.bone_quat.append(t.basis.orthonormalized().get_rotation_quaternion())
		m.bone_pos.append(t.origin)
		m.bone_comp.append(0)
		m.bone_billboard.append(0)
		m.bone_shown.append(1)
		_rests.append(t)
	for t in _world(_rests): m.bind.append(t); m.bind_inv.append(t.affine_inverse())
	var same := {}
	for s in nitro.surfaces:
		if s.verts.is_empty(): continue
		var pic := -1
		if s.image != null:
			pic = _images.find(s.image)
			if pic < 0: pic = _images.size(); _images.append(s.image)
		var soft: bool = s.alpha < 0.98 or _soft(s.image)
		var key := "%d|%s|%s|%d" % [pic, soft, s.repeat, s.texgen]
		if not same.has(key):
			same[key] = m.materials.size()
			var w := 1 if s.repeat else 0
			m.materials.append({"name": "m%d" % m.materials.size(), "kind": "plain", "soft": soft, "two_sided": s.faces == 3, "mirror": s.texgen == 2,
				"textures": [{"name": str(pic), "palette": "", "wrap": [w, w]}] if pic >= 0 else []})
		m.surfaces.append(_surface(s, same[key], soft))
	_smooth(m.surfaces, cos(deg_to_rad(crease)))
	if rounds: Round.run(m, 0.004, rounds, 12000)


static func _soft(img: Image) -> bool:
	return img != null and img.detect_alpha() == Image.ALPHA_BLEND


func _surface(s: Dictionary, material: int, soft: bool) -> Dictionary:
	var out := {"name": "", "pos": PackedVector3Array(), "nrm": PackedVector3Array(), "col": PackedColorArray(), "uv": [PackedVector2Array()],
		"uv_set": PackedInt32Array([0]), "bones": PackedByteArray(), "weights": PackedByteArray(), "idx": PackedInt32Array(),
		"material": material, "bone": s.bones[0] if s.bones.size() else 0, "order": 0, "soft": soft}
	for i in s.verts.size():
		out.pos.append(s.verts[i]); out.nrm.append(s.normals[i]); out.uv[0].append(s.uvs[i])
		out.col.append(Color(s.colors[i], s.alpha))
		out.bones.append_array([mini(s.bones[i], 255), 0, 0, 0]); out.weights.append_array([255, 0, 0, 0])
		out.idx.append(i)
	return out


# Works the surface directions out again over all parts together: round where the angle is small, sharp where it is not.
# Then equal corners become one.
static func _smooth(surfaces: Array, crease: float) -> void:
	var at := {}                          # place -> face directions, as long as the faces are large
	for s in surfaces:
		var known := {}; var parts := {}  # does the file give directions at all?
		for i in s.nrm.size(): known[s.nrm[i]] = true; parts[s.bones[4 * i]] = true
		var idx: PackedInt32Array = s.idx
		for t in range(0, idx.size(), 3):
			var a: Vector3 = s.pos[idx[t]]; var b: Vector3 = s.pos[idx[t + 1]]; var c: Vector3 = s.pos[idx[t + 2]]
			var n := (c - a).cross(b - a)
			if known.size() > parts.size() and n.dot(s.nrm[idx[t]] + s.nrm[idx[t + 1]] + s.nrm[idx[t + 2]]) < 0.0:
				var x := idx[t + 1]       # they are more reliable than the order of the corners
				idx[t + 1] = idx[t + 2]; idx[t + 2] = x
				n = -n
			for v in [a, b, c]:
				var key := Vector3i((v * 512.0).round())
				if not at.has(key): at[key] = []
				at[key].append(n)
		s.idx = idx
	for s in surfaces:
		var nrm := PackedVector3Array()
		nrm.resize(s.pos.size())
		for t in range(0, s.idx.size(), 3):
			var a: Vector3 = s.pos[s.idx[t]]; var b: Vector3 = s.pos[s.idx[t + 1]]; var c: Vector3 = s.pos[s.idx[t + 2]]
			var own := (c - a).cross(b - a).normalized()
			for k in 3:
				var i: int = s.idx[t + k]
				var sum := Vector3.ZERO
				for f in at[Vector3i((s.pos[i] * 512.0).round())]:
					if (f as Vector3).normalized().dot(own) >= crease: sum += f
				nrm[i] = sum.normalized() if sum.length_squared() > 1e-14 else own
		s.nrm = nrm
		var seen := {}
		var keep := {"pos": PackedVector3Array(), "nrm": PackedVector3Array(), "col": PackedColorArray(), "uv": PackedVector2Array(), "bones": PackedByteArray(), "weights": PackedByteArray()}
		var idx := PackedInt32Array()
		for i in s.idx:
			var key := [s.pos[i], (s.nrm[i] * 100.0).round(), s.uv[0][i], s.col[i], s.bones[4 * i]]
			var n = seen.get(key)
			if n == null:
				n = keep.pos.size()
				seen[key] = n
				keep.pos.append(s.pos[i]); keep.nrm.append(s.nrm[i]); keep.uv.append(s.uv[0][i]); keep.col.append(s.col[i])
				keep.bones.append_array(s.bones.slice(4 * i, 4 * i + 4)); keep.weights.append_array(s.weights.slice(4 * i, 4 * i + 4))
			idx.append(n)
		s.pos = keep.pos; s.nrm = keep.nrm; s.uv = [keep.uv]; s.col = keep.col; s.bones = keep.bones; s.weights = keep.weights; s.idx = idx


func image(n: String, _pal := "") -> Image:
	return _images[int(n)] if n.is_valid_int() and int(n) < _images.size() else null


## The DS has the red Koopa only as a flat picture: shell and shoes of the green model in red. The eyes at the sides stay.
func turn_red() -> void:
	for k in _images.size():
		var img: Image = _images[k].duplicate()
		var w := img.get_width()
		for y in img.get_height(): for x in range(w * 3 / 16, w * 13 / 16):
			var c := img.get_pixel(x, y)
			if c.a > 0.0 and c.h > 0.28 and c.h < 0.47 and c.s > 0.4: img.set_pixel(x, y, Color.from_hsv(0.01, minf(c.s, 0.92), minf(c.v * 1.15, 1.0), c.a))
		_images[k] = img


func clips() -> Dictionary:
	var out := {}
	for i in _anims.size():
		for n in _anims[i].anims:
			if not out.has(n): out[n] = {"ds": i, "name": n}
		if i < paths.size():
			var list: Array = _anims[i].anims.keys()
			for k in list.size(): out["%s#%d" % [paths[i], k]] = {"ds": i, "name": list[k]}
	return out


func clip(n: String, parts: Dictionary) -> Clip:
	var a = _anims[parts.ds]
	var c := Clip.new()
	c.name = n
	c.frames = maxi(a.frames(parts.name), 1)
	c.loop = false                        # the game itself says which frame to show
	c.world = func(f: float) -> Array: return _world(a.sample(parts.name, minf(f, c.frames - 1.0), _rests))
	return c


func _world(locals: Array) -> Array:
	var out := []
	for i in locals.size():
		var p: int = data.bone_parent[i]
		out.append(out[p] * locals[i] if p >= 0 and p < i else locals[i])
	return out
