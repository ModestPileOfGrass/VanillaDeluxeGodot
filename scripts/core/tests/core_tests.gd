extends Node
## Automatic tests of scripts/core. No window, no real devices, no ROM:
##   VD_NO_USB=1 VD_MUTE=1 <engine> --headless --path . res://scripts/core/tests/core_tests.tscn
## With core/ext/build.py done, the native part is tested too (with the test picture core).
## Exit code 0 = everything passed.

var checks := 0
var failures := 0


class FakeEngine extends RefCounted:
	var list: Array[int] = []
	var names := {}
	var ids := {}          # index -> [vendor, product]
	var guids := {}
	var keys := {}
	var buttons := {}      # Vector2i(index, button)
	var axes := {}         # Vector2i(index, axis) -> value
	var rumbled := []
	var unknown := {}      # index -> true: no button table
	func pads() -> Array[int]: return list
	func pad_name(i: int) -> String: return names.get(i, "Pad")
	func pad_guid(i: int) -> String: return guids.get(i, "guid%d" % i)
	func pad_info(i: int) -> Dictionary: return {"vendor_id": ids[i][0], "product_id": ids[i][1]} if ids.has(i) else {}
	func pad_known(i: int) -> bool: return not unknown.has(i)
	func key(code: int) -> bool: return keys.has(code)
	func button(i: int, n: int) -> bool: return buttons.has(Vector2i(i, n))
	func axis(i: int, n: int) -> float: return axes.get(Vector2i(i, n), 0.0)
	func rumble(i: int, strength: float, _seconds: float) -> void: rumbled.append([i, strength])


class FakeAdapter extends RefCounted:
	var on := false
	var state := "connected"
	var ports := PackedInt32Array()
	var motors := {}
	func _init() -> void: ports.resize(32)
	func is_test_adapter() -> void: pass
	func set_enabled(value: bool) -> bool:
		on = value
		return true
	func get_status() -> Dictionary: return {"state": state if on else "off", "reports_per_second": 125}
	func get_pads() -> PackedInt32Array: return ports
	func rumble(port: int, value: bool) -> void: motors[port] = value
	func recalibrate(_port: int) -> void: pass
	func plug(port: int, values: Array) -> void:
		for i in 8:
			ports[port * 8 + i] = values[i] if i < values.size() else 0


func check(ok: bool, what: String) -> void:
	checks += 1
	if not ok:
		failures += 1
		printerr("FAIL ", what)


func _ready() -> void:
	var folder := "user://core_tests_%d" % OS.get_process_id()
	CoreOptions.settings_file = folder + "/options.cfg"
	CoreProfile.folder = folder + "/controls"
	CorePlayer.save_file = folder + "/save.bin"
	test_clock()
	test_blocks_under_run_ahead()
	test_corrections()
	test_view()
	test_options()
	test_profile()
	test_device()
	test_input()
	test_capture()
	test_nav()
	await _frames(2)   # the menu actions it sent must not reach the next test
	test_audio_amount()
	await test_controls_screen()
	if CoreNative.available():
		await test_native()
	else:
		print("native part not tested: ", CoreNative.why())
	_delete(folder)
	print("core tests: %d checks, %d failed" % [checks, failures])
	get_tree().quit(0 if failures == 0 else 1)


func _delete(folder: String) -> void:
	for d in DirAccess.get_directories_at(folder):
		_delete(folder.path_join(d))
	for f in DirAccess.get_files_at(folder):
		DirAccess.remove_absolute(folder.path_join(f))
	DirAccess.remove_absolute(folder)


# ---------------------------------------------------------------- Deluxe scenery
class TileCore extends RefCounted:
	var tiles := {}      # cell -> number, what the game has in the step it shows now
	func get_lists() -> Dictionary:
		var list := PackedInt32Array([2, -1, 8, 6])
		for y in range(-1, 5):
			for x in range(2, 10):
				list.append(tiles.get(Vector2i(x, y), 0))
		var info := PackedInt32Array()
		info.resize(17)
		info[1] = HdFeed.Flag.LEVEL
		info[2] = HdFeed.LEVEL
		info[4] = 1   # A01_1
		var camera := PackedFloat64Array()
		camera.resize(14)
		camera[4] = 1.0
		camera[5] = 1.0
		return {"w_info": info, "w_camera": camera, "level_tiles": list}


class TileWorld extends HdWorld:
	func set_tiles(changes: Dictionary) -> void:
		for c: Vector2i in changes:
			if changes[c]:
				course.cells[c] = changes[c]
			else:
				course.cells.erase(c)
	func look_at_view(_camera: Vector3, _time: float) -> void: pass


## Run-ahead shows a step again with other content, or leaves steps out. The scenery must always end up with the blocks the
## game has now. truth: what the final steps do. Shown in between: wrong previews and gaps.
func test_blocks_under_run_ahead() -> void:
	var scene := HdScene.new()
	var core := TileCore.new()
	scene.world = TileWorld.new()
	scene.world.course = HdCourse.new()
	scene._area = "A01_1"
	core.tiles = {Vector2i(3, 0): 20, Vector2i(4, 0): 21, Vector2i(9, 4): 7}
	scene.world.course.cells = core.tiles.duplicate()
	scene.step(core)
	check(scene.feed.changes.is_empty(), "the level file and the game agree: nothing to do")
	scene.world.course.behaviour = {901: 0x10000, 902: 0x10000}
	core.tiles[Vector2i(5, 3)] = 901
	core.tiles[Vector2i(6, 3)] = HdFeed.EMPTY
	scene.step(core)
	check(scene.feed.changes == {Vector2i(5, 3): 901}, "an empty cell is no change")
	core.tiles[Vector2i(5, 3)] = 902
	scene.step(core)
	check(scene.feed.changes.is_empty(), "another picture of the same ground is no change")
	core.tiles.erase(Vector2i(5, 3))
	core.tiles.erase(Vector2i(6, 3))
	# A preview hits a block, the corrected step does not.
	core.tiles[Vector2i(3, 0)] = 99
	scene.step(core)
	check(scene.world.course.cells[Vector2i(3, 0)] == 99, "a preview is shown at once")
	core.tiles[Vector2i(3, 0)] = 20
	scene.step(core)
	check(scene.world.course.cells[Vector2i(3, 0)] == 20, "a wrong preview is taken back")
	# Many steps with random hits. Every third one is not shown, every fourth one is shown wrong first.
	var random := RandomNumberGenerator.new()
	random.seed = 3
	for n in 400:
		var cell := Vector2i(random.randi_range(2, 9), random.randi_range(-1, 4))
		if random.randf() < 0.5:
			core.tiles.erase(cell)
		else:
			core.tiles[cell] = random.randi_range(2, 900)
		if n % 3 == 0:
			continue
		if n % 4 == 0:
			var right := core.tiles.duplicate()
			core.tiles[Vector2i(random.randi_range(2, 9), 1)] = 555
			core.tiles.erase(Vector2i(random.randi_range(2, 9), 2))
			scene.step(core)
			core.tiles = right
		scene.step(core)
		check(scene.world.course.cells == core.tiles, "blocks after step %d" % n)
	scene.world.free()
	scene.world = null
	scene.free()


