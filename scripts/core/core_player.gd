class_name CorePlayer
extends Control
## Runs the original game (NsmbCore): 60 steps per second, drawing at any rate.
##
## One drawn frame:
##   1. the engine reads the window's events (keyboard, mouse, pads) and calls _process
##   2. CoreStepClock says how many steps are due, usually 0 or 1
##   3. for each step: read every device now, run the step, take its sound
##   4. the newest picture is drawn and shown
## Input delay from this side:
##   - The adapter is read on its own thread. The step uses its newest report.
##   - V-Sync off: a step runs within one drawn frame of its time, so Unlimited or a high limit gives the least delay.
##   - V-Sync on: the picture waits for the monitor, up to one monitor frame. late_input spends that wait before step 3
##     instead of after it.
##   - The original game adds its own delay. That is part of the game and stays.
##
## Start it with start(rom_bytes). With autostart it uses the variable FIXTURE or CoreOptions.rom_path().

signal started
signal stopped(reason: String)
signal crashed(reason: String)     # the game's own process ended. message shows it, restart() starts it again
signal left_game                  # the game has left for its title: the menu takes over. start_file() begins the next one
signal eased(what: String)         # the graphics were made easier for this PC, tell the player
signal menu_requested             # the "menu" action was pressed
signal item_requested             # the "use stored item" action was pressed

## A test core (VD_CORE_EXE) must never write into the player's save.
static var save_file := "user://core/save.bin" if CoreNative.test_core() == "" else "user://core/test_save.bin"

const SAVE_CHECK_STEPS := 60
const START_BIT := 8              # PADB_START
const CLASSIC := 16               # the Classic picture in parts
const PICTURES := 1               # NsmbCore.set_output
const LISTS := 6
const WIDE := 512                 # DS pixels to prepare for wide windows
const RESERVE_USEC := 6000        # late_input: time kept free for drawing

@export var autostart := true
@onready var view: CoreView = %View
@onready var audio: CoreAudio = %Audio
@onready var message: Label = %Message

var rays: HdRtx                    # ray traced light, made when it is switched on
var upscale: GfxUpscale           # NVIDIA DLSS, made when it is switched on
var _upscale_asked := 0
var _upscale_told := 0
static var _upscale_ready := false        # DLSS has been made ready since the program started
var _fit := GfxFit.new()          # makes Deluxe easier on a PC that is too slow for it
var _fed := 0                     # steps that Deluxe has seen since it was switched on
var _shown_place: Node            # scenery of the last picture: with another one nothing of the old may shine through
var deluxe: HdScene               # the Deluxe picture, made when it is first needed
var core: RefCounted
var clock := CoreStepClock.new()
var pace: LowDelay                # waits at the right moment of every frame, so the newest input gets into the picture
var ahead := CoreRunAhead.new()            # the game on its own clock, docs/LATENCY.md. Not active: step() below runs it
var controls := CoreFastControls.new()
var steps_done := 0
var paused := false: set = set_paused
var _running := false
var _warming := false
var _warm_since := 0
const WARM_HOLD_MS := 3000
var _warm_told := -1
var _waits := false
var _left := false
var online := false               # a game with a friend: nothing may stop its time, and it has no save file
var _no_input := false
var _rom := PackedByteArray()
var _slowest := 0.0               # recent time needed for the steps of one frame, in microseconds
var _saved_hash := 0
var online_save := Callable()     # co-op online as the host: gets the 8 KB of the common game when it has saved
var _followed := -1.0             # monitor rate last given to the clock


func _ready() -> void:
	var hint: Control = preload("res://scripts/core/blow_hint.gd").new()
	hint.player = self
	add_child(hint)
	CoreDsOptions.player = self
	pace = LowDelay.new()
	add_child(pace)
	CoreOptions.changed().connect(_on_option)
	view.wide_changed.connect(func() -> void: if core: _choose_picture())
	CoreInput.shared().devices_changed.connect(_on_devices)
	_apply_view_options()
	_apply_options.call_deferred()   # after the start-up code of the older scenes, which sets a frame limit of its own
	if autostart:
		var path := OS.get_environment("FIXTURE")
		if path == "":
			path = CoreOptions.rom_path()
		start(FileAccess.get_file_as_bytes(path) if path != "" else PackedByteArray())


func _exit_tree() -> void:
	stop()
	if upscale: upscale.stop()


