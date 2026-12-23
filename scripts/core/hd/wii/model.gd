extends RefCounted
## A model ready to draw: one mesh, its materials and one table of poses, shared by every character that uses it.
## Get it from library.gd. Clips are worked out when first used (or ahead with prepare()).

const Data := preload("model_data.gd")
const Clip := preload("clip.gd")
const Tev := preload("tev.gd")
const Plain := preload("plain_material.gd")
const Gx2Material := preload("gx2_material.gd")

const ROWS := 256                 # rows per layer of the pose table
const REST := 0
const PIVOTS := 1
const VALUES := 2

var data: Data
var mesh: ArrayMesh
var materials: Array[ShaderMaterial] = []   # per surface
var parts := {}                   # clip name -> how to read it, see add_clips()
var bounds := AABB()              # over the rest pose; clips make it larger
var _clips := {}                  # clip name -> Clip
var _rows := {}                   # clip name -> [first pose row or -1, first value row or -1]
var _table := PackedFloat32Array()
var _width := 0
var _used := 0
var _layers := 0
var _texture: Texture2DArray
var _cells := {}                  # "material|layer", "material|target", "bone" -> cell of the value rows
var _defaults := PackedFloat32Array()
var _textures := {}               # "name|palette" -> Texture2D
var _variants := {}
var _built: Array[Dictionary] = []          # per material: result of the shader writer
var _samplers: Array[Dictionary] = []
static var _shaders := {}         # code -> Shader


## source: something with clips() and clip(name, parts), such as a brres.gd. Later ones do not replace names of earlier ones.
## The files can keep the pictures of a clip in one archive (the eyes blink) and its movement in another one.
var _moves := {}

func add_clips(source: RefCounted) -> void:
	var all: Dictionary = source.clips()
	for n in all:
		if not parts.has(n): parts[n] = [source, all[n]]
		elif all[n] is Dictionary and all[n].has("FSKA") and not parts[n][1].has("FSKA"): _moves[n] = [source, all[n]]


## A clip that was made elsewhere, for example carried over from the DS model.
func add_clip(n: String, c: Clip) -> void:
	parts[n] = [null, {}]
	_clips[n] = c


func clip_names() -> PackedStringArray:
	return PackedStringArray(parts.keys())


func has_clip(n: String) -> bool: return parts.has(n)


func clip(n: String) -> Clip:
	if not _clips.has(n):
		if not parts.has(n): return null
		_clips[n] = parts[n][0].clip(n, parts[n][1])
		if _moves.has(n):
			var m: Clip = _moves[n][0].clip(n, _moves[n][1])
			_clips[n].bones = m.bones; _clips[n].quats = m.quats
			_clips[n].frames = m.frames; _clips[n].loop = m.loop
	return _clips[n]


## Makes the engine resources. Call after add_clips().
func build() -> void:
	_find_cells()
	_width = maxi(maxi(data.bone_name.size() * 3, _defaults.size() / 4), 1)
	_table.resize(_width * 4 * 3)
	for i in data.bone_name.size():
		var t := data.bind[i].origin
		for k in 3:
			_table[(i * 3 + k) * 4 + k] = 1.0
			_table[(i * 3 + k) * 4 + 3] = t[k]
			_table[(_width + i) * 4 + k] = t[k]
	for i in _defaults.size(): _table[_width * 8 + i] = _defaults[i]
	_used = 3
	_make_materials()
	_make_mesh()
	_upload(0)


# Which picture movements, colours and visibilities are animated by any clip: they get a cell in the value rows.
func _find_cells() -> void:
	var mat := {}
	for m in data.materials: mat[m.name] = m
	for n in parts:
		var kinds: Dictionary = parts[n][1]
		if not (kinds.has("SRT0") or kinds.has("CLR0") or kinds.has("VIS0") or kinds.has("values")): continue
		var c := clip(n)
		for m in c.tex_moves:
			if not mat.has(m) or mat[m].kind != "tev": continue
			for l in c.tex_moves[m]:
				if l >= mat[m].layers.size() or _cells.has("%s|%d" % [m, l]): continue
				var y: Dictionary = mat[m].layers[l]
				var r := Tev.layer_matrix(y.scale, y.turn, y.move, mat[m].uv_mode)
				_cell("%s|%d" % [m, l], [r[0].x, r[0].y, r[0].z, 0.0, r[1].x, r[1].y, r[1].z, 0.0])
		for m in c.colors:
			if not mat.has(m) or mat[m].kind != "tev": continue
			for t in c.colors[m]:
				var v := Tev.base_color(mat[m], t)
				_cell("%s|%s" % [m, t], [v.r, v.g, v.b, v.a])
		for b in c.shown:
			var i := data.bone(b)
			if i >= 0: _cell(b, [float(data.bone_shown[i]), 0.0, 0.0, 0.0])