func _placed(place: Vector3, move: Vector3, own := false, held := false) -> CoreRunAhead.Placed:
	var p := CoreRunAhead.Placed.new()
	p.place = place
	p.move = move
	p.own = own
	p.held = held
	return p


## One small triangle of an object, in the form of the lists of the core.
func _piece_lists(ids: Array) -> Dictionary:
	var batch := PackedInt32Array()
	for id: int in ids:
		var row := PackedInt32Array()
		row.resize(HdFeed.Batch.SIZE)
		row[HdFeed.Batch.VERTICES] = 3
		row[HdFeed.Batch.INDICES] = 3
		row[HdFeed.Batch.TEXTURE] = -1
		row[HdFeed.Batch.OBJECT] = id
		batch.append_array(row)
	var place := PackedByteArray()
	place.resize(48)
	var look := PackedByteArray()
	look.resize(72)
	var floats := PackedFloat32Array()
	floats.resize(ids.size() * 8)
	return {"d3_batch": batch, "d3_batch_f": floats, "d3_place": place, "d3_look": look, "d3_index": PackedByteArray([0, 0, 1, 0, 2, 0]),
		"d3_tex_i": PackedInt32Array(), "d3_tex": PackedInt64Array(), "d3_pixels": PackedByteArray()}


func _moved(pieces: HdPieces, id: int) -> Vector4:
	var node: MeshInstance3D = pieces.objects[id].node      # the node carries a part of it, see HdPieces._measure
	return node.get_instance_shader_parameter("now_place") + Vector4(node.position.x, node.position.y, node.position.z, 0.0)


## Corrections of run-ahead and online play: who is moved, by how much, and what stays while it is not certain.
func test_corrections() -> void:
	const OWN := 5
	const FRIEND := 9
	const ENEMY := 12
	var feed := HdFeed.new()
	feed.set_corrections({OWN: Vector3(2, 0, 0), FRIEND: Vector3(50, 0, 0)}, {OWN: _placed(Vector3(100, -80, 0), Vector3(7, 7, 0), true),
		FRIEND: _placed(Vector3(190, -90, 0), Vector3(-30, 4, 9)), ENEMY: _placed(Vector3(300, -50, 0), Vector3(-6, 0, 0))})
	check(feed.own == OWN, "the own character is known")
	check(feed.moves[OWN] == Vector3(2, 0, 0), "the own character follows steer only")
	check(feed.moves[FRIEND] == Vector3(-30, 4, 0), "the partner follows the view, not steer")
	check(feed.others[FRIEND] == Vector3(220, -94, 0), "where the newest step has the partner")
	check(feed.move_of(0, Rect2(298, -60, 16, 16)) == Vector3(-6, 0, 0), "a picture without a number belongs to the enemy there")
	check(feed.move_of(0, Rect2(400, -60, 16, 16)) == Vector3.ZERO, "and none to something else")
	check(feed.move_of(77, Rect2(298, -60, 16, 16)) == Vector3.ZERO, "a known number is not guessed")
	var pieces := HdPieces.new()
	feed.lists = _piece_lists([OWN, 0, FRIEND, FRIEND, ENEMY])
	pieces.update(feed)
	check(pieces.objects.size() == 3 and pieces.pieces == 5, "a mesh of its own for every object")
	pieces.show_moment(feed, 0.5)
	var base := feed.piece_offset(false)
	check(is_equal_approx(_moved(pieces, FRIEND).x, base.x - 30.0) and is_equal_approx(_moved(pieces, FRIEND).w, 0.5), "the partner's model is moved")
	check(is_equal_approx(_moved(pieces, OWN).x, base.x + 2.0), "the own model is steered")
	check(is_equal_approx((pieces.get_instance_shader_parameter("now_place") as Vector4).x, base.x), "everything else stays")
	# The partner is missing in the newest guess, but that is not certain.
	feed.lists = _piece_lists([OWN, ENEMY])
	feed.set_corrections({}, {OWN: _placed(Vector3(100, -80, 0), Vector3.ZERO, true), FRIEND: _placed(Vector3(200, -94, 0), Vector3.ZERO, false, true)})
	pieces.update(feed)
	check(pieces.objects.has(FRIEND) and pieces.objects[FRIEND].node.visible, "a held partner stays")
	pieces.show_moment(feed, 0.25)
	check(is_equal_approx(_moved(pieces, FRIEND).x, base.x - 20.0) and _moved(pieces, FRIEND).w == 1.0, "and stands still at its place")
	feed.set_corrections({}, {})
	pieces.update(feed)
	check(not pieces.objects.has(FRIEND) and pieces.objects.size() == 2, "gone for sure: not drawn any more")
	pieces.free()


# ---------------------------------------------------------------- timing
## Runs the clock for some seconds with drawn frames of the given length (plus noise) and returns the step counts.
func _run_clock(clock: CoreStepClock, seconds: float, frame_usec: float, noise := 0.0) -> Dictionary:
	var random := RandomNumberGenerator.new()
	random.seed = 7
	var t := 0.0
	var out := {"steps": 0, "most": 0, "frames": 0, "zero": 0}
	clock.advance(0)
	while t < seconds * 1000000.0:
		t += frame_usec
		var n := clock.advance(int(t + random.randf_range(-noise, noise)))
		out.steps += n
		out.most = maxi(out.most, n)
		out.frames += 1
		out.zero += 1 if n == 0 else 0
		check(clock.alpha >= 0.0 and clock.alpha <= 1.0, "alpha in range")
	return out


