class_name HdAir
extends CompositorEffect
## Glow, light shafts, dark corners and the colours of a look, for almost nothing. The soft things are worked out in a picture a
## quarter as wide and laid over the screen once. The colours are a table that the engine reads when it finishes the picture anyway.
##
##   HdAir.make(theme, environment, size)   null where this is not possible or not needed: then HdLight does it as before
##   over                             lie it over the picture with shaders/hd_air.gdshader. null = nothing to lay over
##   table                            for Environment.adjustment_color_correction, null = colours stay

const DIR := "res://scripts/core/hd/render/shaders/"
const HALF := RenderingDevice.DATA_FORMAT_R16G16B16A16_SFLOAT
const TABLE := 48

var over: Texture2DRD
var table: Texture3DRD
static var allowed := true      # for comparisons
var _rd: RenderingDevice
var _shader := RID()
var _pipe := RID()
var _sampler := RID()
var _again := RID()             # a sampler that repeats, for the noise
var _noise := RID()
var _table := RID()
var _parts := []                # quarter, eighth, shafts, result
var _size := Vector2i.ZERO
var _values := PackedFloat32Array()
var _shafts := false
var _soft := false
signal fitted                   # `over` is another texture now


## size: of the picture as it is now.
static func make(theme: HdTheme, e: Environment, size: Vector2i) -> HdAir:
	if not allowed or theme == null or RenderingServer.get_rendering_device() == null: return null
	if e.tonemap_mode != Environment.TONE_MAPPER_LINEAR or e.tonemap_exposure != 1.0: return null
	var d: Dictionary = theme.get_at("materials.finish", {})
	if d.has("shader") or float(d.get("tilt", 0.0)) > 0.0: return null      # a finish of its own
	var air := HdAir.new()
	air._open(theme, d, e)
	air.fit(size)
	return air


func _open(theme: HdTheme, d: Dictionary, e: Environment) -> void:
	effect_callback_type = EFFECT_CALLBACK_TYPE_POST_TRANSPARENT
	_rd = RenderingServer.get_rendering_device()
	var num := func(k: String, otherwise: float) -> float: return float(d.get(k, otherwise))
	var tint := func(k: String) -> Color:
		if not d.has(k): return Color(0.3432, 0.3432, 0.3432, 0) if d.size() else Color(0, 0, 0, 0)   # as finish.gdshader does without a value (canvas colours are never made linear)
		var c := Color.html(d[k])
		return Color((c.r - 0.214) * 1.2, (c.g - 0.214) * 1.2, (c.b - 0.214) * 1.2)
	var low: Color = tint.call("shadows")
	var high: Color = tint.call("highlights")
	var grade := [num.call("contrast", 1.0), num.call("saturation", 1.0), num.call("exposure", 1.0), num.call("vignette", 0.0), low.r, low.g, low.b, 0.0, high.r, high.g, high.b, 0.0]
	if d.size() > 0 and [grade[0], grade[1], grade[2]] != [1.0, 1.0, 1.0] or low != Color(0, 0, 0, 0) or high != Color(0, 0, 0, 0): _make_table(PackedFloat32Array(grade))
	var glow := e.glow_intensity if e.glow_enabled else 0.0
	_shafts = num.call("shafts", 0.0) > 0.0
	_soft = _shafts or glow > 0.0 or grade[3] > 0.0
	enabled = _soft
	if not _soft: return
	var sun := Color.html(d.shaft_colour) if d.has("shaft_colour") else Color(1.0, 0.85, 0.6)
	var at: Array = d.get("sun_at", [0.1, 0.1])
	_values = PackedFloat32Array(grade + [sun.r, sun.g, sun.b, num.call("shafts", 0.0), at[0], at[1], num.call("shaft_from", 0.75), 0.0, glow, e.glow_bloom, e.get_glow_level(1), e.get_glow_level(2)])
	_shader = _rd.shader_create_from_spirv((load(DIR + "hd_air.glsl") as RDShaderFile).get_spirv())
	_pipe = _rd.compute_pipeline_create(_shader)
	for again in [false, true]:
		var st := RDSamplerState.new()
		st.min_filter = RenderingDevice.SAMPLER_FILTER_LINEAR
		st.mag_filter = RenderingDevice.SAMPLER_FILTER_LINEAR
		if again:
			st.repeat_u = RenderingDevice.SAMPLER_REPEAT_MODE_REPEAT
			st.repeat_v = RenderingDevice.SAMPLER_REPEAT_MODE_REPEAT
			_again = _rd.sampler_create(st)
		else: _sampler = _rd.sampler_create(st)
	_noise = RenderingServer.texture_get_rd_texture(HdTheme.noise().get_rid())


