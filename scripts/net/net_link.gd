class_name NetLink
extends RefCounted
## The way from the scripts to the netcode in the core process (core/net/net_api.h). Commands and answers are text.
## `core` is anything with net_command(String) -> int and net_status() -> String: the extension's core object, or a stand-in in
## tests.

const PROTOCOL := 1

var core: Object
var _status := {}
var _asked := -1


func _init(the_core: Object = null) -> void:
	core = the_core


func ready() -> bool:
	return core != null and core.has_method(&"net_command")


## true = done. The reason for false is in status().error.
func command(line: String) -> bool:
	_asked = -1
	return ready() and core.net_command(line) == 0


## Room, players, addresses and the running game, as net_status_json() describes them. Asked at most once per frame.
func status() -> Dictionary:
	if not ready():
		return {}
	if _asked != Engine.get_process_frames():
		_asked = Engine.get_process_frames()
		var parsed: Variant = JSON.parse_string(core.net_status())
		_status = parsed if parsed is Dictionary else {}
	return _status


func error() -> String:
	return status().get("error", "") if ready() else "The game program of this version cannot play online yet."


func build_id() -> String:
	return "vd%d-%s" % [PROTOCOL, status().get("build", "none")]


## 32 random bytes as text, for a room
static func new_key() -> String:
	return Crypto.new().generate_random_bytes(32).hex_encode()


## Letters that every command may carry
static func clean(text: String, most := 32) -> String:
	var out := ""
	for c in text.strip_edges():
		if c.unicode_at(0) >= 32:
			out += c
	return out.left(most)
