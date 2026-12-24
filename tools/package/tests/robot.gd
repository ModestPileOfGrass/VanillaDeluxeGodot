extends Node
## Plays the finished package by itself, for try_out.py. It is never part of the package: try_out.py adds it to its own
## copy with an override.cfg beside the program. It uses the same way as a player: files dropped on the window, keys, the
## mouse, closing the window. It only reads the game's state.
##
## VD_ROBOT        steps to do, separated by spaces: rom exact level move look speed sound keys minigame deluxe wait=SECONDS die close
## VD_ROBOT_ROM    the ROM for "rom"
## VD_ROBOT_OUT    folder for the report and the pictures

var out := OS.get_environment("VD_ROBOT_OUT").replace("\\", "/") + "/"
var log_file: FileAccess
var exact := false      # the robot itself makes the game's steps, so two runs have the same picture at the same step


## The controller thread of the native module asks Windows for the real keys. A robot on a hidden desktop has none, so its
## key events go the way of the pads that this thread cannot read. The thread itself is NOT tested here.
class SlowKeys extends CoreFastControls:
	func _list(_devices: Array[CoreDevice]) -> PackedInt32Array:
		_fast.clear()
		return PackedInt32Array()


func _ready() -> void:
	get_tree().node_added.connect(func(node: Node) -> void:
		if node is CorePlayer:
			node.controls = SlowKeys.new())
	process_mode = Node.PROCESS_MODE_ALWAYS
	log_file = FileAccess.open(out + "robot.log", FileAccess.WRITE)
	await get_tree().process_frame
	await get_tree().process_frame
	note("first picture after %d ms" % Time.get_ticks_msec())
	for word in OS.get_environment("VD_ROBOT").split(" ", false):
		if not await call("do_" + word.get_slice("=", 0), word.get_slice("=", 1)):
			note("FAILED at " + word)
			await shot("failed")
			break
	note("closing")
	get_tree().root.propagate_notification(NOTIFICATION_WM_CLOSE_REQUEST)
	get_tree().quit()


func note(text: String) -> void:
	log_file.store_line("%7.2f  %s" % [Time.get_ticks_msec() / 1000.0, text])
	log_file.flush()


func shot(title: String) -> void:
	if DisplayServer.get_name() == "headless":
		return
	await RenderingServer.frame_post_draw
	var image := get_viewport().get_texture().get_image()
	var file := out + title + ".png"
	WorkerThreadPool.add_task(func() -> void: image.save_png(file))      # takes long for a large window


# ---------------------------------------------------------------- hands
func key(code: Key, down: bool) -> void:
	var e := InputEventKey.new()
	e.keycode = code
	e.physical_keycode = code
	e.pressed = down
	Input.parse_input_event(e)
	Input.flush_buffered_events()


func tap(code: Key, frames := 5) -> void:
	key(code, true)
	await steps(frames)
	key(code, false)
	await steps(frames)


## The running game, wherever the start scene put it.
func game(from: Node = get_tree().root) -> CorePlayer:
	if from is CorePlayer:
		return from
	for child in from.get_children():
		var found := game(child)
		if found:
			return found
	return null


func steps(n: int) -> void:
	var g := game()
	if g == null or not g.is_running():
		for i in n:
			await get_tree().process_frame
		return
	if exact:
		if g.ahead.active:
			g.ahead.end()
		g.paused = true
		for i in n:
			g.step()
			if i % 20 == 19:
				await get_tree().process_frame
		return
	var until := g.steps_done + n
	var late := Time.get_ticks_msec() + 5000 + n * 100
	while is_instance_valid(g) and g.steps_done < until and Time.get_ticks_msec() < late:
		await get_tree().process_frame


func state() -> Dictionary:
	var g := game()
	return g.core.get_state() if g and g.core else {}


func short(s: Dictionary) -> String:
	return "scene %s, %s-%s, lives %s, time %s" % [s.get("scene"), s.get("world"), s.get("level"), s.get("lives"), s.get("time")]


# ---------------------------------------------------------------- steps
func do_rom(_a := "") -> bool:
	await get_tree().create_timer(1.0).timeout
	await shot("start")
	for i in 60:
		get_window().files_dropped.emit(PackedStringArray([OS.get_environment("VD_ROBOT_ROM")]))
		for k in 20:
			await get_tree().create_timer(0.25).timeout
			if FileAccess.file_exists("user://rom/nsmb.nds"):
				note("the ROM was taken, try %d" % (i + 1))
				return true
	return false