func test_clock() -> void:
	for fps: float in [30.0, 60.0, 75.0, 144.0, 1000.0]:
		var r := _run_clock(CoreStepClock.new(), 10.0, 1000000.0 / fps, 300.0)
		check(absi(r.steps - 600) <= 1, "600 steps in 10 s at %d fps, got %d" % [fps, r.steps])
		check(r.most <= (3 if fps < 60.0 else 2), "no bursts at %d fps" % fps)
	# A long stall: only a few steps, then normal speed again.
	var clock := CoreStepClock.new()
	clock.advance(0)
	check(clock.advance(5000000) == CoreStepClock.MAX_STEPS, "stall limited")
	check(clock.dropped > 290, "lost time forgotten")
	check(clock.advance(5016667) == 1, "normal after the stall")
	# A PC that is too slow for 60 steps never falls further and further behind.
	clock = CoreStepClock.new()
	var slow := _run_clock(clock, 10.0, 100000.0)
	check(slow.most == CoreStepClock.MAX_STEPS and slow.steps <= 301, "slow PC runs slower instead of piling up work")
	# Following the monitor: exactly one step per frame although the rates differ a little and frames are uneven.
	for rate: float in [59.94, 60.0, 60.3]:
		clock = CoreStepClock.new()
		clock.follow_monitor(rate)
		var r := _run_clock(clock, 60.0, 1000000.0 / rate, 2500.0)
		check(clock.is_following_monitor() and r.steps == r.frames and r.most == 1, "one step per frame at %.2f Hz" % rate)
	clock = CoreStepClock.new()
	clock.follow_monitor(119.88)
	var fast := _run_clock(clock, 10.0, 1000000.0 / 119.88, 1500.0)
	check(fast.most == 1 and absi(fast.steps * 2 - fast.frames) <= 1, "every second frame at 120 Hz")
	clock.follow_monitor(144.0)
	check(not clock.is_following_monitor(), "144 Hz uses the clock")
	# V-Sync turned off in the driver: 1000 frames per second must not become 1000 steps per second.
	clock = CoreStepClock.new()
	clock.follow_monitor(60.0)
	var wrong := _run_clock(clock, 10.0, 1000.0)
	check(not clock.is_following_monitor() and absi(wrong.steps - 600) <= 8, "falls back when V-Sync is not real, %d steps" % wrong.steps)
	# One dropped monitor frame gives two steps, not a slower game.
	clock = CoreStepClock.new()
	clock.follow_monitor(60.0)
	clock.advance(0)
	check(clock.advance(33333) == 2 and clock.is_following_monitor(), "dropped frame is made up")


# ---------------------------------------------------------------- picture and stylus
func test_view() -> void:
	check([Vector2(1920, 1080), Vector2(1280, 800), Vector2(1024, 768), Vector2(3440, 1440), Vector2.ZERO].map(CoreView.width_for) == [342, 308, 256, 342, 256], "widths of the Classic picture")
	var one := CoreView.rects_for(Vector2(1920, 1080), CoreOptions.Layout.MAIN, [0], true)
	check(one == {0: Rect2(320, 60, 1280, 960)}, "one screen at 5x, %s" % one)
	var full := CoreView.rects_for(Vector2(1920, 1080), CoreOptions.Layout.MAIN, [0], false)
	check(full[0].size == Vector2(1440, 1080), "one screen fills the height")
	var small := CoreView.rects_for(Vector2(128, 96), CoreOptions.Layout.MAIN, [0], true)
	check(small[0].size == Vector2(128, 96), "smaller than a DS screen still fits")
	var both := CoreView.rects_for(Vector2(600, 800), CoreOptions.Layout.BOTH_VERTICAL, [0, 1], true)
	check(both[0].size == Vector2(512, 384) and both[1].position == both[0].position + Vector2(0, 400), "two screens stacked")
	var side := CoreView.rects_for(Vector2(1040, 400), CoreOptions.Layout.BOTH_SIDE, [0, 1], true)
	check(side[1].position == side[0].position + Vector2(528, 0) and side[1].size == Vector2(512, 384), "two screens side by side")
	var r := Rect2(100, 50, 512, 384)
	check(CoreView.touch_point(r, Vector2(100, 50), false) == Vector2i(0, 0), "stylus corner")
	check(CoreView.touch_point(r, Vector2(611, 433), false) == Vector2i(255, 191), "stylus other corner")
	check(CoreView.touch_point(r, Vector2(99, 60), false).x < 0, "press outside ignored")
	check(CoreView.touch_point(r, Vector2(9999, -5), true) == Vector2i(255, 0), "drag outside stays at the edge")
	check(CoreView.touch_point(Rect2(), Vector2(5, 5), true).x < 0, "bottom screen hidden")

	var view := CoreView.new()
	view.size = Vector2(256, 400)
	view.layout = CoreOptions.Layout.BOTH_VERTICAL
	check(view.take_touch().x < 0, "no stylus at first")
	_click(view, Vector2(10, 220), true)
	_click(view, Vector2(10, 220), false)
	check(view.take_touch() == Vector2i(10, 16), "a very short click counts for one step")
	check(view.take_touch().x < 0, "and only for one")
	view.layout = CoreOptions.Layout.MAIN
	view.top_is_main = false
	check(view.screens_shown() == [1], "one screen follows the main engine")
	view.other_screen = true
	check(view.screens_shown() == [0], "other screen")
	view.free()

	var a := [{"id": 1, "pos": Vector2(0, 0)}, {"id": 2, "pos": Vector2(0, 0)}]
	var b := [{"id": 1, "pos": Vector2(10, 4)}, {"id": 2, "pos": Vector2(100, 0), "cut": true}, {"id": 3, "pos": Vector2(7, 7)}]
	var mid := CoreView.blend_items(a, b, 0.5)
	check(mid[0].pos == Vector2(5, 2) and mid[1].pos == Vector2(100, 0) and mid[2].pos == Vector2(7, 7), "blending")
	check(b[0].pos == Vector2(10, 4), "blending does not change the step data")


