extends SceneTree
## Build time only: writes the licences of the engine and of everything inside it to the file named after "--".

func _init() -> void:
	var f := FileAccess.open(OS.get_cmdline_user_args()[0], FileAccess.WRITE)
	f.store_line("This game uses the Godot Engine, https://godotengine.org\n\n" + Engine.get_license_text())
	f.store_line("\nThe engine contains these parts:\n")
	for part: Dictionary in Engine.get_copyright_info():
		f.store_line(part.name)
		for piece: Dictionary in part.parts:
			for line: String in piece.copyright:
				f.store_line("    (c) " + line)
			f.store_line("    License: " + piece.license)
	var texts := Engine.get_license_info()
	for name: String in texts:
		f.store_line("\n\n======== %s ========\n\n%s" % [name, texts[name]])
	f.close()
	quit()
