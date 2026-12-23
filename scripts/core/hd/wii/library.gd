extends RefCounted
## The one door to all characters. Ask with the name of the DS model (or a class number for things the DS draws as
## pictures) and get the best model the player's files have: Wii U, then Wii, then the DS model itself with smooth
## shading. Nothing is ever required, nothing is copied into the project: it is read when needed and kept in user://hd.
##
##   var lib := Library.new()                       one for the whole game
##   lib.prepare("wanwan")                          starts reading on a worker thread
##   var c := lib.character("wanwan")               a new character, null while it is still being read (or unknown)
##   lib.drive(c, "wanwan", anims)                  anims as in gfx3d_model.anim: [{kind, name, frame, frame_count, weight}]
##   c.transform = base * lib.fit("wanwan")         base = gfx3d_model.base as Transform3D
##
## Folders with the player's extracted files: environment WIIU_DIR and WII_DIR, or one line in user://wiiu_dir.txt and
## user://wii_dir.txt, or wiiu_files/ and wii_files/ beside the project. Wii U: the folder that has content/ in it.
## Wii: the folder that has Object/ in it. Encrypted files are not opened.

const Packs := preload("packs.gd")
const Table := preload("table.gd")
const Brres := preload("brres.gd")
const Bfres := preload("bfres.gd")
const Model := preload("model.gd")
const Data := preload("model_data.gd")
const Clip := preload("clip.gd")
const Tiles := preload("tiles.gd")
const Round := preload("round_shape.gd")
const DsModel := preload("ds_model.gd")
const Retarget := preload("retarget.gd")
const Character := preload("character.gd")


## Gives the bytes of a file of the DS game: func(path: String) -> PackedByteArray, path as "/enemy/wanwan.nsbmd".
var ds_file := Callable()
## Only these sources, best first. The options menu can take some out.
var sources: Array[String] = ["wiiu", "wii", "ds"]
var round_shapes := true
var log_lines := PackedStringArray()

var _roots := {}
var _index := {}                          # source + archive -> {file inside: [model names]}, only of archives that were asked for
var _found := {}
var _models := {}                         # key -> Model
var _tasks := {}                          # key -> task number
var _ready := {}                          # key -> Data that waits for its engine resources
var _plan := {}                           # key + DS clip -> name of the clip
var _fit := {}
var _ds := {}                             # DS model name -> DsModel
var _lock := Mutex.new()
var _ds_places := {}


func _init() -> void:
	for s in ["wiiu", "wii"]:
		var r := _find_root(s)
		if r != "": _roots[s] = r


# ---------------------------------------------------------------- where the files are

static func folder_of(source: String, root: String) -> String:
	if source == "wii": return root.path_join("Object")
	for p in ["content/Common/actor", "Common/actor"]:
		if DirAccess.dir_exists_absolute(root.path_join(p)): return root.path_join(p)
	return ""


static func _find_root(source: String) -> String:
	var list := [OS.get_environment("WII_DIR" if source == "wii" else "WIIU_DIR")]
	var note := "user://%s_dir.txt" % source
	if FileAccess.file_exists(note): list.append(FileAccess.get_file_as_string(note).strip_edges())
	for p in ["res://%s_files" % source, "res://../%s_files" % source]: list.append(ProjectSettings.globalize_path(p))
	for r in list:
		if r == "": continue
		var f := folder_of(source, r)
		if f != "" and DirAccess.dir_exists_absolute(f): return r
	return ""


func available(source: String) -> bool: return source == "ds" or _roots.has(source)


# Model names in one archive ("" = there is no such file). Kept, because find() is asked often.
func _models_in(source: String, archive: String) -> Dictionary:
	var id := source + "/" + archive
	_lock.lock()
	var had = _index.get(id)
	_lock.unlock()
	if had != null: return had
	var out := {}
	var path := _path(source, archive)
	if path != "":
		var files := _contents(path)
		for f in files:
			var r := _reader(files[f])
			if r: out[f] = r.model_names()
	_lock.lock()
	_index[id] = out
	_lock.unlock()
	return out


func _path(source: String, archive: String) -> String:
	for e in ["szs", "arc", "arc.LZ", "sarc", "bfres", "brres"]:
		var p := folder_of(source, _roots[source]).path_join(archive + "." + e)
		if FileAccess.file_exists(p): return p
	return ""


