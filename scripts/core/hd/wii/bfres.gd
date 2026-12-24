extends RefCounted
## Reads a Wii U model file (BFRES, version 3): models (FMDL), pictures (FTEX), bone animations (FSKA), picture swaps
## (FTXP), shown or hidden parts (FVIS). Written from public descriptions of the format.
## Checked with files of version 3.0.0.1 (New Super Mario Bros. U). Newer ones (3.4 on) follow the descriptions only.

const Gx2 := preload("gx2_texture.gd")
const Model := preload("model_data.gd")
const Clip := preload("clip.gd")

enum { FMDL, FTEX, FSKA, FSHU, FSHU_COLOR, FSHU_SRT, FTXP, FVIS_BONE, FVIS_MAT, FSHA, FSCN, EMBEDDED }

var b: PackedByteArray
var w: PackedByteArray                    # every 4 bytes turned around
const OLD := 0x02000000                   # below: the players' animations. 10 lists, and animations without a head
var version := 0
var groups := []                          # 12 dictionaries name -> offset
var others: Array = []
var _images := {}
var _lock := Mutex.new()


static func open(data: PackedByteArray) -> RefCounted:
	if data.size() < 0x6c or data.slice(0, 4).get_string_from_ascii() != "FRES": return null
	if data[4] == 0x20: return null       # the Switch has another format under the same name
	var r = load("res://scripts/core/hd/wii/bfres.gd").new()
	r.b = data
	if data.size() & 3: r.b.resize((data.size() + 3) & ~3)
	r.w = r.b.duplicate()
	r.w.bswap32()
	r.version = r._u32(4)
	for i in 12: r.groups.append(r._dict(0x20 + 4 * i) if i < 10 or r.version >= OLD else {})
	return r


func _u16(o: int) -> int: return b[o] << 8 | b[o + 1]
func _s16(o: int) -> int:
	var v := b[o] << 8 | b[o + 1]
	return v - 65536 if v & 0x8000 else v
func _u32(o: int) -> int: return w.decode_u32(o)
func _s32(o: int) -> int: return w.decode_s32(o)
func _f(o: int) -> float: return w.decode_float(o)
func _to(o: int) -> int:                  # all offsets count from the place they are written at
	var v := w.decode_s32(o)
	return o + v if v else 0
func _name(o: int) -> String:
	var at := _to(o)
	if at <= 0 or at >= b.size(): return ""
	return b.slice(at, b.find(0, at)).get_string_from_utf8()


func _dict(o: int) -> Dictionary:
	var out := {}
	var g := _to(o)
	if g == 0: return out
	for i in range(1, _s32(g + 4) + 1):
		var e := g + 8 + 16 * i
		out[_name(e + 8)] = _to(e + 12)
	return out


func model_names() -> Array: return groups[FMDL].keys()


# ---------------------------------------------------------------- pictures

func has_image(n: String) -> bool: return groups[FTEX].has(n)


func image(n: String, _pal := "") -> Image:
	_lock.lock()
	var got = _images.get(n)
	_lock.unlock()
	if got != null: return got
	var img: Image = null
	if has_image(n):
		var o: int = groups[FTEX][n]
		var fmt := _u32(o + 0x18)
		var pitch := _u32(o + 0x40)
		img = Gx2.decode(b, _to(o + 0xb0), _u32(o + 8), _u32(o + 0xc), pitch, fmt, _u32(o + 0x34), _u32(o + 0x38), b.slice(o + 0x88, o + 0x8c))
	else:
		for r in others:
			if r.has_image(n): img = r.image(n); break
	_lock.lock()
	_images[n] = img
	_lock.unlock()
	return img


# ---------------------------------------------------------------- models

