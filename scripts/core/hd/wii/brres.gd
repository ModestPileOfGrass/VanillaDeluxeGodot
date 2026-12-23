extends RefCounted
## Reads a Wii model file (BRRES): models (MDL0), pictures (TEX0, PLT0) and animations (CHR0 bones, PAT0 picture swaps,
## SRT0 picture movement, CLR0 colours, VIS0 shown or hidden, SHP0 shapes). Versions used by Wii games from 2006 to 2010
## (MDL0 8 to 11). Written from public descriptions of the format. No engine nodes in here: safe on worker threads.

const Gx := preload("gx_texture.gd")
const Model := preload("model_data.gd")
const Clip := preload("clip.gd")
const Tev := preload("tev.gd")

var b: PackedByteArray      # the file
var w: PackedByteArray      # the same with every 4 bytes turned around: decode_u32, decode_s32, decode_float read it
var files := {}             # kind ("MDL0" ...) -> {name: offset}
var others: Array = []      # further BRRES files that are searched for pictures (shared texture files)
var _images := {}
var _lock := Mutex.new()


static func open(data: PackedByteArray) -> RefCounted:
	if data.size() < 0x20 or data.slice(0, 4).get_string_from_ascii() != "bres": return null
	var r = load("res://scripts/core/hd/wii/brres.gd").new()
	r.b = data
	if data.size() & 3: r.b.resize((data.size() + 3) & ~3)
	r.w = r.b.duplicate()
	r.w.bswap32()
	r._list(r._u16(12))
	return r


func _u16(o: int) -> int: return b[o] << 8 | b[o + 1]
func _s16(o: int) -> int:
	var v := b[o] << 8 | b[o + 1]
	return v - 65536 if v & 0x8000 else v
func _u32(o: int) -> int: return w.decode_u32(o)
func _s32(o: int) -> int: return w.decode_s32(o)
func _f(o: int) -> float: return w.decode_float(o)
func _v3(o: int) -> Vector3: return Vector3(w.decode_float(o), w.decode_float(o + 4), w.decode_float(o + 8))


func _str(o: int) -> String:
	var e := b.find(0, o)
	return b.slice(o, e).get_string_from_ascii() if e > o else ""


## Entries of an index group: [[name, offset], ...]
func _group(g: int) -> Array:
	var out := []
	for i in range(1, _u32(g + 4) + 1):
		var e := g + 8 + 16 * i
		out.append([_str(g + _u32(e + 8)), g + _u32(e + 12)])
	return out


func _list(root: int) -> void:
	for dir in _group(root + 8):
		for e in _group(dir[1]):
			if e[1] + 8 > b.size(): continue
			var kind := b.slice(e[1], e[1] + 4).get_string_from_ascii()
			if not files.has(kind): files[kind] = {}
			files[kind][e[0]] = e[1]


func names(kind: String) -> Array:
	return files.get(kind, {}).keys()


# ---------------------------------------------------------------- pictures

func has_image(n: String) -> bool:
	return files.get("TEX0", {}).has(n)


## Picture with its palette (palette name only matters for the colour index formats).
func image(n: String, pal := "") -> Image:
	var key := n + "|" + pal
	_lock.lock()
	var got = _images.get(key)
	_lock.unlock()
	if got != null: return got
	var img: Image = null
	if has_image(n):
		var o: int = files.TEX0[n]
		var fmt := _u32(o + 0x20)
		var colors := PackedInt32Array()
		if fmt in [Gx.C4, Gx.C8, Gx.C14]: colors = _palette(pal if pal != "" else n)
		img = Gx.decode(b, o + _u32(o + 0x10), _u16(o + 0x1c), _u16(o + 0x1e), fmt, colors)
	else:
		for r in others:
			if r.has_image(n):
				img = r.image(n, pal)
				break
	_lock.lock()
	_images[key] = img
	_lock.unlock()
	return img


