extends Node
## Plays a friend match with the whole program, from the menu to the result screen. Start it twice:
##   VD_ROLE=host|guest  VD_OUT=folder of this copy  VD_MEET=file for the invitation  VD_ROM=path of the ROM
##   VD_MAILBOX="http://127.0.0.1:8787"  only for a mailbox on this PC
##   VD_BAD="75 5 0.02"  simulated connection: one way delay ms, average jitter ms, loss
##   VD_DELUXE=1              co-op in the Deluxe mode
##   VD_CASE=match (default)  menu to result, rematch to the second result, leave
##           wrong_code full version rom   the guest must be told why; needs VD_MAILBOX for the first two
##           quit                    the guest's program ends in the match: the host must be told
##           cable2 cable20 cable40  nothing gets through for so many seconds in the match
##           crash                   the guest's program is killed in the match, without a goodbye
##           pause                   the guest opens the menu over the game for 5 seconds: the match goes on
##           stalls                  the guest's display stands still again and again for 100 to 500 ms
##           coop                    the campaign in file 2 of the host (VD_SAVE = a .sav for his folder): into a level, then both
##                                   pick each other up and throw for VD_SECONDS (60)
##   VD_MASH=1 wild buttons in the match
##   VD_MATCHES=2 how many matches in a row     VD_LOOK=classic|deluxe     VD_FPS=60 picture rate of this copy
## Exit code 0 when the result screen came, both programs stayed equal and the player's save files were left alone.

## Buttons as in core/coop/tests: scene kind, its n-th start, step after it, held so many steps, buttons.
## 6 = characters, 5 = rules and stage, 3 = the match, 10 = result
const A := 1
const RIGHT := 0x10
const LEFT := 0x20
const Y := 0x800
const KEYS := {
	"host": [[6, 1, 80, 4, A], [5, 1, 150, 4, LEFT], [5, 1, 160, 4, A], [5, 1, 180, 4, LEFT], [5, 1, 190, 4, A], [5, 1, 220, 3, LEFT], [5, 1, 227, 3, LEFT],
		[5, 1, 240, 4, A], [5, 1, 260, 4, A]],       # and A again and again until the match begins
	"guest": [[3, 1, 100, 9000, RIGHT | Y]],     # runs into every hole until all lives are gone
}
const RESULT := 10
const PLACES := {"cable2": 2.0, "cable20": 20.0, "cable40": 40.0}

var role := OS.get_environment("VD_ROLE")
var out := OS.get_environment("VD_OUT")
var meet := OS.get_environment("VD_MEET")
var app: UiApp
var pad := FakePad.new()
var failed := 0
var last_status := {}
var files := "deluxe" if OS.get_environment("VD_DELUXE") != "" else "vanilla"      # co-op: whose files, and so which mode
var what := OS.get_environment("VD_CASE") if OS.get_environment("VD_CASE") != "" else "match"
var matches := maxi(1, int(OS.get_environment("VD_MATCHES")))
var worst_memory := []
var began_at := Time.get_ticks_msec()


## A controller that the controller thread of the core does not know, so its buttons come from here.
class FakePad extends RefCounted:
	var bits := 0
	func pads() -> Array[int]: return [0]
	func pad_name(_i: int) -> String: return "PS5 Controller"
	func pad_guid(_i: int) -> String: return "test"
	func pad_info(_i: int) -> Dictionary: return {"vendor_id": 0x054c}
	func key(_code: int) -> bool: return false
	func button(_i: int, n: int) -> bool:
		if bits == 0:
			return false
		var profile: CoreProfile = CoreInput.shared().devices.filter(func(d: CoreDevice) -> bool: return d.kind == CoreNames.PLAYSTATION)[0].profile
		for i in 12:                       # the first 12 actions are the DS buttons, in the order of their bits
			if bits >> i & 1 and "b%d" % n in [profile.binding(CoreNames.ACTIONS[i], 0), profile.binding(CoreNames.ACTIONS[i], 1)]:
				return true
		return false
	func axis(_i: int, _n: int) -> float: return 0.0
	func rumble(_i: int, _strength: float, _seconds: float) -> void: pass