func do_exact(_a := "") -> bool:
	exact = true
	return true


func do_wait(seconds: String) -> bool:
	await get_tree().create_timer(float(seconds)).timeout
	return true


## Waits for the game and goes through the title and the file menu to the first level, with the A key.
func do_level(_a := "") -> bool:
	var late := Time.get_ticks_msec() + 240000
	var pages := 0
	while game() == null or not game().is_running():
		if Time.get_ticks_msec() > late:
			note("the game did not start")
			return false
		if get_tree().current_scene.scene_file_path.contains("/ui/"):
			await get_tree().create_timer(1.5).timeout
			if game() == null:
				await shot("menu%d" % pages)
				if pages < 8 or pages % 20 == 0:
					var app := get_tree().current_scene
					note("menu page %d, %s" % [pages, str(app.stack.map(func(q: Node) -> String: return q.get_script().get_global_name())) if "stack" in app else ""])
				pages += 1
				await tap(KEY_ENTER)         # through the menus of the port
		await get_tree().process_frame
	note("game runs")
	var since := Time.get_ticks_msec()
	while game() and game().get("_warming") and Time.get_ticks_msec() - since < 180000:
		await get_tree().process_frame
	if Time.get_ticks_msec() - since > 100:
		note("Deluxe got ready in %.1f s" % ((Time.get_ticks_msec() - since) / 1000.0))
	await steps(260)
	note("title: " + short(state()))
	await shot("title")
	var map_seen := false
	for i in 90:
		if state().get("scene") == "level":
			break
		if state().get("scene") == "map":
			if not map_seen:
				map_seen = true
				await steps(90)
				note("map after %d steps" % game().steps_done)
				await shot("map")
			await tap(KEY_RIGHT)         # from the start to 1-1
			await steps(40)
		await tap(KEY_C)
		await steps(30)
		if i % 15 == 14:
			note("still " + short(state()))
	await steps(200)
	note("level: " + short(state()))
	await shot("level")
	return state().get("scene") == "level"


func player_x() -> float:
	var list: Array = state().get("players", [])
	return float(list[0].x) / 4096.0 if list.size() else -1.0


## A short run and a jump, short enough to stay away from the first Goomba. Then the speed of the game and the pictures.
func do_move(_a := "") -> bool:
	var before := player_x()
	key(KEY_RIGHT, true)
	await steps(20)
	var after := player_x()
	key(KEY_SPACE, true)
	await steps(12)
	key(KEY_SPACE, false)
	key(KEY_RIGHT, false)
	await steps(30)
	after = maxf(after, player_x())      # on a slow PC the Goomba may have been faster
	note("Mario moved from %.1f to %.1f pixels" % [before, after])
	await shot("moved")
	var clock := Time.get_ticks_usec()
	var from: float = state().get("frame", 0.0)
	var frames := Engine.get_frames_drawn()
	await get_tree().create_timer(3.0).timeout
	var seconds := (Time.get_ticks_usec() - clock) / 1000000.0
	note("speed: %.1f steps and %.1f pictures per second" % [(state().get("frame", 0.0) - from) / seconds, (Engine.get_frames_drawn() - frames) / seconds])
	return after > before + 8.0


## The same moment in Classic and in Deluxe graphics. Use it after "exact level".
func do_look(_a := "") -> bool:
	var g := game()
	for i in 3:
		key(KEY_RIGHT, true)
		await steps(60 if i == 0 else 100)
		key(KEY_RIGHT, false)
		await steps(30)
		CoreOptions.set_graphics(0)
		await steps(1)
		g.view.show_screens(g.core)
		await get_tree().process_frame
		await shot("classic%d" % i)
		note("classic%d %s at step %d" % [i, str(state().get("players")), g.steps_done])
		CoreOptions.set_graphics(1)
		for k in 120:                        # Deluxe gets ready over several pictures
			g.step()
			g.call("_show_deluxe")
			await get_tree().process_frame
		note("deluxe%d %s, 3D scene %s" % [i, str(state().get("players")), "shown" if not g.view.visible else "NOT shown"])
		await shot("deluxe%d" % i)
	CoreOptions.set_graphics(0)
	return true


