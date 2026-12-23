class_name HdMap
extends Node3D
## The world map in Deluxe: the game's own map, drawn from the game's camera with real light, shadows, haze and distance.
## Its flat pictures of trees become real bushes, meadows get grass, water gets waves. What the game moves (Mario, clouds,
## bridges, enemies) comes from the running game in every step, so nothing can be in another place than in the original.
##
##   step(feed)               after every game step
##   show_moment(feed, t)     every drawn frame, moves the camera
##   can_show                 false until there is a map
##   environment              light and air, HdScene puts it into the picture while the map is shown

const MAP := 9        # number of the scene in the state list
const DS := Vector2(256.0, 192.0)

var can_show := false
var environment := Environment.new()
var camera := Camera3D.new()
var sun := DirectionalLight3D.new()
var pieces := Pieces.new()
var _now := PackedFloat32Array()
var _last := PackedFloat32Array()
var _sky := MeshInstance3D.new()
var _plants := {}      # key of a group of trees -> node
var _shapes: HdShapes
var _look: HdTheme


## The models of the map with their own shaders.
class Pieces extends HdPieces:
	const MAP_SHADERS := [preload("shaders/hd_map_solid.gdshader"), preload("shaders/hd_map_cut.gdshader"), preload("shaders/hd_map_soft.gdshader")]
	var trees := {}     # texture key -> it is a tree
	var skip := {}      # texture key -> drawn as real plants

	func _prepare_map(node: MeshInstance3D) -> void: node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON

	func _is_block(feed: HdFeed, b: PackedInt32Array, _f: PackedFloat32Array, i: int) -> bool:
		var t := b[i * HdFeed.Batch.SIZE + HdFeed.Batch.TEXTURE]
		return t >= 0 and skip.has(feed.lists.d3_tex[t * 3])

	func _material(l: Dictionary, b: PackedInt32Array, o: int) -> ShaderMaterial:
		var t := b[o + HdFeed.Batch.TEXTURE]
		var key: int = l.d3_tex[t * 3] if t >= 0 else 0
		var kind := b[o + HdFeed.Batch.KIND]
		var order := mini(b[o + HdFeed.Batch.ORDER] / 4, 100) if kind == Kind.SOFT else 0
		var name := [key, kind, b[o + HdFeed.Batch.WRAP_S], b[o + HdFeed.Batch.WRAP_T], b[o + HdFeed.Batch.LIT], b[o + HdFeed.Batch.DEPTH_EQUAL], order]
		if _materials.has(name): return _materials[name]
		var m := ShaderMaterial.new()
		m.shader = MAP_SHADERS[kind]
		m.set_shader_parameter("picture", _pictures.get(key))
		m.set_shader_parameter("noise", HdTheme.noise())
		m.set_shader_parameter("wrap", Vector4(name[2], name[3], 1.0 if _pictures.has(key) else 0.0, 0.0))
		m.set_shader_parameter("lit", float(name[4]))
		m.set_shader_parameter("nearer", 0.4 if name[5] else 0.0)
		m.render_priority = order
		_materials[name] = m
		return m

	func show_map(t: float) -> void:
		for node: MeshInstance3D in [self] + objects.values().map(func(x: Thing) -> MeshInstance3D: return x.node):
			node.set_instance_shader_parameter("now_place", Vector4(0, 0, 0, t))
			node.set_instance_shader_parameter("last_place", Vector4.ZERO)
			node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON


func _init() -> void:
	add_child(camera)
	add_child(pieces)
	pieces.hide_blocks = true  # asks _is_block for every piece
	camera.near = 40.0
	camera.far = 4000.0
	add_child(sun)
	sun.rotation_degrees = Vector3(-44, -52, 0)
	sun.light_color = Color("#ffd2a0")
	sun.light_energy = 1.25
	sun.shadow_enabled = HdLight._can_shadow()
	sun.shadow_bias = 0.9
	sun.shadow_normal_bias = 4.0
	sun.shadow_blur = 1.6
	sun.light_angular_distance = 1.5
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	sun.directional_shadow_max_distance = 900.0
	var e := environment
	e.background_mode = Environment.BG_COLOR
	e.background_color = Color("#c98fa6")
	e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	e.ambient_light_color = Color("#b4b4e4")
	e.ambient_light_energy = 0.55
	e.tonemap_mode = Environment.TONE_MAPPER_LINEAR
	e.ssao_enabled = true
	e.ssao_radius = 9.0
	e.ssao_intensity = 2.2
	e.glow_enabled = true
	e.glow_intensity = 0.35
	e.glow_bloom = 0.02
	e.fog_enabled = true
	e.fog_mode = Environment.FOG_MODE_DEPTH
	e.fog_light_color = Color("#f0b894")
	e.fog_depth_begin = 480.0
	e.fog_depth_end = 1100.0
	e.fog_density = 0.75
	e.fog_sky_affect = 0.0
	_sky.mesh = QuadMesh.new()
	_sky.mesh.size = Vector2(12000, 6000)
	_sky.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	camera.add_child(_sky)
	_sky.position = Vector3(0, 0, -3900)


static func on_map(feed: HdFeed) -> bool: return feed.scene == MAP and feed.lists.has("d3_camera")


func step(feed: HdFeed) -> void:
	var cam: PackedFloat32Array = feed.lists.get("d3_camera", PackedFloat32Array())
	if cam.size() < 32 or feed.lists.get("d3_batch", PackedInt32Array()).is_empty() or _message(feed):
		can_show = false
		return
	if _look == null:
		_look = HdTheme.open(["base", "open_air"])
		_look.data.materials.leaf.merge({"light": "#86b83c", "mid": "#3f8a34", "dark": "#123c26"}, true)
		_shapes = HdShapes.new(_look)
		_sky.material_override = _look.material("sky")
	can_show = true
	_last = _now if _now.size() == cam.size() and _place(_now).origin.distance_to(_place(cam).origin) < 60.0 else cam
	_now = cam
	pieces._take_pictures(feed.lists)
	_grow(feed)
	pieces.update(feed)


# "Save?" and the like: a dark panel of large sprites. Then the original picture is shown, it can be read and answered there.
static func _message(feed: HdFeed) -> bool:
	var s: PackedInt32Array = feed.lists.get("w_sprite", PackedInt32Array())
	for i in range(0, s.size() - HdSprites.Col.SIZE + 1, HdSprites.Col.SIZE):
		if s[i + HdSprites.Col.W] >= 64 and s[i + HdSprites.Col.H] >= 32: return true
	return false


static func _place(c: PackedFloat32Array) -> Transform3D:  # the view matrix, turned round: where the camera is
	return Transform3D(Vector3(c[0], c[1], c[2]), Vector3(c[4], c[5], c[6]), Vector3(c[8], c[9], c[10]), Vector3(c[12], c[13], c[14])).orthonormalized().affine_inverse()


func show_moment(_feed: HdFeed, t: float) -> void:
	if not can_show: return
	camera.transform = _place(_last).interpolate_with(_place(_now), t)
	camera.fov = rad_to_deg(2.0 * atan(1.0 / maxf(lerpf(_last[21], _now[21], t), 0.1)))
	pieces.show_map(t)


# ---------------------------------------------------------------- plants instead of flat pictures of trees