func _palette(n: String) -> PackedInt32Array:
	var all: Dictionary = files.get("PLT0", {})
	var out: PackedInt32Array
	if all.has(n):
		var o: int = all[n]
		out = Gx.palette(b, o + _u32(o + 0x10), _u16(o + 0x1c), _u32(o + 0x18))
	out.resize(maxi(out.size(), 256))
	return out


# ---------------------------------------------------------------- models

func model(n: String) -> Model:
	if not files.get("MDL0", {}).has(n): return null
	var o: int = files.MDL0[n]
	var version := _u32(o + 8)
	var count := 14 if version >= 10 else 11
	var sec := []
	for i in count:
		var at := _s32(o + 0x10 + 4 * i)
		sec.append([] if at == 0 else _group(o + at))
	if count == 11:                       # no fur, no user data in old files
		sec.insert(6, []); sec.insert(6, [])
	var info := o + 0x10 + 4 * count + 4
	var m := Model.new()
	m.name = n
	m.source = "wii"
	m.texture_source = self
	var uv_mode := _u32(info + 0xc)
	m.scale_rule = [Model.SCALE_PLAIN, Model.SCALE_SOFT, Model.SCALE_MAYA][clampi(_u32(info + 8), 0, 2)]
	var node_bone := _bones(m, sec[1], info)
	var mats := []                        # by index: section entry
	for e in sec[8]: mats.append(e)
	var tevs := {}
	for e in sec[9]: tevs[e[1]] = true
	for e in mats: m.materials.append(_material(e[0], e[1], version, uv_mode))
	# drawing orders: which object with which material
	var weights := {}                     # node -> [bone, weight, ...]
	var draws := []
	for e in sec[0]: _commands(e[0], e[1], node_bone, weights, draws)
	var arrays := {"pos": {}, "nrm": {}, "col": {}, "uv": {}}
	for e in sec[2]: arrays.pos[_u32(e[1] + 0x10)] = e[1]
	for e in sec[3]: arrays.nrm[_u32(e[1] + 0x10)] = e[1]
	for e in sec[4]: arrays.col[_u32(e[1] + 0x10)] = e[1]
	for e in sec[5]: arrays.uv[_u32(e[1] + 0x10)] = e[1]
	var cache := {}
	for d in draws:
		if d.object >= sec[10].size() or d.material >= m.materials.size(): continue
		var at: int = sec[10][d.object][1]
		if _u32(at + 0x34) & 2: continue  # switched off
		var s := _object(at, version, m, node_bone, weights, arrays, cache)
		if s.is_empty(): continue
		s.name = sec[10][d.object][0]
		s.material = d.material
		s.bone = d.bone
		s.order = d.order
		s.soft = d.soft
		m.materials[d.material].soft = m.materials[d.material].soft or d.soft
		m.surfaces.append(s)
	return m


# Bones in file order (parents first). Returns node number -> bone number.
func _bones(m: Model, list: Array, info: int) -> PackedInt32Array:
	var number := {}
	for i in list.size(): number[list[i][1]] = i
	var node_bone := PackedInt32Array()
	node_bone.resize(maxi(_u32(info + 0x1c), list.size()))
	node_bone.fill(-1)
	for i in list.size():
		var at: int = list[i][1]
		var flags := _u32(at + 0x14)
		m.bone_name.append(list[i][0])
		var up := _s32(at + 0x5c)
		m.bone_parent.append(number.get(at + up, -1) if up else -1)
		m.bone_scale.append(Vector3.ONE if flags & 8 and flags & 1 else _v3(at + 0x20))
		m.bone_rot.append(_v3(at + 0x2c))
		m.bone_pos.append(_v3(at + 0x38))
		m.bone_quat.append(null)
		m.bone_comp.append(1 if flags & 0x20 else 0)
		m.bone_shown.append(1 if flags & 0x100 else 0)
		var bill := _u32(at + 0x18)
		m.bone_billboard.append(0 if bill == 0 else 2 if bill >= 5 else 1)
		m.bind.append(_mtx(at + 0x70))
		m.bind_inv.append(_mtx(at + 0xa0))
		var node := _u32(at + 0x10)
		if node < node_bone.size(): node_bone[node] = i
	return node_bone


