class_name HdMapKeep
extends Node3D
## Finished pictures of everything that stands still on the world map. Each face of the ground gets a place in a store; once, one part of
## the map per drawn picture, its colours are worked out there with sun, shadows and haze exactly as on the screen. After that the
## shapes are drawn with these colours: true depth from every side, but no light and no shadow any more.
##
##   watch(map)        every step: takes the pieces that have not moved for a while
##   forget()          another map
##
## What changes later (a path opens, a mark turns blue) leaves the finished pictures by itself, see HdMap.Pieces.Slot.kept.

const REST := 20                # steps without a change until a piece counts as standing
const PART := 128.0             # width of one part of the map
const PAGE := 1024              # dots of one place in the store
const PAD := 4.0
const DENSE := 1.25             # dots of the store per dot of the screen
const SHADERS := [preload("shaders/hd_map_kept.gdshader"), preload("shaders/hd_map_kept_cut.gdshader")]

static var allowed := true
var made := 0                   # finished parts, for tests
var wanted := 0
var _world: SubViewport
var _camera := Camera3D.new()
var _sun: DirectionalLight3D
var _rd: RenderingDevice
var _store := RID()
var _picture: Texture2DRD
var _columns := 4
var _rows := 0
var _task := -1
var _plan := []                 # from the worker: [page, part, [[material source, mesh arrays], ..]]
var _slots := []                # the pieces of this plan
var _bytes := []                # their corners as they were then: [place, look, material]
var _shot := []
var _parts := []                # finished nodes
var _materials := [ShaderMaterial.new(), ShaderMaterial.new()]
var _height := 0
var _map: HdMap


static func possible() -> bool: return allowed and RenderingServer.get_rendering_device() != null


func watch(map: HdMap) -> void:
	_map = map
	if not possible() or _task >= 0 or not _plan.is_empty() or not _shot.is_empty(): return
	var h := int(get_viewport().get_visible_rect().size.y * get_viewport().get_stretch_transform().get_scale().y)
	if h != _height and _slots.size(): forget()
	_height = h
	var stand := []
	var fresh := false
	for s: HdMap.Pieces.Slot in map.pieces.slots:
		if not s.used or s.waits or s.key[1] == HdPieces.Kind.SOFT or s.place.size() == 0: continue
		if s.still < REST:
			if s.kept == false and s.still > 0 and s.index.size() > 60: return      # large pieces first come to rest
			continue
		if HdMapKeep.water(map, s): continue
		stand.append(s)
		if not s in _slots or not s.kept: fresh = true
	if stand.is_empty() or not fresh: return
	_begin(stand)


## Water moves in the light: it stays alive.
static func water(map: HdMap, s: HdMap.Pieces.Slot) -> bool:
	if s.has_meta("water"): return s.get_meta("water")
	var yes := false
	var t: ImageTexture = map.pieces._pictures.get(s.key[0])
	if t and s.key[1] == HdPieces.Kind.SOLID:
		var img := t.get_image()
		var blue := 0
		var all := 0
		for y in range(0, img.get_height(), maxi(1, img.get_height() / 12)):
			for x in range(0, img.get_width(), maxi(1, img.get_width() / 12)):
				var c := img.get_pixel(x, y).srgb_to_linear()
				all += 1
				if c.r < c.b * 0.38 and c.b > c.g * 0.78: blue += 1        # as in hd_map_solid.gdshader
		yes = blue > all * 0.4
	s.set_meta("water", yes)
	return yes


func _begin(stand: Array) -> void:
	_slots = stand
	var data := []
	_bytes.clear()
	for s: HdMap.Pieces.Slot in stand:
		var v := s.place.size() / 16
		_bytes.append([s.place, s.look, s.node.material_override])
		data.append({place = s.place.slice(0, v * 12).to_float32_array(), index = s.index, cut = s.key[1] == HdPieces.Kind.CUTOUT, lit = s.key[6]})
	var eye := HdMap._place(_map._now)
	var zoom := _map._now[21]
	var dots := _height * 0.5 * zoom * DENSE
	_task = WorkerThreadPool.add_task(func() -> void:
		var plan := HdMapUnfold.pages(data, eye, dots, PART, PAGE, PAD)
		_planned.call_deferred(plan))


