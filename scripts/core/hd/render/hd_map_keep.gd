class_name HdMapKeep
extends Node3D
## Finished pictures of everything that stands still on the world map. Each face of the ground gets a place in a store; once, one part of
## the map per drawn picture, its colours are worked out there with sun, shadows and haze exactly as on the screen. After that the
## shapes are drawn with these colours: true depth from every side, but no light and no shadow any more.
##
##   watch(map)        every step: takes the pieces that have not moved for a while
##   forget()          another map
##
## The game sends pieces only when they come near the picture. New ones are taken when they appear, and the parts of the ground on which
## their shadow falls are drawn again. A piece that changes or goes (a path opens, a mark turns blue) takes its finished picture with it.

const REST := 20                # steps without a change until a piece counts as standing
const PART := 128.0             # width of one part of the map
const PAGE := 1024              # dots of one place in the store
const PAD := 4.0
const DENSE := 1.25             # dots of the store per dot of the screen
const SHADOW := 160.0           # so far to the side a shadow reaches
const SHADERS := [preload("shaders/hd_map_kept.gdshader"), preload("shaders/hd_map_kept_cut.gdshader")]
const EVERYWHERE := AABB(Vector3(-20000, -20000, -2000), Vector3(40000, 40000, 4000))

## Pieces that were taken together.
class Lot:
	var bytes := []             # per piece: [place, look, material, cut]
	var hashes := []            # per piece: what it was
	var pages := []             # [middle, faces per piece], see HdMapUnfold
	var store := RID()
	var picture: Texture2DRD
	var at: Array[Vector2i] = [] # per page: its place in the store
	var size := Vector2i(4, 4)
	var meshes: Array[ArrayMesh] = []   # per piece, finished
	var left := 0               # pages that are not there yet
	var materials := [ShaderMaterial.new(), ShaderMaterial.new()]

static var allowed := false     # OFF until water glints and shadows of trees and figures are back: the map is drawn as before
var made := 0                   # finished parts, for tests
var wanted := 0
var _world: SubViewport
var _camera: Camera3D
var _rd: RenderingDevice
var _lots: Array[Lot] = []
var _known := {}                # what a piece is and where -> its finished node
var _todo := []                 # [lot, number of the page]
var _shot := []
var _task := -1
var _casters := []              # [what it is, middle]
var _plants := {}               # bushes that throw shadows and have cards
var _cards: HdMapCards          # being taken now
var _all_cards: Array[HdMapCards] = []
var _behind := false            # the far hills have their cards
var _height := 0
var _seen_changes := -1
var _seen_plants := -1
var _measurer: HdTiles.Measurer
var _map: HdMap


static func possible() -> bool: return allowed and RenderingServer.get_rendering_device() != null


func watch(map: HdMap) -> void:
	_map = map
	if not possible(): return
	var h := int(get_viewport().get_visible_rect().size.y * get_viewport().get_stretch_transform().get_scale().y)
	if h != _height and _lots.size(): forget()
	_height = h
	if _task >= 0: return
	var fresh: Array[HdMap.Pieces.Slot] = []
	for s in map.pieces.slots:
		if not s.used or s.waits or s.kept or s.key[1] == HdPieces.Kind.SOFT or s.place.size() == 0: continue
		if s.still < REST:
			if s.still > 0 and s.index.size() > 60: return      # large pieces first come to rest
			continue
		if s.still == REST or s.what == 0: s.what = hash([s.key, s.place, s.look])
		if _known.has(s.what): _use(s)
		elif not water(map, s): fresh.append(s)
	if _todo.size() > 0 or not _shot.is_empty() or _cards: return
	if map.pieces.changes != _seen_changes or map._plants.size() != _seen_plants:
		_seen_changes = map.pieces.changes
		_seen_plants = map._plants.size()
		_add_casters()
	if fresh.size(): _begin(fresh)
	elif _todo.is_empty(): _take_cards()


func _use(s: HdMap.Pieces.Slot) -> void:
	if s.finished and is_instance_valid(s.finished): s.finished.visible = false
	s.finished = _known[s.what]
	s.finished.visible = true
	s.kept = true
	s.node.visible = false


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


