extends RefCounted
## Statues: a figure of the game itself, standing still in a chosen pose, as one plain mesh for a stone material. The model
## comes from the player's own files of the newer games (scripts/core/hd/wii/library.gd). The model of the ROM has too few
## faces to be a sculpture.
##   figure(key, clips, share, high) -> ArrayMesh or null. clips: the first one the model has, none = as it was modelled.
##   share 0..1: moment of the clip.
##   The figure stands on y = 0, high pixels tall, and looks to the left.

const Library := preload("../wii/library.gd")
const Model := preload("../wii/model.gd")


static func figure(key: String, clips: Array, share: float, high: float, colour: Color, turn := -90.0, files := Callable(), only := ["wiiu", "wii"]) -> ArrayMesh:
	var lib := Library.new()
	if not only.any(func(x): return lib.available(x)): return null
	# unpacking the model takes seconds, so the finished statue is kept on the player's PC
	var kept := "user://hd/statue_%s.res" % str(hash([1, key, clips, share, high, colour.to_html(), turn, only, OS.get_environment("WIIU_DIR"), OS.get_environment("WII_DIR")]))
	if ResourceLoader.exists(kept):
		var had := load(kept) as ArrayMesh
		if had: return had
	if files.is_valid(): lib.ds_file = files
	else: lib._ds_warm(key)
	if not only.is_empty(): lib.sources.assign(only)
	if lib.available("wiiu") and "wiiu" in lib.sources:  # the model is in a pack of its own
		var pack: String = key + "_model"
		var inside: Dictionary = lib._models_in("wiiu", pack)
		for f in inside:
			if key in inside[f]: lib._found[key] = {"source": "wiiu", "archive": pack, "file": f, "model": key}
	lib._read(key)
	var got: Array = lib._ready.get(key, [])
	if got.is_empty() or got[0] == null: return null
	var m := Model.new()
	m.data = got[0]

	for r in got[1]: m.add_clips(r)
	var rows := PackedFloat32Array()
	for n in clips:
		if not m.has_clip(n): continue
		var c = m.clip(n)
		if c == null or c.bones.is_empty() and c.quats.is_empty() and not c.world.is_valid(): continue
		rows = c.bake(m.data)
		var line: int = m.data.bone_name.size() * 12
		rows = rows.slice(line * int(share * (c.frames - 1)), line * (int(share * (c.frames - 1)) + 1))
		break
	var out := _solid(m, rows, high, turn, colour)
	if out:
		DirAccess.make_dir_recursive_absolute("user://hd")
		ResourceSaver.save(out, kept)
	return out


static func _solid(m: Model, rows: PackedFloat32Array, high: float, turn: float, colour: Color) -> ArrayMesh:
	var bones := []
	for i in m.data.bone_name.size():
		var o := i * 12
		bones.append(Transform3D.IDENTITY if rows.is_empty() else Transform3D(Basis(Vector3(rows[o], rows[o + 4], rows[o + 8]), Vector3(rows[o + 1], rows[o + 5], rows[o + 9]), Vector3(rows[o + 2], rows[o + 6], rows[o + 10])), Vector3(rows[o + 3], rows[o + 7], rows[o + 11])))
	var spin := Basis(Vector3.UP, deg_to_rad(turn))
	var v := PackedVector3Array()
	var n := PackedVector3Array()
	var idx := PackedInt32Array()
	for s in m.data.surfaces:
		if s.soft: continue
		var first := v.size()
		var normals: PackedVector3Array = s.nrm if s.nrm.size() == s.pos.size() else Model._normals(s)
		for i in s.pos.size():
			var p := Vector3.ZERO
			var q := Vector3.ZERO
			for k in 4:
				var w: float = s.weights[i * 4 + k] / 255.0
				if w <= 0.0: continue
				var b: Transform3D = bones[s.bones[i * 4 + k]]
				p += b * s.pos[i] * w
				q += b.basis * normals[i] * w
			v.append(spin * p)
			n.append((spin * q).normalized())
		for i in s.idx: idx.append(first + i)
	if v.is_empty(): return null
	var box := AABB(v[0], Vector3.ZERO)
	for p in v: box = box.expand(p)
	var k := high / box.size.y
	var foot := Vector3(box.get_center().x, box.position.y, box.get_center().z)
	for i in v.size(): v[i] = (v[i] - foot) * k
	# stone: no fine holes in the shading, UV as in rock.gdshader (no edges, one tone)
	var uv := PackedVector2Array()
	uv.resize(v.size())
	uv.fill(Vector2(0, 0.5))
	var a := []
	a.resize(Mesh.ARRAY_MAX)
	a[Mesh.ARRAY_VERTEX] = v
	a[Mesh.ARRAY_NORMAL] = n
	a[Mesh.ARRAY_TEX_UV] = uv
	a[Mesh.ARRAY_INDEX] = idx
	var c := PackedColorArray()
	c.resize(v.size())
	c.fill(colour)
	a[Mesh.ARRAY_COLOR] = c
	var out := ArrayMesh.new()
	out.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)
	return out


static func clip_names(key: String, files: Callable, only := []) -> PackedStringArray:
	var lib := Library.new()
	lib.ds_file = files
	if not only.is_empty(): lib.sources.assign(only)
	lib._read(key)
	var got: Array = lib._ready.get(key, [])
	if got.is_empty() or got[0] == null: return []
	var m := Model.new()
	m.data = got[0]
	for r in got[1]: m.add_clips(r)
	return m.clip_names()