static func _contents(path: String) -> Dictionary:
	var raw := Packs.unpack(FileAccess.get_file_as_bytes(path))
	var out := Packs.files(raw)
	if out.is_empty() and raw.size() > 8: out[path.get_file()] = raw
	return out


static func _reader(d: PackedByteArray) -> RefCounted:
	d = Packs.unpack(d)
	if d.size() < 16: return null
	var tag := d.slice(0, 4).get_string_from_ascii()
	return Brres.open(d) if tag == "bres" else Bfres.open(d) if tag == "FRES" else null


# ---------------------------------------------------------------- which model

## Entry of the table for a DS model name or a class number.
## "name#fire" is the same model in the fire colours.
static func entry(key) -> Dictionary:
	if key is String and key.contains("@"):
		var name: String = key.get_slice("@", 0)
		var suit: Dictionary = entry(name).duplicate()
		suit.find = [Table.SUITS[int(key.get_slice("@", 1))][name]]
		return suit
	if key is String: key = key.get_slice("#", 0)
	if key is int:
		var e: Dictionary = Table.SPRITES.get(key, {})
		if e.has("like"):
			e = e.duplicate()
			e.merge(Table.SPRITES[e.like])
		return e
	if key is String and key.begins_with("item:"): return Table.ITEMS.get(int(key.substr(5)), {})
	return Table.EXTRA[key] if Table.EXTRA.has(key) else Table.MODELS.get(key, {})


## Where the best model for this key is: {source, archive, file, model}, empty = only the DS model. Looks into the archives
## the entry names ("pack") and into those called like the model.
func find(key) -> Dictionary:
	if _found.has(key): return _found[key]
	var e := entry(key)
	var hit := {}
	for s in sources:
		if not hit.is_empty() or not _roots.has(s): continue
		var packs: Array = e.get("pack", []) + e.get("find", [])
		for n: String in e.get("find", []):
			for a: String in packs:
				var inside := _models_in(s, a)
				for f in inside:
					for m: String in inside[f]:
						if hit.is_empty() and m.to_lower() == n.to_lower(): hit = {"source": s, "archive": a, "file": f, "model": m}
	_found[key] = hit
	return hit


# ---------------------------------------------------------------- reading

## Starts reading in the background. Harmless to call again.
func prepare(key) -> void:
	if _models.has(key) or _tasks.has(key) or _builds_while_drawing(): return
	_ds_warm(key)
	_tasks[key] = WorkerThreadPool.add_task(_read.bind(key), false, "hd model")


## True as soon as character() will give something.
func is_ready(key) -> bool:
	_finish(key)
	return _models.has(key) and not _is_waiting(key)


# Every model has shaders of its own. Drawn at once, the picture would stop until the driver has built them (2 s and more with
# a model it has never seen). So the model first lies behind the camera: the engine builds them on its threads, and whoever
# asks draws the DS model until then.
const BEHIND := Vector3(0, 0, 200000)
var _waiting := {}                    # key -> [node, task, first picture]


# The old renderer (OpenGL, for PCs without Vulkan) cannot prepare anything on the side: every new model stopped the picture for
# seconds in the middle of a jump. There the DS models stay, they all share a few shaders.
static func _builds_while_drawing() -> bool:
	return RenderingServer.get_current_rendering_method() == "gl_compatibility"


func _show_card(key, mesh: Mesh) -> void:
	var tree := Engine.get_main_loop() as SceneTree
	if mesh == null or tree == null or DisplayServer.get_name() == "headless": return
	var node := MeshInstance3D.new()
	node.mesh = mesh
	node.position = BEHIND
	node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	tree.root.add_child(node)
	# Low priority: it runs when the engine's threads have taken everything that was there before
	_waiting[key] = [node, WorkerThreadPool.add_group_task(func(_i: int) -> void: pass, OS.get_processor_count() * 2, -1, false), Engine.get_frames_drawn()]


func _is_waiting(key) -> bool:
	if not _waiting.has(key): return false
	var w: Array = _waiting[key]
	if Engine.get_frames_drawn() < w[2] + 4 or not WorkerThreadPool.is_group_task_completed(w[1]): return true
	_end_wait(key)
	return false


func _end_wait(key) -> void:
	WorkerThreadPool.wait_for_group_task_completion(_waiting[key][1])
	if is_instance_valid(_waiting[key][0]): _waiting[key][0].queue_free()
	_waiting.erase(key)


func _notification(what: int) -> void:
	if what == NOTIFICATION_PREDELETE:
		for key in _waiting.keys(): _end_wait(key)