func start(rom: PackedByteArray) -> bool:
	stop()
	core = CoreNative.new_core()
	if core == null:
		return _fail(CoreNative.why())
	if rom.is_empty():
		return _fail(tr("Choose your New Super Mario Bros. (USA) ROM first."))
	_saved_hash = 0
	if FileAccess.file_exists(save_file):
		var data := FileAccess.get_file_as_bytes(save_file)
		core.set_save(data)
		_saved_hash = hash(data)
	if not core.load_rom(rom):
		var why: String = core.get_info().error
		return _fail(why if why != "" else tr("This file is not New Super Mario Bros. (USA)."))
	_rom = rom
	_close_deluxe()
	_choose_picture()
	message.hide()
	audio.begin(core)
	clock.reset()
	steps_done = 0
	_left = false
	if FileAccess.file_exists(save_file):
		DirAccess.copy_absolute(save_file, save_file + ".bak")   # the save as it was before this session
	_running = true
	controls.begin(core)
	ahead.begin(core, CoreOptions.run_ahead())
	_hold()
	started.emit()
	return true


## Straight to the world map with one of the three save files. After start(). character: 0 Mario, 1 Luigi, 2 both together.
var deluxe_mode := false          # the game mode with more power-ups, see core/deluxe
func start_file(file: int, character := 0, new_game := false) -> bool:
	if core == null or not core.start_file(file, character + (16 if deluxe_mode else 0), new_game):
		return false
	CoreInput.shared().party = 2 if character == 2 else 1
	_left = false
	clock.reset()
	ahead.begin(core, CoreOptions.run_ahead())   # a new game ends the old clock
	_hold()
	return true


## The minigames for 1 to 4 players, each with a console of his own on this PC. After start(). With one player the records are
## kept in the save file, as on the DS. The matches of several change nothing in it. versus: Mario vs. Luigi for two instead.
func start_minigames(players: int, versus := false) -> bool:
	var luck := randi() & 0x7fffffff
	if core == null or not (core.start_versus(luck) if versus else core.start_minigames(players, luck)):
		return false
	consoles = players
	CoreInput.shared().party = players
	_choose_picture()
	_left = false
	clock.reset()
	ahead.begin(core, CoreOptions.run_ahead())
	_hold()
	return true


## Takes over the core of a room (NetLink.core) whose online game begins. The save file is not read and not written.
## rom: the scenery of Deluxe is built from it. here: how many play at this PC, more than one only in the minigames.
func start_online(from: RefCounted, rom: PackedByteArray, here := 1) -> bool:
	stop()
	_rom = rom
	if from == null:
		return _fail(tr("The online game could not be started."))
	core = from
	online = true
	consoles = here
	CoreInput.shared().party = here
	CoreInput.shared().keep_seats(here > 1)
	_saved_hash = 0
	_close_deluxe()
	_choose_picture()
	message.hide()
	audio.begin(core)
	clock.reset()
	steps_done = 0
	_left = false
	_running = true
	controls.begin(core)
	core.net_command("display 0")     # nobody starts before the graphics of both PCs are ready
	if not ahead.begin(core, CoreOptions.run_ahead()):
		stop()
		return _fail(tr("The online game could not be started."))
	_when_ready()
	started.emit()
	return true


func _when_ready() -> void:
	while _running and online and _warming:
		await get_tree().process_frame
	if _running and online:
		core.net_command("display 1")


func stop() -> void:
	if not _running:
		return
	_running = false
	_write_save()
	audio.end()
	ahead.end()
	core.stop()
	core = null
	online = false
	CoreInput.shared().keep_seats(false)
	_no_input = false


## Starts the same game again, for example after a crash. Continues from the last save data.
func restart() -> bool:
	return start(_rom)


func _crash(reason: String) -> void:
	_running = false
	_write_save()   # what the game had saved before the crash
	audio.end()
	core = null
	message.text = reason + "\n\n" + tr("Press Start or Enter to start it again.")
	message.show()
	crashed.emit(message.text)


func is_running() -> bool:
	return _running


func set_paused(on: bool) -> void:
	if online:            # the common game goes on. Only the own buttons are let go
		_no_input = on
		if view:
			view.release_touch()
		return
	paused = on
	clock.reset()
	_hold()
	if view:
		view.release_touch()


