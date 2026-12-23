class_name NetLog
extends RefCounted
## Writes what happened while connecting and playing into user://online_log.txt, for sending to somebody who can help.
## It says which kinds of ways were tried and how it went. It has no address of anybody, no code and no key.

const FILE := "user://online_log.txt"
const LONGEST := 400000            # bytes, then it starts again and keeps the old one as online_log_old.txt

var _next := 0                     # number of the next line to take
var _build := ""


func take(status: Dictionary) -> void:
	var lines: Array = status.get("log", [])
	var first := int(status.get("log_first", 0))
	if first + lines.size() < _next:
		_next = 0                    # another game program
	if lines.is_empty() or first + lines.size() == _next:
		return
	var f := FileAccess.open(FILE, FileAccess.READ_WRITE if FileAccess.file_exists(FILE) else FileAccess.WRITE_READ)
	if f and f.get_length() > LONGEST:
		f.close()
		DirAccess.rename_absolute(FILE, "user://online_log_old.txt")
		f = FileAccess.open(FILE, FileAccess.WRITE)
	if f == null:
		return
	f.seek_end()
	if _build != str(status.get("build", "")) or _next == 0:
		_build = str(status.get("build", ""))
		f.store_line("=== %s, program %s" % [Time.get_datetime_string_from_system(false, true), _build])
	for i in lines.size():
		if first + i >= _next:
			f.store_line("%s  %s" % [Time.get_time_string_from_system(), lines[i]])
	_next = first + lines.size()


static func path() -> String:
	return ProjectSettings.globalize_path(FILE)
