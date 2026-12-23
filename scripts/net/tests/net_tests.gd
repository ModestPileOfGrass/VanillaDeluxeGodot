extends SceneTree
## Tests of the providers without any network but this PC:
##   godot --headless --path . --script res://scripts/net/tests/net_tests.gd
## YouGame is a stand-in here (yougame_stand_in.gd) that answers like the documented service. Nothing leaves this PC.

const Config := preload("res://scripts/net/net_config.gd")
const StandIn := preload("res://scripts/net/tests/yougame_stand_in.gd")
const YouGame := preload("res://scripts/net/providers/provider_yougame.gd")

var _failed := 0
var _checks := 0


## Takes the commands the core would get, and answers like net_status_json()
class FakeCore extends RefCounted:
	var lines: Array[String] = []
	var status := {"build": "0000abcd", "error": "", "addresses": ["192.168.1.%d:5000"], "code": ""}
	func _init(n: int) -> void:
		status.addresses = ["192.168.1.%d:5000" % n, "203.0.113.%d:6000" % n]
	func net_command(line: String) -> int:
		lines.append(line)
		return 0
	func net_status() -> String:
		return JSON.stringify(status)
	func last(word: String) -> String:
		for i in range(lines.size() - 1, -1, -1):
			if lines[i].begins_with(word):
				return lines[i]
		return ""


func check(ok: bool, what: String) -> void:
	_checks += 1
	if not ok:
		_failed += 1
		print("  FAILED: ", what)


func _initialize() -> void:
	_run()


func _run() -> void:
	var cfg := ConfigFile.new()
	cfg.set_value("yougame", "game_id", "vd-test-game")
	cfg.set_value("yougame", "mode", "coop")
	Config.use(cfg)
	_test_off()
	Config.use(cfg)
	await _test_yougame()
	_test_bridge()
	print("%d checks, %d failed" % [_checks, _failed])
	quit(1 if _failed else 0)


func _player(server: StandIn, name: String, n: int) -> NetProvider:
	var p: NetProvider = YouGame.new()
	p.link = NetLink.new(FakeCore.new(n))
	p.bridge = server.new_bridge(name)
	p.test_room = true
	return p


func _wait(players: Array, server: StandIn, until: Callable, frames := 600) -> bool:
	for i in frames:
		server.poll()
		for p: NetProvider in players:
			p.poll()
		if until.call():
			return true
		await process_frame
	return false


func _test_off() -> void:
	print("switched off without a game id, and nothing is asked")
	var none := ConfigFile.new()
	none.set_value("direct", "upnp", false)
	Config.use(none)
	var server := StandIn.new()
	var p := _player(server, "Anna", 1)
	check(p.why_not() != "", "says why it cannot be used")
	p.create_room()
	check(p.state == NetProvider.State.OFF and server.requests.is_empty(), "no request to the service")


func _test_yougame() -> void:
	print("a private room for two, start, wrong version, public room")
	var server := StandIn.new()
	check(server.open(), "stand-in opens")
	var a := _player(server, "Anna", 1)
	var b := _player(server, "Ben", 2)
	a.create_room({"mode": "coop", "level": "1-1"})
	check(await _wait([a], server, func() -> bool: return a.state == NetProvider.State.IN_ROOM), "host is in the room")
	check(a.is_host() and a.members.size() == 1 and a.members[0].name == "Anna", "host is alone")
	check(server.tickets.all(func(t: Dictionary) -> bool: return t.mode == "vd-test" and not t.ranked and t.room != ""), "tests ask only for private test rooms")
	b.join(a.invitation())
	check(await _wait([a, b], server, func() -> bool: return b.members.size() == 2 and a.members.size() == 2), "the friend is there")
	check(b.settings.get("level") == "1-1", "the friend has the host's settings")
	var ca: FakeCore = a.link.core
	var cb: FakeCore = b.link.core
	check(await _wait([a, b], server, func() -> bool: return "203.0.113.2:6000" in ca.last("peer") and "203.0.113.1:6000" in cb.last("peer")), "addresses were exchanged")
	var ra := ca.last("room ").split(" ")
	var rb := cb.last("room ").split(" ")
	check(ra.size() == 3 and ra[1] == rb[1] and ra[1].length() == 64 and ra[2] == "0" and rb[2] == "1", "same key, places 0 and 1")
	a.start()
	check(a.error != "" and a.state == NetProvider.State.IN_ROOM, "does not start before the friend is ready: " + a.error)
	b.set_ready(true)
	await _wait([a, b], server, func() -> bool: return a.members.any(func(m: Dictionary) -> bool: return m.ready))
	var begun := []
	a.started.connect(func() -> void: begun.append("a"))
	b.started.connect(func() -> void: begun.append("b"))
	a.start()
	check(await _wait([a, b], server, func() -> bool: return begun.size() == 2), "both start")
	check(ca.last("begin") == "begin 2" and cb.last("begin") == "begin 2", "the core begins with two players")
	b.leave()
	await _wait([a], server, func() -> bool: return a.members.size() == 1, 60)
	check(a.state == NetProvider.State.PLAYING, "a player who leaves the room does not end the running game")
	a.leave()

	var c := _player(server, "Cleo", 3)
	var d := _player(server, "Dan", 4)
	(d.link.core as FakeCore).status.build = "0000eeee"
	c.create_room()
	await _wait([c], server, func() -> bool: return c.state == NetProvider.State.IN_ROOM)
	d.join(c.code)
	check(await _wait([c, d], server, func() -> bool: return d.error != ""), "another version is refused: " + d.error)
	check(c.members.size() == 1, "and never appears in the room")
	d.join("not a code!")
	check("code" in d.error, "wrong code: " + d.error)

	server.make_public = true
	var e := _player(server, "Eve", 5)
	e.create_room()
	check(await _wait([e], server, func() -> bool: return e.error != "") and e.state == NetProvider.State.OFF, "leaves a public room at once: " + e.error)
	c.leave()
	server.close()


func _test_bridge() -> void:
	print("lines of the YouGame app")
	var bridge: RefCounted = preload("res://scripts/net/providers/yougame_bridge.gd").new()
	var got := []
	bridge._waiting[1] = func(ok: bool, r: Variant) -> void: got.append([ok, r])
	bridge.take_line("some other text")
	bridge.take_line("yg {broken")
	bridge.take_line('yg {"re":9,"ok":true,"result":{}}')
	check(got.is_empty(), "ignores what does not belong to it")
	bridge.take_line('yg {"re":1,"ok":true,"result":{"ticket":"x"}}')
	check(got.size() == 1 and got[0][0] and got[0][1].ticket == "x", "takes the answer")
	bridge.take_line('yg {"re":1,"ok":true,"result":{"ticket":"y"}}')
	check(got.size() == 1, "an answer counts once")
	var asked := [false]
	bridge.quit_asked.connect(func() -> void: asked[0] = true)
	bridge.take_line("embed quit")
	check(asked[0], "embed quit")
