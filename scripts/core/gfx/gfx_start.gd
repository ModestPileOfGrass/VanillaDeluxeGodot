class_name GfxStart
extends RefCounted
## Chooses how the engine draws. It has two ways to draw with Vulkan: "forward_plus" is made for graphics cards, and ambient
## occlusion, ray tracing and DLSS need it. "mobile" is made for small graphics: Deluxe in Low looks the same with it, needs
## a third less time for a picture and about half of the work to prepare the shaders.
##
## The engine reads this only when it starts, from the file below (project.godot, application/config/project_settings_override).
## So on built-in graphics the file is written once and counts from the next normal start. The program never starts again by
## itself: in the first session it offers it.
##
##   GfxStart.settle()          once, when the program starts
##   GfxStart.would_help()      the next start will draw faster: offer it
##   GfxStart.again(tree)       the player wants it now

const FILE := "user://graphics.cfg"
const SMALL := "mobile"
const FULL := "forward_plus"

static var test_card := -1               # tests: another PC's kind of graphics (RenderingDevice.DeviceType)
static var _changed := false


static func card() -> int:
	return test_card if test_card >= 0 else RenderingServer.get_video_adapter_type()


## Graphics that sit in the processor and share the PC's memory.
static func is_small(kind := card()) -> bool:
	return kind in [RenderingDevice.DEVICE_TYPE_INTEGRATED_GPU, RenderingDevice.DEVICE_TYPE_VIRTUAL_GPU]


static func settle() -> void:
	_changed = false
	var now := RenderingServer.get_current_rendering_method()
	if DisplayServer.get_name() == "headless" or now not in [SMALL, FULL]:
		return
	var wanted := SMALL if is_small() else FULL
	if wanted == now:
		return
	if wanted == FULL:                   # the project's own way: another graphics card is in the PC now
		_changed = FileAccess.file_exists(FILE) and DirAccess.remove_absolute(FILE) == OK
		return
	if FileAccess.file_exists(FILE):     # it is there and did not count: chosen by hand at the start, or not possible here
		return
	var f := FileAccess.open(FILE, FileAccess.WRITE)
	_changed = f != null and f.store_string("[rendering]\n\nrenderer/rendering_method=\"%s\"\n" % wanted)


static func would_help() -> bool:
	return _changed


static func again(tree: SceneTree) -> void:
	OS.set_restart_on_exit(true, OS.get_cmdline_args())
	tree.root.propagate_notification(Node.NOTIFICATION_WM_CLOSE_REQUEST)
	tree.quit()