func model(n: String) -> Model:
	if not groups[FMDL].has(n): return null
	var o: int = groups[FMDL][n]
	var m := Model.new()
	m.name = n
	m.source = "wiiu"
	m.texture_source = self
	var skin := _skeleton(m, _to(o + 0xc))
	var mats := _dict(o + 0x18)
	var by_place := {}
	for k in mats: by_place[mats[k]] = k
	var list := mats.keys()
	list.sort_custom(func(x, y): return _u16(mats[x] + 0xc) < _u16(mats[y] + 0xc))
	for k in list: m.materials.append(_material(k, mats[k]))
	var shapes := _dict(o + 0x14)
	var names := shapes.keys()
	names.sort_custom(func(x, y): return _u16(shapes[x] + 0xc) < _u16(shapes[y] + 0xc))
	for k in names:
		var s := _shape(shapes[k], m, skin)
		if s.is_empty(): continue
		s.name = k
		m.surfaces.append(s)
	return m


# Bones; returns {"list": matrix number -> bone, "smooth": how many of them blend}
func _skeleton(m: Model, o: int) -> Dictionary:
	var flags := _u32(o + 4)
	m.scale_rule = Model.SCALE_MAYA if flags >> 8 & 3 == 2 else Model.SCALE_SOFT if flags >> 8 & 3 == 3 else Model.SCALE_PLAIN
	var euler := flags & 0x1000 != 0
	var count := _u16(o + 8)
	var at := _to(o + 0x14)
	var size := 0x40                      # older files have a matrix behind every bone
	if count > 1 and _u16(at + 0x44) != 1 and _u16(at + 0x74) == 1: size = 0x70
	for i in count:
		var p := at + size * i
		m.bone_name.append(_name(p))
		var up := _u16(p + 6)
		m.bone_parent.append(-1 if up == 0xffff else up)
		var f := _u32(p + 0x10)
		m.bone_scale.append(Vector3(_f(p + 0x14), _f(p + 0x18), _f(p + 0x1c)))
		var r := Vector4(_f(p + 0x20), _f(p + 0x24), _f(p + 0x28), _f(p + 0x2c))
		m.bone_rot.append(Vector3(rad_to_deg(r.x), rad_to_deg(r.y), rad_to_deg(r.z)) if euler else Vector3.ZERO)
		m.bone_quat.append(null if euler else Quaternion(r.x, r.y, r.z, r.w).normalized())
		m.bone_pos.append(Vector3(_f(p + 0x30), _f(p + 0x34), _f(p + 0x38)))
		m.bone_comp.append(f >> 23 & 1)
		var bill := f >> 16 & 7
		m.bone_billboard.append(0 if bill < 2 else 2 if bill >= 6 else 1)
		m.bone_shown.append(f & 1)
	m.make_bind()
	var smooth := _u16(o + 0xa); var rigid := _u16(o + 0xc)
	var list := PackedInt32Array()
	var la := _to(o + 0x18)
	for i in smooth + rigid: list.append(_u16(la + 2 * i))
	return {"list": list, "smooth": smooth}


# One vertex attribute as floats, comps values per corner.
func _attribute(at: int, fmt: int, stride: int, count: int, comps: int) -> PackedFloat32Array:
	var out := PackedFloat32Array()
	out.resize(count * comps)
	var kind := fmt & 0xff
	var whole := fmt & 0x100; var minus := fmt & 0x200
	for i in count:
		var p := at + stride * i
		match kind:
			0x06, 0x0d, 0x11, 0x13:
				var have: int = {0x06: 1, 0x0d: 2, 0x11: 3, 0x13: 4}[kind]
				for k in mini(comps, have): out[i * comps + k] = _loose_f(p + 4 * k)
			0x03, 0x08, 0x0f:
				var have: int = {0x03: 1, 0x08: 2, 0x0f: 4}[kind]
				for k in mini(comps, have): out[i * comps + k] = _half(_u16(p + 2 * k))
			0x02, 0x07, 0x0e:
				var have: int = {0x02: 1, 0x07: 2, 0x0e: 4}[kind]
				for k in mini(comps, have):
					if minus: out[i * comps + k] = maxf(_s16(p + 2 * k) / 32767.0, -1.0) if not whole else float(_s16(p + 2 * k))
					else: out[i * comps + k] = _u16(p + 2 * k) / (1.0 if whole else 65535.0)
			0x00, 0x04, 0x0a:
				var have: int = {0x00: 1, 0x04: 2, 0x0a: 4}[kind]
				for k in mini(comps, have):
					if minus: out[i * comps + k] = maxf(b.decode_s8(p + k) / 127.0, -1.0) if not whole else float(b.decode_s8(p + k))
					else: out[i * comps + k] = b[p + k] / (1.0 if whole else 255.0)
			0x0b:                          # 10 10 10 2, x in the low bits
				var v := b[p] << 24 | b[p + 1] << 16 | b[p + 2] << 8 | b[p + 3]
				for k in mini(comps, 3):
					var q := v >> (10 * k) & 0x3ff
					if minus: out[i * comps + k] = maxf((q - 1024 if q & 0x200 else q) / 511.0, -1.0)
					else: out[i * comps + k] = q / 1023.0
	return out


