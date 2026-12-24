extends Node
## Headless tests of the whole UI: every screen, at every size, with keyboard, controller and mouse.
## Run: engine --headless --path . res://scenes/ui/tests.tscn     (VD_ROM=path of the ROM, VD_OUT=scratch folder)
## Exit code 0 when everything passed.

const SIZES := [Vector2i(1280, 720), Vector2i(1920, 1080), Vector2i(2560, 1440), Vector2i(3840, 2160), Vector2i(2560, 1080), Vector2i(3440, 1440), Vector2i(1024, 768), Vector2i(1366, 768), Vector2i(1280, 800)]

var passed := 0
var failed := 0
var port: SubViewport
var app: UiApp
var game: FakeGame
var quits := 0
var picked: Array[String] = []
var next_file := ""
var part := ""
var fake: FakePads


func ok(cond: bool, what: String) -> bool:
	if cond:
		passed += 1
	else:
		failed += 1
		print("FAIL [%s] %s" % [part, what])
	return cond


func eq(a: Variant, b: Variant, what: String) -> bool:
	return ok(a == b, "%s: got %s, expected %s" % [what, a, b])


func _ready() -> void:
	var base := OS.get_environment("VD_OUT") + "/test_user" if OS.get_environment("VD_OUT") != "" else "user://ui_test"
	UiSettings.path = base + "/settings.json"
	RomCheck.keep_path = base + "/rom/nsmb.nds"
	SaveVault.folder = base + "/saves"
	DirAccess.make_dir_recursive_absolute(base)
	for f in [UiSettings.path, RomCheck.keep_path, SaveVault.path("vanilla"), SaveVault.path("vanilla") + ".old", SaveVault.path("deluxe"), SaveVault.path("deluxe") + ".old"]:
		if FileAccess.file_exists(f):
			DirAccess.remove_absolute(f)
	_fake_input()
	if not RomStore.is_ready() and OS.get_environment("VD_ROM") != "":
		RomStore.load_rom_path(OS.get_environment("VD_ROM"))
	if not RomStore.is_ready():
		print("Set VD_ROM to run these tests")
		get_tree().quit(2)
		return
	for t in [_texts, _settings, _rom_files, _saves, _state, _nav_repeat, _plans, _gate, _bottom_screen]:
		part = t.get_method()
		t.call()
	for t in [_walk, _layout, _hud_layout, _first_start_flow, _play_flow, _map_flow, _wallpapers, _touch_flow, _menu_flow, _options_flow, _pick_flow, _secret_flow, _gamecube_pad, _save_flow, _online_flow, _online_texts, _online_seats, _look_flow, _wiiu_flow, _close_flow, _controls, _pads, _two_players, _consoles, _versus_here, _microphone]:
		part = t.get_method()
		if OS.get_environment("VD_ONLY") in ["", part]:
			await t.call()
	print("%d passed, %d failed" % [passed, failed])
	get_tree().quit(1 if failed else 0)


# --- Tools --------------------------------------------------------------------------------------

func _make(size: Vector2i, scene := "", wide := false) -> void:
	if port:
		port.queue_free()
		await get_tree().process_frame
	UiSettings.values = UiSettings.DEFAULTS.duplicate()
	UiNav.device = "xbox"
	port = SubViewport.new()
	port.size = size
	port.handle_input_locally = true
	add_child(port)
	app = UiApp.new()
	app.skip_start = true
	app.quit_call = func(): quits += 1
	app.picker = func(kind: String, done: Callable):
		picked.append(kind)
		if next_file != "":
			done.call(next_file)
	port.add_child(app)
	if scene != "":
		game = FakeGame.new(scene, wide)
		game.auto = false
		app.make_source = func(): return game
		app.play_mode("vanilla")
	await frames(2)


## Every state of the main menu, and the screens around it.
const SCREENS := ["title", "game", "files", "player", "online", "options0", "options1", "options2", "options3", "options4", "remap", "sound", "look",
	"first_start", "wrong_file", "changed_file", "ask", "tell", "crash", "pause"]


func _open(name: String) -> UiScreen:
	var states := {"title": MainMenu.S.TITLE, "game": MainMenu.S.GAME, "files": MainMenu.S.FILES, "player": MainMenu.S.PLAYER, "online": MainMenu.S.ONLINE, "look": MainMenu.S.LOOK, "remap": MainMenu.S.REMAP, "sound": MainMenu.S.SOUND}
	match name:
		"first_start":
			app.show_only(FirstStart.new())
		"wrong_file":
			app.show_only(FirstStart.new())
			(app.top() as FirstStart)._done({"key": "rom.region", "args": ["New Super Mario Bros. (Europe) (En,Fr,De,Es,It).nds", "Europe"], "bytes": PackedByteArray()})
		"changed_file":
			app.show_only(FirstStart.new())
			(app.top() as FirstStart)._done({"key": "rom.changed", "args": ["a rather long file name for a changed game.nds"], "bytes": PackedByteArray()})
		"ask":
			app.show_only(MainMenu.at_state(MainMenu.S.GAME))
			app.push(AskScreen.ask(UiText.t("save.import.sure") % "Vanilla" + "\n" + UiText.t("save.restart"), func(): pass))
		"tell":
			app.show_only(MainMenu.at_state(MainMenu.S.GAME))
			app.push(AskScreen.tell(UiText.t("opt.wii.bad")))
		"crash":
			app.show_only(AskScreen.choose("The game ended by itself (0xc0000005).\n" + UiText.t("crash.saved"), [[UiText.t("crash.again"), Color.GREEN, Callable()], [UiText.t("crash.menu"), Color.BLUE, Callable()]], 0, UiText.t("crash.head")))
		"pause":
			app.show_only(PauseScreen.new())
		_:
			app.show_only(MainMenu.at_state(states.get(name, MainMenu.S.OPTIONS)))
			if name.begins_with("options"):
				_menu()._choose_cat(int(name.right(1)))
	return app.top()


func _menu() -> MainMenu:
	return app.top() as MainMenu


## The option row with this name gets the focus.
func _row(id: String) -> Dictionary:
	var m := _menu()
	var rows := m._rows_of(m.cat)
	for n in rows.size():
		if rows[n].id == id:
			m.row = n
			m._build()
			return rows[n]
	ok(false, "no row " + id)
	return {}


func frames(n: int) -> void:
	for i in n:
		await get_tree().process_frame


func send(e: InputEvent) -> void:
	port.push_input(e, true)


func key(code: Key) -> void:
	for down in [true, false]:
		var e := InputEventKey.new()
		e.physical_keycode = code
		e.keycode = code
		e.pressed = down
		send(e)


func pad(button: JoyButton) -> void:
	for down in [true, false]:
		var e := InputEventJoypadButton.new()
		e.button_index = button
		e.pressed = down
		send(e)


func trigger(axis: JoyAxis, v: float) -> void:
	var e := InputEventJoypadMotion.new()
	e.axis = axis
	e.axis_value = v
	send(e)


func mouse_to(px: Vector2) -> void:
	var e := InputEventMouseMotion.new()
	e.position = px
	e.relative = Vector2(5, 5)
	send(e)


func click(px: Vector2, both := true) -> void:
	mouse_to(px)
	for down in ([true, false] if both else [true]):
		var e := InputEventMouseButton.new()
		e.button_index = MOUSE_BUTTON_LEFT
		e.pressed = down
		e.position = px
		send(e)


func centre(i: UiItem) -> Vector2:
	return i.rect.get_center() * app.top().k


# --- Data ---------------------------------------------------------------------------------------

func _texts() -> void:
	var used := {}
	var rx := RegEx.create_from_string("UiText\\.t\\(\"([a-z0-9.A-Z]+)\"\\)")
	var any := RegEx.create_from_string("\"((?:opt|save|mode|pause|hud|start|rom|region|ctl|menu|crash|title|online|look|wiiu)\\.[a-z0-9.A-Z]+)\"")
	for f in Array(_scripts("res://scripts/ui")) + ["main_menu", "menu_draw", "menu_back", "menu_icons", "menu_logo", "menu_trace", "menu_online", "menu_look"].map(func(n): return "res://scripts/port/menu/%s.gd" % n):
		var s := FileAccess.get_file_as_string(f)
		ok(not s.contains(char(0x2014)) and not s.contains(char(0x2013)), "no long dashes in " + f)
		if f.contains("ui_text") or f.contains("/tests/"):
			continue
		for m in rx.search_all(s) + any.search_all(s):
			if not m.get_string(1).ends_with("."):     # the first half of a key that is put together
				used[m.get_string(1)] = f
	for k: String in used:
		ok(UiText.has(k), "text for %s (%s)" % [k, used[k]])
	for k: String in UiText.TABLES.en:
		if k.begins_with("opt.") and UiText.TABLES.en.has(k + ".help"):
			ok(UiText.t(k) != "", k)
		for i in UiText.t(k).length():
			var c := UiText.t(k).unicode_at(i)
			ok(c == 10 or MenuDraw.font().has_char(c), "the menu font has '%s' (%s)" % [char(c), k])


func _scripts(dir: String) -> PackedStringArray:
	var out := PackedStringArray()
	for f in DirAccess.get_files_at(dir):
		if f.ends_with(".gd"):
			out.append(dir + "/" + f)
	for d in DirAccess.get_directories_at(dir):
		out.append_array(_scripts(dir + "/" + d))
	return out


func _settings() -> void:
	UiSettings.load_file()
	eq(UiSettings.num("layout"), 0, "one screen is the first choice")
	UiSettings.put("fps", 1)
	UiSettings.put("mode", "vanilla")
	ok(UiSettings.save_file(), "settings are written")
	UiSettings.load_file()
	eq(UiSettings.num("fps"), 1, "settings come back")
	eq(UiSettings.mode(), "vanilla", "last game comes back")
	for bad in ["", "{", "[1,2]", "{\"fps\": \"x\", \"music\": 900, \"wall\": -4, \"mode\": \"what\"}"]:
		var f := FileAccess.open(UiSettings.path, FileAccess.WRITE)
		f.store_string(bad)
		f.close()
		UiSettings.load_file()
		ok(UiSettings.num("music") == 10 and UiSettings.num("wall") == 0 and UiSettings.mode() == "", "damaged settings are survived: " + bad)
	eq(UiSettings.FPS[-1], 360, "frame rate list end")
	UiSettings.put("fps", 1)
	eq(CoreOptions.fps_mode(), CoreOptions.Fps.UNLIMITED, "unlimited means no cap")
	UiSettings.put("fps", 5)
	eq(CoreOptions.fps_cap(), 120, "120 FPS cap")
	for row: String in ["music", "effects"]:
		UiSettings.put(row, 3)
		eq(CoreOptions.music() if row == "music" else CoreOptions.effects(), 3, "%s has its own loudness" % row)
		UiSettings.put(row, 10)
	ok(UiSettings.SPLIT_SOUND, "music and effects can be set")
	_ds_options()
	UiSettings.values = UiSettings.DEFAULTS.duplicate()


## Sound Mode and Button Layout are kept in the block of the DS save where the game keeps them.
func _ds_options() -> void:
	var before := {}
	for m: String in CoreDsOptions.MODES:
		before[m] = SaveVault.load_save(m)
		SaveVault.store(m, SaveVault.blank())
	eq([UiSettings.num("dssound"), UiSettings.num("dsbuttons")], [0, 0], "a new save has Surround and the first layout")
	UiSettings.put("dssound", 2)
	UiSettings.put("dsbuttons", 1)
	for m: String in CoreDsOptions.MODES:
		var d := SaveVault.block(SaveVault.load_save(m), 17, 20)
		ok(d.size() == 20 and d.decode_u32(8) == 1 and d.decode_u32(12) == 0, "Headphones and the second layout are in the %s save" % m)
	eq([UiSettings.num("dssound"), UiSettings.num("dsbuttons")], [2, 1], "they are read back from the save")
	var b := SaveVault.load_save("vanilla")          # the original's own page has changed it
	var d := SaveVault.block(b, 17, 20)
	d.encode_u32(8, 2)
	SaveVault.put_block(b, 17, d)
	SaveVault.store("vanilla", b)
	eq(UiSettings.num("dssound"), 1, "Stereo from the original's page shows in ours")
	for m: String in before:
		if before[m].is_empty():
			DirAccess.remove_absolute(SaveVault.path(m))
		else:
			SaveVault.store(m, before[m])


func _header(code: String, size: int) -> PackedByteArray:
	var b := PackedByteArray()
	b.resize(size)
	for i in 4:
		b[0x0C + i] = code.unicode_at(i)
	b.encode_u16(0x15C, 0xCF56)
	return b


func _write(name: String, b: PackedByteArray) -> String:
	var p := UiSettings.path.get_base_dir() + "/" + name
	var f := FileAccess.open(p, FileAccess.WRITE)
	f.store_buffer(b)
	f.close()
	return p