func _cell(key: String, value: Array) -> void:
	if _cells.has(key): return
	_cells[key] = _defaults.size() / 4
	for v in value: _defaults.append(v)


func texture(n: String, pal := "") -> Texture2D:
	var key := n + "|" + pal
	if not _textures.has(key):
		var img: Image = data.texture_source.image(n, pal) if data.texture_source else null
		if img != null:
			img = img.duplicate()
			if not img.is_compressed() and not img.has_mipmaps(): img.generate_mipmaps()
		_textures[key] = ImageTexture.create_from_image(img) if img != null else null
	return _textures[key]


func _make_materials() -> void:
	var corners := {}                     # how bright the corner colours of each material are
	for s in data.surfaces:
		var all: Array = corners.get_or_add(s.material, [])
		for i in range(0, s.col.size(), 5): all.append(s.col[i].get_luminance())
	for i in data.materials.size():
		var m := data.materials[i]
		if not corners.has(i):            # nothing is drawn with it
			_built.append({})
			continue
		var all: Array = corners[i]
		all.sort()
		if all.size(): m.corner = Color.WHITE * clampf(all[all.size() * 3 / 4], 0.05, 1.0)
		var moving := {}; var colored := {}
		for k in _cells:
			if not k.begins_with(m.name + "|"): continue
			var what: String = k.substr(m.name.length() + 1)
			if what.is_valid_int(): moving[int(what)] = _cells[k]
			else: colored[what] = _cells[k]
		var have := func(n: String) -> bool: return texture(n, "") != null
		_built.append(Tev.build(m, moving, colored, have) if m.kind == "tev" else Gx2Material.build(m) if m.kind == "gx2" else Plain.build(m))
	for s in data.surfaces:
		materials.append(_material(s.material, _cells.get(data.bone_name[s.bone], -1) if s.bone < data.bone_name.size() else -1, s))


func _material(i: int, hidden: int, s: Dictionary) -> ShaderMaterial:
	var b := _built[i]
	var code: String = b.shader
	for k in 8:                           # which vertex channel holds picture position k
		var at: int = s.uv_set.find(k)
		code = code.replace("HD_UV%d" % k, ["vec2(0.0)", "UV", "UV2", "CUSTOM2.xy", "CUSTOM2.zw"][mini(at + 1, 4)])
	if not _shaders.has(code):
		var sh := Shader.new()
		sh.code = code
		_shaders[code] = sh
	var m := ShaderMaterial.new()
	m.shader = _shaders[code]
	for u in b.uniforms: m.set_shader_parameter(u, b.uniforms[u])
	for t in b.samplers:
		var e: Dictionary = data.materials[i].textures[b.samplers[t]]
		m.set_shader_parameter(t, texture(e.name, e.palette))
	m.set_shader_parameter("hd_hidden", hidden)
	if hidden < 0 and s.bone < data.bone_shown.size() and data.bone_shown[s.bone] == 0: m.set_shader_parameter("hd_off", 1.0)      # a second face, for example
	if b.soft: m.render_priority = clampi(int(s.order) / 4 + 1, 1, 100)
	return m


