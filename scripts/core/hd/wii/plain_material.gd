extends RefCounted
## Shader for a simple material: one picture times the corner colour. Used for the DS models.

static func build(m: Dictionary) -> Dictionary:
	var soft: bool = m.get("soft", false)
	var modes := "cull_disabled, " if m.get("two_sided", true) else "cull_back, "
	var code := "shader_type spatial;\nrender_mode %s%s, depth_draw_opaque, diffuse_lambert, ambient_light_disabled;\n" % [modes, "blend_mix"]
	code += "#include \"res://scripts/core/hd/wii/shaders/hd_char.gdshaderinc\"\n#include \"res://scripts/core/hd/render/shaders/hd_character_light.gdshaderinc\"\n"
	code += "uniform sampler2D t0 : filter_linear_mipmap_anisotropic, repeat_enable, hint_default_white;\nuniform int hd_hidden = -1;\nuniform ivec2 wrap = ivec2(1);\n"
	code += "varying vec4 in_col;\nvoid vertex() {\n\tin_col = COLOR;\n\thd_skin(CUSTOM0, CUSTOM1, hd_hidden, VERTEX, NORMAL);\n}\n"
	var mirror: bool = m.get("mirror", false)   # the DS looks the picture up by the direction the surface faces: metal
	code += "void fragment() {\n\tvec4 c = %s * in_col;\n" % ("texture(t0, normalize(NORMAL).xy * vec2(0.46, -0.46) + 0.5)" if mirror else "hd_tex(t0, UV, wrap)")
	if not soft: code += "\tif (c.a < 0.5) discard;\n"
	code += "\tc.rgb = mix(c.rgb * hd_tint.rgb, hd_flash.rgb, hd_flash.a);\n\tvec3 base = hd_linear(c.rgb);\n"
	code += "\tfloat own = clamp(hd_glow + hd_tint.a - 1.0, 0.0, 1.0);\n\tALBEDO = base * (1.0 - own); EMISSION = base * own + character_light(NORMAL, VIEW, base) * (1.0 - own);\n"
	code += "\tROUGHNESS = hd_rough; SPECULAR = hd_shine; METALLIC = hd_metal;\n"
	if soft: code += "\tALPHA = c.a * (1.0 + hd_m.w);\n"
	code += "}\n"
	var wrap: Array = m.textures[0].get("wrap", [1, 1]) if m.textures.size() else [1, 1]
	var values := {"wrap": Vector2i(wrap[0], wrap[1]), "hd_shine": 0.06}
	if mirror: values.merge({"hd_rough": 0.28, "hd_metal": 0.45, "hd_shine": 0.6})
	return {"shader": code, "uniforms": values, "samplers": {"t0": 0} if m.textures.size() else {},
		"sets": [0], "lit": true, "soft": soft}