func say(text: String) -> void:
	print("[%s %.1f] %s" % [role, Time.get_ticks_msec() / 1000.0, text])


func check(ok: bool, what: String) -> bool:
	if not ok:
		failed += 1
	say(("ok: " if ok else "FAILED: ") + what)
	return ok


func until(what: String, seconds: float, done: Callable) -> bool:
	var end := Time.get_ticks_msec() + seconds * 1000.0
	while Time.get_ticks_msec() < end:
		if done.call():
			return check(true, what)
		await get_tree().process_frame
	return check(false, what)


func shot(name: String) -> void:
	if DisplayServer.get_name() == "headless":
		if app.view.game:                     # no window here: the two screens of the game itself
			for i in 2:
				var b: PackedByteArray = app.view.game.player.core.get_screen(i)
				if not b.is_empty():
					Image.create_from_data(256, 192, false, Image.FORMAT_RGBA8, b).save_png("%s/%s_%s_%d.png" % [out, role, name, i])
		return
	await RenderingServer.frame_post_draw
	get_viewport().get_texture().get_image().save_png("%s/%s_%s.png" % [out, role, name])


func _ready() -> void:
	# Nothing may leave this PC: no STUN server, no request to the router, a mailbox only when one runs here
	var offline := ConfigFile.new()
	offline.set_value("direct", "upnp", false)
	offline.set_value("direct", "stun", [])
	offline.set_value("direct", "mailbox", OS.get_environment("VD_MAILBOX"))
	NetConfig.use(offline)
	UiSettings.path = out + "/user/settings.json"
	RomCheck.keep_path = OS.get_environment("VD_ROM")
	SaveVault.folder = out + "/user/saves"
	CoreProfile.folder = out + "/user/controls"
	CoreOptions.settings_file = out + "/user/core_options.cfg"
	DirAccess.make_dir_recursive_absolute(out + "/user")
	CoreInput._shared = CoreInput.new()
	CoreInput._shared.start(pad, null)
	app = (load("res://scenes/ui/main.tscn") as PackedScene).instantiate()
	app.skip_start = true
	if OS.get_environment("VD_LOOK") != "":
		UiSettings.put("graphics", 0 if OS.get_environment("VD_LOOK") == "classic" else 1)
	add_child(app)
	await get_tree().process_frame
	if OS.get_environment("VD_FPS") != "":
		DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	await _play()
	say("finished, %d failed" % failed)
	get_tree().quit(1 if failed else 0)


