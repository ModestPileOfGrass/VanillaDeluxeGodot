class_name WiiUFiles
## The player's own New Super Mario Bros. U files for the Deluxe graphics (scripts/core/hd/wii reads them).
## The player points at a zip or at any folder: this class finds the game in it, copies the few files that are needed to
## user://wiiu once, checks them and remembers it. The zip or folder is only read. Encrypted dumps are never opened.
##
##   WiiUFiles.is_ours(path) quick: does this zip or folder look like the game?
##   WiiUFiles.check(path)   looks without copying or changing anything, may run on a thread
##   WiiUFiles.start(path)   zip, folder at any level, or a file in it. Works on a worker thread, returns at once
##   WiiUFiles.busy(), progress(), cancel()
##   WiiUFiles.result()      {key, text, ready, all, missing, root} when busy() is false
##   key: "" ready | "some" partly | "none" not this game | "locked" encrypted | "switch" files of the Switch game |
##        "broken" cannot be read | "space" disk full | "cancelled"

const NOTE := "user://wiiu_dir.txt"
const COPY := "user://wiiu"
const PART := "user://wiiu_part"          # until everything is there
const ACTORS := "content/Common/actor"
const LEVELS := "content/Common/course_res_pack"
const LIBRARY := "res://scripts/core/hd/wii/library.gd"
const ZIP := "res://scripts/core/hd/wii/big_zip.gd"
const LOCKED := ["app", "h3", "tmd", "tik", "wud", "wux", "wua", "wuhb", "nsp", "xci"]
const SEARCH := 4000                      # folders to look into at most

static var spare := 30 << 20              # bytes that must stay free on the disk
static var _task := -1
static var _stop := false
static var _share := 0.0
static var _result := {}


# ---------------------------------------------------------------- import

static func start(path: String) -> void:
	if busy(): return
	_stop = false
	_share = 0.0
	_result = {}
	_task = WorkerThreadPool.add_task(_run.bind(path), false, "Wii U files")


static func busy() -> bool:
	if _task < 0: return false
	if not WorkerThreadPool.is_task_completed(_task): return true
	WorkerThreadPool.wait_for_task_completion(_task)
	_task = -1
	return false


static func progress() -> float: return _share
static func cancel() -> void: _stop = true
static func result() -> Dictionary: return {} if busy() else _result


static func _run(path: String) -> void:
	var r := _import(path.replace("\\", "/").trim_suffix("/"))
	if r.key not in ["cancelled", "space"]: _clear(PART)      # else the next try goes on where this one ended
	r.text = words(r)
	_result = r
	_share = 1.0


static func _import(path: String) -> Dictionary:
	var from := _source(path)
	if from.key != "": return _answer(from.key)
	var need := {}                        # archive -> true
	for a in needs().values():
		for n: String in a: need[n.to_lower()] = true
	for n: String in _table().get("NICE", []): need[n.to_lower()] = true
	var jobs := []                        # [name in the source, place below user://wiiu]
	for f: String in from.files:
		var n := f.get_file()
		if n.get_extension().to_lower() == "szs" and need.has(n.get_basename().to_lower()):
			jobs.append([f, "%s/%s" % [LEVELS if f.to_lower().contains("/course_res_pack/") else ACTORS, n]])
	if jobs.is_empty(): return _answer("none")
	var mark := PART + "/source.txt"      # what is already there from a try that was stopped is used again
	if not FileAccess.file_exists(mark) or FileAccess.get_file_as_string(mark) != path:
		_clear(PART)
		DirAccess.make_dir_recursive_absolute(PART)
		var m := FileAccess.open(mark, FileAccess.WRITE)
		if m == null or not m.store_string(path): return _answer("space")
		m.close()
	var zip = null
	if from.zip != "":
		zip = load(ZIP).new()
		if not zip.open(from.zip): return _answer("broken")
	var good := {}; var bad := ""
	var sizes := []; var sum := 0
	for j in jobs:
		sizes.append(zip.size_of(j[0]) if zip else _length(j[0]))
		sum += sizes[-1]
	var disk := DirAccess.open("user://")
	if disk == null or disk.get_space_left() < sum + spare: return _answer("space")
	for i in jobs.size():
		if _stop: return _answer("cancelled")
		if sizes[i] > 32 and _length(PART.path_join(jobs[i][1])) == sizes[i]:
			good[jobs[i][1].get_file().get_basename().to_lower()] = true
			_share = 0.95 * (i + 1) / jobs.size()
			continue
		var d: PackedByteArray = zip.read(jobs[i][0]) if zip else FileAccess.get_file_as_bytes(jobs[i][0])
		var kind := _kind(d)
		if kind != "": bad = kind
		else:
			var to: String = PART.path_join(jobs[i][1])
			DirAccess.make_dir_recursive_absolute(to.get_base_dir())
			var out := FileAccess.open(to + ".new", FileAccess.WRITE)      # a name of its own until it is whole
			if out == null or not out.store_buffer(d): return _answer("space")
			out.close()
			if DirAccess.rename_absolute(to + ".new", to) != OK: return _answer("space")
			good[jobs[i][1].get_file().get_basename().to_lower()] = true
		_share = 0.95 * (i + 1) / jobs.size()
	if good.is_empty(): return _answer(bad if bad != "" else "none")
	var fault := _try(PART)
	if fault != "": return _answer(fault)
	_clear(COPY)
	DirAccess.remove_absolute(mark)
	if DirAccess.rename_absolute(PART, COPY) != OK or not _note(COPY): return _answer("space")
	return _count(good, COPY)


