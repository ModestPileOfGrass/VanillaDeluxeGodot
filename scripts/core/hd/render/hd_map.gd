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
var _back := HdMapBack.new()
var keep := HdMapKeep.new()
var ends := HdMapEnds.new()
var _number := -1
var _names := ""
var _plants := {}      # key of a group of trees -> node
var _shapes: HdShapes
var _look: HdTheme
var _low := false


## The models of the map with their own shaders.
class Pieces extends HdPieces:
	const MAP_SHADERS := [preload("shaders/hd_map_solid.gdshader"), preload("shaders/hd_map_cut.gdshader"), preload("shaders/hd_map_soft.gdshader")]
	var trees := {}     # texture key -> it is a tree
	var skip := {}      # pieces that are drawn as real plants
	var again := false  # look at the whole list again
	var unseen := {}    # translucent batches the DS never shows, see _find_unseen
	var rank := {}      # translucent batch -> its place in the order of the game: water lies in several sheets

	func _prepare_map(node: MeshInstance3D) -> void: node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON

	func _is_block(feed: HdFeed, b: PackedInt32Array, _f: PackedFloat32Array, i: int) -> bool:
		var o := i * HdFeed.Batch.SIZE
		if unseen.has(o): return true
		var t := b[o + HdFeed.Batch.TEXTURE]
		if t >= 0 and skip.has(o): return true

		var place: PackedByteArray = feed.lists.d3_place
		var low := Vector3.ONE * 1e9
		var high := -low
		for v in b[o + HdFeed.Batch.VERTICES]:
			var at := b[o] + v * 12
			var z := place.decode_float(at + 8)
			if z > -90.0: return false
			var p := Vector3(place.decode_float(at), 0, z)
			low = low.min(p)
			high = high.max(p)
		return HdMapBack.hides(low, high)

	func _material(l: Dictionary, b: PackedInt32Array, o: int, _turn := 0) -> ShaderMaterial:
		var t := b[o + HdFeed.Batch.TEXTURE]
		var key: int = l.d3_tex[t * 3] if t >= 0 else 0
		var kind := b[o + HdFeed.Batch.KIND]
		var order: int = rank.get(o, 0)
		var name := [key, kind, b[o + HdFeed.Batch.WRAP_S], b[o + HdFeed.Batch.WRAP_T], b[o + HdFeed.Batch.LIT], b[o + HdFeed.Batch.DEPTH_EQUAL], order]
		if _materials.has(name): return _materials[name]
		var m := ShaderMaterial.new()
		m.shader = MAP_SHADERS[kind]
		m.set_shader_parameter("picture", _pictures.get(key))
		m.set_shader_parameter("noise", HdTheme.noise())
		m.set_shader_parameter("wrap", Vector4(name[2], name[3], 1.0 if _pictures.has(key) else 0.0, 0.0))
		m.set_shader_parameter("lit", float(name[4]))
		m.set_shader_parameter("nearer", 0.4 if name[5] else 0.0)
		m.set_shader_parameter("detail", 0.0 if HdTheme.low_detail else 1.0)
		m.render_priority = order
		if key == 0 or _pictures.has(key): _materials[name] = m
		return m

	## One piece of the game's list. Nearly everything on the map is the same in every step: it is compared, not sent again.
	class Slot extends RefCounted:
		var node: MeshInstance3D
		var key := []                    # what it is: picture, kind, model ..
		var raw := PackedInt32Array()    # its numbers in the list without the places
		var place := PackedByteArray()
		var look := PackedByteArray()
		var index := PackedByteArray()
		var still := 0                   # steps without any change
		var used := false                # drawn at all
		var kept := false                # its finished picture is shown instead, see HdMapKeep
		var finished: Node3D
		var what := 0                    # hash of all of it
		var here := false                # in the newest list
		var shown := -1.0
		var waits := false               # for its picture, which comes later

	var slots: Array[Slot] = []          # in the order of the list
	var changes := 0                     # how often the list had other pieces in it
	var sent := 0                        # pieces sent in the last step, for tests
	var before := Callable()             # called when the list has other pieces, before they are taken
	var _tex := PackedInt64Array()
	var _place_all := PackedByteArray()
	var _look_all := PackedByteArray()

	func update(feed: HdFeed) -> void:
		const S := HdFeed.Batch.SIZE
		var l := feed.lists
		if not l.has("d3_batch"): return
		sent = 0
		var tex_same: bool = l.d3_tex == _tex
		if not again and tex_same and l.d3_place == _place_all and l.d3_look == _look_all: return
		_tex = l.d3_tex
		_place_all = l.d3_place
		_look_all = l.d3_look
		var b: PackedInt32Array = l.d3_batch
		var n := b.size() / S
		var other := again or n != slots.size()
		again = false
		if not other:
			for i in n:
				if tex_same and b.slice(i * S + HdFeed.Batch.TEXTURE, i * S + 18) == slots[i].raw: continue
				if _key(b, i * S) != slots[i].key:
					other = true
					break
		if other: _sort(feed, b, n)
		for i in n:
			var s := slots[i]
			if not s.used: continue
			var o := i * S
			if s.waits and _pictures.has(s.key[0]):
				s.waits = false
				s.node.material_override = _material(l, b, o)
			var v := b[o + HdFeed.Batch.VERTICES]
			var place := _place_all.slice(b[o], b[o] + v * 16)
			var look := _look_all.slice(b[o + HdFeed.Batch.LOOK], b[o + HdFeed.Batch.LOOK] + v * 24)
			var from := b[o + HdFeed.Batch.INDEX]
			var index: PackedByteArray = l.d3_index.slice(from, from + b[o + HdFeed.Batch.INDICES] * 2)
			var corners := index == s.index and place.size() == s.place.size()
			if corners and place == s.place and look == s.look:
				s.still += 1
				continue
			sent += 1
			s.still = 0
			s.what = 0
			if s.kept:
				s.kept = false
				if is_instance_valid(s.finished): s.finished.visible = false
				s.node.visible = true
			var rid := s.node.mesh.get_rid()
			if corners and s.shown >= 0.0:               # the same corners at other places: refilled, nothing is made new
				if place != s.place: RenderingServer.mesh_surface_update_vertex_region(rid, 0, 0, place)
				if look != s.look: RenderingServer.mesh_surface_update_attribute_region(rid, 0, 0, look)
			else:
				RenderingServer.mesh_clear(rid)
				RenderingServer.mesh_add_surface(rid, {
					"primitive": Mesh.PRIMITIVE_TRIANGLES, "format": _format, "vertex_count": v, "index_count": index.size() / 2,
					"vertex_data": place, "attribute_data": look, "index_data": index, "aabb": custom_aabb})
				if s.shown < 0.0: s.shown = 0.0
			s.place = place
			s.look = look
			s.index = index

	func _key(b: PackedInt32Array, o: int) -> Array:
		var t := b[o + HdFeed.Batch.TEXTURE]
		return [_tex[t * 3] if t >= 0 else 0, b[o + HdFeed.Batch.KIND], b[o + HdFeed.Batch.WRAP_S], b[o + HdFeed.Batch.WRAP_T], b[o + HdFeed.Batch.MODEL], b[o + HdFeed.Batch.OBJECT], b[o + HdFeed.Batch.LIT], b[o + HdFeed.Batch.DEPTH_EQUAL]]

	## Other pieces than before: every one that was there keeps its place, wherever it is in the list now.
	func _sort(feed: HdFeed, b: PackedInt32Array, n: int) -> void:
		const S := HdFeed.Batch.SIZE
		changes += 1
		if before.is_valid(): before.call(feed)
		var known := {}
		for s in slots:
			s.here = false
			known.get_or_add(s.key, []).append(s)
		var now: Array[Slot] = []
		pieces = 0
		for i in n:
			var o := i * S
			var key := _key(b, o)
			var list: Array = known.get(key, [])
			var s: Slot
			if list.size() == 1: s = list.pop_back()
			elif list.size() > 1:                        # several of a kind: the one with the same corners
				var place := _place_all.slice(b[o], b[o] + b[o + HdFeed.Batch.VERTICES] * 16)
				var at := 0
				for k in list.size():
					if (list[k] as Slot).place == place:
						at = k
						break
				s = list.pop_at(at)
			else:
				s = Slot.new()
				s.node = MeshInstance3D.new()
				_prepare(s.node)
				s.node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
				add_child(s.node)
				s.key = key
			s.here = true
			s.raw = b.slice(o + HdFeed.Batch.TEXTURE, o + 18)
			s.used = b[o + HdFeed.Batch.VERTICES] > 0 and key[1] <= Kind.SOFT and not _is_block(feed, b, feed.lists.d3_batch_f, i)
			s.node.visible = s.used and not s.kept
			if s.used:
				pieces += 1
				s.node.material_override = _material(feed.lists, b, o)
				s.waits = key[0] != 0 and not _pictures.has(key[0])
			now.append(s)
		for s in slots:
			if not s.here:
				s.node.queue_free()
				if s.kept and is_instance_valid(s.finished): s.finished.visible = false
		slots = now

	func show_map(t: float) -> void:
		for s in slots:
			if not s.used or s.kept: continue
			var moment := 1.0 if s.still > 0 else t
			if s.shown == moment + 1.0: continue
			s.shown = moment + 1.0
			s.node.set_instance_shader_parameter("now_place", Vector4(0, 0, 0, moment))

	func forget() -> void:
		super.forget()
		for s in slots: s.node.queue_free()
		slots.clear()
		_place_all = PackedByteArray()


