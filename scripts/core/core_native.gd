class_name CoreNative
## Finds and loads the native extension (core/build). Everything else asks this class, so the project also opens without a
## built core: then available() is false and why() says what is missing.
##
## The original game runs in a small program of its own, nsmb_core.exe, because its code needs 32-bit pointers. The
## extension in the 64-bit engine starts it, talks to it through shared memory and ends it. See core/ext/link.h.
##
## VD_CORE_EXE can name another core program, for example the test picture (core/build/fake_core.exe). The older name
## VD_CORE_DLL still works.

const EXTENSION := "user://core/nsmb_core.gdextension"
## Written by _load() with the full path of the DLL. As a file of the project the editor would load it by itself and show
## errors wherever the DLL is missing, and exports would leave it out because core/ has a .gdignore.
const EXTENSION_TEXT := """[configuration]
entry_symbol = "nsmb_core_init"
compatibility_minimum = "4.8"
[libraries]
windows.x86_64 = "%s"
"""
const LIBRARY := "nsmb_core.windows.x86_64.dll"
const GAME := "nsmb_core.exe"
const LOG := "user://core/core.log"

static var _tried := false
static var _why := ""


static func available() -> bool:
	if not _tried:
		_tried = true
		_why = _load()
	return _why == ""


## Empty when everything is there.
static func why() -> String:
	available()
	return _why


## The core program that VD_CORE_EXE asks for, "" = the real game.
static func test_core() -> String:
	var program := OS.get_environment("VD_CORE_EXE")
	return program if program != "" else OS.get_environment("VD_CORE_DLL")


## A new NsmbCore that knows its game program, or null. There is only one game in the program at a time.
static func new_core(program := "") -> RefCounted:
	if not available():
		return null
	if program == "":
		program = test_core()
	if program == "":
		program = file_path(GAME)
	if not FileAccess.file_exists(program):
		_why = "%s is missing. Build it with core/build.py core.lib and core/ext/build.py." % program.get_file()
		return null
	var core: RefCounted = ClassDB.instantiate(&"NsmbCore")
	return core if core.open_core(ProjectSettings.globalize_path(program), ProjectSettings.globalize_path(LOG)) else null


## The GameCube adapter service, or null.
static func new_adapter() -> RefCounted:
	return ClassDB.instantiate(&"NsmbAdapter") if available() else null


## In the project the files are in core/build, in an exported game they are beside the program (build.py --copy-to).
static func file_path(file: String) -> String:
	if OS.has_feature("template"):
		return OS.get_executable_path().get_base_dir().path_join(file)
	return "res://core/build/".path_join(file)


static func _load() -> String:
	if ClassDB.class_exists(&"NsmbCore"):
		return ""
	if not (OS.has_feature("windows") and OS.has_feature("x86_64")):
		return "The original game code needs the 64-bit Windows version of the engine for now."
	if not FileAccess.file_exists(file_path(LIBRARY)):
		return "%s is missing. Build it with core/ext/build.py." % LIBRARY
	DirAccess.make_dir_recursive_absolute(EXTENSION.get_base_dir())
	var f := FileAccess.open(EXTENSION, FileAccess.WRITE)
	if f == null:
		return "The folder for the player's files cannot be written."
	f.store_string(EXTENSION_TEXT % ProjectSettings.globalize_path(file_path(LIBRARY)))
	f.close()
	var status := GDExtensionManager.load_extension(EXTENSION)
	if status != GDExtensionManager.LOAD_STATUS_OK and status != GDExtensionManager.LOAD_STATUS_ALREADY_LOADED:
		return "The native extension could not be loaded (status %d)." % status
	return "" if ClassDB.class_exists(&"NsmbCore") else "The native extension has no NsmbCore class."