func _play() -> void:
	app.show_only(MainMenu.at_state(MainMenu.S.ONLINE))
	await get_tree().create_timer(0.5).timeout
	var menu: MainMenu = app.stack[0]
	var o := menu.online
	o.p.player_name = "Anna" if role == "host" else "Ben"
	if not check(o.p.why_not() == "", "direct play can be chosen " + o.p.why_not()):
		return
	if role == "host" and what == "coop":
		if OS.get_environment("VD_SAVE") != "":
			DirAccess.make_dir_recursive_absolute(SaveVault.path(files).get_base_dir())
			DirAccess.copy_absolute(OS.get_environment("VD_SAVE"), SaveVault.path(files))
			check(SaveVault.copy_file(files, 0, 1) and SaveVault.file_text(files, 1) != "", "file 2 of the host holds a game")
		menu.sel = 2
		for k in 5 if files == "deluxe" else 2:
			o.nav(&"right")
		check(o.game == 1 and o.file == 1 and o.deluxe == (files == "deluxe"), "co-op with file 2 is chosen")
	if role == "host":
		menu.sel = 0
		o.nav(&"accept")
		if not await until("the room is open", 20.0, func() -> bool: return o.page == MenuOnline.Page.ROOM and o.p.invitation() != ""):
			return say("problem: " + o.problem)
		_bad(o)
		var f := FileAccess.open(meet + ".new", FileAccess.WRITE)
		f.store_string(o.p.invitation())
		f.close()
		DirAccess.rename_absolute(meet + ".new", meet)
	else:
		if not await until("an invitation came", 1500.0, func() -> bool: return FileAccess.file_exists(meet)):
			return
		menu.sel = 1
		var text := FileAccess.get_file_as_string(meet)
		if what == "wrong_code":
			text = text.left(6) + ("B" if text[6] == "A" else "A") + text.substr(7)
		o.paste(text)
		if text.length() <= MenuOnline.LONGEST:
			o._join()
		_bad(o)
		if what == "version":
			o.p.link.command("pretend 12345678")
		if what == "rom":
			o.p.link.command("rom 00112233445566778899aabbccddeeff00112233")
	if what in ["wrong_code", "full"] and role != "host":
		await until("the guest is told why: ", 40.0, func() -> bool: return o.problem != "")
		say("message: " + o.problem)
		check(app.view.game == null, "no game runs")
		return
	if what == "wrong_code":
		await get_tree().create_timer(25.0).timeout
		check(o.p.members.size() == 1 and o.page == MenuOnline.Page.ROOM, "the host's room is still open and empty")
		return
	if not await until("both are in the room", 1500.0, func() -> bool: return o.page == MenuOnline.Page.ROOM and o.p.members.size() == 2):
		return say("problem: %s %s" % [o.problem, o.p.link.status()])
	check(o.p.members[0].name == "Anna" and o.p.members[1].name == "Ben", "both names are right")
	o.press_room()                                       # ready
	await until("everybody is ready", 10.0, func() -> bool: return o.all_ready())
	await shot("1_room")
	if role == "host":
		o.press_room()                                   # start
	if what in ["version", "rom"]:
		if role == "host":
			var word: String = {"version": "another version", "rom": "another game file"}[what]
			await until("the host is told why", 30.0, func() -> bool: return word in o.problem)
			say("message: " + o.problem)
			check(app.view.game == null, "no game runs")
		else:
			await get_tree().create_timer(12.0).timeout
		return
	if not await until("the game runs", 30.0, func() -> bool: return app.view.game != null and app.view.game.state().has("kind")):
		return say("problem: %s %s" % [o.problem, o.p.link.status()])
	if what == "coop":
		check(app.mode_now == files, "the mode is " + files)
		await _together()
		if role == "host" and OS.get_environment("VD_LOOK") == "deluxe" and DisplayServer.get_name() != "headless":
			await until("Deluxe is on the screen", 60.0, func() -> bool: return app.view.game != null and app.view.game.player.deluxe != null and app.view.game.player.deluxe.visible and app.view.game.player.deluxe.world != null)
		check(app.view.game.player.core.get_lists().has("deluxe") == (files == "deluxe"), "the core plays this mode")
		_look()
		await shot("4_coop")
		var link: NetLink = app.online_with.link if app.online_with else null
		if role == "host" and link:             # the guest leaves first, and the host must be told at once
			await until("the host is told that the guest left", 15.0, func() -> bool: return app.view.game == null)
			say("message: " + str(app.stack[-1].get("text")) if app.stack.size() else "")
			return
		if link:
			link.command("simulate 0 0 0")      # else the made-up delay would hold back the goodbye of a program that ends
		await get_tree().create_timer(3.0).timeout
		app.leave_game()
		await get_tree().create_timer(0.5).timeout
		check(app.view.game == null and app.stack.size() > 0, "back in the menu")
		return
	for i in matches:
		if not await _match(i):
			break
		if i < 2 or i % 10 == 9:
			await shot("4_result%d" % (i + 1))
	_look()
	if what in ["quit", "cable40", "crash"]:
		if role == "host" or what == "cable40":
			check(app.view.game == null and app.stack.size() > 1, "back in the menu with a message")
			var words: String = str(app.stack[-1].get("text"))
			say("message: " + words)
			check(("left the game" if what == "quit" else "is lost") in words, "the message says what happened")
			await shot("5_message")
		return
	var saves := DirAccess.get_files_at(SaveVault.folder) if DirAccess.dir_exists_absolute(SaveVault.folder) else PackedStringArray()
	check(saves.is_empty(), "no save file was written %s" % saves)
	await get_tree().create_timer(1.0).timeout           # let the other program see the last steps, too
	app.leave_game()
	await get_tree().create_timer(0.5).timeout
	check(app.view.game == null and app.stack.size() > 0, "back in the menu")
	DirAccess.remove_absolute(meet)