func _click(view: CoreView, at: Vector2, down: bool) -> void:
	var e := InputEventMouseButton.new()
	e.button_index = MOUSE_BUTTON_LEFT
	e.pressed = down
	e.position = at
	view._gui_input(e)


# ---------------------------------------------------------------- options and profiles
func test_options() -> void:
	CoreOptions.read_file()
	check(CoreOptions.vsync() and CoreOptions.layout() == CoreOptions.Layout.MAIN, "defaults")
	var seen := []
	var note := func(key: String) -> void: seen.append(key)
	CoreOptions.changed().connect(note)
	CoreOptions.set_vsync(false)
	CoreOptions.set_vsync(false)
	CoreOptions.set_fps_mode(CoreOptions.Fps.CAP)
	CoreOptions.set_fps_cap(5)
	CoreOptions.set_layout(99)
	CoreOptions.changed().disconnect(note)
	check(seen == ["vsync", "fps_mode", "fps_cap", "layout"], "one signal per change, %s" % [seen])
	check(CoreOptions.fps_cap() == CoreOptions.FPS_MIN, "limit is at least 60")
	check(FileAccess.file_exists(CoreOptions.settings_file) and CoreOptions.settings_file.contains("core_tests"), "tests never write the player's options")
	CoreOptions.read_file()
	check(not CoreOptions.vsync() and CoreOptions.layout() == CoreOptions.Layout.BOTTOM, "options are read back")
	for screen: Array in [[Vector2i(1920, 1080), 60], [Vector2i(1366, 768), 80], [Vector2i(1024, 600), 100], [Vector2i(3840, 2160), GfxFit.LEAST]]:
		check(GfxFit.values_for(RenderingDevice.DEVICE_TYPE_INTEGRATED_GPU, "forward_plus", 8 << 30, screen[0]) == {"deluxe_quality": 0, "deluxe_share": screen[1]},
			"built-in graphics start with Low, in a size that fits the screen %s" % screen[0])
	check(GfxStart.is_small(RenderingDevice.DEVICE_TYPE_INTEGRATED_GPU) and not GfxStart.is_small(RenderingDevice.DEVICE_TYPE_DISCRETE_GPU), "only built-in graphics get the small way to draw")
	var fit := GfxFit.new()
	CoreOptions.reset()
	check(fit._easier(20.0) == "Deluxe Quality is now Medium, for a smooth picture." and CoreOptions.deluxe_quality() == 1, "a little too slow: one quality less")
	CoreOptions.reset()
	CoreOptions.set_graphics(CoreOptions.Graphics.DELUXE)
	check(CoreOptions.fits_itself(), "switching to Deluxe does not stop the automatic settings")
	fit._easier(40.0)
	check(CoreOptions.deluxe_quality() == 0 and CoreOptions.deluxe_share() == 100, "far too slow: Low at once")
	fit._easier(30.0)
	check(CoreOptions.deluxe_share() == 60 and CoreOptions.graphics() == CoreOptions.Graphics.DELUXE, "then the size that fits, in one go: %d" % CoreOptions.deluxe_share())
	fit._easier(60.0)
	check(CoreOptions.deluxe_share() == GfxFit.LEAST, "never smaller than that")
	fit._easier(60.0)
	check(CoreOptions.graphics() == CoreOptions.Graphics.CLASSIC and not CoreOptions.fits_itself(), "nothing helps: Classic, and who switches back is left alone")
	CoreOptions.reset()
	check(GfxFit.values_for(RenderingDevice.DEVICE_TYPE_DISCRETE_GPU, "forward_plus", 16 << 30) == {}, "a real card starts with High")
	for old: Array in [[RenderingDevice.DEVICE_TYPE_OTHER, "gl_compatibility", 16], [RenderingDevice.DEVICE_TYPE_CPU, "forward_plus", 16], [RenderingDevice.DEVICE_TYPE_DISCRETE_GPU, "forward_plus", 4]]:
		check(GfxFit.values_for(old[0], old[1], old[2] << 30).get("graphics") == CoreOptions.Graphics.CLASSIC, "no Vulkan, no card or little memory: Classic")
	check(CoreOptions.graphics() == CoreOptions.Graphics.CLASSIC, "a new player starts with Classic")
	CoreOptions.set_graphics(CoreOptions.Graphics.DELUXE)
	CoreOptions.read_file()
	check(CoreOptions.graphics() == CoreOptions.Graphics.DELUXE, "Deluxe stays after a restart when a new player chose it")
	var old_file := ConfigFile.new()
	old_file.set_value("core", "graphics", 1)
	old_file.save(CoreOptions.settings_file)
	CoreOptions.read_file()
	check(CoreOptions.graphics() == CoreOptions.Graphics.CLASSIC, "options of an older version: Classic, once")
	CoreOptions.set_graphics(CoreOptions.Graphics.DELUXE)
	CoreOptions.read_file()
	check(CoreOptions.graphics() == CoreOptions.Graphics.DELUXE, "and only once")
	CoreOptions.reset()
	CoreOptions.fit({"deluxe_quality": 1, "deluxe_share": 75})
	check(CoreOptions.fits_itself() and CoreOptions.deluxe_quality() == 1 and CoreOptions.deluxe_share() == 75, "made easier, may go on")
	CoreOptions.set_deluxe_quality(3)
	CoreOptions.read_file()
	check(not CoreOptions.fits_itself() and CoreOptions.deluxe_quality() == 3 and CoreOptions.deluxe_share() == 100, "the player's own choice stays, also after a restart")
	check(CoreOptions.max_fps_for(CoreOptions.Fps.UNLIMITED, 240, 144.0) == 0, "unlimited")
	check(CoreOptions.max_fps_for(CoreOptions.Fps.MONITOR, 240, 143.98) == 144, "monitor")
	check(CoreOptions.max_fps_for(CoreOptions.Fps.CAP, 240, 144.0) == 240, "limit")
	CoreOptions.reset()


