class_name CoreProfile
extends RefCounted
## The controls of one device: two bindings per action, deadzone, rumble. Saved as a small text file per device in
## user://core/controls. Controllers of the same model share one file.

const VERSION := 1
const SLOTS := 2
const DEADZONE := 0.35
const DEADZONE_MIN := 0.1
const DEADZONE_MAX := 0.9

static var folder := "user://core/controls"   # tests use another one

var id := ""
var kind := CoreNames.GENERIC
var raw := false             # a pad without a button table in the engine
var bindings := {}        # action -> [code, code], "" = nothing
var deadzone := DEADZONE
var rumble := true


static func open(profile_id: String, device_kind: String, raw_pad := false) -> CoreProfile:
	var p := CoreProfile.new()
	p.raw = raw_pad
	p.id = profile_id.validate_filename().left(100)
	p.kind = device_kind
	p.reset()
	p._load()
	return p


func reset() -> void:
	bindings = CoreNames.default_bindings(kind, raw).duplicate(true)
	deadzone = DEADZONE
	rumble = true


func binding(action: String, slot: int) -> String:
	return bindings[action][slot] if bindings.has(action) else ""


## Sets one binding and saves. A button does only one thing, so it is taken away from any other action first.
## Returns that action, or "".
func bind(action: String, slot: int, code: String) -> String:
	if not bindings.has(action) or slot < 0 or slot >= SLOTS or code != "" and not CoreNames.is_code(kind, code):
		return ""
	var taken := ""
	if code != "":
		for other: String in bindings:
			for i in SLOTS:
				if bindings[other][i] == code and not (other == action and i == slot):
					bindings[other][i] = ""
					if other != action:
						taken = other
	bindings[action][slot] = code
	save()
	return taken


func path() -> String:
	return folder.path_join(id + ".json")


## Written to a second file first, so a crash cannot leave half a profile.
func save() -> bool:
	DirAccess.make_dir_recursive_absolute(folder)
	var temporary := path() + ".tmp"
	var f := FileAccess.open(temporary, FileAccess.WRITE)
	if f == null:
		return false
	f.store_string(JSON.stringify({"version": VERSION, "kind": kind, "deadzone": deadzone, "rumble": rumble,
		"bindings": bindings}, "\t"))
	f.close()
	return DirAccess.rename_absolute(temporary, path()) == OK


## Anything missing or wrong in the file keeps its default.
func _load() -> void:
	if not FileAccess.file_exists(path()):
		return
	var json := JSON.new()
	if json.parse(FileAccess.get_file_as_string(path())) != OK or not json.data is Dictionary:
		return
	var data: Dictionary = json.data
	if data.get("kind") != kind:
		return
	if data.get("deadzone") is float:
		deadzone = clampf(data.deadzone, DEADZONE_MIN, DEADZONE_MAX)
	if data.get("rumble") is bool:
		rumble = data.rumble
	if not data.get("bindings") is Dictionary:
		return
	for action: String in bindings:
		var saved: Variant = data.bindings.get(action)
		if not saved is Array:
			continue
		for i in SLOTS:
			var code: Variant = saved[i] if i < saved.size() else ""
			if code is String and (code == "" or CoreNames.is_code(kind, code)):
				bindings[action][i] = code
