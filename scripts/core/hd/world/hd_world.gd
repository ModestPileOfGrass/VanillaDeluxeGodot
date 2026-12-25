class_name HdWorld
extends Node3D
## Deluxe scenery of one level area: ground, blocks, pipes, coins, decoration and background, all built in code from the
## tile map. Drawing only, the game never reads anything from here.
##
## Space: 1 unit = 1 DS pixel. x = level x, y = -level y, z = 0 is the plane the game plays on, z grows towards the camera.
## Ground reaches from z -14 to +10, blocks and pipes from -8 to +8 and -14 to +14.
##
##   open(course, style)          builds everything. style: an art direction (HdTheme.styles()) or a mix of the five parts
##                                HdTheme.PARTS, for example "natural, sky=meadow". May run on a worker thread while
##                                this node is not in the tree yet.
##   set_tiles({cell: id, ...})   the game changed tiles (broken brick, used block, coin taken, bridge, ...), see
##                                WideFrame.change in core/hw/wide.h. The ids are the same.
##   Before the first level: HdWarmUp (hd_warm_up.gd), so that nothing stops when a level appears.
##   look_at_view(camera, time)   once per picture: moves the background, turns coins and marks.
##                                camera = camera position, time = game time in seconds (stands still while the game does)

const HdIvy := preload("hd_ivy.gd")
const HdCarving := preload("hd_carving.gd")
var course: HdCourse
var look: HdTheme
var ground: HdGround
var things: HdThings
var background: HdBackground
var props: HdProps
var _others := {}     # spikes, belts and the like stand in the ground, but HdProps draws them
var _fill := {}       # soil without a value in the game
var _zone := Rect2i()  # camera zone the view is in


func theme(style: String) -> HdTheme: return HdTheme.open(places(course), style)


func open(from: HdCourse, style := HdTheme.DEFAULT) -> void:
	for c in get_children(): c.queue_free()
	course = from
	look = theme(style)
	var shapes := HdShapes.new(look)
	shapes.files = course.files
	for name in look.list("prepare"): shapes.mesh(name)  # takes long and is needed soon, for example in the next room
	_others = HdProps.not_ground(course.behaviour, course.tileset)
	ground = HdGround.new()
	ground.shapes = shapes
	ground.ids = course.cells
	ground.pictures = course.pictures
	add_child(ground)
	var values := _soil()
	ground.build(course.cells, values, is_ground, look)
	things = HdThings.new()
	add_child(things)
	things.build(course.cells, look, shapes)
	_build_rest(func(c: Vector2i) -> bool: return ground.solid.has(c))
	_build_sand()
	background = HdBackground.new()
	add_child(background)
	var view := course.views[0] if not course.views.is_empty() else Rect2i(0, 0, 4096, 512)
	_zone = view
	background.anchor(view)
	var longest := Vector2i(view.end.x, view.size.y)   # the background begins anew in every camera zone: it has to reach through the longest
	for z in course.views: longest = longest.max(z.size)
	background.build(look, shapes, longest.x, -view.end.y + 96.0, longest.y)


## The game's tile values, with one for soil that has none there because it is only drawn (under a slope).
func _soil() -> Dictionary:
	var values := course.behaviour
	_fill.clear()
	for id in look.list("ground_fill"):
		_fill[int(id)] = true
		if values.get(int(id), 0) == 0 or HdGround.one_way(values[int(id)]):   # or it can be jumped through from below
			values = values.duplicate()
			values[int(id)] = 0x10000
	return values


## What nobody has built yet, from the original pictures. in_ground: cell -> is it part of the ground?
func _build_rest(in_ground: Callable) -> void:
	if course.pictures == null: return
	props = HdProps.new()
	add_child(props)
	props.open(course.cells, look, course.tileset, course.pictures, course.behaviour)
	var rest := {}
	var boards := {}
	for c: Vector2i in course.cells:
		var id: int = course.cells[c]
		if things.knows(id) or props.knows(id) or in_ground.call(c) or _sinking(id): continue
		if HdGround.one_way(course.behaviour.get(id, 0)): boards[c] = id
		else: rest[c] = id
	for carving in HdCarving.build(course.cells, ground.solid if ground else {}, look): add_child(carving)
	if course.tileset == "jungle":
		for ivy in HdIvy.build(course.cells, ground.solid, course.pictures, look): add_child(ivy)
	for card in course.pictures.cards(rest, look, course.tileset): add_child(card)
	for card in course.pictures.cards(boards, look, course.tileset, true): add_child(card)


## Theme files of a level: what its tiles are, then what lies behind them. The two change independently in the game: "back_*.json"
## belongs to a background picture (backs.json: number -> name). Without such a file the tileset's own background is used.
static var _backs := {}

static func places(from: HdCourse) -> Array:
	var names := ["base"]
	var place := from.tileset.get_slice("_M_", 1) if "_M_" in from.tileset else from.tileset
	names.append(place if FileAccess.file_exists(HdTheme.DIR + place + ".json") else "unknown")
	if _backs.is_empty(): _backs = JSON.parse_string(FileAccess.get_file_as_string(HdTheme.DIR + "backs.json"))
	var back: String = _backs.get(str(from.back), "")
	if back != "" and FileAccess.file_exists(HdTheme.DIR + "back_" + back + ".json"): names.append("back_" + back)
	return names


## Sand one sinks into. Like on the DS it lies before everybody. So does the floor the desert's boss comes out of: it is hidden
## until it is out. Everywhere else that second kind of tile is the normal sandy top of the ground.
const SINKING := 0x3000
const SANDY := 0x1e000

func _sinking(id: int) -> bool:
	var kind := int(course.behaviour.get(id, 0)) & 0x1f000
	return kind == SINKING or kind == SANDY and course.tileset == "sabaku_boss"


