class_name HdPieces
extends MeshInstance3D
## The 3D models of the DS game itself, with smooth light, real shadows and motion between two steps.
## Used for everything that nobody replaces with a better model. New data arrives once per game step; in between only two
## numbers per drawn frame change, the graphics card does the rest.

const SHADERS := [preload("shaders/hd_piece_solid.gdshader"), preload("shaders/hd_piece_cut.gdshader"), preload("shaders/hd_piece_soft.gdshader")]
enum Kind { SOLID, CUTOUT, SOFT, SHADOW_MASK, SHADOW_DRAW }
const TILE := 16.0
const PARTICLES := 3            # class of the effects: smoke, fire, sparks. They cover each other in the order of the list, like on the DS
const FOG := 32                 # flag of a piece in the colour of the list d3_fog
const FORWARD := {0xd5: 16.0, 3: 4.0}   # class -> how far to the front. The turning gates in pipes lie on the wall of bricks, not in it. Smoke is not cut off by the ground

var hidden_objects := {}        # object id -> true: another module draws this object
var hide_blocks := false        # the scenery draws ? blocks, bricks and coins itself
var hide_liquids := false       # HdLiquids draws water, lava and poison
var wipe: HdWipe                # takes the mask that opens and closes a level
var pieces := 0                 # drawn now, for tests

var _format: int
var _pictures := {}             # texture key -> ImageTexture
var _materials := {}


## Every object of the game has a mesh of its own, so a correction can move it (HdFeed.moves). This node has the rest.
class Thing:
	var node: MeshInstance3D
	var seen := false           # in the newest step
	var place := Vector3.ZERO   # of the object when it was last seen
	var known := false          # is that place known?
	var now := Vector3.ZERO     # offsets of that step, for a thing that is held
	var last := Vector3.ZERO
	var front := 0.0

var objects := {}               # object id -> Thing
var _free: Array[MeshInstance3D] = []


func _init() -> void:
	_prepare(self)
	_format = Mesh.ARRAY_FORMAT_VERTEX | Mesh.ARRAY_FORMAT_NORMAL | Mesh.ARRAY_FORMAT_COLOR | Mesh.ARRAY_FORMAT_TEX_UV \
		| Mesh.ARRAY_FORMAT_CUSTOM0 | Mesh.ARRAY_CUSTOM_RGB_FLOAT << Mesh.ARRAY_FORMAT_CUSTOM0_SHIFT | Mesh.ARRAY_FORMAT_INDEX \
		| RenderingServer.ARRAY_FLAG_FORMAT_CURRENT_VERSION


## One small piece in the same format as all that the core sends, so that the graphics card can get ready for them.
static func sample_mesh() -> ArrayMesh:
	var a := []
	a.resize(Mesh.ARRAY_MAX)
	a[Mesh.ARRAY_VERTEX] = PackedVector3Array([Vector3(0, 0, 0), Vector3(1, 0, 0), Vector3(0, 1, 0)])
	a[Mesh.ARRAY_NORMAL] = PackedVector3Array([Vector3.BACK, Vector3.BACK, Vector3.BACK])
	a[Mesh.ARRAY_COLOR] = PackedColorArray([Color.WHITE, Color.WHITE, Color.WHITE])
	a[Mesh.ARRAY_TEX_UV] = PackedVector2Array([Vector2.ZERO, Vector2.RIGHT, Vector2.DOWN])
	a[Mesh.ARRAY_CUSTOM0] = PackedFloat32Array([0, 0, 0, 1, 0, 0, 0, 1, 0])
	a[Mesh.ARRAY_INDEX] = PackedInt32Array([0, 1, 2])
	var mesh := ArrayMesh.new()
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a, [], {}, Mesh.ARRAY_CUSTOM_RGB_FLOAT << Mesh.ARRAY_FORMAT_CUSTOM0_SHIFT)
	return mesh


static func _prepare(node: MeshInstance3D) -> void:
	node.mesh = ArrayMesh.new()
	node.custom_aabb = AABB(Vector3(-20000, -20000, -2000), Vector3(40000, 40000, 4000))   # never culled as a whole
	node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF   # they have a soft one on the ground, see HdStage


