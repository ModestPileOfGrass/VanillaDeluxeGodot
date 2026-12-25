class_name GfxUpscale
extends CompositorEffect
## NVIDIA DLSS (Super Resolution and DLAA) for a 3D viewport, inside the engine's own frame: no frame of delay.
##
##     var up := GfxUpscale.new()
##     var why := GfxUpscale.why_not()          # "" = this PC can do it
##     up.use(viewport, camera, GfxUpscale.Quality.DLAA)
##     up.stop()                                # gives everything back
##
## How: the viewport runs in the engine's FSR 2 mode, which gives us a small picture, the camera's tiny shifts, the movement
## of everything, and a full size picture that the tone curve reads. One frame later the engine's picture buffers are set
## to an upscaler that only exists on Apple systems, so on Windows nothing writes that full size picture any more, and this
## effect lets DLSS write it. (The idea of using that slot: github.com/M-Rocchinotti/godot-latency-upscaling, MIT.)
## The tone curve, the glow and the screen passes of the scene work on the result as always.

enum Quality { ULTRA_PERFORMANCE, PERFORMANCE, BALANCED, QUALITY, DLAA }
const NAMES: Array[String] = ["Ultra Performance", "Performance", "Balanced", "Quality", "DLAA"]
const SUPER_RESOLUTION := 0
const NEURAL_RENDERING := 2
const FRAME_BYTES := 160
const PLACE := &"nsmb_upscale"
const JUMP := 64.0                    # DS pixels between two pictures: more than that is a cut, not a movement
const TRIES := 12                     # pictures without DLSS until it is given up

var quality := Quality.DLAA
var preset := 0                       # 0 = NVIDIA's choice for the mode
var neural := 0                       # neural rendering after DLSS: 0 off, 1..3 = NVIDIA's style A, B, C
var active := 0                       # pictures made by DLSS so far
var state := ""                       # why the last one was not
var failed := ""                      # it was tried and does not work here: the reason. Then the normal picture is back

var _viewport: Viewport
var _camera: Camera3D
var _kept := {}
var own_colour := 1.0                 # share of the game's own colours in the neural picture
var _mix: RID
var _mix_pipe: RID
var _slot: GfxSlot
var _neural_slot: GfxSlot
var _rd: RenderingDevice
var _shader: RID
var _pipe: RID
var _sampler: RID
var _reset := true
var _last_view := Transform3D()
var _last_flat := Projection()        # the camera's projection without the tiny shift
var _wrong := 0                       # pictures in a row that DLSS did not make

static var trouble := ""                # for the options: what went wrong when DLSS was last tried
static var _preparing := false
static var _ngx: RefCounted
static var test_shift := Vector2.ONE    # tests only: other signs must look worse
static var test_why := ""               # tests only: another PC's answer
static var test_motion := Vector2.ONE


func _init() -> void:
	effect_callback_type = EFFECT_CALLBACK_TYPE_POST_TRANSPARENT
	needs_motion_vectors = true
	access_resolved_color = true
	access_resolved_depth = true
	enabled = false


## NVIDIA's start-up object, or null when it was not built.
static func ngx() -> RefCounted:
	if _ngx == null and GfxNative.load_ngx():
		_ngx = ClassDB.instantiate(&"NsmbNgx")
		_ngx.set_folders(GfxNative.nvidia_folder(), ProjectSettings.globalize_path("user://core"))
		# A static variable lives longer than the library: it must be empty before the program unloads that.
		var tree := Engine.get_main_loop() as SceneTree
		if tree: tree.root.tree_exiting.connect(func() -> void:
			if _ngx: _ngx.shutdown()
			_ngx = null)
	return _ngx


## NVIDIA's software needs up to some seconds for its start. Called behind the title, so that the options open at once later.
static func begin_early() -> void:
	if RenderingServer.get_current_rendering_method() == "forward_plus" and GfxNative.is_vulkan() and ngx(): ngx().begin()


