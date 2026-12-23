class_name HdRtxEffect
extends CompositorEffect
## Runs after the engine has drawn the solid things and before the transparent ones: traces the light, takes the noise
## out, and puts light and surface colour together. Works on the engine's own Vulkan device in the same frame, so it
## adds its time on the graphics card but never a frame of delay.

const DIR := "res://scripts/core/hd/rtx/shaders/"
const PLACE := &"hd_rtx"
const MOST_LAMPS := 32
const HALF := RenderingDevice.DATA_FORMAT_R16G16B16A16_SFLOAT

var geometry: HdRtxGeometry
var paths := 1
var bounces := 1
var reflections := true
var smooth_steps := 4            # passes of the spatial cleaner, 0 = none
var add_up := 24                 # pictures added up at most
var view_mode := 0               # 1 = only the light
var sun_to := Vector3.UP
var sun_size := deg_to_rad(1.5)
var sun := Color.WHITE
var sky := {}                    # high, middle, horizon, glow (Color), glow_size, below, power
var through_leaves := 0.45
var least_light := 0.10
var figure_light := 0.42        # soft light on characters, see rtx_trace.glsl
var lamps := []                 # OmniLight3D nodes that shine now
var hall := false               # under a roof: light from everywhere instead of a sky
var haze_light := 0.46          # GUESS: chosen by eye so that far hills are as bright as in the normal picture
var busy := false                # drew the last picture

var _rd: RenderingDevice
var _shaders := {}
var _pipes := {}
var _point := RID()
var _settings := RID()
var _count := 0
var _lamp_buffer := RID()
var _old := Projection()
var _scene_set := RID()
var _scene_version := -1


func _init() -> void:
	effect_callback_type = EFFECT_CALLBACK_TYPE_POST_OPAQUE
	needs_normal_roughness = true
	needs_motion_vectors = true
	_rd = RenderingServer.get_rendering_device()
	if not HdRtxEffect.possible(): return
	for n in ["trace", "clean", "combine"]:
		_shaders[n] = _rd.shader_create_from_spirv(load(DIR + "rtx_%s.glsl" % n).get_spirv())
		_pipes[n] = _rd.compute_pipeline_create(_shaders[n])
	var st := RDSamplerState.new()
	st.min_filter = RenderingDevice.SAMPLER_FILTER_LINEAR
	st.mag_filter = RenderingDevice.SAMPLER_FILTER_LINEAR
	_point = _rd.sampler_create(st)
	_settings = _rd.uniform_buffer_create(496)
	_lamp_buffer = _rd.storage_buffer_create(MOST_LAMPS * 48)


static func possible() -> bool:
	var rd := RenderingServer.get_rendering_device()
	return rd != null and rd.has_feature(RenderingDevice.SUPPORTS_RAY_QUERY)


func restart() -> void: _count = 0


func _notification(what: int) -> void:
	if what == NOTIFICATION_PREDELETE and _rd:
		for r in _shaders.values() + [_point, _settings, _lamp_buffer]:
			if r.is_valid(): _rd.free_rid(r)


func _uniform(type: int, binding: int, ids: Array) -> RDUniform:
	var u := RDUniform.new()
	u.uniform_type = type
	u.binding = binding
	for i in ids: u.add_id(i)
	return u


func _pictures(sampled: Array, written: Array) -> Array[RDUniform]:
	var out: Array[RDUniform] = []
	for t in sampled: out.append(_uniform(RenderingDevice.UNIFORM_TYPE_SAMPLER_WITH_TEXTURE, out.size(), [_point, t]))
	for t in written: out.append(_uniform(RenderingDevice.UNIFORM_TYPE_IMAGE, out.size(), [t]))
	return out


func _run(name: String, size: Vector2i, sets: Array, push := PackedByteArray()) -> void:
	var list := _rd.compute_list_begin()
	_rd.compute_list_bind_compute_pipeline(list, _pipes[name])
	for i in sets.size(): _rd.compute_list_bind_uniform_set(list, sets[i], i)
	if not push.is_empty(): _rd.compute_list_set_push_constant(list, push, push.size())
	_rd.compute_list_dispatch(list, ceili(size.x / 8.0), ceili(size.y / 8.0), 1)
	_rd.compute_list_end()


