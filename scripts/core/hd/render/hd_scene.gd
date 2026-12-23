class_name HdScene
extends Node3D
## The Deluxe picture: a real 3D scene driven by the running game. It only reads what the game does.
##
##   open(rom)                 once, with the player's ROM: the scenery reads the level files from it
##   can_show()                false while there is nothing to show (no level, scenery still being built)
##   step(core)                after every game step
##   show_moment(t, window)    every drawn frame. t = 0 the step before, 1 = the newest one
##
## EXPECTED FROM THE NEIGHBOURS
##   scripts/core/hd/world/hd_world.gd  (class HdWorld): open(course, style), set_tile(cell, id), look_at_view(camera, time),
##       and `look` (HdTheme) with the light values. In use.
##   scripts/core/hd/wii/actors.gd  (Node3D, not there yet). When the file exists it is used like this:
##       open(rom)                          the ROM and where the Wii files are, once
##       step(feed: HdFeed) -> Dictionary   after every step; returns {object id: true} for everything it draws itself,
##                                          so the DS model of that object is left out
##       show_moment(feed: HdFeed, t)       every drawn frame: places and poses for the moment t, HdFeed.object_place(row, t)
##   Both: 1 unit = 1 DS pixel, y up, play plane z = 0, no lights or environments of their own, shadows on.

const ACTORS := "res://scripts/core/hd/wii/actors.gd"

var feed := HdFeed.new()
var camera := HdCamera.new()
var light := HdLight.new()
var pieces := HdPieces.new()
var sprites := HdSprites.new()
var world: HdWorld
var actors: Node3D
var quality := HdLight.Quality.HIGH
var _rom: NdsRom
var _area := ""
var _worlds := {}               # area -> HdWorld, null = there is none
var _tasks := {}                # area -> number of the thread task that builds it
var style_name := HdTheme.DEFAULT
var _warm := 0                  # frames drawn behind the DS picture
var _samples: Node3D


func _init() -> void:
	add_child(camera)
	add_child(light)
	add_child(pieces)
	add_child(sprites)


func open(rom: PackedByteArray) -> void:
	_rom = NdsRom.new()
	if _rom.open(rom) != "":
		_rom = null
	elif not RomStore.is_ready():
		RomStore.load_rom_bytes(rom)   # the scenery takes the names of the tile sets from there
	if ResourceLoader.exists(ACTORS):
		actors = load(ACTORS).new()
		add_child(actors)
		actors.open(rom)


func start() -> void:
	set_quality(quality)
	camera.make_current()


func set_quality(value: int) -> void:
	quality = value as HdLight.Quality
	light.set_quality(get_viewport(), quality)


## The first 3D frame makes the graphics driver prepare shadows, lights and effects, which can take seconds. So the scene
## is drawn for a few frames right after the start, behind the DS picture, with one small thing of every kind in it.
func warm_up() -> bool:
	const FRAMES := 12
	if _warm > FRAMES:
		return false
	if _warm == 0:
		_samples = Node3D.new()
		add_child(_samples)
		camera.position = Vector3(0, 0, HdCamera.distance_for(192.0))
		for shader in HdPieces.SHADERS + [HdSprites.SHADER]:
			var m := MeshInstance3D.new()
			m.mesh = QuadMesh.new()
			m.material_override = ShaderMaterial.new()
			m.material_override.shader = shader
			m.position = Vector3(randf_range(-20, 20), 0, 0)
			_samples.add_child(m)
	_warm += 1
	if _warm > FRAMES:
		_samples.queue_free()
		_samples = null
	return true


## False where Deluxe has nothing to show yet: outside of levels, or without scenery for this one.
func can_show() -> bool:
	return feed.in_level() and world != null


func step(core: RefCounted) -> void:
	feed.update(core)
	if feed.area_name != _area:
		_area = feed.area_name
		_open_area()
	if world:
		var c := feed.changes
		for i in range(0, c.size() - 3, 4):
			world.set_tile(Vector2i(c[i], c[i + 1]), c[i + 3])
	pieces.hidden_objects = actors.step(feed) if actors else {}
	pieces.update(feed)
	sprites.hidden_objects = pieces.hidden_objects
	sprites.update(feed)


func show_moment(t: float, window: Vector2) -> void:
	camera.follow(feed, t, window)
	pieces.show_moment(feed, t)
	sprites.show_moment(feed, t)
	if actors:
		actors.show_moment(feed, t)
	if world:
		world.look_at_view(camera.position, (feed.step + t) / 60.0)


# ---------------------------------------------------------------- scenery
## Building an area takes seconds, so it happens on a worker thread. Until it is ready can_show() is false. Areas stay
## in memory while the level runs: going back through a pipe costs nothing.
func _open_area() -> void:
	if world:
		remove_child(world)
		world = null
	pieces.hide_blocks = false
	if _area == "":
		_forget_worlds()
		return
	if _worlds.has(_area):
		_show_world(_area)
	else:
		_build(_area)


func _build(area: String) -> void:
	if _rom == null or _tasks.has(area):
		return
	RomStore.level_table("unt", 0)   # reads its table now, so the thread only looks things up
	var style := style_name
	_tasks[area] = WorkerThreadPool.add_task(func() -> void:
		var course := HdCourse.open(area, _rom.get_file, RomStore.level_table)
		var w: HdWorld = null
		if course:
			w = HdWorld.new()
			w.open(course, style)
		_built.call_deferred(area, w))


func _built(area: String, w: HdWorld) -> void:
	WorkerThreadPool.wait_for_task_completion(_tasks[area])
	_tasks.erase(area)
	if w == null:
		push_warning("Deluxe: no level file %s" % area)
	_worlds[area] = w
	if area == _area:
		_show_world(area)


func _show_world(area: String) -> void:
	world = _worlds[area]
	if world == null:
		return
	add_child(world)
	light.set_theme(world.look)
	pieces.hide_blocks = true


func _forget_worlds() -> void:
	for area: String in _worlds:
		if _worlds[area]:
			_worlds[area].queue_free()
	_worlds.clear()


func _exit_tree() -> void:
	for area: String in _tasks:
		WorkerThreadPool.wait_for_task_completion(_tasks[area])
	if world:
		remove_child(world)
		world = null
	_forget_worlds()
