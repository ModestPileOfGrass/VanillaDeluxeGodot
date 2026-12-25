class_name UiApp
extends Control
## Root of the program (scenes/ui/main.tscn): start-up, mode choice, options, the menu over the game, and the running game
## below them. The game itself is the runner of scripts/core, reached through a GameSource.

const TOAST := 2.6                  # seconds

var stack: Array[UiScreen] = []
var view := PlayView.new()
var nav := UiNav.new()
var bug := BugReport.new()
var mode_now := ""
var _again := Callable()           # starts the same game again after a crash
var online_with: NetProvider        # set while an online game runs
var online_game := ""
var online_file := -1             # co-op online as the host: the file that keeps the progress
var make_source := Callable()       # replaces the real game in tests: returns a GameSource
var make_providers := Callable()    # replaces the online services in tests: returns an Array of NetProvider
var picker := Callable()            # replaces the file picker in tests: (kind, callback)
var quit_call := Callable()         # replaces quitting in tests
var skip_start := false
var _toast := ""
var _toast_t := 0.0
var _toast_view := Control.new()
var egg := UiEgg.new()              # a secret of the main menu
var _wait_release := false          # buttons that closed a menu must be let go before the game sees any
var _dialog: FileDialog
var _extra := 0                     # extra buttons held in the last frame
var _prompt_kind := ""
var _pads := {}                     # controllers that were used since they were plugged in: id -> name


func _ready() -> void:
	GfxShaders.lay_out()
	UiWork.stop = false
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	process_mode = Node.PROCESS_MODE_ALWAYS
	var w := get_window()
	w.content_scale_mode = Window.CONTENT_SCALE_MODE_DISABLED     # the UI does its own whole-number scaling
	# This screen handles dropped files itself, on a worker thread and with clear messages.
	if w.files_dropped.is_connected(RomStore._on_files_dropped):
		w.files_dropped.disconnect(RomStore._on_files_dropped)
	w.files_dropped.connect(_dropped)
	CoreInput.shared().devices_changed.connect(_devices_changed)
	UiSettings.listeners.append(_setting_changed)
	view.visible = false
	add_child(view)
	add_child(bug)
	_toast_view.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_toast_view.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_toast_view.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	_toast_view.z_index = 10
	_toast_view.draw.connect(_draw_toast)
	add_child(_toast_view)
	add_child(egg)
	if not skip_start:
		_begin.call_deferred()


func _exit_tree() -> void:
	if CoreInput.shared().devices_changed.is_connected(_devices_changed):
		CoreInput.shared().devices_changed.disconnect(_devices_changed)
	UiWork.finish_all()
	UiSettings.listeners.erase(_setting_changed)


## Runs after the older start-up code of the project, which sets a window and a frame limit of its own.
func _begin() -> void:
	UiSettings.owns_window = get_tree().current_scene == self
	GfxStart.settle()
	UiSettings.apply()
	resized.connect(_cursor)
	_cursor()
	if CoreNative.test_core() != "":
		SaveVault.folder = "user://test_saves"       # a test core never touches the player's saves
	first_screen()
	var kept := get_node_or_null("/root/VdReport")
	if kept and kept.unclean:
		toast(UiText.t("bug.last"))


## The mouse pointer is a hand, as a real system pointer, so it has no delay.
func _cursor() -> void:
	if DisplayServer.get_name() == "headless":
		return
	var img := MenuIcons.image("hand", clampi(roundi(size.y / 24.0), 24, 96))
	Input.set_custom_mouse_cursor(ImageTexture.create_from_image(img), Input.CURSOR_ARROW, Vector2(img.get_size()) * Vector2(0.36, 0.06))