func _mtx(o: int) -> Transform3D:
	return Transform3D(Vector3(_f(o), _f(o + 16), _f(o + 32)), Vector3(_f(o + 4), _f(o + 20), _f(o + 36)),
		Vector3(_f(o + 8), _f(o + 24), _f(o + 40)), Vector3(_f(o + 12), _f(o + 28), _f(o + 44)))


func _commands(kind: String, o: int, node_bone: PackedInt32Array, weights: Dictionary, draws: Array) -> void:
	while o < b.size():
		match b[o]:
			0: o += 1
			1: return
			2: o += 5                     # bone hierarchy, known from the bones
			3:                            # node made of several others
				var n := b[o + 3]
				var mix := []
				for i in n:
					var from := _u16(o + 4 + 6 * i)
					var f := b.slice(o + 6 + 6 * i, o + 10 + 6 * i)
					f.bswap32()
					var part := f.decode_float(0)
					if weights.has(from):
						for k in range(0, weights[from].size(), 2):
							mix.append_array([weights[from][k], weights[from][k + 1] * part])
					elif node_bone[from] >= 0: mix.append_array([node_bone[from], part])
				weights[_u16(o + 1)] = mix
				o += 4 + 6 * n
			4:
				draws.append({"material": _u16(o + 1), "object": _u16(o + 3), "bone": _u16(o + 5), "order": b[o + 7],
					"soft": kind == "DrawXlu"})
				o += 8
			5: o += 5                     # node = one bone, known
			6:
				var from := _u16(o + 3)
				if weights.has(from): weights[_u16(o + 1)] = weights[from]
				o += 5
			_:
				push_warning("brres: unknown draw command %d" % b[o])
				return


## All values of a vertex array as engine arrays.
func _array(o: int, kind: String, cache: Dictionary):
	if cache.has(o): return cache[o]
	var out
	var at := o + _u32(o + 8)
	if kind == "col":
		var n := _u16(o + 0x1e); var fmt := _u32(o + 0x18)
		var cols := PackedColorArray()
		cols.resize(n)
		for i in n:
			match fmt:
				0:
					var v := Gx.rgb565(_u16(at + 2 * i))
					cols[i] = Color8(v & 255, v >> 8 & 255, v >> 16 & 255)
				1: cols[i] = Color8(b[at + 3 * i], b[at + 3 * i + 1], b[at + 3 * i + 2])
				2: cols[i] = Color8(b[at + 4 * i], b[at + 4 * i + 1], b[at + 4 * i + 2])
				3:
					var v := _u16(at + 2 * i)
					cols[i] = Color8((v >> 12) * 17, (v >> 8 & 15) * 17, (v >> 4 & 15) * 17, (v & 15) * 17)
				4:
					var v := b[at + 3 * i] << 16 | b[at + 3 * i + 1] << 8 | b[at + 3 * i + 2]
					cols[i] = Color((v >> 18) / 63.0, (v >> 12 & 63) / 63.0, (v >> 6 & 63) / 63.0, (v & 63) / 63.0)
				_: cols[i] = Color8(b[at + 4 * i], b[at + 4 * i + 1], b[at + 4 * i + 2], b[at + 4 * i + 3])
		out = cols
	else:
		var comp := _u32(o + 0x14); var fmt := _u32(o + 0x18); var div := b[o + 0x1c]; var n := _u16(o + 0x1e)
		var per := 2
		if kind == "pos": per = 3 if comp == 1 else 2
		elif kind == "nrm": per = [3, 9, 3][mini(comp, 2)]
		elif kind == "uv": per = 2 if comp == 1 else 1
		if kind == "nrm": div = 6 if fmt < 2 else 14
		var num := PackedFloat32Array()
		num.resize(n * per)
		if fmt == 4:
			for i in n * per: num[i] = w.decode_float(at + 4 * i)
		else:
			var f := 1.0 / (1 << div)
			for i in n * per:
				match fmt:
					0: num[i] = b[at + i] * f
					1: num[i] = b.decode_s8(at + i) * f
					2: num[i] = _u16(at + 2 * i) * f
					3: num[i] = _s16(at + 2 * i) * f
		if kind == "uv":
			var uv := PackedVector2Array()
			uv.resize(n)
			for i in n: uv[i] = Vector2(num[i * per], num[i * per + 1] if per == 2 else 0.0)
			out = uv
		else:
			var vec := PackedVector3Array()
			vec.resize(n)
			for i in n: vec[i] = Vector3(num[i * per], num[i * per + 1], num[i * per + 2] if per >= 3 else 0.0)
			out = vec
	cache[o] = out
	return out