func test_profile() -> void:
	for kind: String in [CoreNames.KEYBOARD, CoreNames.ADAPTER, CoreNames.GC_PAD, CoreNames.XBOX, CoreNames.PLAYSTATION, CoreNames.SWITCH, CoreNames.GENERIC]:
		var used := {}
		var start := CoreNames.default_bindings(kind)
		for action in CoreNames.ACTIONS:
			check(start.has(action) and start[action].size() == 2, "%s has two slots for %s" % [kind, action])
			for code: String in start[action]:
				if code != "":
					check(CoreNames.is_code(kind, code) and not used.has(code), "%s default %s for %s" % [kind, code, action])
					check(CoreNames.code_name(kind, code) != "", "name of %s on %s" % [code, kind])
					used[code] = true
	var p := CoreProfile.open("xbox_test", CoreNames.XBOX)
	check(p.bind("a", 1, "b15") == "", "bind a free button")
	check(p.bind("b", 1, "b1") == "a" and p.binding("a", 0) == "", "a button moves to its new action")
	check(p.bind("a", 0, "k32") == "" and p.binding("a", 0) == "", "a key does not fit on a pad")
	p.deadzone = 0.5
	p.rumble = false
	check(p.save(), "save")
	var q := CoreProfile.open("xbox_test", CoreNames.XBOX)
	check(q.bindings == p.bindings and q.deadzone == 0.5 and not q.rumble, "profile is read back")
	check(CoreProfile.open("xbox_test", CoreNames.SWITCH).binding("a", 1) == "", "not used for another kind of device")
	q.reset()
	check(q.binding("a", 0) == "b1" and q.rumble and q.deadzone == CoreProfile.DEADZONE, "reset")
	check(not CoreProfile.open("../../bad:name", CoreNames.XBOX).path().trim_prefix(CoreProfile.folder + "/").contains("/"), "safe file name")
	FileAccess.open(p.path(), FileAccess.WRITE).store_string("{ broken")
	check(CoreProfile.open("xbox_test", CoreNames.XBOX).binding("a", 0) == "b1", "broken file gives the defaults")
	FileAccess.open(p.path(), FileAccess.WRITE).store_string(JSON.stringify({"kind": "xbox", "deadzone": 77, "bindings": {"a": ["zz", 5], "b": "x", "y": ["b9"]}}))
	q = CoreProfile.open("xbox_test", CoreNames.XBOX)
	check(q.binding("a", 0) == "b1" and q.binding("b", 0) == "b0" and q.binding("y", 0) == "b9" and q.deadzone == CoreProfile.DEADZONE_MAX,
		"wrong values are ignored")


# ---------------------------------------------------------------- devices
func _device(kind: String, engine: FakeEngine, index := 0) -> CoreDevice:
	var d := CoreDevice.new()
	d.kind = kind
	d.index = index
	d.source = engine
	d.profile = CoreProfile.open("device_test_" + kind, kind)
	return d


func _bits(actions: Array) -> int:
	var bits := 0
	for a: String in actions:
		bits |= 1 << CoreNames.ACTIONS.find(a)
	return bits


func test_device() -> void:
	# Bit order against hw.h: PADB_A 1, B 2, SELECT 4, START 8, RIGHT 0x10, LEFT 0x20, UP 0x40, DOWN 0x80, R 0x100, L 0x200, X 0x400, Y 0x800.
	for pair: Array in [["a", 1], ["b", 2], ["select", 4], ["start", 8], ["right", 0x10], ["left", 0x20], ["up", 0x40], ["down", 0x80], ["r", 0x100],
			["l", 0x200], ["x", 0x400], ["y", 0x800]]:
		check(_bits([pair[0]]) == pair[1], "bit of %s" % pair[0])
	var engine := FakeEngine.new()
	var pad := _device(CoreNames.XBOX, engine)
	var directions := [["right"], ["right", "down"], ["down"], ["down", "left"], ["left"], ["left", "up"], ["up"], ["up", "right"]]
	for i in 32:
		var v := Vector2.from_angle(TAU * (i + 0.5) / 32.0) * 0.9
		engine.axes = {Vector2i(0, 0): v.x, Vector2i(0, 1): v.y}
		var want: Array = directions[roundi((i + 0.5) / 4.0) % 8]
		check(pad.read_actions() == _bits(want), "stick direction %d is %s" % [i, want])
	engine.axes = {Vector2i(0, 0): 0.3, Vector2i(0, 1): 0.1}
	check(pad.read_actions() == 0, "inside the deadzone")
	engine.axes = {Vector2i(0, 4): 0.5, Vector2i(0, 5): 0.1}
	engine.buttons = {Vector2i(0, 1): true}
	check(pad.read_actions() == _bits(["l", "a"]), "trigger and button")

	var gc := _device(CoreNames.ADAPTER, engine)
	gc.raw = PackedInt32Array([1, 1 << 0 | 1 << 7, 100, 0, 0, 0, 0, 200])
	check(gc.read_actions() == _bits(["a", "up", "right", "r"]), "GameCube buttons")
	gc.raw = PackedInt32Array([1, 0, 0, -90, 0, 0, 0, 0])
	check(gc.read_actions() == _bits(["down"]), "GameCube stick down")
	gc.raw = PackedInt32Array()
	check(gc.read_actions() == 0, "no report yet")


