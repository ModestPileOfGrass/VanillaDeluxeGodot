class_name CoreOptions
## Picture, timing and device options of the core player, for any options screen:
##     CoreOptions.set_vsync(true)
##     CoreOptions.changed().connect(_refresh)
## Every set function saves and takes effect at once.

static var settings_file := "user://core/options.cfg"   # tests use another one
const SECTION := "core"

enum Fps { UNLIMITED, MONITOR, CAP }
## MAIN: one picture, the one with the action. BOTH_VERTICAL and BOTH_SIDE: the two DS screens. TOP, BOTTOM: only that one.
enum Layout { MAIN, BOTH_VERTICAL, BOTH_SIDE, TOP, BOTTOM }

## CLASSIC: the exact DS picture. DELUXE: the same game as a modern 3D scene. It never changes the game itself.
enum Graphics { CLASSIC, DELUXE }
const GRAPHICS_NAMES: Array[String] = ["Classic", "Deluxe"]
const QUALITY_NAMES: Array[String] = ["Low", "Medium", "High", "Ultra"]

const FPS_NAMES: Array[String] = ["Unlimited", "Monitor", "Limit"]
const LAYOUT_NAMES: Array[String] = ["One screen", "Both, stacked", "Both, side by side", "Top screen", "Bottom screen"]
const FPS_MIN := 60
const FPS_MAX := 1000

const DEFAULTS := {
	"fps_mode": Fps.MONITOR, "fps_cap": 240, "vsync": true, "layout": Layout.MAIN, "sharp": true, "volume": 1.0, "music": 10, "effects": 10, "direct_sound": false,
	"late_input": false, "low_delay": 1, "run_ahead": 2, "share_adapter": true, "adapter": true, "rom_path": "",
	"graphics": Graphics.CLASSIC, "deluxe_quality": 2, "deluxe_style": "golden", "classic_look": 0, "classic_wide": true, "upscale": 0, "rays": 0, "neural": 0,
	"asked": 1, "fits_itself": true, "deluxe_share": 100,
}
## Who changes one of these chose the graphics himself: GfxFit leaves them alone from then on.
## Switching to Deluxe is no such choice: that is when a small PC needs it.
const CHOSEN: Array[String] = ["deluxe_quality", "upscale", "rays", "neural"]


class Bus extends RefCounted:
	signal changed(key: String)


static var _values := {}
static var _bus: Bus


## Signal changed(key). Emitted after every change.
static func changed() -> Signal:
	if _bus == null:
		_bus = Bus.new()
	return _bus.changed


# ---------------------------------------------------------------- picture rate
static func fps_mode() -> int: return _read("fps_mode")
static func set_fps_mode(mode: int) -> void: _write("fps_mode", clampi(mode, 0, Fps.size() - 1))
static func fps_cap() -> int: return _read("fps_cap")
static func set_fps_cap(fps: int) -> void: _write("fps_cap", clampi(fps, FPS_MIN, FPS_MAX))
static func vsync() -> bool: return _read("vsync")
static func set_vsync(on: bool) -> void: _write("vsync", on)


## The monitor's rate, or 60 when the system does not say.
static func monitor_rate() -> float:
	var r := DisplayServer.screen_get_refresh_rate(DisplayServer.window_get_current_screen())
	return r if r > 0.0 else 60.0


## What the engine's frame limit must be for these options (0 = none).
static func max_fps_for(mode: int, cap: int, refresh: float) -> int:
	match mode:
		Fps.UNLIMITED: return 0
		Fps.MONITOR: return ceili(refresh)
		_: return cap


## Sets the engine's frame limit and V-Sync. The core player calls it when it starts and after a change.
## pace: the LowDelay node of the core player. It takes the limit over when it can, see scripts/core/gfx/low_delay.gd.
static func apply_frame_options(pace: LowDelay = null) -> void:
	if pace and pace.backend() != "" and DisplayServer.get_name() != "headless":
		pace.set_mode(low_delay() as LowDelay.Mode)
		pace.apply(vsync(), max_fps_for(fps_mode(), fps_cap(), monitor_rate()), monitor_rate())
		return
	# With V-Sync the monitor itself is the limit. A second limit at the same rate would make frames late.
	var follow := vsync() and fps_mode() == Fps.MONITOR
	Engine.max_fps = 0 if follow else max_fps_for(fps_mode(), fps_cap(), monitor_rate())
	if DisplayServer.get_name() != "headless":
		DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if vsync() else DisplayServer.VSYNC_DISABLED)


