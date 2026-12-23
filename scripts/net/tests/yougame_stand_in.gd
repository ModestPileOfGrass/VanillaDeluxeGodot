extends RefCounted
## Answers like YouGame's rooms as described in its SDK reference (sdk.md, "The room object", and sdk.js), on this PC only:
## tickets through the bridge, then one WebSocket per player with welcome, join, leave, lobby, state, msg, start. For tests.

var requests: Array[Dictionary] = []     # everything the game asked the app
var tickets: Array[Dictionary] = []
var make_public := false                 # answers with a public room, which the game must refuse

var _server := TCPServer.new()
var _rooms := {}                         # code -> {compatibility, size, state, revision, host, match, people: Array}
var _open: Array[Dictionary] = []        # {socket, ticket, room, id}
var _next := 1


class StandInBridge extends RefCounted:
	signal pushed(what: Dictionary)
	signal quit_asked
	var server: RefCounted
	var name := ""
	func present() -> bool:
		return true
	func game() -> String:
		return "vd-test-game"
	func poll() -> void:
		pass
	func request(type: String, body: Dictionary, done: Callable) -> void:
		var r: Array = server.answer(self, type, body)
		done.call_deferred(r[0], r[1])


func open() -> bool:
	return _server.listen(0, "127.0.0.1") == OK


func close() -> void:
	for c in _open:
		c.socket.close()
	_server.stop()


func new_bridge(name: String) -> RefCounted:
	var b := StandInBridge.new()
	b.server = self
	b.name = name
	return b


func answer(bridge: RefCounted, type: String, body: Dictionary) -> Array:
	requests.append({"type": type, "body": body})
	match type:
		"hello":
			return [true, {"game": "vd-test-game", "player": {"id": "p", "name": bridge.name}, "room": null, "account": true, "nameShared": true}]
		"mpTicket":
			for key in ["players", "mode", "lobby", "room"]:
				if not body.has(key):
					return [false, "missing " + key]
			var t := body.duplicate(true)
			t["name"] = bridge.name
			t["ticket"] = "t%d+/=" % _next
			_next += 1
			tickets.append(t)
			return [true, {"ticket": t.ticket, "url": "http://127.0.0.1:%d" % _server.get_local_port(), "room": body.room, "ice": [{"urls": ["stun:127.0.0.1:3478?transport=udp"]}]}]
	return [false, "Unknown request"]


func poll() -> void:
	while _server.is_connection_available():
		var s := WebSocketPeer.new()
		s.accept_stream(_server.take_connection())
		_open.append({"socket": s, "ticket": {}, "room": "", "id": ""})
	for c in _open.duplicate():
		var s: WebSocketPeer = c.socket
		s.poll()
		match s.get_ready_state():
			WebSocketPeer.STATE_OPEN:
				if c.id == "":
					_enter(c)
				while s.get_available_packet_count() > 0:
					var m: Variant = JSON.parse_string(s.get_packet().get_string_from_utf8())
					if m is Dictionary:
						_take(c, m)
			WebSocketPeer.STATE_CLOSED:
				_open.erase(c)
				_drop(c)


func _enter(c: Dictionary) -> void:
	# /room/CODE?ticket=...
	var url: String = c.socket.get_requested_url()
	var code := url.get_slice("/room/", 1).get_slice("?", 0)
	var ticket := url.get_slice("ticket=", 1).get_slice("&", 0).uri_decode()
	for t in tickets:
		if t.ticket == ticket and t.room == code:
			c.ticket = t
	c.id = "c%d" % _next
	_next += 1
	if c.ticket.is_empty():
		c.socket.close(4001, "bad ticket")
		return
	var room: Dictionary = _rooms.get_or_add(code, {"code": code, "compatibility": c.ticket.lobby.compatibility, "size": int(c.ticket.players), "mode": c.ticket.mode,
		"state": {}, "revision": 0, "host": c.id, "match": null, "people": []})
	if room.compatibility != c.ticket.lobby.compatibility:
		c.socket.close(4003, "incompatible")
		return
	if room.people.size() >= room.size:
		c.socket.close(4000, "full")
		return
	c.room = code
	room.people.append(c)
	room.revision += 1
	if room.people.size() == 1:
		room.host = c.id
	_send(c, {"t": "welcome", "me": c.id, "room": {"code": code, "size": room.size, "mode": room.mode, "queue": "casual" if make_public else "private", "round": 1, "lobby": c.ticket.lobby},
		"state": room.state, "playing": false, "ready": []}.merged(_list(room)))
	_all(room, {"t": "join", "player": {"id": c.id, "name": c.ticket.name}}.merged(_list(room)), c)
	_all(room, {"t": "lobby", "ready": [], "full": room.people.size() >= room.size}.merged(_list(room)))


func _list(room: Dictionary) -> Dictionary:
	return {"players": room.people.map(func(c: Dictionary) -> Dictionary: return {"id": c.id, "name": c.ticket.name, "user": null}), "host": room.host, "revision": room.revision}


func _take(c: Dictionary, m: Dictionary) -> void:
	var room: Dictionary = _rooms.get(c.room, {})
	if room.is_empty():
		return
	match str(m.get("t", "")):
		"ping":
			_send(c, {"t": "pong", "at": m.get("at")})
		"msg":
			var out := {"t": "msg", "from": c.id, "d": m.d}
			for o: Dictionary in room.people:
				if o != c and (not m.has("to") or m.to == o.id):
					_send(o, out)
		"state":
			for k: String in m.d:
				if m.d[k] == null: room.state.erase(k)
				else: room.state[k] = m.d[k]
			_all(room, {"t": "state", "from": c.id, "patch": m.d, "state": room.state}, c)
		"begin":
			if c.id != room.host:
				_send(c, {"t": "command-error", "action": "begin", "error": "Only the host game can start a match"})
			elif int(m.revision) != room.revision:
				_send(c, {"t": "command-error", "action": "begin", "error": "The lobby changed; use its current roster revision"})
			else:
				var ids: Array = room.people.map(func(o: Dictionary) -> String: return o.id)
				_all(room, {"t": "start", "matchId": "m1", "matchConnections": ids, "round": 1, "seed": 1234}.merged(_list(room)))
		"leave":
			c.socket.close(1000, "left")


func _drop(c: Dictionary) -> void:
	var room: Dictionary = _rooms.get(c.room, {})
	if room.is_empty():
		return
	room.people.erase(c)
	room.revision += 1
	if room.people.is_empty():
		_rooms.erase(c.room)
		return
	if room.host == c.id:
		room.host = room.people[0].id
	_all(room, {"t": "leave", "player": {"id": c.id, "name": c.ticket.name}, "reason": "left"}.merged(_list(room)))
	_all(room, {"t": "lobby", "ready": [], "full": false}.merged(_list(room)))


func _send(c: Dictionary, m: Dictionary) -> void:
	if c.socket.get_ready_state() == WebSocketPeer.STATE_OPEN:
		c.socket.send_text(JSON.stringify(m))


func _all(room: Dictionary, m: Dictionary, but := {}) -> void:
	for o: Dictionary in room.people:
		if o != but:
			_send(o, m)