func test_input() -> void:
	var engine := FakeEngine.new()
	var adapter := FakeAdapter.new()
	var input := CoreInput.new()
	var changes := []
	input.devices_changed.connect(func() -> void: changes.append(input.devices.size()))
	input.start(engine, adapter)
	check(input.devices.size() == 1 and input.devices[0].kind == CoreNames.KEYBOARD, "keyboard is always there")
	engine.keys = {KEY_RIGHT: true, KEY_SPACE: true}
	check(input.read_pads()[0] == _bits(["right", "b"]), "keyboard")
	engine.keys = {}

	# Hot-plug: an Xbox pad, a second one of the same model, a PlayStation pad and two adapter ports.
	engine.list = [0, 1, 4]
	engine.ids = {0: [0x045e, 0x0b12], 1: [0x045e, 0x0b12], 4: [0x054c, 0x0ce6]}
	engine.guids = {0: "xx", 1: "xx", 4: "ps"}
	engine.names = {0: "Xbox One Controller", 1: "Xbox One Controller", 4: "DualSense"}
	adapter.plug(0, [1, 1])
	adapter.plug(2, [2])
	input.poll()
	check(input.devices.map(func(d: CoreDevice) -> String: return d.kind) == [CoreNames.KEYBOARD, CoreNames.ADAPTER, CoreNames.ADAPTER, CoreNames.XBOX,
		CoreNames.XBOX, CoreNames.PLAYSTATION], "all devices in one list")
	check(input.devices[3].profile == input.devices[4].profile and input.devices[3].id != input.devices[4].id, "same model shares a profile")
	check(input.devices[1].can_rumble and not input.devices[2].can_rumble, "wireless GameCube controller has no motor")
	check(input.read_pads() == PackedInt32Array([_bits(["a"]), 0, 0, 0]), "every device plays")
	input.set_player("adapter1", 2)
	check(input.read_pads() == PackedInt32Array([0, _bits(["a"]), 0, 0]), "device for player 2")
	var again := CoreInput.new()
	again.start(engine, adapter)
	check(again.find("adapter1").player == 2, "player choice is remembered")
	input.set_player("adapter1", 0)

	# A pad that the engine has no table for: its buttons come in the maker's order, so it starts with other places.
	engine.list = [9]
	engine.names[9] = "USB Gamepad"
	engine.unknown[9] = true
	input.poll()
	engine.buttons = {Vector2i(9, 9): true, Vector2i(9, 1): true, Vector2i(9, 6): true}
	check(input.devices[-1].read_actions() == _bits(["start", "b", "l"]), "unknown pad: 10 is Start, 2 jumps, 7 is L")
	engine.buttons = {}

	# The engine shows the same adapter as a gamepad: only one of the two may be listed.
	engine.list = [0, 7]
	engine.ids[7] = [0x057e, 0x0337]
	input.poll()
	check(input.devices.size() == 4, "adapter is not listed twice")
	adapter.state = "searching"
	input.poll()
	check(input.devices[-1].kind == CoreNames.GC_PAD, "but it is used when our module does not have it")
	adapter.state = "connected"

	# Pulled out.
	engine.list = []
	adapter.plug(0, [])
	adapter.plug(2, [])
	changes.clear()
	input.poll()
	input.poll()
	check(input.devices.size() == 1 and changes == [1], "one signal when devices go away")

	# A key pressed and released between two steps is seen exactly once.
	var e := InputEventKey.new()
	e.physical_keycode = KEY_SPACE
	e.pressed = true
	input.note_event(e)
	check(input.read_pads()[0] == _bits(["b"]) and input.read_pads()[0] == 0, "short key press")
	engine.keys = {KEY_TAB: true}
	input.read_pads()
	check(input.is_front_pressed("swap_screens"), "engine-side action")
	check(input.read_pads()[0] == 0 and not input.is_front_pressed("swap_screens"), "only when it goes down, and never sent to the game")
	engine.keys = {}

	# Rumble and sharing.
	adapter.plug(0, [1])
	input.poll()
	input.rumble(input.devices[1], 1.0, 0.0)
	check(adapter.motors[0], "motor on")
	input.poll()
	check(not adapter.motors[0], "motor stops by itself")
	input.devices[1].profile.rumble = false
	input.rumble(input.devices[1], 1.0, 1.0)
	check(not adapter.motors[0], "rumble switched off")
	input.set_focused(false)
	input.poll()
	check(not adapter.on and input.devices.size() == 1, "adapter is given back in the background")
	input.set_focused(true)
	check(adapter.on, "and taken again")
	CoreOptions.set_adapter(false)
	check(not adapter.on, "adapter option")
	CoreOptions.reset()


func test_capture() -> void:
	var engine := FakeEngine.new()
	var pad := _device(CoreNames.GENERIC, engine)
	var capture := CoreCapture.new()
	engine.buttons = {Vector2i(0, 0): true}          # still held from choosing the row
	engine.axes = {Vector2i(0, 4): -1.0}             # a trigger that rests at -1
	capture.start(pad)
	check(not capture.update(0.1), "held button is ignored")
	engine.buttons = {}
	check(not capture.update(0.1), "waiting")
	engine.buttons = {Vector2i(0, 0): true}
	check(capture.update(0.1) and capture.code == "b0", "pressed again counts")
	engine.buttons = {}
	capture.start(pad)
	engine.axes[Vector2i(0, 1)] = -0.8
	check(capture.update(0.1) and capture.code == "a1-", "stick direction")
	engine.axes = {}
	capture.start(pad)
	check(capture.update(100.0) and capture.code == "", "time runs out")
	var keyboard := _device(CoreNames.KEYBOARD, engine)
	capture.start(keyboard)
	var e := InputEventKey.new()
	e.physical_keycode = KEY_ESCAPE
	e.pressed = true
	check(capture.take_event(e) and capture.code == "k%d" % KEY_ESCAPE, "any key can be bound")
	check(not capture.take_event(e), "only one key")


func test_nav() -> void:
	var engine := FakeEngine.new()
	var nav := CoreUiNav.new()
	var pad := _device(CoreNames.SWITCH, engine)
	var devices: Array[CoreDevice] = [pad]
	engine.buttons = {Vector2i(0, 1): true}
	nav.update(devices, 0.016)
	check(nav._down.is_empty(), "button held from the last screen is ignored")
	engine.buttons = {}
	nav.update(devices, 0.016)
	engine.buttons = {Vector2i(0, 1): true}
	nav.update(devices, 0.016)
	check(nav._down.has("ui_accept"), "A is OK on a Switch controller")
	engine.buttons = {}
	engine.axes = {Vector2i(0, 1): 1.0}
	nav.update(devices, 0.016)
	check(nav._down.has("ui_down") and not nav._down.has("ui_accept"), "stick moves")
	engine.axes = {}
	nav.update(devices, 0.016)
	check(nav._down.is_empty(), "released")
	nav.free()


