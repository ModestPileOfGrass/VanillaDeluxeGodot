extends SceneTree
## Build time only: loads every script, scene and shader once, so that an error in any of them stops the build and not
## the player. The import alone does not look inside scripts.

func _initialize() -> void:
	var count := 0
	var list := ["res://"]
	while not list.is_empty():
		var folder: String = list.pop_back()
		for name in DirAccess.get_directories_at(folder):
			if not name.begins_with("."):
				list.append(folder.path_join(name))
		for name in DirAccess.get_files_at(folder):
			var file := folder.path_join(name)
			if file.get_extension() in ["gd", "tscn", "gdshader", "glsl", "ttf"] and file != get_script().resource_path:
				count += 1
				var res := load(file)
				if res == null or res is GDScript and not res.can_instantiate() and not res.is_abstract():
					printerr("ERROR: %s cannot be loaded" % file)
	print("loaded %d files" % count)
	quit()