func _loose_f(o: int) -> float:
	if o & 3 == 0: return w.decode_float(o)
	var t := b.slice(o, o + 4)
	t.bswap32()
	return t.decode_float(0)


static func _half(v: int) -> float:
	var e := v >> 10 & 31; var m := v & 1023
	var f := m / 1024.0 * pow(2.0, -14) if e == 0 else (1.0 + m / 1024.0) * pow(2.0, e - 15) if e < 31 else 0.0
	return -f if v & 0x8000 else f


func _shape(o: int, m: Model, skin: Dictionary) -> Dictionary:
	var fv := _to(o + 0x20)
	var count := _u32(fv + 8)
	var attrs := {}
	var al := _to(fv + 0x10); var bl := _to(fv + 0x18)
	for i in b[fv + 4]:
		var a := al + 12 * i
		attrs[_name(a)] = {"buffer": bl + 0x18 * b[a + 4], "offset": _u16(a + 6), "format": _u32(a + 8)}
	var get := func(n: String, comps: int) -> PackedFloat32Array:
		if not attrs.has(n): return PackedFloat32Array()
		var x: Dictionary = attrs[n]
		return _attribute(_to(x.buffer + 0x14) + x.offset, x.format, _u16(x.buffer + 0xc), count, comps)
	var p: PackedFloat32Array = get.call("_p0", 3)
	if p.is_empty(): return {}
	var out := {"pos": PackedVector3Array(), "nrm": PackedVector3Array(), "col": PackedColorArray(), "col2": PackedColorArray(), "uv": [],
		"uv_set": PackedInt32Array(), "bones": PackedByteArray(), "weights": PackedByteArray(), "idx": PackedInt32Array(),
		"material": _u16(o + 0xe), "bone": _u16(o + 0x10), "order": 0, "soft": false}
	var kind := b[o + 0x16]               # corners follow: 0 the bone of the shape, 1 one bone each, more: a mix
	var one := _u16(o + 0x10)
	var ids: PackedFloat32Array = get.call("_i0", 4) if kind else PackedFloat32Array()
	var ws: PackedFloat32Array = get.call("_w0", 4) if kind > 1 else PackedFloat32Array()
	var n: PackedFloat32Array = get.call("_n0", 3)
	out.pos.resize(count); out.nrm.resize(count if n.size() else 0)
	out.bones.resize(count * 4); out.weights.resize(count * 4)
	var list: PackedInt32Array = skin.list
	for i in count:
		var v := Vector3(p[3 * i], p[3 * i + 1], p[3 * i + 2])
		var d := Vector3(n[3 * i], n[3 * i + 1], n[3 * i + 2]) if n.size() else Vector3.ZERO
		if kind <= 1:
			var bone := one
			var local := true             # corners of one bone are written in the bone's own space
			if kind == 1:
				var q := int(ids[4 * i])
				bone = list[q] if q < list.size() else 0
				local = q >= skin.smooth
			if local:
				v = m.bind[bone] * v
				d = m.bind[bone].basis * d
			out.bones[4 * i] = bone; out.weights[4 * i] = 255
		else:
			var left := 255
			var most := 0; var big := -1.0
			for k in mini(kind, 4):
				var q := int(ids[4 * i + k])
				var x := roundi(ws[4 * i + k] * 255.0) if ws.size() else (255 if k == 0 else 0)
				out.bones[4 * i + k] = list[q] if q < list.size() else 0
				out.weights[4 * i + k] = clampi(x, 0, 255)
				left -= x
				if x > big: big = x; most = k
			out.weights[4 * i + most] = clampi(out.weights[4 * i + most] + left, 0, 255)
		out.pos[i] = v
		if n.size(): out.nrm[i] = d.normalized()
	for k in 4:
		var u: PackedFloat32Array = get.call("_u%d" % k, 2)
		if u.is_empty(): continue
		var uv := PackedVector2Array()
		uv.resize(count)
		for i in count: uv[i] = Vector2(u[2 * i], u[2 * i + 1])
		out.uv.append(uv); out.uv_set.append(k)
	var c: PackedFloat32Array = get.call("_c0", 4)
	if c.size():
		out.col.resize(count)
		for i in count: out.col[i] = Color(c[4 * i], c[4 * i + 1], c[4 * i + 2], c[4 * i + 3])
	# the finest of the detail levels
	var lod := _to(o + 0x24)
	if _u32(lod) != 4: push_warning("bfres: %s is not made of triangles" % m.name); return {}
	var points := _u32(lod + 8); var form := _u32(lod + 4)
	var ib := _to(lod + 0x14); var skip := _u32(lod + 0x18)
	var at := _to(ib + 0x14)
	out.idx.resize(points)
	match form:
		4: for i in points: out.idx[i] = _u16(at + 2 * i) + skip
		9: for i in points: out.idx[i] = _u32(at + 4 * i) + skip
		0: for i in points: out.idx[i] = b.decode_u16(at + 2 * i) + skip
		_: for i in points: out.idx[i] = b.decode_u32(at + 4 * i) + skip
	for i in range(0, points - 2, 3):     # front faces are counter-clockwise there, clockwise in the engine
		var x: int = out.idx[i + 1]
		out.idx[i + 1] = out.idx[i + 2]; out.idx[i + 2] = x
	if out.material < m.materials.size():
		out.soft = m.materials[out.material].soft
		if out.col.size(): m.materials[out.material].corner_colors = true
	return out


