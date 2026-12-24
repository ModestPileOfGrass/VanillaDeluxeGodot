class_name HdTiles
extends Node3D
## Standing things as finished pictures. A thing that does not move is drawn once with everything High has (sun, shadows, dark
## corners, lens blur) into a store of small tiles. After that only the tiles are on the screen: one draw call for a whole sheet, no
## light, no shadow, no shape. The things themselves live in a world of their own that nobody looks at, so they cost nothing.
##
##   possible()                          false on OpenGL: draw the things themselves there
##   open(theme, maker, slots, fine)     light of this look. slots: how many tiles are kept. fine: picture dots per dot of the screen
##   add_sheet(node, factor, boxes)      node: any Node3D, it moves into the hidden world and keeps its place there. factor: how fast it
##                                       scrolls (1 = with the level). boxes: where something is, in the node's own units (1 = 1 DS pixel)
##   redraw(sheet, box)                  something there has changed
##   show_part(sheet, box)               every drawn picture: this box of the sheet is needed now. Moves nothing by itself
##   sheet.node_out                      the drawn sheet, a child of this node, in the same units. Place it like the thing itself
##   sheet.table                         after with_table(sheet): a texture that says where in the store a cell is, for shapes that take
##                                       their colour from the picture: R = place + 1 (0 = none) at texel (cell mod TABLE). See place_of
##                                       in shaders/hd_tiles.gdshaderinc
##   busy()                              pictures that are needed now and are not there yet
##
## A tile is not quite flat: at 9 x 9 places it stands as far in front of its card as the thing on it does (relief). So the tiles move against
## each other and in themselves like the real shapes when the camera goes by.
## One shot per drawn picture. Only the first one of a sheet is large. The camera is straight (no perspective), so tiles always fit together.

const TILE := 64.0              # DS pixels
var EDGE := 24                  # dots of a shot around its tiles, for the lens blur and the relief
const PAD := 2                  # dots around a tile, so that smooth edges find their neighbour
const DEEP := 400.0             # how far things of a sheet may stand before or behind it, in its own units
const SHADER := preload("shaders/hd_tiles.gdshader")

const MOST := 4                 # tiles across in one shot
const TABLE := Vector2i(64, 32)   # cells, comes round again after that

class Sheet:
	var table: ImageTexture
	var table_picture: Image
	var node: Node3D            # the things, in the hidden world
	var node_out: MultiMeshInstance3D
	var factor := 1.0
	var boxes: Array[Rect2] = []
	var slots := {}             # cell -> place in the store
	var wrong := {}             # cell -> it has to be drawn again
	var empty := {}             # cell -> nothing is there
	var need := Rect2i()
	var period := 0             # tiles until the picture repeats itself sideways, 0 = never
	var listed := Rect2i()

## Remembers where the hidden camera's depth picture is.
class Depth extends CompositorEffect:
	var picture := RID()
	func _init() -> void:
		effect_callback_type = EFFECT_CALLBACK_TYPE_POST_OPAQUE
		access_resolved_depth = true
	func _render_callback(_type: int, data: RenderData) -> void:
		var b := data.get_render_scene_buffers() as RenderSceneBuffersRD
		picture = b.get_depth_layer(0) if b else RID()

var sheets: Array[Sheet] = []
var shots := 0                  # for tests
var _world: SubViewport
var _camera: Camera3D
var _soft: SubViewport          # the lens blur, over what the hidden camera saw
var _soft_rect := TextureRect.new()
const LENS := 1.6              # measured: as soft as the engine's own lens blur
var light: HdLight
var _rd: RenderingDevice
var _store := RID()
var _picture: Texture2DRD
var _material: ShaderMaterial
var _relief := RID()
var _relief_picture: Texture2DRD
var _measurer: Measurer
var _eye := Depth.new()
var _columns := 1
var _rows := 1
var _dots := 360                # of one tile
var _fine := 1.0
var _wanted_slots := 0
var _owner := []                # place -> [sheet, cell] or null
var _used := PackedInt32Array() # place -> number of the last picture that needed it
var _shot := []                 # what the hidden camera is drawing: [sheet, cells]
var _now := 0
var _rest := 0                  # pictures since the last shot
var _full := false
var _distance := HdCamera.distance_for(192.0)