func _make_mesh() -> void:
	mesh = ArrayMesh.new()
	var first := true
	for i in data.surfaces.size():
		var s := data.surfaces[i]
		var a := []
		a.resize(Mesh.ARRAY_MAX)
		var n: int = s.pos.size()
		a[Mesh.ARRAY_VERTEX] = s.pos
		a[Mesh.ARRAY_NORMAL] = s.nrm if s.nrm.size() == n else _normals(s)
		if s.col.size() == n: a[Mesh.ARRAY_COLOR] = s.col
		if s.uv.size() > 0: a[Mesh.ARRAY_TEX_UV] = s.uv[0]
		if s.uv.size() > 1: a[Mesh.ARRAY_TEX_UV2] = s.uv[1]
		a[Mesh.ARRAY_CUSTOM0] = s.bones
		a[Mesh.ARRAY_CUSTOM1] = s.weights
		var flags := Mesh.ARRAY_CUSTOM_RGBA8_UNORM << Mesh.ARRAY_FORMAT_CUSTOM0_SHIFT | Mesh.ARRAY_CUSTOM_RGBA8_UNORM << Mesh.ARRAY_FORMAT_CUSTOM1_SHIFT
		if s.uv.size() > 2:
			var more := PackedFloat32Array()
			more.resize(n * 4)
			for k in n:
				more[4 * k] = s.uv[2][k].x; more[4 * k + 1] = s.uv[2][k].y
				if s.uv.size() > 3: more[4 * k + 2] = s.uv[3][k].x; more[4 * k + 3] = s.uv[3][k].y
			a[Mesh.ARRAY_CUSTOM2] = more
			flags |= Mesh.ARRAY_CUSTOM_RGBA_FLOAT << Mesh.ARRAY_FORMAT_CUSTOM2_SHIFT
		a[Mesh.ARRAY_INDEX] = s.idx
		mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a, [], {}, flags)
		mesh.surface_set_name(i, s.name)
		mesh.surface_set_material(i, materials[i])
		for v in s.pos:
			if first: bounds = AABB(v, Vector3.ZERO); first = false
			else: bounds = bounds.expand(v)
	mesh.custom_aabb = bounds.grow(bounds.size.length() * 0.5)


static func _normals(s: Dictionary) -> PackedVector3Array:
	var sum := {}
	for i in range(0, s.idx.size(), 3):
		var a: Vector3 = s.pos[s.idx[i]]; var b: Vector3 = s.pos[s.idx[i + 1]]; var c: Vector3 = s.pos[s.idx[i + 2]]
		var n := (c - a).cross(b - a)
		for v in [a, b, c]: sum[v] = sum.get(v, Vector3.ZERO) + n
	var out := PackedVector3Array()
	for v in s.pos: out.append(sum.get(v, Vector3.UP).normalized())
	return out


# ---------------------------------------------------------------- poses

## Works a clip out now instead of at first use. Returns its first pose row and first value row (-1: the clip has none).
func prepare(n: String) -> Array:
	if _rows.has(n): return _rows[n]
	var c := clip(n)
	if c == null: return [-1, -1]
	var out := [-1, -1]
	var before := _used
	if not c.bones.is_empty() or not c.quats.is_empty() or c.world.is_valid():
		out[0] = _used
		_append(c.bake(data), data.bone_name.size() * 12, c.frames + 1)
	if not (c.tex_moves.is_empty() and c.colors.is_empty() and c.shown.is_empty()):
		out[1] = _used
		_append(_values(c), _defaults.size(), c.frames + 1)
	_rows[n] = out
	if _used > before: _upload(before)
	return out


func _append(block: PackedFloat32Array, line: int, count: int) -> void:
	if line == _width * 4: _table.append_array(block)
	else:
		var pad := PackedFloat32Array()
		pad.resize(_width * 4 - line)
		for i in count:
			_table.append_array(block.slice(i * line, (i + 1) * line))
			_table.append_array(pad)
	_used += count