func _object(o: int, version: int, m: Model, node_bone: PackedInt32Array, weights: Dictionary, arrays: Dictionary,
		cache: Dictionary) -> Dictionary:
	var lo := _u32(o + 0xc); var hi := _u32(o + 0x10)
	var single := _s32(o + 8)
	# index sizes of every part of a corner, in the order of the hardware: 0 none, 1 direct, 2 one byte, 3 two bytes
	var skip := 0                         # matrix numbers for textures
	for i in range(1, 9): skip += lo >> i & 1
	var kind_pos := lo >> 9 & 3; var kind_nrm := lo >> 11 & 3
	var kind_col := [lo >> 13 & 3, lo >> 15 & 3]
	if kind_pos < 2:
		push_warning("brres: %s has positions inside the list, not supported" % m.name)
		return {}
	var pos: PackedVector3Array = _array(arrays.pos[_s16(o + 0x48)], "pos", cache)
	var nrm: PackedVector3Array
	var per_nrm := 1
	if kind_nrm >= 2:
		var no: int = arrays.nrm[_s16(o + 0x4a)]
		nrm = _array(no, "nrm", cache)
		if _u32(no + 0x14) == 2: per_nrm = 3
	var cols := []
	for i in 2:
		var id := _s16(o + 0x4c + 2 * i)
		cols.append(_array(arrays.col[id], "col", cache) if kind_col[i] >= 2 and arrays.col.has(id) else null)
	var uvs := []; var kind_uv := []
	for i in 8:
		var id := _s16(o + 0x50 + 2 * i)
		var k := hi >> (2 * i) & 3
		kind_uv.append(k)
		uvs.append(_array(arrays.uv[id], "uv", cache) if k >= 2 and arrays.uv.has(id) else null)
	# size of one corner
	var size := (lo & 1) + skip + kind_pos - 1 + (maxi(kind_nrm - 1, 0)) * per_nrm
	for k in kind_col + kind_uv:
		if k == 1:
			push_warning("brres: %s has direct colours or picture positions, not supported" % m.name)
			return {}
		size += maxi(k - 1, 0)
	var out_pos := PackedVector3Array(); var out_nrm := PackedVector3Array()
	var out_col := PackedColorArray(); var out_col2 := PackedColorArray()
	var out_uv := []; var used := PackedInt32Array()
	for i in 8:
		if uvs[i] != null:
			used.append(i)
			out_uv.append(PackedVector2Array())
	var out_b := PackedByteArray(); var out_w := PackedByteArray()
	var idx := PackedInt32Array()
	var slots := PackedInt32Array(); slots.resize(64); slots.fill(single)
	var influence := {}                   # node -> [Transform3D or null, bones bytes, weights bytes]
	var seen := {}                        # node -> {corner bytes: number}
	var p := o + 0x24 + _u32(o + 0x2c)
	var end := p + _u32(o + 0x28)
	var corner := PackedInt32Array()
	while p < end:
		var op := b[p]
		p += 1
		if op == 0: continue
		if op & 0x80 == 0:
			match op:
				0x20:
					slots[(_u16(p + 2) & 0xfff) / 12] = _u16(p)
					p += 4
				0x28, 0x30, 0x38: p += 4
				0x08: p += 5
				0x10: p += 4 + 4 * (_u16(p) + 1)
				0x61: p += 4
				_:
					push_warning("brres: %s has an unknown drawing byte %02x" % [m.name, op])
					return {}
			continue
		var n := _u16(p)
		p += 2
		corner.resize(n)
		for i in n:
			var node := slots[b[p] / 3] if lo & 1 else single
			var key := b.slice(p + (lo & 1) + skip, p + size)
			if not seen.has(node): seen[node] = {}
			var had = seen[node].get(key)
			if had != null:
				corner[i] = had
				p += size
				continue
			var number := out_pos.size()
			seen[node][key] = number
			corner[i] = number
			if not influence.has(node): influence[node] = _influence(node, m, node_bone, weights)
			var inf: Array = influence[node]
			var q := p + (lo & 1) + skip
			p += size
			var v: Vector3
			if kind_pos == 2: v = pos[b[q]]; q += 1
			else: v = pos[b[q] << 8 | b[q + 1]]; q += 2
			var nv := Vector3.ZERO
			if kind_nrm == 2: nv = nrm[b[q]]; q += per_nrm
			elif kind_nrm == 3: nv = nrm[b[q] << 8 | b[q + 1]]; q += 2 * per_nrm
			if inf[0] != null:
				v = inf[0] * v
				nv = (inf[0] as Transform3D).basis * nv
			out_pos.append(v)
			out_nrm.append(nv.normalized())
			for k in 2:
				if kind_col[k] == 0: continue
				var ci := b[q] if kind_col[k] == 2 else b[q] << 8 | b[q + 1]
				q += kind_col[k] - 1
				if cols[k] != null: (out_col if k == 0 else out_col2).append(cols[k][ci])
			for k in 8:
				if kind_uv[k] == 0: continue
				var ti := b[q] if kind_uv[k] == 2 else b[q] << 8 | b[q + 1]
				q += kind_uv[k] - 1
				if uvs[k] != null: out_uv[used.find(k)].append(uvs[k][ti])
			out_b.append_array(inf[1])
			out_w.append_array(inf[2])
		match op & 0xf8:                  # front faces are clockwise here and in the engine
			0x80:
				for i in range(0, n - 3, 4):
					idx.append_array([corner[i], corner[i + 1], corner[i + 2], corner[i], corner[i + 2], corner[i + 3]])
			0x90: idx.append_array(corner)
			0x98:
				for i in n - 2:
					var a := corner[i]; var c := corner[i + 1]; var d := corner[i + 2]
					if a == c or c == d or a == d: continue
					if i & 1: idx.append_array([c, a, d])
					else: idx.append_array([a, c, d])
			0xa0:
				for i in range(1, n - 1): idx.append_array([corner[0], corner[i], corner[i + 1]])
	if idx.is_empty(): return {}
	return {"pos": out_pos, "nrm": out_nrm if kind_nrm >= 2 else PackedVector3Array(), "col": out_col, "col2": out_col2,
		"uv": out_uv, "uv_set": used, "bones": out_b, "weights": out_w, "idx": idx}