static func possible() -> bool:
	return RenderingServer.get_rendering_device() != null


func open(theme: HdTheme, maker: StyleWorld = null, slots := 100, fine := 1.0) -> void:
	_rd = RenderingServer.get_rendering_device()
	_fine = fine
	_wanted_slots = slots
	_world = SubViewport.new()
	_world.own_world_3d = true
	_world.transparent_bg = true
	_world.render_target_update_mode = SubViewport.UPDATE_DISABLED
	_world.render_target_clear_mode = SubViewport.CLEAR_MODE_ALWAYS
	_world.msaa_3d = Viewport.MSAA_4X
	_world.positional_shadow_atlas_size = 0
	add_child(_world)
	light = HdLight.new()
	_world.add_child(light)
	light.show_finish(false)
	light.set_quality(_world, HdLight.Quality.HIGH)
	light.set_theme(theme, maker)
	var e := light.environment
	e.glow_enabled = false
	e.tonemap_mode = Environment.TONE_MAPPER_LINEAR      # the picture of the whole scene does that once, at its end
	e.tonemap_exposure = 1.0
	e.background_color = Color(0, 0, 0, 0)
	for l: Light3D in [light.key, light.fill, light.rim]: l.visible = false
	_camera = Camera3D.new()
	_camera.projection = Camera3D.PROJECTION_ORTHOGONAL
	_camera.keep_aspect = Camera3D.KEEP_HEIGHT
	_world.add_child(_camera)
	_camera.current = true
	_camera.compositor = Compositor.new()
	_camera.compositor.compositor_effects = [_eye] as Array[CompositorEffect]
	_measurer = Measurer.new()
	_soft = SubViewport.new()
	_soft.disable_3d = true
	_soft.transparent_bg = true
	_soft.render_target_update_mode = SubViewport.UPDATE_DISABLED
	add_child(_soft)
	_soft_rect.texture = _world.get_texture()
	_soft_rect.material = ShaderMaterial.new()
	_soft_rect.material.shader = preload("shaders/hd_tiles_soft.gdshader")
	_soft_rect.material.set_shader_parameter("from", _world.get_texture())
	_soft.add_child(_soft_rect)
	light._place.camera_attributes = null
	_material = ShaderMaterial.new()
	_material.shader = SHADER


func add_sheet(node: Node3D, factor: float, boxes: Array[Rect2], order := 0) -> Sheet:
	var s := Sheet.new()
	s.node = node
	s.factor = factor
	s.boxes = boxes
	if node.get_parent(): node.get_parent().remove_child(node)
	_world.add_child(node)
	HdScene._light_as_scenery(node)
	node.visible = false
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.use_custom_data = true
	mm.mesh = PlaneMesh.new()
	mm.mesh.size = Vector2(TILE, TILE)
	mm.mesh.orientation = PlaneMesh.FACE_Z
	mm.mesh.subdivide_width = 7
	mm.mesh.subdivide_depth = 7
	s.node_out = MultiMeshInstance3D.new()
	s.node_out.multimesh = mm
	s.node_out.material_override = _material.duplicate()
	s.node_out.material_override.render_priority = order
	give_store(s.node_out.material_override)
	s.node_out.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	s.node_out.custom_aabb = AABB(Vector3(-1e5, -1e5, -DEEP), Vector3(2e5, 2e5, DEEP * 2.0))
	s.node_out.layers = HdLight.SCENERY
	add_child(s.node_out)
	sheets.append(s)
	return s


func with_table(s: Sheet) -> ImageTexture:
	if s.table == null:
		s.table_picture = Image.create_empty(TABLE.x, TABLE.y, false, Image.FORMAT_RF)
		s.table = ImageTexture.create_from_image(s.table_picture)
		_list(s)
	return s.table


## The same store and measures as the drawn sheets have, for a material of your own. Call it again after `refitted`.
func give_store(m: ShaderMaterial) -> void:
	m.set_shader_parameter("store", _picture)
	m.set_shader_parameter("grid", _grid)
	m.set_shader_parameter("relief", _relief_picture)

signal refitted                  # the store is another one (window size)
var _grid := Vector4.ONE