func _values(c: Clip) -> PackedFloat32Array:
	var out := PackedFloat32Array()
	for f in c.frames + 1: out.append_array(_defaults)
	var line := _defaults.size()
	for m in data.materials:
		if m.kind != "tev": continue
		for l in c.tex_moves.get(m.name, {}):
			if l >= m.layers.size(): continue
			var at: int = _cells["%s|%d" % [m.name, l]] * 4
			var y: Dictionary = m.layers[l]
			var v: Array = c.tex_moves[m.name][l]
			var base := [y.scale.x, y.scale.y, y.turn, y.move.x, y.move.y]
			for f in c.frames + 1:
				var x := base.duplicate()
				for k in 5:
					if v[k] != null: x[k] = Clip.sample(v[k], f)
				var r := Tev.layer_matrix(Vector2(x[0], x[1]), x[2], Vector2(x[3], x[4]), m.uv_mode)
				for k in 3:
					out[f * line + at + k] = r[0][k]
					out[f * line + at + 4 + k] = r[1][k]
		for t in c.colors.get(m.name, {}):
			var at: int = _cells["%s|%s" % [m.name, t]] * 4
			var e: Dictionary = c.colors[m.name][t]
			var base := Tev.base_color(m, t)
			for f in c.frames + 1:
				var v: Color = e.values[mini(f, e.values.size() - 1)]
				for k in 4: out[f * line + at + k] = base[k] if e.mask[k] > 0.5 else v[k]
	for b in c.shown:
		if not _cells.has(b): continue
		for f in c.frames + 1: out[f * line + _cells[b] * 4] = c.shown[b][f]
	return out


# Sends rows from first on to the graphics card. The table there grows by doubling.
func _upload(first: int) -> void:
	var need := (_used + ROWS - 1) / ROWS
	var line := _width * 4
	var blank := PackedByteArray()
	blank.resize(ROWS * line * 4)
	var layer := func(k: int) -> Image:
		var bytes := _table.slice(k * ROWS * line, mini((k + 1) * ROWS, _used) * line).to_byte_array()
		bytes.resize(ROWS * line * 4)
		return Image.create_from_data(_width, ROWS, false, Image.FORMAT_RGBAF, bytes)
	if need > _layers:
		var grown := maxi(need, _layers * 2)
		var list: Array[Image] = []
		for k in grown: list.append(layer.call(k))
		_layers = grown
		if _texture == null: _texture = Texture2DArray.new()
		_texture.create_from_images(list)
		for m in materials: m.set_shader_parameter("hd_pose", _texture)
		for m in _variants.values(): m.set_shader_parameter("hd_pose", _texture)
	else:
		for k in range(first / ROWS, need): _texture.update_layer(layer.call(k), k)


## Where a bone is in a pose, in the model's space. Use it to put items into hands.
func bone_place(n: String, frame: float, bone: int) -> Transform3D:
	var rows := prepare(n) if n != "" else [0, -1]
	if rows[0] < 0: rows = [0, -1]
	var pair := frame_rows(n, frame, rows[0])
	var a := _place(int(pair.x), bone)
	return a if pair.z <= 0.0 else a.interpolate_with(_place(int(pair.y), bone), pair.z)


func _place(row: int, bone: int) -> Transform3D:
	var o := row * _width * 4 + bone * 12
	var t := _table
	var b := Basis(Vector3(t[o], t[o + 4], t[o + 8]), Vector3(t[o + 1], t[o + 5], t[o + 9]), Vector3(t[o + 2], t[o + 6], t[o + 10]))
	return Transform3D(b * data.bind[bone].basis, Vector3(t[o + 3], t[o + 7], t[o + 11]))


## The two rows around a frame and how far between them. Loops run on, others stop at their last frame.
func frame_rows(n: String, frame: float, first: int) -> Vector4:
	if first < 0 or n == "" or clip(n) == null: return Vector4.ZERO
	var c := clip(n)
	var f := fposmod(frame, c.frames) if c.loop else clampf(frame, 0.0, maxf(c.frames - 1.0, 0.0))
	var i := floori(f)
	return Vector4(first + i, first + mini(i + 1, c.frames), f - i, 0.0)


# ---------------------------------------------------------------- other pictures

## Material of a surface with other pictures. swaps: map number -> [texture, palette]. Shared by all who ask for the same.
func variant(surface: int, swaps: Dictionary) -> ShaderMaterial:
	var key := "%d%s" % [surface, var_to_str(swaps)]
	if not _variants.has(key):
		var m: ShaderMaterial = materials[surface].duplicate()
		for map in swaps:
			var t := texture(swaps[map][0], swaps[map][1])
			if t == null: continue
			if map is int: m.set_shader_parameter("t%d" % map, t)
			elif map == "_a0": m.set_shader_parameter("t_color", t)
		_variants[key] = m
	return _variants[key]
