class_name HdLiquids
extends Node3D
## Water, lava and poison of a level as real surfaces. The game says where the surface is (in every step, it can rise and
## fall), this draws it: a front you look through, a lit upper side and waves. Child of HdStage, so it lies in front of the
## characters like in the original.

const KINDS := {0x116: 0, 0x117: 1, 0x119: 2}   # class of the game object -> look
const SHADER := preload("shaders/hd_liquid.gdshader")
const DEEP := 420.0
const WIDE := 1100.0

var _nodes := {}     # object id -> MeshInstance3D
var _at := {}        # object id -> [height now, height one step ago]
var _materials := []
static var _mesh: ArrayMesh


static func draws(kind: int) -> bool: return KINDS.has(kind)


## Mummipokey brings a sheet of sand along that hides him while he comes out of the ground.
const SAND_WORM := 0x80
const SAND := preload("../world/shaders/sinking_sand.gdshader")
var _sheet: MeshInstance3D
var _sheet_at := [Vector3.ZERO, Vector3.ZERO]   # upper left corner now and one step ago

static func is_sheet(b: PackedInt32Array, o: int, boxes: PackedFloat32Array) -> bool:
	var i := o / HdFeed.Batch.SIZE * 8
	return b[o + HdFeed.Batch.OBJECT_KIND] == SAND_WORM and b[o + HdFeed.Batch.VERTICES] == 4 and boxes[i + 3] - boxes[i + 1] > 256.0


func _find_sheet(feed: HdFeed, b: PackedInt32Array, place: PackedByteArray) -> void:
	var boxes: PackedFloat32Array = feed.lists.get("d3_batch_f", PackedFloat32Array())
	for i in b.size() / HdFeed.Batch.SIZE:
		var o := i * HdFeed.Batch.SIZE
		if not is_sheet(b, o, boxes): continue
		var box := AABB()
		for v in 4:
			var p := Vector3(place.decode_float(b[o] + v * 12), place.decode_float(b[o] + v * 12 + 4), 0)
			box = AABB(p, Vector3.ZERO) if v == 0 else box.expand(p)
		var corner := Vector3(box.position.x, box.end.y, 0) + feed.piece_offset(false)
		if _sheet == null:
			_sheet = MeshInstance3D.new()
			var m := HdMesh.new()
			for q in [[0, 0], [1, 0], [1, 1], [0, 1]]: m.vert(Vector3(q[0] * box.size.x, -q[1] * box.size.y, 0), Vector3.BACK, Vector2(q[0] * box.size.x, q[1] * box.size.y))
			m.quad(0, 1, 2, 3)
			_sheet.mesh = m.build()
			var material := ShaderMaterial.new()
			material.shader = SAND
			material.set_shader_parameter("noise", HdTheme.noise())
			_sheet.material_override = material
			_sheet.layers = HdLight.SCENERY
			_sheet.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			add_child(_sheet)
			_sheet_at = [corner, corner]
		_sheet_at = [corner, _sheet_at[0] if (_sheet_at[0] as Vector3).distance_to(corner) < 40.0 else corner]
		return
	if _sheet:
		_sheet.queue_free()
		_sheet = null


func update(feed: HdFeed) -> void:
	var b: PackedInt32Array = feed.lists.get("d3_batch", PackedInt32Array())
	var place: PackedByteArray = feed.lists.get("d3_place", PackedByteArray())
	_find_sheet(feed, b, place)
	var seen := {}
	for i in b.size() / HdFeed.Batch.SIZE:
		var o := i * HdFeed.Batch.SIZE
		var kind := b[o + HdFeed.Batch.OBJECT_KIND]
		if not KINDS.has(kind) or b[o + HdFeed.Batch.VERTICES] < 8: continue
		var id := b[o + HdFeed.Batch.OBJECT] * 8 + int(KINDS[kind])
		if seen.has(id): continue
		seen[id] = true
		var top := -1e9
		for v in b[o + HdFeed.Batch.VERTICES]: top = maxf(top, place.decode_float(b[o] + v * 12 + 4))
		var sum := 0.0
		var n := 0
		for v in b[o + HdFeed.Batch.VERTICES]:   # the upper row of the waves, its middle is the surface
			var y := place.decode_float(b[o] + v * 12 + 4)
			if y > top - 9.0:
				sum += y
				n += 1
		var height := sum / n + feed.piece_offset(false).y
		var had: Array = _at.get(id, [height, height])
		_at[id] = [height, had[0] if absf(had[0] - height) < 24.0 else height]
		if not _nodes.has(id): _nodes[id] = _make(KINDS[kind])
	for id in _nodes.keys():
		if not seen.has(id):
			_nodes[id].queue_free()
			_nodes.erase(id)
			_at.erase(id)


func show_moment(feed: HdFeed, t: float, camera: Vector3) -> void:
	for id in _nodes:
		_nodes[id].position = Vector3(camera.x, lerpf(_at[id][1], _at[id][0], t), 12.0)
	if _sheet: _sheet.position = (_sheet_at[1] as Vector3).lerp(_sheet_at[0], t) * Vector3(1, 1, 0)
	for m: ShaderMaterial in _materials: m.set_shader_parameter("clock", lerpf(feed.last_time, feed.time, t))


func _make(look: int) -> MeshInstance3D:
	if _mesh == null: _mesh = _build()
	while _materials.size() < 3:
		var m := ShaderMaterial.new()
		m.shader = SHADER
		var n := _materials.size()
		m.set_shader_parameter("kind", n)
		m.set_shader_parameter("noise", HdTheme.noise())
		m.set_shader_parameter("light", [Color("#ffe6c0"), Color("#ffe070"), Color("#ff9af0")][n])
		m.set_shader_parameter("body", [Color("#3f9cc0"), Color("#f0500c"), Color("#a020a0")][n])
		m.set_shader_parameter("deep", [Color("#1c4c84"), Color("#7a1404"), Color("#3c0c58")][n])
		m.set_shader_parameter("clear", [0.42, 1.0, 0.86][n])
		m.render_priority = 20
		_materials.append(m)
	var node := MeshInstance3D.new()
	node.mesh = _mesh
	node.material_override = _materials[look]
	node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	node.custom_aabb = AABB(Vector3(-WIDE, -DEEP, -80), Vector3(WIDE * 2, DEEP * 2, 200))
	add_child(node)
	return node


# Front (UV.y = depth below the surface) and upper side (UV.y < 0) that leads back.
static func _build() -> ArrayMesh:
	var m := HdMesh.new()
	var cols := 360
	var rows := [[0.0, -46.0, -1.0], [0.0, 0.0, 0.0], [-3.0, 0.0, 3.0], [-9.0, 0.0, 9.0], [-DEEP, 0.0, DEEP]]
	for r in rows:
		for i in cols + 1:
			var x := WIDE * (float(i) / cols - 0.5)
			m.vert(Vector3(x, r[0], r[1]), Vector3.UP if r[2] < 0.0 else Vector3.BACK, Vector2(x, r[2]))
	m.grid(0, rows.size(), cols + 1)
	return m.build()
