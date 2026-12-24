class_name NetProviderDirect
extends NetProvider
## Plays without any service: two texts bring the PCs together. The host sends an invitation, the friend sends an answer back.
## The answer is needed because most routers let nobody in whom their own PC has not called first.

const Config := preload("res://scripts/net/net_config.gd")

## What an invitation or an answer looks like, anywhere in a copied message
static var _word := RegEx.create_from_string("\\bVD[0-9A-Za-z]{10,120}\\b")

var _host := false
var _begun := false
var answered := false           # host: a friend's answer was taken
var log_file := NetLog.new()
const SEAT_WAIT := 2000         # milliseconds until the host has said whether there is a seat
var _wish := 1                  # players at this PC, as asked for
var _wish_at := 0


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
	_ask_outside()
	if Config.upnp():
		link.command("upnp 1")
	state = State.WORKING
	_begun = false
	answered = false
	_wish = 1
	return true


func _ask_outside() -> void:
	if Config.lab() != "":
		link.command("lab " + Config.lab())
	for server in Config.stun():
		link.command("stun " + server)


func create_room(values := {}, _public := false) -> void:
	if not _open("Mario"):
		return
	_host = true
	settings = values
	link.command("settings " + JSON.stringify(values))
	if not link.command("host-direct"):
		_fail(link.error())
	poll()


## text: the invitation, or a whole message with it
func join(text: String) -> void:
	if not _open("Luigi"):
		return
	_host = false
	var word := find_text(text)
	if not link.command("join-direct " + (word if word != "" else text.strip_edges().left(300))):
		var why := link.error()          # leave() clears it
		leave()
		_fail(why)
		return
	poll()


## The invitation or answer in a text, "" = there is none
static func find_text(text: String) -> String:
	var found := _word.search(text.left(4000))
	return found.get_string() if found else ""


## Host: the text that the friend got under "answer"
func take_answer(text: String) -> bool:
	var word := find_text(text)
	if not link.command("answer " + (word if word != "" else text.strip_edges().left(300))):
		_fail(link.error(), true)
		return false
	answered = true
	return true


## "" as long as the own addresses are not known yet
func invitation(place := 1) -> String:
	return link.status().get("invitation%d" % place, "")


## Friend: for the host. "" as long as it is not ready
func answer() -> String:
	return link.status().get("answer", "") if not _host else ""


## Why it does not connect, for the menu: {own, friend: "easy", "hard", "steps" (difficult, too) or "" (not known); open, friend_open:
## that router lets everybody in; port, home: numbers for a port that is forwarded by hand}
func routers() -> Dictionary:
	var s := link.status()
	return {"own": s.get("router_kind", ""), "friend": s.get("friend_router", ""), "open": s.get("router_open", false), "friend_open": s.get("friend_open", false),
		"port": int(s.get("port", 0)), "home": s.get("home", "")}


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


func can_share() -> bool:
	return int(link.status().get("room", {}).get("most", 2)) > 2


## The host gives the seats: members say what it became.
func set_seats(count: int) -> void:
	_wish = clampi(count, 1, 3)
	_wish_at = Time.get_ticks_msec()
	link.command("seats %d" % _wish)


func start() -> void:
	if not link.command("start"):
		_fail(link.error(), true)


func poll() -> void:
	if state == State.OFF or not link:
		return
	log_file.take(link.status())
	var s := link.status()
	var room: Dictionary = s.get("room", {})
	if s.get("error", "") != "" and s.error != error:
		_fail(s.error, room.get("place", -1) >= 0)
		return
	var now: Array[Dictionary] = []
	for m: Dictionary in room.get("members", []):
		if m.here:
			now.append({"id": str(int(m.place)), "name": m.name, "ready": m.ready, "host": int(m.place) == 0,
				"me": int(m.place) == int(room.place), "way": m.way, "seats": maxi(1, int(m.get("seats", 1)))})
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
	if state == State.IN_ROOM and _wish != own_seats() and Time.get_ticks_msec() - _wish_at > SEAT_WAIT:      # somebody else was faster
		set_seats(own_seats())
		_fail("This room is full already.", true)
	if state == State.PLAYING and not _begun:
		_begun = true
		started.emit()


func playing() -> void:
	log_file.take(link.status())


## "Test My Connection": needs no friend. The answer comes with connection_test() after some seconds.
func test_connection() -> bool:
	if why_not() != "" or not link.command("open"):
		return false
	_ask_outside()
	return link.command("test")


## {done, verdict ("good", "likely", "hard", "blocked"), text}. {} = no test was made
func connection_test() -> Dictionary:
	log_file.take(link.status())
	return link.status().get("check", {})