func _process(_delta: float) -> void:
	if not _running and message.visible and not _rom.is_empty():
		if CoreInput.shared().read_pads()[0] & START_BIT:
			restart()
		return
	if not _running or paused or _left:
		return
	if _warming:
		_warm_up()
		if _waits:          # the game stands still. Else it is played on with the DS picture
			return
	if ahead.active:
		_draw_ahead()
		return
	if CoreOptions.late_input() and clock.is_following_monitor() and not pace.is_pacing():
		_wait_for_late_input()
	var due := clock.advance(Time.get_ticks_usec())
	if due == 0:
		_show_deluxe()
		return
	var from := Time.get_ticks_usec()
	for i in due:
		if not step():
			return
	if view.visible:
		view.show_screens(core, deluxe.feed.lists if deluxe and CoreOptions.graphics() == CoreOptions.Graphics.DELUXE else {})
	_slowest = maxf(_slowest * 0.98, Time.get_ticks_usec() - from)
	_show_deluxe()


## One drawn frame while the game runs on its own clock. Nothing here waits for the game.
func _draw_ahead() -> void:
	var input := CoreInput.shared()
	controls.update(input, view.take_touch(), get_window().has_focus() and not _no_input)
	input.read_pads()   # for the actions of the engine side
	if not ahead.frame():
		if not core.get_info().running:
			_crash(core.get_info().error)
		return
	if deluxe:
		deluxe.feed.set_corrections(ahead.steer, ahead.partner)
	if ahead.fresh:
		if deluxe and CoreOptions.graphics() == CoreOptions.Graphics.DELUXE:
			deluxe.step(core)
			_fed += 1
			if rays: rays.step()
			_choose_picture()
		if view.visible:
			view.show_screens(core, deluxe.feed.lists if deluxe and CoreOptions.graphics() == CoreOptions.Graphics.DELUXE else {})
		if core.get_info().left:
			_left = true
			ahead.end()
			_write_save()
			left_game.emit()
			return
	if ahead.steps > 0:
		audio.feed(core)
		var before := steps_done
		steps_done += ahead.steps
		if steps_done / SAVE_CHECK_STEPS != before / SAVE_CHECK_STEPS:
			_write_save()
			_check_monitor()
	_engine_actions(input)
	_show_deluxe()


## One game step with the input of this moment. False when the game has stopped.
func step() -> bool:
	var input := CoreInput.shared()
	var pads := input.read_pads()
	pads[0] |= CoreDsOptions.pad_bits()
	CoreDsOptions.sent()
	pace.note_input()
	core.step(pads, view.take_touch())
	var info: Dictionary = core.get_info()
	if not info.running:
		_crash(info.error)
		return false
	if info.left:
		_left = true
		_write_save()
		left_game.emit()
		return false
	audio.feed(core)
	steps_done += 1
	if deluxe and CoreOptions.graphics() == CoreOptions.Graphics.DELUXE:
		deluxe.step(core)
		_fed += 1
		if rays: rays.step()
		_choose_picture()
	_engine_actions(input)
	if steps_done % SAVE_CHECK_STEPS == 0:
		_write_save()
		_check_monitor()
	return true


func _engine_actions(input: CoreInput) -> void:
	if input.is_front_pressed("graphics"):
		CoreOptions.set_graphics(1 - CoreOptions.graphics())
	if input.is_front_pressed("swap_screens"):
		view.other_screen = not view.other_screen
	if input.is_front_pressed("use_item"):
		item_requested.emit()
	if input.is_front_pressed("menu"):
		menu_requested.emit()


