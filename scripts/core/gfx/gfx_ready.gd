class_name GfxReady
extends SubViewport
## DLSS and ray tracing need the movement of every point. The engine makes other versions of all its shaders for that, and
## the first time it would stop the picture until they are done, for many seconds. This tiny picture of nothing asks for
## them first: they are made on other threads while the game goes on, then the option is switched on.
##
##     if GfxReady.ask(self, rays): ...      # any node in the tree. false = not yet, ask again in the next picture
##     GfxReady.waiting()                    # true while it works

const PATIENCE := 40000         # milliseconds. Then it is switched on all the same

static var _done := {}          # kind -> true, for the whole program
static var _now: GfxReady

var _kind := ""
var _marks := -1
var _frames := 0
var _since := 0


class Wish extends CompositorEffect:
	func _init(rays: bool) -> void:
		effect_callback_type = EFFECT_CALLBACK_TYPE_POST_TRANSPARENT
		needs_motion_vectors = true
		needs_normal_roughness = rays


static func ask(host: Node, rays: bool) -> bool:
	var kind := "rays" if rays else "move"
	if _done.has(kind) or DisplayServer.get_name() == "headless":
		return true
	if _now == null or not is_instance_valid(_now):
		_now = GfxReady.new()
		_now._kind = kind
		_now._begin(host, rays)
	return false


static func waiting() -> bool: return _now != null and is_instance_valid(_now)


func _begin(host: Node, rays: bool) -> void:
	_since = Time.get_ticks_msec()
	process_mode = Node.PROCESS_MODE_ALWAYS
	size = Vector2i(64, 64)
	msaa_3d = Viewport.MSAA_DISABLED
	world_3d = host.get_viewport().find_world_3d()
	render_target_update_mode = SubViewport.UPDATE_ALWAYS
	var camera := Camera3D.new()
	camera.position = Vector3(0, 0, 300000)            # behind everything, looking away
	camera.rotation.y = PI
	camera.compositor = Compositor.new()
	camera.compositor.compositor_effects = [Wish.new(rays)] as Array[CompositorEffect]
	add_child(camera)
	host.get_tree().root.add_child(self)
	camera.make_current()


func _process(_delta: float) -> void:
	_frames += 1
	if _frames == 4:
		render_target_update_mode = SubViewport.UPDATE_DISABLED
		# runs when everything that was asked for before it has been taken by a thread
		_marks = WorkerThreadPool.add_group_task(func(_i: int) -> void: pass, OS.get_processor_count() * 2, -1, false)
	if _marks < 0 or not WorkerThreadPool.is_group_task_completed(_marks) and Time.get_ticks_msec() - _since < PATIENCE:
		return
	if WorkerThreadPool.is_group_task_completed(_marks): WorkerThreadPool.wait_for_group_task_completion(_marks)
	_done[_kind] = true
	if _kind == "rays": _done["move"] = true
	_now = null
	print("shaders for %s are ready after %d ms" % [_kind, Time.get_ticks_msec() - _since])
	queue_free()