## A new character, or null while it is not read yet (wait = true waits for it).
func character(key, wait := false) -> Character:
	prepare(key)
	if wait and _tasks.has(key):
		WorkerThreadPool.wait_for_task_completion(_tasks[key])
		_done(key)
	_finish(key)
	if _models.get(key) == null: return null
	var c := Character.new()
	c.setup(_models[key])
	return c


func _finish(key) -> void:
	if _tasks.has(key) and WorkerThreadPool.is_task_completed(_tasks[key]):
		WorkerThreadPool.wait_for_task_completion(_tasks[key])
		_done(key)


func _done(key) -> void:
	_tasks.erase(key)
	_lock.lock()
	var got: Array = _ready.get(key, [])
	_ready.erase(key)
	_lock.unlock()
	if got.is_empty() or got[0] == null:
		_models[key] = null
		return
	var m := Model.new()
	m.data = got[0]
	for r in got[1]: m.add_clips(r)
	m.build()
	_models[key] = m
	_show_card(key, m.mesh)


func _read(key) -> void:
	var at := find(key)
	var data: Data = null
	var clips := []
	if not at.is_empty():
		var files := _contents(_path(at.source, at.archive))
		var all := []
		for f in files:
			var r := _reader(files[f])
			if r: all.append([f, r])
		for x in all:
			for y in all:
				if x != y: x[1].others.append(y[1])
			if entry(key).has("tiles") and at.source == "wiiu":
				var t = Tiles.open(folder_of(at.source, _roots[at.source]))
				if t: x[1].others.append(t)
		for more: String in entry(key).get("more", []):          # animations kept in another archive
			var p := _path(at.source, more)
			if p == "": continue
			var extra := _contents(p)
			for f in extra:
				var r := _reader(extra[f])
				if r: clips.append(r)
		for x in all:
			if x[0] == at.file:
				data = x[1].model(at.model)
				clips.push_front(x[1])
			else: clips.append(x[1])
		if data != null and entry(key).has("tiles"):
			for m in data.materials: m.cutout = true; m.soft = false; m.cull = 0
		if data != null:
			for n: String in entry(key).get("without", []):      # parts that only the newer game shows
				if data.bone(n) >= 0: data.bone_shown[data.bone(n)] = 0
		if data != null and round_shapes: Round.run(data)
		if data == null: _note("could not read %s in %s" % [at.model, at.archive])
	if data == null and "ds" in sources:
		var d = _ds_model(key)
		if d:
			data = d.data
			clips = [d]
	_lock.lock()
	_ready[key] = [data, clips]
	_lock.unlock()


func _note(s: String) -> void:
	_lock.lock()
	log_lines.append(s)
	_lock.unlock()


# ---------------------------------------------------------------- the DS model of the same thing

func _ds_warm(key) -> void:               # the project's DS readers are looked up on the main thread once
	if not ds_file.is_valid():
		var store = (Engine.get_main_loop() as SceneTree).root.get_node_or_null("RomStore")
		if store: ds_file = store.get_file


## DS file that has a model, from the list made by ds_places.gd (names only).
func _ds_model(key) -> RefCounted:
	if not key is String or not ds_file.is_valid(): return null
	_lock.lock()
	var had = _ds.get(key)
	_lock.unlock()
	if had: return had
	var place: Array = preload("ds_places.gd").MODELS.get(str(entry(key).get("ds", key)).get_slice("#", 0), [])
	if place.is_empty(): return null
	var nitro = load("res://scripts/port/nitro_model.gd").new()
	nitro.name_override = {"@texmtx": 1, "@alpha": 1}
	if key.ends_with("#fire"):            # the second palette in the file, 512 bytes behind the first
		var who := "luigi" if key.contains("luigi") else "mario"
		nitro.name_override.merge({"@n_%s_body" % who: 512, "@n_%s_head" % who: 512})
	if not nitro.parse(_ds_bytes(place[0]), place[1]): return null
	var anims := []
	for f in place[2]:
		var a = load("res://scripts/port/nitro_anim.gd").new()
		if a.parse(_ds_bytes(f)): anims.append(a)
	var d = DsModel.make(key, nitro, anims)
	if entry(key).has("ds_red"): d.turn_red()
	d.paths = place[2]
	_lock.lock()
	_ds[key] = d
	_lock.unlock()
	return d


func _ds_bytes(path: String) -> PackedByteArray:
	var d: PackedByteArray = ds_file.call(path)
	return Packs.unpack(d)