func _rom_files() -> void:
	eq(RomCheck.check("Z:/nothing here.nds").key, "rom.missing", "missing file")
	eq(RomCheck.check(_write("small.nds", "hello".to_utf8_buffer())).key, "rom.small", "tiny file")
	eq(RomCheck.check(_write("photo.nds", _noise(4096))).key, "rom.not_ds", "not a DS game")
	eq(RomCheck.check(_write("game.7z", _noise(4096))).key, "rom.archive", "packed file")
	eq(RomCheck.check(_write("empty.zip", _noise(4096))).key, "rom.archive", "zip without a game")
	var packed := OS.get_environment("VD_ROM_ZIP")
	if packed != "":
		eq(RomCheck.check(packed).key, "", "the game in a zip")
		eq(RomCheck.check(packed.get_base_dir()).key, "", "a folder with the zip in it")
		ok(not FirstStart._looks_like_wiiu(packed), "a zip with the DS game goes to step 1")
	eq(RomCheck.check_bytes(_header("ADME", 4096), "x").key, "rom.other", "another DS game")
	var eu := RomCheck.check_bytes(_header("A2DP", 4096), "x")
	ok(eu.key == "rom.region" and RomCheck.message(eu).contains("Europe"), "European version is named")
	eq(RomCheck.check_bytes(_header("A2DE", 4096), "x").key, "rom.small", "cut off USA version")
	var rom := OS.get_environment("VD_ROM")
	if rom != "":
		ok(RomCheck.check(rom).ok, "the real ROM is accepted")
		var b := FileAccess.get_file_as_bytes(rom)
		var z := ZIPPacker.new()
		z.open(UiSettings.path.get_base_dir() + "/game.zip")
		z.start_file("folder/game.nds")
		z.write_file(b)
		z.close_file()
		z.close()
		ok(RomCheck.check(UiSettings.path.get_base_dir() + "/game.zip").ok, "the real ROM inside a zip is accepted")
		DirAccess.remove_absolute(UiSettings.path.get_base_dir() + "/game.zip")
		b[0x1000000] = b[0x1000000] ^ 1
		eq(RomCheck.check_bytes(b, "x").key, "rom.changed", "one changed byte is noticed")
	for k: String in UiText.TABLES.en:
		if k.begins_with("rom."):
			ok(RomCheck.message({"key": k, "args": ["a", "b"].slice(0, UiText.t(k).count("%s"))}) != "", k)


func _noise(n: int) -> PackedByteArray:
	var b := PackedByteArray()
	b.resize(n)
	for i in n:
		b[i] = (i * 37 + 11) & 255
	return b


func _saves() -> void:
	var b := UiTestSaves.sample()
	var s := SaveVault.summary(b)
	ok(s[0].used and s[0].world == 3 and s[0].stars == 14 and s[0].lives == 5, "file 1 is read")
	ok(not s[2].used, "an unwritten file counts as new")
	eq(SaveVault.block(b, 2, 584).size(), 584, "block found")
	b[0x100 + 40] ^= 0xFF       # first half damaged, the second must take over, as in the game
	ok(SaveVault.summary(b)[0].used, "the second copy is used when the first is damaged")
	b[SaveVault.HALF + 0x100 + 40] ^= 0xFF
	ok(not SaveVault.summary(b)[0].used, "both copies damaged")
	var good := UiTestSaves.sample()
	var padded := good.duplicate()
	padded.resize(0x80000)
	var tail := good.duplicate()
	tail.append_array("|<-- extra -->|".to_ascii_buffer())
	for f in [good, padded, tail]:
		eq(SaveVault.import_from("vanilla", _write("in.sav", f)), "save.imported", "import of %d bytes" % f.size())
		eq(SaveVault.load_save("vanilla"), good, "the 8 KB save is kept exactly")
	eq(SaveVault.import_from("vanilla", _write("bad.sav", _noise(8192))), "save.bad", "a strange file is refused")
	var broken := good.duplicate()
	for n in [2, 7, 12]:
		for half in [0, SaveVault.HALF]:
			broken[half + n * 0x80 + 60] ^= 1
	eq(SaveVault.import_from("vanilla", _write("broken.sav", broken)), "save.broken", "a damaged save is refused")
	eq(SaveVault.load_save("vanilla"), good, "refused files change nothing")
	eq(SaveVault.erase("vanilla"), "save.erased", "erase")
	ok(SaveVault.is_blank(SaveVault.load_save("vanilla")), "erased")
	eq(SaveVault.undo("vanilla"), "save.undone", "undo")
	eq(SaveVault.load_save("vanilla"), good, "undo brings it back")
	eq(SaveVault.export_to("deluxe", "x.sav"), "save.empty", "nothing to export in the other mode")
	var out := UiSettings.path.get_base_dir() + "/out"
	eq(SaveVault.export_to("vanilla", out), "save.exported", "export")
	eq(FileAccess.get_file_as_bytes(out + ".sav"), good, "exported file is the same save")
	ok(SaveVault.load_save("deluxe").is_empty(), "Vanilla and Deluxe saves are separate")


func _state() -> void:
	var s := GameState.new()
	s.update({})
	ok(s.scene == "none" and s.lives == 0, "an empty dictionary is fine")
	s.update({"scene": 5, "lives": "x", "coins": null, "star_coins": 3, "players": [], "worlds": {}, "progress": "a"})
	ok(s.lives == 0 and s.progress == 0.0, "wrong types are ignored")
	var d := {"scene": "level", "world": 3, "level": "3-A", "lives": 250, "coins": 7, "score": 123, "time": 1200, "star_coins": [false, true, false],
		"players": [{"reserve": 0, "alive": true}], "progress": 1.7}
	s.update(d)
	ok(s.world == 3 and s.node == 9 and s.lives == 99 and s.time == 999 and s.progress == 1.0, "values are read and limited")
	for n in [["1-4", 4], ["tower", 13], ["8-castle2", 22], ["B", 10]]:
		d.level = n[0]
		s.update(d)
		eq(s.node, n[1], "course name " + n[0])
	var raw := GameState.new()
	raw.update({"scene": "level", "kind": 3, "turn": 100, "world": 0, "level": 1, "time": 1228800, "players": [{"x": 0}]})
	ok(raw.world == 1 and raw.time == 300 and raw.node == -1 and not raw.knows("reserve"), "the core's own numbers are understood")
	d.players[0].reserve = 3
	d.star_coins = [true, true, false]
	d.lives = 251
	var ev := s.update(d)
	ok(ev.has("star0") and ev.has("item_new") and not ev.has("star1"), "changes are reported once: %s" % [ev])
	d.players[0].reserve = 0
	eq(s.update(d), ["item_used"] as Array[String], "item used")
	eq(s.update(d), [] as Array[String], "nothing changed")


func _nav_repeat() -> void:
	for fps in [30, 60, 144, 1000]:
		var n := UiNav.new()
		var e := InputEventJoypadButton.new()
		e.button_index = JOY_BUTTON_DPAD_DOWN
		e.pressed = true
		var count := n.event(e).size()
		for i in fps:
			count += n.tick(1.0 / fps).size()
		ok(count >= 8 and count <= 9, "held for a second at %d FPS gives %d steps" % [fps, count])
		e = e.duplicate()
		e.pressed = false
		n.event(e)
		ok(n.tick(1.0).is_empty() and not n.anything_held(), "stops when let go")
	var n := UiNav.new()
	eq(n.feed_bits(1), [&"accept"] as Array[StringName], "DS button bits work as menu input")
	eq(n.feed_bits(1), [] as Array[StringName], "held bits do not repeat accept")
	n.feed_bits(0)
	ok(not n.anything_held(), "bits released")
	var m := InputEventJoypadMotion.new()
	m.axis = JOY_AXIS_LEFT_Y
	m.axis_value = 0.9
	eq(n.event(m), [&"down"] as Array[StringName], "stick works")
	m = m.duplicate()
	m.axis_value = 0.45
	eq(n.event(m), [] as Array[StringName], "stick wobble does not repeat")
	for k in [["Nintendo Switch Pro Controller", "nintendo"], ["DualSense Wireless Controller", "playstation"], ["Xbox Series Controller", "xbox"], ["mayflash GameCube Adapter", "nintendo"]]:
		eq(UiNav.pad_kind(k[0]), k[1], k[0])


## Placing of the two pictures, for every size, layout and option.
func _plans() -> void:
	for v: Vector2i in SIZES:
		for layout in 3:
			for scaling in 3:
				for touch in 3:
					for both in [false, true]:
						for main in [Vector2(256, 192), Vector2(342, 192), Vector2(426, 240)]:
							var p := PlayView.plan(v, main, Vector2(256, 192), layout, scaling, touch, both, both)
							var n := "%s layout %d scale %d touch %d both %s main %s" % [v, layout, scaling, touch, both, main]
							var all := Rect2(Vector2.ZERO, v)
							ok(all.encloses(p.main), "main inside: %s %s" % [n, p.main])
							ok(p.main.has_area(), "main visible: " + n)
							if both or layout > 0:
								ok(all.encloses(p.sub) and p.sub.has_area(), "bottom inside: %s %s" % [n, p.sub])
								ok(not p.main.intersects(p.sub), "pictures apart: " + n)
							if scaling == 0 and (main.x <= 256.0 or layout > 0 or both):
								ok(is_equal_approx(fmod(p.main.size.x / main.x, 1.0), 0.0), "whole pixels: " + n)
							ok(absf(p.main.size.x / p.main.size.y - main.x / main.y) < 0.02, "shape kept: " + n)
							if p.hud == "side":
								ok(p.main.position.x >= HudView.SIDE * HudView.unit(p.area.size, "side", p.gap) - 1.0, "room beside the picture: " + n)
							elif p.hud == "over":
								eq(p.area, p.main, "the HUD stays on the picture: " + n)


# --- Screens ------------------------------------------------------------------------------------

## Everything can be reached with the keyboard, a controller and the mouse, and there is always something chosen.
func _walk() -> void:
	await _make(Vector2i(1280, 720))
	SaveVault.store("vanilla", UiTestSaves.sample())
	for name: String in ["first_start", "wrong_file", "changed_file", "ask", "tell", "crash", "pause"]:
		for with_pad in [true, false]:
			var s := _open(name)
			await frames(1)
			ok(s.focused() != null and s.can_focus(s.focused()), name + " starts with a focus")
			var seen := {s.focused().id: true}
			var steps := [[JOY_BUTTON_DPAD_DOWN, KEY_DOWN], [JOY_BUTTON_DPAD_UP, KEY_UP], [JOY_BUTTON_DPAD_LEFT, KEY_LEFT], [JOY_BUTTON_DPAD_RIGHT, KEY_RIGHT]]
			var r := 12345
			for n in 200:
				r = (r * 1103515245 + 12345) & 0x7fffffff
				var d: Array = steps[(r >> 16) % 4]
				if with_pad:
					pad(d[0])
				else:
					key(d[1])
				if not ok(s.focused() != null and s.can_focus(s.focused()), "%s keeps its focus" % name):
					break
				seen[s.focused().id] = true
			for i in s.items:
				if s.can_focus(i):
					ok(seen.has(i.id), "%s: %s reached with %s" % [name, i.id, "the controller" if with_pad else "the keyboard"])
		var s := _open(name)
		await frames(1)
		for i in s.items.size():
			if s.can_focus(s.items[i]):
				mouse_to(centre(s.items[i]) + Vector2(1, 1))
				eq(s.focus, i, "%s: mouse focuses %s" % [name, s.items[i].id])
		mouse_to(Vector2(2, 700))
		ok(s.focused() != null, "leaving all buttons with the mouse keeps the focus")
	# The main menu: a round trip with the controller alone
	_open("title")
	pad(JOY_BUTTON_A)
	eq(_menu().state, MainMenu.S.GAME, "any press on the title opens Select a Game")
	for n in 4:
		eq(_menu().sel, n, "down goes through the modes")
		pad(JOY_BUTTON_DPAD_DOWN)
	eq(_menu().sel, 0, "and around")
	pad(JOY_BUTTON_A)
	eq(_menu().state, MainMenu.S.FILES, "Mario Game opens the files")
	pad(JOY_BUTTON_DPAD_LEFT)
	eq(_menu().sel, 2, "files go around too")
	pad(JOY_BUTTON_DPAD_RIGHT)
	pad(JOY_BUTTON_A)
	eq(_menu().state, MainMenu.S.PLAYER, "a file opens Choose a Player")
	pad(JOY_BUTTON_DPAD_RIGHT)
	eq(_menu().sel, 1, "Luigi")
	pad(JOY_BUTTON_B)
	eq(_menu().state, MainMenu.S.FILES, "Back to the files")
	pad(JOY_BUTTON_B)
	eq(_menu().state, MainMenu.S.GAME, "Back to the modes")
	pad(JOY_BUTTON_B)
	eq(_menu().state, MainMenu.S.TITLE, "Back to the title")
	pad(JOY_BUTTON_B)
	ok(app.top() is AskScreen, "Back on the title asks before quitting")
	eq(app.top().focused().id, "choice1", "with No chosen")
	for t in 5:
		var m := _open("options%d" % t) as MainMenu
		var ids := {}
		var count := m._rows_of(t).size()
		for n in count:
			ids[m.row] = true
			key(KEY_DOWN)
		eq(ids.size(), count, "all rows of %s with down" % MainMenu.CATS[t][0])
		eq(m.row, 0, "and around")
		pad(JOY_BUTTON_RIGHT_SHOULDER)
		eq(m.cat, (t + 1) % 5, "the shoulder button opens the next category")
	# The mouse on every moving part of every state: hovering chooses, and nothing breaks
	for name: String in SCREENS.slice(0, 13):
		var m := _open(name) as MainMenu
		await frames(1)
		for n in m.pieces.size():
			if n >= m.pieces.size() or not (m.pieces[n].hover as Callable).is_valid():
				continue
			mouse_to((m.pieces[n].r as Rect2).get_center() * m.k)
			ok(app.top() == m, name + ": hovering stays on the screen")
		var e := InputEventMouseButton.new()
		e.button_index = MOUSE_BUTTON_WHEEL_DOWN
		e.pressed = true
		send(e)
	var g := _open("game") as MainMenu
	click((g.pieces[3].r as Rect2).get_center() * g.k)
	eq(_menu().state, MainMenu.S.OPTIONS, "one click on Options opens it")
	click((_menu().pieces[-1].r as Rect2).get_center() * _menu().k)
	eq(_menu().state, MainMenu.S.GAME, "a click on Back goes back")


