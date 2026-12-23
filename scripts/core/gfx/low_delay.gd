class_name LowDelay
extends Node
## The graphics driver's low delay mode: NVIDIA Reflex, AMD Anti-Lag 2, Intel Xe Low Latency, or a plain mode for every
## other card (core/ext/nv/low_delay.h).
##
## Add one of these to the tree and call set_mode(). It waits at the end of every drawn frame, after the picture was handed
## over and directly before the engine reads the keyboard, mouse and pads. Then the newest input goes into the next picture
## and no finished picture waits in a queue.
##
## Only one thing may set the pace. As long as mode() is not OFF this node does: it takes the frame limit over from
## Engine.max_fps, and CorePlayer's late_input wait must be off (is_pacing() says so). When something else has to pace, for
## example a run-ahead that needs its own timing, set `pace = false`: the markers and measurements go on, the wait does not.

enum Mode { OFF, ON, BOOST }
const NAMES := {"nvidia": "NVIDIA Reflex", "amd": "AMD Anti-Lag 2", "intel": "Intel Xe Low Latency", "generic": "Low delay", "": ""}
enum Mark { SIMULATION_START, SIMULATION_END, SUBMIT_START, SUBMIT_END, PRESENT_START, PRESENT_END, INPUT, FLASH, PING }

var pace := true: set = set_pace
var limit := 0: set = set_limit    # pictures per second, 0 = none
var sync := false: set = set_sync  # V-Sync without a queue: each picture starts just in time for the monitor's next refresh
var slept := 0                     # microseconds of the last wait
var _native: RefCounted
var _backend := ""
var _mode := Mode.OFF
var _why := ""
var _noted := false


## generic: use the plain mode even if the driver has a better one (for comparing).
func _init(generic := false) -> void:
	if not GfxNative.available():
		_why = GfxNative.why()
		return
	_native = ClassDB.instantiate(&"NsmbLowDelay")
	_backend = _native.open(GfxNative.device(), GfxNative.queue(), generic, GfxNative.is_vulkan())
	_why = _native.why()


func _ready() -> void:
	process_priority = -1000   # before everything that reads input
	RenderingServer.frame_pre_draw.connect(_before_draw)
	RenderingServer.frame_post_draw.connect(_after_draw)


func _exit_tree() -> void:
	if _native: _native.close()
	_native = null


## "nvidia", "amd", "intel", "generic" or "" (nothing possible).
func backend() -> String: return _backend
func display_name() -> String: return NAMES[_backend]
func why() -> String: return _why
func mode() -> Mode: return _mode
func is_pacing() -> bool: return pace and (_mode != Mode.OFF or sync) and _backend != ""


func set_mode(value: Mode) -> void:
	_mode = value if _backend != "" else Mode.OFF
	_apply()


func set_limit(fps: int) -> void:
	limit = fps
	_apply()


func set_pace(on: bool) -> void:
	pace = on
	_apply()


## For V-Sync on a monitor with a fixed refresh rate. Stays false when Windows does not tell when the refresh happens.
func set_sync(on: bool) -> void:
	sync = _native != null and _native.set_sync(on, _window()) and on
	if not on: _apply()


## Measures when the monitor shows a picture (times().seen) without changing the pace.
func observe() -> void:
	if _native and not sync: _native.set_sync(false, _window())


func _window() -> int:
	return DisplayServer.window_get_native_handle(DisplayServer.WINDOW_HANDLE, get_window().get_window_id() if is_inside_tree() else 0)


## Everything about pace in one call, for the player's options. Call it at the start and after a change.
##   vsync off  the picture is shown at once, with a tear line. The limit is the player's own.
##   vsync on   never lets pictures queue up: G-Sync or FreeSync (known on NVIDIA cards) gets a limit just below the
##              refresh rate, any other monitor gets sync. A plain V-Sync would show every picture 2 to 3 refreshes late.
func apply(vsync: bool, fps_limit: int, refresh: float) -> void:
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if vsync else DisplayServer.VSYNC_DISABLED)
	var below := fps_limit > 0 and fps_limit < refresh - 0.5
	if not vsync or below:
		sync = false
		limit = fps_limit
	elif report().get("vrr", false):
		sync = false
		limit = vrr_limit(refresh)
	else:
		limit = 0
		sync = true
		if not sync: limit = vrr_limit(refresh)   # no refresh times: rather repeat a picture now and then than queue them


## Limit for a monitor with a variable refresh rate: 138 at 144 Hz, 224 at 240 Hz. The higher the rate, the smaller the
## time between two pictures and the more room the timing needs. The same formula as NVIDIA's own automatic limit.
static func vrr_limit(refresh: float) -> int:
	return maxi(floori(refresh - refresh * refresh / 3600.0), 30)


## Medians in microseconds: total (devices read until the card has finished the picture) and its parts. NVIDIA only.
func report() -> Dictionary:
	return _native.report() if _native else {}


## Marks that an input was used, see Mark.
func mark(what: Mark) -> void:
	if _native: _native.mark(what)


func _apply() -> void:
	if _native:
		_native.set_mode(_mode if pace else Mode.OFF, 1000000 / limit if limit > 0 and is_pacing() else 0)
		if sync: _native.set_sync(pace, _window())
	Engine.max_fps = 0 if is_pacing() else limit


## Our own measurement for every card, in microseconds: from reading the devices until the card has finished the picture
## with that input: {count, median, p99, sleep}. With sync or after observe() also refresh (time between two refreshes), seen
## (until the monitor begins to show it, at the earliest) and missed. The monitor's own delay comes on top.
func times(restart := false) -> Dictionary:
	return _native.times(restart) if _native else {}


## Call where the devices are read for a game step. Without a call every drawn frame counts as reading them.
func note_input() -> void:
	if _native:
		_native.note_input()
		_native.mark(Mark.INPUT)
	_noted = true


func _process(_delta: float) -> void:
	if _native == null: return
	if not is_pacing(): _native.mark(Mark.SIMULATION_START)   # the engine's own frame limit waits after _after_draw
	if not _noted: _native.note_input()


func _before_draw() -> void:
	if _native == null: return
	_native.mark(Mark.SIMULATION_END)
	_native.mark(Mark.SUBMIT_START)
	# The engine gives the card all of its work in one piece, directly before it shows the picture, and tells nobody in
	# between. So the work of the frame counts as part of the hand-over in the driver's report.
	_native.mark(Mark.SUBMIT_END)
	_native.mark(Mark.PRESENT_START)


func _after_draw() -> void:
	if _native == null: return
	_native.mark(Mark.PRESENT_END)
	_native.note_shown()
	slept = _native.wait()
	if is_pacing(): _native.mark(Mark.SIMULATION_START)
