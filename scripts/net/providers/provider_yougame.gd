class_name NetProviderYouGame
extends NetProvider
## YouGame rooms (https://yougame.co). Written against the SDK reference of 2026-12 (sdk.md, sdk.js); every message that is
## used here is listed in docs/YOUGAME.md. Switched on by game_id in scripts/net/online.cfg.
##
## YouGame only brings the players together: room, names, invitation, leaving. The connection data goes through the room
## as messages between the players, then the PCs talk directly (core/net). Rooms are always private ("friends"): there is
## no code here that enters a public queue.

const Config := preload("res://scripts/net/net_config.gd")
const Bridge := preload("res://scripts/net/providers/yougame_bridge.gd")
const CODE_LETTERS := "abcdefghjkmnpqrstuvwxyz23456789"   # as newCode() of the SDK
const PING_SECONDS := 1.0
const TEST_MODE := "vd-test"       # the queue of tests: never the one of players

var bridge = Bridge.new()          # tests put a stand-in here
var test_room := false             # tests: uses TEST_MODE

var _socket: WebSocketPeer
var _hello := {}
var _me := ""                      # own connection id
var _host := ""
var _players: Array = []
var _revision := 0
var _playing := false
var _room_state := {}              # shared by all: ready_<id>, settings, places, key_round
var _key := ""                     # of the room, made by the host, sent only to the members
var _place := -1
var _cards := {}                   # connection id -> Array of addresses
var _sent_card := ""
var _pinged := 0.0
var _begun := false


func id() -> String:
	return "yougame"


func title() -> String:
	return "YouGame"


func why_not() -> String:
	if Config.yougame_id() == "":
		return "YouGame is not switched on in this version."
	if not bridge.present():
		return "Start the game from the YouGame app to play with YouGame friends."
	if bridge.game() != Config.yougame_id():
		return "This copy was started as another YouGame game (%s)." % bridge.game()
	return "" if link and link.ready() else "The game program of this version cannot play online yet."


# ---------------------------------------------------------------- room
func create_room(values := {}, _public := false) -> void:
	var letters := ""
	for b in Crypto.new().generate_random_bytes(8):
		letters += CODE_LETTERS[b % CODE_LETTERS.length()]
	settings = values
	_enter(letters)


## A room code (6 to 12 small letters and digits), or a link that has it as room=
func join(text: String) -> void:
	text = text.strip_edges()
	var at := text.find("room=")
	if at >= 0:
		text = text.substr(at + 5).get_slice("&", 0).get_slice("#", 0)
	text = text.to_lower()
	var right := text.length() >= 6 and text.length() <= 12
	for c in text:
		right = right and (c >= "a" and c <= "z" or c >= "0" and c <= "9")
	if not right:
		_fail("This is not a YouGame room code. It has 6 to 12 small letters and digits.")
		return
	settings = {}
	_enter(text)


## When the player opened the game with an invitation, YouGame tells its room. Empty = no invitation.
func check_invitation(done: Callable) -> void:
	_say_hello(func() -> void: done.call(str(_hello.get("room", "")) if _hello.get("room") else ""))


func _say_hello(then: Callable) -> void:
	if not _hello.is_empty():
		then.call()
		return
	bridge.request("hello", {}, func(ok: bool, result: Variant) -> void:
		if not ok or not result is Dictionary:
			_fail("YouGame does not answer. Start the game again from the YouGame app.")
			return
		_hello = result
		var player: Variant = _hello.get("player")
		if player is Dictionary and str(player.get("name", "")) != "":
			player_name = NetLink.clean(str(player.name))
		then.call())


func _enter(room: String) -> void:
	leave()
	error = ""
	if why_not() != "":
		_fail(why_not())
		return
	if not link.command("open"):
		_fail(link.error())
		return
	state = State.WORKING
	code = room
	changed.emit()
	_say_hello(func() -> void:
		if code != room:
			return
		# A room code makes the ticket's room private. The version is part of it: others are refused by YouGame.
		var ask := {"players": max_players, "mode": TEST_MODE if test_room else Config.yougame_mode(), "ranked": false,
			"room": room, "lobby": {"version": 1, "minPlayers": 2, "maxLocalPlayers": 1, "compatibility": build_id()}}
		bridge.request("mpTicket", ask, _got_ticket.bind(room)))