## No text or button leaves the screen, nothing overlaps, and no text is too small to read.
func _layout() -> void:
	for v: Vector2i in SIZES:
		await _make(v)
		SaveVault.store("vanilla", UiTestSaves.sample())
		for own in [false, true]:
			var keep := RomStore.files
			if own:
				RomStore.files = {}
			for name: String in (["first_start", "wrong_file", "changed_file"] if own else SCREENS):
				var s := _open(name)
				s.now = 99.0
				var n := "%s %s%s" % [name, v, " without ROM" if own else ""]
				ok(s.V.x >= 1279.9 and s.V.y >= 719.9, "%s has %s units" % [n, s.V])
				if s is MainMenu:
					for i in {"game": 4, "files": 3, "player": 2, "online": 4, "look": 6}.get(name, 1):
						s._hover(i)
						s.now += 9.0
						_check_screen(s, "%s, choice %d" % [n, i])
					if name.begins_with("options") or name == "remap":
						for i in (s.controls_page.rows() if name == "remap" else s._rows_of(s.cat)).size():
							s.row = i
							s._build()
							s.now += 9.0
							_check_screen(s, "%s, row %d" % [n, i])
				else:
					_check_screen(s, n)
			RomStore.files = keep


func _check_screen(s: UiScreen, n: String) -> void:
	var all := Rect2(Vector2.ZERO, s.V)
	var list := s.items.filter(func(i: UiItem) -> bool: return i.rect.has_area())
	for a in list.size():
		ok(all.encloses(list[a].rect), "%s: %s inside the screen %s" % [n, list[a].id, list[a].rect])
		for b in range(a + 1, list.size()):
			ok(not list[a].rect.intersects(list[b].rect), "%s: %s and %s overlap" % [n, list[a].id, list[b].id])
	var d := MenuDraw.recorder(s.k)
	s.draw_with(d)
	ok(d.texts.size() > 0, n + " has text")
	_check_texts(d, Rect2(Vector2.ZERO, s.size), n)


func _check_texts(d: MenuDraw, all: Rect2, n: String) -> void:
	for t in d.texts:
		ok(all.grow(1).encloses(t.px), "%s: text '%s' leaves the screen %s" % [n, t.text, t.px])
		ok(t.scale >= 0.21, "%s: text '%s' is too small, %.2f" % [n, t.text, t.scale])
	for a in d.texts.size():
		for b in range(a + 1, d.texts.size()):
			ok(not (d.texts[a].px as Rect2).grow(-1).intersects((d.texts[b].px as Rect2).grow(-1)), "%s: '%s' and '%s' overlap" % [n, d.texts[a].text, d.texts[b].text])


func _hud_layout() -> void:
	for v: Vector2i in SIZES:
		for wide in [false, true]:
			for scene in ["level", "map"]:
				await _make(v, scene, wide)
				for pick in ([-1, 3] if scene == "map" else [-1]):
					var h := app.view.hud
					h.picking = pick
					h.now += 9.0
					var d := MenuDraw.recorder(1.0)
					h.draw_with(d)
					var n := "%s %s%s %s" % [v, scene, " wide" if wide else "", h.how]
					ok(h.areas.size() > 0, n + " has clickable places")
					if scene == "level":
						ok(d.texts.any(func(t): return t.text == "287") == wide, n + ": time is shown once, by the picture or by the HUD")
					if not wide and float(v.x) / v.y > 1.65:
						eq(h.how, "side", n + ": a DS picture on a wide screen has the HUD beside it")
					_check_texts(d, h.area, n)
					var main: Rect2 = app.view.place.main
					if h.how == "side" and pick < 0:
						for t in d.texts:
							ok(not main.grow(HudView.AIR * h.d_unit() * 0.9).intersects(t.px), "%s: '%s' covers the picture %s" % [n, t.text, t.px])
						for name in h.areas:
							ok(not main.grow(-1).intersects(h.areas[name]), "%s: %s covers the picture" % [n, name])
					for name in h.areas:
						ok(Rect2(Vector2.ZERO, v).encloses(h.areas[name]), "%s: place %s inside %s" % [n, name, h.areas[name]])


# --- Flows --------------------------------------------------------------------------------------

func _first_start_flow() -> void:
	await _make(Vector2i(1280, 720))
	RomStore.forget_rom()
	app.first_screen()
	ok(app.top() is FirstStart, "without a ROM the first screen asks for it")
	next_file = UiSettings.path.get_base_dir() + "/photo.nds"
	pad(JOY_BUTTON_A)
	eq(picked.back(), "rom", "A opens the file picker")
	await _until(func(): return (app.top() as FirstStart).state == FirstStart.WRONG)
	ok((app.top() as FirstStart).message.contains("photo.nds"), "a wrong file is named in the message")
	eq(app.top().focused().id, "choose", "the focus is on choosing again")
	next_file = ""
	app._dropped(PackedStringArray([OS.get_environment("VD_ROM")]))
	eq((app.top() as FirstStart).state, FirstStart.CHECK, "a dropped file is taken")
	var before := picked.size()
	for n in 3: pad(JOY_BUTTON_A)
	ok(app.top() is FirstStart and picked.size() == before, "OK while the game file is read opens nothing")
	var t := Time.get_ticks_msec()
	var worst := 0
	while (app.top() as FirstStart).state == FirstStart.CHECK and Time.get_ticks_msec() - t < 60000:
		var f := Time.get_ticks_msec()
		await get_tree().process_frame
		worst = maxi(worst, Time.get_ticks_msec() - f)
	print("  first start took %d ms, longest frame %d ms" % [Time.get_ticks_msec() - t, worst])
	eq(app.top().focused().id, "play", "after the right ROM the focus is on Play")
	pad(JOY_BUTTON_A)
	ok(app.top() is MainMenu and _menu().state == MainMenu.S.TITLE, "Play opens the title")
	ok(RomCheck.remembered(), "the ROM is remembered")
	app.make_source = func(): game = FakeGame.new(); return game
	app.first_screen()
	ok(app.top() is MainMenu, "second start: the title")
	for n in 4:
		pad(JOY_BUTTON_A)
	ok(app.game_running() and app.stack.is_empty(), "four presses of A from the title to the game")
	eq(game.started_with.mode, "vanilla", "mode is handed over")
	eq(game.opened, [0, 0], "file and player are handed over")
	app.leave_game()
	eq(_menu().state, MainMenu.S.GAME, "leaving the game shows Select a Game")
	UiSettings.put("boot", 1)
	app.first_screen()
	ok(app.game_running() and app.stack.is_empty(), "the player can choose to start straight in the last file")
	app.leave_game()
	var m := _open("files") as MainMenu
	pad(JOY_BUTTON_RIGHT_SHOULDER)
	eq(m.game, 1, "the shoulder button shows the Deluxe files")
	pad(JOY_BUTTON_A)
	pad(JOY_BUTTON_A)
	ok(app.game_running(), "a Deluxe file starts")
	eq(game.started_with.mode, "deluxe", "in the Deluxe mode")
	app.leave_game()


func _until(done: Callable, ms := 60000) -> void:
	var t := Time.get_ticks_msec()
	while not done.call() and Time.get_ticks_msec() - t < ms:
		await get_tree().process_frame


func _hold_frames(seconds := 0.25) -> void:
	var t := Time.get_ticks_msec()
	while Time.get_ticks_msec() - t < seconds * 1000:
		await get_tree().process_frame


## One of the extra buttons, read through scripts/core: 8 Touch, 7 Screens, 4 Select.
func extra(button: int, hold := 2) -> void:
	fake.down["0 b%d" % button] = true
	await frames(hold)
	fake.down.clear()
	await frames(2)


## The wallpapers bought with Star Coins: beside a 4:3 picture and behind the world list.
func _wallpapers() -> void:
	for i in 4:
		var img := MenuWall.image(i)
		ok(img != null and img.get_size() == Vector2i(256, 192), "wallpaper %d is read from the ROM" % i)
		for j in i:
			ok(img.get_data() != MenuWall.image(j).get_data(), "wallpapers %d and %d differ" % [i, j])
	for v: Vector2 in SIZES.map(func(s): return Vector2(s)):
		for both in [false, true]:
			var p := PlayView.plan(v, Vector2(256, 192), Vector2(256, 192), 0, 1, 0, both, false)
			var gap: float = 0.0 if both else p.main.position.x
			for i in range(1, 5):
				var seen := 0.0
				for one: Array in MenuWall.pieces(i, v, p.main, gap):
					var to: Rect2 = one[0]
					ok(Rect2(Vector2.ZERO, v).grow(0.5).encloses(to) and absf(to.size.x / one[1].size.x - to.size.y / one[1].size.y) < 0.05, "wallpaper %d at %s stays in the window and in shape" % [i, v])
					seen += to.get_area()
				ok(seen >= v.x * v.y - p.main.get_area() * (0.0 if both else 1.0) - 4.0, "wallpaper %d at %s fills the free space" % [i, v])
	await _make(Vector2i(1920, 1080), "level")
	await frames(3)
	eq(app.view.side_paper(), -1, "no wallpaper chosen in the game: the scenery")
	game.d.wallpaper = 3
	await frames(3)
	eq(app.view.side_paper(), 3, "the one chosen in the game is shown at once")
	for v in [1, 2]:
		UiSettings.put("wall", v)
		eq(app.view.side_paper(), -1, "Black and Scenery stay what they are")
	UiSettings.put("wall", 0)
	game.d.battle = [0, 0, 5]
	await frames(3)
	eq(app.view.side_paper(), -1, "a match of Mario vs. Luigi has no wallpaper, as on the DS")


## A made-up microphone. The real one is never opened in tests.
class MadeUpMic extends RefCounted:
	var log: Array[String] = []
	var loud := true
	func names() -> PackedStringArray: return PackedStringArray(["Default", "Headset"])
	func open(name: String) -> bool:
		log.append("open " + name)
		return true
	func close() -> void: log.append("close")
	func rate() -> float: return 48000.0
	func take() -> PackedVector2Array:
		var out := PackedVector2Array()
		var low := 0.0
		for i in 800:
			low += (randfn(0.0, 1.0) - low) * 0.04
			out.append(Vector2.ONE * (clampf(low * 5.0, -0.9, 0.9) if loud else 0.0))
		return out


