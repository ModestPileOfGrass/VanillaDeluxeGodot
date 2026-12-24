class_name HdMapCards
extends Node3D
## Bushes and far hills of the world map as finished pictures on cards. A card stands where the thing stands, looks at the camera (which
## never turns on the map) and is bent like the front of the thing. Equal hills share one picture.
##
##   open(world, map, dots, plants, far)   plants: groups of bushes. far: also the far hills. world: the hidden world of HdMapKeep, with sun and everything that throws shadows
##   step()                     once per picture: takes one shot. True when all are there
##   show_all()                 the cards appear, the real things are hidden
##   forget()

const PAGE := 1024
const ROOM := 960               # dots of a shot that are used at most
const DEEP := 100.0
const COLUMNS := 64             # of the relief picture

class Thing:
	var node: Node3D            # the real one
	var picture: Picture
	var plant := false

class Picture:
	var node: Node3D            # its copy in the hidden world
	var from := Vector3.ZERO    # where the real one stood
	var size := 1.0
	var box := Rect2()          # as the camera sees it, from its place, right and up
	var deep := 0.0             # middle, towards the camera
	var away := 1.0
	var dense := 1.0
	var cells := []             # [box, place in the store, dots, number in the relief]

var things: Array[Thing] = []
var _pictures: Array[Picture] = []
var _todo := []
var _shot := []
var _world: SubViewport
var _camera: Camera3D
var _eye := HdTiles.Depth.new()
var _measurer: HdTiles.Measurer
var _basis := Basis.IDENTITY
var _store := RID()
var _relief := RID()
var _picture: Texture2DRD
var _relief_picture: Texture2DRD
var _height := 0
var _width := 4096
var _out := []


func open(world: SubViewport, map: HdMap, dots: float, plants: Array, far: bool, measurer: HdTiles.Measurer) -> void:
	forget()
	_world = world
	_measurer = measurer
	var eye := HdMap._place(map._now)
	_basis = eye.basis
	var found := []
	for group: Node3D in plants:
		for c in group.get_children(): found.append([c, true])
	for c in map._back.get_children().slice(3) if far else []:      # after sky, floor and what lies below
		if not c.is_queued_for_deletion(): found.append([c, false])
	var known := {}
	for f: Array in found:
		var t := Thing.new()
		t.node = f[0]
		t.plant = f[1]
		var key = t.node.get_instance_id() if t.plant else _mesh_of(t.node)
		if not known.has(key): known[key] = _make(t.node, eye, dots if t.plant else dots * 0.8)      # the hills are soft with haze
		t.picture = known[key]
		things.append(t)
	_pack()
	_camera = Camera3D.new()
	_camera.projection = Camera3D.PROJECTION_ORTHOGONAL
	_camera.compositor = Compositor.new()
	_camera.compositor.compositor_effects = [_eye] as Array[CompositorEffect]
	_world.add_child(_camera)


static func _mesh_of(n: Node3D) -> int:
	if n is MeshInstance3D: return n.mesh.get_instance_id()
	for c in n.get_children(): if c is MeshInstance3D: return c.mesh.get_instance_id()
	return n.get_instance_id()


func _make(node: Node3D, eye: Transform3D, dots: float) -> Picture:
	var p := Picture.new()
	var copy: Node3D = node.duplicate()
	copy.transform = node.global_transform
	copy.visible = false
	_world.add_child(copy)
	p.node = copy
	p.from = node.global_position
	p.size = node.global_transform.basis.get_scale().x
	var low := Vector3.ONE * 1e9
	var high := -low
	for g: Node in [node] + node.find_children("*", "GeometryInstance3D", true, false):
		if not g is GeometryInstance3D: continue
		var b: AABB = g.get_aabb()
		for i in 8:
			var q: Vector3 = g.global_transform * b.get_endpoint(i) - p.from
			var s := Vector3(q.dot(_basis.x), q.dot(_basis.y), q.dot(_basis.z))
			low = low.min(s)
			high = high.max(s)
	p.box = Rect2(low.x, low.y, high.x - low.x, high.y - low.y).grow(1.0)
	p.deep = (low.z + high.z) * 0.5
	p.away = (eye.origin - p.from).dot(_basis.z) - p.deep
	p.dense = dots / maxf(p.away, 100.0)
	_pictures.append(p)
	return p


func _pack() -> void:
	var all := []
	for p in _pictures:
		var n := Vector2i((p.box.size * p.dense / ROOM).ceil()).max(Vector2i.ONE)
		for x in n.x:
			for y in n.y:
				var one := Rect2(p.box.position + p.box.size * Vector2(x, y) / Vector2(n), p.box.size / Vector2(n))
				all.append([p, one, Vector2i((one.size * p.dense).ceil())])
	all.sort_custom(func(a: Array, b: Array) -> bool: return a[2].y > b[2].y)
	var area := 0
	for a: Array in all: area += (a[2].x + 4) * (a[2].y + 4)
	_width = clampi(nearest_po2(int(sqrt(area * 1.2))), 1024, 4096)
	var at := Vector2i.ZERO
	var row := 0
	for a: Array in all:
		if at.x + a[2].x + 4 > _width:
			at = Vector2i(0, at.y + row)
			row = 0
		row = maxi(row, a[2].y + 4)
		a[0].cells.append([a[1], at + Vector2i(2, 2), a[2], _todo.size()])
		_todo.append([a[0], a[0].cells[-1]])
		at.x += a[2].x + 4
	_height = clampi(at.y + row, 4, 16384)
	_store = HdMapKeep.store(_width, _height)
	_picture = Texture2DRD.new()
	_picture.texture_rd_rid = _store
	_relief = HdTiles.relief_store(COLUMNS, _todo.size() / COLUMNS + 1)
	_relief_picture = Texture2DRD.new()
	_relief_picture.texture_rd_rid = _relief