func _begin(fresh: Array[HdMap.Pieces.Slot]) -> void:
	var lot := Lot.new()
	var data := []
	for s in fresh:
		var v := s.place.size() / 16
		var cut: bool = s.key[1] == HdPieces.Kind.CUTOUT
		lot.bytes.append([s.place, s.look, s.node.material_override, cut])
		lot.hashes.append(s.what)
		data.append({place = s.place.slice(0, v * 12).to_float32_array(), index = s.index, cut = cut})
	var eye := HdMap._place(_map._now)
	var dots := _height * 0.5 * _map._now[21] * DENSE
	var part := PART if _lots.is_empty() else PART * 2.0    # what comes later is little
	_task = WorkerThreadPool.add_task(func() -> void:
		lot.pages = HdMapUnfold.pages(data, eye, dots, part, PAGE, PAD)
		var high := PackedInt32Array()
		high.resize(clampi(lot.pages.size(), 1, COLUMNS))
		for page: Array in lot.pages:             # each into the column that is lowest
			var c := 0
			for i in high.size(): if high[i] < high[c]: c = i
			lot.at.append(Vector2i(c * PAGE, high[c]))
			high[c] += page[2]
			lot.size = lot.size.max(Vector2i((c + 1) * PAGE, high[c]))
		for page: Array in lot.pages:
			for x: Dictionary in page[1]: x.mesh = HdMapKeep._bake_mesh(x, lot.bytes[x.slot])
		for slot in lot.bytes.size(): lot.meshes.append(HdMapKeep._final_mesh(lot, slot))
		_planned.call_deferred(lot))


const COLUMNS := 4              # pages side by side at most

func _planned(lot: Lot) -> void:
	WorkerThreadPool.wait_for_task_completion(_task)
	_task = -1
	if _world == null: return        # forgotten meanwhile
	lot.left = lot.pages.size()
	wanted += lot.left
	lot.store = store(lot.size.x, lot.size.y)
	lot.picture = Texture2DRD.new()
	lot.picture.texture_rd_rid = lot.store
	for k in 2:
		lot.materials[k].shader = SHADERS[k]
		lot.materials[k].set_shader_parameter("store", lot.picture)
	_lots.append(lot)
	for i in lot.pages.size(): _todo.append([lot, i])


## A texture for finished pictures, colours as they stand on the screen.
static func store(width: int, height: int) -> RID:
	var rd := RenderingServer.get_rendering_device()
	var f := RDTextureFormat.new()
	f.format = RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM
	f.width = width
	f.height = height
	f.usage_bits = RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_TO_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_FROM_BIT
	f.add_shareable_format(RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM)
	f.add_shareable_format(RenderingDevice.DATA_FORMAT_R8G8B8A8_SRGB)
	var t := rd.texture_create(f, RDTextureView.new())
	rd.texture_clear(t, Color(0, 0, 0, 0), 0, 1, 0, 1)
	return t


## A world of its own with the same sun, in which everything throws its shadow.
func _open_world() -> void:
	_rd = RenderingServer.get_rendering_device()
	if _measurer == null: _measurer = HdTiles.Measurer.new()
	_world = SubViewport.new()
	_world.own_world_3d = true
	_world.transparent_bg = true
	_world.size = Vector2i(PAGE, PAGE)
	_world.render_target_update_mode = SubViewport.UPDATE_DISABLED
	add_child(_world)
	_camera = Camera3D.new()
	_world.add_child(_camera)
	var sun: DirectionalLight3D = _map.sun.duplicate()       # always as in High, a finished picture costs the same
	sun.visible = true
	sun.shadow_enabled = HdLight._can_shadow()
	sun.light_angular_distance = 1.5
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	_world.add_child(sun)
	var scene := _map.get_parent() as HdScene
	if scene:                        # the lights of the figures shine on the map, too
		for l: Light3D in [scene.light.key, scene.light.fill, scene.light.rim]: _world.add_child(l.duplicate())
	var air := WorldEnvironment.new()
	air.environment = _map.environment.duplicate()
	air.environment.glow_enabled = false
	air.environment.background_color = Color(0, 0, 0, 0)
	_world.add_child(air)