## The microphone: off at first, open only while a minigame listens, its strength goes into the buttons of the step.
func _microphone() -> void:
	await _make(Vector2i(1920, 1080), "minigame")
	var m := MadeUpMic.new()
	CoreMic.shared().source = m
	eq(UiSettings.num("mic"), 0, "off until the player turns it on")
	game.d.blow = true
	await _hold_frames()
	ok(m.log.is_empty() and app.view.st.mic, "not opened while it is off, although the game listens")
	game.d.blow = false
	await _hold_frames()
	UiSettings.put("mic", 1)
	await _hold_frames()
	ok(m.log.is_empty(), "not opened in a game that does not listen")
	game.d.blow = true
	await _until(func(): return game.blown.size() == 2 and game.blown[1] > 0, 6000)
	eq(m.log, ["open "] as Array[String], "opened once")
	ok(game.blown.size() == 2 and game.blown[0] == 0 and game.blown[1] > 0, "a breath reaches player 1")
	m.loud = false
	await _until(func(): return game.blown[1] == 0, 6000)
	eq(game.blown, [0, 0], "and ends")
	app.open_menu()
	await frames(3)
	eq(m.log[-1], "close", "closed while the menu is open")
	app.resume()
	await _hold_frames()
	eq(m.log[-1], "open ", "open again")
	app.leave_game()
	eq(m.log[-1], "close", "closed when the game ends")
	app.show_only(MainMenu.at_state(MainMenu.S.OPTIONS))
	_menu()._choose_cat(1)
	UiSettings.put("micdev", 1)
	eq(UiSettings.values.micname, "Headset", "another microphone is kept by its name")
	var rows := _menu()._rows_of(1)
	var at := rows.find_custom(func(r: Dictionary) -> bool: return r.id == "mictest")
	rows[at].act.call()
	await frames(4)
	eq(m.log[-1], "open Headset", "the test opens the chosen one")
	_menu()._choose_cat(0)
	await frames(3)
	eq(m.log[-1], "close", "leaving the page closes it")
	var gate := RunnerSource.Gate.new()
	gate.blow[2] = 5
	var pads := PackedInt32Array([1, 0, 8, 0])
	gate.core = GateCore.new()
	gate.send_input(pads, GameSource.NO_TOUCH)
	eq(gate.core.got, PackedInt32Array([1, 0, 8 | 5 << 12, 0]), "bits 12 to 14 of the buttons")
	gate.blocked = true
	gate.send_input(pads, GameSource.NO_TOUCH)
	eq(gate.core.got, PackedInt32Array([0, 0, 0, 0]), "nothing while a menu is open")
	CoreMic.shared().source = null


class GateCore extends RefCounted:
	var got := PackedInt32Array()
	func send_input(pads: PackedInt32Array, _touch: Vector2i) -> void: got = pads.duplicate()
	func set_pens(_list: PackedInt32Array) -> void: pass
	func set_controls(_list: PackedInt32Array, _on: bool) -> void: pass


## Play Together, and Mario vs. Luigi for two on this PC: two views, the buttons go to the game, each has a button for his item.
func _versus_here() -> void:
	for split in 2:
		for v: Vector2 in SIZES.map(func(s): return Vector2(s)):
			var p := ConsolesView.plan_two(v, split)
			var parts: Array[Rect2] = [p[0].top, p[0].bottom, p[1].top, p[1].bottom]
			for i in 4:
				ok(Rect2(Vector2.ZERO, v).encloses(parts[i]), "view %d of split %d at %s fits" % [i, split, v])
				for j in i:
					ok(not parts[i].intersects(parts[j]), "nothing covers anything")
			ok(p[0].top.size == p[1].top.size and p[0].top.size.x >= v.x * 0.24, "both views are equally large at %s: %s" % [v, p[0].top.size])
	_fake_input()
	fake.names = ["Xbox Controller", "PS5 Controller"]
	await _make(Vector2i(1920, 1080), "level")
	app.leave_game()
	app.show_only(MainMenu.at_state(MainMenu.S.GAME))
	_menu()._hover(1)
	_menu()._accept()
	eq(_menu().state, MainMenu.S.WITH, "Play Together asks where")
	for i in 4:
		eq(_menu().sel, i, "four ways")
		key(KEY_DOWN)
	key(KEY_DOWN)
	key(KEY_ENTER)
	await _hold_frames()
	eq([game.versus, app.view.many.visible, app.view.many.versus, CoreInput.shared().party], [true, true, true, 2], "two views")
	game.touches.clear()
	fake.down["1 b0"] = true
	await frames(3)
	eq(game.pens[1], GameSource.NO_TOUCH, "a jump is no touch")
	fake.down = {"1 b8": true}
	await _hold_frames()
	eq(game.touches, [HudView.ITEM_SPOT + Vector2i(256, 0)] as Array[Vector2i], "the Touch button of the second controller is one tap on Luigi's item")
	fake.down.clear()
	await frames(3)
	app.leave_game()
	CoreInput.shared().party = 1


## Minigames for several players on this PC: a console each, a pointer each, also with one mouse for all.
func _consoles() -> void:
	for n in [2, 3, 4]:
		for v: Vector2 in SIZES.map(func(s): return Vector2(s)):
			var last := Rect2()
			for p in ConsolesView.plan(v, n, 0.0) + ConsolesView.plan(v, n, 66.0):
				var all := (p.head as Rect2).merge(p.bottom)
				ok(Rect2(Vector2.ZERO, v).encloses(all) and p.top.size.x >= 110.0 and absf(p.top.size.x / p.top.size.y - 4.0 / 3.0) < 0.02, "%d consoles at %s fit" % [n, v])
				ok(p.bottom.position == p.top.position + Vector2(0, p.top.size.y) and not all.intersects(last), "the lower screen is below the upper one, consoles side by side")
				last = all if p != ConsolesView.plan(v, n, 0.0)[-1] else Rect2()
	_fake_input()
	fake.names = ["Xbox Controller", "PS5 Controller", "Xbox Controller"]
	await _make(Vector2i(1920, 1080), "level")
	app.leave_game()
	app.show_only(MainMenu.at_state(MainMenu.S.MINI))
	await frames(2)
	for i in 4:
		eq(_menu().sel, i, "four choices")
		ok(MenuDraw.text_w(UiText.t(MainMenu.MINI_INFO[i]), 0.24) < 1200.0, "short words")
		key(KEY_DOWN)
	for i in 3:
		key(KEY_DOWN)
	key(KEY_ENTER)
	await _hold_frames()
	eq([game.minigames, app.view.many.visible, app.view.many.players(), CoreInput.shared().party], [4, true, 4, 4], "4 Players starts four consoles")
	var many := app.view.many
	game.touches.clear()
	fake.down["1 b0"] = true
	fake.down["2 b0"] = true
	await frames(3)
	eq(game.pens, [GameSource.NO_TOUCH, Vector2i(128, 96), Vector2i(128, 96), GameSource.NO_TOUCH] as Array[Vector2i], "the second and the third controller touch at the same time")
	fake.down.clear()
	fake.down["1 a0"] = 1.0
	await _hold_frames()
	ok(many.pointer[1].x > 140.0 and many.pointer[0] == Vector2(128, 96) and many.pointer[2] == Vector2(128, 96), "a stick moves only the pointer of its player")
	fake.down.clear()
	await frames(3)
	eq(game.pens[1], GameSource.NO_TOUCH, "let go")
	for i in 4:
		var r: Rect2 = many.places[i].bottom
		many.click(r.position + r.size * 0.25, true)
		await frames(2)
		eq(game.pens[i], Vector2i(64, 48), "the mouse touches the console it is on")
		many.mouse(r.end + Vector2(500, 500))
		await frames(2)
		eq(game.pens[i], Vector2i(255, 191), "and stays there while the button is held")
		many.click(r.end, false)
		await frames(2)
	app.open_menu()
	await frames(2)
	eq(game.pens, [GameSource.NO_TOUCH, GameSource.NO_TOUCH, GameSource.NO_TOUCH, GameSource.NO_TOUCH] as Array[Vector2i], "nobody touches while the menu is open")
	app.leave_game()
	CoreInput.shared().party = 1


## Two on this PC: two item boxes, each with the button of its own controller. A controller that is pulled out stops the game.
func _two_players() -> void:
	_fake_input()
	fake.names = ["Xbox Controller", "PS5 Controller"]
	await _make(Vector2i(1920, 1080), "level")
	CoreInput.shared().party = 2
	game.d.players = [{"slot": 0, "x": 0, "y": 0, "power": 0, "reserve": 1, "character": 0, "ready": true}, {"slot": 1, "x": 0, "y": 0, "power": 0, "reserve": 2, "character": 1, "ready": true}]
	await frames(3)
	eq([app.view.st.character, app.view.st.reserve, app.view.st.second.get("character"), app.view.st.second.get("reserve")], [0, 1, 1, 2], "the HUD knows the item of each player")
	var h := app.view.hud
	h.draw_with(MenuDraw.recorder(1.0))
	ok(h.areas.has("item") and h.areas.has("item2") and not h.areas["item"].intersects(h.areas["item2"]), "two boxes side by side")
	game.touches.clear()
	fake.down["1 b8"] = true
	await frames(2)
	fake.down.clear()
	await _hold_frames()
	eq(game.touches, [HudView.ITEM_SPOT + Vector2i(256, 0)] as Array[Vector2i], "the button of the second controller uses the item of player 2")
	game.touches.clear()
	fake.down["0 b8"] = true
	await frames(2)
	fake.down.clear()
	await _hold_frames()
	eq(game.touches, [HudView.ITEM_SPOT] as Array[Vector2i], "and the first one that of player 1")
	game.touches.clear()
	click((h.areas["item2"] as Rect2).get_center())
	await _hold_frames()
	eq(game.touches, [HudView.ITEM_SPOT + Vector2i(256, 0)] as Array[Vector2i], "a click on the second box, too")
	# Online: the guest sees himself, and only one box
	CoreInput.shared().party = 1
	app.view.st.pair = false
	app.view.st.me = 1
	game.d.players[1].reserve = 2
	app.view.st.update(game.state())
	eq([app.view.st.character, app.view.st.reserve, app.view.st.second.is_empty()], [1, 2, true], "the guest's HUD shows Luigi and his item")
	await frames(2)
	ok(app.stack.is_empty(), "the game runs")
	fake.names = ["Xbox Controller"]
	await frames(3)
	ok(app.top() is PauseScreen, "a used controller that is pulled out opens the menu")
	app.resume()
	await frames(2)
	fake.names = ["Xbox Controller", "PS5 Controller"]
	await frames(3)
	ok(app.stack.is_empty(), "plugging it in again changes nothing")
	fake.names = ["Xbox Controller"]
	await frames(3)
	ok(app.stack.is_empty(), "one that nobody used may go")
	fake.names = []
	app.leave_game()


func _play_flow() -> void:
	await _make(Vector2i(1920, 1080), "level")
	ok(not app.view.bottom.visible and app.view.top.visible, "one screen: only the main picture")
	await extra(8)
	await _hold_frames()
	eq(game.touches, [HudView.ITEM_SPOT] as Array[Vector2i], "the Touch button uses the item, once")
	eq(app.view.st.reserve, 0, "the item is gone from the HUD")
	game.touches.clear()
	game.d.players[0].reserve = 1
	await frames(2)
	var h := app.view.hud
	h.draw_with(MenuDraw.recorder(1.0))
	click((h.areas["item"] as Rect2).get_center())
	await _hold_frames()
	eq(game.touches, [HudView.ITEM_SPOT] as Array[Vector2i], "a mouse click on the item uses it")
	game.touches.clear()
	app.view.tap(HudView.ITEM_SPOT)
	for n in 5:
		app.view.step(0.5, true)
	eq(game.touches, [HudView.ITEM_SPOT] as Array[Vector2i], "a tap arrives once, also when every picture takes half a second")
	game.touches.clear()
	click(app.view.place.main.get_center())
	await _hold_frames(0.1)
	ok(game.touches.is_empty(), "a click on the main picture does nothing")
	# Looking at the original bottom screen
	await extra(7)
	ok(app.view.bottom.visible, "the bottom screen can be shown on request")
	await extra(7)
	ok(not app.view.bottom.visible, "and hidden again")
	# Tap length at different frame rates: the game must see at least three of its 60 steps per second
	for fps in [30.0, 60.0, 240.0, 1000.0]:
		var v := PlayView.new()
		v.tap(Vector2i(5, 5))
		var down := 0.0
		for i in int(fps):
			if v._touch(1.0 / fps).x >= 0:
				down += 1.0 / fps
		ok(down >= 0.03 and down < 0.08, "a tap at %d FPS lasts %.3f s" % [fps, down])
		v.free()
	for layout in [1, 2]:
		UiSettings.put("layout", layout)
		await frames(1)
		ok(app.view.bottom.visible and app.view.hud.how == "none", "DS layout %d shows both screens and no extra HUD" % layout)
	UiSettings.put("layout", 0)
	# The game draws the whole window itself (Deluxe graphics)
	game.own = true
	await frames(2)
	ok(not app.view.top.visible and h.how == "over" and h.counters, "Deluxe graphics: no DS picture on top, and the HUD shows coins and time")
	game.own = false
	await frames(2)
	ok(app.view.top.visible, "and back")
	# The game's own way out, and a crash
	game.d["left"] = 1
	await frames(2)
	ok(not app.game_running() and app.top() is MainMenu, "a game that left for the title brings the menu")
	app.play_mode("vanilla")
	game.d.erase("left")
	game.on_crash.call("The game ended by itself.")
	await frames(2)
	ok(app.top() is AskScreen and (app.top() as AskScreen).text.contains("ended by itself"), "a crash is explained")
	eq(app.top().focused().id, "choice0", "Start Again is chosen")
	pad(JOY_BUTTON_A)
	ok(app.game_running() and app.stack.is_empty(), "Start Again starts it")
	game.on_crash.call("")
	await frames(2)
	pad(JOY_BUTTON_DPAD_RIGHT)
	pad(JOY_BUTTON_A)
	ok(not app.game_running() and app.top() is MainMenu, "Back to Menu leaves it")