func _build_sand() -> void:
	var m := HdMesh.new()
	for c: Vector2i in course.cells:
		if not _sinking(course.cells[c]): continue
		var depth := 0
		while _sinking(course.cells.get(c - Vector2i(0, depth + 1), 0)): depth += 1
		var at := Vector3(c.x * 16.0, -c.y * 16.0, 10.0)
		var f := m.v.size()
		for q in [[0, 0], [16, 0], [16, 16], [0, 16]]: m.vert(at + Vector3(q[0], -q[1], 0), Vector3.BACK, Vector2(at.x + q[0], depth * 16.0 + q[1]))
		m.quad(f, f + 1, f + 2, f + 3)
		if depth == 0:
			f = m.v.size()
			for q in [[0, -24], [16, -24], [16, 0], [0, 0]]: m.vert(at + Vector3(q[0], 0, q[1]), Vector3.UP, Vector2(at.x + q[0], -1.0))
			m.quad(f, f + 1, f + 2, f + 3)
	if m.is_empty(): return
	var node := MeshInstance3D.new()
	node.mesh = m.build(null, look.material("sinking_sand"))
	node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(node)


func is_ground(id: int) -> bool:
	return _fill.has(id) or not _sinking(id) and not _others.has(id) and id >= int(look.num("ground_first", 256)) and id <= int(look.num("ground_last", 1023))


func set_tile(cell: Vector2i, id: int) -> void:
	set_tiles({cell: id})


## changes: cell -> new tile id, all changes of one frame.
func set_tiles(changes: Dictionary) -> void:
	var earth := {}
	for c: Vector2i in changes:
		var id: int = changes[c]
		var old: int = course.cells.get(c, 0)
		if id == old: continue
		if id: course.cells[c] = id
		else: course.cells.erase(c)
		var value: int = course.behaviour.get(id, 0) if is_ground(id) else 0
		if value != (course.behaviour.get(old, 0) if is_ground(old) else 0): earth[c] = value
		things.set_tile(c, id)
		if props: props.set_tile(c, id)
	if not earth.is_empty(): ground.change(earth)


func look_at_view(camera: Vector3, time: float) -> void:
	var at := Vector2i(roundi(camera.x), roundi(-camera.y))
	if not _zone.has_point(at):
		for z in course.views:
			if z.has_point(at):
				_zone = z
				background.anchor(z)
				break
	background.look_at_view(camera, time)
	if props: props.look_at_view(time)
	for name in ["coin", "mark", "gold"]: look.material(name).set_shader_parameter("clock", time)


## Material for a full screen rectangle over the finished picture, null when the style needs none.
func finish_material() -> Material:
	return look.material("finish") if look.get_at("materials.finish") != null else null


## Sun, sky light and picture settings from the theme, for tests and previews. The renderer has its own.
func light_for_tests(parent: Node) -> void:
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(look.num("light.height", -52), look.num("light.side", -28), 0)
	sun.light_color = look.colour("light.sun", Color(1, 0.96, 0.88))
	sun.light_energy = look.num("light.sun_power", 1.9)
	sun.shadow_enabled = true
	sun.light_angular_distance = look.num("light.softness", 1.5)
	sun.directional_shadow_max_distance = 1000
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_ORTHOGONAL
	if background.far_shadows:
		sun.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_4_SPLITS
		sun.directional_shadow_max_distance = 9000
		sun.directional_shadow_split_1 = 0.105
		sun.directional_shadow_split_2 = 0.40
		sun.directional_shadow_split_3 = 0.55
	sun.shadow_blur = look.num("light.shadow_blur", 1.5)
	sun.shadow_opacity = look.num("light.shadow_opacity", 1.0)
	sun.shadow_bias = 0.3
	sun.shadow_normal_bias = 3.0
	parent.add_child(sun)
	var e := Environment.new()
	e.background_mode = Environment.BG_COLOR
	e.background_color = look.colour("sky.high", Color("4aa8ff"))
	e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	e.ambient_light_color = look.colour("light.sky", Color(0.75, 0.86, 1.0))
	e.ambient_light_energy = look.num("light.sky_power", 0.42)
	e.reflected_light_source = Environment.REFLECTION_SOURCE_DISABLED  # shiny things bring their own, see mirror.gdshaderinc
	e.tonemap_mode = [Environment.TONE_MAPPER_LINEAR, Environment.TONE_MAPPER_FILMIC, Environment.TONE_MAPPER_ACES, Environment.TONE_MAPPER_AGX][int(look.num("light.tonemap"))]
	e.tonemap_exposure = look.num("light.exposure", 1.0)
	e.tonemap_white = look.num("light.white", 4.0)
	e.ssao_enabled = true
	e.ssao_radius = look.num("light.ao_radius", 10.0)
	e.ssao_intensity = look.num("light.ao", 2.0)
	e.ssao_power = 1.6
	e.glow_enabled = true
	e.glow_intensity = look.num("light.glow", 0.4)
	e.glow_bloom = look.num("light.bloom", 0.03)
	var w := WorldEnvironment.new()
	w.environment = e
	parent.add_child(w)
	if look.num("light.blur") > 0.0:
		var a := CameraAttributesPractical.new()
		a.dof_blur_far_enabled = true
		a.dof_blur_far_distance = look.num("light.blur_from", 1500)
		a.dof_blur_far_transition = 2500
		a.dof_blur_amount = look.num("light.blur")
		w.camera_attributes = a
	if finish_material():
		var layer := CanvasLayer.new()
		var r := ColorRect.new()
		r.set_anchors_preset(Control.PRESET_FULL_RECT)
		r.material = finish_material()
		layer.add_child(r)
		parent.add_child(layer)