# What a picture is for, by the name of its sampler (_a0 colour, _n0 normal ...) or, if that is missing, its own name.
static func _role(sampler: String, texture: String) -> String:
	for x in [["_a", "color"], ["_n", "normal"], ["_s", "shine"], ["_e", "glow"], ["_ao", "shade"], ["_b", "shade"]]:
		if sampler.begins_with(x[0]) and sampler.length() <= x[0].length() + 1: return x[1]
	var t := texture.to_lower()
	for x in [["_nrm", "normal"], ["_nml", "normal"], ["_spm", "shine"], ["_spc", "shine"], ["_emm", "glow"], ["_ao", "shade"], ["_alb", "color"], ["_col", "color"]]:
		if t.contains(x[0]): return x[1]
	return "color" if sampler == "" else ""


func _material(n: String, o: int) -> Dictionary:
	var texs := []
	var refs := _to(o + 0x28); var samplers := _to(o + 0x2c)
	for i in b[o + 0x10]:
		var tn := _name(refs + 8 * i)
		var sn := _name(samplers + 0x18 * i + 0x10) if i < b[o + 0x11] else ""
		var reg := _u32(samplers + 0x18 * i) if i < b[o + 0x11] else 0
		# clamp x in bits 0..2, y in 3..5: 0 repeat, 1 mirror, 2 stop at the edge
		texs.append({"name": tn, "palette": "", "role": _role(sn, tn), "wrap": [[1, 2, 0][mini(reg & 7, 2)], [1, 2, 0][mini(reg >> 3 & 7, 2)]]})
	var out := {"name": n, "kind": "gx2", "textures": texs, "soft": false, "cutout": false, "cull": 2, "alpha_ref": 0.5}
	# movement of the colour picture: "texmtx0" = way of counting, scale x y, turn, place x y
	var ps := _to(o + 0x34); var pd := _to(o + 0x3c)
	if version < 0x03040000 and ps and pd:
		for i in _u16(o + 0x12):
			var e := ps + 12 * i
			if b[e] != 0x1f or _name(e + 8) != "texmtx0": continue
			var x := pd + _u16(e + 2)
			out.move = [Vector2(_f(x + 4), _f(x + 8)), rad_to_deg(_f(x + 12)), Vector2(_f(x + 16), _f(x + 20)), _u32(x)]
	var rs := _to(o + 0x20)
	if rs:
		var mode := _u32(rs) & 3          # 1 solid, 2 with holes, 3 translucent
		out.soft = mode == 3
		out.cutout = mode == 2
		var poly := _u32(rs + 4)
		out.cull = [0, 1, 2, 3][poly & 3]
		var test := _u32(rs + 0xc)
		if test >> 3 & 1: out.cutout = not out.soft
		for t in texs:      # in the picture of an eyeball the alpha is the gloss of the iris, not a hole (Bowser)
			if t.role == "color" and t.name.to_lower().contains("eyeball"): out.cutout = false; out.soft = false
		var ref := _f(rs + 0x10)
		if ref > 0.0 and ref < 1.0: out.alpha_ref = ref
	return out