func _thing(id: int) -> Thing:
	var t: Thing = objects.get(id)
	if t == null:
		t = Thing.new()
		if _free.is_empty():
			t.node = MeshInstance3D.new()
			_prepare(t.node)
			add_child(t.node)
		else:
			t.node = _free.pop_back()
			t.node.visible = true
		objects[id] = t
	if not t.seen:
		t.seen = true
		RenderingServer.mesh_clear(t.node.mesh.get_rid())
	return t


func update(feed: HdFeed) -> void:
	var l := feed.lists
	if not l.has("d3_batch"):
		return
	RenderingServer.mesh_clear(mesh.get_rid())
	for t: Thing in objects.values():
		t.seen = false
	pieces = 0
	if wipe: wipe.clear()
	var row := 0                    # place of a particle in the list
	var b: PackedInt32Array = l.d3_batch
	var f: PackedFloat32Array = l.d3_batch_f
	for i in b.size() / HdFeed.Batch.SIZE:
		var o := i * HdFeed.Batch.SIZE
		var kind := b[o + HdFeed.Batch.KIND]
		var vertices := b[o + HdFeed.Batch.VERTICES]
		if vertices == 0 or kind > Kind.SOFT or hidden_objects.has(b[o + HdFeed.Batch.OBJECT]) and b[o + HdFeed.Batch.OBJECT] != 0:
			continue
		if hide_liquids and (HdLiquids.draws(b[o + HdFeed.Batch.OBJECT_KIND]) or HdLiquids.is_sheet(b, o, f)):
			continue
		if hide_blocks and _is_block(feed, b, f, i):
			continue
		if wipe and HdWipe.is_wipe(b, o, f):
			wipe.take(feed, b, o, _pictures.get(l.d3_tex[b[o + HdFeed.Batch.TEXTURE] * 3]) if b[o + HdFeed.Batch.TEXTURE] >= 0 else null)
			continue
		var place := b[o + HdFeed.Batch.PLACE]
		var look := b[o + HdFeed.Batch.LOOK]
		var index := b[o + HdFeed.Batch.INDEX]
		var indices := b[o + HdFeed.Batch.INDICES]
		var turn := 0
		if b[o + HdFeed.Batch.OBJECT_KIND] == PARTICLES and kind == Kind.SOFT:
			row = mini(row + 1, 18)     # liquids have 20
			turn = row
		var id := b[o + HdFeed.Batch.OBJECT]
		if id != 0: _thing(id).front = FORWARD.get(b[o + HdFeed.Batch.OBJECT_KIND], 0.0)
		RenderingServer.mesh_add_surface((_thing(id).node.mesh if id != 0 else mesh).get_rid(), {
			"primitive": Mesh.PRIMITIVE_TRIANGLES, "format": _format, "vertex_count": vertices, "index_count": indices,
			"vertex_data": l.d3_place.slice(place, place + vertices * 16),
			"attribute_data": l.d3_look.slice(look, look + vertices * 24),
			"index_data": l.d3_index.slice(index, index + indices * 2),
			"aabb": custom_aabb, "material": _material(l, b, o, turn).get_rid()})
		pieces += 1
	for id: int in objects.keys():
		var t: Thing = objects[id]
		if t.seen:
			t.now = feed.piece_offset(false)
			t.last = feed.piece_offset(true)
			t.now.z += t.front
			t.last.z += t.front
			if feed.inside.has(id):
				t.now += HdFeed.INTO
				t.last += HdFeed.INTO
			t.known = feed.others.has(id)
			t.place = feed.others.get(id, Vector3.ZERO)
		elif not (t.known and feed.held.has(id)):   # gone for sure
			t.node.visible = false
			_free.append(t.node)
			objects.erase(id)


