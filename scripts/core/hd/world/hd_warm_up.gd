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

static var trace := false  ## prints how long every material took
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


func _process(_delta: float) -> void:
	if trace:
		if _last != "": print("WARM ", _last, " ", (Time.get_ticks_usec() - _since) / 1000, " ms")
		_since = Time.get_ticks_usec()
	if _todo.is_empty():
		set_process(false)
		progress = 1.0
		for i in 3: await get_tree().process_frame
		finished.emit()
		queue_free()
		return
	while not _todo.is_empty():  # go on to the next one that needs work, then give the frame back
		var t: Array = _todo.pop_back()
		var material: Material = t[0].material(t[1])
		progress = 1.0 - float(_todo.size()) / _count
		var key: Variant = (material as ShaderMaterial).shader
		if _shown.has(key): continue
		_shown[key] = true
		_last = t[1] + " " + t[0].get_at("materials." + t[1] + ".shader", t[1])
		_show(material)
		break


func _show(material: Material) -> void:
	var at := Vector3(_shown.size() % 10, _shown.size() / 10, 0) * 2.0
	var one := MeshInstance3D.new()
	one.mesh = _mesh
	one.material_override = material
	one.position = at
	add_child(one)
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
		many.position = at
		add_child(many)
