class_name GfxNative
## Finds and loads the extension for graphics card features (core/ext/nv, built by core/ext/nv/build.py).
## Without it everything still works; the options then say what is missing.

const EXTENSION := "user://core/nsmb_gfx.gdextension"
const EXTENSION_TEXT := """[configuration]
entry_symbol = "%s"
compatibility_minimum = "4.8"
[libraries]
windows.x86_64 = "%s"
"""
const LIBRARY := "nsmb_gfx.windows.x86_64.dll"

static var _tried := false
static var _why := ""


static func available() -> bool:
	if not _tried:
		_tried = true
		_why = _load()
	return _why == ""


static func why() -> String:
	available()
	return _why


## The second library, with NVIDIA's start-up code. False when it was not built or NVIDIA's files are missing.
static func load_ngx() -> bool:
	if ClassDB.class_exists(&"NsmbNgx"): return true
	if not available() or nvidia_folder() == "": return false
	return _load_file("nsmb_ngx.windows.x86_64.dll", "user://core/nsmb_ngx.gdextension", "nsmb_ngx_init") == "" and ClassDB.class_exists(&"NsmbNgx")


## Where NVIDIA's own libraries are: beside the program, or where fetch.py puts them. "" = nowhere.
static func nvidia_folder() -> String:
	for folder: String in [OS.get_executable_path().get_base_dir(), ProjectSettings.globalize_path("res://core/build/third_party/streamline/bin")]:
		if FileAccess.file_exists(folder.path_join("nvngx_dlss.dll")): return folder
	return ""


static func file_path(file: String) -> String:
	if OS.has_feature("template"):
		return OS.get_executable_path().get_base_dir().path_join(file)
	return "res://core/build/".path_join(file)


static func is_vulkan() -> bool:
	return RenderingServer.get_current_rendering_driver_name() == "vulkan"


## The driver's device: ID3D12Device or VkDevice, 0 with another renderer.
static func device() -> int:
	var rd := RenderingServer.get_rendering_device()
	if rd == null or not RenderingServer.get_current_rendering_driver_name() in ["d3d12", "vulkan"]:
		return 0
	return rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_LOGICAL_DEVICE, RID(), 0)


static func queue() -> int:
	var rd := RenderingServer.get_rendering_device()
	return rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_COMMAND_QUEUE, RID(), 0) if rd and device() != 0 else 0


static func _load() -> String:
	if ClassDB.class_exists(&"NsmbLowDelay"):
		return ""
	if not (OS.has_feature("windows") and OS.has_feature("x86_64")):
		return "Only in the 64-bit Windows version."
	var why_not := _load_file(LIBRARY, EXTENSION, "nsmb_gfx_init")
	if why_not != "": return why_not
	return "" if ClassDB.class_exists(&"NsmbLowDelay") else "The graphics extension has no NsmbLowDelay class."


static func _load_file(library: String, extension: String, entry: String) -> String:
	var file := ProjectSettings.globalize_path(file_path(library))
	if not FileAccess.file_exists(file):
		return "%s is missing." % library
	DirAccess.make_dir_recursive_absolute(extension.get_base_dir())
	var f := FileAccess.open(extension, FileAccess.WRITE)
	if f == null:
		return "The folder for the player's files cannot be written."
	f.store_string(EXTENSION_TEXT % [entry, file])
	f.close()
	var status := GDExtensionManager.load_extension(extension)
	if status != GDExtensionManager.LOAD_STATUS_OK and status != GDExtensionManager.LOAD_STATUS_ALREADY_LOADED:
		return "%s could not be loaded (status %d)." % [library, status]
	return ""