func step() -> bool:
	if not _shot.is_empty():
		var p: Picture = _shot[0]
		var c: Array = _shot[1]
		var dots: Vector2i = c[2]
		var corner := (Vector2i(PAGE, PAGE) - dots) / 2
		var from := RenderingServer.texture_get_rd_texture(_world.get_texture().get_rid())
		var rd := RenderingServer.get_rendering_device()
		if from.is_valid():
			rd.texture_copy(from, _store, Vector3(corner.x - 1, corner.y - 1, 0), Vector3(c[1].x - 1, c[1].y - 1, 0), Vector3(dots.x + 2, dots.y + 2, 1), 0, 0, 0, 0)
			_measurer.measure(_eye.picture, Vector2(corner), Vector2(dots), DEEP, _relief, Vector2i(c[3] % COLUMNS, c[3] / COLUMNS))
		p.node.visible = false
		_shot = []
	if _todo.is_empty():
		for q in _pictures: q.node.queue_free()          # its shadow stays: HdMapKeep has it, too
		_camera.queue_free()
		return true
	_shot = _todo.pop_front()
	var p: Picture = _shot[0]
	var c: Array = _shot[1]
	var box: Rect2 = c[0]
	p.node.visible = true
	var middle := box.get_center()
	# dots of the store and of the shot are the same: the box takes exactly c[2] dots
	var dense: float = c[2].y / box.size.y
	_camera.size = PAGE / dense
	_camera.transform = Transform3D(_basis, p.from + _basis.x * middle.x + _basis.y * middle.y + _basis.z * (p.deep + p.away))
	_camera.near = maxf(p.away - DEEP, 0.1)
	_camera.far = p.away + DEEP
	_camera.current = true
	_world.render_target_update_mode = SubViewport.UPDATE_ONCE
	return false


func show_all() -> void:
	var rows := {}
	for t in things:
		if not is_instance_valid(t.node): continue
		var key := [1, t.node.get_parent()] if t.plant else [0, snappedf(t.node.global_position.z, 4.0)]
		rows.get_or_add(key, []).append(t)
		t.node.visible = false
	for key: Array in rows:
		var list: Array = rows[key]
		if key[0] == 1: list.sort_custom(func(a: Thing, b: Thing) -> bool: return a.node.global_position.z < b.node.global_position.z)
		var m := MeshInstance3D.new()
		m.mesh = _mesh(list)
		var material := ShaderMaterial.new()
		material.shader = preload("shaders/hd_map_card.gdshader")
		material.set_shader_parameter("store", _picture)
		material.set_shader_parameter("relief", _relief_picture)
		material.set_shader_parameter("back", _basis.z)
		material.set_shader_parameter("wind", 0.25 if key[0] == 1 else 0.0)
		m.material_override = material
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		m.extra_cull_margin = 60.0
		(key[1] if key[0] == 1 else self).add_child(m)       # goes with its bushes
		_out.append(m)


func _mesh(list: Array) -> ArrayMesh:
	var v := PackedVector3Array()
	var uv := PackedVector2Array()
	var uv2 := PackedVector2Array()
	var size := PackedFloat32Array()
	var index := PackedInt32Array()
	for t: Thing in list:
		var p := t.picture
		var k := t.node.global_transform.basis.get_scale().x / p.size
		for c: Array in p.cells:
			var first := v.size()
			for y in 9:
				for x in 9:
					var f := Vector2(x, y) / 8.0
					var at := Vector2(lerpf(c[0].position.x, c[0].end.x, f.x), lerpf(c[0].end.y, c[0].position.y, f.y))
					v.append(t.node.global_position + (_basis.x * at.x + _basis.y * at.y + _basis.z * p.deep) * k)
					uv.append((Vector2(c[1]) + f * Vector2(c[2])) / Vector2(_width, _height))
					uv2.append(Vector2(c[3] % COLUMNS * 9 + x + 0.5, c[3] / COLUMNS * 9 + y + 0.5))
					size.append(k)
			for y in 8:
				for x in 8:
					var a := first + y * 9 + x
					index.append_array([a, a + 1, a + 10, a, a + 10, a + 9])
	var a := []
	a.resize(Mesh.ARRAY_MAX)
	a[Mesh.ARRAY_VERTEX] = v
	a[Mesh.ARRAY_TEX_UV] = uv
	a[Mesh.ARRAY_TEX_UV2] = uv2
	a[Mesh.ARRAY_CUSTOM0] = size
	a[Mesh.ARRAY_INDEX] = index
	var m := ArrayMesh.new()
	m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a, [], {}, Mesh.ARRAY_CUSTOM_R_FLOAT << Mesh.ARRAY_FORMAT_CUSTOM0_SHIFT)
	return m


func forget() -> void:
	for m in _out: if is_instance_valid(m): m.queue_free()
	_out.clear()
	for t in things:
		if is_instance_valid(t.node): t.node.visible = true
	things.clear()
	_pictures.clear()
	_todo.clear()
	_shot.clear()
	_free_store()


func _free_store() -> void:
	var rd := RenderingServer.get_rendering_device()
	if _picture: _picture.texture_rd_rid = RID()
	if _relief_picture: _relief_picture.texture_rd_rid = RID()
	_picture = null
	_relief_picture = null
	for r: RID in [_store, _relief]:
		if r.is_valid(): rd.free_rid(r)
	_store = RID()
	_relief = RID()


func _exit_tree() -> void: _free_store()