# ---------------------------------------------------------------- graphics
static func graphics() -> int: return _read("graphics")
static func set_graphics(value: int) -> void: _write("graphics", clampi(value, 0, Graphics.size() - 1))
## 0 low (integrated graphics) .. 3 ultra. Shadows, edge smoothing, ambient occlusion.
static func deluxe_quality() -> int: return _read("deluxe_quality")
static func set_deluxe_quality(value: int) -> void: _write("deluxe_quality", clampi(value, 0, QUALITY_NAMES.size() - 1))
## GfxFit may still make Deluxe easier for this PC. false: the player chose.
static func fits_itself() -> bool: return _read("fits_itself")
## Size of the 3D picture in percent, below 100 only when GfxFit found this PC too slow for the full one. Menus and counters
## are always drawn in full size.
static func deluxe_share() -> int: return _read("deluxe_share")
## For GfxFit alone.
static func fit(values: Dictionary) -> void:
	for key: String in values: _write(key, values[key], false)
## Look of the Deluxe scenery: "golden" (evening sun, the normal one), "natural", ... or a mix like "golden, sky=meadow".
## Can be changed while the game runs. deluxe_styles() lists the names, the two favourites first.
static func deluxe_style() -> String: return _read("deluxe_style")
static func set_deluxe_style(value: String) -> void: _write("deluxe_style", value)
static func deluxe_styles() -> PackedStringArray:
	var out := PackedStringArray(["golden", "natural"])
	for name in HdTheme.styles():
		if not name in out:
			out.append(name)
	return out

## How Classic is drawn (ClassicDraw.Look): 0 the exact DS picture, 1 smooth, 2 redrawn.
static func classic_look() -> int: return _read("classic_look")
static func set_classic_look(value: int) -> void: _write("classic_look", clampi(value, 0, 2))
## Classic: true = the level fills a 16:9 window, false = the DS picture (4:3).
static func classic_wide() -> bool: return _read("classic_wide")
static func set_classic_wide(on: bool) -> void: _write("classic_wide", on)
## NVIDIA DLSS for Deluxe: 0 off, 1 DLAA, 2 Quality, 3 Balanced, 4 Performance. Only shown where it works (GfxUpscale.why_not).
static func upscale() -> int: return _read("upscale")
static func set_upscale(value: int) -> void: _write("upscale", clampi(value, 0, 4))
## NVIDIA's neural rendering after DLSS: 0 off, 1..3 = style A, B, C. Needs DLSS, an RTX 50 and the player's own file.
static func neural() -> int: return _read("neural")
static func set_neural(value: int) -> void: _write("neural", clampi(value, 0, 3))
## Ray traced light for Deluxe (HdRtx.Preset): 0 off, 1 ray traced, 2 path traced, 3 maximum. docs/RTX.md
static func rays() -> int: return _read("rays")
static func set_rays(value: int) -> void: _write("rays", clampi(value, 0, 3))


# ---------------------------------------------------------------- screen
static func layout() -> int: return _read("layout")
static func set_layout(value: int) -> void: _write("layout", clampi(value, 0, Layout.size() - 1))
## true: only whole-number scales, every pixel the same size. false: fill the window.
static func sharp() -> bool: return _read("sharp")
static func set_sharp(on: bool) -> void: _write("sharp", on)


# ---------------------------------------------------------------- sound
static func volume() -> float: return _read("volume")
static func set_volume(value: float) -> void: _write("volume", clampf(value, 0.0, 1.0))
## Music and effects apart, 0..10. 10 is exactly the sound of the game.
static func music() -> int: return _read("music")
static func set_music(value: int) -> void: _write("music", clampi(value, 0, 10))
static func effects() -> int: return _read("effects")
static func set_effects(value: int) -> void: _write("effects", clampi(value, 0, 10))
## true: straight to the sound card, about 25 ms less delay. Off until it has been heard on a real device.
static func direct_sound() -> bool: return _read("direct_sound")
static func set_direct_sound(on: bool) -> void: _write("direct_sound", on)