func first_screen() -> void:
	if not RomCheck.remembered():
		show_only(FirstStart.new())
		if OS.has_feature("template"):       # a ROM beside the program is taken without a question
			var beside := OS.get_executable_path().get_base_dir()
			var found := Array(DirAccess.get_files_at(beside)).filter(func(f: String) -> bool: return f.get_extension().to_lower() == "nds")
			if found.size() == 1:
				(top() as FirstStart).take_path(beside.path_join(found[0]))
		return
	UiSound.start(self)
	var last := UiSettings.mode()
	if UiSettings.num("boot") == 1 and last != "" and (last != "deluxe" or MainMenu.DELUXE_READY):
		start_file(last, UiSettings.num("file"), UiSettings.num("who"))
	else:
		show_only(MainMenu.new())


func rom_ready() -> void:
	if view.game:
		_close_game()      # it was running with the old file
	show_only(MainMenu.new())


# --- Screens ------------------------------------------------------------------------------------

func top() -> UiScreen:
	return stack[stack.size() - 1] if stack.size() > 0 else null


func push(s: UiScreen) -> void:
	s.app = self
	stack.append(s)
	add_child(s)
	move_child(_toast_view, -1)
	if egg.get_parent() == self: move_child(egg, -1)
	_show_stack()


func pop() -> void:
	if stack.is_empty():
		return
	_drop_top()
	_prompt_kind = ""         # bindings may have changed
	if stack.is_empty():
		_back_to_game()
	else:
		top().opened()
	_show_stack()


func _drop_top() -> void:
	var s: UiScreen = stack.pop_back()
	remove_child(s)
	s.queue_free()


func _drop_all() -> void:
	while stack.size() > 0:
		_drop_top()


func show_only(s: UiScreen) -> void:
	_drop_all()
	push(s)
	if s is MainMenu: GfxUpscale.begin_early()
	if s is MainMenu and view.game == null and not _greet():
		_prepare_deluxe()


func _prepare_deluxe() -> void:
	if view.game == null and UiSettings.num("graphics") == 1:
		HdScene.begin_early(self, CoreOptions.deluxe_style())


var _greeted := false

## In the main menu, once Deluxe is wanted: one line about what was chosen for this PC, and the faster way to draw as an offer.
## True while it asks. Deluxe is prepared only after the answer: a program that is still making shaders cannot end in
## time, is ended by force (package/report.gd), and then would not start again.
func _greet() -> bool:
	if UiSettings.num("graphics") != 1:       # Classic runs well everywhere: nothing to say before Deluxe is wanted
		return false
	var line := GfxFit.greeting()
	if _greeted or not GfxStart.would_help():
		if line != "": toast(tr(line))
		return false
	_greeted = true
	push(AskScreen.choose(tr("Deluxe can be drawn faster on this PC after a restart.") + "\n" + tr("Restart now for a faster picture?"), [
		[tr("Restart Now"), Color8(70, 180, 40), func(): GfxStart.again(get_tree())],
		[tr("Later"), Color8(40, 120, 220), _prepare_deluxe]], 1))
	return true


## A screen without its own wallpaper (a question, the menu over the game) keeps what is below it visible.
func _show_stack() -> void:
	var on := true
	for k in range(stack.size() - 1, -1, -1):
		stack[k].visible = on
		if stack[k].wall:
			on = false
	view.visible = on and view.game != null
	view.hud.visible = stack.is_empty()


func toast(text: String) -> void:
	_toast = text
	_toast_t = TOAST
	_toast_view.queue_redraw()


func quit() -> void:
	UiSettings.save_file()
	if view.game:
		view.game.stop()
	if quit_call.is_valid():
		quit_call.call()
	else:
		get_tree().quit()


# --- Game ---------------------------------------------------------------------------------------

func game_running() -> bool:
	return view.game != null


## Starts file 0 to 2 of a game with Mario (0) or Luigi (1), straight to the world map when the core can do that.
func start_file(mode: String, file: int, player: int) -> void:
	UiSettings.put("file", file)
	UiSettings.put("who", player)
	play_mode(mode)
	if view.game and not view.game.open_file(file, player):
		toast(UiText.t("hud.own_menu") % (file + 1))