func redraw(s: Sheet, box: Rect2) -> void:
	var c := _cells(box)
	for x in range(c.position.x, c.end.x):
		for y in range(c.position.y, c.end.y):
			var cell := Vector2i(x, y)
			s.empty.erase(cell)
			if s.slots.has(cell): s.wrong[cell] = true


func show_part(s: Sheet, box: Rect2) -> void:
	var need := _cells(box)
	if need == s.need: return
	s.need = need
	if s.period > 0 and not s.listed.encloses(need): _list(s)


func busy() -> int:
	var n := 0
	for s in sheets: n += _missing(s, 0).size()
	return n


static func _cells(box: Rect2) -> Rect2i:
	var a := Vector2i((box.position / TILE).floor())
	return Rect2i(a, Vector2i((box.end / TILE).ceil()) - a)


func _missing(s: Sheet, more: int) -> Array[Vector2i]:
	var out: Array[Vector2i] = []
	var r := s.need.grow(more)
	if s.period > 0: r = Rect2i(0, r.position.y, s.period, r.size.y)
	for x in range(r.position.x, r.end.x):
		for y in range(r.position.y, r.end.y):
			var cell := Vector2i(x, y)
			if s.slots.has(cell):
				if not s.wrong.has(cell): continue
			elif s.empty.has(cell): continue
			elif not _something(s, cell):
				s.empty[cell] = true
				continue
			out.append(cell)
	return out


static func _something(s: Sheet, cell: Vector2i) -> bool:
	var r := Rect2(Vector2(cell) * TILE, Vector2(TILE, TILE))
	for b in s.boxes:
		if b.intersects(r): return true
	return false


func _process(_delta: float) -> void:
	if _world == null: return
	_now += 1
	_fit()
	if not _shot.is_empty(): _take()
	if _dots == 0: return              # the store grows first
	for s in sheets:                                   # what is on the screen first, then what comes next
		var cells := _missing(s, 0)
		if cells.size():
			_shoot(s, _around(cells) if cells.size() > 2 else Rect2i(cells[0], Vector2i.ONE))
			return
	for s in sheets:
		if _full: break
		var cells := _missing(s, 1)
		if cells.size():
			_shoot(s, Rect2i(cells[0], Vector2i.ONE))
			return
	_rest += 1
	if _rest == 60:
		HdLight.shadow_quality(HdLight.main_quality)
		if _world.size.x > _dots + EDGE * 2:             # the large first shots needed much memory
			_world.size = Vector2i.ONE * (_dots + EDGE * 2)
			_soft.size = _world.size
			_soft_rect.size = _world.size


static func _around(cells: Array[Vector2i]) -> Rect2i:
	var r := Rect2i(cells[0], Vector2i.ONE)
	for c in cells:
		var more := r.merge(Rect2i(c, Vector2i.ONE))
		if more.size.x <= MOST and more.size.y <= MOST: r = more
	return r


## The store belongs to one size of window.
func _fit() -> void:
	var dots := maxi(16, ceili(get_viewport().get_visible_rect().size.y * _scale() * _fine / 192.0 * TILE))
	if dots == _dots and _store.is_valid(): return
	_dots = dots
	EDGE = maxi(24, dots / 14)
	_free_store()
	var one := _dots + PAD * 2
	_columns = maxi(1, 4096 / one)
	_rows = ceili(float(_wanted_slots) / _columns)
	var f := RDTextureFormat.new()
	f.format = RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM
	f.width = _columns * one
	f.height = _rows * one
	f.usage_bits = RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_TO_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_FROM_BIT
	f.add_shareable_format(RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM)
	f.add_shareable_format(RenderingDevice.DATA_FORMAT_R8G8B8A8_SRGB)
	_store = _rd.texture_create(f, RDTextureView.new())
	_rd.texture_clear(_store, Color(0, 0, 0, 0), 0, 1, 0, 1)
	_picture = Texture2DRD.new()
	_picture.texture_rd_rid = _store
	_relief = relief_store(_columns, _rows)
	_relief_picture = Texture2DRD.new()
	_relief_picture.texture_rd_rid = _relief
	var n := _columns * _rows
	_owner.clear()
	_owner.resize(n)
	_used.resize(n)
	_used.fill(-1)
	_shot.clear()
	_grid = Vector4(_columns, _rows, float(_dots) / one, float(_dots) / one)
	for s in sheets:
		s.slots.clear()
		s.wrong.clear()
		var m: ShaderMaterial = s.node_out.material_override
		give_store(m)
		s.node_out.multimesh.visible_instance_count = 0
	refitted.emit()