# ---------------------------------------------------------------- Classic or Deluxe
## Deluxe is a 3D scene behind this control. Where it has nothing to show yet (title, map, minigames) the exact DS
## picture is shown, so there is always a picture.
## Several consoles on this PC show the pictures of the DS, one pair for each.
var consoles := 1
func _choose_picture() -> void:
	var wanted := CoreOptions.graphics() == CoreOptions.Graphics.DELUXE and consoles < 2
	if wanted and deluxe == null and DisplayServer.get_name() != "headless":
		deluxe = HdScene.take_early(CoreOptions.deluxe_style())
		if deluxe == null:
			deluxe = HdScene.new()
			deluxe.set_style(CoreOptions.deluxe_style())
		deluxe.visible = true
		add_child(deluxe)
		deluxe.open(_rom)
		deluxe.start()
		_warming = true
		_warm_since = Time.get_ticks_msec()
		_hold()
	if not wanted: _fed = 0
	# After Classic it knows only an old moment (a level left since then, a closing mask): not before it saw the game again
	var ready := wanted and deluxe != null and deluxe.can_show() and not _warming and _fed > 1
	view.visible = not ready
	if deluxe:
		deluxe.visible = ready or _warming
		get_viewport().disable_3d = not deluxe.visible
		_choose_rays(ready)
		_choose_upscale(ready)
	if core:
		var wide := not ready and view.wants_wide()
		var parts := wide or not ready and CoreOptions.classic_look() > 0 and ClassicDraw.available()
		core.set_output((LISTS if wanted and deluxe else 0) | (0 if ready else PICTURES) | (CLASSIC if parts else 0), WIDE if wanted else CoreView.WIDEST if wide else 256 if parts else 0)


## Ray traced light in Deluxe, docs/RTX.md. It looks after areas, styles and characters by itself.
func _choose_rays(ready: bool) -> void:
	var preset := CoreOptions.rays() if ready and HdRtx.possible() else 0
	if preset > 0 and not GfxReady.ask(self, true): preset = 0
	if preset == 0 and rays == null: return
	if rays == null:
		rays = HdRtx.new()
		add_child(rays)
	rays.scene = deluxe
	if rays.preset != preset: rays.preset = preset as HdRtx.Preset


## DLSS in Deluxe. Off, or on a PC that cannot do it, nothing here touches the viewport.
func _choose_upscale(ready: bool) -> void:
	var share := CoreOptions.deluxe_share() / 100.0 if ready else 0.25 if _warming else 1.0     # nobody sees the preparation
	if upscale and upscale.enabled: upscale.keep_scale(share)
	elif get_viewport().scaling_3d_scale != share: get_viewport().scaling_3d_scale = share
	var mode := CoreOptions.upscale() if ready else 0
	if mode == 0 and upscale == null or mode > 0 and (GfxUpscale.is_starting() or GfxUpscale.why_not() != ""):
		return
	if mode > 0 and not GfxReady.ask(self, false): return
	var quality: int = [-1, GfxUpscale.Quality.DLAA, GfxUpscale.Quality.QUALITY, GfxUpscale.Quality.BALANCED, GfxUpscale.Quality.PERFORMANCE][mode]
	if mode > 0 and not _upscale_ready and online:     # nothing that could take the time of a common game
		if _upscale_told != mode: eased.emit(tr("DLSS starts after this online game."))
		_upscale_told = mode
		return
	if mode > 0 and not _upscale_ready:                # the first time NVIDIA's library builds its network, on a thread
		if not GfxUpscale.is_prepared(get_viewport(), quality as GfxUpscale.Quality): return
		_upscale_ready = true
	if upscale == null:
		upscale = GfxUpscale.new()
		get_viewport().size_changed.connect(func() -> void: if upscale: upscale.fit())
	if mode != _upscale_asked:
		_upscale_asked = mode
		upscale.failed = ""        # chosen again: another try
	if upscale.failed != "": return
	upscale.neural = CoreOptions.neural() if CoreOptions.neural() > 0 and GfxUpscale.neural_why_not() == "" else 0
	if mode == 0:
		if upscale.enabled: upscale.stop()
	elif not upscale.enabled or upscale.quality != quality or not upscale.is_for(deluxe.camera_now()):
		upscale.use(get_viewport(), deluxe.camera_now(), quality as GfxUpscale.Quality)
	elif get_viewport().msaa_3d != Viewport.MSAA_DISABLED:
		upscale.keep_msaa(get_viewport().msaa_3d)   # the quality option was changed meanwhile


## The Deluxe picture is on the screen now. While it only gets ready behind the DS picture this is false.
func shows_deluxe() -> bool:
	return deluxe != null and deluxe.visible and not _warming


func _hold() -> void:
	# A game that already runs is never stopped for it, and a small PC needs too long to wait for
	var wait := _warming and steps_done == 0 and not GfxStart.is_small() and Time.get_ticks_msec() - _warm_since < WARM_HOLD_MS
	_waits = wait and not online
	ahead.hold((paused or wait) and not online)