## What throws a shadow and was not there before. Trees sway, but their shadows belong to the ground, too. Figures have LIT.
func _add_casters() -> void:
	if _world == null: _open_world()
	var from := 1e9
	var to := -1e9
	for s in _map.pieces.slots:
		if not s.used or s.key[1] == HdPieces.Kind.SOFT or s.key[6] != 0 and s.still < REST or s.place.size() == 0: continue
		var place := s.place.slice(0, s.place.size() / 16 * 12).to_float32_array()
		var low := 1e9
		var high := -1e9
		for i in place.size() / 3:
			low = minf(low, place[i * 3])
			high = maxf(high, place[i * 3])
		var middle := (low + high) * 0.5
		var here := Vector3(middle, place[1], place[2])
		if _casters.any(func(c: Array) -> bool: return c[0] == s.key and absf(c[1].x - here.x) < 12.0 and absf(c[1].z - here.z) < 24.0): continue
		_casters.append([s.key, here])
		var m := MeshInstance3D.new()
		m.mesh = ArrayMesh.new()
		RenderingServer.mesh_add_surface(m.mesh.get_rid(), {"primitive": Mesh.PRIMITIVE_TRIANGLES, "format": _map.pieces._format, "vertex_count": s.place.size() / 16,
			"index_count": s.index.size() / 2, "vertex_data": s.place, "attribute_data": s.look, "index_data": s.index, "aabb": EVERYWHERE})
		m.custom_aabb = EVERYWHERE
		m.material_override = s.node.material_override
		m.set_instance_shader_parameter("now_place", Vector4(0, 0, 0, 1))
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_SHADOWS_ONLY
		_world.add_child(m)
		from = minf(from, low)
		to = maxf(to, high)
	for name in _map._plants:
		if _plants.has(name): continue
		_plants[name] = null
		var p: Node3D = _map._plants[name].duplicate()
		p.visible = true
		for g: GeometryInstance3D in p.find_children("*", "GeometryInstance3D", true, false):
			g.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_SHADOWS_ONLY
			var b: AABB = p.get_child(0).transform * g.get_aabb() if p.get_child_count() else AABB()
			from = minf(from, b.position.x)
			to = maxf(to, b.end.x)
		for c: Node3D in p.get_children():
			from = minf(from, c.position.x - 60.0)
			to = maxf(to, c.position.x + 60.0)
		_world.add_child(p)
	for lot in _lots:
		for i in lot.pages.size():
			if lot.pages[i][0] > from - PART * 0.5 - SHADOW and lot.pages[i][0] < to + PART * 0.5 + SHADOW: _todo.append([lot, i])


func _process(_delta: float) -> void:
	if _world == null: return
	if not _shot.is_empty(): _take()
	if _cards:
		if _cards.step():
			_cards.show_all()
			_all_cards.append(_cards)
			_cards = null
			_world.msaa_3d = Viewport.MSAA_DISABLED
			_end()
		return
	if _todo.is_empty(): return
	var job: Array = _todo.pop_front()
	var lot: Lot = job[0]
	var page: Array = lot.pages[job[1]]
	var group := Node3D.new()
	_world.add_child(group)
	for x: Dictionary in page[1]:            # one mesh per piece of the game: each has its own picture
		var m := MeshInstance3D.new()
		m.mesh = x.mesh
		m.custom_aabb = EVERYWHERE
		m.material_override = _bake_material(lot.bytes[x.slot][2])
		m.set_instance_shader_parameter("now_place", Vector4(0, 0, 0, 1))
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		group.add_child(m)
	var eye := HdMap._place(_map._now)
	eye.origin.x = page[0]
	_camera.transform = eye
	_camera.fov = _map.camera.fov
	_camera.near = _map.camera.near
	_camera.far = _map.camera.far
	_camera.current = true
	HdLight.shadow_quality(HdLight.Quality.HIGH)
	_world.render_target_update_mode = SubViewport.UPDATE_ONCE
	_shot = [lot, job[1], group]


## The faces of one piece as they are, and where in the store each corner lies (UV2). Bytes as HdPieces sends them, UV2 between.
static func _bake_mesh(x: Dictionary, piece: Array) -> ArrayMesh:
	const F := Mesh.ARRAY_FORMAT_VERTEX | Mesh.ARRAY_FORMAT_NORMAL | Mesh.ARRAY_FORMAT_COLOR | Mesh.ARRAY_FORMAT_TEX_UV | Mesh.ARRAY_FORMAT_TEX_UV2 \
		| Mesh.ARRAY_FORMAT_CUSTOM0 | Mesh.ARRAY_CUSTOM_RGB_FLOAT << Mesh.ARRAY_FORMAT_CUSTOM0_SHIFT | RenderingServer.ARRAY_FLAG_FORMAT_CURRENT_VERSION
	var from: PackedByteArray = piece[0]
	var look: PackedByteArray = piece[1]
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
	m.set_shader_parameter("detail", 1.0)
	return m


