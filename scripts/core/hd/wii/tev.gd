extends RefCounted
## Turns a Wii material (up to 16 mixing steps of the graphics chip) into a shader of the engine.
##
## The steps themselves are kept as they are, so every trick of the artists survives (masks, overlays, colour changes).
## What is replaced is the light: the Wii mixes in a light colour per corner. Here the steps run with full light and the
## result is the surface colour for the engine's own light, shadows and reflections.

const MAYA := 0
const HEAD := "shader_type spatial;\nrender_mode %s;\n#include \"res://scripts/core/hd/wii/shaders/hd_char.gdshaderinc\"\n"


## Keeps what the reader found. m = plain numbers of the material, regs = register values, see brres.gd.
static func material(n: String, m: Dictionary, regs: Dictionary) -> Dictionary:
	var out := m.duplicate()
	out.name = n
	out.kind = "tev"
	out.regs = regs
	out.textures = []
	for l in m.layers: out.textures.append({"name": l.texture, "palette": l.palette, "wrap": l.wrap, "map": l.map})
	return out


static func _s11(v: int) -> float:
	v &= 0x7ff
	return (v - 2048 if v & 0x400 else v) / 255.0


static func _color(regs: Dictionary, bank: int, i: int) -> Color:
	var a: int = regs.get(bank + 0xe0 + 2 * i, 0); var g: int = regs.get(bank + 0xe1 + 2 * i, 0)
	return Color(_s11(a), _s11(g >> 12), _s11(g), _s11(a >> 12))


## Start values of the colours a CLR0 animation can change.
static func base_color(mat: Dictionary, target: String) -> Color:
	match target:
		"mat0", "mat1": return mat.light[int(target.right(1))].mat
		"amb0", "amb1": return mat.light[int(target.right(1))].amb
		"c0", "c1", "c2": return _color(mat.regs, 0, int(target.right(1)) + 1)
	return _color(mat.regs, 0x100, int(target.right(1)))


## Two rows of the picture matrix of a layer: u = a.x u + a.y v + a.z, the same for v.
static func layer_matrix(scale: Vector2, turn: float, move: Vector2, mode: int) -> PackedVector3Array:
	var s := sin(deg_to_rad(turn)); var c := cos(deg_to_rad(turn))
	match mode:
		1: return PackedVector3Array([Vector3(scale.x * c, scale.x * s, -scale.x * (c * move.x + s * move.y)),
			Vector3(-scale.y * s, scale.y * c, scale.y * (s * move.x - c * move.y) + 1.0)])
		2: return PackedVector3Array([Vector3(scale.x * c, scale.x * s, -scale.x * c * (move.x + 0.5) + scale.x * s * (move.y - 0.5) + 0.5),
			Vector3(-scale.y * s, scale.y * c, scale.y * s * (move.x + 0.5) + scale.y * c * (move.y - 0.5) + 0.5)])
	return PackedVector3Array([Vector3(scale.x * c, scale.x * s, scale.x * (-0.5 * c - (0.5 * s - 0.5) - move.x)),
		Vector3(-scale.y * s, scale.y * c, scale.y * (-0.5 * c + (0.5 * s - 0.5) + move.y) + 1.0)])


const C_ARG := ["prev.rgb", "prev.aaa", "r0.rgb", "r0.aaa", "r1.rgb", "r1.aaa", "r2.rgb", "r2.aaa", "tex.rgb", "tex.aaa",
	"ras.rgb", "ras.aaa", "vec3(1.0)", "vec3(0.5)", "kc", "vec3(0.0)"]
const A_ARG := ["prev.a", "r0.a", "r1.a", "r2.a", "tex.a", "ras.a", "ka", "0.0"]
const REG := ["prev", "r0", "r1", "r2"]


