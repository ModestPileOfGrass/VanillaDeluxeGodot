class_name NetProviderDirect
extends NetProvider
## Plays without any online service. With a meeting server (scripts/net/online.cfg): a short code. Without one: the host
## sends an invitation as text; if that alone does not connect, the friend sends an answer back.

const Config := preload("res://scripts/net/net_config.gd")

var mail := NetMail.new()
var _host := false
var _by_code := false
var _begun := false
var _since := 0                 # when joining began, milliseconds
var log_file := NetLog.new()


func id() -> String:
	return "direct"


func title() -> String:
	return "Direct"


func why_not() -> String:
	return "" if link and link.ready() else "The game program of this version cannot play online yet."


## as_name: who this player is in the game, shown to the other one as long as nobody chose a name
func _open(as_name: String) -> bool:
	leave()
	error = ""
	if why_not() != "":
		_fail(why_not())
		return false
	if not link.command("open"):
		_fail(link.error())
		return false
	link.command("name " + NetLink.clean(as_name if player_name == "Player" else player_name))
	for server in Config.stun():
		link.command("stun " + server)
	if Config.upnp():
		link.command("upnp 1")
	var meet := Config.meeting_server()
	_by_code = meet != "" and link.command("meet " + meet)
	state = State.WORKING
	_begun = false
	return true


func create_room(values := {}, _public := false) -> void:
	if not _open("Mario"):
		return
	_host = true
	settings = values
	link.command("settings " + JSON.stringify(values))
	var boxed := Config.mailbox() != ""
	if not link.command("host-mail" if boxed else "host-code" if _by_code else "host-direct"):
		_fail(link.error())
	elif boxed:
		mail.start(link, Config.mailbox(), true)
	poll()


## A code of 12 letters, or an invitation that begins with VD1
func join(text: String) -> void:
	text = text.strip_edges()
	if not _open("Luigi"):
		return
	_host = false
	var by_text := text.begins_with("VD1")
	var boxed := Config.mailbox() != ""
	if not by_text and not boxed and not _by_code:
		_fail("Codes do not work in this version yet. Ask your friend for the invitation text.")
	elif not link.command(("join-direct " if by_text else "join-mail " if boxed else "join-code ") + text):
		_fail(link.error())
	elif boxed:
		mail.start(link, Config.mailbox(), false, int(link.status().get("room", {}).get("place", -1)))
	_since = Time.get_ticks_msec()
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
	mail.stop()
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
	if state != State.PLAYING:
		mail.poll()
	log_file.take(link.status())
	var s := link.status()
	var room: Dictionary = s.get("room", {})
	if mail.error != "" and mail.error != error and (mail.url == "" or not mail.reached or state == State.WORKING):
		var why := mail.error            # leave() clears it
		var final := mail.url == ""
		if final:
			leave()
		_fail(why, not final)
		return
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


func playing() -> void:
	log_file.take(link.status())


## One sentence about where joining stands, for the waiting page. "" = nothing to say.
func progress() -> String:
	if state != State.WORKING or _host:
		return ""
	var seconds := (Time.get_ticks_msec() - _since) / 1000.0
	if seconds < 6.0:
		return "Connecting..."
	if seconds < 20.0:
		return "Still trying, on every way there is. Keep the game open on both PCs."
	if mail.reached:
		return "Your friend's game knows that you are knocking. Still trying."
	if seconds < 60.0:
		return "Send your friend the answer: it opens the way from the other side."
	return "No connection yet. Both of you: choose Test My Connection. If one says Difficult, switch on UPnP in that router, or let the other one be the host."


## "Test My Connection": needs no friend. The answer comes with connection_test() after some seconds.
func test_connection() -> bool:
	if why_not() != "" or not link.command("open"):
		return false
	for server in Config.stun():
		link.command("stun " + server)
	return link.command("test")


## {done, verdict ("good", "likely", "hard", "blocked"), text}. {} = no test was made
func connection_test() -> Dictionary:
	log_file.take(link.status())
	return link.status().get("check", {})
