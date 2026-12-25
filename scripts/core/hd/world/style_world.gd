class_name StyleWorld
extends HdWorld
## A level built as another world: own shapes, materials, light and sky, not only other colours. Same use as HdWorld.
##
##   StyleWorld.make("H_miniature")   gives the right builder for a style: the script named under "world" in the style
##                                    file, or the plain HdWorld when there is none
##   tune(sun, environment, lens)     sets the light of the style on the renderer's own objects
##
## A style script overrides new_ground, earth_piece and top_piece (parts of the ground), new_shapes and new_back. Shared parts:
## style_ground.gd (outline of the ground), style_back.gd (distance). Blocks, coins, pipes and decoration come from HdThings
## with the shapes of the style.

const HERE := "res://scripts/core/hd/world/"

var _pieces := {}  # key -> node of a piece of ground
var back: StyleBack
var shapes: HdShapes


static func make(style: String) -> HdWorld:
	var d := HdTheme._read("style_" + style)
	return load(HERE + d.world + ".gd").new() if d.has("world") else HdWorld.new()


## The own ground and distance of a style are made for the meadow. Deserts, beaches, snow, lava .. need their own shapes behind them.
func _meadow() -> bool:
	if course.tileset != "nohara": return false
	for l in look.get_at("background", []):
		for item in l.items:
			if not item.shape in ["dome", "cloud", "hill", "bush", "box", "castle"]: return false
	return true


## All other places, also caves, towers and castles, are built as in all other styles, with the blocks, colours and surfaces of this one.
var inside := false


## Sky, clouds and soil of such a style are made for its own shapes. On the shared ones they would be plain rectangles or black.
func theme(style: String) -> HdTheme:
	var t := super.theme(style)
	var plain := super.theme("natural")
	for name in ["sky", "cloud", "earth"]:
		var d = plain.get_at("materials." + name)
		if d != null: t.data.materials[name] = d
	return t


func open(from: HdCourse, style := "H_miniature") -> void:
	for c in get_children(): c.queue_free()
	_pieces.clear()
	course = from
	var names := places(course)
	look = HdTheme.open(names, style)
	inside = not look.get_at("outdoors", false) or not _meadow()
	if inside: super.open(from, style)
	_ink()
	for name in ["gold", "mark"]: look.material(name).set_shader_parameter("shine", look.num("blocks.shine", 0.55))
	if inside: return
	shapes = new_shapes()
	_others = HdProps.not_ground(course.behaviour, course.tileset)
	course.behaviour = _soil()
	_ground_again()
	things = HdThings.new()
	add_child(things)
	things.build(course.cells, look, shapes)
	_build_rest(func(c: Vector2i) -> bool: return is_ground(course.cells[c]) and course.behaviour.get(course.cells[c], 0) != 0 and not HdGround.one_way(course.behaviour[course.cells[c]]))
	_build_sand()
	back = new_back()
	add_child(back)
	var view := course.views[0] if not course.views.is_empty() else Rect2i(0, 0, 4096, 512)
	var longest: int = view.end.x   # through the longest camera zone, see hd_world.gd
	for z in course.views: longest = maxi(longest, z.size.x)
	back.build(look, shapes, longest, -view.end.y + 96.0)


# "ink" in a style file: {outline material: [materials that get it]}. Turning things need a line that turns with them.
func _ink() -> void:
	var lines: Dictionary = look.get_at("ink", {})
	for line in lines:
		for name in lines[line]:
			var m: ShaderMaterial = look.material(line)
			var turn = look.get_at("materials.%s.spin" % name)
			if turn != null:
				m = m.duplicate()
				m.set_shader_parameter("spin", turn)
			look.material(name).next_pass = m


func new_shapes() -> HdShapes: return HdShapes.new(look)
func new_back() -> StyleBack: return StyleBack.new()
## Pixels a cover of the top edge reaches into a wall.
func overlap() -> float: return 4.0
## The earth of one chunk, see StyleGround.earth.
func earth_piece(_g: StyleGround, _chunk: int) -> Node3D: return Node3D.new()
## What lies on one part of the top edge, see StyleGround.parts.
func top_piece(_g: StyleGround, _part: Dictionary) -> Node3D: return Node3D.new()


## Builds the pieces of ground that are new and removes those that are gone. Returns how many were built.
func _ground_again() -> int:
	var g := StyleGround.new(course.cells, course.behaviour, is_ground)
	var want := {}
	var chunks := g.chunks()
	for k in chunks: want["earth%d_%d" % [k, chunks[k]]] = earth_piece.bind(g, k)
	for p in g.parts(overlap()): want["top%d" % p.key] = top_piece.bind(g, p)
	for key in _pieces.keys():
		if not want.has(key):
			_pieces[key].queue_free()
			_pieces.erase(key)
	var built := 0
	for key in want:
		if _pieces.has(key): continue
		_pieces[key] = want[key].call()
		add_child(_pieces[key])
		built += 1
	return built


## Blocks, coins and pipes change at once, ground at the end of the frame and only where it was touched.
func set_tiles(changes: Dictionary) -> void:
	if inside:
		super.set_tiles(changes)
		return
	var earth := false
	for c: Vector2i in changes:
		var id: int = changes[c]
		var old: int = course.cells.get(c, 0)
		if id == old: continue
		if id: course.cells[c] = id
		else: course.cells.erase(c)
		earth = earth or is_ground(id) != is_ground(old) or (is_ground(id) and course.behaviour.get(id, 0) != course.behaviour.get(old, 0))
		things.set_tile(c, id)
		if props: props.set_tile(c, id)
	if earth: _ground_again.call_deferred()


