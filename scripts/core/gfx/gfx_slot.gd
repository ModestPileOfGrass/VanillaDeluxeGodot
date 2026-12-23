class_name GfxSlot
extends RefCounted
## Native work at an exact place of the engine's frame (core/ext/nv/vk_hook.h): DLSS, Ray Reconstruction, neural rendering.
##
##     var slot := GfxSlot.new(GfxSlot.DLSS)
##     slot.run([color, depth, motion], output, values)   # on the render thread, for example in a CompositorEffect
##
## inputs: up to 8 textures (RenderingDevice, usage SAMPLING). output: rgba16f with usage STORAGE. values: the number under
## which the feature's own extension call stored the values for this run.

enum { TEST, DLSS, NEURAL, RECONSTRUCT }
const MAGIC := 0x4d42534e
const INPUTS := 8

var id: int
var rd: RenderingDevice
var _shader: RID
var _pipeline: RID
var _sampler: RID
var _blank: RID


func _init(slot: int, device: RenderingDevice = null) -> void:
	id = slot
	rd = device if device else RenderingServer.get_rendering_device()
	_shader = rd.shader_create_from_spirv((load("res://scripts/core/gfx/shaders/slot.glsl") as RDShaderFile).get_spirv())
	_pipeline = rd.compute_pipeline_create(_shader)
	_sampler = rd.sampler_create(RDSamplerState.new())
	var f := RDTextureFormat.new()
	f.width = 1; f.height = 1
	f.format = RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM
	f.usage_bits = RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT
	_blank = rd.texture_create(f, RDTextureView.new(), [PackedByteArray([0, 0, 0, 0])])


func free_all() -> void:
	for r: RID in [_shader, _sampler, _blank]: rd.free_rid(r)


func run(inputs: Array, output: RID, values := 0) -> void:
	var uniforms: Array[RDUniform] = []
	for i in INPUTS:
		var u := RDUniform.new()
		u.binding = i
		u.uniform_type = RenderingDevice.UNIFORM_TYPE_SAMPLER_WITH_TEXTURE
		u.add_id(_sampler)
		u.add_id(inputs[i] if i < inputs.size() else _blank)
		uniforms.append(u)
	var o := RDUniform.new()
	o.binding = INPUTS
	o.uniform_type = RenderingDevice.UNIFORM_TYPE_IMAGE
	o.add_id(output)
	uniforms.append(o)
	var c := rd.compute_list_begin()
	rd.compute_list_bind_compute_pipeline(c, _pipeline)
	rd.compute_list_bind_uniform_set(c, UniformSetCacheRD.get_cache(_shader, 0, uniforms), 0)
	rd.compute_list_set_push_constant(c, PackedInt32Array([MAGIC, id, values, 0]).to_byte_array(), 16)
	rd.compute_list_dispatch(c, 1, 1, 1)
	rd.compute_list_end()
