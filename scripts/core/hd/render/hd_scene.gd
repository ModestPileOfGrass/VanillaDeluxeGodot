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
##   Both: 1 unit = 1 DS pixel, y up, play plane z = 0, no lights or environments of their own.
##   Characters: render_mode ambient_light_disabled plus render/shaders/hd_character_light.gdshaderinc, cast_shadow off (HdStage gives them one soft shadow), any light layer but the third.

static var builds_ahead := false # the other rooms of a level get ready while one plays. Off until its cost per picture is measured on a quiet PC
const ACTORS := "res://scripts/core/hd/wii/actors.gd"

static var early: HdScene       # warms up behind the menu, see begin_early
static var warmed := false      # everything was prepared once since the program started: that is enough

var feed := HdFeed.new()
var camera := HdCamera.new()
var light := HdLight.new()
var stage := HdStage.new()
var pieces := HdPieces.new()
var sprites := HdSprites.new()
var world: HdWorld
var liquids := HdLiquids.new()
var wipe := HdWipe.new()
var map := HdMap.new()
var panel := HdPanel.new()
var _on_map := false
var actors: Node3D
var house := preload("res://scripts/core/hd/wii/house_things.gd").new()   # blocks and cards in a Toad's house
var mushrooms := preload("res://scripts/core/hd/world/hd_mushroom_lifts.gd").new()   # mushrooms that move
var quality := HdLight.Quality.HIGH
var _rom: NdsRom
var _area := ""
var _worlds := {}               # area -> HdWorld, null = there is none
var _made := {}                 # area -> HdWorld that a thread has finished and _built has not taken yet
var _made_lock := Mutex.new()
var _hurry := {}                # area -> true: somebody waits for it
var _tasks := {}                # area -> number of the thread task that builds it
var style_name := ""            # see CoreOptions.deluxe_style
var _player := Vector4.ZERO
var _warm := 0                  # pictures since the preparation began, -1 = done
var _others := {}               # feed.others one step ago
var _samples: Node3D
var _scenery_warm_up: HdWarmUp


func _init() -> void:
	add_child(camera)
	add_child(light)
	add_child(stage)
	add_child(map)
	add_child(panel)
	light.air_changed.connect(func() -> void: light.give_air(camera))
	light.give_air(camera)
	map.visible = false
	map.sun.visible = false
	map.pieces._pictures = pieces._pictures     # one store: the core sends every picture only once
	stage.add_child(pieces)
	stage.add_child(liquids)
	pieces.hide_liquids = true
	pieces.wipe = wipe
	add_child(wipe)
	stage.add_child(sprites)
	stage.add_child(house)
	add_child(mushrooms)


func open(rom: PackedByteArray) -> void:
	_rom = NdsRom.new()
	if _rom.open(rom) != "":
		_rom = null
	elif not RomStore.is_ready():
		RomStore.load_rom_bytes(rom)   # the scenery takes the names of the tile sets from there
	# Without it, or while it has an error, the DS models and sprites are drawn.
	var script: GDScript = load(ACTORS) if ResourceLoader.exists(ACTORS) else null
	if script and script.can_instantiate():
		actors = script.new()
		stage.add_child(actors)
		actors.open(rom)
		if "small" in actors: add_child(actors.small.scenery)      # blocks and coins on their way stand beside the scenery


func start() -> void:
	set_quality(CoreOptions.deluxe_quality())   # before the first picture: everything is prepared for this quality only
	camera.make_current()


func _notification(what: int) -> void:
	if what == NOTIFICATION_VISIBILITY_CHANGED:
		light.show_finish(is_visible_in_tree())
		wipe.visible = is_visible_in_tree() and not _on_map


func set_quality(value: int) -> void:
	quality = value as HdLight.Quality
	HdTheme.low_detail = quality == HdLight.Quality.LOW
	light.set_quality(get_viewport(), quality)
	map.set_quality(quality)


## Another look for the scenery. The old one stays on the screen until the new one is built.
func set_style(value: String) -> void:
	if value == style_name:
		return
	style_name = value
	for area: String in _worlds.keys():
		if area != _area:
			if _worlds[area]:
				_worlds[area].queue_free()
			_worlds.erase(area)
	if _area != "":
		_build(_area)


## Behind the menu: the scene that the next game will use begins to warm up already. The menu covers it. Call it as often as you
## like, it does something only once. The game takes the scene with take_early, ready or not.
static func begin_early(host: Node, style: String) -> void:
	if early or warmed or DisplayServer.get_name() == "headless":
		return
	early = HdScene.new()
	early.set_style(style)
	early.set_meta("early", true)
	host.add_child(early)
	host.get_viewport().disable_3d = false
	early.start()


