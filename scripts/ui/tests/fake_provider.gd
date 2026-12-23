class_name FakeProvider
extends NetProvider
## Made-up online service for building and testing the screens: nothing leaves this PC. The friend does what the test says.

var problem := ""            # why it cannot be used, empty = fine
var ways := {}               # calls that were made, for tests


func id() -> String: return "fake"
func title() -> String: return "Test Service"
func why_not() -> String: return problem


func create_room(values := {}, public := false) -> void:
	ways["create"] = [values, public]
	settings = values
	state = State.WORKING
	changed.emit()


func join(text: String) -> void:
	ways["join"] = text
	state = State.WORKING
	changed.emit()


func leave() -> void:
	ways["leave"] = true
	state = State.OFF
	members.clear()
	code = ""


func set_ready(on: bool) -> void:
	me().ready = on
	changed.emit()


func set_settings(values: Dictionary) -> void:
	settings = values
	changed.emit()


func start() -> void:
	state = State.PLAYING
	started.emit()


# --- What the test makes happen -----------------------------------------------------------------

func opened(as_host := true) -> void:
	code = "mk7q2d"
	state = State.IN_ROOM
	members = [{"id": "a", "name": "Max", "ready": false, "host": as_host, "me": true, "way": ""}]
	if not as_host:
		members.push_front({"id": "b", "name": "Anna", "ready": false, "host": true, "me": false, "way": "direct"})
	changed.emit()


func arrive(name := "Anna", way := "direct") -> void:
	members.append({"id": "b", "name": name, "ready": false, "host": false, "me": false, "way": way})
	changed.emit()


func friend(ready: bool) -> void:
	for m in members:
		if not m.me:
			m.ready = ready
	changed.emit()


func gone() -> void:
	members = members.filter(func(m): return m.me)
	changed.emit()


func breaks(message: String, still_in_room := false) -> void:
	_fail(message, still_in_room)