## The minigames, alone or with up to 4 players on this PC.
func start_minigames(players: int) -> void:
	play_mode("vanilla")
	if view.game == null:
		return
	if not view.game.open_minigames(players):
		leave_game()
		push(AskScreen.tell(UiText.t("hud.nostart")))
		return
	_again = start_minigames.bind(players)
	view.open(view.game)
	if players > 1:
		toast(UiText.t("mini.start"))


## Mario vs. Luigi for two on this PC.
func start_versus() -> void:
	play_mode("vanilla")
	if view.game == null:
		return
	if not view.game.open_versus():
		leave_game()
		push(AskScreen.tell(UiText.t("hud.nostart")))
		return
	_again = start_versus
	view.open(view.game)


## Starts the game at its own title screen.
func play_mode(mode: String) -> void:
	var g: GameSource = make_source.call() if make_source.is_valid() else RunnerSource.new()
	g.online = online_with
	g.online_file = online_file if online_with else -1
	var problem := g.start(mode, RomCheck.keep_path, self)
	if problem != "":
		if stack.is_empty():
			show_only(MainMenu.new())
		push(AskScreen.tell(UiText.t("hud.nostart") + "\n" + problem))
		return
	g.on_crash = _crashed.call_deferred
	g.on_note = toast
	mode_now = mode
	UiSettings.put("mode", mode)
	UiSettings.save_file()
	_again = play_mode.bind(mode)
	view.open(g)
	_drop_all()
	_back_to_game()
	_show_stack()


## Everybody in the room was told to begin. The game source gets the provider before it starts.
func start_online(provider: NetProvider, game: String, file := -1) -> void:
	online_with = provider
	online_game = game
	online_file = file
	play_mode("deluxe" if game == "coop" and provider.settings.get("deluxe", false) else "vanilla")


## Classic or Deluxe graphics, from the options, the menu over the game or the key.
func switch_graphics() -> void:
	UiSettings.put("graphics", 1 - UiSettings.num("graphics"))
	UiSettings.save_file()
	UiSound.play("cursor")
	toast(UiText.t("opt.graphics") + ": " + UiText.t(["opt.graphics.classic", "opt.graphics.deluxe"][UiSettings.num("graphics")]))


func open_menu() -> void:
	if view.game == null or stack.size() > 0:
		return
	view.game.set_paused(true)
	view.mouse_down = false
	UiSound.play("pause")
	push(PauseScreen.new())


## The bug report screen, over whatever is shown now. The game stands still meanwhile.
func report_bug() -> void:
	if top() is ReportScreen:
		return
	var here := where_now()
	var shot := BugReport.picture(get_viewport())
	if view.game and stack.is_empty():
		view.game.set_paused(true)
		view.mouse_down = false
	UiSound.play("pause")
	push(ReportScreen.make(shot, here))


## Where the player is, in one line for a bug report.
func where_now() -> String:
	var out := "menu" if stack.size() < 2 and view.game == null else ""
	if view.game:
		out = "%s, %s, World %d, course %d, area %s, player %s, time %d, step %s" % [mode_now, view.st.scene, view.st.world, view.st.node,
			str(view.st.keys.get("area", "?")), ["Mario", "Luigi"][clampi(view.st.character, 0, 1)], view.st.time, str(view.st.keys.get("step", "?"))]
	out += " | %d pictures a second, quality %s, size %d %%, scale %d %%, %s" % [Engine.get_frames_per_second(), CoreOptions.QUALITY_NAMES[CoreOptions.deluxe_quality()], CoreOptions.deluxe_share(),
		roundi(get_viewport().scaling_3d_scale * 100.0), RenderingServer.get_current_rendering_method()]
	return "%s | graphics %s, style %s, window %s, online %s, controllers: %s" % [out, ["Classic", "Deluxe"][clampi(UiSettings.num("graphics"), 0, 1)],
		str(CoreOptions.deluxe_style()), str(get_window().size), online_game if online_with else "no",
		", ".join(CoreInput.shared().devices.map(func(c: CoreDevice) -> String: return c.name))]