func _bad(o: MenuOnline) -> void:
	if what in ["wrong_code", "full"]:
		return
	if OS.get_environment("VD_BAD") != "":
		check(o.p.link.command("simulate " + OS.get_environment("VD_BAD")), "simulated connection " + OS.get_environment("VD_BAD"))


## The campaign for two: the map, a level, and then grabbing and throwing without a pause. Buttons go by the steps of the game.
func _together() -> void:
	var seconds := maxi(20, int(OS.get_environment("VD_SECONDS")) if OS.get_environment("VD_SECONDS") != "" else 60)
	var kind := -1
	var began := 0
	var levels := 0
	var lifted := 0
	var played := 0
	var last := 0
	var end := Time.get_ticks_msec() + (seconds + 90) * 1000
	while Time.get_ticks_msec() < end and played < seconds * 60:
		await get_tree().process_frame
		if app.view.game == null:
			check(false, "the game went on running: %s" % (str(app.stack[-1].get("text")) if app.stack.size() else ""))
			return
		var s: Dictionary = app.view.game.state()
		var step := int(s.get("frame", 0))
		if int(s.get("kind", -1)) != kind:
			kind = int(s.kind)
			began = step
			say("scene %d, world %s at step %d" % [kind, s.get("world"), step])
			levels += int(kind == 3)
		var at := step - began
		pad.bits = 0
		if kind == 9 and role == "host" and at > 300:       # on the map: start the course under the players, else go right first
			pad.bits = A if at % 120 < 5 else RIGHT if at % 240 in range(60, 68) else 0
		if kind == 3 and at > 60:
			played += maxi(0, mini(step - last, 10))
			var both: Array = s.get("players", [])
			if both.size() == 2:
				var me := 0 if role == "host" else 1
				var dx: float = both[1 - me].x - both[me].x
				var dy: float = both[1 - me].y - both[me].y
				lifted += int(absf(dx) < 3 * 4096 and absf(dy) > 10 * 4096 and absf(dy) < 40 * 4096)
				var turn := (step / 90 + me) % 2 == 0           # one after the other
				if turn:
					pad.bits = (RIGHT if dx > 0 else LEFT) | (Y if step % 90 > 20 else 0)
				elif step % 47 < 4:
					pad.bits = A
		last = step
	check(levels > 0 and played >= seconds * 60, "played %d s in %d levels" % [played / 60, levels])
	check(lifted > 60, "one was above the other in %d pictures" % lifted)


