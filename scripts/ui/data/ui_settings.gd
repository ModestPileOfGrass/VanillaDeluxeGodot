class_name UiSettings
## The player's settings, one place for every screen. Frame rate, V-Sync, screens, scaling, volume and input timing belong
## to CoreOptions, so they are read from it and written to it. The rest is kept in user://settings.json. Nothing here
## ever changes gameplay.

static var path := "user://settings.json"

const SIZES := [Vector2i(1280, 720), Vector2i(1600, 900), Vector2i(1920, 1080), Vector2i(2560, 1440), Vector2i(3840, 2160)]
const FPS := [-1, 0, 60, 75, 90, 120, 144, 165, 240, 360]   # -1 monitor, 0 unlimited
const DEFAULTS := {
	"window": 0,        # 0 fullscreen, 1 borderless, 2 window
	"size": 0, "monitor": 0,
	"smooth": 0,        # with Fill: 1 blends the pixels
	"music": 10, "effects": 10, "mute": 0,
	"confirm": 0, "pics": 0, "pointer": 5,
	"wall": 0,          # beside the picture: 0 the wallpaper bought in the game, 1 black, 2 scenery
	"touch": 0,         # 0 large bottom screen, 1 same size, 2 stacked
	"boot": 0,          # 0 title screen, 1 straight into the last file
	"file": 0, "who": 0,      # last file, last player (0 Mario, 1 Luigi, 2 both)
	"split": 0,         # two views on one PC: 0 side by side, 1 one above the other
	"mic": 0,           # 1: the microphone is used in minigames that are played by blowing
	"micgain": 5, "micname": "",       # how loud, and which one: "" is the one Windows uses
	"mode": "",         # last game played: vanilla or deluxe
}
const TOP := {"window": 2, "size": 4, "monitor": 15, "smooth": 1, "music": 10, "effects": 10, "mute": 1, "confirm": 2, "pics": 4,
	"pointer": 10, "wall": 2, "touch": 2, "boot": 1, "file": 2, "who": 2, "mic": 1, "micgain": 10, "split": 1}

static var values := {}
static var listeners: Array[Callable] = []


static func load_file() -> void:
	values = DEFAULTS.duplicate()
	if FileAccess.file_exists(path):
		var json := JSON.new()
		var v = json.data if json.parse(FileAccess.get_file_as_string(path)) == OK else null
		if v is Dictionary:
			for k in DEFAULTS:
				# A damaged or older file must never stop the game from starting.
				if TOP.has(k) and (v.get(k) is float or v.get(k) is int):
					values[k] = clampi(int(v[k]), 0, TOP[k])
			if v.get("mode") in ["vanilla", "deluxe"]:
				values.mode = v.mode
			if v.get("micname") is String:
				values.micname = v.micname


static func save_file() -> bool:
	DirAccess.make_dir_recursive_absolute(path.get_base_dir())
	var f := FileAccess.open(path + ".new", FileAccess.WRITE)
	if f == null:
		return false
	f.store_string(JSON.stringify(values, "\t"))
	f.close()
	return DirAccess.rename_absolute(path + ".new", path) == OK


## Everything back to the first values, also in CoreOptions.
static func set_defaults() -> void:
	values = DEFAULTS.duplicate()
	CoreOptions.reset()


static func num(key: String) -> int:
	if values.is_empty():
		load_file()
	match key:
		"fps":
			match CoreOptions.fps_mode():
				CoreOptions.Fps.MONITOR: return 0
				CoreOptions.Fps.UNLIMITED: return 1
			for i in range(2, FPS.size()):
				if FPS[i] >= CoreOptions.fps_cap():
					return i
			return FPS.size() - 1
		"vsync": return 0 if CoreOptions.vsync() else 1
		"layout": return clampi(CoreOptions.layout(), 0, 2)      # same order as CoreOptions.Layout
		"scale": return 0 if CoreOptions.sharp() else 1 + int(values.smooth)
		"micdev": return maxi(0, CoreMic.shared().names().find(values.micname))
		"master": return roundi(CoreOptions.volume() * 10.0)
		"music": return CoreOptions.music()
		"effects": return CoreOptions.effects()
		"dssound": return CoreDsOptions.sound_row()
		"dsbuttons": return CoreDsOptions.buttons_row()
		"late": return 1 if CoreOptions.late_input() else 0
		"adapter": return 0 if CoreOptions.adapter() else 1
		"graphics": return CoreOptions.graphics()
		"quality": return CoreOptions.deluxe_quality()
		"dlss": return CoreOptions.upscale()
		"neural": return CoreOptions.neural()
		"rays": return CoreOptions.rays()
		"style": return maxi(0, MenuLook.styles().find(MenuLook.read(CoreOptions.deluxe_style())[""]))
		"classic": return int((CoreOptions as GDScript).call("classic_look")) if classic_looks() else 0
		"picture": return 0 if CoreOptions.classic_wide() else 1
		"response": return CoreOptions.run_ahead()
		"lowdelay": return CoreOptions.low_delay()
	return int(values.get(key, 0))