# Where the game is: {key, zip (path or ""), files (full names), root}. Changes nothing.
static func _source(path: String) -> Dictionary:
	var out := {"key": "none", "zip": "", "files": [], "root": ""}
	if FileAccess.file_exists(path):
		if path.get_extension().to_lower() == "zip": return _in_zip(path)
		if path.get_extension().to_lower() in LOCKED:
			out.key = "locked"
			return out
		path = path.get_base_dir()
	if not DirAccess.dir_exists_absolute(path): return out
	var at := find(path)
	if at != "":
		for d in [ACTORS, LEVELS]:
			if not DirAccess.dir_exists_absolute(at.path_join(d)): continue
			for f in DirAccess.get_files_at(at.path_join(d)): out.files.append(at.path_join(d).path_join(f))
		out.key = ""; out.root = at
		return out
	for f in DirAccess.get_files_at(path):    # a folder with the zip in it
		if f.get_extension().to_lower() == "zip":
			var z := _in_zip(path.path_join(f))
			if z.key == "": return z
			if z.key == "locked": out.key = "locked"
		elif f.get_extension().to_lower() in LOCKED: out.key = "locked"
	return out


static func _in_zip(path: String) -> Dictionary:
	var out := {"key": "none", "zip": path, "files": [], "root": path}
	var z = load(ZIP).new()
	if not z.open(path):
		out.key = "broken"
		return out
	var here := "/" + ACTORS.to_lower() + "/"; var levels := "/" + LEVELS.to_lower() + "/"
	var found := false
	for f: String in z.files():
		var low := "/" + f.to_lower()
		if f.ends_with("/"): continue
		if low.contains(here): out.files.append(f); found = true
		elif low.contains(levels): out.files.append(f)
		elif f.get_extension().to_lower() in LOCKED: out.key = "locked"
	if found: out.key = ""
	return out


static func _length(path: String) -> int:
	var f := FileAccess.open(path, FileAccess.READ) if FileAccess.file_exists(path) else null
	return f.get_length() if f else 0


# "" = a file as the Wii U game has it.
static func _kind(d: PackedByteArray) -> String:
	if d.size() < 32: return "broken"
	return "" if d.slice(0, 4).get_string_from_ascii() in ["Yaz0", "SARC", "FRES"] else "locked"


# Reads one small model for real, with the code the game uses. "" = it can be used.
static func _try(folder: String) -> String:
	if not ResourceLoader.exists(LIBRARY): return ""
	var lib = load(LIBRARY)
	var fault := "broken"
	for f in DirAccess.get_files_at(folder.path_join(ACTORS)):
		if f.get_basename().to_lower() not in ["i_kinoko", "kuribo", "i_star", "mariomdl"]: continue
		var inside: Dictionary = lib._contents(folder.path_join(ACTORS).path_join(f))
		for n in inside:
			var d: PackedByteArray = lib.Packs.unpack(inside[n])
			if d.size() > 8 and d.slice(0, 8).get_string_from_ascii() == "FRES    ": return "switch"     # its mark in the Switch game
			var r = lib._reader(d)
			if r and r.model_names().size() and r.model(r.model_names()[0]) != null: return ""
	return fault


static func _clear(folder: String) -> void:       # only ever the two folders of this class
	if folder != COPY and folder != PART and not folder.begins_with(COPY + "/") and not folder.begins_with(PART + "/"): return
	if not DirAccess.dir_exists_absolute(folder): return
	for f in DirAccess.get_files_at(folder): DirAccess.remove_absolute(folder.path_join(f))
	for d in DirAccess.get_directories_at(folder): _clear(folder.path_join(d))
	DirAccess.remove_absolute(folder)


# ---------------------------------------------------------------- answers

static func _answer(key: String, at := "") -> Dictionary:
	return {"key": key, "root": at, "ready": 0, "all": needs().size(), "files": 0, "missing": PackedStringArray()}