## One match to its result. The buttons go by the steps of the game, so both programs may draw as fast or slowly as they can.
func _match(number: int) -> bool:
	if OS.get_environment("VD_FPS") != "":
		Engine.max_fps = int(OS.get_environment("VD_FPS"))
	var kind := -1
	var began := 0
	var end := Time.get_ticks_msec() + 420000
	var next_look := 0
	var frames := 0
	var looks := 0
	var shown := false
	var trouble := false
	var since := Time.get_ticks_msec()
	while Time.get_ticks_msec() < end:
		await get_tree().process_frame
		if app.view.game == null:
			if what in ["quit", "cable40", "crash"]:
				return false
			check(false, "the game went on running: %s" % (str(app.stack[-1].get("text")) if app.stack.size() else ""))
			return false
		frames += 1
		var s: Dictionary = app.view.game.state()
		var step := int(s.get("frame", 0))
		if int(s.get("kind", -1)) != kind:
			var first := kind < 0
			kind = int(s.kind)
			began = step
			if number == 0 or first:
				say("match %d, scene %d at step %d" % [number + 1, kind, step])
			if number > 0 and first:
				began = step
		var at := step - began
		pad.bits = 0
		if number == 0 or kind == 3:
			for k: Array in KEYS[role]:
				if k[0] == kind and at >= k[2] and at < k[2] + k[3]:
					pad.bits |= k[4]
		if role == "host" and at % 60 < 5 and (kind == 5 and at >= (300 if number == 0 else 150) or kind == RESULT and number > 0 and at >= 200):
			pad.bits |= A                                  # on with the menus, and the rematch
		if kind == 3 and OS.get_environment("VD_MASH") != "":
			pad.bits = _wild(role == "guest")
		if Time.get_ticks_msec() > next_look:
			next_look = Time.get_ticks_msec() + (5000 if matches < 3 else 60000)
			_look()
		if number == 0 and kind == 5 and at / 200 > looks:
			looks = at / 200
			if looks <= 3:
				await shot("2_rules%d" % looks)
		if kind == 3 and at >= 400 and not shown:
			shown = true
			await shot("3_match%d" % (number + 1))
		if kind == 3 and at >= 500 and not trouble:
			trouble = true
			if not await _trouble():
				return false
		if kind == RESULT and at > 150 and (number == 0 or at < 400) and Time.get_ticks_msec() - since > 8000:
			check(true, "match %d: the result screen came, %.0f pictures per second" % [number + 1, frames * 1000.0 / (Time.get_ticks_msec() - since)])
			return true
	return check(false, "match %d: the result screen came" % (number + 1))


var _held := 0
var _change := 0


## Wild but playable buttons by the clock. The guest also keeps running right, so every match comes to an end.
func _wild(runs: bool) -> int:
	var now := Time.get_ticks_msec()
	if now >= _change:
		_change = now + randi_range(20, 300)
		_held ^= [A, A, A, RIGHT, LEFT, 0x80, 0x40, Y, 0x100][randi() % 9]
	return (_held & ~LEFT | RIGHT | Y) if runs else _held


## What goes wrong in this case. false = this copy does not play on
func _trouble() -> bool:
	var link: NetLink = app.online_with.link
	if what == "quit" and role == "guest":
		say("this program ends now")
		app.leave_game()
		return false
	if what in ["crash"] and role == "guest":
		say("this program is killed now")
		OS.kill(OS.get_process_id())
	if PLACES.has(what):
		say("nothing gets through for %.0f s" % PLACES[what])
		link.command("simulate 0 0 1")
		var back: float = Time.get_ticks_msec() + PLACES[what] * 1000.0
		var told := ""
		while Time.get_ticks_msec() < back and app.view.game:
			await get_tree().process_frame
			var m: String = link.status().get("game", {}).get("message", "") if app.online_with else ""
			if m != "" and m != told:
				told = m
				say("message: " + m)
		check(told != "", "the player is told what is going on")
		if app.view.game:
			link.command("simulate " + (OS.get_environment("VD_BAD") if OS.get_environment("VD_BAD") != "" else "0 0 0"))
	if what == "pause" and role == "guest":
		var before := int(link.status().game.step)
		app.open_menu()
		await get_tree().create_timer(5.0).timeout
		check(int(link.status().game.step) > before + 250, "the match goes on behind the menu")
		app.resume()
	if what == "stalls" and role == "guest":
		for i in 12:
			OS.delay_msec(randi_range(100, 500))
			await get_tree().create_timer(0.3).timeout
	return true


func _look() -> void:
	var s: Dictionary = app.online_with.link.status().get("game", {}) if app.online_with else {}
	if s.is_empty():
		return
	last_status = s
	var other: Dictionary = s.players[1 if role == "host" else 0]
	say("step %d final %d ping %.0f ms loss %.1f%% corrections %d differences %d repairs %d waits %d %s" % [s.step, s.final, other.ping, other.loss * 100.0,
		s.corrections, s.differences, s.repairs, s.stalls, s.message])
	if s.differences > 0:
		failed += 1
	if matches > 2:
		say("memory of this program %.0f MB, %d objects" % [OS.get_static_memory_usage() / 1048576.0, Performance.get_monitor(Performance.OBJECT_COUNT)])