func _init() -> void:
	add_child(camera)
	add_child(pieces)
	add_child(_back)
	add_child(keep)
	add_child(ends)
	pieces.hide_blocks = true  # asks _is_block for every piece
	pieces.before = _look_again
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
	e.ssao_enabled = false
	e.ssao_radius = 9.0
	e.ssao_intensity = 2.2
	e.glow_enabled = true
	e.glow_intensity = 0.35
	e.glow_bloom = 0.02
	e.fog_enabled = true
	e.fog_mode = Environment.FOG_MODE_DEPTH
	e.fog_light_color = Color("#f0b894")
	e.fog_depth_begin = 520.0
	e.fog_depth_end = 1100.0
	e.fog_density = 0.35
	e.fog_sky_affect = 0.0


## The same steps as HdLight.set_quality. The number of samples and the size of the shadow picture are set there for both.
func set_quality(q: HdLight.Quality) -> void:
	var low := q == HdLight.Quality.LOW
	environment.ssao_enabled = false      # it changed nothing that can be seen and cost 0.1 to 0.4 ms
	environment.glow_enabled = not low and air == null
	sun.light_angular_distance = 1.5 if q >= HdLight.Quality.HIGH else 0.0
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_ORTHOGONAL if low else DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	if low != _low:
		_low = low
		pieces._materials.clear()
		if HdMapKeep.possible(): return      # finished pictures cost the same whatever is on them
		_look = null       # the plants are built again, with fewer leaves or more
		for name in _plants: _plants[name].queue_free()
		_plants.clear()
		_growing.clear()
		_grown_once = false
		_number = -1