static func _count(good: Dictionary, at: String) -> Dictionary:
	var out := _answer("", at)
	out.files = good.size()
	var list := needs()
	for n: String in list:
		if list[n].all(func(a: String) -> bool: return good.has(a.to_lower())): out.ready += 1
		else: out.missing.append(n)
	out.key = "" if out.ready == out.all else "some"
	return out


## What to tell the player.
static func words(r: Dictionary) -> String:
	match r.key:
		"": return "Your files are ready: all %d characters and objects were found. The next level uses them." % r.all
		"some": return "Your files are ready, but only %d of %d characters and objects were found. Missing: %s. These keep the DS look." % [r.ready, r.all, _some(r.missing)]
		"none": return "New Super Mario Bros. U was not found here. Choose the folder that has \"content\", \"code\" and \"meta\" in it, or a zip of it."
		"locked": return "This is an encrypted copy of the game (.wux, .wud or .app files). It needs an extracted dump: a folder or zip with \"content\", \"code\" and \"meta\" in it."
		"switch": return "These files are from the Switch version. Only the Wii U version can be used."
		"broken": return "The files could not be read. The zip or the folder may be damaged or incomplete."
		"space": return "The files could not be saved. Please check that there is about 100 MB of free disk space."
		"cancelled": return "Stopped. Choose the same files again to go on."
	return ""


static func _some(names: PackedStringArray) -> String:
	if names.size() <= 6: return ", ".join(names)
	return "%s and %d more" % [", ".join(names.slice(0, 5)), names.size() - 5]


## Character or object -> the archives it needs, all of them.
static func needs() -> Dictionary: return _table().get("NEEDS", {})


static func _table() -> Dictionary:
	if not ResourceLoader.exists(LIBRARY): return {}
	return (load(LIBRARY) as GDScript).get_script_constant_map().Table.get_script_constant_map()


# ---------------------------------------------------------------- folders

## Quick: does this zip or folder look like the game?
static func is_ours(path: String) -> bool:
	return _source(path.replace("\\", "/").trim_suffix("/")).key == ""


## The folder that holds content/: the chosen one, one above it, or one somewhere inside it. "" when there is none.
static func find(path: String) -> String:
	path = path.replace("\\", "/").trim_suffix("/")
	var up := path
	for i in 5:
		if up == "": break
		if DirAccess.dir_exists_absolute(up.path_join(ACTORS)): return up
		if up.get_base_dir() == up: break
		up = up.get_base_dir()
	var next := [path]
	var seen := 0
	for depth in 4:                       # one level after the other, so the nearest one wins
		var below := []
		for d: String in next:
			for n in DirAccess.get_directories_at(d):
				seen += 1
				if seen > SEARCH: return ""
				if n.begins_with(".") or n.begins_with("$"): continue
				if DirAccess.dir_exists_absolute(d.path_join(n).path_join(ACTORS)): return d.path_join(n)
				below.append(d.path_join(n))
		next = below
	return ""


## The folder in use, "" when none was chosen or it is gone.
static func root() -> String:
	if not FileAccess.file_exists(NOTE): return ""
	var r := FileAccess.get_file_as_string(NOTE).strip_edges()
	return r if DirAccess.dir_exists_absolute(r.path_join(ACTORS)) else ""


## Uses a folder where it is, without a copy. A zip is unpacked first: that is start(), ask busy().
static func use(path: String) -> bool:
	if path.get_extension().to_lower() == "zip":
		start(path)
		return true
	return _note(path)


static func _note(folder: String) -> bool:
	var f := FileAccess.open(NOTE, FileAccess.WRITE)
	return f != null and f.store_string(folder)


static func forget() -> void:
	if FileAccess.file_exists(NOTE): DirAccess.remove_absolute(NOTE)
	_clear(COPY)
	_clear(PART)


## Looks at a zip or folder without copying or changing anything: {key, text, ready, all, missing, files, root}.
## root is the folder that holds content/, or the zip. A zip is judged by its names, only start() reads the files.
static func check(path: String) -> Dictionary:
	var from := _source(path.replace("\\", "/").trim_suffix("/"))
	var out := _answer(from.key)
	if from.key == "":
		var good := {}
		for f: String in from.files:
			if from.zip == "":
				var h := FileAccess.open(f, FileAccess.READ)
				if h == null or _kind(h.get_buffer(32) if h.get_length() >= 32 else h.get_buffer(4) + PackedByteArray(range(28))) != "": continue
			good[f.get_file().get_basename().to_lower()] = true
		out = _answer("locked", from.root) if good.is_empty() else _count(good, from.root)
	out.text = words(out)
	return out