func look_at_view(camera: Vector3, time: float) -> void:
	if inside: super.look_at_view(camera, time)
	else:
		back.look_at_view(camera, time)
		if props: props.look_at_view(time)
	for name in ["coin", "gold", "mark"]:
		var m: ShaderMaterial = look.material(name)
		m.set_shader_parameter("clock", time)
		if m.next_pass: (m.next_pass as ShaderMaterial).set_shader_parameter("clock", time)


## The light of the style. lens may be null when the renderer draws no blur.
func tune(sun: DirectionalLight3D, e: Environment, lens: CameraAttributesPractical = null) -> void:
	sun.rotation_degrees = Vector3(look.num("light.height", -52), look.num("light.side", -28), 0)
	sun.light_color = look.colour("light.sun", Color(1, 0.96, 0.88))
	sun.light_energy = look.num("light.sun_power", 1.9)
	sun.light_angular_distance = look.num("light.softness", 1.5)
	sun.shadow_enabled = true
	sun.shadow_opacity = look.num("light.shadow_opacity", 1.0)
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_ORTHOGONAL
	sun.directional_shadow_max_distance = 700.0 + look.num("light.shadow_depth", 600)
	sun.directional_shadow_pancake_size = 0.0
	sun.shadow_blur = look.num("light.shadow_blur", 1.5)
	sun.shadow_bias = 0.3
	sun.shadow_normal_bias = look.num("light.shadow_offset", 2.0)
	e.background_mode = Environment.BG_COLOR
	e.background_color = look.colour("light.sky")
	e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	e.ambient_light_color = look.colour("light.sky", Color(0.75, 0.86, 1.0))
	e.ambient_light_energy = look.num("light.sky_power", 0.42)
	e.reflected_light_source = Environment.REFLECTION_SOURCE_DISABLED
	e.tonemap_mode = int(look.num("light.tonemap")) as Environment.ToneMapper
	e.tonemap_exposure = look.num("light.exposure", 1.0)
	e.tonemap_white = look.num("light.white", 4.0)
	e.ssao_enabled = look.num("light.ao", 2.0) > 0.0
	e.ssao_radius = look.num("light.ao_radius", 10.0)
	e.ssao_intensity = look.num("light.ao", 2.0)
	e.ssao_power = look.num("light.ao_power", 1.6)
	e.ssao_light_affect = look.num("light.ao_direct", 0.0)
	e.glow_enabled = look.num("light.glow", 0.4) > 0.0
	e.glow_intensity = look.num("light.glow", 0.4)
	e.glow_bloom = look.num("light.bloom", 0.03)
	if lens:
		lens.dof_blur_far_enabled = look.num("light.blur") > 0.0
		lens.dof_blur_far_distance = look.num("light.blur_from", 760)
		lens.dof_blur_far_transition = look.num("light.blur_over", 300)
		lens.dof_blur_near_enabled = look.num("light.blur_near") > 0.0
		lens.dof_blur_near_distance = look.num("light.blur_near")
		lens.dof_blur_near_transition = 60
		lens.dof_blur_amount = look.num("light.blur")


func light_for_tests(parent: Node) -> void:
	var sun := DirectionalLight3D.new()
	parent.add_child(sun)
	var w := WorldEnvironment.new()
	w.environment = Environment.new()
	var lens := CameraAttributesPractical.new()
	tune(sun, w.environment, lens)
	if lens.dof_blur_far_enabled: w.camera_attributes = lens
	parent.add_child(w)
	if finish_material():
		var layer := CanvasLayer.new()
		var r := ColorRect.new()
		r.set_anchors_preset(Control.PRESET_FULL_RECT)
		r.material = finish_material()
		layer.add_child(r)
		parent.add_child(layer)


## A node with one mesh and a material of the style.
func one(mesh: Mesh, material: String) -> MeshInstance3D:
	var m := MeshInstance3D.new()
	m.mesh = mesh
	m.material_override = look.material(material)
	return m


## Many copies of one mesh. places: transforms, tones: a colour each.
static func many(mesh: Mesh, material: Material, places: Array, tones: Array, shadow := false) -> MultiMeshInstance3D:
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.use_colors = true
	mm.mesh = mesh
	mm.instance_count = places.size()
	var buffer := PackedFloat32Array()
	buffer.resize(places.size() * 16)
	var k := 0
	for i in places.size():
		var t: Transform3D = places[i]
		var b := t.basis
		var c: Color = tones[i]
		for r in 3:
			buffer[k] = b.x[r]
			buffer[k + 1] = b.y[r]
			buffer[k + 2] = b.z[r]
			buffer[k + 3] = t.origin[r]
			k += 4
		buffer[k] = c.r
		buffer[k + 1] = c.g
		buffer[k + 2] = c.b
		buffer[k + 3] = c.a
		k += 4
	if k: mm.buffer = buffer
	HdMesh.take_turns()
	var node := MultiMeshInstance3D.new()
	node.multimesh = mm
	node.material_override = material
	if not shadow: node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return node