## The window is drawn into a viewport that may be stretched: real dots per dot of the viewport.
func _scale() -> float:
	var vp := get_viewport()
	return vp.get_stretch_transform().get_scale().y if vp else 1.0


func _shoot(s: Sheet, r: Rect2i) -> void:
	var dots := r.size * _dots + Vector2i.ONE * EDGE * 2
	if _world.size != dots:
		_world.size = dots
		_soft.size = dots
		_soft_rect.size = dots
	var lens := light._blur
	var sharp := 1.0
	if lens.dof_blur_far_enabled: sharp = 1.0 - clampf((_distance / s.factor - lens.dof_blur_far_distance) / maxf(lens.dof_blur_far_transition, 1.0), 0.0, 1.0)
	_soft_rect.material.set_shader_parameter("radius", (1.0 - sharp) * lens.dof_blur_amount * _dots / 6.0 * LENS)
	for o in sheets: o.node.visible = o == s
	var unit := s.node.global_transform.basis.get_scale().y
	var size := (Vector2(r.size) * TILE + Vector2.ONE * EDGE * 2.0 * TILE / _dots) * unit
	var middle := (Vector2(r.position) + Vector2(r.size) * 0.5) * TILE
	var at := s.node.global_transform * Vector3(middle.x, middle.y, 0)
	var away := _distance / s.factor
	_camera.size = size.y
	_camera.position = Vector3(at.x, at.y, at.z + away)
	_camera.near = away - DEEP * unit
	_camera.far = away + DEEP * unit
	light.sun.directional_shadow_mode = DirectionalLight3D.SHADOW_ORTHOGONAL
	light.sun.directional_shadow_max_distance = _camera.far
	_world.render_target_update_mode = SubViewport.UPDATE_ONCE
	_soft.render_target_update_mode = SubViewport.UPDATE_ONCE
	HdLight.shadow_quality(HdLight.Quality.HIGH)
	_rest = 0
	_shot = [s, r]
	shots += 1


func _take() -> void:
	var s: Sheet = _shot[0]
	var r: Rect2i = _shot[1]
	_shot = []
	var from := RenderingServer.texture_get_rd_texture(_soft.get_texture().get_rid())
	if not from.is_valid(): return
	var one := _dots + PAD * 2
	for x in r.size.x:
		for y in r.size.y:
			var cell := r.position + Vector2i(x, y)
			if not _something(s, cell): continue
			var n: int = s.slots.get(cell, -1)
			if n < 0: n = _free_place()
			if n < 0:                                  # more is on the screen than the store holds
				if _rows * _columns < 260 and _wanted_slots < 400:
					_wanted_slots = _rows * _columns * 3 / 2
					_dots = 0
				else: _full = true
				return
			_owner[n] = [s, cell]
			_used[n] = _now
			s.slots[cell] = n
			s.wrong.erase(cell)
			_rd.texture_copy(from, _store, Vector3(EDGE - PAD + x * _dots, EDGE - PAD + (r.size.y - 1 - y) * _dots, 0), Vector3((n % _columns) * one, n / _columns * one, 0), Vector3(one, one, 1), 0, 0, 0, 0)
			_measure(Vector2(EDGE + x * _dots, EDGE + (r.size.y - 1 - y) * _dots), Vector2i(n % _columns, n / _columns))
	_list(s)


func _measure(from: Vector2, place: Vector2i) -> void:
	_measurer.measure(_eye.picture, from, Vector2(_dots, _dots), DEEP, _relief, place)