func _influence(node: int, m: Model, node_bone: PackedInt32Array, weights: Dictionary) -> Array:
	var bones := PackedByteArray([0, 0, 0, 0]); var ws := PackedByteArray([255, 0, 0, 0])
	if not weights.has(node) or weights[node].is_empty():
		var one := node_bone[node] if node >= 0 and node < node_bone.size() else 0
		one = maxi(one, 0)
		bones[0] = one
		return [m.bind[one], bones, ws]
	var sum := {}
	var mix: Array = weights[node]
	for i in range(0, mix.size(), 2): sum[mix[i]] = sum.get(mix[i], 0.0) + mix[i + 1]
	var order := sum.keys()
	order.sort_custom(func(x, y): return sum[x] > sum[y])
	var total := 0.0
	for i in mini(4, order.size()): total += sum[order[i]]
	var left := 255
	for i in range(mini(4, order.size()) - 1, -1, -1):
		bones[i] = order[i]
		var v := left if i == 0 else roundi(sum[order[i]] / total * 255.0)
		ws[i] = v
		left -= v
	return [null, bones, ws]


# ---------------------------------------------------------------- materials

func _material(n: String, o: int, version: int, uv_mode: int) -> Dictionary:
	var old := version < 10
	var regs := {}                        # hardware registers the material sets
	var dl := _u32(o + (0x38 if old else 0x3c))
	if dl: _registers(o + dl, 0x180, regs)
	var tev := o + _s32(o + 0x28)
	var stages := b[tev + 0xc]
	_registers(tev + 0x20, _u32(tev) - 0x20, regs)
	var layers := []
	var count := _u32(o + 0x2c)
	var first := o + _u32(o + 0x30)
	var base := o + 0x1a8                 # picture matrices and light channels
	if count and first - o - 0x418 in [-4, 0, 4]: base = first - 0x418 + 0x1a8
	for i in count:
		var l := first + 0x34 * i
		var s := base + 8 + 20 * i
		var c := base + 8 + 160 + 52 * i
		layers.append({"texture": _str(l + _u32(l)) if _u32(l) else "", "palette": _str(l + _u32(l + 4)) if _u32(l + 4) else "",
			"map": _u32(l + 0x10), "wrap": [_u32(l + 0x18), _u32(l + 0x1c)], "linear": _u32(l + 0x24) != 0,
			"scale": Vector2(_f(s), _f(s + 4)), "turn": _f(s + 8), "move": Vector2(_f(s + 12), _f(s + 16)), "mode": b[c + 2]})
	var light := []
	for i in 2:
		var c := base + 8 + 160 + 416 + 20 * i
		light.append({"flags": _u32(c), "mat": Color8(b[c + 4], b[c + 5], b[c + 6], b[c + 7]),
			"amb": Color8(b[c + 8], b[c + 9], b[c + 10], b[c + 11]), "ctrl": _u32(c + 12), "ctrl_a": _u32(c + 16)})
	return Tev.material(n, {"cull": _u32(o + 0x18), "soft": _u32(o + 0x10) & 0x80000000 != 0, "texgens": b[o + 0x14],
		"lights": b[o + 0x15], "stages": stages, "layers": layers, "light": light, "uv_mode": uv_mode}, regs)