static func is_preparing() -> bool: return _preparing and not ngx().dlss_prepare(0, 0, 0, 0, 0, 0)
## NVIDIA's software is on its way (it is begun here if nobody did). Asking why_not() now would stop the picture.
static func is_starting() -> bool:
	if ngx() == null: return false
	ngx().begin()
	return ngx().is_starting()


## true when DLSS can start now without stopping the picture. false: its network is being built on a thread, ask again.
static func is_prepared(viewport: Viewport, q: Quality) -> bool:
	if why_not() != "": return true
	if _preparing: return ngx().dlss_prepare(0, 0, 0, 0, 0, 0)
	_preparing = true
	var target := Vector2i(viewport.get_visible_rect().size) if not viewport is Window else (viewport as Window).size
	var small := render_size(target, q)
	return ngx().dlss_prepare(small.x, small.y, target.x, target.y, q, 0)


## "" when this PC can use DLSS, else the reason in plain English.
static func why_not() -> String:
	if test_why != "": return test_why
	if RenderingServer.get_current_rendering_method() != "forward_plus": return "Needs the Forward+ renderer."
	if not GfxNative.is_vulkan(): return "Needs the Vulkan renderer."
	if ngx() == null: return "This build has no NVIDIA features."
	return ngx().why_not(SUPER_RESOLUTION)


## "" when neural rendering can run: a GeForce RTX 50, and the player's own nvngx_dlssnr.dll beside the program.
static func neural_why_not() -> String:
	var why := why_not()
	if why != "": return why
	if not [GfxNative.nvidia_folder(), ProjectSettings.globalize_path("user://core")].any(func(f: String) -> bool: return FileAccess.file_exists(f.path_join("nvngx_dlssnr.dll"))):
		return "NVIDIA's file nvngx_dlssnr.dll is not there."
	return ngx().why_not(NEURAL_RENDERING)


## Something the player can change. Everything else is not mentioned in the options at all.
static func worth_telling(why: String) -> bool:
	return why.contains("driver") or why.contains("memory")


## "" or why neural rendering is on but does nothing.
static func neural_trouble() -> String:
	if CoreOptions.neural() == 0 or ngx() == null: return ""
	var why: String = ngx().neural_state()
	return "" if why in ["", "It has not run yet."] else why + " The picture stays without it."


## Size of the small picture for a full size one.
static func render_size(target: Vector2i, q: Quality) -> Vector2i:
	if q == Quality.DLAA: return target
	var r: Dictionary = ngx().render_size(SUPER_RESOLUTION, q, target.x, target.y) if ngx() else {}
	return Vector2i(r.w, r.h) if r.get("ok", false) else target


func use(viewport: Viewport, camera: Camera3D, q: Quality) -> bool:
	if why_not() != "": return false
	if _viewport != viewport or _camera != camera: stop()
	quality = q
	if _kept.is_empty():
		_viewport = viewport
		_camera = camera
		_kept = {mode = viewport.scaling_3d_mode, scale = viewport.scaling_3d_scale, msaa = viewport.msaa_3d, taa = viewport.use_taa, compositor = camera.compositor}
		var c := Compositor.new()
		c.compositor_effects = (camera.compositor.compositor_effects if camera.compositor else [] as Array[CompositorEffect]) + [self]
		camera.compositor = c
	viewport.msaa_3d = Viewport.MSAA_DISABLED   # DLSS smooths the edges
	GfxShaders.prepare_for(Viewport.MSAA_DISABLED)
	viewport.use_taa = false
	viewport.scaling_3d_mode = Viewport.SCALING_3D_MODE_FSR2
	fit()
	enabled = true
	trouble = ""
	_reset = true
	_wrong = 0
	return true


## After a change of the window's size.
func fit() -> void:
	if _viewport == null: return
	var target := Vector2i(_viewport.get_visible_rect().size) if not _viewport is Window else (_viewport as Window).size
	var small := render_size(target, quality)
	_viewport.scaling_3d_scale = clampf(float(small.x) / maxi(target.x, 1) + 0.0001, 0.25, 1.0) if small != target else 1.0