## Pictures as fast as possible, 6 seconds each. Only numbers of the same PC in the same minute can be compared.
func do_speed(_a := "") -> bool:
	var g := game()
	exact = false
	g.paused = false
	CoreOptions.set_vsync(false)
	CoreOptions.set_fps_mode(CoreOptions.Fps.UNLIMITED)
	for graphics in 2:
		CoreOptions.set_graphics(graphics)
		await get_tree().create_timer(2.0).timeout
		var times := PackedFloat32Array()
		var start := Time.get_ticks_usec()
		var from := start
		var steps_from := g.steps_done
		while from - start < 6000000:
			await get_tree().process_frame
			var now := Time.get_ticks_usec()
			times.append((now - from) / 1000.0)
			from = now
		times.sort()
		note("speed %s: %.3f ms middle, %.3f ms slowest of 100, %.1f ms slowest, %.1f steps per second" % [["classic", "deluxe"][graphics],
			times[times.size() / 2], times[times.size() * 99 / 100], times[-1], (g.steps_done - steps_from) / 6.0])
	CoreOptions.set_graphics(0)
	return true


## Waits until the game's own process is gone (try_out.py ends it) and starts it again as the message says.
func do_die(_a := "") -> bool:
	note("ready to die")
	var g := game()
	var late := Time.get_ticks_msec() + 30000
	while g.is_running():
		if Time.get_ticks_msec() > late:
			return false
		await get_tree().process_frame
	note("message: " + g.message.text.replace("\n", " / "))
	await shot("crash")
	return true


## F11 changes the window, F8 changes the graphics and back.
func do_keys(_a := "") -> bool:
	var before := get_window().mode
	await tap(KEY_F11)
	await get_tree().create_timer(1.0).timeout
	note("F11: window mode %d, then %d" % [before, get_window().mode])
	var ok := get_window().mode != before
	await tap(KEY_F11)
	var first := CoreOptions.graphics()
	for i in 2:
		await tap(KEY_F8)
		await get_tree().create_timer(4.0).timeout
		note("F8: graphics %d, now %d" % [first, CoreOptions.graphics()])
		ok = ok and CoreOptions.graphics() == (1 - first if i == 0 else first)
		await shot("graphics_" + ["classic", "deluxe"][CoreOptions.graphics()])
	return ok and game().is_running()


## The stylus: a click on the lower DS picture where the menus' game view shows it, in DS pixels.
func touch(at: Vector2) -> void:
	var view: PlayView = get_tree().current_scene.view
	var r: Rect2 = view.place.get("sub", Rect2())
	if not view.sub_visible() or not r.has_area():
		note("the lower picture is not shown, Tab")
		await tap(KEY_TAB)
		await steps(10)
		r = view.place.get("sub", Rect2())
	for down in [true, false]:
		var e := InputEventMouseButton.new()
		e.button_index = MOUSE_BUTTON_LEFT
		e.pressed = down
		e.position = r.position + at / Vector2(256, 192) * r.size
		e.global_position = e.position
		Input.parse_input_event(e)
		Input.flush_buffered_events()
		await steps(8)


## From the main menu to the original's minigames, only for --start menus. Starts the first game of each list.
func do_minigame(_a := "") -> bool:
	for i in 40:
		if get_tree().current_scene.stack.size() > 0:
			break
		await get_tree().create_timer(0.5).timeout
	await get_tree().create_timer(2.0).timeout
	await tap(KEY_ENTER)                     # title
	await get_tree().create_timer(1.5).timeout
	for i in 2:
		await tap(KEY_DOWN)
		await get_tree().create_timer(0.4).timeout
	await tap(KEY_ENTER)
	await get_tree().create_timer(1.0).timeout
	await shot("mini_menu")                  # our page: 1 to 4 players
	await tap(KEY_ENTER)                     # 1 Player
	await get_tree().create_timer(3.0).timeout
	if game() == null:
		note("the menu did not start the game")
		return false
	await steps(260)
	await shot("mini_players")
	for i in 4:                              # through the lists: always the first entry
		await touch(Vector2(128, 60))
		await steps(120)
		await shot("mini_list%d" % i)
		note("page %d: %s" % [i, short(state())])
	await steps(200)
	await shot("mini_game")
	note("game: " + short(state()))
	return game() != null and game().is_running()


