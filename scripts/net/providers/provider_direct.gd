class_name NetProviderDirect
extends NetProvider
## Plays without any online service. With a meeting server (scripts/net/online.cfg): a short code. Without one: the host
## sends an invitation as text; if that alone does not connect, the friend sends an answer back.

const Config := preload("res://scripts/net/net_config.gd")

var _host := false
var _by_code := false
var _begun := false


func id() -> String:
	return "direct"


func title() -> String:
	return "Direct"


func why_not() -> String:
	return "" if link and link.ready() else "The game program of this version cannot play online yet."


func _open() -> bool:
	leave()
	error = ""
	if why_not() != "":
		_fail(why_not())
		return false
	if not link.command("open"):
		_fail(link.error())
		return false
	link.command("name " + NetLink.clean(player_name))
	for server in Config.stun():
		link.command("stun " + server)
	var meet := Config.meeting_server()
	_by_code = meet != "" and link.command("meet " + meet)
	state = State.WORKING
	_begun = false
	return true


func create_room(values := {}, _public := false) -> void:
	if not _open():
		return
	_host = true
	settings = values
	link.command("settings " + JSON.stringify(values))
	if not link.command("host-code" if _by_code else "host-direct"):
		_fail(link.error())
	poll()


## A code of 12 letters, or an invitation that begins with VD1
func join(text: String) -> void:
	text = text.strip_edges()
	if not _open():
		return
	_host = false
	var by_text := text.begins_with("VD1")
	if not by_text and not _by_code:
		_fail("Codes need a meeting server, and none is set. Ask your friend for an invitation text.")
	elif not link.command(("join-direct " if by_text else "join-code ") + text):
		_fail(link.error())
	poll()


## Host: the text that the friend got under "answer"
func take_answer(text: String) -> void:
	if not link.command("answer " + text.strip_edges()):
		_fail(link.error(), true)


func invitation(place := 1) -> String:
	var s := link.status()
	return code if code != "" else s.get("invitation%d" % place, "")


## Friend: only needed when the connection does not come up after some seconds
func answer() -> String:
	return link.status().get("answer", "")


func leave() -> void:
	if state != State.OFF:
		link.command("leave")
	state = State.OFF
	members.clear()
	code = ""


func set_ready(on: bool) -> void:
	link.command("ready %d" % int(on))


func set_settings(values: Dictionary) -> void:
	settings = values
	link.command("settings " + JSON.stringify(values))


func start() -> void:
	if not link.command("start"):
		_fail(link.error(), true)


func poll() -> void:
	if state == State.OFF or not link:
		return
	var s := link.status()
	var room: Dictionary = s.get("room", {})
	if s.get("error", "") != "" and s.error != error:
		_fail(s.error, room.get("place", -1) >= 0)
		return
	code = s.get("code", "")
	var now: Array[Dictionary] = []
	for m: Dictionary in room.get("members", []):
		if m.here:
			now.append({"id": str(int(m.place)), "name": m.name, "ready": m.ready, "host": int(m.place) == 0,
				"me": int(m.place) == int(room.place), "way": m.way})
	if not _host and room.get("settings", "") != "":
		var parsed: Variant = JSON.parse_string(room.settings)
		if parsed is Dictionary:
			settings = parsed
	var new_state := state
	if room.get("started", false):
		new_state = State.PLAYING
	elif int(room.get("place", -1)) >= 0 and (_host or now.size() > 1):
		new_state = State.IN_ROOM
	if now != members or new_state != state:
		members = now
		state = new_state
		changed.emit()
	if state == State.PLAYING and not _begun:
		_begun = true
		started.emit()
