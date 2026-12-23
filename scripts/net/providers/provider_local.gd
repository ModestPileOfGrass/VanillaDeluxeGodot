class_name NetProviderLocal
extends NetProviderDirect
## Two copies of the game on this PC, for tests: the invitation goes through a file in the user folder. Off in normal
## builds; start both copies with the environment variable VD_NET_LOCAL=1.

const FILE := "user://net_local_invitation.txt"

var _written := ""


func id() -> String:
	return "local"


func title() -> String:
	return "This PC (test)"


func why_not() -> String:
	return "Only for tests." if OS.get_environment("VD_NET_LOCAL") == "" else super()


func create_room(values := {}, _public := false) -> void:
	_written = ""
	super(values)


func join(_text := "") -> void:
	var text := FileAccess.get_file_as_string(FILE)
	if text == "":
		_fail("The other copy has not opened a room yet.")
		return
	super(text)


func poll() -> void:
	super()
	if state != State.OFF and _host and invitation() != _written:
		_written = invitation()
		var f := FileAccess.open(FILE, FileAccess.WRITE)
		if f:
			f.store_string(_written)


func leave() -> void:
	if _host and _written != "":
		DirAccess.remove_absolute(ProjectSettings.globalize_path(FILE))
	super()
