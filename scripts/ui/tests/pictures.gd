extends Node
## Draws the screens with the real renderer and saves the pictures outside the project.
## Environment: VD_OUT folder for the pictures, VD_ROM the ROM, VD_SIZE "1920x1080" (several with commas),
## VD_ONLY starts of picture names (several with commas). Uses the made-up game, never the player's own data.
## VD_PLAY: a PNG of a real game frame for the pictures with the HUD.

var out := OS.get_environment("VD_OUT")
var only := OS.get_environment("VD_ONLY").split(",", false)
var port: SubViewport
var app: UiApp
var tag := ""


func _ready() -> void:
	if out == "" or OS.get_environment("VD_ROM") == "":
		print("Set VD_OUT and VD_ROM")
		get_tree().quit(1)
		return
	var base := out + "/user"
	UiSettings.path = base + "/settings.json"
	RomCheck.keep_path = base + "/nsmb.nds"
	SaveVault.folder = base + "/saves"
	DirAccess.make_dir_recursive_absolute(base)
	if not RomStore.is_ready():
		RomStore.load_rom_path(OS.get_environment("VD_ROM"))
	for s in OS.get_environment("VD_SIZE").split(",", false) if OS.get_environment("VD_SIZE") != "" else ["1920x1080"]:
		tag = s
		await _all(Vector2i(int(s.get_slice("x", 0)), int(s.get_slice("x", 1))))
	get_tree().quit()


func _want(name: String) -> bool:
	return only.is_empty() or Array(only).any(func(o): return name.begins_with(o))


func _fresh(size: Vector2i, scene := "", wide := false) -> void:
	if port:
		port.queue_free()
	UiSettings.values = UiSettings.DEFAULTS.duplicate()
	CoreOptions.settings_file = out + "/user/core_options.cfg"
	port = SubViewport.new()
	port.size = size
	port.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	add_child(port)
	app = UiApp.new()
	app.skip_start = true
	port.add_child(app)
	UiNav.device = "xbox"
	if scene != "":
		var g := FakeGame.new(scene, wide)
		g.auto = false
		app.make_source = func(): return g
		app.play_mode("vanilla")


func _shot(name: String, wait := 1.0) -> void:
	var until := Time.get_ticks_msec() + int(wait * 1000)
	while Time.get_ticks_msec() < until:
		await get_tree().process_frame
	await RenderingServer.frame_post_draw
	port.get_texture().get_image().save_png("%s/%s_%s.png" % [out, name, tag])
	print("saved ", name, " ", tag)


func _menu(size: Vector2i, name: String, state: int, set_up := Callable(), wait := 1.0) -> void:
	if not _want(name):
		return
	_fresh(size)
	SaveVault.store("vanilla", UiTestSaves.sample())
	var m := MainMenu.at_state(state)
	app.show_only(m)
	if set_up.is_valid():
		set_up.call(m)
	await _shot(name, wait)


