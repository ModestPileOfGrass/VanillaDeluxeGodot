class_name NetMail
extends RefCounted
## Carries the sealed cards of a room to the mailbox (tools/mailbox) and brings those of the others back: the host's PC has to
## know where a friend knocks from, else its router keeps the friend out. Without a mailbox, players send the texts themselves.
## Call poll() once per frame. Never blocks.

const WAIT := 2.0                 # seconds between two questions
const GIVE_UP := 8.0              # seconds for one answer

var link: NetLink
var url := ""                     # "https://name.workers.dev" or "http://127.0.0.1:8787"
var error := ""                   # plain words, empty = fine
var reached := false              # it answered at least once
var _who := Crypto.new().generate_random_bytes(8).hex_encode()
var _http: HTTPClient
var _host := false
var _place := -1                  # from an invitation, or given by the mailbox
var _next := 0.0
var _began := 0.0
var _asked := false
var _body := PackedByteArray()
var _seen := {}                   # place -> card, each is told to the core once


func start(the_link: NetLink, address: String, host: bool, place := -1) -> void:
	stop()
	link = the_link
	url = address.strip_edges().trim_suffix("/")
	_host = host
	_place = place


func stop() -> void:
	if _http:
		_http.close()
	_http = null
	url = ""
	error = ""
	reached = false
	_seen = {}
	_next = 0.0
	_place = -1


func poll() -> void:
	if url == "":
		return
	var now := Time.get_ticks_msec() / 1000.0
	if _http == null:
		if now >= _next:
			_begin(now)
		return
	_http.poll()
	match _http.get_status():
		HTTPClient.STATUS_CONNECTED:
			if not _asked:
				_ask()
			else:
				_done(now)            # an answer without a body
		HTTPClient.STATUS_BODY:
			_body.append_array(_http.read_response_body_chunk())
			if _http.get_status() != HTTPClient.STATUS_BODY or _body.size() > 20000:
				_done(now)
			return
		HTTPClient.STATUS_RESOLVING, HTTPClient.STATUS_CONNECTING, HTTPClient.STATUS_REQUESTING:
			pass
		_:
			_failed(now)
	if _http and now - _began > GIVE_UP:
		_failed(now)


func _begin(now: float) -> void:
	var mail: Dictionary = link.status().get("mail", {})
	if str(mail.get("box", "")) == "" or str(mail.get("card", "")) == "":
		_next = now + 0.2
		return
	var tls := url.begins_with("https://")
	var place := url.trim_prefix("https://").trim_prefix("http://")
	var port := int(place.get_slice(":", 1)) if ":" in place else (443 if tls else 80)
	_http = HTTPClient.new()
	_began = now
	_asked = false
	_body.clear()
	if _http.connect_to_host(place.get_slice(":", 0), port, TLSOptions.client() if tls else null) != OK:
		_failed(now)


func _ask() -> void:
	_asked = true
	var mail: Dictionary = link.status().get("mail", {})
	var ask := {"who": _who, "host": _host, "card": mail.get("card", "")}
	if not _host and _place > 0:
		ask["place"] = _place
	_http.request(HTTPClient.METHOD_POST, "/box/" + str(mail.get("box", "")), ["Content-Type: application/json"], JSON.stringify(ask))


func _done(now: float) -> void:
	_http.close()
	_http = null
	_next = now + WAIT
	var parser := JSON.new()
	if parser.parse(_body.get_string_from_utf8()) != OK or not parser.data is Dictionary:
		error = "The mailbox does not understand this version of the game."
		return
	var d: Dictionary = parser.data
	error = str(d.get("error", ""))
	reached = true
	if error != "":
		return
	if not _host and _place < 0:
		_place = clampi(int(d.get("place", 1)), 1, 3)
		link.command("mail-place %d" % _place)
	for c: Variant in d.get("cards", []) if d.get("cards") is Array else []:
		if not c is Dictionary:
			continue
		var place := int(c.get("place", -1))
		var card := str(c.get("card", ""))
		if place < 0 or place > 3 or place == _place or card.length() > 1000 or " " in card or _seen.get(place, "") == card:
			continue
		_seen[place] = card
		if not link.command("mail-card %d %s" % [place, card]) and place == 0:
			error = link.error()
			url = ""              # a wrong code does not get better by asking again


func _failed(now: float) -> void:
	_http.close()
	_http = null
	_next = now + WAIT * 2.0
	if not reached:
		error = "The mailbox cannot be reached. Is this PC online?"