func resume() -> void:
	_drop_all()
	_back_to_game()
	_show_stack()


func _back_to_game() -> void:
	# The game goes on when the button that closed the menu is let go, so that button does nothing in it.
	_wait_release = nav.anything_held()
	if view.game and not _wait_release:
		view.game.set_paused(false)


func leave_game() -> void:
	_close_game()
	show_only(MainMenu.at_state(MainMenu.S.GAME))


## The save on disk was just replaced: start again with it.
func restart_game() -> void:
	view.game.stop(false)
	view.game = null
	play_mode(mode_now)


## The game's own process ended. The window stays, and the last save is on disk.
func _crashed(why: String) -> void:
	if view.game == null:
		return
	_drop_all()
	push(AskScreen.choose((why + "\n" if why != "" else "") + UiText.t("crash.saved"), [
		[UiText.t("crash.again"), Color8(70, 180, 40), func(): _close_game(); _again.call()],
		[UiText.t("crash.menu"), Color8(40, 120, 220), leave_game]], 0, UiText.t("crash.head")))


func _close_game() -> void:
	CoreMic.shared().close()
	if online_with:
		online_with.leave()
		online_with = null
	if view.game:
		view.game.stop()
	view.game = null
	view.st.scene = "none"


## The runner is a child of this node, so it steps after this function and before PlayView collects the pictures.
func _process(delta: float) -> void:
	_read_pads()
	if not egg.faces.is_empty() and not top() is MainMenu: egg.clear()
	if view.game and stack.is_empty():
		var held := 0
		for d in CoreInput.shared().devices: held |= d.read_actions()
		if egg.watch(held):
			UiEgg.walters = not UiEgg.walters
			toast("Walter!" if UiEgg.walters else "Mushrooms are back")
	_steps(nav.tick(delta), true)
	if view.game:
		if _wait_release and not nav.anything_held():
			_wait_release = false
			if stack.is_empty():
				view.game.set_paused(false)
		view.step(delta, stack.is_empty() and not _wait_release)
		if online_with and online_with.link:
			online_with.playing()
		var match_now: Dictionary = online_with.link.status().get("game", {}) if online_with and online_with.link else {}
		if match_now.get("state", "") == "ended":  # the friend left or the connection is lost: say why, never just stop
			var why: String = match_now.message
			leave_game()
			push(AskScreen.tell(why))
		elif view.game.state().get("left", 0):      # quit on the map, game over or the end of the credits
			leave_game()
	if _toast_t > 0.0:
		_toast_t -= delta
		_toast_view.queue_redraw()


# --- Input --------------------------------------------------------------------------------------

func _steps(list: Array[StringName], repeat: bool) -> void:
	for a in list:
		if top():
			if top() is MainMenu and not repeat and _secret(a): continue
			top().nav(a, repeat)
		elif view.game and view.hud.picking >= 0:
			view.nav(a)


## Buttons of the main menu for the secret. True when the press belongs to it. The faces leave when a game starts.
func _secret(a: StringName) -> bool:
	var b := &"b" if a == &"back" or a == &"alt" and UiNav.device == "nintendo" else &"a" if a == &"accept" else a
	var mine := egg.waits() and b in [&"a", &"b"]
	var who := egg.press(b)
	if who != "":
		egg.send(who == "walter")
		UiSound.play("decide")
	return mine