static func take_early(style: String) -> HdScene:
	var scene := early
	early = null
	if scene and not is_instance_valid(scene):
		return null
	if scene:
		scene.remove_meta("early")
		scene.get_parent().remove_child(scene)
		if scene.style_name != style:
			scene.set_style(style)
	return scene


func _process(_delta: float) -> void:
	if not has_meta("early"):
		set_process(false)
	elif not warm_up():
		set_process(false)
		visible = false                    # done: nothing is drawn behind the menu any more
		get_viewport().disable_3d = true


## The first 3D frame makes the graphics driver prepare shadows, lights and effects, which can take seconds, and every new shader
## stops the picture when it is drawn before the driver has it. So one small thing of every kind is made ready first, far away
## from the level, in small bites on the engine's threads. Until this returns false the caller shows the DS picture, and the
## game goes on. The first time ever it can take a minute on a small PC, later the driver remembers. Call once per frame.
func warm_up() -> bool:
	if _warm < 0:
		return false
	if _samples == null:
		_samples = Node3D.new()
		_samples.position = FAR_AWAY
		add_child(_samples)
		_warm_camera = HdCamera.new()
		_warm_camera.position = Vector3(0, 0, HdCamera.distance_for(192.0))
		_samples.add_child(_warm_camera)
		_draw_plain_things()
	if _plain_rest:                       # behind the camera until the threads have made them, then in view
		_plain_seen += 1
		if not _warm_camera.current: _warm_camera.make_current()
		if _plain_seen < 4 or not _plain_rest.is_there(): return true
		_plain_rest = null
		for thing: Node3D in _plain: thing.position -= HdWarmUp.BEHIND
		_plain.clear()
	_warm += 1
	# The level or the map may be built meanwhile. It must not be drawn yet, or everything would be made at once
	if not _warm_camera.current: _warm_camera.make_current()
	if _warm < 5: return true
	if _warm == 5:
		for shader: Shader in HdPieces.SHADERS + HdMap.Pieces.MAP_SHADERS: _add_sample(shader, HdPieces.sample_mesh(), shader in HdMap.Pieces.MAP_SHADERS)
		for shader: Shader in [HdSprites.SHADER, HdLiquids.SHADER, HdStage.SHADOW_SHADER]: _add_sample(shader, QuadMesh.new(), false)
		_warm_mark = _mark()
		if not warmed:
			_scenery_warm_up = HdWarmUp.start(style_name)
			_scenery_warm_up.finished.connect(func() -> void:
				_scenery_warm_up = null
				warmed = true)
			_samples.add_child(_scenery_warm_up)
	if _warm_mark:
		if _warm < 10 or not _warm_mark.is_there(): return true
		_warm_mark = null
	if not _waiting_samples.is_empty():          # they are ready: each is drawn once, one per picture
		var one: Node3D = _waiting_samples.pop_back()
		one.position = Vector3(_waiting_samples.size() * 3.0 - 15.0, 0, 0)
		_warm = 10
		return true
	if _scenery_warm_up != null or _warm < 14:
		return true
	_warm = -1
	_samples.queue_free()
	_samples = null
	_warm_camera = null
	(map.camera if _on_map else camera).make_current()
	return false


## The engine learns only from the first drawn things which picture formats, shadows and light it has to make shaders for. What was
## prepared before is made again then, while the picture waits. So first one plain thing of each sort is drawn.
func _draw_plain_things() -> void:
	var solid := StandardMaterial3D.new()
	var clear := StandardMaterial3D.new()
	clear.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	clear.albedo_color.a = 0.5
	for material: Material in [solid, clear]:
		var one := MeshInstance3D.new()
		one.mesh = BoxMesh.new()
		var many := MultiMeshInstance3D.new()
		many.multimesh = MultiMesh.new()
		many.multimesh.transform_format = MultiMesh.TRANSFORM_3D
		many.multimesh.use_colors = true
		many.multimesh.mesh = one.mesh
		many.multimesh.instance_count = 1
		for thing: GeometryInstance3D in [one, many]:
			thing.material_override = material
			thing.layers = HdLight.SCENERY | 1
			thing.position = Vector3(_samples.get_child_count() * 3.0, 0, 0) + HdWarmUp.BEHIND
			_samples.add_child(thing)
			_plain.append(thing)
	_plain_rest = _mark()
	_plain_seen = 0