func _take() -> void:
	var lot: Lot = _shot[0]
	var i: int = _shot[1]
	(_shot[2] as Node).queue_free()
	_shot = []
	var from := RenderingServer.texture_get_rd_texture(_world.get_texture().get_rid())
	if from.is_valid():
		_rd.texture_copy(from, lot.store, Vector3.ZERO, Vector3(lot.at[i].x, lot.at[i].y, 0), Vector3(PAGE, lot.pages[i][2], 1), 0, 0, 0, 0)
	if lot.left > 0:
		lot.left -= 1
		made += 1
		if lot.left == 0: _finish(lot)
	if _todo.is_empty(): _end()


## A lot appears all at once, so that nobody sees it happen. watch() puts the finished pieces in the place of the living ones.
func _finish(lot: Lot) -> void:
	for slot in lot.bytes.size():
		var m := MeshInstance3D.new()
		m.mesh = lot.meshes[slot]
		m.material_override = lot.materials[int(lot.bytes[slot][3])]
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		m.visible = false
		add_child(m)
		_known[lot.hashes[slot]] = m
	for s in _map.pieces.slots:
		if s.used and not s.kept and s.still >= REST and _known.has(s.what): _use(s)


static func _final_mesh(lot: Lot, slot: int) -> ArrayMesh:
	var bytes: PackedByteArray = lot.bytes[slot][0]
	var v := PackedVector3Array()
	var uv := PackedVector2Array()
	for i in lot.pages.size():
		for x: Dictionary in lot.pages[i][1]:
			if x.slot != slot: continue
			for k in x.corners.size():
				var c: int = x.corners[k] * 12
				v.append(Vector3(bytes.decode_float(c), bytes.decode_float(c + 4), bytes.decode_float(c + 8)))
				uv.append((x.places[k] * PAGE + Vector2(lot.at[i])) / Vector2(lot.size))
	var m := ArrayMesh.new()
	if v.size():
		var a := []
		a.resize(Mesh.ARRAY_MAX)
		a[Mesh.ARRAY_VERTEX] = v
		a[Mesh.ARRAY_TEX_UV] = uv
		m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)
	return m


## Bushes that have no cards yet, and the far hills with the first ones.
func _take_cards() -> void:
	if _lots.is_empty(): return
	var found := []
	for name in _map._plants:
		if _plants.get(name) == null and _plants.has(name):
			_plants[name] = true
			found.append(_map._plants[name])
			if _behind: break                # one group after the other
	if found.is_empty() and _behind: return
	_cards = HdMapCards.new()
	add_child(_cards)
	_world.msaa_3d = Viewport.MSAA_4X
	_cards.open(_world, _map, _height * 0.5 * _map._now[21] * DENSE, found, not _behind, _measurer)
	_behind = true


func _end() -> void:
	HdLight.shadow_quality(HdLight.main_quality)
	if _lots.size(): _map.settled(true)


func forget() -> void:
	_todo.clear()
	_shot.clear()
	_known.clear()
	_casters.clear()
	_plants.clear()
	_behind = false
	_seen_changes = -1
	made = 0
	wanted = 0
	if _cards: _cards.forget()
	for c in _all_cards: c.forget()
	_all_cards.clear()
	_cards = null
	for c in get_children(): c.queue_free()
	_world = null
	_free_stores()
	if _map:
		for s in _map.pieces.slots:
			if s.kept:
				s.kept = false
				s.finished = null
				s.node.visible = s.used
		_map.settled(false)


func _free_stores() -> void:
	for lot in _lots:
		if lot.picture: lot.picture.texture_rd_rid = RID()
		if lot.store.is_valid(): RenderingServer.get_rendering_device().free_rid(lot.store)
	_lots.clear()


func _exit_tree() -> void:
	if _task >= 0: WorkerThreadPool.wait_for_task_completion(_task)
	_task = -1
	_free_stores()
