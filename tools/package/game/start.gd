extends Control
## Simple start of the packaged game, for builds where the real menus are not ready (package.py --start simple): choose
## the ROM once, or put it beside the program, then play.

const PLAYER := "res://scenes/core/core_player.tscn"
const KEYS := """Move: arrow keys     Jump: Space or Z     Run: Shift or X     A: C     X: V
L and R: comma and period     Start: Enter     Select: Backspace     Use item: Q
Stylus: mouse     Other screen: Tab     Full screen: F11
F8: Classic or Deluxe graphics (Deluxe is not finished)
Controllers work without a setup."""
const ROM := "user://rom/nsmb.nds"     # the same place as in the real menus
const SHA1 := "a22713711b5cd58dfbafc9688dadea66c59888ce"
const SIZE := Vector2i(1056, 792)      # room for one DS screen at 4 times or two at 2 times their size

@onready var text: Label = $Text
var _work: Thread
var _dialog: FileDialog
var _playing := false
var _player: CorePlayer


func _ready() -> void:
	var w := get_window()
	w.content_scale_mode = Window.CONTENT_SCALE_MODE_DISABLED
	if w.files_dropped.is_connected(RomStore._on_files_dropped):
		w.files_dropped.disconnect(RomStore._on_files_dropped)
	w.files_dropped.connect(func(files: PackedStringArray) -> void: _take(files[0]))
	if not FileAccess.file_exists(CoreOptions.settings_file):
		CoreOptions.set_graphics(CoreOptions.Graphics.CLASSIC)
	_begin.call_deferred()


## After the older start-up code of the project, which sets a window of its own.
func _begin() -> void:
	if DisplayServer.get_name() != "headless":
		var w := get_window()
		w.mode = Window.MODE_WINDOWED
		w.min_size = Vector2i(512, 384)
		w.size = SIZE.min(DisplayServer.screen_get_usable_rect(w.current_screen).size - Vector2i(20, 60))
		w.move_to_center()
	if FileAccess.file_exists(ROM):
		_play()
		return
	var beside := OS.get_executable_path().get_base_dir()
	var found := Array(DirAccess.get_files_at(beside)).filter(func(file: String) -> bool: return file.get_extension().to_lower() == "nds")
	if found.size() == 1:
		_take(beside.path_join(found[0]))
	else:
		_say(tr("Choose your New Super Mario Bros. DS (USA) ROM."))


func _say(line: String) -> void:
	text.text = "%s\n\n%s\n\n\n%s\n\n%s" % [line, tr("Drop the .nds file on this window, or press Enter, a controller button or click to look for it."),
		KEYS, ProjectSettings.get_setting("application/config/version", "")]


func _input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo and (event.keycode == KEY_F11 or event.keycode == KEY_ENTER and event.alt_pressed):
		var w := get_window()
		w.mode = Window.MODE_WINDOWED if w.mode == Window.MODE_FULLSCREEN else Window.MODE_FULLSCREEN


	# The key of the menus. Not here when the player itself has it, or it would change twice.
	if event is InputEventKey and event.pressed and not event.echo and event.physical_keycode == KEY_F8 and _playing \
			and not ("k%d" % KEY_F8) in str(CoreNames.default_bindings(CoreNames.KEYBOARD)):
		CoreOptions.set_graphics(1 - CoreOptions.graphics())


func _unhandled_input(event: InputEvent) -> void:
	if not _playing and _work == null and event.is_pressed() and not event.is_echo() and (event is InputEventJoypadButton \
			or event is InputEventMouseButton or event is InputEventKey and event.keycode in [KEY_ENTER, KEY_KP_ENTER, KEY_SPACE]):
		_choose()


func _choose() -> void:
	if _dialog == null:
		_dialog = FileDialog.new()
		_dialog.file_mode = FileDialog.FILE_MODE_OPEN_FILE
		_dialog.access = FileDialog.ACCESS_FILESYSTEM
		_dialog.use_native_dialog = true
		_dialog.filters = PackedStringArray(["*.nds, *.zip ; Nintendo DS ROM"])
		_dialog.file_selected.connect(_take)
		add_child(_dialog)
	_dialog.popup_centered_ratio(0.6)


func _take(path: String) -> void:
	if _playing or _work:
		return
	text.text = tr("Checking the file...")
	_work = Thread.new()
	_work.start(_keep_rom.bind(path))


## Checks the file and keeps a copy of it. Returns "" or what is wrong. Runs on a worker thread.
static func _keep_rom(path: String) -> String:
	var bytes := PackedByteArray()
	if path.get_extension().to_lower() == "zip":
		var zip := ZIPReader.new()
		if zip.open(path) == OK:
			for file in zip.get_files():
				if file.get_extension().to_lower() == "nds":
					bytes = zip.read_file(file)
	else:
		bytes = FileAccess.get_file_as_bytes(path)
	if bytes.size() < 0x1000000 or bytes.decode_u16(0x15C) != 0xCF56:
		return "This file is not a Nintendo DS game."
	var code := bytes.slice(0x0C, 0x10).get_string_from_ascii()
	if not code.begins_with("A2D"):
		return "This is another game. New Super Mario Bros. is needed."
	var hash := HashingContext.new()
	hash.start(HashingContext.HASH_SHA1)
	hash.update(bytes)
	if hash.finish().hex_encode() != SHA1:
		return "This is not an unchanged USA version. The European, Japanese and changed versions do not work."
	DirAccess.make_dir_recursive_absolute(ROM.get_base_dir())
	var f := FileAccess.open(ROM + ".new", FileAccess.WRITE)
	if f == null or not f.store_buffer(bytes):
		return "The ROM could not be copied. Is the disk full?"
	f.close()
	return "" if DirAccess.rename_absolute(ROM + ".new", ROM) == OK else "The ROM could not be copied."


func _process(_delta: float) -> void:
	if _work and not _work.is_alive():
		var problem: String = _work.wait_to_finish()
		_work = null
		if problem == "":
			_play()
		else:
			_say(problem)
	if _player and _player.is_running() and CoreOptions.layout() == CoreOptions.Layout.MAIN:
		# The menus of the title and the minigames are on the lower DS screen. The map and the levels need only one.
		var one: bool = _player.core.get_state().get("scene", "") in ["map", "level"]
		var wanted := CoreOptions.Layout.MAIN if one else CoreOptions.Layout.BOTH_SIDE
		if _player.view.layout != wanted:
			_player.view.layout = wanted


func _play() -> void:
	_playing = true
	text.hide()
	CoreOptions.set_rom_path(ROM)
	_player = (load(PLAYER) as PackedScene).instantiate()
	add_child(_player)
	_player.item_requested.connect(_use_item)


## The original way to use the stored item is a touch on its box on the lower screen (docs/ONE_SCREEN.md).
func _use_item() -> void:
	if _player.core.get_state().get("scene", "") == "level":
		_player.view._touch = Vector2i(220, 156)
		_player.view._touch_used = false


func _exit_tree() -> void:
	if _work:
		_work.wait_to_finish()