func _make_table(grade: PackedFloat32Array) -> void:
	var f := RDTextureFormat.new()
	f.texture_type = RenderingDevice.TEXTURE_TYPE_3D
	f.format = HALF
	f.width = TABLE
	f.height = TABLE
	f.depth = TABLE
	f.usage_bits = RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_STORAGE_BIT
	_table = _rd.texture_create(f, RDTextureView.new())
	var shader := _rd.shader_create_from_spirv((load(DIR + "hd_air_grade.glsl") as RDShaderFile).get_spirv())
	var pipe := _rd.compute_pipeline_create(shader)
	var u := RDUniform.new()
	u.uniform_type = RenderingDevice.UNIFORM_TYPE_IMAGE
	u.binding = 0
	u.add_id(_table)
	var parts := _rd.uniform_set_create([u], shader, 0)
	var list := _rd.compute_list_begin()
	_rd.compute_list_bind_compute_pipeline(list, pipe)
	_rd.compute_list_bind_uniform_set(list, parts, 0)
	_rd.compute_list_set_push_constant(list, grade.to_byte_array(), 48)
	_rd.compute_list_dispatch(list, TABLE / 4, TABLE / 4, TABLE / 4)
	_rd.compute_list_end()
	_rd.free_rid(parts)
	_rd.free_rid(pipe)
	_rd.free_rid(shader)
	table = Texture3DRD.new()
	table.texture_rd_rid = _table


## On the main thread, whenever the picture has another size.
func fit(size: Vector2i) -> void:
	if size == _size or not _soft or size.x < 8: return
	_size = size
	if over: over.texture_rd_rid = RID()
	for t: RID in _parts: _rd.free_rid(t)
	_parts.clear()
	for by: int in [4, 8, 8, 4]:
		var f := RDTextureFormat.new()
		f.format = HALF
		f.width = maxi(1, ceili(float(size.x) / by))
		f.height = maxi(1, ceili(float(size.y) / by))
		f.usage_bits = RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_STORAGE_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_TO_BIT
		_parts.append(_rd.texture_create(f, RDTextureView.new()))
		_rd.texture_clear(_parts[-1], Color(0, 0, 0, 0), 0, 1, 0, 1)
	over = Texture2DRD.new()
	over.texture_rd_rid = _parts[3]
	fitted.emit()


func _render_callback(_type: int, data: RenderData) -> void:
	var b := data.get_render_scene_buffers() as RenderSceneBuffersRD
	if b == null or not _soft: return
	if b.get_internal_size() != _size:
		fit.call_deferred(b.get_internal_size())
		return
	var picture := b.get_color_layer(0)
	_values[19] = fmod(Time.get_ticks_msec() / 1000.0, 3600.0)
	var list := _rd.compute_list_begin()
	_rd.compute_list_bind_compute_pipeline(list, _pipe)
	for step in [0, 1, 2, 3]:
		if step == 2 and not _shafts: continue
		var big: RID = picture if step == 0 else _parts[0]
		var small: RID = _parts[1] if step > 1 else _parts[2]
		var third: RID = _parts[2] if step == 3 else _parts[3]
		var out: RID = _parts[step]
		var set_ := UniformSetCacheRD.get_cache(_shader, 0, [_tex(0, _sampler, big), _tex(1, _sampler, small), _tex(2, _sampler, third), _tex(3, _again, _noise), _image(4, out)])
		var size := Vector2i(ceili(_size.x / (4.0 if step in [0, 3] else 8.0)), ceili(_size.y / (4.0 if step in [0, 3] else 8.0)))
		var bytes := _values.to_byte_array()
		bytes.append_array(PackedInt32Array([step, size.x, size.y, 0]).to_byte_array())
		_rd.compute_list_bind_uniform_set(list, set_, 0)
		_rd.compute_list_set_push_constant(list, bytes, bytes.size())
		_rd.compute_list_dispatch(list, ceili(size.x / 8.0), ceili(size.y / 8.0), 1)
		_rd.compute_list_add_barrier(list)
	_rd.compute_list_end()


static func _tex(binding: int, sampler: RID, t: RID) -> RDUniform:
	var u := RDUniform.new()
	u.uniform_type = RenderingDevice.UNIFORM_TYPE_SAMPLER_WITH_TEXTURE
	u.binding = binding
	u.add_id(sampler)
	u.add_id(t)
	return u


static func _image(binding: int, t: RID) -> RDUniform:
	var u := RDUniform.new()
	u.uniform_type = RenderingDevice.UNIFORM_TYPE_IMAGE
	u.binding = binding
	u.add_id(t)
	return u


func _notification(what: int) -> void:
	if what != NOTIFICATION_PREDELETE or _rd == null: return
	if over: over.texture_rd_rid = RID()
	if table: table.texture_rd_rid = RID()
	for r: RID in _parts + [_pipe, _shader, _sampler, _again, _table]:
		if r.is_valid(): _rd.free_rid(r)
