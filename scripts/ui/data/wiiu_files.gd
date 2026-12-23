class_name WiiUFiles
## The player's own New Super Mario Bros. U files (a folder with content/ in it). scripts/core/hd/wii reads them for the
## Deluxe graphics. This class finds the folder, looks at what is in it, and remembers it. Nothing is copied.

const NOTE := "user://wiiu_dir.txt"
const ACTORS := "content/Common/actor"
const LIBRARY := "res://scripts/core/hd/wii/library.gd"


## The folder that holds content/: the chosen one, one above it, or one inside it. "" when there is none.
static func find(path: String) -> String:
	var up := path.replace("\\", "/").trim_suffix("/")
	for i in 4:
		if DirAccess.dir_exists_absolute(up.path_join(ACTORS)):
			return up
		up = up.get_base_dir()
	for d in DirAccess.get_directories_at(path):
		if DirAccess.dir_exists_absolute(path.path_join(d).path_join(ACTORS)):
			return path.path_join(d)
	return ""


static func root() -> String:
	if not FileAccess.file_exists(NOTE):
		return ""
	var r := FileAccess.get_file_as_string(NOTE).strip_edges()
	return r if DirAccess.dir_exists_absolute(r.path_join(ACTORS)) else ""


static func use(folder: String) -> bool:
	var f := FileAccess.open(NOTE, FileAccess.WRITE)
	if f == null:
		return false
	f.store_string(folder)
	return true


static func forget() -> void:
	DirAccess.remove_absolute(NOTE)


## Looks at a folder: {root, files (how many), ready (of the models the game can use, how many are there), all, key}.
## key: "" fine, "none" not this game's folder, "locked" still encrypted or damaged, "some" parts are missing.
static func check(path: String) -> Dictionary:
	var r := find(path)
	var out := {"root": r, "files": 0, "ready": 0, "all": 0, "key": "none"}
	if r == "":
		for f in DirAccess.get_files_at(path):
			if f.get_extension().to_lower() in ["app", "h3", "tmd", "tik", "wud", "wux", "wua", "rpx"]:
				out.key = "locked"
		return out
	var folder := r.path_join(ACTORS)
	var good := {}
	for f in DirAccess.get_files_at(folder):
		var h := FileAccess.open(folder.path_join(f), FileAccess.READ)
		if h and h.get_buffer(4).get_string_from_ascii() in ["Yaz0", "SARC", "FRES"]:
			good[f.get_slice(".", 0).to_lower()] = true
	out.files = good.size()
	if good.is_empty():
		out.key = "locked"
		return out
	var list := wanted()
	out.all = list.size()
	out.ready = list.filter(func(names: Array) -> bool: return names.any(func(n: String) -> bool: return good.has(n))).size()
	out.key = "" if out.ready == out.all else "some"
	return out


## For every character or object of the character table the archives that may hold it. One of them is enough.
static func wanted() -> Array:
	var out := []
	if ResourceLoader.exists(LIBRARY):
		var table: Dictionary = (load(LIBRARY) as GDScript).get_script_constant_map().Table.get_script_constant_map()
		for name in ["MODELS", "SPRITES"]:
			for e in table.get(name, {}).values():
				if e is Dictionary and not e.has("none") and not e.has("part_of") and (e.has("pack") or e.has("find")):
					var names := []
					for n in (e.get("pack", []) if e.has("pack") else e.find):
						names.append(str(n).to_lower())
					out.append(names)
	return out