# ---------------------------------------------------------------- animations

func clips() -> Dictionary:
	var out := {}
	for k in [[FSKA, "FSKA"], [FTXP, "FTXP"], [FVIS_BONE, "values"]]:
		for n in groups[k[0]]:
			if not out.has(n): out[n] = {}
			out[n][k[1]] = groups[k[0]][n]
	return out


func clip(n: String, parts: Dictionary) -> Clip:
	var c := Clip.new()
	c.name = n
	if parts.has("FSKA"): _bones_clip(c, parts.FSKA)
	if parts.has("FTXP"): _swap_clip(c, parts.FTXP)
	if parts.has("values"): _shown_clip(c, parts["values"])
	return c


func _bones_clip(c: Clip, o: int) -> void:
	if version < OLD: o -= 0xc            # no mark and no names, the rest is the same
	var flags := _u32(o + 0xc)
	var new := version >= 0x03040000
	c.frames = maxi(_s32(o + 0x10) if new else _u16(o + 0x10), 1)
	c.loop = flags & 4 != 0
	var euler := flags & 0x1000 != 0
	var bones := _u16(o + 0x14) if new else _u16(o + 0x12)
	var at := _to(o + 0x20)
	for i in bones:
		var p := at + 0x18 * i
		var f := _u32(p)
		var name := _name(p + 4)
		var v := [[Clip.FIXED, 1.0], [Clip.FIXED, 1.0], [Clip.FIXED, 1.0], [Clip.FIXED, 0.0], [Clip.FIXED, 0.0], [Clip.FIXED, 0.0],
			[Clip.FIXED, 0.0], [Clip.FIXED, 0.0], [Clip.FIXED, 0.0]]
		var quat := [0.0, 0.0, 0.0, 1.0]
		var base := _to(p + 0x14)
		if base:
			if f & 8:
				for k in 3: v[k] = [Clip.FIXED, _f(base + 4 * k)]
				base += 12
			if f & 16:
				for k in 4: quat[k] = _f(base + 4 * k)
				base += 16
			if f & 32:
				for k in 3: v[6 + k] = [Clip.FIXED, _f(base + 4 * k)]
		var turn := [null, null, null, null]
		for k in b[p + 0xa]:
			var q := _to(p + 0x10) + (0x24 if new else 0x20) * k
			var values := _curve(q, c.frames + 1)
			match _u32(q + 4):
				0x04: v[0] = [Clip.EVERY, values]
				0x08: v[1] = [Clip.EVERY, values]
				0x0c: v[2] = [Clip.EVERY, values]
				0x10: v[6] = [Clip.EVERY, values]
				0x14: v[7] = [Clip.EVERY, values]
				0x18: v[8] = [Clip.EVERY, values]
				0x20: turn[0] = values
				0x24: turn[1] = values
				0x28: turn[2] = values
				0x2c: turn[3] = values
		if euler:
			for k in 3:
				if turn[k] == null: v[3 + k] = [Clip.FIXED, rad_to_deg(quat[k])]
				else:
					var deg: PackedFloat32Array = turn[k]
					for x in deg.size(): deg[x] = rad_to_deg(deg[x])
					v[3 + k] = [Clip.EVERY, deg]
		else:
			var all := PackedFloat32Array()
			for x in c.frames + 1:
				for k in 4: all.append(quat[k] if turn[k] == null else turn[k][x])
			c.quats[name] = all
		c.bones[name] = v