## How much of a 14 x 14 place of the level (DS pixels) looks golden in the Deluxe picture, 0 to 1. -1 = not in the picture.
func gold(title: String, place: Vector2) -> float:
	if DisplayServer.get_name() == "headless":
		return -1.0
	var g := game()
	for i in 3:
		g.call("_show_deluxe")
		await get_tree().process_frame
	await RenderingServer.frame_post_draw
	var camera := get_viewport().get_camera_3d()
	if camera == null:
		return -1.0
	var image := get_viewport().get_texture().get_image()
	if not FileAccess.file_exists(out + title + ".png"):
		image.save_png(out + title + ".png")
	var a := camera.unproject_position(Vector3(place.x - 7, place.y + 7, 0))
	var b := camera.unproject_position(Vector3(place.x + 7, place.y - 7, 0))
	if a.x < 0 or a.y < 0 or b.x >= image.get_width() or b.y >= image.get_height():
		return -1.0
	var hits := 0
	for y in 20:
		for x in 20:
			var c := image.get_pixelv(Vector2i(a.lerp(Vector2(b.x, a.y), (x + 0.5) / 20.0).x, a.lerp(Vector2(a.x, b.y), (y + 0.5) / 20.0).y))
			hits += int(c.r > 0.75 and c.g > 0.5 and c.b < 0.45 and c.r - c.b > 0.4)
	return hits / 400.0


func deluxe_ready() -> bool:
	CoreOptions.set_graphics(1)
	await steps(200)
	var g := game()
	for i in 5000:                           # shaders of a first start take minutes on a full PC. The scenery is built beside the game, which runs faster than real time here
		if DisplayServer.get_name() == "headless" or g.deluxe and g.deluxe.visible and not g._warming:
			return true
		if g._warming: g._warm_up()          # the player does it in its own frames, which stand still while the robot steps
		else: await steps(1)
		await get_tree().create_timer(0.05).timeout
	note("Deluxe is not shown: scene %s, warming %s, %s" % [g.deluxe != null, g._warming, short(state())])
	return false


## 1-1 in Deluxe: the first ? block must look used after a hit, and three coins must be gone after Mario took them.
func do_deluxe(_a := "") -> bool:
	exact = true
	if not await do_level():
		return false
	if not await deluxe_ready():
		return false
	key(KEY_RIGHT, true)
	while player_x() > 0.0 and player_x() < 272.0:
		await steps(1)
	key(KEY_RIGHT, false)
	await steps(25)
	var block := Vector2(296, -424)
	var before := await gold("block_before", block)
	key(KEY_SPACE, true)
	await steps(25)
	key(KEY_SPACE, false)
	await steps(22)
	var after := await gold("block_after", block)
	var coins: float = state().get("coins", 0.0)
	note("block: golden %.2f, after the hit %.2f, coins %d" % [before, after, coins])
	var ok := coins == 1.0 and before > 0.35 and after >= 0.0 and after < before * 0.5
	for i in 200:                                # the Goomba comes, back to the map
		await steps(5)
		if state().get("scene") != "level":
			break
	if not await do_level():
		return false
	if not await deluxe_ready():
		return false
	var places := [Vector2(472, -440), Vector2(488, -424), Vector2(504, -424)]
	key(KEY_RIGHT, true)
	var plan := {120: true, 135: false, 245: true, 272: false, 315: true, 346: false}   # the way over the first Goomba
	var full := []
	coins = state().get("coins", 0.0)
	for i in 332:
		if plan.has(i):
			key(KEY_SPACE, plan[i])
		await steps(1)
		if i == 235:
			for place: Vector2 in places:
				full.append(await gold("coins_before", place))
	key(KEY_RIGHT, false)
	key(KEY_SPACE, false)
	var empty := []
	for place: Vector2 in places:
		empty.append(await gold("coins_after", place))
	note("coins: golden %s, afterwards %s, coins %d more, Mario at %.0f" % [str(full), str(empty), state().get("coins", 0.0) - coins, player_x()])
	for i in 3:
		ok = ok and full[i] > 0.15 and empty[i] >= 0.0 and empty[i] < full[i] * 0.5
	return ok


## The game's sound reaches the output. Run it with the engine's silent driver.
## The settings for playing between two homes are in the package. Asks nobody on the internet.
func do_online(_a := "") -> bool:
	var servers := (load("res://scripts/net/net_config.gd") as Script).call("stun") as Array
	note("online: %d servers, router %s" % [servers.size(), (load("res://scripts/net/net_config.gd") as Script).call("upnp")])
	return servers.size() >= 2


func do_sound(_a := "") -> bool:
	var loudest := -200.0
	for i in 300:
		await get_tree().process_frame
		loudest = maxf(loudest, AudioServer.get_bus_peak_volume_left_db(0, 0))
	note("loudest sound %.1f dB, driver %s" % [loudest, AudioServer.get_driver_name()])
	return loudest > -50.0


func do_close(_a := "") -> bool:
	return true