## Every drawn frame. t: moment between the last step (0) and this one (1).
func show_moment(feed: HdFeed, t: float) -> void:
	var now := feed.piece_offset(false)
	var last := feed.piece_offset(true)
	set_instance_shader_parameter("now_place", Vector4(now.x, now.y, now.z, t))
	set_instance_shader_parameter("last_place", Vector4(last.x, last.y, last.z, 0.0))
	for id: int in objects:
		var thing: Thing = objects[id]
		var move: Vector3 = feed.moves.get(id, Vector3.ZERO)
		var a := thing.now
		var b := thing.last
		var moment := t
		if not thing.seen:   # held: its last picture stands still at the place the view gives
			move = feed.held.get(id, thing.place) - thing.place
			moment = 1.0
		thing.node.set_instance_shader_parameter("now_place", Vector4(a.x + move.x, a.y + move.y, a.z, moment))
		thing.node.set_instance_shader_parameter("last_place", Vector4(b.x + move.x, b.y + move.y, b.z, 0.0))


## A square of one tile that lies on the tile grid: the level map draws ? blocks, bricks and coins like this. Lifts, moving pipes and
## springy platforms look the same while they stand still on the grid, so it must really be the map.
const LEVEL_MAP := 0x12f

func _is_block(feed: HdFeed, b: PackedInt32Array, f: PackedFloat32Array, i: int) -> bool:
	var o := i * HdFeed.Batch.SIZE
	if b[o + HdFeed.Batch.OBJECT_KIND] != LEVEL_MAP or b[o + HdFeed.Batch.MODEL] >= 0 or b[o + HdFeed.Batch.FLAGS] & 1 == 0:
		return false
	var left := f[i * 8 + 1] + feed.camera.x
	var top := f[i * 8 + 2] + feed.camera.y
	return absf(left - roundf(left / TILE) * TILE) < 1.05 and absf(top - roundf(top / TILE) * TILE) < 1.05   # drawn at whole pixels, the camera stands between them


## What the game mixes over things that were hit. a = how much of it, 0 on the world map, where fog is distance.
static func fog_of(l: Dictionary) -> Color:
	var f: PackedFloat32Array = l.get("d3_fog", PackedFloat32Array())
	var info: PackedInt32Array = l.get("d3_info", PackedInt32Array())
	return Color(f[0], f[1], f[2], f[3]) if f.size() == 4 and info.size() > 4 and info[4] else Color(0, 0, 0, 0)


func _take_pictures(l: Dictionary) -> void:
	var info: PackedInt32Array = l.d3_tex_i
	for i in info.size() / 5:
		var at := info[i * 5 + 4]
		if at < 0:
			continue
		var w := info[i * 5]
		var h := info[i * 5 + 1]
		var image := Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, l.d3_pixels.slice(at, at + w * h * 4))
		image.generate_mipmaps()
		_pictures[l.d3_tex[i * 3]] = ImageTexture.create_from_image(image)


func _material(l: Dictionary, b: PackedInt32Array, o: int, turn := 0) -> ShaderMaterial:
	var t := b[o + HdFeed.Batch.TEXTURE]
	var key: int = l.d3_tex[t * 3] if t >= 0 else 0
	var kind := b[o + HdFeed.Batch.KIND]
	var wrap_s := b[o + HdFeed.Batch.WRAP_S]
	var wrap_t := b[o + HdFeed.Batch.WRAP_T]
	var lit := b[o + HdFeed.Batch.LIT]
	var flash := fog_of(l) if b[o + HdFeed.Batch.FLAGS] & FOG else Color(0, 0, 0, 0)
	var name := [key, kind, wrap_s, wrap_t, lit, flash, turn]
	if _materials.has(name):
		return _materials[name]
	var m := ShaderMaterial.new()
	m.shader = SHADERS[kind]
	m.render_priority = turn
	m.set_shader_parameter("picture", _pictures.get(key))
	m.set_shader_parameter("wrap", Vector4(wrap_s, wrap_t, 1.0 if _pictures.has(key) else 0.0, 0.0))
	m.set_shader_parameter("lit", float(lit))
	m.set_shader_parameter("flash", Vector4(flash.r, flash.g, flash.b, flash.a))
	if key == 0 or _pictures.has(key):      # else its picture may still come
		_materials[name] = m
	return m


func forget() -> void:
	mesh.clear_surfaces()
	for t: Thing in objects.values():
		t.node.queue_free()
	objects.clear()
	_materials.clear()