func _map_flow() -> void:
	await _make(Vector2i(1920, 1080), "map")
	var h := app.view.hud
	await extra(8)
	eq(h.picking, 0, "the Touch button opens the world list")
	var seen := game.inputs
	await frames(5)
	eq(game.inputs, seen, "the game gets no buttons while choosing")
	pad(JOY_BUTTON_DPAD_RIGHT)
	pad(JOY_BUTTON_DPAD_RIGHT)
	eq(h.picking, 3, "closed worlds are skipped")
	pad(JOY_BUTTON_DPAD_RIGHT)
	eq(h.picking, 0, "the list goes around")
	pad(JOY_BUTTON_DPAD_LEFT)
	pad(JOY_BUTTON_A)
	await _hold_frames()
	eq(game.touches, [HudView.WORLD_SPOTS[3]] as Array[Vector2i], "the world is touched on the bottom screen")
	eq(app.view.st.world, 4, "and the game goes there")
	eq(h.picking, -1, "the list closes")
	h.draw_with(MenuDraw.recorder(1.0))
	click((h.areas["worlds"] as Rect2).get_center())
	eq(h.picking, 3, "a click on Worlds opens the list")
	h.now += 9.0
	h.draw_with(MenuDraw.recorder(1.0))
	click((h.areas["world1"] as Rect2).get_center())
	await _hold_frames()
	eq(app.view.st.world, 2, "a world can be clicked")
	game.touches.clear()
	app.view.pick(true)
	h.now += 9.0
	h.draw_with(MenuDraw.recorder(1.0))
	click((h.areas["world5"] as Rect2).get_center())
	await _hold_frames(0.15)
	ok(game.touches.is_empty(), "a closed world does nothing")
	key(KEY_ESCAPE)
	eq(h.picking, -1, "Back closes the list")
	ok(app.stack.is_empty(), "and does not open the menu")


func _touch_flow() -> void:
	for touch in 3:
		await _make(Vector2i(1920, 1080), "minigame")
		UiSettings.put("touch", touch)
		await frames(2)
		var r: Rect2 = app.view.place.sub
		ok(app.view.bottom.visible, "minigames show the bottom screen")
		for p in [Vector2(3, 3), Vector2(128, 96), Vector2(250, 188)]:
			game.touches.clear()
			click(r.position + (p + Vector2(0.5, 0.5)) / Vector2(256, 192) * r.size, false)
			await frames(3)
			ok(game.touches.size() == 1 and Vector2(game.touches[0]).distance_to(p) < 1.1, "mouse at %s touches %s" % [p, game.touches])
			ok(app.view.mouse_down, "and holds, for dragging")
			var up := InputEventMouseButton.new()
			up.button_index = MOUSE_BUTTON_LEFT
			up.position = r.get_center()
			send(up)
			await frames(2)
			ok(not game._down, "letting go ends the touch")
	# Stick pointer
	game.touches.clear()
	app.view.pointer = Vector2(128, 96)
	for i in 60:
		app.view.push_pointer(Vector2(1, 0), 1.0 / 60.0)
	eq(app.view.pointer, Vector2(255, 96), "a full push crosses half the screen within a second and stops at the edge")
	app.view.pointer = Vector2(128, 96)
	for i in 60:
		app.view.push_pointer(Vector2(0.4, 0), 1.0 / 60.0)
	ok(app.view.pointer.x > 130 and app.view.pointer.x < 170, "a light push aims slowly: %s" % app.view.pointer)
	app.view.push_pointer(Vector2(0.1, 0.1), 1.0)
	fake.down["0 b8"] = true
	await frames(3)
	ok(game.touches.size() == 1 and game._down, "the Touch button presses at the pointer and holds")
	fake.down.clear()
	await frames(3)
	ok(not game._down, "and lets go")
	var before := UiSettings.num("touch")
	await extra(7)
	eq(UiSettings.num("touch"), (before + 1) % 3, "screen sizes change with one button")


func _menu_flow() -> void:
	await _make(Vector2i(1920, 1080), "level")
	key(KEY_ENTER)
	pad(JOY_BUTTON_START)
	ok(app.stack.is_empty(), "Start is left to the original pause menu")
	await extra(4)
	ok(app.top() is PauseScreen and game.paused, "Select opens the menu and the core stops")
	ok(not app.view.hud.visible, "the HUD makes room for the menu")
	var seen := game.inputs
	await frames(3)
	eq(game.inputs, seen, "no game frames while the menu is open")
	key(KEY_ESCAPE)
	await frames(1)
	ok(app.stack.is_empty() and not game.paused, "Back continues")
	# The button that closed the menu must not act in the game
	app.open_menu()
	var e := InputEventJoypadButton.new()
	e.button_index = JOY_BUTTON_A
	e.pressed = true
	send(e)
	seen = game.inputs
	await frames(4)
	eq(game.inputs, seen, "A closed the menu and is still held: the game sees no buttons")
	e = e.duplicate()
	e.pressed = false
	send(e)
	await frames(3)
	ok(game.inputs > seen, "after letting go the game gets buttons again")
	# Everything inside the menu
	app.open_menu()
	var was := UiSettings.num("graphics")
	app.top().focus_id("graphics")
	key(KEY_ENTER)
	eq(UiSettings.num("graphics"), 1 - was, "Graphics switches between Classic and Deluxe")
	ok(app.top().item("graphics").label.ends_with(["Classic", "Deluxe"][1 - was]), "and the button says so")
	key(KEY_F8)
	eq(UiSettings.num("graphics"), was, "F8 does the same at any time")
	for page in [["options", MainMenu.S.OPTIONS], ["controls", MainMenu.S.REMAP]]:
		app.top().focus_id(page[0])
		key(KEY_ENTER)
		ok(app.top() is MainMenu and _menu().state == page[1], page[0] + " opens from the menu")
		key(KEY_ESCAPE)
		ok(app.top() is PauseScreen, "Back returns to the menu")
		eq(app.top().focused().id, page[0], "with the focus where it was")
	# The HUD moves its Star Coins and the stored item as the game does (Seimy, first demo)
	var coins_seen := GameState.new()
	coins_seen.update({"scene": "level", "star_coins": [true, false, true], "panel": [0, 4096, 4096, 4096, 0, 0]})
	eq(coins_seen.star_coins, [false, false, true] as Array[bool], "a Star Coin that still flies is not in the HUD yet")
	var came := coins_seen.update({"scene": "level", "star_coins": [true, false, true], "panel": [4300, 4096, 4096, 4096, 0, 0]})
	ok(coins_seen.star_coins[0] and came.has("star0"), "and appears when the game puts it there")
	eq(CoreNames.default_bindings(CoreNames.ADAPTER).swap_screens, ["", ""], "the C-stick opens no second screen")
	eq(CoreNames.default_bindings(CoreNames.KEYBOARD).graphics, ["", ""], "no letter changes the graphics")
	eq(CoreOptions.DEFAULTS.graphics, CoreOptions.Graphics.CLASSIC, "a new player starts with Classic")
	# Report a bug: from the menu and with F1, typed like in every text field
	var got: Array[String] = []
	app.bug.post = func(body: String) -> bool: got.append(body); return got.size() > 1
	app.top().focus_id("bug")
	key(KEY_ENTER)
	ok(app.top() is ReportScreen, "Report a Bug opens")
	for letter in "w a!":
		var typed := InputEventKey.new()
		typed.pressed = true
		typed.unicode = letter.unicode_at(0)
		typed.keycode = letter.to_upper().unicode_at(0) as Key
		typed.physical_keycode = typed.keycode
		send(typed)
		typed = typed.duplicate()
		typed.pressed = false
		send(typed)
	eq((app.top() as ReportScreen).text, "w a!", "letters that also move Mario are text here")
	key(KEY_BACKSPACE)
	key(KEY_ENTER)
	ok(app.top() is PauseScreen, "Enter sends it and goes back")
	await frames(3)
	eq(got.size(), 1, "the report was sent at once")
	eq(app.bug.waiting().size(), 1, "without a connection it is kept")
	app.bug._wait = 0.0
	await frames(3)
	eq([got.size(), app.bug.waiting().size()], [2, 0], "and sent again later, once")
	var sent: Dictionary = JSON.parse_string(got[1])
	ok(sent.text == "w a" and "World" in sent.place, "with the words and the place: " + str(sent.place))
	key(KEY_F1)
	ok(app.top() is ReportScreen, "F1 opens it at any time")
	key(KEY_F1)
	key(KEY_ESCAPE)
	ok(app.top() is PauseScreen and got.size() == 2, "Esc closes it, nothing is sent")
	app.top().focus_id("menu")
	key(KEY_ENTER)
	ok(app.top() is AskScreen, "leaving asks first")
	eq(app.top().focused().id, "choice1", "with the safe answer chosen")
	key(KEY_ENTER)
	ok(app.top() is PauseScreen and app.game_running(), "No goes back")
	key(KEY_ENTER)
	key(KEY_LEFT)
	key(KEY_ENTER)
	ok(app.top() is MainMenu and not app.game_running(), "Yes leaves the game")
	quits = 0
	_open("title")
	key(KEY_ESCAPE)
	key(KEY_LEFT)
	key(KEY_ENTER)
	eq(quits, 1, "Back on the title and Yes quits")
	# Confirm button follows the setting
	UiSettings.put("confirm", 2)
	_open("files")
	pad(JOY_BUTTON_A)
	eq(_menu().state, MainMenu.S.GAME, "with the right button as confirm, the bottom one is Back")
	pad(JOY_BUTTON_B)
	eq(_menu().state, MainMenu.S.FILES, "and the right one confirms")


func _options_flow() -> void:
	await _make(Vector2i(1920, 1080), "level")
	app.open_menu()
	app.push(MainMenu.options())
	var m := _menu()
	# Each row changes its setting with left, right and the mouse, and comes back after a full round
	for t in 4:
		m._choose_cat(t)
		for r in m._rows_of(t):
			if r.act.is_valid() or r.id in ["lang", "monitor"]:
				continue
			_row(r.id)
			var was := UiSettings.num(r.id)
			if not r.on:
				key(KEY_RIGHT)
				eq(UiSettings.num(r.id), was, "%s is switched off and does not change" % r.id)
				eq(UiSound.last, "no", "%s says so" % r.id)
				continue
			if r.id in MainMenu.LEVELS:
				for n in 12:
					key(KEY_LEFT)
				eq(UiSettings.num(r.id), 0, "%s stops at the end" % r.id)
				for n in was:
					key(KEY_RIGHT)
				eq(UiSettings.num(r.id), was, "%s goes up again" % r.id)
				continue
			for n in r.words.size():
				key(KEY_RIGHT)
			eq(UiSettings.num(r.id), was, "%s goes around" % r.id)
			key(KEY_LEFT)
			eq(UiSettings.num(r.id), posmod(was - 1, r.words.size()), "%s is stored" % r.id)
			for p in m.pieces:
				if (p.key as String).begins_with("row%d_%d_" % [t, m.row]):
					click(Vector2(p.r.end.x - 40.0, p.r.get_center().y) * m.k)
					break
			eq(UiSettings.num(r.id), was, "%s: click on the right arrow" % r.id)
	m._choose_cat(0)
	UiSettings.put("window", 0)
	ok(not _row("size").on, "window size is off in fullscreen")
	_row("window")
	key(KEY_LEFT)
	ok(_row("size").on, "and on in a window")
	key(KEY_ESCAPE)
	UiSettings.load_file()
	eq(UiSettings.num("window"), 2, "closing the options writes them to disk")


func _save_flow() -> void:
	await _make(Vector2i(1920, 1080), "level")
	app.make_source = func(): game = FakeGame.new(); return game
	SaveVault.store("vanilla", UiTestSaves.sample())
	_open("options4")
	next_file = UiSettings.path.get_base_dir() + "/exported.sav"
	_row("export")
	key(KEY_ENTER)
	ok(FileAccess.file_exists(next_file) and app._toast == UiText.t("save.exported"), "export writes a file and says so")
	_row("erase")
	key(KEY_ENTER)
	ok(app.top() is AskScreen, "erase asks first")
	key(KEY_LEFT)
	var first := game
	key(KEY_ENTER)
	ok(SaveVault.is_blank(SaveVault.load_save("vanilla")), "erase after Yes")
	ok(game != first and app.game_running(), "the running game starts again with the new save")
	eq(first.stopped, "dropped", "and the old game does not write over it")
	_open("options4")
	ok(not _row("erase").on and not _row("export").on and _row("undo").on, "only what is possible is on")
	_row("import")
	key(KEY_ENTER)
	ok(app.top() is AskScreen, "import asks first")
	key(KEY_LEFT)
	key(KEY_ENTER)
	eq(SaveVault.load_save("vanilla"), UiTestSaves.sample(), "import brings the save in")
	app.leave_game()
	_open("options4")
	_row("which")
	key(KEY_RIGHT)
	ok(_menu().game == 1 and not _row("export").on, "Deluxe has its own, empty save")
	next_file = ""
	# One file at a time, on the file screen
	var m := _open("files") as MainMenu
	pad(JOY_BUTTON_Y)
	ok(m.files[2].used, "Copy fills the empty file")
	pad(JOY_BUTTON_DPAD_LEFT)
	pad(JOY_BUTTON_X)
	key(KEY_LEFT)
	key(KEY_ENTER)
	ok(not m.files[2].used and m.files[0].used, "Erase empties only the chosen file")