func is_for(camera: Camera3D) -> bool: return _camera == camera


## Another place or a cut: nothing of the last pictures may shine through.
func reset() -> void: _reset = true


## The scene chose another edge smoothing: remember it for later, DLSS does it now.
func keep_msaa(value: Viewport.MSAA) -> void:
	_kept.msaa = value
	_viewport.msaa_3d = Viewport.MSAA_DISABLED
	GfxShaders.prepare_for(Viewport.MSAA_DISABLED)


func keep_scale(value: float) -> void: _kept.scale = value


func stop() -> void:
	enabled = false
	if _kept.is_empty(): return
	if is_instance_valid(_viewport):
		_viewport.scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR   # a detour, so the engine really sets up its buffers again
		_viewport.scaling_3d_scale = _kept.scale
		_viewport.scaling_3d_mode = _kept.mode
		_viewport.msaa_3d = _kept.msaa
		GfxShaders.prepare_for(_kept.msaa)
		_viewport.use_taa = _kept.taa
	if is_instance_valid(_camera) and _camera.compositor:
		var left: Array[CompositorEffect] = _camera.compositor.compositor_effects.filter(func(e: CompositorEffect) -> bool: return e != self)
		var c := Compositor.new()
		c.compositor_effects = left
		_camera.compositor = c if left.size() > 0 else null
	_kept = {}
	_viewport = null
	_camera = null


func _notification(what: int) -> void:
	if what == NOTIFICATION_PREDELETE and _rd:
		for r: RID in [_shader, _sampler, _mix]: if r.is_valid(): _rd.free_rid(r)
		if _slot: _slot.free_all()
		if _neural_slot: _neural_slot.free_all()


# ---------------------------------------------------------------- on the render thread
func _render_callback(_type: int, data: RenderData) -> void:
	var b := data.get_render_scene_buffers() as RenderSceneBuffersRD
	var scene := data.get_render_scene_data() as RenderSceneDataRD
	if b == null or scene == null: return
	if b.get_scaling_3d_mode() == RenderingServer.VIEWPORT_SCALING_3D_MODE_FSR2:
		# The engine has just set up its buffers and runs FSR 2 once more. From the next picture on the slot is ours.
		RenderingServer.call_on_render_thread(_take_slot.bind(b, _viewport.get_viewport_rid() if _viewport else RID()))
		state = "starting"
		return
	if b.get_scaling_3d_mode() != RenderingServer.VIEWPORT_SCALING_3D_MODE_METALFX_TEMPORAL or not b.has_texture(&"render_buffers", &"color_upscaled"): return
	_run(b, scene)


var _next: RenderSceneBuffersRD

func _take_slot(b: RenderSceneBuffersRD, _rid: RID) -> void:
	_next = b
	if not RenderingServer.frame_post_draw.is_connected(_configure): RenderingServer.frame_post_draw.connect(_configure, CONNECT_ONE_SHOT)


func _configure() -> void:
	var b := _next
	_next = null
	if b == null or not enabled: return
	var c := RenderSceneBuffersConfiguration.new()
	c.render_target = b.get_render_target()
	c.internal_size = b.get_internal_size()
	c.target_size = b.get_target_size()
	c.view_count = b.get_view_count()
	c.scaling_3d_mode = RenderingServer.VIEWPORT_SCALING_3D_MODE_METALFX_TEMPORAL
	c.msaa_3d = RenderingServer.VIEWPORT_MSAA_DISABLED
	c.screen_space_aa = b.get_screen_space_aa()
	c.fsr_sharpness = b.get_fsr_sharpness()
	c.texture_mipmap_bias = log(minf(float(c.internal_size.x) / maxi(c.target_size.x, 1), 1.0)) / log(2.0) + _viewport.texture_mipmap_bias
	c.anisotropic_filtering_level = _viewport.anisotropic_filtering_level as RenderingServer.ViewportAnisotropicFiltering
	b.configure(c)
	# The full size picture. The tone curve reads it as soon as it exists.
	b.create_texture(&"render_buffers", &"color_upscaled", RenderingDevice.DATA_FORMAT_R16G16B16A16_SFLOAT, RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT
		| RenderingDevice.TEXTURE_USAGE_STORAGE_BIT | RenderingDevice.TEXTURE_USAGE_COLOR_ATTACHMENT_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_TO_BIT
		| RenderingDevice.TEXTURE_USAGE_CAN_COPY_FROM_BIT, RenderingDevice.TEXTURE_SAMPLES_1, b.get_target_size(), 1, 1, true, false)
	_reset = true