static func mode() -> String:
	if values.is_empty():
		load_file()
	return values.mode


static func put(key: String, v: Variant) -> void:
	if (key != "mode" and num(key) == int(v)) or (key == "mode" and mode() == v):
		return
	match key:
		"fps":
			if FPS[v] > 0:
				CoreOptions.set_fps_cap(FPS[v])
			CoreOptions.set_fps_mode(CoreOptions.Fps.CAP if FPS[v] > 0 else (CoreOptions.Fps.MONITOR if FPS[v] < 0 else CoreOptions.Fps.UNLIMITED))
		"vsync": CoreOptions.set_vsync(v == 0)
		"layout": CoreOptions.set_layout(v)
		"scale":
			values.smooth = 1 if v == 2 else 0
			CoreOptions.set_sharp(v == 0)
		"micdev": values.micname = CoreMic.shared().names()[v] if v > 0 else ""
		"master": CoreOptions.set_volume(v / 10.0)
		"music": CoreOptions.set_music(v)
		"effects": CoreOptions.set_effects(v)
		"dssound": CoreDsOptions.set_sound_row(v)
		"dsbuttons": CoreDsOptions.set_buttons_row(v)
		"late": CoreOptions.set_late_input(v == 1)
		"adapter": CoreOptions.set_adapter(v == 0)
		"graphics": CoreOptions.set_graphics(v)
		"quality": CoreOptions.set_deluxe_quality(v)
		"dlss": CoreOptions.set_upscale(v)
		"neural": CoreOptions.set_neural(v)
		"rays": CoreOptions.set_rays(v)
		"style": CoreOptions.set_deluxe_style(MenuLook.styles()[v])
		"classic": (CoreOptions as GDScript).call("set_classic_look", v)
		"picture": CoreOptions.set_classic_wide(v == 0)
		"response": CoreOptions.set_run_ahead(v)
		"lowdelay": CoreOptions.set_low_delay(v)
		_: values[key] = v
	apply(key)
	for l in listeners:
		if l.is_valid():
			l.call(key)


# --- Applying -----------------------------------------------------------------------------------

## True only when the UI is the program itself. In tests and previews the window is left alone.
static var owns_window := false


## Applies one setting, or all of them.
static func apply(key := "") -> void:
	UiNav.confirm = ["auto", "bottom", "right"][num("confirm")]
	UiNav.pictures = ["auto", "xbox", "nintendo", "playstation", "keys"][num("pics")]
	if not owns_window:
		return
	if key in ["", "window", "size", "monitor"] and DisplayServer.get_name() != "headless":
		_apply_window()
	if key in ["", "window", "monitor", "fps", "vsync"]:
		CoreOptions.apply_frame_options()     # in the menus no runner does it


static func _apply_window() -> void:
	var screen := mini(num("monitor"), DisplayServer.get_screen_count() - 1)
	var kind := num("window")
	DisplayServer.window_set_min_size(Vector2i(852, 480))
	if kind == 0:
		if DisplayServer.window_get_current_screen() != screen:
			DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED)
			DisplayServer.window_set_current_screen(screen)
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_EXCLUSIVE_FULLSCREEN)
		return
	DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED)
	DisplayServer.window_set_flag(DisplayServer.WINDOW_FLAG_BORDERLESS, kind == 1)
	if kind == 1:
		DisplayServer.window_set_position(DisplayServer.screen_get_position(screen))
		DisplayServer.window_set_size(DisplayServer.screen_get_size(screen))
		return
	var area := DisplayServer.screen_get_usable_rect(screen)
	var want: Vector2i = (SIZES[num("size")] as Vector2i).min(area.size)
	DisplayServer.window_set_size(want)
	DisplayServer.window_set_position(area.position + (area.size - want) / 2)


# --- For other parts ----------------------------------------------------------------------------

## Turn on when the core can set music and effects apart. Until then the two rows are shown as coming later.
const SPLIT_SOUND := true


## True when the game can draw the Classic picture in other looks: scripts/core/classic is there and CoreOptions has
## classic_look() and set_classic_look(), 0 original pixels, 1 smooth, 2 redrawn (ClassicDraw.Look).
static func classic_looks() -> bool:
	return ClassicDraw.available() and ResourceLoader.exists("res://scripts/core/classic/classic_draw.gd") \
		and (CoreOptions as GDScript).get_script_method_list().any(func(f: Dictionary) -> bool: return f.name == "set_classic_look")