static func _konst_c(sel: int) -> String:
	if sel < 8: return "vec3(%s)" % str((8 - sel) / 8.0).pad_decimals(3)
	if sel < 12: return "vec3(1.0)"
	if sel < 16: return "k%d.rgb" % (sel - 12)
	return "vec3(k%d.%s)" % [sel & 3, "rgba"[(sel - 16) >> 2]]


static func _konst_a(sel: int) -> String:
	if sel < 8: return str((8 - sel) / 8.0).pad_decimals(3)
	if sel < 16: return "1.0"
	return "k%d.%s" % [sel & 3, "rgba"[(sel - 16) >> 2]]


## Runs the steps with plain numbers: every picture has the given grey, light has the given strength. Returns the colour.
static func evaluate(mat: Dictionary, grey: float, light: float, corner := Color.WHITE) -> Vector3:
	var regs: Dictionary = mat.regs
	var r := [Vector4.ZERO, _vec(_color(regs, 0, 1)), _vec(_color(regs, 0, 2)), _vec(_color(regs, 0, 3))]
	var k := []
	for i in 4: k.append(_vec(_color(regs, 0x100, i)))
	var ras := []
	for i in 2:
		var c: int = mat.light[i].ctrl; var a: int = mat.light[i].ctrl_a
		var v := _vec(corner if c & 1 else mat.light[i].mat)
		if c & 2: v = Vector4(v.x * light, v.y * light, v.z * light, v.w)
		v.w = 0.0 if a & 2 else (corner.a if a & 1 else mat.light[i].mat.a)
		ras.append(v)
	var xyz := func(v: Vector4) -> Vector3: return Vector3(v.x, v.y, v.z)
	for s in mat.stages:
		var ref: int = regs.get(0x28 + (s >> 1), 0) >> (12 * (s & 1))
		var ce: int = regs.get(0xc0 + 2 * s, 0); var ae: int = regs.get(0xc1 + 2 * s, 0)
		var ks: int = regs.get(0xf6 + (s >> 1), 0) >> (4 + 10 * (s & 1))
		var tex := Vector4(grey, grey, grey, 1.0) if ref & 0x40 else Vector4.ONE
		var chan := ref >> 7 & 7
		var ra: Vector4 = ras[chan] if chan < 2 else Vector4.ZERO
		var kc := Vector3.ONE; var ka := 1.0
		var sc := ks & 31; var sa := ks >> 5 & 31
		if sc < 8: kc = Vector3.ONE * ((8 - sc) / 8.0)
		elif sc >= 16: kc = Vector3.ONE * k[sc & 3][(sc - 16) >> 2]
		elif sc >= 12: kc = xyz.call(k[sc - 12])
		if sa < 8: ka = (8 - sa) / 8.0
		elif sa >= 16: ka = k[sa & 3][(sa - 16) >> 2]
		var cs := []; var as_ := []
		for q in 4:
			var i: int = ce >> [12, 8, 4, 0][q] & 15
			if i < 8: cs.append(Vector3.ONE * r[i >> 1].w if i & 1 else xyz.call(r[i >> 1]))
			else: cs.append([xyz.call(tex), Vector3.ONE * tex.w, xyz.call(ra), Vector3.ONE * ra.w, Vector3.ONE, Vector3.ONE * 0.5, kc, Vector3.ZERO][i - 8])
			var j: int = ae >> [13, 10, 7, 4][q] & 7
			as_.append(r[j].w if j < 4 else [tex.w, ra.w, ka, 0.0][j - 4])
		var mix_one := func(a: float, b: float, c: float, d: float, e: int) -> float:
			var bias := e >> 16 & 3
			if bias == 3: return d + (c if a > b else 0.0)
			var m := lerpf(a, b, clampf(c, 0.0, 1.0))
			var o: float = (d + (-m if e >> 18 & 1 else m) + [0.0, 0.5, -0.5][bias]) * [1.0, 2.0, 4.0, 0.5][e >> 20 & 3]
			return clampf(o, 0.0, 1.0) if e >> 19 & 1 else o
		var out := Vector3.ZERO
		for q in 3: out[q] = mix_one.call(cs[0][q], cs[1][q], cs[2][q], cs[3][q], ce)
		var oa: float = mix_one.call(as_[0], as_[1], as_[2], as_[3], ae)
		var dc: int = ce >> 22 & 3; var da: int = ae >> 22 & 3
		r[dc] = Vector4(out.x, out.y, out.z, r[dc].w)
		r[da].w = oa
	var last: int = regs.get(0xc0 + 2 * maxi(mat.stages - 1, 0), 0) >> 22 & 3
	return xyz.call(r[last])