func _run(b: RenderSceneBuffersRD, scene: RenderSceneDataRD) -> void:
	if _rd == null:
		_rd = RenderingServer.get_rendering_device()
		_slot = GfxSlot.new(GfxSlot.DLSS)
		_shader = _rd.shader_create_from_spirv((load("res://scripts/core/gfx/shaders/upscale_prepare.glsl") as RDShaderFile).get_spirv())
		_pipe = _rd.compute_pipeline_create(_shader)
		_sampler = _rd.sampler_create(RDSamplerState.new())
	var size := b.get_internal_size()
	var target := b.get_target_size()
	var use := RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_STORAGE_BIT
	var depth := b.create_texture(PLACE, &"depth", RenderingDevice.DATA_FORMAT_R32_SFLOAT, use, RenderingDevice.TEXTURE_SAMPLES_1, size, 1, 1, true, false)
	var motion := b.create_texture(PLACE, &"motion", RenderingDevice.DATA_FORMAT_R16G16_SFLOAT, use, RenderingDevice.TEXTURE_SAMPLES_1, size, 1, 1, true, false)
	# The projection holds the shift of this picture. Without it: the camera's own.
	var shifted := scene.get_cam_projection()
	var flat := shifted
	var shift := Vector2(shifted.z.x, shifted.z.y)   # in clip units times -w
	flat.z.x = 0.0
	flat.z.y = 0.0
	var view := scene.get_cam_transform()
	if Vector2(view.origin.x, view.origin.y).distance_to(Vector2(_last_view.origin.x, _last_view.origin.y)) > JUMP: _reset = true
	if _reset or _last_flat == Projection():
		_last_view = view
		_last_flat = flat
	var back := _last_flat * Projection(_last_view.affine_inverse() * view) * flat.inverse()
	var pc := PackedFloat32Array([back.x.x, back.x.y, back.x.z, back.x.w, back.y.x, back.y.y, back.y.z, back.y.w, back.z.x, back.z.y, back.z.z, back.z.w,
		back.w.x, back.w.y, back.w.z, back.w.w, size.x, size.y, 0, 0]).to_byte_array()
	var set0 := UniformSetCacheRD.get_cache(_shader, 0, [_sampled(0, b.get_depth_texture()), _sampled(1, b.get_velocity_texture()), _image(2, depth), _image(3, motion)])
	var c := _rd.compute_list_begin()
	_rd.compute_list_bind_compute_pipeline(c, _pipe)
	_rd.compute_list_bind_uniform_set(c, set0, 0)
	_rd.compute_list_set_push_constant(c, pc, pc.size())
	_rd.compute_list_dispatch(c, ceili(size.x / 8.0), ceili(size.y / 8.0), 1)
	_rd.compute_list_end()

	var color := b.get_color_texture()
	var out := b.get_texture(&"render_buffers", &"color_upscaled")
	var v := PackedByteArray(); v.resize(FRAME_BYTES)
	var at := 0
	for t: Array in [[color, size], [depth, size], [motion, size], [out, target]]:
		v.encode_u64(at, _rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_TEXTURE, t[0], 0))
		v.encode_u64(at + 8, _rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_TEXTURE_VIEW, t[0], 0))
		v.encode_u32(at + 16, _rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_TEXTURE_DATA_FORMAT, t[0], 0))
		v.encode_u32(at + 20, t[1].x)
		v.encode_u32(at + 24, t[1].y)
		at += 32
	# shift in render pixels: clip units * size / 2, x to the right, y down
	v.encode_float(128, -shift.x * size.x * 0.5 * test_shift.x)
	v.encode_float(132, -shift.y * size.y * 0.5 * test_shift.y)
	v.encode_float(136, size.x * test_motion.x)
	v.encode_float(140, size.y * test_motion.y)
	v.encode_float(144, 1000.0 * _camera.get_process_delta_time() if is_instance_valid(_camera) else 16.0)
	v.encode_s32(148, 1 if _reset else 0)
	v.encode_s32(152, quality)
	v.encode_s32(156, preset)
	_slot.run([color, depth, motion], out, ngx().dlss_values(v))
	if neural > 0: _run_neural(b, v, depth, motion, out, target)
	_reset = false
	_last_view = view
	_last_flat = flat
	# The number belongs to the picture before: the card's work is written down when this one is handed over.
	var runs: int = ngx().dlss_runs()
	state = ngx().dlss_state()
	_wrong = 0 if runs != active else _wrong + 1
	active = runs
	if _wrong > TRIES: _give_up.call_deferred(state)


