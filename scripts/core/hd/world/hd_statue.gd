extends RefCounted
## Statues: a figure of the game itself, standing still in a chosen pose, as one plain mesh for a stone material. The model
## comes from the player's own files of the newer games (scripts/core/hd/wii/library.gd). The model of the ROM has too few
## faces to be a sculpture.
##   figure(key, clips, share, high) -> arrays of a mesh, empty = not possible. clips: the first one the model has, none = as it was modelled.
##   share 0..1: moment of the clip.
##   The figure stands on y = 0, high pixels tall, and looks to the left.
## The first time this takes seconds (large files of the newer game). Then the finished figure is kept in user://hd. Ask
## kept() for that one. When it is empty but possible() is true, call figure() on a
## worker thread: it only works with plain data, so it is safe there, also while the game is being closed.

const Library := preload("../wii/library.gd")
const Model := preload("../wii/model.gd")


const NEWER := ["wiiu", "wii"]


## Runs work on a worker thread. When the game is closed meanwhile, closing waits for it.
class Later extends Node:
	var job := -1
	func _exit_tree() -> void:
		if job >= 0 and not WorkerThreadPool.is_task_completed(job): WorkerThreadPool.wait_for_task_completion(job)
	func _process(_d: float) -> void:
		if WorkerThreadPool.is_task_completed(job):
			WorkerThreadPool.wait_for_task_completion(job)
			job = -1
			queue_free()


static func later(work: Callable) -> void:  # from any thread
	(func() -> void:
		var l := Later.new()
		l.job = WorkerThreadPool.add_task(work)
		(Engine.get_main_loop() as SceneTree).root.add_child(l)).call_deferred()


static func possible() -> bool:
	var lib := Library.new()
	return NEWER.any(func(x): return lib.available(x))


static func _place(key: String, clips: Array, share: float, high: float, colour: Color, turn: float) -> String:
	return "user://hd/statue_%s.dat" % str(hash([2, key, clips, share, high, colour.to_html(), turn, str(Library.new()._roots)]))


static func kept(key: String, clips: Array, share: float, high: float, colour: Color, turn: float) -> Array:
	var file := FileAccess.open(_place(key, clips, share, high, colour, turn), FileAccess.READ)
	var had: Variant = file.get_var() if file else null
	return had if had is Array and had.size() == Mesh.ARRAY_MAX else []


static func figure(key: String, clips: Array, share: float, high: float, colour: Color, turn := -90.0, files := Callable(), only := NEWER) -> Array:
	var lib := Library.new()
	if not only.any(func(x): return lib.available(x)): return []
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
	if got.is_empty() or got[0] == null: return []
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
	if not out.is_empty():
		var place := _place(key, clips, share, high, colour, turn)
		DirAccess.make_dir_recursive_absolute("user://hd")
		var file := FileAccess.open(place + ".new", FileAccess.WRITE)
		if file:
			file.store_var(out)
			file.close()
			DirAccess.rename_absolute(place + ".new", place)
	return out


static func _solid(m: Model, rows: PackedFloat32Array, high: float, turn: float, colour: Color) -> Array:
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
	if v.is_empty(): return []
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
	return a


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