## Light strength at which the pictures come out in their own brightness. Many materials make the light 2 or 4 times
## stronger in a step, so "full light" is not 1 for all of them.
static func neutral_light(mat: Dictionary, corner := Color.WHITE) -> float:
	var best := 1.0; var off := 9.0
	for l: float in [1.0, 0.85, 0.7, 0.6, 0.5, 0.42, 0.35, 0.3, 0.25, 0.2, 0.15]:
		var v := evaluate(mat, 0.6, l, corner)
		var d := absf(maxf(v.x, maxf(v.y, v.z)) - 0.6)
		if d < off - 0.01: off = d; best = l
	return best


## moving: layers whose picture matrix is animated -> cell of the material rows (two cells each).
## colored: colour targets that are animated -> cell. hidden: cell that says whether the part is drawn, by surface: a uniform.
## have: which pictures exist (light pictures made by the game at run time do not). sets: which picture positions the mesh has.
## Returns {shader: String, uniforms: {name: value}, samplers: [texture entry numbers], lit: bool}
static func build(mat: Dictionary, moving: Dictionary, colored: Dictionary, have: Callable) -> Dictionary:
	var regs: Dictionary = mat.regs
	var u := {}
	var used_maps := {}; var used_coords := {}
	var body := ""
	var swaps := []
	for t in 4:
		var x: int = regs.get(0xf6 + 2 * t, 0x4 if t == 0 else 0x4); var y: int = regs.get(0xf7 + 2 * t, 0xe)
		swaps.append("rgba"[x & 3] + "rgba"[x >> 2 & 3] + "rgba"[y & 3] + "rgba"[y >> 2 & 3])
	var ras_used := false
	for s in mat.stages:
		var ref: int = regs.get(0x28 + (s >> 1), 0) >> (12 * (s & 1))
		var ce: int = regs.get(0xc0 + 2 * s, 0); var ae: int = regs.get(0xc1 + 2 * s, 0)
		var ks: int = regs.get(0xf6 + (s >> 1), 0) >> (4 + 10 * (s & 1))
		var tex := "vec4(1.0)"
		if ref & 0x40:
			var map := ref & 7; var coord := ref >> 3 & 7
			var layer := -1
			for i in mat.layers.size():
				if mat.layers[i].map == map: layer = i
			if layer >= 0:
				if have.call(mat.layers[layer].texture):
					used_maps[map] = layer
					used_coords[coord] = true
					var wrap: Array = mat.layers[layer].wrap
					tex = "hd_tex(t%d, uv%d, ivec2(%d, %d))" % [map, coord, wrap[0], wrap[1]]
				else: tex = "vec4(%s)" % ("1.0" if not mat.layers[layer].texture.begins_with("lm_") else "hd_lightmap")
		var ts: String = swaps[ae >> 2 & 3]
		body += "\ttex = %s%s;\n" % [tex, "" if ts == "rgba" else "." + ts]
		var chan := ref >> 7 & 7
		var rs: String = swaps[ae & 3]
		body += "\tras = %s%s;\n" % ["ras%d" % chan if chan < 2 else "vec4(0.0)" if chan == 7 else "vec4(1.0)", "" if rs == "rgba" else "." + rs]
		body += "\tkc = %s; ka = %s;\n" % [_konst_c(ks & 31), _konst_a(ks >> 5 & 31)]
		var ca := [ce >> 12 & 15, ce >> 8 & 15, ce >> 4 & 15, ce & 15]
		var aa := [ae >> 13 & 7, ae >> 10 & 7, ae >> 7 & 7, ae >> 4 & 7]
		if ca.has(10) or ca.has(11) or aa.has(5): ras_used = true
		body += "\tnc = %s;\n" % _mix(C_ARG[ca[0]], C_ARG[ca[1]], C_ARG[ca[2]], C_ARG[ca[3]], ce, true)
		body += "\tna = %s;\n" % _mix(A_ARG[aa[0]], A_ARG[aa[1]], A_ARG[aa[2]], A_ARG[aa[3]], ae, false)
		body += "\t%s.rgb = nc; %s.a = na;\n" % [REG[ce >> 22 & 3], REG[ae >> 22 & 3]]
	var last_c: int = regs.get(0xc0 + 2 * maxi(mat.stages - 1, 0), 0) >> 22 & 3
	var last_a: int = regs.get(0xc1 + 2 * maxi(mat.stages - 1, 0), 0) >> 22 & 3
	# ---- how it is put on the picture
	var bm: int = regs.get(0x41, 0); var zm: int = regs.get(0x40, 0x17); var at: int = regs.get(0xf3, 0x3f0000)
	var modes := [["cull_disabled", "cull_front", "cull_back", "cull_disabled"][mat.cull & 3]]
	var mixes: bool = bm & 1 != 0 and mat.soft
	var add: bool = mixes and (bm >> 5 & 7) == 1
	if mixes: modes.append("blend_add" if add else "blend_mix")
	if zm & 0x10 == 0 and mat.soft: modes.append("depth_draw_never")
	else: modes.append("depth_draw_opaque")
	if zm & 1 == 0: modes.append("depth_test_disabled")
	if add: modes.append("unshaded")
	# ---- light
	var lit := false
	for i in 2:
		if mat.light[i].ctrl & 2: lit = true
	for l in mat.layers:
		if l.texture.begins_with("lm_"): lit = true
	var code := HEAD % ", ".join(modes)
	code += "uniform vec4 c0; uniform vec4 c1; uniform vec4 c2; uniform vec4 k0; uniform vec4 k1; uniform vec4 k2; uniform vec4 k3;\n"
	code += "uniform vec4 mat0; uniform vec4 mat1; uniform float hd_lightmap = 1.0; uniform float hd_light = 1.0; uniform int hd_hidden = -1;\n"
	for t in ["c0", "c1", "c2", "k0", "k1", "k2", "k3", "mat0", "mat1"]: u[t] = _vec(base_color(mat, t))
	var samplers := {}
	for map in used_maps:
		code += "uniform sampler2D t%d : filter_linear_mipmap_anisotropic, repeat_enable;\n" % map
		samplers["t%d" % map] = used_maps[map]
	var vertex := ""; var fragment := ""; var sets := {}
	for coord in used_coords:
		var gen: int = regs.get(0x11040 + coord, 0x500)   # texgen register, see below
		if coord >= mat.texgens: gen = 0x280
		var row := gen >> 7 & 31
		var l: Dictionary = mat.layers[coord] if coord < mat.layers.size() else {}
		var mode: int = l.get("mode", 0)
		var src := ""
		if mode != 0 or row == 1:         # reflection pictures: by the direction the surface faces
			src = "(normalize(NORMAL).xy * vec2(0.5, -0.5) + 0.5)"
		elif row >= 5 and row <= 12:
			sets[row - 5] = true
			src = "in_uv%d" % (row - 5)
		elif row == 0: src = "in_pos.xy"
		else: src = "vec2(0.0)"
		if row >= 5 and mode == 0 or row == 0: pass
		if moving.has(coord):
			vertex += "\tm%d_a = hd_value(%d).xyz; m%d_b = hd_value(%d).xyz;\n" % [coord, moving[coord], coord, moving[coord] + 1]
			code += "varying flat vec3 m%d_a; varying flat vec3 m%d_b;\n" % [coord, coord]
			fragment += "\tvec2 uv%d = %s; uv%d = vec2(dot(m%d_a, vec3(uv%d, 1.0)), dot(m%d_b, vec3(uv%d, 1.0)));\n" % [coord, src, coord, coord, coord, coord, coord]
		else:
			var mm := layer_matrix(l.get("scale", Vector2.ONE), l.get("turn", 0.0), l.get("move", Vector2.ZERO), mat.uv_mode)
			if mm[0].is_equal_approx(Vector3(1, 0, 0)) and mm[1].is_equal_approx(Vector3(0, 1, 0)):
				fragment += "\tvec2 uv%d = %s;\n" % [coord, src]
			else:
				code += "uniform vec3 m%d_a; uniform vec3 m%d_b;\n" % [coord, coord]
				u["m%d_a" % coord] = mm[0]; u["m%d_b" % coord] = mm[1]
				fragment += "\tvec2 uv%d = %s; uv%d = vec2(dot(m%d_a, vec3(uv%d, 1.0)), dot(m%d_b, vec3(uv%d, 1.0)));\n" % [coord, src, coord, coord, coord, coord, coord]
	for k in sets:
		code += "varying vec2 in_uv%d;\n" % k
		vertex += "\tin_uv%d = HD_UV%d;\n" % [k, k]
	code += "varying vec4 in_col; varying vec3 in_pos;\n"
	for t in colored: code += "varying flat vec4 a_%s;\n" % t
	for t in colored: vertex += "\ta_%s = hd_value(%d);\n" % [t, colored[t]]
	var name_of := func(t: String) -> String: return "a_" + t if colored.has(t) else t
	var load_regs := "\tvec4 prev = vec4(0.0), r0 = %s, r1 = %s, r2 = %s, tex, ras; vec3 kc, nc; float ka, na;\n" % [name_of.call("c0"), name_of.call("c1"), name_of.call("c2")]
	for i in 2:                           # colour per corner. The light part is left to the engine
		var c: int = mat.light[i].ctrl; var a: int = mat.light[i].ctrl_a
		var m0: String = name_of.call("mat%d" % i)
		load_regs += "\tvec4 ras%d = vec4(%s%s, %s);\n" % [i, "in_col.rgb" if c & 1 else m0 + ".rgb", " * hd_light" if c & 2 else "",
			"0.0" if a & 2 else "in_col.a" if a & 1 else m0 + ".a"]   # lit alpha is a highlight: the engine makes its own
	for k in 4:
		if colored.has("k%d" % k): body = body.replace("k%d." % k, "a_k%d." % k)
	code += "void vertex() {\n\tin_pos = VERTEX;\n\tin_col = COLOR;\n%s\thd_skin(CUSTOM0, CUSTOM1, hd_hidden, VERTEX, NORMAL);\n}\n" % vertex
	code += "void fragment() {\n%s%s%s" % [fragment, load_regs, body]
	code += "\tvec4 c = clamp(vec4(%s.rgb, %s.a), 0.0, 1.0);\n" % [REG[last_c], REG[last_a]]
	var test := _alpha_test(at)
	if test != "true": code += "\tif (!(%s)) discard;\n" % test
	code += "\tc.rgb = mix(c.rgb * hd_tint.rgb, hd_flash.rgb, hd_flash.a);\n\tvec3 base = hd_linear(c.rgb);\n"
	if add: code += "\tALBEDO = base; ALPHA = c.a * (1.0 + hd_m.w);\n"
	else:
		code += "\tfloat own = clamp(hd_glow + hd_tint.a - 1.0, 0.0, 1.0);\n\tALBEDO = base * (1.0 - own); EMISSION = base * own;\n"
		code += "\tROUGHNESS = hd_rough; SPECULAR = hd_shine; METALLIC = hd_metal; RIM = hd_rim; RIM_TINT = 0.6;\n"
		if mixes: code += "\tALPHA = c.a * (1.0 + hd_m.w);\n"
		else: code += "\tif (hd_faded(FRAGCOORD.xy)) discard;\n"
	code += "}\n"
	u["hd_glow"] = 0.0 if lit else 1.0
	u["hd_light"] = neutral_light(mat, mat.get("corner", Color.WHITE))
	return {"shader": code, "uniforms": u, "samplers": samplers, "sets": sets.keys(), "lit": lit, "soft": mixes}