func test_audio_amount() -> void:
	# A sound card that is 0.3 % too slow or too fast: the buffer must neither run dry nor overflow in ten minutes.
	for card: float in [0.997, 1.0, 1.003]:
		var stored := CoreAudio.TARGET * CoreAudio.RATE
		var lowest := stored
		var highest := stored
		for i in 36000:
			stored += CoreAudio.PER_STEP - CoreAudio.PER_STEP * card * CoreAudio.speed_for(stored)
			lowest = minf(lowest, stored)
			highest = maxf(highest, stored)
		check(lowest > CoreAudio.PER_STEP and highest < CoreAudio.LENGTH * CoreAudio.RATE - CoreAudio.PER_STEP,
			"buffer stays between %d and %d samples" % [lowest, highest])
	check(CoreAudio.speed_for(0.0) >= 0.995 and CoreAudio.speed_for(1e9) <= 1.005, "speed change is small")


# ---------------------------------------------------------------- the controls screen, used with a controller only
func test_controls_screen() -> void:
	var engine := FakeEngine.new()
	engine.list = [0]
	engine.ids = {0: [0x045e, 0x0b12]}
	engine.names = {0: "Xbox One Controller"}
	var adapter := FakeAdapter.new()
	var old: CoreInput = CoreInput._shared
	CoreInput._shared = CoreInput.new()
	CoreInput._shared.start(engine, adapter)
	var screen: CoreControls = load("res://scenes/core/controls.tscn").instantiate()
	screen._scale_before = []
	add_child(screen)
	screen._use_full_resolution()
	await _frames(3)
	check(screen.device.kind == CoreNames.XBOX, "a controller is chosen first")
	var button: Button = screen._buttons["up"][0]
	check(button.text == "D-pad up", "name of the button, %s" % button.text)

	# Walk with the D-pad to the first binding, like a player would.
	var steps := 0
	while get_viewport().gui_get_focus_owner() != button and steps < 12:
		await _tap(engine, 14 if get_viewport().gui_get_focus_owner().global_position.x < button.global_position.x - 5 else 11)
		steps += 1
	check(get_viewport().gui_get_focus_owner() == button, "first binding reached with the D-pad")
	await _tap(engine, 0)
	check(screen.capture.active, "A starts press-to-bind")
	engine.buttons[Vector2i(0, 15)] = true
	await _frames(2)
	engine.buttons.clear()
	await _frames(2)
	check(not screen.capture.active and screen.device.profile.binding("up", 0) == "b15" and button.text == "Share", "bound with the controller")
	await _tap(engine, 12)
	check(get_viewport().gui_get_focus_owner() == screen._buttons["down"][0], "the menu works again after binding")
	check(CoreProfile.open(screen.device.profile.id, CoreNames.XBOX).binding("up", 0) == "b15", "saved at once")

	screen._on_reset()
	check(screen.device.profile.binding("up", 0) == "b15", "reset asks first")
	screen._on_reset()
	check(screen.device.profile.binding("up", 0) == "b11", "reset")
	adapter.plug(1, [1])
	await _frames(2)
	check(screen._devices.get_child_count() == 3, "new device appears in the list")
	engine.list = []
	await _frames(2)
	check(screen.device.kind == CoreNames.ADAPTER, "another device is chosen when one is pulled out")
	var closed := [false]
	screen.closed.connect(func() -> void: closed[0] = true)
	await _frames(2)
	adapter.plug(1, [1, 2])
	await _frames(2)
	check(closed[0], "B closes the screen")
	screen.queue_free()
	await _frames(2)
	CoreInput._shared = old


func _frames(n: int) -> void:
	for i in n:
		await get_tree().process_frame


func _tap(engine: FakeEngine, n: int) -> void:
	engine.buttons[Vector2i(0, n)] = true
	await _frames(2)
	engine.buttons.erase(Vector2i(0, n))
	await _frames(2)