# --- With scripts/core ---------------------------------------------------------------------------

## Stand-in for the engine's input, so bindings can be tested without a real controller.
class FakePads extends RefCounted:
	var down := {}
	var names := ["Xbox Wireless Controller"]
	var away := []                # numbers that are not plugged in now
	func pads() -> Array[int]:
		var out: Array[int] = []
		out.assign(range(names.size()).filter(func(i: int) -> bool: return not i in away))
		return out
	func pad_name(i: int) -> String: return names[i]
	var same := false             # all of one kind, so the engine gives them the same id
	func pad_guid(i: int) -> String: return "test" if same else "test%d" % i
	func pad_info(_i: int) -> Dictionary: return {"vendor_id": 0x045e}
	func key(code: int) -> bool: return down.get("k%d" % code, false)
	func button(i: int, n: int) -> bool: return down.get("%d b%d" % [i, n], false)
	func axis(i: int, n: int) -> float: return down.get("%d a%d" % [i, n], 0.0)
	func rumble(_i: int, _strength: float, _seconds: float) -> void: pass


func _fake_input() -> void:
	CoreProfile.folder = UiSettings.path.get_base_dir() + "/controls"
	CoreOptions.settings_file = UiSettings.path.get_base_dir() + "/core_options.cfg"
	for f in DirAccess.get_files_at(CoreProfile.folder) if DirAccess.dir_exists_absolute(CoreProfile.folder) else PackedStringArray():
		DirAccess.remove_absolute(CoreProfile.folder + "/" + f)
	fake = FakePads.new()
	CoreInput._shared = CoreInput.new()
	CoreInput._shared.start(fake, null)


func _controls() -> void:
	_fake_input()
	await _make(Vector2i(1920, 1080))
	_open("remap")
	var m := _menu()
	var c := m.controls_page
	eq(c.dev.kind, CoreNames.XBOX, "the controller is shown first")
	var go := func(id: String, slot: int):
		m.row = c.rows().find(id)
		c.col = slot
		m._build()
	key(KEY_RIGHT)
	eq(c.col, 1, "right goes to the second button")
	# Run gets a button that Look Right had: the conflict is shown and swapped with one press
	go.call("y", 0)
	var old := c.dev.profile.binding("y", 0)
	key(KEY_ENTER)
	ok(c.capture.active, "Enter starts waiting for a button")
	fake.down["0 b10"] = true
	await frames(2)
	fake.down.clear()
	await frames(2)
	eq(c.dev.profile.binding("y", 0), "b10", "the pressed button is stored")
	ok(c.dev.profile.binding("r", 0) == "" and c.note().contains("R: Look Right"), "what lost it is named: " + c.note())
	pad(JOY_BUTTON_X)
	eq(c.dev.profile.binding("r", 0), old, "one press swaps")
	ok(c.swap.is_empty() and c.preset_of(c.dev.profile) == 2, "then it is done, and the layout is the player's own")
	pad(JOY_BUTTON_X)
	eq(c.dev.profile.binding("y", 0), old, "Reset brings one action back")
	pad(JOY_BUTTON_X)
	eq(c.dev.profile.binding("y", 0), "", "and Clear empties a normal one")
	pad(JOY_BUTTON_X)
	# From the picture
	c.pick("b9")
	ok(c.note().contains("LB") and m.row == c.rows().find("l"), "a button on the picture is named and its action is chosen")
	go.call("use_item", 0)
	pad(JOY_BUTTON_A)
	eq(c.dev.profile.binding("use_item", 0), "b9", "the action gets that button")
	# Waiting ignores menu input, Esc stops it
	key(KEY_ENTER)
	var row := m.row
	pad(JOY_BUTTON_DPAD_DOWN)
	eq(m.row, row, "the focus does not move while waiting")
	key(KEY_ESCAPE)
	ok(not c.capture.active and app.top() == m and m.state == MainMenu.S.REMAP, "Esc only stops waiting")
	# Settings
	pad(JOY_BUTTON_Y)
	eq(c.tab, MenuControls.Tab.SETTINGS, "Y opens the settings")
	go.call("preset", 0)
	key(KEY_RIGHT)
	ok(c.preset_of(c.dev.profile) == 1 and c.dev.profile.binding("y", 1) == "a5+", "preset Modern: Run on the trigger")
	key(KEY_RIGHT)
	eq(c.preset_of(c.dev.profile), 0, "preset Original")
	go.call("deadzone", 0)
	var zone := c.dev.profile.deadzone
	key(KEY_RIGHT)
	ok(c.dev.profile.deadzone > zone and CoreProfile.open(c.dev.profile.id, c.dev.kind).deadzone > zone, "the dead zone is stored for this controller")
	for kind in [CoreNames.KEYBOARD, CoreNames.XBOX, CoreNames.PLAYSTATION, CoreNames.SWITCH, CoreNames.ADAPTER, CoreNames.GC_PAD, CoreNames.GENERIC]:
		var p := MenuControls.preset(kind, true)
		var used := {}
		for a in p:
			for code: String in p[a]:
				if code != "":
					ok(CoreNames.is_code(kind, code) and not used.has(code), "Modern for %s: %s once" % [kind, code])
					used[code] = true
	# Players
	pad(JOY_BUTTON_Y)
	eq(c.tab, MenuControls.Tab.PLAYERS, "Y opens the players")
	c._card = 1
	var was: int = MenuControls.devices()[1].player
	pad(JOY_BUTTON_DPAD_UP)
	ok(MenuControls.devices()[1].player != was, "up changes the player")
	CoreOptions.set_device_player(MenuControls.devices()[1].id, 0)
	pad(JOY_BUTTON_Y)
	# Another device takes the page when it is used, but not the one that only moves through the menu
	pad(JOY_BUTTON_LEFT_SHOULDER)
	eq(c.dev.kind, CoreNames.KEYBOARD, "the shoulder button changes the device")
	await frames(2)
	fake.down["0 b12"] = true
	await frames(2)
	fake.down.clear()
	await frames(2)
	eq(c.dev.kind, CoreNames.KEYBOARD, "the pad that chose it does not take the page back")
	c._pinned = ""
	fake.down["0 b0"] = true
	await frames(2)
	fake.down.clear()
	eq(c.dev.kind, CoreNames.XBOX, "a used controller shows itself")
	c.choose(MenuControls.devices()[0])
	go.call("a", 1)
	key(KEY_ENTER)
	key(KEY_J)
	eq(c.dev.profile.binding("a", 1), "k%d" % KEY_J, "a key is stored")
	pad(JOY_BUTTON_Y)
	go.call("reset", 0)
	key(KEY_ENTER)
	ok(app.top() is AskScreen, "reset for all asks first")
	key(KEY_LEFT)
	key(KEY_ENTER)
	eq(c.dev.profile.binding("a", 1), "", "and brings the normal keys back")
	for kind in ["Xbox", "DualSense", "Nintendo Switch Pro Controller", "GameCube", "Thing"]:
		fake.names = [kind]
		CoreInput.shared().poll()
		c.dev = MenuControls.devices()[-1]
		for v in [Vector2i(1280, 720), Vector2i(1024, 768), Vector2i(3440, 1440)]:
			port.size = v
			for t in 3:
				c.show_tab(t)
				await frames(1)
				m.now += 9.0
				_check_screen(m, "controls %s tab %d %s" % [kind, t, v])
	fake.names = []
	CoreInput.shared().poll()
	await frames(1)
	ok(c.dev != null and m.pieces.size() > 0, "unplugging the controller is survived")
	key(KEY_ESCAPE)
	eq(m.state, MainMenu.S.OPTIONS, "Back closes the page")
	_fake_input()


## Play a Friend against the made-up service: create, code, room, ready, start, and everything that can go wrong.
func _online_flow() -> void:
	await _make(Vector2i(1920, 1080))
	var f := FakeProvider.new()
	var other := FakeProvider.new()
	other.problem = "Not here."
	app.make_providers = func(): return [other, f]
	app.make_source = func(): game = FakeGame.new(); return game
	var m := _open("game") as MainMenu
	pad(JOY_BUTTON_DPAD_DOWN)
	pad(JOY_BUTTON_A)
	eq(m.state, MainMenu.S.WITH, "the second entry asks how to play together")
	pad(JOY_BUTTON_A)
	eq(m.state, MainMenu.S.ONLINE, "Online opens Play a Friend")
	ok(m.online.p == f, "the first service that can be used is chosen")
	pad(JOY_BUTTON_DPAD_UP)
	pad(JOY_BUTTON_DPAD_RIGHT)
	ok(m.online.p == other, "another service can be chosen")
	pad(JOY_BUTTON_DPAD_DOWN)
	pad(JOY_BUTTON_A)
	ok(not other.ways.has("create") and m.online.problem == "Not here.", "a service that cannot be used says why and is not called")
	m.online._use(1)
	eq(m.online.game, 1, "co-op is offered first")
	m.online.game = 0
	pad(JOY_BUTTON_A)
	eq(f.ways.get("create"), [{"mode": "versus"}, false], "a private room is asked for, never a public one")
	f.breaks("No answer.")
	ok(m.online.page == MenuOnline.Page.HOME and m.online.problem == "No answer.", "a failure is shown in the service's own words")
	pad(JOY_BUTTON_A)
	f.opened()
	eq(m.online.page, MenuOnline.Page.ROOM, "the room opens when it is there")
	await _room_check(m, "alone")
	pad(JOY_BUTTON_X)
	eq(m._say_text, UiText.t("online.copied"), "the code can be copied")
	f.arrive("A Very Long Player Name 123")
	await _room_check(m, "with a friend")
	pad(JOY_BUTTON_A)
	ok(not m.online._can_start() and UiSound.last == "no", "the host cannot start before the friend is ready")
	f.friend(true)
	await _room_check(m, "all ready")
	f.gone()
	ok(m._say_text.contains("left") and not m.online._can_start(), "a friend who leaves is named, and the game cannot start")
	f.arrive()
	f.friend(true)
	pad(JOY_BUTTON_A)
	ok(app.game_running() and game.online == f and app.stack.is_empty(), "the host starts the game, and the game gets the service")
	game.friend = {"name": "Anna", "ping": 40.0, "loss": 0.0, "message": "Waiting for Anna"}
	await frames(2)
	var d := MenuDraw.recorder(1.0)
	app.view.hud.draw_with(d)
	ok(d.texts.any(func(t): return t.text == "Anna") and d.texts.any(func(t): return t.text == "Waiting for Anna"), "the HUD shows the friend and the waiting message")
	eq(app.view._told, "", "and nobody else does")
	game.show_scene("other")
	await frames(2)
	eq(app.view._told, "Waiting for Anna", "without a HUD, in the minigames, it is shown, too")
	game.show_scene("level")
	await frames(2)
	f.ways.clear()
	app.leave_game()
	ok(f.ways.has("leave") and app.online_with == null, "leaving the game leaves the room")
	eq([MenuOnline.quality(0, 0), MenuOnline.quality(40, 0), MenuOnline.quality(120, 0), MenuOnline.quality(200, 0), MenuOnline.quality(60, 0.2)], [0, 4, 3, 2, 1], "signal bars")
	# Joining with a code
	m = _open("online") as MainMenu
	m.online._use(1)
	m.sel = 1
	pad(JOY_BUTTON_A)
	eq(m.online.page, MenuOnline.Page.CODE, "Join asks for the code")
	pad(JOY_BUTTON_A)
	eq(m.online.typed, "a", "the pad types")
	for c in [KEY_B, KEY_7, KEY_W, KEY_X]:
		var e := InputEventKey.new()
		e.keycode = c
		e.physical_keycode = c
		e.unicode = char(c).to_lower().unicode_at(0)
		e.pressed = true
		send(e)
		e = e.duplicate()
		e.pressed = false
		send(e)
	eq(m.online.typed, "ab7wx", "so does the keyboard, and no letter is taken for a menu key")
	await _room_check(m, "code")
	pad(JOY_BUTTON_X)
	eq(m.online.typed, "ab7w", "X deletes")
	pad(JOY_BUTTON_Y)
	eq(f.ways.get("join"), "ab7w", "Y joins")
	f.opened(false)
	eq(m.online.page, MenuOnline.Page.ROOM, "and the room opens")
	f.friend(true)
	f.set_ready(true)
	ok(not m.online._can_start(), "only the host can start")
	pad(JOY_BUTTON_B)
	ok(app.top() is AskScreen, "leaving a room asks first")
	pad(JOY_BUTTON_DPAD_LEFT)
	pad(JOY_BUTTON_A)
	ok(m.online.page == MenuOnline.Page.HOME and f.state == NetProvider.State.OFF, "Yes leaves it")
	m.sel = 1
	pad(JOY_BUTTON_A)
	m.online.paste("VD1" + "x".repeat(200))
	eq((f.ways.join as String).length(), 203, "a whole invitation is used at once")
	pad(JOY_BUTTON_B)
	pad(JOY_BUTTON_B)
	eq(m.state, MainMenu.S.WITH, "Back to Play Together")
	pad(JOY_BUTTON_A)
	m.online.game = 0
	m.online._change(2, -1)
	eq([m.online.game, m.online._settings().mode, m.online._settings().has("luck")], [2, "minigames", true], "the minigames can be chosen for a room")
	m.sel = 0
	pad(JOY_BUTTON_A)
	f.opened()
	await _room_check(m, "minigames alone")
	for i in 3:
		f.members.append({"id": "x%d" % i, "name": "Friend %d" % i, "ready": true, "host": false, "me": false, "way": "direct"})
		f.changed.emit()
		await _room_check(m, "minigames with %d friends" % (i + 1))
	ok(m.online._can_start(), "and started with four")
	pad(JOY_BUTTON_B)
	key(KEY_LEFT)
	key(KEY_ENTER)
	pad(JOY_BUTTON_B)
	pad(JOY_BUTTON_B)
	eq(m.state, MainMenu.S.GAME, "Back to Select a Game")