func _render_callback(_type: int, data: RenderData) -> void:
	busy = false
	var buffers: RenderSceneBuffersRD = data.get_render_scene_buffers()
	if buffers == null or geometry == null or not geometry.tlas.is_valid() or _pipes.is_empty(): return
	var size := buffers.get_internal_size()
	if size.x == 0 or not buffers.has_texture(&"forward_clustered", &"normal_roughness"): return
	var bits := RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_STORAGE_BIT \
		| RenderingDevice.TEXTURE_USAGE_CAN_COPY_FROM_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_TO_BIT
	if not buffers.has_texture(PLACE, &"light0"):
		_count = 0
		for n in [&"light0", &"gloss0", &"light1", &"gloss1", &"light2", &"gloss2", &"light3", &"gloss3", &"motion"]:
			buffers.create_texture(PLACE, n, HALF, bits, RenderingDevice.TEXTURE_SAMPLES_1, size, 1, 1, true, false)
	var tex := func(n: String) -> RID: return buffers.get_texture_slice(PLACE, n, 0, 0, 1, 1)
	var colour := buffers.get_color_layer(0)
	var depth := buffers.get_depth_layer(0)
	var motion := buffers.get_velocity_layer(0)
	var normal := buffers.get_texture_slice(&"forward_clustered", &"normal_roughness", 0, 0, 1, 1)
	_write_lamps()
	_write_settings(data.get_render_scene_data(), size)
	if _scene_version != geometry.version:
		if _scene_set.is_valid() and _rd.uniform_set_is_valid(_scene_set): _rd.free_rid(_scene_set)
		_scene_set = _rd.uniform_set_create([_uniform(RenderingDevice.UNIFORM_TYPE_ACCELERATION_STRUCTURE, 0, [geometry.tlas]),
			_uniform(RenderingDevice.UNIFORM_TYPE_STORAGE_BUFFER, 1, [geometry.table]), _uniform(RenderingDevice.UNIFORM_TYPE_STORAGE_BUFFER, 2, [geometry.corners]),
			_uniform(RenderingDevice.UNIFORM_TYPE_STORAGE_BUFFER, 3, [geometry.colours]),
			_uniform(RenderingDevice.UNIFORM_TYPE_STORAGE_BUFFER, 4, [_lamp_buffer])], _shaders.trace, 1)
		_scene_version = geometry.version
	var common := {}
	for n in _shaders: common[n] = UniformSetCacheRD.get_cache(_shaders[n], 0, [_uniform(RenderingDevice.UNIFORM_TYPE_UNIFORM_BUFFER, 0, [_settings])])
	_rd.capture_timestamp("rtx trace")
	_run("trace", size, [common.trace, _scene_set, UniformSetCacheRD.get_cache(_shaders.trace, 2,
		_pictures([depth, normal, colour, motion], [tex.call("light0"), tex.call("gloss0"), tex.call("motion")]))])
	motion = tex.call("motion")
	_rd.capture_timestamp("rtx clean")
	# 1: the sum so far, kept for the next picture. 2 and 3: steps of the spatial cleaner.
	var from := "1"
	var push := PackedByteArray()
	push.resize(16)
	if _count == 0: _rd.texture_clear(tex.call("light1"), Color(0, 0, 0, 0), 0, 1, 0, 1)
	_run("clean", size, [common.clean, UniformSetCacheRD.get_cache(_shaders.clean, 1, _pictures([depth, normal, motion, tex.call("light0"),
		tex.call("gloss0"), tex.call("light1"), tex.call("gloss1")], [tex.call("light2"), tex.call("gloss2")]))], push)
	for k in ["light", "gloss"]:
		_rd.texture_copy(tex.call(k + "2"), tex.call(k + "1"), Vector3.ZERO, Vector3.ZERO, Vector3(size.x, size.y, 1), 0, 0, 0, 0)
	from = "2"
	for i in smooth_steps:
		var to := "3" if from == "2" else "2"
		push.encode_s32(0, 1 << i)
		_run("clean", size, [common.clean, UniformSetCacheRD.get_cache(_shaders.clean, 1, _pictures([depth, normal, motion, tex.call("light" + from),
			tex.call("gloss" + from), tex.call("light1"), tex.call("gloss1")], [tex.call("light" + to), tex.call("gloss" + to)]))], push)
		from = to
	_rd.capture_timestamp("rtx combine")
	_run("combine", size, [common.combine, UniformSetCacheRD.get_cache(_shaders.combine, 1, _pictures([tex.call("light" + from), tex.call("gloss" + from)], [colour]))])
	_rd.capture_timestamp("rtx end")
	_count += 1
	busy = true


func _write_lamps() -> void:
	if lamps.is_empty(): return
	var f := PackedFloat32Array()
	for l: OmniLight3D in lamps.slice(0, MOST_LAMPS):
		var at := l.global_position
		var c := l.light_color.srgb_to_linear() * l.light_energy
		f.append_array([at.x, at.y, at.z, l.omni_range, c.r, c.g, c.b, maxf(l.light_size, 2.5), l.omni_attenuation, 0.0, 0.0, 0.0])
	var bytes := f.to_byte_array()
	_rd.buffer_update(_lamp_buffer, 0, bytes.size(), bytes)


func _write_settings(scene: RenderSceneData, size: Vector2i) -> void:
	var b := PackedFloat32Array()
	var p := scene.get_view_projection(0)
	var cam := scene.get_cam_transform()
	for m in [p.inverse(), p, Projection(cam), Projection(cam.affine_inverse())]:
		for c in 4: b.append_array([m[c].x, m[c].y, m[c].z, m[c].w])
	b.append_array([sun_to.x, sun_to.y, sun_to.z, cos(sun_size), sun.r, sun.g, sun.b, 0.0])
	for k in [["high", sky.power], ["middle", 0.0], ["horizon", 0.0], ["glow", sky.glow_size], ["below", 0.0]]:
		var c: Color = sky[k[0]]
		b.append_array([c.r, c.g, c.b, k[1]])
	var bytes := b.to_byte_array()
	bytes.append_array(PackedInt32Array([size.x, size.y, _count, add_up, paths, bounces, int(reflections), view_mode]).to_byte_array())
	bytes.append_array(PackedFloat32Array([through_leaves, least_light, haze_light, figure_light]).to_byte_array())
	var now := p * Projection(cam.affine_inverse())
	if _count == 0: _old = now
	var o := PackedFloat32Array()
	for c in 4: o.append_array([_old[c].x, _old[c].y, _old[c].z, _old[c].w])
	bytes.append_array(o.to_byte_array())
	bytes.append_array(PackedInt32Array([mini(lamps.size(), MOST_LAMPS), int(hall), 0, 0]).to_byte_array())
	_old = now
	_rd.buffer_update(_settings, 0, bytes.size(), bytes)
