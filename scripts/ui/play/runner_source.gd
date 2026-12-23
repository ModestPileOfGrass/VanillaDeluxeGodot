class_name RunnerSource
extends GameSource
## The real game: the runner scene of scripts/core (scenes/core/core_player.tscn). The runner keeps the clock, the sound,
## the devices and the save file. This class gives it the stylus and takes its two pictures. The runner's own view stays
## hidden, because the UI shows the pictures itself.


## Sits between the runner and the core, so the stylus of the UI reaches the game, and the buttons that move through the
## world list do not. The runner has two ways to play (docs/LATENCY.md): it makes every step itself (step), or the game runs
## on its own clock and gets the newest input (send_input, set_controls). Both pass through here.
class Gate extends RefCounted:
	const SHORTEST := 40000      # microseconds a touch lasts at least, so a step of the game always sees it
	const PICTURES := 1          # bit of set_output: the two DS pictures

	var core: RefCounted
	var touch := GameSource.NO_TOUCH
	var used := true             # false: this touch was not part of a step yet
	var blocked := false: set = _block
	var pictures := false: set = _want
	var _touch_at := 0
	var _controls := [PackedInt32Array(), true]
	var _output := [PICTURES, 0]

	func hold(at: Vector2i) -> void:
		if at != GameSource.NO_TOUCH:
			if touch == GameSource.NO_TOUCH:
				_touch_at = Time.get_ticks_usec()
				used = false
			touch = at
		elif used and Time.get_ticks_usec() - _touch_at >= SHORTEST:
			touch = GameSource.NO_TOUCH

	func step(pads: PackedInt32Array, _touch: Vector2i) -> void:
		if blocked:
			for i in pads.size():
				pads[i] &= 0xf0000            # the DS options of CoreDsOptions are no buttons
		core.step(pads, touch)
		used = true

	func send_input(pads: PackedInt32Array, _touch: Vector2i) -> void:
		if blocked:
			for i in pads.size():
				pads[i] &= 0xf0000            # the DS options of CoreDsOptions are no buttons
		core.send_input(pads, touch)
		used = true

	func set_controls(list: PackedInt32Array, on: bool) -> void:
		_controls = [list, on]
		core.set_controls(list, on and not blocked)

	func _block(on: bool) -> void:
		if on != blocked:
			blocked = on
			if core and not _controls[0].is_empty():
				core.set_controls(_controls[0], _controls[1] and not on)

	func set_output(what: int, width: int) -> void:
		_output = [what, width]
		core.set_output(what | (PICTURES if pictures else 0), width)

	func _want(on: bool) -> void:
		if on != pictures:
			pictures = on
			if core:
				set_output(_output[0], _output[1])

	# Everything else goes straight through. tests/ui_tests.gd checks that no call of the core is missing here.
	func open_core(program: String, log_file: String) -> bool: return core.open_core(program, log_file)
	func load_rom(rom: PackedByteArray) -> bool: return core.load_rom(rom)
	func start_file(file: int, character: int, new_game: bool) -> bool: return core.start_file(file, character, new_game)
	func stop() -> void: core.stop()
	func open_sound() -> bool: return core.open_sound()
	func close_sound() -> void: core.close_sound()
	func set_sound_volume(thousandths: int) -> void: core.set_sound_volume(thousandths)
	func sound_info() -> Dictionary: return core.sound_info()
	func run(how: int, show: int) -> bool: return core.run(how, show)
	func control_stats() -> PackedInt32Array: return core.control_stats()
	func moment(offset: int) -> PackedFloat64Array: return core.moment(offset)
	func get_lists() -> Dictionary: return core.get_lists()
	func query(what: int, values: PackedInt32Array) -> Dictionary: return core.query(what, values)
	func get_info() -> Dictionary: return core.get_info()
	func get_state() -> Dictionary: return core.get_state()
	func get_screen(index: int) -> PackedByteArray: return core.get_screen(index)
	func get_save() -> PackedByteArray: return core.get_save()
	func set_save(data: PackedByteArray) -> bool: return core.set_save(data)
	func save_summary(data: PackedByteArray, file: int) -> Dictionary: return core.save_summary(data, file)
	func save_import(data: PackedByteArray) -> PackedByteArray: return core.save_import(data)
	func take_audio(frames: int) -> PackedVector2Array: return core.take_audio(frames)
	func net_command(line: String) -> int: return core.net_command(line)
	func partner(frame_usec: int) -> PackedFloat64Array: return core.partner(frame_usec)
	func partner_lists(at: int) -> Dictionary: return core.partner_lists(at)
	func partner_results() -> PackedInt32Array: return core.partner_results()
	func net_status() -> String: return core.net_status()
	func set_muted(on: bool) -> void: core.set_muted(on)
	func set_sound_levels(music: int, effects: int) -> void: core.set_sound_levels(music, effects)


const SCENE := "res://scenes/core/core_player.tscn"
const BLANK_STEPS := 45      # a lower screen that stays black this long is not shown