const FAR_AWAY := Vector3(0, 400000, 0)
var _warm_camera: HdCamera
var _plain: Array[Node3D] = []       # see _draw_plain_things
var _plain_rest: GfxShaders.Rest
var _plain_seen := 0
var _warm_mark: GfxShaders.Rest
var _waiting_samples: Array[Node3D] = []

func _add_sample(shader: Shader, mesh: Mesh, shadow: bool) -> void:
	var m := MeshInstance3D.new()
	m.mesh = mesh
	m.material_override = ShaderMaterial.new()
	m.material_override.shader = shader
	m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON if shadow else GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	m.position = HdWarmUp.BEHIND
	_samples.add_child(m)
	_waiting_samples.append(m)


## Done when the engine's threads have finished everything that was there before.
static func _mark() -> GfxShaders.Rest: return GfxShaders.Rest.new()


## A new place is in the scene, but its shaders may still be in work. It is shown when they are ready.
var _settling: GfxShaders.Rest
var _settle_from := 0

func _settle() -> void:
	if _settling or DisplayServer.get_name() == "headless": return
	_settling = _mark()
	_settle_from = Engine.get_frames_drawn()


func _is_settled() -> bool:
	if _settling == null: return true
	if Engine.get_frames_drawn() < _settle_from + 4 or not _settling.is_there(): return false
	_settling = null
	return true


func warm_up_progress() -> float:
	return _scenery_warm_up.progress if _scenery_warm_up else 1.0


## False where Deluxe has nothing to show yet: outside of levels, or without scenery for this one.
func can_show() -> bool:
	return (feed.in_level() and world != null or _on_map) and _is_settled() and _far_is_there()


## The far scenery of a new place is finished pictures: they are taken before the place is shown, which needs 2 to 8 drawn pictures.
var _far_waits := 0
var _far_of: HdWorld

func _far_is_there() -> bool:
	if _on_map or world == _far_of or world == null: return true
	var all: Array = [world.background.tiles if world.background else null, world.get("tiles")].filter(func(x: Variant) -> bool: return x != null)
	if all.is_empty(): return true
	if feed.zoom < 0.2 or feed.last_zoom < 0.2: return true          # the game has no picture yet
	if _far_waits == 0: _far_waits = Engine.get_frames_drawn()
	camera.follow(feed, 1.0, get_viewport().get_visible_rect().size)
	world.look_at_view(camera.position, feed.time)
	if all.any(func(x: HdTiles) -> bool: return x.busy() > 0) and Engine.get_frames_drawn() < _far_waits + 90: return false
	_far_waits = 0
	_far_of = world
	return true


func camera_now() -> Camera3D: return map.camera if _on_map else camera


## Level or world map: each has its camera, light and air.
func _choose_place(on_map: bool) -> void:
	if on_map == _on_map:
		return
	_on_map = on_map
	map.visible = on_map
	map.sun.visible = on_map
	panel.visible = on_map and panel.shown
	stage.visible = not on_map
	mushrooms.visible = not on_map
	if actors and "small" in actors: actors.small.scenery.visible = not on_map
	light.sun.visible = not on_map
	light.show_finish(is_visible_in_tree())
	light._finish.visible = not on_map and light._finish.material != null and light.air == null and quality >= HdLight.Quality.MEDIUM
	if on_map: map.choose_air(light)
	light.lay_over(map.air if on_map else light.air)
	wipe.visible = not on_map and is_visible_in_tree()
	light._place.environment = map.environment if on_map else light.environment
	light._place.camera_attributes = null if on_map or not light._blur.dof_blur_far_enabled else light._blur
	if on_map: _settle()
	if _warm_camera == null: (map.camera if on_map else camera).make_current()


func step(core: RefCounted) -> void:
	feed.update(core)
	if feed.area_name != _area:
		_area = feed.area_name
		_open_area()
	_receive()
	var here := HdMap.on_map(feed)
	if here:
		map.step(feed)
		panel.update(feed, sprites)
	_choose_place(here and map.can_show)
	if here:
		return
	feed.changes = world.course.all_around(feed.tiles_unlike(world.course.cells, world.course.behaviour)) if world else {}
	if actors and "small" in actors:
		actors.small.world = world
		if world and not feed.changes.is_empty(): actors.small.tiles_change(feed.changes, world)
	if world and world.props: world.props.turned = feed.switches & 8 != 0
	if not feed.changes.is_empty():
		world.set_tiles(feed.changes)
	house.step(feed, world, sprites)                  # before the actors: a prize belongs on the front of its block
	pieces.hidden_objects = actors.step(feed) if actors else {}
	for id: int in mushrooms.step(feed, pieces._pictures, world): pieces.hidden_objects[id] = true
	pieces.update(feed)
	liquids.update(feed)
	sprites.hidden_objects = pieces.hidden_objects
	sprites.update(feed)
	_place_shadows()