## Works out the relief of a finished picture from the depth it was drawn with: 9 x 9 places of `to` for one picture.
class Measurer:
	var rd := RenderingServer.get_rendering_device()
	var shader := RID()
	var pipe := RID()
	var near := RID()
	func _init() -> void:
		shader = rd.shader_create_from_spirv((load("res://scripts/core/hd/render/shaders/hd_tiles_relief.glsl") as RDShaderFile).get_spirv())
		pipe = rd.compute_pipeline_create(shader)
		near = rd.sampler_create(RDSamplerState.new())
	func measure(depth: RID, from: Vector2, dots: Vector2, deep: float, to: RID, place: Vector2i) -> void:
		if not depth.is_valid() or not rd.texture_is_valid(depth): return
		var a := RDUniform.new()
		a.uniform_type = RenderingDevice.UNIFORM_TYPE_SAMPLER_WITH_TEXTURE
		a.binding = 0
		a.add_id(near)
		a.add_id(depth)
		var b := RDUniform.new()
		b.uniform_type = RenderingDevice.UNIFORM_TYPE_IMAGE
		b.binding = 1
		b.add_id(to)
		var values := PackedFloat32Array([from.x, from.y, dots.x, dots.y]).to_byte_array()
		values.append_array(PackedInt32Array([place.x, place.y]).to_byte_array())
		values.append_array(PackedFloat32Array([deep, 0]).to_byte_array())
		var list := rd.compute_list_begin()
		rd.compute_list_bind_compute_pipeline(list, pipe)
		rd.compute_list_bind_uniform_set(list, UniformSetCacheRD.get_cache(shader, 0, [a, b]), 0)
		rd.compute_list_set_push_constant(list, values, values.size())
		rd.compute_list_dispatch(list, 1, 1, 1)
		rd.compute_list_end()
	func _notification(what: int) -> void:
		if what != NOTIFICATION_PREDELETE: return
		for r: RID in [pipe, shader, near]:
			if r.is_valid(): rd.free_rid(r)


## A texture for the relief of so many pictures.
static func relief_store(columns: int, rows: int) -> RID:
	var rd := RenderingServer.get_rendering_device()
	var f := RDTextureFormat.new()
	f.format = RenderingDevice.DATA_FORMAT_R16_SFLOAT
	f.width = columns * 9
	f.height = rows * 9
	f.usage_bits = RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_STORAGE_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_TO_BIT
	var t := rd.texture_create(f, RDTextureView.new())
	rd.texture_clear(t, Color(0, 0, 0, 0), 0, 1, 0, 1)
	return t


func _free_place() -> int:
	var best := -1
	for n in _owner.size():
		if _owner[n] == null: return n
		var s: Sheet = _owner[n][0]
		if s.period > 0 or s.need.grow(1).has_point(_owner[n][1]): continue
		if best < 0 or _used[n] < _used[best]: best = n
	if best >= 0:
		var s: Sheet = _owner[best][0]
		s.slots.erase(_owner[best][1])
		_list(s)
	return best


func _list(s: Sheet) -> void:
	var mm := s.node_out.multimesh
	var i := 0
	var again := [0]
	if s.period > 0:
		s.listed = Rect2i(s.need.position.x - s.period, s.need.position.y, s.need.size.x + s.period * 2, s.need.size.y)
		again = range(floori(float(s.listed.position.x) / s.period), ceili(float(s.listed.end.x) / s.period))
	if mm.instance_count < s.slots.size() * again.size():
		mm.instance_count = maxi(s.slots.size() * again.size(), 32)
	for cell: Vector2i in s.slots:
		for k: int in again:
			mm.set_instance_transform(i, Transform3D(Basis.IDENTITY, Vector3((cell.x + k * s.period + 0.5) * TILE, (cell.y + 0.5) * TILE, 0)))
			mm.set_instance_custom_data(i, Color(s.slots[cell], 0, 0, 0))
			i += 1
	mm.visible_instance_count = i
	if s.table:
		s.table_picture.fill(Color(0, 0, 0, 0))
		for cell: Vector2i in s.slots: s.table_picture.set_pixel(posmod(cell.x, TABLE.x), posmod(cell.y, TABLE.y), Color(s.slots[cell] + 1, 0, 0))
		s.table.update(s.table_picture)


func _free_store() -> void:
	if _picture: _picture.texture_rd_rid = RID()
	_picture = null
	if _store.is_valid(): _rd.free_rid(_store)
	_store = RID()
	if _relief_picture: _relief_picture.texture_rd_rid = RID()
	_relief_picture = null
	if _relief.is_valid(): _rd.free_rid(_relief)
	_relief = RID()


func _exit_tree() -> void:
	for s in sheets:
		s.node_out.material_override.set_shader_parameter("store", null)
		s.node_out.material_override.set_shader_parameter("relief", null)
	_free_store()
