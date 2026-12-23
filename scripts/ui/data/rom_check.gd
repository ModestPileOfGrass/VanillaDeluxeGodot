class_name RomCheck
## Finds out what a chosen file is and says it in plain words. Also keeps a private copy of the ROM for the core.

const SHA1 := "a22713711b5cd58dfbafc9688dadea66c59888ce"
const CODE := "A2DE"

const BigZip := preload("res://scripts/core/hd/wii/big_zip.gd")

static var keep_path := "user://rom/nsmb.nds"


## {ok, key, args, bytes}. key is a UiText key, "" when the file is the exact USA game.
## key "rom.changed" may still be used when the player insists.
static func check(path: String) -> Dictionary:
	var name := path.get_file()
	if DirAccess.dir_exists_absolute(path):       # a folder with the game in it
		var inside := find_in(path)
		if inside == "":
			return _bad("rom.missing", [name])
		path = inside
		name = path.get_file()
	if not FileAccess.file_exists(path):
		return _bad("rom.missing", [name])
	var ext := path.get_extension().to_lower()
	var bytes: PackedByteArray
	if ext == "zip":
		bytes = _from_zip(path)
		if bytes.is_empty():
			return _bad("rom.archive", [name])
	elif ext in ["7z", "rar", "gz"]:
		return _bad("rom.archive", [name])
	else:
		var f := FileAccess.open(path, FileAccess.READ)
		if f == null:
			return _bad("rom.missing", [name])
		if f.get_length() > 256 * 1024 * 1024:
			return _bad("rom.not_ds", [name])
		bytes = f.get_buffer(f.get_length())
	return check_bytes(bytes, name)


static func check_bytes(bytes: PackedByteArray, name: String) -> Dictionary:
	if bytes.size() < 0x200:
		return _bad("rom.small", [name])
	# Every DS game holds the same logo at 0xC0, so its checksum at 0x15C is always 0xCF56.
	if bytes.decode_u16(0x15C) != 0xCF56:
		return _bad("rom.not_ds", [name])
	var code := bytes.slice(0x0C, 0x10).get_string_from_ascii()
	if not code.begins_with("A2D"):
		return _bad("rom.other", [name])
	if code != CODE:
		var where := "region." + code.right(1)
		return _bad("rom.region", [name, UiText.t(where if UiText.has(where) else "region.other")])
	if bytes.size() < 0x1000000:
		return _bad("rom.small", [name])
	var h := HashingContext.new()
	h.start(HashingContext.HASH_SHA1)
	h.update(bytes)
	if h.finish().hex_encode() != SHA1:
		return {"ok": false, "key": "rom.changed", "args": [name], "bytes": bytes}
	return {"ok": true, "key": "", "args": [name], "bytes": bytes}


static func message(r: Dictionary) -> String:
	return "" if r.key == "" else UiText.t(r.key) % r.args


static func _bad(key: String, args: Array) -> Dictionary:
	return {"ok": false, "key": key, "args": args, "bytes": PackedByteArray()}


static func _from_zip(path: String) -> PackedByteArray:
	var z := BigZip.new()
	var inside := find_in(path)
	return z.read(inside) if inside != "" and z.open(path) else PackedByteArray()


## The DS game in a zip (its name inside) or in a folder (whole path, also a zip there), "" when there is none.
static func find_in(path: String) -> String:
	if DirAccess.dir_exists_absolute(path):
		for f in DirAccess.get_files_at(path):
			if f.get_extension().to_lower() == "nds": return path.path_join(f)
		for f in DirAccess.get_files_at(path):
			if f.get_extension().to_lower() == "zip" and find_in(path.path_join(f)) != "": return path.path_join(f)
		return ""
	var z := BigZip.new()
	if path.get_extension().to_lower() != "zip" or not z.open(path): return ""
	for f in z.files():
		if f.get_extension().to_lower() == "nds" and not f.get_file().begins_with("."): return f
	return ""


## Reads the pictures and sounds for the menus and keeps the ROM. Returns "" or a UiText key.
## Runs on a worker thread, so nothing here touches the scene.
static func take(bytes: PackedByteArray) -> String:
	if OS.get_thread_caller_id() != OS.get_main_thread_id():
		Thread.set_thread_safety_checks_enabled(false)   # RomStore is a node, but only its data is used here
	RomStore.load_rom_bytes(bytes)
	if not RomStore.is_ready():
		return "rom.extract"
	DirAccess.make_dir_recursive_absolute(keep_path.get_base_dir())
	var f := FileAccess.open(keep_path + ".new", FileAccess.WRITE)
	if f == null:
		return "rom.store"
	f.store_buffer(bytes)
	var fine := f.get_error() == OK
	f.close()
	if not fine or DirAccess.rename_absolute(keep_path + ".new", keep_path) != OK:
		return "rom.store"
	return ""


## True when the next start can go on without asking.
static func remembered() -> bool:
	return FileAccess.file_exists(keep_path) and RomStore.is_ready()