## The core sends a picture only with the first lists that show it. Everybody who will ever need it gets it now, no matter which place
## is shown at the moment.
func _receive() -> void:
	var l := feed.lists
	if l.has("d3_tex_i"):
		pieces._take_pictures(l)
	sprites.receive(l)
	if actors:
		actors.receive(l)


func show_moment(t: float, window: Vector2) -> void:
	if _on_map:
		map.show_moment(feed, t)
		return
	camera.follow(feed, t, window)
	pieces.show_moment(feed, t)
	sprites.show_moment(feed, t)
	house.show_moment(feed, t)
	mushrooms.show_moment(feed, t)
	if actors:
		actors.show_moment(feed, t)
	liquids.show_moment(feed, t, camera.position)
	wipe.show_moment(feed, t, window)
	stage.line_up(camera.position)
	stage.show_moment(t, feed)
	if world:
		world.look_at_view(camera.position, lerpf(feed.last_time, feed.time, t))
		if world.background:
			world.background._sky.position.z = -camera.position.z * 20.0   # behind the farthest hills with this long lens


# ---------------------------------------------------------------- shadows on the ground
func _place_shadows() -> void:
	var now := PackedVector4Array()
	var last := PackedVector4Array()
	var owners := PackedInt64Array()
	if feed.has_level_lists:
		for i in feed.object_count():
			var flags := feed.object(i, HdFeed.Obj.FLAGS)
			if flags & HdFeed.ObjFlag.VISIBLE == 0 or flags & (HdFeed.ObjFlag.REACTIVE | HdFeed.ObjFlag.PLAYER) == 0:
				continue
			var half := clampf(feed.object(i, HdFeed.Obj.HALF_W), 5.0, 40.0)
			owners.append(feed.object(i, HdFeed.Obj.ID))
			for t in 2:
				var p := feed.object_place(i, float(t))
				if t == 1:
					now.append(Vector4(p.x, p.y, half, 1.0))
				else:
					last.append(Vector4(p.x, p.y, half, 1.0))
	else:
		var s: PackedInt32Array = feed.lists.get("state", PackedInt32Array())
		if s.size() > HdFeed.State.Y and s[s.size() - 1]:
			var p := Vector2(s[HdFeed.State.X], s[HdFeed.State.Y]) / 4096.0
			now.append(Vector4(p.x, p.y, 7.0, 1.0))
			last.append(now[0] if feed.cut else _player)
			_player = now[0]
			owners.append(feed.own)
		for id: int in feed.others:   # online: the partner and whatever else is a 3D model
			if feed.has_model(id):
				var here: Vector3 = feed.others[id]
				var before: Vector3 = _others.get(id, here)
				now.append(Vector4(here.x, here.y, 7.0, 1.0))
				last.append(Vector4(before.x, before.y, 7.0, 1.0) if before.distance_to(here) < HdFeed.JUMP else now[now.size() - 1])
				owners.append(id)
		_others = feed.others.duplicate()
		var boxes := sprites.boxes(false)
		var before := sprites.boxes(true)
		for i in mini(boxes.size(), before.size()):
			now.append(Vector4(boxes[i].get_center().x, boxes[i].position.y, boxes[i].size.x * 0.4, 1.0))
			last.append(Vector4(before[i].get_center().x, before[i].position.y, before[i].size.x * 0.4, 1.0))
		if actors and actors.has_method("shadow_spots"):   # figures that stand in for sprites
			var more: Array = actors.shadow_spots()
			now.append_array(more[0])
			last.append_array(more[1])
	stage.set_shadows(now, last, ground_below, owners)


## Height (y up) of the ground below this place, NAN when there is none near.
func ground_below(x: float, y: float) -> float:
	if world == null:
		return NAN
	var column := floori(x / 16.0)
	var row := floori((-y - 4.0) / 16.0)
	for r in range(row, row + 5):
		var cell := Vector2i(column, r)
		var value: int = world.course.behaviour.get(world.course.cells.get(cell, 0), 0)
		if value == 0:
			continue
		var top := r * 16.0
		if value & 0x200000:   # a slope: height at the left and at the right border
			var s: Array = HdGround.SLOPES.get(value & 0xff, HdGround.FULL)
			top += lerpf(s[0], s[1], x / 16.0 - column)
		if top >= -y - 5.0:
			return -top
	return NAN


