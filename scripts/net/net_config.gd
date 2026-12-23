class_name NetConfig
extends RefCounted
## Reads scripts/net/online.cfg. A file user://online.cfg wins, for tests on one PC.

static var _file: ConfigFile


static func _get_value(section: String, key: String, fallback: Variant) -> Variant:
	if not _file:
		_file = ConfigFile.new()
		if _file.load("user://online.cfg") != OK:
			_file.load("res://scripts/net/online.cfg")
	return _file.get_value(section, key, fallback)


## For tests: values instead of the file
static func use(values: ConfigFile) -> void:
	_file = values


static func meeting_server() -> String:
	return str(_get_value("direct", "meeting_server", "")).strip_edges()


static func mailbox() -> String:
	return str(_get_value("direct", "mailbox", "")).strip_edges()


static func upnp() -> bool:
	return bool(_get_value("direct", "upnp", true))


static func stun() -> Array:
	var list: Variant = _get_value("direct", "stun", [])
	return list if list is Array else []


static func yougame_id() -> String:
	return str(_get_value("yougame", "game_id", "")).strip_edges().to_lower()


static func yougame_mode() -> String:
	return str(_get_value("yougame", "mode", "coop")).strip_edges().to_lower()