static func on_map(feed: HdFeed) -> bool: return feed.scene == MAP and feed.lists.has("d3_camera")


func step(feed: HdFeed) -> void:
	var cam: PackedFloat32Array = feed.lists.get("d3_camera", PackedFloat32Array())
	if cam.size() < 32 or feed.lists.get("d3_batch", PackedInt32Array()).is_empty():
		can_show = false
		return
	if _look == null:
		_look = HdTheme.open(["base", "open_air"])
		_look.data.materials.leaf.merge({"light": "#86b83c", "mid": "#3f8a34", "dark": "#123c26"}, true)
		_shapes = HdShapes.new(_look)
	_last = _now if _now.size() == cam.size() and _place(_now).origin.distance_to(_place(cam).origin) < 60.0 else cam
	_now = cam
	var number := _number
	if number < 0 or feed.lists.d3_names != _names:
		_names = feed.lists.d3_names
		number = int((feed.lists.get("w_info", PackedInt32Array([0, 0, 0, 0])) as PackedInt32Array)[3])
		if _names.contains("\tw"): number = int(_names.get_slice("\tw", 1).left(1)) - 1   # the model says which map it is
	if number != _number and number >= 0 and number < 8:
		_number = number
		keep.forget()
		ends.forget()
		for name in _plants: _plants[name].queue_free()
		_plants.clear()
		_growing.clear()
		_grown_once = false
		_back.build(number, _look, _shapes)
	pieces.update(feed)
	if ends.waits: ends.update(pieces, feed, _number)
	keep.watch(self)
	can_show = _number != 0 or _grown_once


## Glow of the map, small. Without it the engine's own.
var air: HdAir
func choose_air(light: HdLight) -> void:
	if air != null: return
	environment.glow_enabled = not _low
	air = HdAir.make(null, environment, light.picture_size())
	if air == null: return
	environment.glow_enabled = false
	air.fitted.connect(func() -> void: if light._shown_air == air: light.lay_over(air))
	light.give_air(camera, air)