# ---------------------------------------------------------------- size, movement

## Turns model units into the units of the DS model, so that what you see is as large as what you touch.
func fit(key) -> Transform3D:
	if _fit.has(key): return _fit[key]
	var m: Model = _models.get(key)
	if m == null or m.data.source == "ds": return Transform3D.IDENTITY
	var e := entry(key)
	var s := 1.0
	if e.has("scale"): s = e.scale
	else:
		var want := 0.0
		if e.has("height"): want = e.height
		else:
			var d = _ds_model(key)
			if d: want = _tall(d.data)
		var have := _tall(m.data)
		if want > 0.0 and have > 0.0: s = want / have
	_fit[key] = Transform3D(Basis.from_scale(Vector3.ONE * s), Vector3.ZERO)
	return _fit[key]


static func _tall(d: Data) -> float:
	var lo := INF; var hi := -INF
	for s in d.surfaces:
		if d.bone_shown[s.bone] == 0 or s.soft: continue
		for p in s.pos: lo = minf(lo, p.y); hi = maxf(hi, p.y)
	return hi - lo if hi > lo else 0.0


## Clip of the character's model for a DS animation ("" = none). Carries DS-only player poses over when marked "@".
func clip_for(key, ds_clip: String) -> String:
	var id := "%s|%s" % [key, ds_clip]
	if _plan.has(id): return _plan[id]
	var m: Model = _models.get(key)
	if m == null: return ""
	var out := ""
	if m.data.source == "ds": out = ds_clip if m.has_clip(ds_clip) else ""
	else:
		var e := entry(key)
		if e.get("player", 0) and Table.PLAYER.get(ds_clip, [""])[0] == "@": out = _carry_over(key, m, ds_clip)
		if out == "": out = Table.match_clip(ds_clip, e, Array(m.clip_names()))
	_plan[id] = out
	return out


func _carry_over(key, m: Model, ds_clip: String) -> String:
	var d = _ds_model(key)
	if d == null or not d.clips().has(ds_clip) or not d.clips().has("wait") or not m.has_clip("wait"): return ""
	var pair := Retarget.pairs(m.data, d.data)
	var found := 0
	for p in pair: found += int(p >= 0)
	if found < 8: return ""
	var ref: Clip = d.clip("wait", d.clips()["wait"])
	var from: Clip = d.clip(ds_clip, d.clips()[ds_clip])
	var own_ref: Array = Retarget.world_at(m.data, m.clip("wait"), 0.0)
	var c := Retarget.run(m.data, own_ref, d.data, ref.world.call(0.0), from, pair)
	var n := "ds:" + ds_clip
	m.add_clip(n, c)
	return n


## Frame of a clip for a frame of the DS animation: the same share of the way, so steps and hits fall on the same moment.
func frame_for(key, clip: String, ds_frame: float, ds_frames: float) -> float:
	var m: Model = _models.get(key)
	var c := m.clip(clip) if m else null
	if c == null: return ds_frame
	if absf(c.frames - ds_frames) <= 1.0 or ds_frames <= 1.0: return ds_frame
	return ds_frame * c.frames / ds_frames if c.loop else ds_frame * (c.frames - 1.0) / (ds_frames - 1.0)


## Sets a character to what the DS shows right now. anims: gfx3d_model.anim entries as dictionaries.
func drive(c: Character, key, anims: Array) -> void:
	var first := true
	for a in anims:
		if a.kind != "J.AC": continue
		var n := clip_for(key, a.name)
		if n == "": continue
		var f := frame_for(key, n, a.frame, a.frame_count)
		if first: c.pose(n, f)
		else: c.blend(n, f, a.weight)
		first = false
	if first: c.pose("", 0.0)
	if anims.size() < 2: c.blend("", 0.0, 0.0)
	var e := entry(key)
	if e.has("values") and c.model.has_clip(e.values): c.values(e.values, e.get("values_frame", 0.0))


## Pose for a class the DS draws as pictures. picture: the class's own picture number, see Table.SPRITES.
func drive_picture(c: Character, kind: int, picture: int) -> void:
	var e := entry(kind)
	var p: Array = e.get("pictures", {}).get(picture, ["walk", 0.0])
	var n := Table.match_clip(p[0], e, Array(c.model.clip_names()))
	var cl := c.model.clip(n)
	if cl: c.pose(n, p[1] * cl.frames)