func _grow(feed: HdFeed) -> void:
	var l := feed.lists
	var b: PackedInt32Array = l.d3_batch
	var seen := {}
	for i in b.size() / HdFeed.Batch.SIZE:
		var o := i * HdFeed.Batch.SIZE
		var t := b[o + HdFeed.Batch.TEXTURE]
		if b[o + HdFeed.Batch.KIND] != HdPieces.Kind.CUTOUT or t < 0: continue
		var key: int = l.d3_tex[t * 3]
		if not pieces.trees.has(key): pieces.trees[key] = _is_leafy(pieces._pictures.get(key))
		if not pieces.trees[key]: continue
		var at := b[o]
		var n := b[o + HdFeed.Batch.VERTICES]
		var name := "%d_%d_%s" % [key, n, str((l.d3_place as PackedByteArray).slice(at, at + 12).hex_encode())]
		seen[name] = true
		if _plants.has(name): continue
		_plants[name] = _bushes(l, b, o, pieces._pictures[key])
		add_child(_plants[name])
		pieces.skip[key] = true
	for name in _plants.keys():
		if not seen.has(name):
			_plants[name].queue_free()
			_plants.erase(name)


static func _is_leafy(picture: ImageTexture) -> bool:
	if picture == null: return false
	var img := picture.get_image()
	if img.get_height() < 16: return false
	var green := 0
	var all := 0
	for y in range(0, img.get_height(), 2):
		for x in range(0, img.get_width(), 2):
			var c := img.get_pixel(x, y)
			if c.a < 0.5: continue
			all += 1
			if c.g > c.r * 1.08 and c.g > c.b * 1.08: green += 1
	return all > 24 and green > all * 0.66


# One real bush for every separate tree on the picture's faces, as wide and as high as the flat one.
func _bushes(l: Dictionary, b: PackedInt32Array, o: int, _picture: ImageTexture) -> Node3D:
	var out := Node3D.new()
	var pos := PackedVector3Array()
	var place: PackedByteArray = l.d3_place
	for i in b[o + HdFeed.Batch.VERTICES]:
		var at := b[o] + i * 12
		pos.append(Vector3(place.decode_float(at), place.decode_float(at + 4), place.decode_float(at + 8)))
	var group := PackedInt32Array()
	for i in pos.size(): group.append(i)
	var find := func(x: int) -> int:
		while group[x] != x: x = group[x]
		return x
	var index: PackedByteArray = l.d3_index
	var first := b[o + HdFeed.Batch.INDEX]
	for i in b[o + HdFeed.Batch.INDICES] / 3:
		var a: int = find.call(index.decode_u16(first + i * 6))
		for k in [1, 2]: group[find.call(index.decode_u16(first + i * 6 + k * 2))] = a
	var boxes := {}
	for i in pos.size():
		var g: int = find.call(i)
		boxes[g] = (boxes[g] as AABB).expand(pos[i]) if boxes.has(g) else AABB(pos[i], Vector3.ZERO)
	for g in boxes:
		var box: AABB = boxes[g]
		var w := maxf(box.size.x, box.size.z)
		var h := maxf(box.size.y, w * 0.5)
		if w < 4.0: continue
		var foot := Vector3(box.get_center().x, box.position.y, box.get_center().z)
		var balls := []
		var r := minf(w * 0.30, h * 0.36)
		var seed := absf(foot.x * 3.7 + foot.z * 1.3)
		var n := clampi(int(w / r * 1.6), 4, 9)
		for i in n:
			var f := (i + 0.5) / n * 2.0 - 1.0
			balls.append([Vector3(f * (w * 0.5 - r * 0.8), r * 0.75 + (h - r * 1.7) * sqrt(maxf(0.0, 1.0 - f * f)) * (0.55 + 0.45 * fposmod(seed * (i + 1) * 0.37, 1.0)), (fposmod(seed + i * 0.61, 1.0) - 0.5) * r), r * (0.8 + 0.35 * fposmod(seed * 0.7 + i * 0.41, 1.0))])
		var node := _shapes.bush(balls, int(seed), "leaf", 1.0, 3.6, 0.22)
		node.position = foot
		out.add_child(node)
	return out


## Another map, or another game: nothing of the old one is kept.
func forget() -> void:
	for name in _plants: _plants[name].queue_free()
	_plants.clear()
	pieces.forget()
	pieces.trees.clear()
	pieces.skip.clear()
	_now = PackedFloat32Array()