# Register writes of a display list: BP n -> regs[n] (colours of the second bank at n + 0x100), XF a -> regs[0x10000 + a]
func _registers(p: int, size: int, regs: Dictionary) -> void:
	var mask := 0xffffff
	var end := mini(p + size, b.size() - 5)
	while p < end:
		match b[p]:
			0x61:
				var v := b[p + 2] << 16 | b[p + 3] << 8 | b[p + 4]
				var r := b[p + 1]
				if r == 0xfe: mask = v
				else:
					if r >= 0xe0 and r <= 0xe7 and v & 0x800000: r += 0x100
					regs[r] = regs.get(r, 0) & ~mask | v & mask
					mask = 0xffffff
				p += 5
			0x10:
				var n := _u16(p + 1) + 1
				var a := _u16(p + 3)
				for i in n: regs[0x10000 + a + i] = _u16(p + 5 + 4 * i) << 16 | _u16(p + 7 + 4 * i)
				p += 5 + 4 * n
			0x08: p += 6
			0: p += 1
			_: return


# ---------------------------------------------------------------- animations

## Every animation in this file, by name. The parts for bones, pictures and so on with the same name become one clip.
func clips() -> Dictionary:
	var out := {}
	for kind in ["CHR0", "PAT0", "SRT0", "CLR0", "VIS0"]:
		for n in files.get(kind, {}):
			if not out.has(n): out[n] = {}
			out[n][kind] = files[kind][n]
	return out