# Values of a curve at the frames 0 .. count-1.
func _curve(o: int, count: int) -> PackedFloat32Array:
	var flags := _u16(o); var keys := _u16(o + 2)
	var scale := _f(o + 0x10); var add := _f(o + 0x14)
	var new := version >= 0x03040000
	var fo := _to(o + (0x1c if new else 0x18)); var ko := _to(o + (0x20 if new else 0x1c))
	var frame := func(i: int) -> float:
		match flags & 3:
			0: return _f(fo + 4 * i)
			1: return _s16(fo + 2 * i) / 32.0
		return float(b[fo + i])
	var value := func(i: int) -> float:
		match flags >> 2 & 3:
			0: return _f(ko + 4 * i)
			1: return float(_s16(ko + 2 * i))
		return float(b.decode_s8(ko + i))
	var kind := flags >> 4 & 7
	var out := PackedFloat32Array()
	out.resize(count)
	if keys == 0: return out
	if kind == 4 or kind == 5:            # whole numbers, for picture swaps: 32, 16 or 8 bits, no scale
		var k := 0
		for i in count:
			while k < keys - 1 and frame.call(k + 1) <= i + 0.001: k += 1
			var n := clampi(i, 0, keys - 1) if kind == 5 else k
			out[i] = _s32(ko + 4 * n) if flags >> 2 & 3 == 0 else float(value.call(n))
		return out
	if kind in [2, 7]:                 # one value per frame
		var start := int(_f(o + 8))
		for i in count: out[i] = value.call(clampi(i - start, 0, keys - 1)) * scale + add
		return out
	var per: int = {0: 4, 1: 2}.get(kind, 1)
	var k := 0
	for i in count:
		while k < keys - 1 and frame.call(k + 1) <= i: k += 1
		var f0: float = frame.call(k)
		var t := 0.0
		if k < keys - 1 and i > f0: t = (i - f0) / (frame.call(k + 1) - f0)
		var x: float = value.call(k * per)
		if per == 4: x += t * (value.call(k * 4 + 1) + t * (value.call(k * 4 + 2) + t * value.call(k * 4 + 3)))
		elif per == 2: x += t * value.call(k * 2 + 1)
		out[i] = x * scale + add
	return out


func _swap_clip(c: Clip, o: int) -> void:
	if version >= 0x03040000: return      # another layout, no such file seen yet
	c.frames = maxi(c.frames, _u16(o + 0xe))
	c.loop = c.loop or _u16(o + 0xc) & 4 != 0
	var refs := _to(o + 0x30); var count := _u16(o + 0x10)
	var at := _to(o + 0x2c)
	for i in _u16(o + 0x12):
		var p := at + 0x1c * i
		var infos := _to(p + 0x10); var curves := _to(p + 0x14); var base := _to(p + 0x18)
		var out := {}
		for k in _u16(p):
			var e := infos + 8 * k
			var which := b.decode_s8(e)
			var list := []
			if which < 0 or which >= _u16(p + 2):
				var x := _u16(base + 2 * k) if base else 0
				if x < count: list.append([0.0, _name(refs + 8 * x), ""])
			else:
				var v := _curve(curves + 0x20 * which, c.frames + 1)
				var last := -1
				for f in v.size():
					var x := roundi(v[f])
					if x != last and x >= 0 and x < count: list.append([float(f), _name(refs + 8 * x), ""])
					last = x
			if not list.is_empty(): out[_name(e + 4)] = list    # by the name of the sampler, "_a0" is the colour
		c.textures[_name(p + 0xc)] = out


func _shown_clip(_c: Clip, _o: int) -> void:
	pass                                  # not read: the files seen so far have none
