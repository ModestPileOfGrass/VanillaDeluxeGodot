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
##   warm_up(style)               node to show for some frames before the first level, so that nothing stutters later
##   look_at_view(camera, time)   once per picture: moves the background, turns coins and marks.
##                                camera = camera position, time = game time in seconds (stands still while the game does)

var course: HdCourse
var look: HdTheme
var ground: HdGround
var things: HdThings
var background: HdBackground


func open(from: HdCourse, style := HdTheme.DEFAULT) -> void:
	for c in get_children(): c.queue_free()
	course = from
	var names := ["base"]
	var place := course.tileset.get_slice("_M_", 1) if "_M_" in course.tileset else course.tileset
	names.append(place if FileAccess.file_exists(HdTheme.DIR + place + ".json") else "unknown")
	look = HdTheme.open(names, style)
	var shapes := HdShapes.new(look)
	ground = HdGround.new()
	ground.shapes = shapes
	add_child(ground)
	ground.build(course.cells, course.behaviour, is_ground, look)
	things = HdThings.new()
	add_child(things)
	things.build(course.cells, look, shapes)
	if course.pictures:  # what nobody has built yet
		var rest := {}
		for c: Vector2i in course.cells:
			var id: int = course.cells[c]
			if not things.knows(id) and not ground.solid.has(c): rest[c] = id
		for card in course.pictures.cards(rest, look, course.tileset): add_child(card)
	background = HdBackground.new()
	add_child(background)
	var view := course.views[0] if not course.views.is_empty() else Rect2i(0, 0, 4096, 512)
	background.build(look, shapes, view.end.x, -view.end.y + 96.0, view.size.y)


func is_ground(id: int) -> bool:
	return id >= int(look.num("ground_first", 256)) and id <= int(look.num("ground_last", 1023))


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
	if not earth.is_empty(): ground.change(earth)


func look_at_view(camera: Vector3, time: float) -> void:
	background.look_at_view(camera, time)
	for name in ["coin", "mark"]: look.material(name).set_shader_parameter("clock", time)


## A small node that uses every material and shape kind of a style once. Show it for a few frames somewhere in view, best
## behind a level intro card, and the graphics card has everything ready before the first level appears.
static func warm_up(style := HdTheme.DEFAULT, tileset := "nohara") -> Node3D:
	var root := Node3D.new()
	var theme := HdTheme.open(["base", tileset] if FileAccess.file_exists(HdTheme.DIR + tileset + ".json") else ["base"], style)
	var mesh := HdMesh.new()
	mesh.add_round_box(Vector3.ONE, 0.1, 1)
	var one := mesh.build()
	var n := 0
	for name in theme.get_at("materials", {}):
		if name == "finish": continue
		for many in 2:
			var node: GeometryInstance3D
			if many:
				node = MultiMeshInstance3D.new()
				node.multimesh = MultiMesh.new()
				node.multimesh.transform_format = MultiMesh.TRANSFORM_3D
				node.multimesh.use_colors = name in ["blade", "leaf", "far_leaf"]
				node.multimesh.mesh = one
				node.multimesh.instance_count = 1
				node.multimesh.set_instance_transform(0, Transform3D.IDENTITY)
			else:
				node = MeshInstance3D.new()
				node.mesh = one
			node.material_override = theme.material(name)
			node.position = Vector3(n % 12, n / 12, 0) * 1.2
			root.add_child(node)
			n += 1
	return root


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