## Better the normal picture than a black one.
func _give_up(why: String) -> void:
	if not enabled: return
	failed = why if why != "" else "DLSS did not run."
	trouble = failed + " The normal picture is shown."
	push_warning("DLSS was switched off: " + failed)
	stop()


## Off means off: then nothing of this is called and the picture is DLSS's, bit for bit.
func _run_neural(b: RenderSceneBuffersRD, v: PackedByteArray, depth: RID, motion: RID, out: RID, target: Vector2i) -> void:
	if _neural_slot == null: _neural_slot = GfxSlot.new(GfxSlot.NEURAL)
	var use := RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_STORAGE_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_FROM_BIT
	var fresh := b.create_texture(PLACE, &"neural", RenderingDevice.DATA_FORMAT_R16G16B16A16_SFLOAT, use, RenderingDevice.TEXTURE_SAMPLES_1, target, 1, 1, true, false)
	var n := v.duplicate()
	for i in 32: n[i] = v[96 + i]      # reads what DLSS made
	n.encode_u64(96, _rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_TEXTURE, fresh, 0))
	n.encode_u64(104, _rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_TEXTURE_VIEW, fresh, 0))
	n.encode_s32(156, neural - 1)
	var before: int = ngx().neural_runs()
	_neural_slot.run([out, depth, motion], fresh, ngx().neural_values(n))
	# The first picture may fail: only show the result when the last run worked
	if before > 0 and ngx().neural_state() == "":
		if not _mix.is_valid():
			_mix = _rd.shader_create_from_spirv((load("res://scripts/core/gfx/shaders/neural_mix.glsl") as RDShaderFile).get_spirv())
			_mix_pipe = _rd.compute_pipeline_create(_mix)
		var pc := PackedFloat32Array([target.x, target.y, own_colour, 0.0]).to_byte_array()
		var c := _rd.compute_list_begin()
		_rd.compute_list_bind_compute_pipeline(c, _mix_pipe)
		_rd.compute_list_bind_uniform_set(c, UniformSetCacheRD.get_cache(_mix, 0, [_sampled(0, fresh), _image(1, out)]), 0)
		_rd.compute_list_set_push_constant(c, pc, pc.size())
		_rd.compute_list_dispatch(c, ceili(target.x / 8.0), ceili(target.y / 8.0), 1)
		_rd.compute_list_end()


func _sampled(binding: int, texture: RID) -> RDUniform:
	var u := RDUniform.new()
	u.binding = binding
	u.uniform_type = RenderingDevice.UNIFORM_TYPE_SAMPLER_WITH_TEXTURE
	u.add_id(_sampler)
	u.add_id(texture)
	return u


func _image(binding: int, texture: RID) -> RDUniform:
	var u := RDUniform.new()
	u.binding = binding
	u.uniform_type = RenderingDevice.UNIFORM_TYPE_IMAGE
	u.add_id(texture)
	return u