func _planned(plan: Array) -> void:
	WorkerThreadPool.wait_for_task_completion(_task)
	_task = -1
	if _slots.is_empty(): return     # forgotten meanwhile
	_open_world()
	_plan = plan
	wanted = plan.size()
	made = 0
	var rows := ceili(float(plan.size()) / _columns)
	_free_store()
	_rows = maxi(rows, 1)
	var f := RDTextureFormat.new()
	f.format = RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM
	f.width = _columns * PAGE
	f.height = _rows * PAGE
	f.usage_bits = RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_TO_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_FROM_BIT
	f.add_shareable_format(RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM)
	f.add_shareable_format(RenderingDevice.DATA_FORMAT_R8G8B8A8_SRGB)
	_store = _rd.texture_create(f, RDTextureView.new())
	_rd.texture_clear(_store, Color(0, 0, 0, 0), 0, 1, 0, 1)
	_picture = Texture2DRD.new()
	_picture.texture_rd_rid = _store
	for k in 2:
		_materials[k].shader = SHADERS[k]
		_materials[k].set_shader_parameter("store", _picture)
	for p in _parts: p.queue_free()
	_parts.clear()


## A world of its own with the same sun, in which everything throws its shadow.
func _open_world() -> void:
	if _world: _world.queue_free()
	_rd = RenderingServer.get_rendering_device()
	_world = SubViewport.new()
	_world.own_world_3d = true
	_world.transparent_bg = true
	_world.size = Vector2i(PAGE, PAGE)
	_world.render_target_update_mode = SubViewport.UPDATE_DISABLED
	add_child(_world)
	_camera = Camera3D.new()
	_world.add_child(_camera)
	_camera.current = true
	_sun = _map.sun.duplicate()
	_sun.visible = true
	_sun.shadow_enabled = HdLight._can_shadow()
	_world.add_child(_sun)
	var scene := _map.get_parent() as HdScene
	if scene:                        # the lights of the figures shine on the map, too
		for l: Light3D in [scene.light.key, scene.light.fill, scene.light.rim]: _world.add_child(l.duplicate())
	var air := WorldEnvironment.new()
	air.environment = _map.environment.duplicate()
	air.environment.ssao_enabled = false
	air.environment.glow_enabled = false
	air.environment.background_color = Color(0, 0, 0, 0)
	_world.add_child(air)
	for s: HdMap.Pieces.Slot in _map.pieces.slots:       # trees sway, but their shadows belong to the ground, too. Figures have LIT
		if not s.used or s.key[1] == HdPieces.Kind.SOFT or s.key[6] != 0 and not s in _slots: continue
		var m := MeshInstance3D.new()
		m.mesh = s.node.mesh
		m.custom_aabb = s.node.custom_aabb
		m.material_override = s.node.material_override
		m.set_instance_shader_parameter("now_place", Vector4(0, 0, 0, 1))
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_SHADOWS_ONLY
		_world.add_child(m)
	for name in _map._plants:
		var p: Node3D = _map._plants[name].duplicate()
		for g: GeometryInstance3D in p.find_children("*", "GeometryInstance3D", true, false): g.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_SHADOWS_ONLY
		_world.add_child(p)