## Reads one animation. parts = the entry of clips().
func clip(n: String, parts: Dictionary) -> Clip:
	var c := Clip.new()
	c.name = n
	for kind in parts:
		var o: int = parts[kind]
		var version := _u32(o + 8)
		var h: int                        # offset of the frame count
		match kind:
			"CHR0": h = 0x20 if version >= 5 else 0x1c
			"PAT0": h = 0x30 if version >= 4 else 0x2c
			"SRT0": h = 0x20 if version >= 5 else 0x1c
			_: h = 0x20 if version >= 4 else 0x1c
		var length := _u16(o + h)
		if kind == "CHR0" or c.frames <= 1: c.frames = maxi(c.frames, length)
		var loop_at := h + (8 if kind in ["PAT0", "SRT0"] else 4)
		if _u32(o + loop_at): c.loop = true
		var data := _group(o + _u32(o + 0x10))
		match kind:
			"CHR0": for e in data: c.bones[e[0]] = _bone_curves(e[1], length)
			"PAT0": for e in data: c.textures[e[0]] = _swaps(o, e[1])
			"SRT0": for e in data: c.tex_moves[e[0]] = _moves(e[1])
			"CLR0": for e in data: c.colors[e[0]] = _color_curves(e[1], length)
			"VIS0": for e in data: c.shown[e[0]] = _shown(e[1], length)
	return c


func _bone_curves(e: int, length: int) -> Array:
	var f := _u32(e + 4)
	var out := [null, null, null, null, null, null, null, null, null]
	var p := e + 8
	var formats := [f >> 25 & 3, f >> 27 & 7, f >> 30 & 3]
	for part in 3:                        # scale, turn, place
		var exists := f >> (22 + part) & 1
		if not exists:
			if f >> (7 + part) & 1: continue  # as in the model
			for k in 3: out[part * 3 + k] = [Clip.FIXED, 1.0 if part == 0 else 0.0]
			continue
		var same := f >> (4 + part) & 1   # one value for x, y and z
		for k in (1 if same else 3):
			var fixed := f >> (13 + part * 3 + k) & 1
			out[part * 3 + k] = [Clip.FIXED, _f(p)] if fixed else _curve(e + _u32(p), formats[part], length)
			p += 4
		if same:
			out[part * 3 + 1] = out[part * 3]
			out[part * 3 + 2] = out[part * 3]
	return out


func _curve(o: int, format: int, length := 0) -> Array:
	var fr := PackedFloat32Array(); var va := PackedFloat32Array(); var sl := PackedFloat32Array()
	if format <= 3:
		var n := _u16(o)
		fr.resize(n); va.resize(n); sl.resize(n)
		match format:
			1:
				var step := _f(o + 8); var low := _f(o + 12)
				for i in n:
					var v := _u32(o + 16 + 4 * i)
					fr[i] = v >> 24
					va[i] = (v >> 12 & 0xfff) * step + low
					var s := v & 0xfff
					sl[i] = (s - 4096 if s & 0x800 else s) / 32.0
			2:
				var step := _f(o + 8); var low := _f(o + 12)
				for i in n:
					var q := o + 16 + 6 * i
					fr[i] = _s16(q) / 32.0
					va[i] = _u16(q + 2) * step + low
					sl[i] = _s16(q + 4) / 256.0
			3:
				for i in n:
					var q := o + 8 + 12 * i
					fr[i] = _f(q); va[i] = _f(q + 4); sl[i] = _f(q + 8)
			_: return [Clip.FIXED, _f(o)]
		return [Clip.KEYS, fr, va, sl]
	return [Clip.EVERY, _every(o, format, length)]


# Formats with one value per frame, frames 0 .. length.
func _every(o: int, format: int, length: int) -> PackedFloat32Array:
	var va := PackedFloat32Array()
	va.resize(length + 1)
	match format:
		4: for i in length + 1: va[i] = b[mini(o + 8 + i, b.size() - 1)] * _f(o) + _f(o + 4)
		5: for i in length + 1: va[i] = _u16(mini(o + 8 + 2 * i, b.size() - 2)) * _f(o) + _f(o + 4)
		6: for i in length + 1: va[i] = _f(mini(o + 4 * i, b.size() - 4))
	return va