## Everything that stands has its light and its shadows in finished pictures: the sun only has to light the figures.
func settled(yes: bool) -> void:
	sun.shadow_enabled = not yes and HdLight._can_shadow()


## The game's list has other pieces than one step ago: what they are.
func _look_again(feed: HdFeed) -> void:
	if _number == 0: _grow(feed)   # only the first map has flat bushes, the others have trees of their own
	pieces.rank.clear()
	var b: PackedInt32Array = feed.lists.d3_batch
	for i in b.size() / HdFeed.Batch.SIZE:
		if b[i * HdFeed.Batch.SIZE + HdFeed.Batch.KIND] == HdPieces.Kind.SOFT: pieces.rank[i * HdFeed.Batch.SIZE] = mini(pieces.rank.size() + 1, 120)
	_find_unseen(feed.lists)
	ends.update(pieces, feed, _number)


# The DS paints a polygon number only once per pixel. The game lays plain sheets over the water that therefore never show:
# four corners, a tiny picture, and an earlier translucent piece with the same number everywhere around them.
func _find_unseen(l: Dictionary) -> void:
	pieces.unseen.clear()
	var b: PackedInt32Array = l.d3_batch
	var place: PackedByteArray = l.d3_place
	var before := []   # [number, box on the ground]
	for o: int in pieces.rank:
		var box := Rect2()
		for v in b[o + HdFeed.Batch.VERTICES]:
			var p := Vector2(place.decode_float(b[o] + v * 12), place.decode_float(b[o] + v * 12 + 8))
			box = Rect2(p, Vector2.ZERO) if v == 0 else box.expand(p)
		var picture: ImageTexture = pieces._pictures.get(l.d3_tex[b[o + HdFeed.Batch.TEXTURE] * 3]) if b[o + HdFeed.Batch.TEXTURE] >= 0 else null
		if picture and picture.get_width() <= 8 and picture.get_height() <= 8:
			var plain := b[o + HdFeed.Batch.VERTICES] == 4
			for x in before:
				var under: Rect2 = x[1]
				if x[0] != b[o + HdFeed.Batch.ID]: continue
				# at the edge of the map the sheet is cut and has more corners: then it must be as large as the water itself (World 3: a little larger)
				if (under.grow(70.0).encloses(box) if plain else under.grow(70.0 if minf(box.size.x, box.size.y) > 200.0 else 1.0).encloses(box) and box.get_area() > under.get_area() * 0.95): pieces.unseen[o] = true
		before.append([b[o + HdFeed.Batch.ID], box])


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
	pieces.skip.clear()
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
		if _plants.has(name):
			_plants[name].visible = true
			pieces.skip[o] = true
		elif not _growing.has(name): _growing[name] = [l, b, o]
	if _grower < 0: _grow_one()
	for name in _plants.keys():
		if not seen.has(name): _plants[name].visible = false      # it will come back


## One group of bushes after the other on a thread. Until then the flat picture is shown. The first ones are waited for, see step().
var _growing := {}     # name -> [lists, pieces, place in the list]
var _grower := -1
var _grown_once := false

func _grow_one() -> void:
	if _growing.is_empty():
		_grown_once = true
		return
	var name: String = _growing.keys()[0]
	var x: Array = _growing[name]
	var number := _number
	_grower = WorkerThreadPool.add_task(func() -> void:
		var node := _bushes(x[0], x[1], x[2], null)
		_grown.call_deferred(name, node, number))


func _grown(name: String, node: Node3D, number: int) -> void:
	WorkerThreadPool.wait_for_task_completion(_grower)
	_grower = -1
	if number != _number or not _growing.has(name): node.free()
	else:
		_growing.erase(name)
		_plants[name] = node
		add_child(node)
		pieces.again = true
	_grow_one()


func _exit_tree() -> void:
	if _grower >= 0: WorkerThreadPool.wait_for_task_completion(_grower)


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
		var low := _low and not HdMapKeep.possible()
		var node := _shapes.bush(balls, int(seed), "leaf", 1.0, 5.0 if low else 3.6, 0.12 if low else 0.22)
		node.position = foot
		out.add_child(node)
	return out


## Another map, or another game: nothing of the old one is kept.
func forget() -> void:
	for name in _plants: _plants[name].queue_free()
	_plants.clear()
	_growing.clear()
	_grown_once = false
	keep.forget()
	ends.forget()
	pieces.forget()
	pieces.trees.clear()
	pieces.skip.clear()
	_now = PackedFloat32Array()
	_number = -1