func _input(e: InputEvent) -> void:
	if e is InputEventKey and e.pressed and not e.echo and e.physical_keycode in [KEY_A, KEY_B] and top() is MainMenu and egg.waits():
		_secret(&"accept" if e.physical_keycode == KEY_A else &"back")      # the letters themselves, although A is Left here
		get_viewport().set_input_as_handled()
		return
	if e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_LEFT and top() is MainMenu and egg.click(e.position):
		UiSound.play("cursor")
		get_viewport().set_input_as_handled()
		return
	if e is InputEventKey and e.physical_keycode == KEY_F1:
		if e.pressed and not e.echo:
			report_bug()
		get_viewport().set_input_as_handled()
		return
	if e is InputEventKey and e.physical_keycode == KEY_F8 and e.pressed and not e.echo:
		switch_graphics()
		return
	if e is InputEventKey and e.pressed and not e.echo and (e.physical_keycode == KEY_F11 or (e.keycode == KEY_ENTER and e.alt_pressed)):
		UiSettings.put("window", 2 if UiSettings.num("window") < 2 else 0)
		UiSettings.save_file()
		if top() is MainMenu:
			(top() as MainMenu)._build()
		get_viewport().set_input_as_handled()
		return
	if top() and top().grab(e):
		nav.event(e)      # only to know what is held
		get_viewport().set_input_as_handled()
		return
	if e is InputEventMouse:
		_mouse(e)
		return
	var list := nav.event(e)
	if e is InputEventKey or e is InputEventJoypadButton:
		if e.is_pressed() and Input.mouse_mode == Input.MOUSE_MODE_VISIBLE:
			Input.mouse_mode = Input.MOUSE_MODE_HIDDEN
	_steps(list, false)
	if top():
		get_viewport().set_input_as_handled()


## Controllers and bindings of scripts/core: GameCube adapters in menus, and the three extra buttons in the game.
func _read_pads() -> void:
	CoreInput.shared().poll()
	for d in CoreInput.shared().devices:
		if d.kind != CoreNames.KEYBOARD and not _pads.has(d.id) and d.read_actions() != 0:
			_pads[d.id] = d.name
	_steps(nav.feed_bits(UiPads.menu_bits()), false)
	var kind := UiNav.picture_kind()
	if kind != _prompt_kind:
		_prompt_kind = kind
		UiPrompt.override = UiPads.words(kind)
	if view.game == null or stack.size() > 0:
		_extra = 15        # what is held while a menu closes does nothing yet
		return
	var many := view.many.visible
	if many:
		view.hands = UiPads.hands(view.many.players())
	var now := UiPads.held(view.sub_visible() or many, view.st.a_touches()) & (UiPads.MENU if many else -1)
	if _wait_release:
		_extra &= now
		return
	view.stick = UiPads.stick(view.st.sub == "touch")
	var down := now & ~_extra
	var up := _extra & ~now
	_extra = now
	if down & UiPads.MENU and view.hud.picking < 0:
		open_menu()
		return
	if down & UiPads.TOUCH:
		if view.hud.picking >= 0:
			view.pick(false)
		else:
			view.touch_button(true)
	elif up & UiPads.TOUCH:
		view.touch_button(false)
	if down & UiPads.TOUCH_2:
		if view.hud.picking >= 0:
			view.pick(false)
		else:
			view.touch_button(true, 1)
	elif up & UiPads.TOUCH_2:
		view.touch_button(false)
	if down & UiPads.PEEK and view.hud.picking < 0:
		_peek()


## A controller that somebody plays with is gone: the game stops until it is back or another one is used.
func _devices_changed() -> void:
	for id: String in _pads.keys():
		if CoreInput.shared().find(id):
			continue
		var name: String = _pads[id]
		_pads.erase(id)
		nav.clear()            # what it held is not held any more
		if view.game and not (online_with and view.many.visible):       # the others at this PC play on: the match does not wait
			open_menu()
		toast(UiText.t("pad.gone") % name)


## Shows the original bottom screen on request. In minigames, where it is always there, the button changes its size.
func _peek() -> void:
	if view.st.sub == "touch":
		UiSettings.put("touch", (UiSettings.num("touch") + 1) % 3)
	else:
		view.peek = not view.peek
		view.refresh()
	UiSound.play("cursor")


