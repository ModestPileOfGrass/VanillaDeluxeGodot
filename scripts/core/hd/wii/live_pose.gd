extends MeshInstance3D
## A model of the player's own files that takes the places of its bones from the running DS game. For models that have the
## same skeleton as the DS model (the players of the Wii U game: same bone names and directions, only another size).
## Exact timing, all movements, smooth between two steps: the graphics card blends the last and the newest pose.

const Model := preload("model.gd")
const LAST := 3
const NOW := 4
const ROWS := 8

var model: Model
var materials: Array[ShaderMaterial] = []
var size := 1.0                   # model units per DS model unit
var spin := Vector2.ZERO           # turn of the parts that hang on a head (propeller), one step ago and now
var _single := false
var _partner := PackedInt32Array()  # bone -> bone of the DS model, -1 = none
var _more := PackedVector3Array()   # how the joint sits on its parent, compared with the DS, in DS units
var _data := PackedFloat32Array()
var _table := Texture2DArray.new()
var _w := 0


## names: bone of this model -> name of the DS bone, where they differ.
## ds: the DS model (model_data.gd). single = true: the whole thing hangs on the DS model's first bone (heads, caps).
func setup(m: Model, ds: RefCounted, single: bool, scale_by := 0.0, names := {}) -> void:
	model = m
	_single = single
	mesh = m.mesh
	cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var d := m.data
	size = scale_by
	if size <= 0.0:                       # height of the hips in both
		size = 1.0
		var a := d.bone("skl_root"); var b: int = ds.bone("skl_root")
		if scale_by < 0.0: size = _ratio(d, ds, names)
		elif a >= 0 and b >= 0: size = d.bind[a].origin.y / ds.bind[b].origin.y
	for i in d.bone_name.size():
		var k: int = (0 if d.bone_parent[i] < 0 else -1) if single else ds.bone(names.get(d.bone_name[i], d.bone_name[i]))
		_partner.append(k)
		var more := Vector3.ZERO
		var p := d.bone_parent[i]
		if not single and k >= 0 and p >= 0 and _partner[p] >= 0:
			var own: Vector3 = (d.bind[p].affine_inverse() * d.bind[i]).origin / size
			var other: Vector3 = (ds.bind[_partner[p]].affine_inverse() * ds.bind[k]).origin
			if own.distance_to(other) > 0.05: more = own - other
		_more.append(more)
	_w = m._width
	_data = m._table.slice(0, _w * 12)
	_data.resize(_w * 4 * ROWS)
	_table.create_from_images([_image()])
	for i in m.materials.size():
		var own: ShaderMaterial = m.materials[i].duplicate()
		own.set_shader_parameter("hd_pose", _table)
		materials.append(own)
		set_surface_override_material(i, own)


# How much longer the bones of this model are than those of the DS model, or how much taller it is if it has only one.
static func _ratio(d: RefCounted, ds: RefCounted, names: Dictionary) -> float:
	var top := 0.0; var low := 0.0
	for i in d.bone_name.size():
		var k: int = ds.bone(names.get(d.bone_name[i], d.bone_name[i]))
		var p: int = d.bone_parent[i]
		var q: int = ds.bone(names.get(d.bone_name[p], d.bone_name[p])) if p >= 0 else -1
		if k < 0 or q < 0 or q == k: continue
		var a: Vector3 = d.bind[i].origin - d.bind[p].origin; var b: Vector3 = ds.bind[k].origin - ds.bind[q].origin
		top += a.dot(b); low += b.dot(b)
	if low > 1.0 and top > 0.0: return top / low
	return preload("library.gd")._tall(d) / maxf(preload("library.gd")._tall(ds), 1.0)


func _image() -> Image: return Image.create_from_data(_w, ROWS, false, Image.FORMAT_RGBAF, _data.to_byte_array())


## bones: the list d3_bone_f, at: first float of this model (24 per bone: now, last). Shifts: from the list to the scene.
func pose(bones: PackedFloat32Array, at: int, last_shift: Vector3, now_shift: Vector3) -> void:
	_row(LAST, bones, at + 12, last_shift)
	_row(NOW, bones, at, now_shift)
	_table.update_layer(_image(), 0)
	custom_aabb = AABB(Vector3(bones[at + 9], bones[at + 10], bones[at + 11]) + now_shift - Vector3.ONE * 90.0, Vector3.ONE * 180.0)


func _row(row: int, b: PackedFloat32Array, at: int, shift: Vector3) -> void:
	var inv := model.data.bind_inv
	var moved := PackedVector3Array()
	var place: Array[Transform3D] = []
	for i in _partner.size():
		var p := model.data.bone_parent[i]
		var k := _partner[i]
		var t: Transform3D; var add := Vector3.ZERO
		if k < 0:
			t = place[p] if p >= 0 else Transform3D.IDENTITY
			if _single and p >= 0:           # it sits where the model has it, and turns around its own upright axis
				var own := inv[p] * model.data.bind[i]
				t = t * Transform3D(own.basis * Basis(Vector3.UP, spin.x if row == LAST else spin.y), own.origin / size)
		else:
			var o := at + k * 24
			t = Transform3D(Vector3(b[o], b[o + 1], b[o + 2]), Vector3(b[o + 3], b[o + 4], b[o + 5]), Vector3(b[o + 6], b[o + 7], b[o + 8]), Vector3(b[o + 9], b[o + 10], b[o + 11]))
		if p >= 0:
			add = moved[p]
			if _more[i] != Vector3.ZERO: add += place[p].basis * _more[i]
		place.append(t); moved.append(add)
		var m := t.basis * inv[i].basis
		var at3 := t.origin + add + shift
		var o := (row * _w + i * 3) * 4
		_data[o] = m.x.x / size; _data[o + 1] = m.y.x / size; _data[o + 2] = m.z.x / size; _data[o + 3] = at3.x
		_data[o + 4] = m.x.y / size; _data[o + 5] = m.y.y / size; _data[o + 6] = m.z.y / size; _data[o + 7] = at3.y
		_data[o + 8] = m.x.z / size; _data[o + 9] = m.y.z / size; _data[o + 10] = m.z.z / size; _data[o + 11] = at3.z


func moment(t: float) -> void: set_instance_shader_parameter("hd_a", Vector4(LAST, NOW, t, 0.0))


## Colour picture of a material. "" = the model's own.
func picture(material: String, texture: String) -> void:
	for i in model.data.surfaces.size():
		if model.data.materials[model.data.surfaces[i].material].name == material:
			var t = model.texture(texture) if texture != "" else null
			materials[i].set_shader_parameter("t_color", t if t else model.materials[i].get_shader_parameter("t_color"))


func hide_part(material: String, off: bool) -> void:
	for i in model.data.surfaces.size():
		if model.data.materials[model.data.surfaces[i].material].name == material: materials[i].set_shader_parameter("hd_off", 1.0 if off else 0.0)