## Friends without a service: what each of them has to do next, with a made-up clipboard.
func _online_texts() -> void:
	const INVITE := "VD3JdkqWn2mVx7Qp4RtYb81LsZc6Ua"
	const ANSWER := "VD9fKw3LmPq5XzT2bN"
	var f := FakeDirect.new()
	app.make_providers = func() -> Array[NetProvider]: return [f]
	# The friend
	var m := _open("online") as MainMenu
	var o: MenuOnline = m.online
	o.board = ["something private"]
	m.sel = 1
	pad(JOY_BUTTON_A)
	ok(app.top() is AskScreen and o.page == MenuOnline.Page.TEXT and o.clip == -1, "Join asks before it looks into the clipboard")
	m.now += 9.0
	o.poll()
	ok(not f.ways.has("join") and o._taken == "", "and does not look before somebody says Yes")
	pad(JOY_BUTTON_DPAD_LEFT)
	pad(JOY_BUTTON_A)
	eq(o.clip, 1, "Yes")
	await _room_check(m, "text get")
	o.poll()
	ok(not f.ways.has("join"), "another text in the clipboard is left alone")
	o.board[0] = "Max: here it is " + INVITE + " come in!"
	m.now += 1.0
	o.poll()
	eq(f.ways.get("join"), INVITE, "the invitation is taken out of the message by itself")
	eq(o.step(), MenuOnline.Step.WAIT, "a moment without anything to do")
	f.text = ANSWER
	m.now += 3.0
	o.poll()
	ok(o.board[0] == ANSWER and o.step() == MenuOnline.Step.SENT, "the answer is copied by itself")
	await _room_check(m, "text sent")
	f.now.own = "hard"
	f.now.friend = "hard"
	m.now += 21.0
	o.poll()
	ok(o.ways_out().contains("Both") and o.ways_out().contains("47653") and o.ways_out().contains("192.168.0.5"), "two difficult routers: says what one of them can do")
	await _room_check(m, "text ways out")
	f.opened(false)
	eq(o.page, MenuOnline.Page.ROOM, "the room opens")
	f.leave()
	# The host
	f = FakeDirect.new()
	app.make_providers = func() -> Array[NetProvider]: return [f]
	m = _open("online") as MainMenu
	o = m.online
	o.board = ["something private"]
	pad(JOY_BUTTON_A)
	f.opened()
	eq(o._status(), UiText.t("online.host.0"), "the host waits for the invitation")
	pad(JOY_BUTTON_A)
	eq(o.board[0], "something private", "and cannot copy one that is not complete")
	f.text = INVITE
	o.poll()
	eq(o._status(), UiText.t("online.host.1"), "then copies it")
	await _room_check(m, "room invitation")
	pad(JOY_BUTTON_A)
	ok(o.board[0] == INVITE and app.top() is AskScreen, "A copies it and asks about the clipboard")
	pad(JOY_BUTTON_A)
	eq(o.clip, -1, "No is the safe answer")
	o.board[0] = ANSWER
	m.now += 9.0
	o.poll()
	ok(not f.answered and o._status() == UiText.t("online.host.2b"), "after No the clipboard is left alone")
	await _room_check(m, "room answer")
	pad(JOY_BUTTON_A)
	ok(f.answered and f.ways.answer == ANSWER, "a press takes the answer")
	f.now.friend = "hard"
	m.now += 60.0
	o.poll()
	ok(app.top() is AskScreen and (app.top() as AskScreen).text.contains("friend's router"), "no way yet: says which router is the difficult one")
	pad(JOY_BUTTON_A)
	f.arrive()
	ok(not o._can_start(), "the friend is there")
	f.leave()


## Minigames with several players at one PC: seats, who sits where, whose controller, and a match that goes on without one.
func _online_seats() -> void:
	_fake_input()
	fake.names = ["Xbox Controller", "Xbox Controller"]
	fake.same = true
	CoreInput.shared().poll()
	var f := FakeDirect.new()
	f.share = true
	app.make_providers = func() -> Array[NetProvider]: return [f]
	app.make_source = func(): game = FakeGame.new(); return game
	var m := _open("online") as MainMenu
	var o: MenuOnline = m.online
	o.game = 2
	o.board = ["nothing"]
	pad(JOY_BUTTON_A)
	f.text = "VD3JdkqWn2mVx7Qp4RtYb81LsZc6Ua"
	f.opened()
	f.members[0].seats = 1
	f.members[0].id = "0"
	eq(o.seated().map(func(q: Dictionary) -> String: return q.pad), ["Xbox Controller"], "one player at this PC")
	await _room_check(m, "seats alone")
	pad(JOY_BUTTON_DPAD_LEFT)
	ok(not f.ways.has("seats"), "never less than one")
	pad(JOY_BUTTON_DPAD_RIGHT)
	eq([f.ways.get("seats"), o.seated().size(), CoreInput.shared().party], [2, 2, 2], "right: one more player here")
	pad(JOY_BUTTON_DPAD_RIGHT)
	eq(o.seated().map(func(q: Dictionary) -> String: return "%s, %s" % [q.name, q.pad]), ["Max, Xbox Controller", "Max (2), Xbox Controller", "Max (3), Keyboard and Mouse"], "everybody has a name and a controller")
	await _room_check(m, "seats three")
	f.ways.erase("seats")
	pad(JOY_BUTTON_DPAD_RIGHT)
	ok(not f.ways.has("seats") and UiSound.last == "no", "three at most: a friend has to fit in")
	f.members.append({"id": "2", "name": "Anna", "ready": true, "host": false, "me": false, "way": "direct", "seats": 1})
	f.changed.emit()
	eq([f.players(), f.own_first(), o._free(), o.all_ready()], [4, 0, false, true], "3 + 1")
	await _room_check(m, "seats 3 + 1")
	pad(JOY_BUTTON_DPAD_LEFT)
	eq([f.players(), o._free()], [3, true], "left: one less, and the seat is free again")
	eq(o._invitation(), f.text, "the next friend gets the first free place")
	f.members[1].seats = 2
	f.changed.emit()
	f.ways.erase("seats")
	pad(JOY_BUTTON_DPAD_RIGHT)
	ok(not f.ways.has("seats") and m._say_text == UiText.t("online.full"), "a fifth player is refused, with words")
	o.copy()
	ok(o._copied == "", "and nobody else is invited")
	await _room_check(m, "seats 2 + 2")
	# In the match: two controllers of one kind, one is pulled out
	CoreInput.shared().keep_seats(true)
	var input := CoreInput.shared()
	var who := func() -> Array: input.poll(); return input.devices.map(func(d: CoreDevice) -> Array: return [d.index, input.seat(d)])
	eq(who.call(), [[-1, 0], [0, 0], [1, 1]], "both have a place, the keyboard helps player 1")
	fake.away = [0]
	eq(who.call(), [[-1, 0], [1, 1]], "without the first one the second stays player 2, and the keyboard plays for player 1")
	fake.away = []
	eq(who.call(), [[-1, 0], [0, 0], [1, 1]], "it comes back to its place")
	fake.away = [1]
	eq(who.call(), [[-1, 1], [0, 0]], "without the second one the keyboard is player 2")
	fake.names.append("PS5 Controller")
	eq(who.call(), [[-1, 0], [0, 0], [2, 1]], "another controller takes the empty place")
	input.keep_seats(false)
	fake.away = []
	fake.names.resize(2)
	input.party = 1
	input.poll()
	f.leave()


func _room_check(m: MainMenu, what: String) -> void:
	for v in [Vector2i(1280, 720), Vector2i(1024, 768), Vector2i(3440, 1440)]:
		port.size = v
		await frames(1)
		m.now += 9.0
		_check_screen(m, "online %s %s" % [what, v])
	port.size = Vector2i(1920, 1080)
	await frames(1)


## The page Deluxe Look: every style, every part, and what is stored.
func _look_flow() -> void:
	await _make(Vector2i(1920, 1080))
	CoreOptions.set_deluxe_style("golden")
	ok(MenuLook.styles().size() >= 10 and MenuLook.title("golden") == "Golden Evening" and MenuLook.title("I_clay") == "Clay", "styles have proper names")
	eq(MenuLook.styles()[0], "meadow", "in a fixed order")
	ok(MenuLook.is_whole("J_paper") and not MenuLook.is_whole("mist"), "styles with a builder of their own are whole")
	eq(MenuLook.write(MenuLook.read("golden, sky=meadow, hills=golden")), "golden, sky=meadow", "a mix is written as short as possible")
	var m := _open("look") as MainMenu
	var seen := {}
	for n in MenuLook.styles().size():
		seen[CoreOptions.deluxe_style()] = true
		pad(JOY_BUTTON_DPAD_RIGHT)
	eq(seen.size(), MenuLook.styles().size(), "right goes through every style")
	eq(CoreOptions.deluxe_style(), "golden", "and around")
	pad(JOY_BUTTON_DPAD_UP)
	pad(JOY_BUTTON_DPAD_RIGHT)
	ok(CoreOptions.deluxe_style().begins_with("golden, sky="), "a part can be changed: " + CoreOptions.deluxe_style())
	pad(JOY_BUTTON_X)
	eq(CoreOptions.deluxe_style(), "golden", "Reset brings the style back")
	CoreOptions.set_deluxe_style("I_clay")
	m._build()
	pad(JOY_BUTTON_DPAD_RIGHT)
	ok(CoreOptions.deluxe_style() == "I_clay" and UiSound.last == "no", "a whole style cannot be mixed")
	pad(JOY_BUTTON_B)
	eq(m.state, MainMenu.S.OPTIONS, "Back to the options")
	CoreOptions.set_deluxe_style("golden")


func _bottom_screen() -> void:
	eq(RunnerSource.told({"scene": "other", "sub": "none"}, false).sub, "touch", "a scene without a name shows both screens")
	eq(RunnerSource.told({"scene": "other", "sub": "none"}, true).sub, "none", "but never a black one")
	eq(RunnerSource.told({"scene": "level", "sub": "panel"}, true).sub, "panel", "levels keep what the core says")
	eq(RunnerSource.told({"scene": "title"}, true).sub, "none", "older cores: black is not shown")


func _wiiu_wait() -> void:
	await _until(func(): return not app.top() is WiiUImport)