func _mouse(e: InputEventMouse) -> void:
	if e is InputEventMouseMotion:
		if e.relative.length_squared() < 0.5:
			return
		UiNav.device = "mouse"
		if Input.mouse_mode == Input.MOUSE_MODE_HIDDEN:
			Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
		if top():
			top().mouse_move(e.position)
		elif view.game:
			view.set_mouse(e.position)
		return
	var b := e as InputEventMouseButton
	if b == null:
		return
	UiNav.device = "mouse"
	if top():
		if b.button_index == MOUSE_BUTTON_LEFT:
			if b.pressed:
				top().mouse_down(b.position)
			else:
				top().mouse_up()
		elif b.pressed and b.button_index == MOUSE_BUTTON_RIGHT:
			top().nav(&"back")
		elif b.pressed and b.button_index in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN]:
			top().mouse_wheel(-1 if b.button_index == MOUSE_BUTTON_WHEEL_UP else 1)
	elif view.game and b.button_index == MOUSE_BUTTON_LEFT:
		view.click(b.position, b.pressed)


# --- Files --------------------------------------------------------------------------------------

func _dropped(files: PackedStringArray) -> void:
	if files.is_empty():
		return
	var s := top()
	if s is FirstStart:
		s.dropped(files)
	elif s is MainMenu and files[0].get_extension().to_lower() == "sav":
		s.import_path(files[0])


## The system file picker, the only window of the operating system the UI opens.
func pick_file(kind: String, done: Callable) -> void:
	if picker.is_valid():
		picker.call(kind, done)
		return
	if not UiNav.device in ["keys", "mouse"]:       # Windows' own window cannot be used with a controller
		push(PickScreen.make(kind, done))
		return
	if _dialog:
		_dialog.queue_free()
	_dialog = FileDialog.new()
	_dialog.access = FileDialog.ACCESS_FILESYSTEM
	_dialog.use_native_dialog = true
	_dialog.file_mode = {"save_out": FileDialog.FILE_MODE_SAVE_FILE, "wii": FileDialog.FILE_MODE_OPEN_DIR}.get(kind, FileDialog.FILE_MODE_OPEN_FILE)
	if kind != "wii":
		_dialog.filters = PackedStringArray([{"rom": "*.nds,*.zip", "zip": "*.zip"}.get(kind, "*.sav")])
	if kind == "save_out":
		_dialog.current_file = "New Super Mario Bros.sav"
	_dialog.file_selected.connect(func(p: String): done.call(p))
	_dialog.dir_selected.connect(func(p: String): done.call(p))
	add_child(_dialog)
	_dialog.popup_centered_ratio(0.6)


# --- Rest ---------------------------------------------------------------------------------------

func _setting_changed(_key: String) -> void:
	view.arrange()


func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT:
		nav.clear()
		AudioServer.set_bus_mute(0, UiSettings.num("mute") == 1)
	elif what == NOTIFICATION_APPLICATION_FOCUS_IN:
		AudioServer.set_bus_mute(0, false)
	elif what == NOTIFICATION_WM_CLOSE_REQUEST:
		UiSettings.save_file()


## Short message in the upper band: comes down, stays a moment and goes up again.
func _draw_toast() -> void:
	if _toast_t <= 0.0:
		return
	var d := MenuDraw.on(_toast_view, UiScreen.scale_for(size))
	var v := size / d.k
	var w := minf(MenuDraw.text_size(_toast, 0.4).x + 60.0, v.x - 80.0)
	var t := UiScreen.ease_out(minf(TOAST - _toast_t, _toast_t) / 0.2)
	d.alpha = t
	d.info(_toast, Rect2((v.x - w) / 2.0, lerpf(-60.0, 6.0, t), w, 42), 0.4, MenuDraw.GOLD)