func _process(_delta: float) -> void:
	if _world == null: return
	if not _shot.is_empty():
		_take()
		return
	if _plan.is_empty(): return
	var p: Array = _plan.pop_front()
	var group := Node3D.new()
	_world.add_child(group)
	for x: Dictionary in p[1]:            # one mesh per piece of the game: each has its own picture
		var m := MeshInstance3D.new()
		m.mesh = _bake_mesh(x)
		m.custom_aabb = AABB(Vector3(-20000, -20000, -2000), Vector3(40000, 40000, 4000))
		m.material_override = _bake_material(_bytes[x.slot][2])
		m.set_instance_shader_parameter("now_place", Vector4(0, 0, 0, 1))
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		group.add_child(m)
	var eye := HdMap._place(_map._now)
	eye.origin.x = p[0]
	_camera.transform = eye
	_camera.fov = _map.camera.fov
	_camera.near = _map.camera.near
	_camera.far = _map.camera.far
	HdLight.shadow_quality(HdLight.Quality.HIGH)
	_world.render_target_update_mode = SubViewport.UPDATE_ONCE
	_shot = [p, group]


## The faces of one piece as they are, and where in the store each corner lies (UV2). Bytes as HdPieces sends them, UV2 between.
func _bake_mesh(x: Dictionary) -> ArrayMesh:
	const F := Mesh.ARRAY_FORMAT_VERTEX | Mesh.ARRAY_FORMAT_NORMAL | Mesh.ARRAY_FORMAT_COLOR | Mesh.ARRAY_FORMAT_TEX_UV | Mesh.ARRAY_FORMAT_TEX_UV2 \
		| Mesh.ARRAY_FORMAT_CUSTOM0 | Mesh.ARRAY_CUSTOM_RGB_FLOAT << Mesh.ARRAY_FORMAT_CUSTOM0_SHIFT | RenderingServer.ARRAY_FLAG_FORMAT_CURRENT_VERSION
	var from: PackedByteArray = _bytes[x.slot][0]
	var look: PackedByteArray = _bytes[x.slot][1]
	var all := from.size() / 16
	var v := PackedByteArray()
	var nor := PackedByteArray()
	var att := PackedByteArray()
	var uv2: PackedVector2Array = x.places
	var n: int = x.corners.size()
	var number := func(p: Array) -> PackedByteArray: return PackedFloat32Array(p).to_byte_array()
	# the faces, and behind each a copy that is a little larger, so that no colour is missing at a border
	for wide in 2:
		for t in n / 3:
			var c := [x.corners[t * 3], x.corners[t * 3 + 1], x.corners[t * 3 + 2]]
			var at := [uv2[t * 3], uv2[t * 3 + 1], uv2[t * 3 + 2]]
			var parts := [Vector3(1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, 1)]
			if wide:
				var big := _grown(at, 2.6 / PAGE)
				if big.is_empty(): continue
				for i in 3: parts[i] = _parts_of(big[i], at)
				at = big
			for i in 3:
				var pos := Vector3.ZERO
				var uv := Vector2.ZERO
				for k in 3:
					pos += Vector3(from.decode_float(c[k] * 12), from.decode_float(c[k] * 12 + 4), from.decode_float(c[k] * 12 + 8)) * parts[i][k]
					uv += Vector2(look.decode_float(c[k] * 24 + 4), look.decode_float(c[k] * 24 + 8)) * parts[i][k]
				v.append_array(number.call([pos.x, pos.y, pos.z]))
				nor.append_array(from.slice(all * 12 + c[i] * 4, all * 12 + c[i] * 4 + 4))
				att.append_array(look.slice(c[i] * 24, c[i] * 24 + 4))
				att.append_array(number.call([uv.x, uv.y, at[i].x + 2.0 * wide, at[i].y, pos.x, pos.y, pos.z]))
	n = nor.size() / 4
	v.append_array(nor)
	var m := ArrayMesh.new()
	RenderingServer.mesh_add_surface(m.get_rid(), {"primitive": Mesh.PRIMITIVE_TRIANGLES, "format": F, "vertex_count": n,
		"vertex_data": v, "attribute_data": att, "aabb": AABB(Vector3(-20000, -20000, -2000), Vector3(40000, 40000, 4000))})
	return m