## Own Wii U files, with made-up folders in the test folder.
func _wiiu_flow() -> void:
	await _make(Vector2i(1920, 1080))
	var before := FileAccess.get_file_as_string(WiiUFiles.NOTE) if FileAccess.file_exists(WiiUFiles.NOTE) else ""
	WiiUFiles.forget()
	var base := UiSettings.path.get_base_dir() + "/wiiu"
	var actors := base + "/game/" + WiiUFiles.ACTORS
	DirAccess.make_dir_recursive_absolute(actors)
	DirAccess.make_dir_recursive_absolute(base + "/empty")
	var put := func(path: String, tag: String):
		var f := FileAccess.open(path, FileAccess.WRITE)
		f.store_string(tag + "xxxxxxxx")
	for d in [actors, base + "/empty"]:
		for f in DirAccess.get_files_at(d):
			DirAccess.remove_absolute(d + "/" + f)
	eq(WiiUFiles.check(base + "/empty").key, "none", "an empty folder")
	put.call(base + "/empty/00000001.app", "????")
	eq(WiiUFiles.check(base + "/empty").key, "locked", "a folder with encrypted files")
	put.call(actors + "/MarioMdl.szs", "????")
	eq(WiiUFiles.check(base + "/game").key, "locked", "files that cannot be read")
	put.call(actors + "/MarioMdl.szs", "Yaz0xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx")
	var r := WiiUFiles.check(base + "/game/content/Common")
	ok(r.root == base + "/game" and r.key == "some" and r.ready > 0 and r.ready < r.all, "a folder further inside is understood: %s" % r)
	eq(WiiUFiles.check(base).root, base + "/game", "and one above it")
	_open("options3")
	next_file = base + "/empty"
	_row("wiiu")
	key(KEY_ENTER)
	ok(app.top() is AskScreen, "Options asks: folder or zip")
	_check_screen(app.top(), "Wii U folder or zip")
	key(KEY_ENTER)
	await _wiiu_wait()
	ok(app.top() is AskScreen and app.top().text.contains("extracted dump") and WiiUFiles.root() == "", "an encrypted dump is explained and not kept")
	_check_screen(app.top(), "Wii U files refused")
	key(KEY_ENTER)
	next_file = base + "/game"
	key(KEY_ENTER)
	key(KEY_ENTER)
	await _wiiu_wait()
	ok(app.top() is AskScreen and WiiUFiles.root() == "", "files that cannot be read are not kept")
	key(KEY_ENTER)
	for path in OS.get_environment("VD_WIIU").split("|", false):      # real ones of whoever runs the tests
		next_file = path
		WiiUFiles.forget()
		_open("options3")
		_row("wiiu")
		key(KEY_ENTER)
		if path.get_extension() == "zip":
			key(KEY_RIGHT)
		key(KEY_ENTER)
		var t := Time.get_ticks_msec()
		await _wiiu_wait()
		print("  %s: %d ms, %s" % [path.get_file(), Time.get_ticks_msec() - t, app.top().text])
		eq(WiiUFiles.root(), WiiUFiles.COPY, "%s is copied and kept" % path.get_file())
		_check_screen(app.top(), "Wii U files found")
		key(KEY_ENTER)
		app.show_only(FirstStart.new())
		WiiUFiles.forget()
		app._dropped(PackedStringArray([path]))
		var s := app.top() as FirstStart
		eq(s.wiiu, FirstStart.CHECK, "dropped on the first screen it goes to step 2")
		await _until(func(): return s.wiiu != FirstStart.CHECK)
		eq(s.wiiu, FirstStart.READY, "and is ready there")
		WiiUFiles.forget()                         # stopped on the way, then again: it goes on
		s.take_wiiu(path)
		while WiiUFiles.busy() and WiiUFiles.progress() < 0.3:
			OS.delay_msec(1)
		WiiUFiles.cancel()
		await _until(func(): return s.wiiu != FirstStart.CHECK)
		ok(WiiUFiles.result().key == "cancelled" and WiiUFiles.root() == "", "Cancel stops it and nothing is used: %s" % WiiUFiles.result().key)
		var had := DirAccess.get_files_at(WiiUFiles.PART + "/" + WiiUFiles.ACTORS).size()
		s.take_wiiu(path)
		await _until(func(): return s.wiiu != FirstStart.CHECK)
		ok(had > 0 and s.wiiu == FirstStart.READY and not DirAccess.dir_exists_absolute(WiiUFiles.PART), "the second try goes on (%d files were there) and cleans up" % had)
		WiiUFiles.forget()
		var spare := WiiUFiles.spare
		WiiUFiles.spare = 1 << 60
		s.take_wiiu(path)
		await _until(func(): return s.wiiu != FirstStart.CHECK)
		ok(s.wiiu == FirstStart.WRONG and s.wiiu_message.contains("disk space"), "a full disk is explained")
		WiiUFiles.spare = spare
		_check_screen(s, "first start with Wii U files")
	WiiUFiles.use(base + "/game")
	_open("options3")
	_row("wiiu")
	key(KEY_ENTER)
	_check_screen(app.top(), "Wii U files again")
	key(KEY_RIGHT)
	key(KEY_RIGHT)
	key(KEY_ENTER)
	eq(WiiUFiles.root(), "", "Do Not Use forgets them")
	next_file = ""
	if before != "":
		WiiUFiles.use(before)


## Closing right after the start must not leave a thread behind that waits for ever.
## A GameCube controller in PC mode is no Switch controller: A is OK, wherever it lies.
func _gamecube_pad() -> void:
	ok(UiNav.is_gamecube("Nintendo GameCube Controller") and UiNav.is_gamecube("MAYFLASH Adapter") and not UiNav.is_gamecube("Nintendo Switch Pro Controller"), "GameCube names")
	eq([UiNav.GAMECUBE[JOY_BUTTON_A], UiNav.GAMECUBE[JOY_BUTTON_X]], [&"accept", &"back"], "A is OK, B is back")


## A file chosen with a controller only.
func _pick_flow() -> void:
	await _make(Vector2i(1280, 720))
	var home := OS.get_user_data_dir().path_join("pick_test")
	for n in 12: DirAccess.make_dir_recursive_absolute(home.path_join("a folder/part %d" % n))
	for f in ["game.nds", "Other.ZIP", "picture.png"]: FileAccess.open(home.path_join(f), FileAccess.WRITE).store_string("x")
	PickScreen.start_places = [["Home", home]]
	PickScreen.last.clear()
	app.show_only(FirstStart.new())
	await frames(1)
	var got := []
	UiNav.device = "xbox"
	var own: Callable = app.picker
	app.picker = Callable()
	app.pick_file("rom", func(p: String): got.append(p))
	await frames(1)
	var s := app.top() as PickScreen
	ok(s != null and s.item("row0").label == "Home" and not s.can_focus(s.items[1]), "controller: own list with the places")
	s.nav(&"accept")
	ok([0, 1, 2].map(func(n: int) -> String: return s.items[n].label) == ["a folder", "game.nds", "Other.ZIP"] and not s.can_focus(s.items[3]), "folders first, then only files that fit")
	s.nav(&"accept")
	for n in 11: s.nav(&"down")
	ok(s.focused().label == "part 11" and s._top == 4, "the list moves on, %s %d" % [s.focused().label, s._top])
	s.nav(&"back")
	ok(s.focused().label == "a folder", "back: on the folder that was left")
	s.nav(&"down")
	s.nav(&"accept")
	ok(got == [home.path_join("game.nds")] and app.top() is FirstStart, "the file is given to who asked: %s" % str(got))
	app.pick_file("rom", func(p: String): got.append(p))
	await frames(1)
	s = app.top()
	s.folder = home.path_join("a folder/part 3")
	s._read()
	for n in 3: s.nav(&"accept")
	s._take(0)
	ok(app.top() == s and got.size() == 1 and s._names.is_empty(), "OK in a folder without a fitting file does nothing")
	s.nav(&"back")
	ok(s.focused().label == "part 3", "back leaves the empty folder")
	s._finish("")
	PickScreen.last["rom"] = home
	got.pop_back()
	app.pick_file("save_out", func(p: String): got.append(p))
	await frames(1)
	s = app.top()
	s.nav(&"accept")
	s._here()
	ok(got[-1] == home.path_join("New Super Mario Bros.sav"), "a folder for the save file: %s" % got[-1])
	app.pick_file("rom", func(p: String): got.append(p))
	await frames(1)
	s = app.top()
	s.back()
	s.back()
	ok(app.top() is FirstStart and got.size() == 2, "back leaves without a choice")
	app.picker = own
	PickScreen.start_places = []


## Up Up Down Down Left Right Left Right, B A or A B in the main menu.
func _secret_flow() -> void:
	await _make(Vector2i(1280, 720))
	app.show_only(MainMenu.new())
	await frames(2)
	var code: Array[StringName] = [&"up", &"up", &"down", &"down", &"left", &"right", &"left", &"right"]
	var enter := func(last: Array) -> void:
		for a: StringName in code: app._steps([a] as Array[StringName], false)
		for a: StringName in last: app._steps([a] as Array[StringName], false)
	enter.call([&"back", &"accept"])
	ok(app.egg.faces.size() == 1 and not app.egg.faces[0].walter and _menu().state == MainMenu.S.TITLE, "the code with B A brings Bailey, the menu stays where it is")
	enter.call([&"accept", &"back"])
	ok(app.egg.faces.size() == 2 and app.egg.faces[1].walter, "with A B Walter comes, too")
	app._steps([&"up", &"up", &"down", &"left", &"right", &"left", &"right", &"back"] as Array[StringName], false)
	eq(app.egg.faces.size(), 2, "a wrong code brings nobody")
	for n in 400: app.egg._process(0.05)
	ok(app.egg.faces.all(func(f: Dictionary) -> bool: return Rect2(Vector2.ZERO, app.size).has_point(f.at)), "the faces stay in the picture")
	ok(app.egg.click(app.egg.faces[1].at) and app.egg.faces[1].v.length() > app.size.y, "a click slings one away")
	var seen := UiEgg.new()
	add_child(seen)
	var done := 0
	for name: String in ["up", "up", "down", "down", "left", "right", "left", "right", "b", "a"]:
		done += int(seen.watch(1 << CoreNames.ACTIONS.find(name)))
		seen.watch(0)
	eq(done, 1, "the code in the game, with held buttons")
	seen.queue_free()
	app.show_only(FirstStart.new())
	await frames(2)
	ok(app.egg.faces.is_empty(), "outside the main menu they are gone")


func _close_flow() -> void:
	for i in 6:
		await _make(Vector2i(1920 + i, 1080))        # another size: nothing is ready from the last time
		MenuDraw.refresh()
		MenuBack.refresh()
		_open("title")
		await frames(i)
		var t := Time.get_ticks_msec()
		port.queue_free()
		port = null
		await frames(1)
		ok(UiWork._tasks.is_empty() and Time.get_ticks_msec() - t < 3000, "closed after %d frames, no work left" % i)
		UiWork.stop = false


## Everything the runner may ask the core for also goes through the UI's gate.
func _gate() -> void:
	if not CoreNative.available():
		print("  no native core here: gate not checked")
		return
	for m in ClassDB.class_get_method_list(&"NsmbCore", true):
		ok(RunnerSource.Gate.new().has_method(m.name), "RunnerSource.Gate passes on %s()" % m.name)


## The extra buttons with the player's own bindings, read through scripts/core.
func _pads() -> void:
	_fake_input()
	await _make(Vector2i(1920, 1080), "level")
	await frames(2)
	fake.down["0 b8"] = true
	await frames(2)
	fake.down.clear()
	await _hold_frames()
	eq(game.touches, [HudView.ITEM_SPOT] as Array[Vector2i], "the bound button uses the item")
	fake.down["0 b4"] = true
	await frames(2)
	ok(app.top() is PauseScreen, "Select opens the menu while Menu has no button")
	fake.down.clear()
	key(KEY_ESCAPE)
	await frames(3)
	ok(app.stack.is_empty(), "closed again")
	CoreInput.shared().devices[1].profile.bind("menu", 0, "b5")
	fake.down["0 b4"] = true
	await frames(2)
	ok(app.stack.is_empty(), "with its own button, Select is left to the game")
	fake.down = {"0 b5": true}
	await frames(2)
	ok(app.top() is PauseScreen, "and the bound button opens the menu")
	fake.down.clear()
	app.resume()
	# Minigame: both sticks move the pointer, A touches, and stick bindings do not fire
	await _make(Vector2i(1920, 1080), "minigame")
	await frames(2)
	var x := app.view.pointer.x
	fake.down["0 a0"] = 1.0
	await _hold_frames(0.2)
	ok(app.view.pointer.x > x + 5, "the left stick moves the pointer in minigames")
	fake.down = {"0 a3": -1.0}
	game.touches.clear()
	await _hold_frames(0.1)
	ok(game.touches.is_empty(), "pushing the right stick only moves the pointer")
	fake.down = {"0 b1": true}
	await frames(3)
	ok(game._down, "A touches at the pointer")
	fake.down.clear()
	await frames(3)
	ok(not game._down, "and lets go")
	# Pages that take buttons: A is A there, the Touch button still touches
	game.d["kind"] = 5
	await frames(2)
	game.touches.clear()
	fake.down = {"0 b1": true}
	await frames(3)
	ok(game.touches.is_empty(), "A does not touch on the rules page of Mario vs. Luigi")
	fake.down = {"0 b8": true}
	await frames(3)
	eq(game.touches.size(), 1, "the Touch button does")
	fake.down.clear()
	await frames(3)
	# The game's action on the lower screen (bonus rooms)
	await _make(Vector2i(1920, 1080), "level")
	var a := app.view.top.texture
	game.swapped = true
	app.view.tap(HudView.ITEM_SPOT)
	await _hold_frames(0.15)
	ok(app.view.top.texture == a and app.view.top.visible, "one screen follows the action")
	ok(game.touches.is_empty(), "and nothing is touched then, as on the DS")