func _got_ticket(ok: bool, result: Variant, room: String) -> void:
	if state != State.WORKING or code != room:
		return
	if not ok or not result is Dictionary or str(result.get("ticket", "")) == "":
		_fail("YouGame did not open the room: %s" % (str(result) if not ok and str(result) != "" else "no answer"))
		return
	if str(result.get("queue", "private")) in ["casual", "ranked"]:
		_fail("YouGame offered a public room. The game only uses private ones.")
		return
	if str(result.get("url", "")) == "":
		_fail("YouGame gave no way to its rooms. The build must be listed with \"net\": \"internet\".")
		return
	# Its STUN servers tell this PC how it looks from outside
	for server: Variant in result.get("ice", []) if result.get("ice") is Array else []:
		var urls: Variant = server.get("urls", []) if server is Dictionary else []
		for u: Variant in urls if urls is Array else [urls]:
			if str(u).begins_with("stun:"):
				link.command("stun " + str(u).substr(5).get_slice("?", 0))
	link.command("name " + NetLink.clean(player_name))
	_socket = WebSocketPeer.new()
	_socket.inbound_buffer_size = 1 << 20
	var url := str(result.url)
	if url.begins_with("http"):
		url = "ws" + url.substr(4)
	if _socket.connect_to_url("%s/room/%s?ticket=%s" % [url, room, str(result.ticket).uri_encode()]) != OK:
		_fail("The YouGame room cannot be reached.")


func leave() -> void:
	if _socket and _socket.get_ready_state() == WebSocketPeer.STATE_OPEN:
		_push({"t": "leave"})
		_socket.close(1000, "left")
		_socket.poll()
	if state != State.OFF:
		link.command("leave")
	_socket = null
	state = State.OFF
	members.clear()
	code = ""
	_me = ""
	_host = ""
	_players = []
	_room_state = {}
	_key = ""
	_place = -1
	_cards = {}
	_sent_card = ""
	_playing = false
	_begun = false


func invitation(_place_wanted := 1) -> String:
	return "https://yougame.co/g/%s?room=%s" % [Config.yougame_id(), code] if code != "" else ""


func set_ready(on: bool) -> void:
	_set_state({"ready_" + _me: on})


func set_settings(values: Dictionary) -> void:
	settings = values
	if is_host():
		_set_state({"settings": values})
		link.command("settings " + JSON.stringify(values))


func start() -> void:
	if not is_host():
		return
	if members.size() < 2:
		_fail("Nobody else is here yet.", true)
		return
	for m in members:
		if not m.ready and not m.me:
			_fail("%s is not ready." % m.name, true)
			return
	_push({"t": "begin", "revision": _revision})


# ---------------------------------------------------------------- messages
func _push(message: Dictionary) -> void:
	if _socket and _socket.get_ready_state() == WebSocketPeer.STATE_OPEN:
		_socket.send_text(JSON.stringify(message))


func _set_state(patch: Dictionary) -> void:
	for k: String in patch:
		_room_state[k] = patch[k]
	_push({"t": "state", "d": patch})
	_refresh()


func poll() -> void:
	bridge.poll()
	if not _socket:
		return
	_socket.poll()
	match _socket.get_ready_state():
		WebSocketPeer.STATE_OPEN:
			while _socket and _socket.get_available_packet_count() > 0:
				var m: Variant = JSON.parse_string(_socket.get_packet().get_string_from_utf8())
				if m is Dictionary:
					_take(m)
		WebSocketPeer.STATE_CLOSED:
			var reason := _socket.get_close_reason()
			var was := state
			_socket = null
			if was == State.PLAYING:
				return                 # the PCs play directly, they do not need the room any more
			link.command("leave")
			_fail({"kicked": "The host removed you from the room.", "full": "The room is full.",
				"left": "You left the room."}.get(reason, "The YouGame room was closed or refused this version of the game. Both players need the same version."))
			return
	if not _socket or _me == "":
		return
	var now := Time.get_ticks_msec() / 1000.0
	if now - _pinged > PING_SECONDS:
		_pinged = now
		_push({"t": "ping", "at": int(now * 1000)})
	# Own addresses, again when a new one was found
	var card := JSON.stringify(link.status().get("addresses", []))
	if card != _sent_card and card != "[]":
		_sent_card = card
		_send_card("")


func _send_card(to: String) -> void:
	var message := {"t": "msg", "d": {"vd": "card", "addresses": link.status().get("addresses", [])}}
	if to != "":
		message["to"] = to
	_push(message)