# SRT0 curves always are frame, value, slope
func _key_curve(o: int) -> Array:
	return _curve(o, 3)


func _swaps(file: int, e: int) -> Dictionary:
	var out := {}
	var flags := _u32(e + 4)
	var texs := file + _u32(file + 0x14); var pals := file + _u32(file + 0x18)
	var p := e + 8
	for i in 8:
		var f := flags >> (4 * i) & 15
		if f & 1 == 0: continue
		var list := []
		if f & 2: list.append([0.0, _u16(p), _u16(p + 2)])
		else:
			var t := e + _u32(p)
			for k in _u16(t): list.append([_f(t + 8 + 8 * k), _u16(t + 12 + 8 * k), _u16(t + 14 + 8 * k)])
		p += 4
		for k in list:
			k[1] = _str(texs + _u32(texs + 4 * k[1])) if f & 4 else ""
			k[2] = _str(pals + _u32(pals + 4 * k[2])) if f & 8 else ""
		out[i] = list
	return out


func _moves(e: int) -> Dictionary:
	var out := {}
	var which := _u32(e + 4)
	var p := e + 12
	for i in 8:
		if which >> i & 1 == 0: continue
		var t := e + _u32(p)
		p += 4
		var f := _u32(t)
		var q := t + 4
		var c := [null, null, null, null, null]
		if f & 2 == 0:
			for k in (1 if f & 16 else 2):
				c[k] = [Clip.FIXED, _f(q)] if f >> (5 + k) & 1 else _key_curve(q + _u32(q))
				q += 4
			if f & 16: c[1] = c[0]
		else: c[0] = [Clip.FIXED, 1.0]; c[1] = [Clip.FIXED, 1.0]
		if f & 4 == 0:
			c[2] = [Clip.FIXED, _f(q)] if f >> 7 & 1 else _key_curve(q + _u32(q))
			q += 4
		else: c[2] = [Clip.FIXED, 0.0]
		if f & 8 == 0:
			for k in 2:
				c[3 + k] = [Clip.FIXED, _f(q)] if f >> (8 + k) & 1 else _key_curve(q + _u32(q))
				q += 4
		else: c[3] = [Clip.FIXED, 0.0]; c[4] = [Clip.FIXED, 0.0]
		out[i] = c
	return out


const COLOR_TARGETS := ["mat0", "mat1", "amb0", "amb1", "c0", "c1", "c2", "k0", "k1", "k2", "k3"]


func _color_curves(e: int, length: int) -> Dictionary:
	var out := {}
	var flags := _u32(e + 4)
	var p := e + 8
	for i in 11:
		var f := flags >> (2 * i) & 3
		if f & 1 == 0: continue
		var vals := PackedColorArray()
		if f & 2: vals.append(Color8(b[p + 4], b[p + 5], b[p + 6], b[p + 7]))
		else:
			var t := p + 4 + _u32(p + 4)
			for k in length + 1:
				var q := mini(t + 4 * k, b.size() - 4)
				vals.append(Color8(b[q], b[q + 1], b[q + 2], b[q + 3]))
		out[COLOR_TARGETS[i]] = {"mask": Color8(b[p], b[p + 1], b[p + 2], b[p + 3]), "values": vals}  # mask 1 = keeps the model's
		p += 8
	return out


func _shown(e: int, length: int) -> PackedByteArray:
	var out := PackedByteArray()
	var f := _u32(e + 4)
	out.resize(length + 1)
	for i in length + 1:
		if f & 2: out[i] = f & 1
		else:
			var at := e + 8 + (i >> 5) * 4
			out[i] = _u32(at) >> (31 - (i & 31)) & 1 if at + 4 <= b.size() else 1
	return out


func model_names() -> Array: return names("MDL0")
