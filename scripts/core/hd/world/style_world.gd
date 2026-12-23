class_name StyleWorld
extends HdWorld
## A level built as another world: own shapes, materials, light and sky, not only other colours. Same use as HdWorld.
##
##   StyleWorld.make("H_miniature")   gives the right builder for a style: the script named under "world" in the style
##                                    file, or the plain HdWorld when there is none
##   tune(sun, environment, lens)     sets the light of the style on the renderer's own objects
##
## A style script overrides build_ground (everything goes into earth_node), new_shapes and new_back. Shared parts:
## style_ground.gd (outline of the ground), style_back.gd (distance). Blocks, coins, pipes and decoration come from HdThings
## with the shapes of the style.

const HERE := "res://scripts/core/hd/world/"

var earth_node: Node3D
var back: StyleBack
var shapes: HdShapes


static func make(style: String) -> HdWorld:
	var d := HdTheme._read("style_" + style)
	return load(HERE + d.world + ".gd").new() if d.has("world") else HdWorld.new()


func open(from: HdCourse, style := "H_miniature") -> void:
	for c in get_children(): c.queue_free()
	course = from
	var names := ["base"]
	var set_name := course.tileset.trim_prefix("I_M_")
	if FileAccess.file_exists(HdTheme.DIR + set_name + ".json"): names.append(set_name)
	look = HdTheme.open(names, style)
	shapes = new_shapes()
	_ground_again()
	things = HdThings.new()
	add_child(things)
	things.build(course.cells, look, shapes)
	back = new_back()
	add_child(back)
	var view := course.views[0] if not course.views.is_empty() else Rect2i(0, 0, 4096, 512)
	back.build(look, shapes, view.end.x, -view.end.y + 96.0)


func new_shapes() -> HdShapes: return HdShapes.new(look)
func new_back() -> StyleBack: return StyleBack.new()
func build_ground() -> void: pass


func _ground_again() -> void:
	if earth_node: earth_node.queue_free()
	earth_node = Node3D.new()
	add_child(earth_node)
	build_ground()


## Blocks, coins and pipes change at once. When the ground itself changes, all of it is built again.
func set_tiles(changes: Dictionary) -> void:
	var earth := false
	for c: Vector2i in changes:
		var id: int = changes[c]
		var old: int = course.cells.get(c, 0)
		if id == old: continue
		if id: course.cells[c] = id
		else: course.cells.erase(c)
		earth = earth or is_ground(id) != is_ground(old) or (is_ground(id) and course.behaviour.get(id, 0) != course.behaviour.get(old, 0))
		things.set_tile(c, id)
	if earth: _ground_again.call_deferred()


func look_at_view(camera: Vector3, time: float) -> void:
	back.look_at_view(camera, time)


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


## A node with one mesh. shadow false: casts none.
func show_mesh(mesh: Mesh, material: Material, parent: Node = earth_node, shadow := true) -> MeshInstance3D:
	var m := MeshInstance3D.new()
	m.mesh = mesh
	m.material_override = material
	if not shadow: m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(m)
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
	var node := MultiMeshInstance3D.new()
	node.multimesh = mm
	node.material_override = material
	if not shadow: node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return node
