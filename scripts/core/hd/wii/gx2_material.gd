extends RefCounted
## Shader for a Wii U material: base colour, normal, shine and glow pictures with the engine's own light.

static func build(m: Dictionary) -> Dictionary:
	var soft: bool = m.get("soft", false)
	var code := "shader_type spatial;\nrender_mode %s, blend_mix, depth_draw_opaque;\n" % ["cull_disabled", "cull_front", "cull_back", "cull_disabled"][m.cull]
	code += "#include \"res://scripts/core/hd/wii/shaders/hd_char.gdshaderinc\"\n"
	var maps := {}
	for i in m.textures.size():
		var role: String = m.textures[i].role
		if role != "" and not maps.has(role): maps[role] = i
	var samplers := {}
	for r in maps:
		code += "uniform sampler2D t_%s : filter_linear_mipmap_anisotropic, repeat_enable;\n" % r
		samplers["t_" + r] = maps[r]
	code += "uniform int hd_hidden = -1;\nvarying vec4 in_col;\nvarying vec2 in_uv;\n"
	code += "void vertex() {\n\tin_col = COLOR;\n\tin_uv = HD_UV0;\n\thd_skin(CUSTOM0, CUSTOM1, hd_hidden, VERTEX, NORMAL);\n}\n"
	code += "void fragment() {\n"
	if maps.has("color"):
		var w: Array = m.textures[maps.color].wrap
		code += "\tvec4 c = hd_tex(t_color, in_uv, ivec2(%d, %d));\n" % [w[0], w[1]]
	else: code += "\tvec4 c = vec4(1.0);\n"
	if m.get("corner_colors", false): code += "\tc *= in_col;\n"
	if m.get("cutout", false): code += "\tif (c.a < %s) discard;\n" % str(m.get("alpha_ref", 0.5)).pad_decimals(3)
	if maps.has("normal"):                # without stored tangents: worked out from the picture position
		code += "\tvec2 nm = texture(t_normal, in_uv).rg * 2.0 - 1.0;\n\tvec3 px = dFdx(VERTEX), py = dFdy(VERTEX); vec2 ux = dFdx(in_uv), uy = dFdy(in_uv);\n"
		code += "\tvec3 ta = px * uy.y - py * ux.y, bi = py * ux.x - px * uy.x;\n\tfloat il = max(max(dot(ta, ta), dot(bi, bi)), 1e-20);\n"
		code += "\tfloat sg = sign(ux.x * uy.y - ux.y * uy.x);\n\tta *= sg * inversesqrt(il); bi *= sg * inversesqrt(il);\n"
		code += "\tNORMAL = normalize(ta * nm.x - bi * nm.y + NORMAL * sqrt(max(1.0 - dot(nm, nm), 0.05)));\n"
	code += "\tc.rgb = mix(c.rgb * hd_tint.rgb, hd_flash.rgb, hd_flash.a);\n\tvec3 base = hd_linear(c.rgb);\n"
	code += "\tfloat own = clamp(hd_glow + hd_tint.a - 1.0, 0.0, 1.0);\n\tALBEDO = base * (1.0 - own); EMISSION = base * own;\n"
	if maps.has("glow"): code += "\tEMISSION += hd_linear(texture(t_glow, in_uv).rgb);\n"
	code += "\tROUGHNESS = %s; SPECULAR = hd_shine; METALLIC = hd_metal; RIM = hd_rim; RIM_TINT = 0.6;\n" % \
		("clamp(hd_rough - 0.35 * texture(t_shine, in_uv).r, 0.15, 1.0)" if maps.has("shine") else "hd_rough")
	if maps.has("shade"): code += "\tAO = texture(t_shade, in_uv).r;\n"
	if soft: code += "\tALPHA = c.a * (1.0 + hd_m.w);\n"
	else: code += "\tif (hd_faded(FRAGCOORD.xy)) discard;\n"
	code += "}\n"
	return {"shader": code, "uniforms": {"hd_crisp": 0.6}, "samplers": samplers, "sets": [0], "lit": true, "soft": soft}