func _all(size: Vector2i) -> void:
	if _want("first"):
		var keep := RomStore.files
		RomStore.files = {}
		MenuDraw.refresh()
		_fresh(size)
		app.show_only(FirstStart.new())
		await _shot("first_start")
		(app.top() as FirstStart)._done(RomCheck.check_bytes(PackedByteArray(), "Mario.nds"))
		await _shot("first_wrong")
		RomStore.files = keep
		MenuDraw.refresh()
	await _menu(size, "title", MainMenu.S.TITLE, Callable(), 2.5)
	for i in 4:
		await _menu(size, "game%d" % i, MainMenu.S.GAME, func(m): m._hover(i))
	await _menu(size, "files", MainMenu.S.FILES)
	await _menu(size, "player", MainMenu.S.PLAYER)
	for n in ["online_home", "online_missing", "online_code", "online_room", "online_ready", "online_error"]:
		await _menu(size, n, MainMenu.S.GAME, func(m):
			var f := FakeProvider.new()
			if n == "online_missing":
				f.problem = "Start the game from the YouGame app to play with YouGame friends."
			app.make_providers = func(): return [f]
			m._hover(1)
			m._accept()
			if n == "online_code":
				m.online._press(1)
				for c in "mk7q":
					m.online._key(c)
			elif n in ["online_room", "online_ready"]:
				m.online._press(0)
				f.opened()
				if n == "online_ready":
					f.arrive()
					f.friend(true)
			elif n == "online_error":
				m.online._press(0)
				f.breaks("The friend's PC did not answer. Check the code and try again."))
	for look in ["golden", "meadow", "natural, sky=mist, hills=clean", "I_clay", "J_paper", "H_miniature"]:
		var n: String = "look_" + look.replace(", ", "_").replace("=", "-")
		await _menu(size, n, MainMenu.S.TITLE, func(m):
			CoreOptions.set_deluxe_style(look)
			m.row = 0 if not look.contains("=") else 5
			m._show(MainMenu.S.LOOK), 9.0)
	CoreOptions.set_deluxe_style("golden")
	if _want("online_game"):
		_fresh(size, "level", true)
		(app.view.game as FakeGame).friend = {"name": "Anna", "ping": 190.0, "loss": 0.01, "relay": false, "message": "Waiting for Anna"}
		await _shot("online_game")
	for i in MainMenu.CATS.size():
		await _menu(size, "options%d" % i, MainMenu.S.OPTIONS, func(m): m._choose_cat(i))
	await _controls(size)
	await _menu(size, "sound", MainMenu.S.SOUND)
	await _menu(size, "ask", MainMenu.S.FILES, func(m): m.nav(&"alt"))
	for wide in [false, true]:
		for scene in ["level", "map", "minigame"]:
			var n: String = "hud_" + scene + ("_wide" if wide else "")
			if _want(n):
				_fresh(size, scene, wide)
				await _shot(n)
	for i in range(1, 5):
		if _want("paper"):
			for scene in ["level", "map", "minigame"]:
				_fresh(size, scene)
				(app.view.game as FakeGame).d.wallpaper = i
				if scene == "map":
					app.view.pick(true)
				await _shot("paper%d_%s" % [i, scene], 0.5)
	if _want("pick"):
		_fresh(size, "map", true)
		app.view.pick(true)
		await _shot("pick")
	if _want("pause"):
		_fresh(size, "level", true)
		app.open_menu()
		await _shot("pause")
	if _want("bug"):
		_fresh(size, "level", true)
		await _shot("bug_before")
		app.report_bug()
		await _shot("bug")
		(app.top() as ReportScreen)._type("Mario got stuck in the pipe at the end of World 2-3, right after I threw the shell.")
		await _shot("bug_text")


## The controls page with made-up devices and made-up presses.
class Hands extends RefCounted:
	var names := []
	var down := {}
	func pads() -> Array[int]:
		var out: Array[int] = []
		out.assign(range(names.size()))
		return out
	func pad_name(i: int) -> String: return names[i]
	func pad_guid(i: int) -> String: return "made up %d" % i
	func pad_info(_i: int) -> Dictionary: return {}
	func key(code: int) -> bool: return down.get("k%d" % code, false)
	func button(i: int, n: int) -> bool: return down.get("%d b%d" % [i, n], false)
	func axis(i: int, n: int) -> float: return down.get("%d a%d" % [i, n], 0.0)
	func rumble(_i: int, _strength: float, _seconds: float) -> void: pass


func _controls(size: Vector2i) -> void:
	CoreProfile.folder = out + "/user/controls_pictures"
	var pressed := {"0 b0": true, "0 b14": true, "0 a0": 0.78, "0 a1": -0.4, "0 a5": 0.85, "0 a2": 0.18}
	for e in [["pad_xbox", ["Xbox Wireless Controller"], pressed], ["pad_gamecube", ["GameCube Controller"], pressed],
			["pad_playstation", ["DualSense Wireless Controller"], pressed], ["pad_switch", ["Nintendo Switch Pro Controller"], pressed],
			["pad_keyboard", [], {"k%d" % KEY_D: true, "k%d" % KEY_SPACE: true, "k%d" % KEY_SHIFT: true}], ["pad_settings", ["Xbox Wireless Controller"], {"0 a0": 0.2, "0 a1": 0.1}],
			["pad_players", ["Xbox Wireless Controller", "GameCube Controller", "Nintendo Switch Pro Controller"], {"0 b0": true, "1 a0": -0.9, "1 b0": true, "2 b1": true, "k%d" % KEY_D: true}],
			["pad_conflict", ["GameCube Controller"], {}]]:
		if not _want(e[0]):
			continue
		var hands := Hands.new()
		hands.names = e[1]
		CoreInput._shared = CoreInput.new()
		CoreInput._shared.start(hands, null)
		await _menu(size, e[0], MainMenu.S.REMAP, func(m):
			var c: MenuControls = m.controls_page
			c.dev = MenuControls.devices()[-1 if e[0] != "pad_players" else 0]
			m.row = 5
			c.dev.profile.reset()
			if e[0] == "pad_settings":
				c.show_tab(1)
				m.row = 1
			elif e[0] == "pad_players":
				c.show_tab(2)
				for i in 4:
					CoreOptions.set_device_player(MenuControls.devices()[i].id, i + 1)
				c._card = 1
			elif e[0] == "pad_conflict":
				c.dev.profile.reset()
				m.row = 7
				c._give("a5+")
			hands.down = e[2]
			m._build())
	CoreInput._shared = null