# ---------------------------------------------------------------- input
## The graphics driver's low delay mode (LowDelay.Mode): 0 off, 1 on, 2 on with full card speed. Independent of it, V-Sync
## never lets finished pictures wait in a queue where LowDelay works.
static func low_delay() -> int: return _read("low_delay")
static func set_low_delay(value: int) -> void: _write("low_delay", clampi(value, 0, 2))
## With V-Sync only: wait inside each frame and read the controller as late as possible. Lower delay, but a slow PC
## may miss frames.
static func late_input() -> bool: return _read("late_input")
static func set_late_input(on: bool) -> void: _write("late_input", on)
## How the game follows the buttons (docs/LATENCY.md):
##   0 Smooth: blends the last two pictures. One step (17 ms) later than the DS
##   1 As on the DS: motion between the steps, with the delay of the original
##   2 Run-ahead: shows the step that is happening now, computed with the real game. A press is in the next frame
##   3 Run-ahead + 1: everything one step early, for slow screens. Motion is corrected after a press, which can be seen
const AHEAD_NAMES: Array[String] = ["Smooth", "As on the DS", "Run-ahead", "Run-ahead + 1"]
static func run_ahead() -> int: return _read("run_ahead")
static func set_run_ahead(value: int) -> void: _write("run_ahead", clampi(value, 0, AHEAD_NAMES.size() - 1))
## Use a GameCube adapter that has the WinUSB, libusbK or HID driver.
static func adapter() -> bool: return _read("adapter")
static func set_adapter(on: bool) -> void: _write("adapter", on)
## Give the adapter back to other programs while this window is in the background.
static func share_adapter() -> bool: return _read("share_adapter")
static func set_share_adapter(on: bool) -> void: _write("share_adapter", on)
## Every connected device: [{id, name, kind, player}]. player is 0 for all players, or 1 to 4.
static func devices() -> Array[Dictionary]:
	return CoreInput.shared().describe_devices()
## player: 0 = this device controls whoever has no own device (in the solo game: Mario), 1 to 4 = only that player.
static func set_device_player(id: String, player: int) -> void:
	CoreInput.shared().set_player(id, player)
	changed().emit("devices")


# ---------------------------------------------------------------- game
## Where the player's ROM is. The core needs the whole file, the port's own cache only has parts of it.
static func rom_path() -> String: return _read("rom_path")
static func set_rom_path(file: String) -> void: _write("rom_path", file)


# ---------------------------------------------------------------- storage
static func reset() -> void:
	_values = DEFAULTS.duplicate()
	_values.merge(GfxFit.first_values(), true)
	_save()
	for key: String in DEFAULTS:
		changed().emit(key)


## (Not called "reload": every script already has a function with that name, and it would be called instead.)
static func read_file() -> void:
	_values = DEFAULTS.duplicate()
	var file := ConfigFile.new()
	if file.load(settings_file) != OK:
		var fitting := GfxFit.first_values()
		_values.merge(fitting, true)
		if not fitting.is_empty(): _save()      # so that it is found out and told only once
		return
	for key: String in DEFAULTS:
		var v: Variant = file.get_value(SECTION, key, DEFAULTS[key])
		if typeof(v) == typeof(DEFAULTS[key]):
			_values[key] = v
	# Options of 0.9.1 and older have no "asked". They began with Deluxe in High on every PC, which was too much for some: once
	# everybody starts with Classic, and a small PC gets the settings that a new player has there.
	if not file.has_section_key(SECTION, "asked"):
		_values.graphics = Graphics.CLASSIC
		if _values.fits_itself: _values.merge(GfxFit.first_values(), true)
		_save()
	_values.fps_mode = clampi(_values.fps_mode, 0, Fps.size() - 1)
	_values.layout = clampi(_values.layout, 0, Layout.size() - 1)
	_values.graphics = clampi(_values.graphics, 0, Graphics.size() - 1)
	_values.deluxe_quality = clampi(_values.deluxe_quality, 0, QUALITY_NAMES.size() - 1)
	_values.run_ahead = clampi(_values.run_ahead, 0, AHEAD_NAMES.size() - 1)
	_values.fps_cap = clampi(_values.fps_cap, FPS_MIN, FPS_MAX)
	_values.volume = clampf(_values.volume, 0.0, 1.0)
	_values.classic_look = clampi(_values.classic_look, 0, 2)
	_values.low_delay = clampi(_values.low_delay, 0, 2)
	_values.upscale = clampi(_values.upscale, 0, 4)
	_values.neural = clampi(_values.neural, 0, 3)
	_values.rays = clampi(_values.rays, 0, 3)
	_values.deluxe_share = clampi(_values.deluxe_share, GfxFit.LEAST, 100)


static func _read(key: String) -> Variant:
	if _values.is_empty():
		read_file()
	return _values[key]


static func _write(key: String, value: Variant, chosen := true) -> void:
	if _read(key) == value:
		return
	_values[key] = value
	if chosen and key in CHOSEN:
		_values.fits_itself = false
		_values.deluxe_share = 100
	_save()
	changed().emit(key)


static func _save() -> void:
	DirAccess.make_dir_recursive_absolute(settings_file.get_base_dir())
	var file := ConfigFile.new()
	for key: String in _values:
		file.set_value(SECTION, key, _values[key])
	file.save(settings_file)
