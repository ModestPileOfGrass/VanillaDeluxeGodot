extends Node3D
## One character on screen. Cheap: it holds a few numbers, everything heavy is in the shared model.
##
##   var c := Character.new(); c.setup(model)
##   c.pose("walk", 12.5)                 any frame, also between two; loops run on by themselves
##   c.blend("jump", 0.0, 0.3)            30 % of a second animation over it (0 = off)
##   c.values("wait_blink", 3.0)          picture movement, colours, hidden parts, picture swaps of a clip
##   c.picture("eye", 0, "eye_half")      another picture for a material by hand ("" = back to normal)
##   c.attach(cap, "head")                another character that follows a bone

const Model := preload("model.gd")

var model: Model
var view: MeshInstance3D
var clip := ""
var frame := 0.0
var _swaps := {}                  # surface -> {map: [texture, palette]}
var _worn := {}                   # surface -> key of what it wears now
var _followers := []              # [Character, bone number, offset]


func setup(m: Model) -> void:
	model = m
	if view == null:
		view = MeshInstance3D.new()
		add_child(view)
	view.mesh = m.mesh
	view.custom_aabb = m.mesh.custom_aabb


func pose(n: String, at: float) -> void:
	clip = n; frame = at
	var rows := model.prepare(n)
	view.set_instance_shader_parameter("hd_a", model.frame_rows(n, at, rows[0]) if rows[0] >= 0 else Vector4.ZERO)
	for f in _followers: f[0].transform = model.bone_place(n if rows[0] >= 0 else "", at, f[1]) * f[2]


func blend(n: String, at: float, share: float) -> void:
	var rows := model.prepare(n) if share > 0.0 else [-1, -1]
	var v := Vector4.ZERO
	if rows[0] >= 0:
		v = model.frame_rows(n, at, rows[0])
		v.w = share
	view.set_instance_shader_parameter("hd_b", v)


func values(n: String, at: float) -> void:
	var rows := model.prepare(n)
	var c := model.clip(n)
	if c == null: return
	var v := Vector4(2.0, 2.0, 0.0, 0.0) if rows[1] < 0 else model.frame_rows(n, at, rows[1])
	view.set_instance_shader_parameter("hd_m", v)
	if c.textures.is_empty(): return
	var f := fposmod(at, c.frames) if c.loop else at
	for m in c.textures:
		for map in c.textures[m]:
			var now: Array = c.textures[m][map][0]
			for k in c.textures[m][map]:
				if k[0] <= f + 0.001: now = k
			picture(m, map, now[1], now[2])


func picture(material: String, map: int, texture: String, palette := "") -> void:
	for i in model.data.surfaces.size():
		if model.data.materials[model.data.surfaces[i].material].name != material: continue
		var s: Dictionary = _swaps.get_or_add(i, {})
		if texture == "": s.erase(map)
		else: s[map] = [texture, palette]
		var key := hash(s)
		if _worn.get(i, 0) == key: continue
		_worn[i] = key
		view.set_surface_override_material(i, null if s.is_empty() else model.variant(i, s))


func tint(c: Color) -> void: view.set_instance_shader_parameter("hd_tint", c)
func flash(c: Color) -> void: view.set_instance_shader_parameter("hd_flash", c)


## Another character that follows a bone of this one, such as a cap, a shell or a carried item.
func attach(other: Node3D, bone: String, offset := Transform3D.IDENTITY) -> void:
	var i := model.data.bone(bone)
	if i < 0: return
	if other.get_parent() != self: add_child(other)
	_followers.append([other, i, offset])
	other.transform = model.bone_place(clip, frame, i) * offset


func detach(other: Node3D) -> void:
	_followers = _followers.filter(func(f): return f[0] != other)


func bone_place(bone: String) -> Transform3D:
	return model.bone_place(clip, frame, maxi(model.data.bone(bone), 0))
