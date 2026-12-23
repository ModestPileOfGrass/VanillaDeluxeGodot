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
	await _menu(size, "remap", MainMenu.S.REMAP)
	await _menu(size, "sound", MainMenu.S.SOUND)
	await _menu(size, "ask", MainMenu.S.FILES, func(m): m.nav(&"alt"))
	for wide in [false, true]:
		for scene in ["level", "map", "minigame"]:
			var n: String = "hud_" + scene + ("_wide" if wide else "")
			if _want(n):
				_fresh(size, scene, wide)
				await _shot(n)
	if _want("pick"):
		_fresh(size, "map", true)
		app.view.pick(true)
		await _shot("pick")
	if _want("pause"):
		_fresh(size, "level", true)
		app.open_menu()
		await _shot("pause")