# ---------------------------------------------------------------- the extension with the test picture core
func test_native() -> void:
	var fake := CoreNative.file_path("fake_core.exe")
	var core := CoreNative.new_core(fake)
	check(core != null, "test core opens")
	if core == null:
		return
	var rom := PackedByteArray()
	rom.resize(0x400)
	check(not core.load_rom(rom), "a file that is not the game is refused")
	for i in 6:
		rom[0x0c + i] = "A2DE01".to_ascii_buffer()[i]
	core.step(PackedInt32Array([1]), Vector2i(-1, -1))
	check(core.get_info().frame == 0, "no steps before a ROM is loaded")
	check(core.load_rom(rom) and core.get_info().running, "ROM accepted")
	for i in 10:
		core.step(PackedInt32Array([_bits(["right", "a"])]), Vector2i(20, 30))
	check(core.get_info().frame == 10, "10 steps")
	var state: Dictionary = core.get_state()
	check(state.players[0].x == 130 and state.star_coins == [true, false, false], "state arrives, %s" % state)
	core.step(PackedInt32Array([_bits(["right", "left"])]), Vector2i(-1, -1))
	check(core.get_state().players[0].x == 130, "left and right together do nothing")
	core.step(PackedInt32Array([1]), Vector2i(20, 30))
	var bottom: PackedByteArray = core.get_screen(1)
	check(bottom.size() == 256 * 192 * 4, "screen size")
	var image := Image.create_from_data(256, 192, false, Image.FORMAT_RGBA8, bottom)
	check(image.get_pixel(20, 100) == Color(1, 0, 0) and image.get_pixel(21, 100) != Color(1, 0, 0), "stylus cross in the right place and colour")
	core.set_muted(false)
	core.take_audio(-1)
	core.step(PackedInt32Array([1]), Vector2i(-1, -1))
	var sound: PackedVector2Array = core.take_audio(-1)
	check(sound.size() == 547 and absf(sound[5].x) > 0.05 and sound[5].x == sound[5].y, "tone")
	check(core.take_audio(-1).is_empty() and core.take_audio(999999).is_empty(), "nothing twice")
	var save: PackedByteArray = core.get_save()
	check(save.size() == 8192, "save data")
	save[3] = 77
	core.set_save(save)
	check(core.load_rom(rom) and core.get_info().frame == 0, "loading again starts fresh")
	core.step(PackedInt32Array([0]), Vector2i(-1, -1))
	check(core.get_save()[3] == 77, "save data is given to the new game")
	check(core.get_info().exchange_us > 0.0 and core.get_info().step_us > 0.0, "times are measured")
	check(core.get_lists().keys() == ["core"] and core.query(0, PackedInt32Array([0, 0, 1, 1])).is_empty(), "the test core has no lists")

	# Save files for a menu, without a running game
	var empty := PackedByteArray()
	empty.resize(8192)
	empty.fill(0xff)
	check(core.save_summary(empty, 0).state != "used" and core.save_summary(PackedByteArray(), 0).state != "used", "an empty save has no files")
	check(core.save_import(PackedByteArray([1, 2, 3])).is_empty(), "not a save file")
	check(core.start_file(2, 1, true) and not core.start_file(5, 0, true), "start with a file")
	core.step(PackedInt32Array([0x30c]), Vector2i(-1, -1))
	check(core.get_info().left, "the game says when it has left")

	# The adapter class, with one made-up report: port 2, A held, stick right.
	var adapter := CoreNative.new_adapter()
	check(adapter.get_status().state == "off", "adapter is off")
	if OS.has_environment("VD_NO_USB"):
		check(not adapter.set_enabled(true) and adapter.get_status().state == "off", "VD_NO_USB keeps it off")
	var report := PackedByteArray([0x21, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x14, 1, 0, 228, 128, 128, 128, 0, 0])
	report.resize(37)
	adapter.inject_report(report)
	var pads: PackedInt32Array = adapter.get_pads()
	check(pads.slice(8, 12) == PackedInt32Array([1, 1, 100, 0]) and pads[0] == 0, "report decoded, %s" % pads)

	# The runner: real time, no window. About 60 steps in one second.
	core = null
	var rom_file := CoreOptions.settings_file.get_base_dir() + "/test.nds"
	FileAccess.open(rom_file, FileAccess.WRITE).store_buffer(rom)
	OS.set_environment("VD_CORE_EXE", fake)
	OS.unset_environment("FIXTURE")
	CoreOptions.set_rom_path(rom_file)
	CoreOptions.set_fps_mode(CoreOptions.Fps.UNLIMITED)
	var player: CorePlayer = load("res://scenes/core/core_player.tscn").instantiate()
	add_child(player)
	check(player.is_running(), "runner starts, %s" % player.message.text)
	var t0 := Time.get_ticks_usec()
	await get_tree().create_timer(1.0).timeout
	var wanted := (Time.get_ticks_usec() - t0) * 60.0 / 1000000.0
	check(absf(player.steps_done + player.clock.dropped - wanted) <= 3.0, "60 steps per second, %d instead of %.1f" % [player.steps_done, wanted])
	player.paused = true
	var before := player.steps_done
	await get_tree().create_timer(0.2).timeout
	check(player.steps_done == before, "paused")
	player.paused = false
	await get_tree().create_timer(0.2).timeout
	check(player.steps_done - before in range(5, 16), "no catching up after a pause, %d" % (player.steps_done - before))
	# The same with sound. Only with the silent Dummy driver, which --headless uses.
	if AudioServer.get_driver_name() == "Dummy":
		player.audio.muted = false
		check(player.start(rom), "start with sound")
		await get_tree().create_timer(2.0).timeout   # the Dummy driver takes 93 ms at once, so the level has to rise first
		var refills := player.audio.refills
		var lost := player.clock.dropped
		await get_tree().create_timer(2.0).timeout
		var stored: int = player.audio._capacity - player.audio._playback.get_frames_available()
		check(player.audio.playing and player.audio.last_frames == 547, "sound of each step is taken")
		check(stored > 0 and stored < player.audio._capacity, "buffer level %d of %d" % [stored, player.audio._capacity])
		# A busy PC may stall this test. Then the steps that were lost explain the gap.
		check(player.audio.refills - refills <= player.clock.dropped - lost + 1, "no gaps, %d" % (player.audio.refills - refills))
		OS.delay_msec(300)
		await get_tree().create_timer(0.6).timeout
		stored = player.audio._capacity - player.audio._playback.get_frames_available()
		check(stored > CoreAudio.PER_STEP, "buffer is full again after a stall, %d" % stored)
		print("  sound buffer: %.0f ms of %.0f, speed %.4f, refills %d" % [stored / CoreAudio.RATE * 1000.0, player.audio._capacity / CoreAudio.RATE * 1000.0,
			player.audio.pitch_scale, player.audio.refills])
	# Save data: written when it changes, read again by the next game, the old one kept.
	player.stop()
	var bytes := PackedByteArray()
	bytes.resize(8192)
	bytes[9] = 42
	FileAccess.open(CorePlayer.save_file, FileAccess.WRITE).store_buffer(bytes)
	check(player.start(rom) and player.step() and player.core.get_save()[9] == 42, "the game gets the saved data")
	check(FileAccess.get_file_as_bytes(CorePlayer.save_file + ".bak") == bytes, "backup of the save")
	player._saved_hash = 0   # as if the game had written something
	player.stop()
	check(FileAccess.get_file_as_bytes(CorePlayer.save_file) == bytes, "saved again when the game ends")
	# The game's process crashes after 30 steps: a message, the window lives on, and Start begins again.
	var engine := FakeEngine.new()
	var old: CoreInput = CoreInput._shared
	CoreInput._shared = CoreInput.new()
	CoreInput._shared.start(engine, null)
	rom[0x100] = 1
	var reports := []
	player.crashed.connect(func(text: String) -> void: reports.append(text))
	check(player.start(rom), "start of a game that will crash")
	await get_tree().create_timer(1.0).timeout
	check(reports.size() == 1 and not player.is_running() and player.message.visible, "a crash is reported once")
	check(reports.size() == 1 and reports[0].contains("crash c0000005"), "with its reason, %s" % [reports])
	player._rom[0x100] = 0
	engine.keys = {KEY_ENTER: true}
	await _frames(3)
	engine.keys = {}
	for i in 80:                 # a busy PC needs longer for 30 steps
		await get_tree().create_timer(0.1).timeout
		if player.steps_done > 30: break
	check(player.is_running() and player.steps_done > 30 and not player.message.visible, "Start begins again, %d" % player.steps_done)
	CoreInput._shared = old
	player.queue_free()
	await _frames(2)
	CoreOptions.reset()