## A triangle whose sides lie this much farther out. Empty when it is too thin for that.
static func _grown(t: Array, by: float) -> Array:
	var turn: float = (t[1] - t[0]).cross(t[2] - t[0])
	if absf(turn) < by * by: return []
	var out := []
	for i in 3:
		var here: Vector2 = t[i]
		var a: Vector2 = (here - t[(i + 2) % 3]).normalized()
		var b: Vector2 = (t[(i + 1) % 3] - here).normalized()
		var s := signf(turn)
		var na := Vector2(a.y, -a.x) * s
		var nb := Vector2(b.y, -b.x) * s
		var both := na + nb
		out.append(here + both * (by / maxf(1.0 + na.dot(nb), 0.3)))
	return out


static func _parts_of(p: Vector2, t: Array) -> Vector3:
	var all: float = (t[1] - t[0]).cross(t[2] - t[0])
	var b: float = (p - t[0]).cross(t[2] - t[0]) / all
	var c: float = (t[1] - t[0]).cross(p - t[0]) / all
	return Vector3(1.0 - b - c, b, c)


static var _bakers := {}
func _bake_material(from: ShaderMaterial) -> ShaderMaterial:
	if not _bakers.has(from.shader):
		var sh := Shader.new()
		sh.code = from.shader.code.replace("shader_type spatial;", "shader_type spatial;\n#define UNFOLD").replace("#include \"", "#include \"res://scripts/core/hd/render/shaders/").replace(", alpha_to_coverage", ", depth_draw_always")
		_bakers[from.shader] = sh
	var m: ShaderMaterial = from.duplicate()
	m.shader = _bakers[from.shader]
	return m


func _take() -> void:
	var p: Array = _shot[0]
	(_shot[1] as Node).queue_free()
	_shot = []
	var from := RenderingServer.texture_get_rd_texture(_world.get_texture().get_rid())
	if from.is_valid():
		_rd.texture_copy(from, _store, Vector3.ZERO, Vector3(made % _columns * PAGE, made / _columns * PAGE, 0), Vector3(PAGE, PAGE, 1), 0, 0, 0, 0)
	for cut in [false, true]:
		var v := PackedVector3Array()
		var uv := PackedVector2Array()
		for x: Dictionary in p[1]:
			if x.cut != cut: continue
			var bytes: PackedByteArray = _bytes[x.slot][0]
			for i in x.corners.size():
				var c: int = x.corners[i] * 12
				v.append(Vector3(bytes.decode_float(c), bytes.decode_float(c + 4), bytes.decode_float(c + 8)))
				uv.append((x.places[i] + Vector2(made % _columns, made / _columns)) / Vector2(_columns, _rows))
		if v.is_empty(): continue
		var a := []
		a.resize(Mesh.ARRAY_MAX)
		a[Mesh.ARRAY_VERTEX] = v
		a[Mesh.ARRAY_TEX_UV] = uv
		var m := MeshInstance3D.new()
		m.mesh = ArrayMesh.new()
		m.mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)
		m.material_override = _materials[int(cut)]
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		m.visible = false
		add_child(m)
		_parts.append(m)
	made += 1
	if _plan.is_empty(): _show()


## All at once, so that nobody sees it happen.
func _show() -> void:
	HdLight.shadow_quality(HdLight.main_quality)
	for s: HdMap.Pieces.Slot in _slots:
		if s.still == 0 or not is_instance_valid(s.node): continue
		s.kept = true
		s.node.visible = false
	for m in _parts: m.visible = true
	_world.queue_free()
	_world = null


func forget() -> void:
	_plan.clear()
	_shot.clear()
	_slots.clear()
	for m in _parts: m.queue_free()
	_parts.clear()
	if _world: _world.queue_free()
	_world = null
	_free_store()


func _free_store() -> void:
	if _picture: _picture.texture_rd_rid = RID()
	_picture = null
	if _store.is_valid(): _rd.free_rid(_store)
	_store = RID()


func _exit_tree() -> void:
	if _task >= 0: WorkerThreadPool.wait_for_task_completion(_task)
	_task = -1
	_free_store()