var player: CorePlayer
var gate := Gate.new()
var _state := {}
var _tex: Array[ImageTexture] = [null, null]
var _seen := -1              # step of the pictures and the state above
var _main_on_top := true
var _black := PackedByteArray()
var _blank_since := -1       # step at which the picture without the action turned black


func start(mode: String, rom_path: String, host: Node) -> String:
	DirAccess.make_dir_recursive_absolute(SaveVault.path(mode).get_base_dir())
	CorePlayer.save_file = SaveVault.path(mode)      # Vanilla and Deluxe never share a save
	player = (load(SCENE) as PackedScene).instantiate()
	player.autostart = false
	player.deluxe_mode = mode == "deluxe"
	player.visible = false
	host.add_child(player)
	player.crashed.connect(_crashed)
	if online and online.link and online.link.core:         # the room already runs in a core: the game goes on in that one
		if player.has_method("start_online") and player.call("start_online", online.link.core, FileAccess.get_file_as_bytes(rom_path)):
			if online_file >= 0:
				var keep := online_file
				player.online_save = func(chip: PackedByteArray) -> void: SaveVault.take_file(mode, keep, chip)
			return _connect_gate()
		player.queue_free()
		player = null
		return UiText.t("opt.missing")
	if player.start(FileAccess.get_file_as_bytes(rom_path)):
		return _connect_gate()
	var why := player.message.text
	player.queue_free()
	player = null
	return why


## The runner would start again by itself on Start: here the menu asks first.
func _crashed(_message: String) -> void:
	var why := player.message.text.get_slice("\n\n", 0)
	player.message.hide()
	if on_crash.is_valid():
		on_crash.call(why)


func _connect_gate() -> String:
	gate.core = player.core
	player.core = gate
	player.controls.begin(gate)
	player.ahead.begin(gate, CoreOptions.run_ahead())
	player.left_game.connect(func(): _state = _state.merged({"left": 1}, true))
	return ""


func open_file(file: int, who: int) -> bool:
	return player != null and player.start_file(file, who)


func need_pictures(on: bool) -> void:
	gate.pictures = on


func stop(keep_save := true) -> void:
	if player == null:
		return
	if not keep_save:
		CorePlayer.save_file = "user://core/replaced_save.bin"   # the runner writes once more when it stops
	player.stop()
	player.queue_free()
	player = null


func set_paused(on: bool) -> void:
	if player and player.paused != on:
		player.paused = on


## Before the runner's steps of this drawn frame: the stylus.
func advance(_delta: float, touch: Vector2i, input: bool) -> void:
	gate.blocked = not input
	gate.hold(touch)


## After the steps: pictures and state, only when there are new ones.
func collect() -> void:
	if player == null or not player.is_running() or player.steps_done == _seen:
		return
	_seen = player.steps_done
	var core := player.core
	_state = core.get_state()
	_main_on_top = core.get_info().top_is_main
	if _black.is_empty():
		_black.resize(256 * 192 * 4)
		for i in range(3, _black.size(), 4):
			_black[i] = 255
	for i in 2:
		var b: PackedByteArray = core.get_screen(i)
		if b.is_empty():
			continue
		if i == (1 if _main_on_top else 0):
			_blank_since = -1 if b != _black else (_seen if _blank_since < 0 else _blank_since)
		var img := Image.create_from_data(256, 192, false, Image.FORMAT_RGBA8, b)
		if _tex[i] == null:
			_tex[i] = ImageTexture.create_from_image(img)
		else:
			_tex[i].update(img)


func main_on_top() -> bool:
	return _main_on_top


func main_picture() -> Texture2D:
	var clean := player.view.clean_texture() if player else null
	return clean if clean else _tex[0 if _main_on_top else 1]


func main_size() -> Vector2:
	return player.view.logical_size if player else CoreView.DS


func fit(room: Vector2, now: Vector2) -> void:
	if player: player.view.host(room, now)


func sub_picture() -> Texture2D:
	return _tex[1 if _main_on_top else 0]


func state() -> Dictionary:
	# In the wide picture the counters stand at its borders, so the HUD has them
	if player and player.view.logical_size.x > CoreView.DS.x: _state = _state.merged({"hud_in_picture": false}, true)
	elif _state.has("hud_in_picture"): _state.erase("hud_in_picture")
	return told(_state, _blank_since >= 0 and _seen - _blank_since >= BLANK_STEPS)


## What the bottom screen is for, when the core does not say it. Scenes it has no name for ("other": the list of the
## minigames and more) may need a touch, so both pictures are shown. A bottom screen that stays black is never shown.
static func told(d: Dictionary, black: bool) -> Dictionary:
	var sub: String = d.get("sub", "")
	var want := sub
	if black and (sub == "" or d.get("scene") == "other"):
		want = "none"
	elif d.get("scene") == "other" and sub in ["", "none"]:
		want = "touch"
	return d if want == sub else d.merged({"sub": want}, true)


func draws_itself() -> bool:
	return player != null and player.get("deluxe") != null and player.deluxe.visible