static func _vec(c: Color) -> Vector4: return Vector4(c.r, c.g, c.b, c.a)


static func _mix(a: String, b: String, c: String, d: String, e: int, color: bool) -> String:
	var bias := e >> 16 & 3; var minus := e >> 18 & 1; var clamps := e >> 19 & 1; var scale := e >> 20 & 3
	var zero := "vec3(0.0)" if color else "0.0"
	var one := "vec3(1.0)" if color else "1.0"
	if bias == 3:                         # comparison: d + (a > b ? c : 0)
		var cmp := "==" if minus else ">"
		var t := ""
		match scale:
			0: t = "%s.r %s %s.r" % [_wide(a, color), cmp, _wide(b, color)]
			1: t = "dot(%s.rg, vec2(1.0, 256.0)) %s dot(%s.rg, vec2(1.0, 256.0))" % [_wide(a, color), cmp, _wide(b, color)]
			2: t = "dot(%s, vec3(1.0, 256.0, 65536.0)) %s dot(%s, vec3(1.0, 256.0, 65536.0))" % [_wide(a, color), cmp, _wide(b, color)]
			3:
				if color: return "clamp(%s + %s * vec3(%s), 0.0, 1.0)" % [d, c, "equal(floor(%s * 255.0 + 0.5), floor(%s * 255.0 + 0.5))" % [a, b] if minus else "greaterThan(%s, %s)" % [a, b]]
				t = "%s %s %s" % [a, cmp, b]
		return "%s + ((%s) ? %s : %s)" % [d, t, c, zero]
	var m: String
	if c == zero: m = a
	elif c == one: m = b
	elif a == zero and b == zero: m = zero
	elif a == zero: m = "%s * %s" % [b, c]
	else: m = "mix(%s, %s, clamp(%s, 0.0, 1.0))" % [a, b, c]
	var r := "%s %s %s" % [d, "-" if minus else "+", m]
	if d == zero: r = "-(%s)" % m if minus else m
	if bias: r = "(%s) %s" % [r, "+ 0.5" if bias == 1 else "- 0.5"]
	if scale: r = "(%s) * %s" % [r, ["1.0", "2.0", "4.0", "0.5"][scale]]
	return "clamp(%s, 0.0, 1.0)" % r if clamps else r


static func _wide(x: String, color: bool) -> String:
	return "(%s)" % x if color else "vec3(%s)" % x


static func _alpha_test(v: int) -> String:
	var one := func(op: int, r: int) -> String:
		var x := str(r / 255.0).pad_decimals(4)
		match op:
			0: return "false"
			1: return "c.a < %s" % x
			2: return "abs(c.a - %s) < 0.002" % x
			3: return "c.a <= %s" % x
			4: return "c.a > %s" % x
			5: return "abs(c.a - %s) >= 0.002" % x
			6: return "c.a >= %s" % x
		return "true"
	var a: String = one.call(v >> 16 & 7, v & 255); var b: String = one.call(v >> 19 & 7, v >> 8 & 255)
	match v >> 22 & 3:
		0:
			if a == "true": return b
			if b == "true": return a
			return "%s && %s" % [a, b]
		1: return "true" if a == "true" or b == "true" else a if b == "false" else b if a == "false" else "%s || %s" % [a, b]
		2: return "(%s) != (%s)" % [a, b]
	return "(%s) == (%s)" % [a, b]