# ---------------------------------------------------------------- scenery
## Building an area takes seconds, so it happens on a worker thread. Until it is ready can_show() is false. Areas stay
## in memory while the level runs: going back through a pipe costs nothing.
func _open_area() -> void:
	HdTheme.low_detail = quality == HdLight.Quality.LOW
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


func _build(area: String, patient := false) -> void:
	if _rom == null:
		return
	if _tasks.has(area):
		_hurry[area] = true   # _built looks at the style again when this one is ready
		return
	_hurry[area] = not patient
	var hurry := _hurry
	RomStore.level_table("unt", 0)   # reads its table now, so the thread only looks things up
	var style := style_name
	var ring := feed.ring
	_tasks[area] = WorkerThreadPool.add_task(func() -> void:
		if patient: HdMesh.set_patient([hurry, area])
		var course := HdCourse.open(area, _rom.get_file, RomStore.level_table)
		var w: HdWorld = null
		if course:
			if ring > 0: course.make_ring(ring)
			w = StyleWorld.make(style.get_slice(",", 0).strip_edges())   # some looks have a builder of their own
			w.open(course, style)
		_made_lock.lock()
		_made[area] = w
		_made_lock.unlock()
		if patient: HdMesh.set_patient()
		_built.call_deferred(area, w, style))


func _built(area: String, w: HdWorld, style: String) -> void:
	WorkerThreadPool.wait_for_task_completion(_tasks[area])
	_tasks.erase(area)
	_made_lock.lock()
	_made.erase(area)
	_made_lock.unlock()
	if w == null:
		push_warning("Deluxe: no level file %s" % area)
	if area != _area and not _same_level(area, _area):   # built ahead for a level that is over
		if w:
			w.free()
		_build_ahead()
		return
	if style != style_name:   # changed again in the meantime
		if w:
			w.free()
		_build(area)
		return
	var old: HdWorld = _worlds.get(area)
	_worlds[area] = w
	if area == _area:
		_show_world(area)
	if old:
		old.queue_free()
	_build_ahead()


func _show_world(area: String) -> void:
	if world and world.get_parent() == self:
		remove_child(world)
	world = _worlds[area]
	if world == null:
		return
	for other: String in _worlds.keys():   # another level gives its memory back
		if not _same_level(other, area) and not _tasks.has(other):
			if _worlds[other]:
				_worlds[other].queue_free()
			_worlds.erase(other)
	add_child(world)
	_settle()
	_light_as_scenery(world)
	for holder: Node in [world, world.ground, world.things, world.props]:   # and all that is built again later
		if holder and not holder.child_entered_tree.is_connected(_light_as_scenery):
			holder.child_entered_tree.connect(_light_as_scenery)
	light.set_theme(world.look, world as StyleWorld)
	if world.background: world.background.keep(world as StyleWorld)
	pieces.hide_blocks = true
	_build_ahead()


## Scenery and characters have lights of their own.
static func _light_as_scenery(node: Node) -> void:
	if node is VisualInstance3D:
		node.layers = HdLight.SCENERY
	for n: VisualInstance3D in node.find_children("*", "VisualInstance3D", true, false):
		n.layers = HdLight.SCENERY


static func _same_level(a: String, b: String) -> bool:
	return a != "" and a.get_slice("_", 0) == b.get_slice("_", 0)


## The other places of this level (behind pipes and doors), one after the other, so that nobody has to wait for them.
func _build_ahead() -> void:
	if not builds_ahead or _rom == null or _area == "" or not _tasks.is_empty() or not _worlds.has(_area):
		return
	for i in range(1, 6):
		var next := "%s_%d" % [_area.get_slice("_", 0), i]
		if not _worlds.has(next) and _rom.has_file("/course/%s.bin" % next):
			_build(next, true)
			return


func _forget_worlds() -> void:
	for area: String in _worlds:
		if _worlds[area]:
			_worlds[area].queue_free()
	_worlds.clear()


func _exit_tree() -> void:
	_warm_mark = null
	_plain_rest = null
	_settling = null
	for area: String in _tasks: _hurry[area] = true
	for area: String in _tasks:
		UiWork.finish(_tasks[area])        # a plain wait would block for ever: the thread needs this one to make its meshes
	_tasks.clear()
	for w: HdWorld in _made.values():      # finished, but _built will not come any more
		if w: w.free()
	_made.clear()
	if world:
		remove_child(world)
		world = null
	_forget_worlds()
