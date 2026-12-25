class_name HdWarmUp
extends Node3D
## Gets the graphics card ready for the scenery, so that no level stops the picture when it appears for the first time.
## Put it into the SAME viewport the levels are drawn in (the work depends on its picture format), in view of the camera,
## behind a loading screen. It shows every material once, one after another, and frees itself at the end.
##
##   var w := HdWarmUp.start(style)   places: list of tilesets, default all of World 1
##   viewport.add_child(w)
##   w.progress                       0..1
##   await w.finished

signal finished

const WORLD_1 := ["nohara", "chika", "chika3", "suichu", "toride", "toride_boss", "yakata", "yakata_boss", "kinoko", "kumo", "mame_bonus"]

static var _kept := {}     ## every prepared shader. As long as it is used somewhere, the engine keeps what it has made for it
static var trace := false  ## prints how long every material took
const BEHIND := Vector3(0, 0, 200000)

var _ready_to_show := []  # [node, name]
var _next := []           # [material, name] that nobody has asked for yet
var _begun := false
var _marks := -1
var _rest: GfxShaders.Rest
var _waiting := true
var _frames := 0
var _last := ""
var _since := 0

var progress := 0.0
var _todo := []   # [theme, material name]
var _count := 0
var _mesh: ArrayMesh
var _shown := {}  # shader and kind of mesh that were already there


static func start(style := HdTheme.DEFAULT, places: Array = WORLD_1) -> HdWarmUp:
	var w := HdWarmUp.new()
	var m := HdMesh.new()
	m.add_round_box(Vector3.ONE, 0.1, 1)
	w._mesh = m.build()
	for place in places:
		if not FileAccess.file_exists(HdTheme.DIR + place + ".json"): continue
		var theme := HdTheme.open(["base", place], style)
		for name in theme.get_at("materials", {}):
			if name != "finish": w._todo.append([theme, name])
	w._count = maxi(w._todo.size(), 1)
	return w


# First everything is put into the scene behind the camera. Nothing is drawn, but the engine starts to prepare all materials
# on its worker threads, many at the same time, while the picture goes on. Drawn right away, the picture would stop for
# seconds for every one of them (2 to 5 s with a shader the graphics driver has never seen).
# Only a few at a time: the next ones follow as soon as the threads have taken these. So all threads stay busy, but little is left
# in the queue when the player closes the game meanwhile. Nothing can take a job out of that queue again.
const AT_ONCE := 1
const SEEN := 2          # pictures until the engine has asked its threads for a new material

func _begin() -> void:
	var t := Time.get_ticks_usec()
	for x in _todo:
		var material: ShaderMaterial = x[0].material(x[1])
		if _shown.has(material.shader): continue
		_shown[material.shader] = true
		_kept[material.shader] = true
		_next.append([material, x[1] + " " + x[0].get_at("materials." + x[1] + ".shader", x[1])])
	_todo.clear()
	_count = maxi(_next.size(), 1)
	_begun = true
	if trace: print("WARM ", _count, " shaders to prepare, listed in ", (Time.get_ticks_usec() - t) / 1000, " ms")


func _process(_delta: float) -> void:
	if trace:
		if _last != "": print("WARM ", _last, " ", (Time.get_ticks_usec() - _since) / 1000, " ms")
		_since = Time.get_ticks_usec()
	if not _begun:
		_begin()
		_last = "begin"
		return
	if _waiting:
		_last = "waiting"
		if _marks == -1:
			if _frames == 0:
				if _next.is_empty():
					# taken by the threads is not finished: drawn too early, the picture would stop for the last ones
					if _rest == null: _rest = GfxShaders.Rest.new()
					if not _rest.is_there(): return
					_waiting = false
				for i in mini(AT_ONCE, _next.size()):
					var x: Array = _next.pop_back()
					var node := _sample(x[0])
					node.position = BEHIND
					add_child(node)
					_ready_to_show.append([node, x[1]])
			_frames += 1
			# runs when the engine's own work, which was there before, has been taken by the threads
			if _frames > SEEN and _waiting: _marks = WorkerThreadPool.add_group_task(func(_i: int) -> void: pass, OS.get_processor_count() * 2, -1, false)
		elif WorkerThreadPool.is_group_task_completed(_marks):
			WorkerThreadPool.wait_for_group_task_completion(_marks)
			_marks = -1
			_frames = 0
			progress = 0.6 * (1.0 - float(_next.size()) / _count)
		if _waiting: return
	if _ready_to_show.is_empty():
		set_process(false)
		progress = 1.0
		for i in 3: await get_tree().process_frame
		finished.emit()
		queue_free()
		return
	var one: Array = _ready_to_show.pop_back()  # now in view, one per picture
	one[0].position = Vector3(_ready_to_show.size() % 10, _ready_to_show.size() / 10, 0) * 2.0
	_last = one[1]
	progress = maxf(progress, 1.0 - 0.4 * float(_ready_to_show.size()) / _count)


func _notification(what: int) -> void:   # not in _exit_tree: the scene moves from the menu to the game meanwhile
	if what == NOTIFICATION_PREDELETE and _marks != -1: WorkerThreadPool.wait_for_group_task_completion(_marks)


func _sample(material: Material) -> Node3D:
	var all := Node3D.new()
	var one := MeshInstance3D.new()
	one.mesh = _mesh
	one.material_override = material
	all.add_child(one)
	for colours in 2:
		var many := MultiMeshInstance3D.new()
		many.multimesh = MultiMesh.new()
		many.multimesh.transform_format = MultiMesh.TRANSFORM_3D
		many.multimesh.use_colors = colours == 1
		many.multimesh.mesh = _mesh
		many.multimesh.instance_count = 1
		many.multimesh.set_instance_transform(0, Transform3D(Basis.IDENTITY, Vector3(0, 0, 2 + colours)))
		if colours: many.multimesh.set_instance_color(0, Color(0.5, 0.5, 0.5, 0.5))
		many.material_override = material
		all.add_child(many)
	return all