func _take(m: Dictionary) -> void:
	match str(m.get("t", "")):
		"probe":
			if m.get("n") is String:
				_push({"t": "probe-ack", "n": m.n})
		"welcome":
			var room: Dictionary = m.get("room", {}) if m.get("room") is Dictionary else {}
			if str(room.get("queue", "")) != "private":
				leave()
				_fail("This YouGame room is public. The game only uses private ones.")
				return
			_me = str(m.get("me", ""))
			_room_state = m.state if m.get("state") is Dictionary else {}
			state = State.IN_ROOM
			_roster(m)
			if _host == _me:
				_set_state({"settings": settings})
				link.command("settings " + JSON.stringify(settings))
			_sent_card = ""
		"join", "leave", "away", "back", "lobby", "host":
			_roster(m)
			if m.t == "join" and m.get("player") is Dictionary:
				_send_card(str(m.player.get("id", "")))
		"state":
			var patch: Dictionary = m.patch if m.get("patch") is Dictionary else {}
			for k: String in patch:
				if patch[k] == null:
					_room_state.erase(k)
				else:
					_room_state[k] = patch[k]
			_refresh()
		"msg":
			if m.get("d") is Dictionary:
				_take_message(str(m.get("from", "")), m.d)
		"start":
			_roster(m)
			_begin()
		"command-error":
			_fail("YouGame: %s" % str(m.get("error", "The room refused the start.")), true)


func _take_message(from: String, d: Dictionary) -> void:
	match str(d.get("vd", "")):
		"card":
			var list: Array = []
			for a: Variant in d.get("addresses", []) if d.get("addresses") is Array else []:
				if a is String and a.length() < 64 and list.size() < 6 and not " " in a and not "\n" in a:
					list.append(a)
			_cards[from] = list
			_tell_peers()
		"key":
			# Only the host makes the key, and only one for every new list of players
			if from == _host and d.get("key") is String and d.key.length() == 64 and d.key.is_valid_hex_number() and d.get("places") is Dictionary:
				_use_key(d.key, d.places)


## Who is here. Every change of the list gets a new key and new places from the host: 0, 1, 2 ... without holes.
func _roster(m: Dictionary) -> void:
	if m.get("revision") is float:
		_revision = int(m.revision)
	if m.get("host") is String:
		_host = m.host
	var before := _players.map(func(p: Dictionary) -> String: return str(p.id))
	if m.get("players") is Array:
		_players = m.players.filter(func(p: Variant) -> bool: return p is Dictionary and p.has("id"))
	var after := _players.map(func(p: Dictionary) -> String: return str(p.id))
	if _host == _me and _me != "" and (before != after or _key == "") and state != State.PLAYING:
		var places := {_me: 0}
		for p: String in after:
			if p != _me:
				places[p] = places.size()
		var key := NetLink.new_key()
		for p: String in after:
			if p != _me:
				_push({"t": "msg", "to": p, "d": {"vd": "key", "key": key, "places": places}})
		_use_key(key, places)
	_refresh()


func _use_key(key: String, places: Dictionary) -> void:
	if state == State.PLAYING or not places.has(_me):
		return
	_key = key
	_place = clampi(int(places[_me]), 0, 3)
	_room_state["places"] = places
	link.command("room %s %d" % [key, _place])
	_tell_peers()


func _tell_peers() -> void:
	var places: Dictionary = _room_state.get("places", {})
	if _key == "":
		return
	for p: String in places:
		if p != _me:
			link.command("peer %d %s" % [clampi(int(places[p]), 0, 3), " ".join(_cards.get(p, []))])


func _refresh() -> void:
	members.clear()
	for p: Dictionary in _players:
		var pid := str(p.id)
		members.append({"id": pid, "name": NetLink.clean(str(p.get("name", "Player"))), "ready": _room_state.get("ready_" + pid, false) == true,
			"host": pid == _host, "me": pid == _me, "way": ""})
	if _host != _me and _room_state.get("settings") is Dictionary:
		settings = _room_state.settings
	changed.emit()


func _begin() -> void:
	if _begun:
		return
	_begun = true
	state = State.PLAYING
	link.command("settings " + JSON.stringify(settings))
	if not link.command("begin %d" % _players.size()):
		_fail(link.error(), true)
		return
	started.emit()
	changed.emit()