## The graphics card gets everything ready that Deluxe uses. It began behind the menu. If it is not done the game waits a
## moment, and then goes on with the DS picture until Deluxe is there. Only the very first time ever this can take long.
func _warm_up() -> void:
	if deluxe and deluxe.warm_up():
		var part := int(deluxe.warm_up_progress() * 4.0)
		if Time.get_ticks_msec() - _warm_since > 1500 and part > _warm_told and part < 4:      # once at the start, then at 25, 50 and 75 %
			_warm_told = part
			eased.emit(tr("Deluxe is getting ready, you can play on: %d %%") % (part * 25) if part > 0 else tr("Deluxe is getting ready, you can play on meanwhile."))
		_hold()
		return
	_warming = false
	_warm_told = -1
	clock.reset()
	_hold()
	_choose_picture()


func _show_deluxe() -> void:
	if deluxe and deluxe.visible and not _warming:
		deluxe.show_moment(ahead.share if ahead.active else clock.alpha, size)
		if deluxe.world != _shown_place:
			_shown_place = deluxe.world
			_fit.rest()
			if upscale: upscale.reset()
		var made_easier := "" if paused else _fit.watch(get_viewport())
		if made_easier != "": eased.emit(tr(made_easier))
		if rays: rays.show_moment(ahead.share if ahead.active else clock.alpha)


func _close_deluxe() -> void:
	# The window's picture settings go back to what they were, for the menu and for the next game.
	_fed = 0
	if rays: rays.preset = HdRtx.Preset.OFF
	if upscale: upscale.stop()
	if is_inside_tree(): get_viewport().scaling_3d_scale = 1.0
	_fit.stop()
	if deluxe:
		deluxe.queue_free()
		deluxe = null
	_warming = false


func _wait_for_late_input() -> void:
	var frame := 1000000.0 / CoreOptions.monitor_rate()
	var wait := int(frame - _slowest - RESERVE_USEC)
	if wait > 500:
		OS.delay_usec(wait)
		DisplayServer.process_events()   # what was pressed during the wait


func _input(event: InputEvent) -> void:
	if _running and not paused:
		CoreInput.shared().note_event(event)


func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT and view:
		view.release_touch()
	elif what == NOTIFICATION_WM_CLOSE_REQUEST:
		stop()


func _apply_options() -> void:
	CoreOptions.apply_frame_options(pace)
	_followed = -1.0
	_check_monitor()
	_apply_view_options()


## Follows the monitor only when it really sets the pace, whoever changed V-Sync or the frame limit last.
func _check_monitor() -> void:
	var rate := 0.0
	if DisplayServer.get_name() != "headless" and DisplayServer.window_get_vsync_mode() != DisplayServer.VSYNC_DISABLED:
		rate = CoreOptions.monitor_rate()
		if Engine.max_fps > 0 and Engine.max_fps < rate - 1.0:
			rate = 0.0
	if rate != _followed:
		_followed = rate
		clock.follow_monitor(rate)
		ahead.clock.follow_monitor(rate)


func _apply_view_options() -> void:
	view.layout = CoreOptions.layout() as CoreOptions.Layout
	view.sharp = CoreOptions.sharp()
	if core:
		_choose_picture()
		if deluxe:
			deluxe.set_quality(CoreOptions.deluxe_quality())
			deluxe.set_style(CoreOptions.deluxe_style())
	view.queue_redraw()
	audio.set_level(CoreOptions.volume())


func _on_option(key: String) -> void:
	if key == "run_ahead" and ahead.active:
		ahead.set_show(CoreOptions.run_ahead())
	if key == "music" or key == "effects":
		CoreAudio.set_levels(core)
		ahead.resend()
	_apply_options()


func _on_devices() -> void:
	view.release_touch()


func _write_save() -> void:
	if online and not online_save.is_valid():
		return
	var data: PackedByteArray = core.get_save()
	if data.is_empty() or hash(data) == _saved_hash:
		return
	if online:
		_saved_hash = hash(data)
		online_save.call(data)
		return
	DirAccess.make_dir_recursive_absolute(save_file.get_base_dir())
	var f := FileAccess.open(save_file + ".tmp", FileAccess.WRITE)
	if f == null:
		return
	f.store_buffer(data)
	f.close()
	if DirAccess.rename_absolute(save_file + ".tmp", save_file) == OK:
		_saved_hash = hash(data)


func _fail(reason: String) -> bool:
	core = null
	message.text = reason
	message.show()
	stopped.emit(reason)
	return false
