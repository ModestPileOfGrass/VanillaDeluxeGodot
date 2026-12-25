class_name HdLight
extends Node3D
## Sun, sky light, shadows, ambient occlusion and glow of the Deluxe scene.
## A fully lit surface shows about its own colour, so the art keeps the colours it was made with.

enum Quality { LOW, MEDIUM, HIGH, ULTRA }

const SCENERY := 1 << 2         # light layer of the scenery. Everything else is a character
const DEPTH := 260.0            # how deep the part of the scene is that gets sun shadows

var sun := DirectionalLight3D.new()
## Light for the characters only, without shadows: they keep their clear original colours whatever the scenery's light is.
var key := DirectionalLight3D.new()
var fill := DirectionalLight3D.new()
var rim := DirectionalLight3D.new()
var environment := Environment.new()
const THEIR_CAMERA := 700.0     # distance of the camera in the pictures the looks were made with

var _place := WorldEnvironment.new()
var _blur := CameraAttributesPractical.new()
var _layer := CanvasLayer.new()
var _finish := ColorRect.new()  # light shafts and colours over the finished 3D picture, below every control
var _theme: HdTheme
var _quality := Quality.HIGH
signal air_changed
var _wants_ao := true           # some looks have none of it
var _wants_glow := true
var _far_kept := false          # the far scenery is finished pictures with shadows and lens blur in them
var air: HdAir                 # glow, shafts and colours for almost nothing, null = the engine's glow and _finish do it
var _over := ColorRect.new()


func _init() -> void:
	sun.rotation_degrees = Vector3(-52, -28, 0)
	# The old renderer (OpenGL, for cards without Vulkan) adds a sun with shadows as a second pass on finished colours, which
	# bleaches everything. Without shadows it is one pass with the right colours.
	sun.shadow_enabled = _can_shadow()
	sun.light_cull_mask = SCENERY
	sun.directional_shadow_pancake_size = 0.0
	sun.shadow_bias = 0.3
	sun.shadow_normal_bias = 3.0
	add_child(sun)
	# toward the light: up left in front, right in front, up behind
	for l: Array in [[key, Vector3(-0.42, 0.62, 0.66), Color(1.0, 0.985, 0.96), 0.62], [fill, Vector3(0.62, 0.10, 0.78), Color(0.98, 0.985, 1.0), 0.20],
			[rim, Vector3(0.10, 0.72, -0.69), Color(1.0, 0.90, 0.72), 0.5]]:
		var light: DirectionalLight3D = l[0]
		light.look_at_from_position(Vector3.ZERO, -(l[1] as Vector3), Vector3.UP)
		light.light_color = l[2]
		light.light_energy = l[3]
		light.light_specular = 0.35
		light.light_cull_mask = 0xfffff & ~SCENERY
		light.shadow_enabled = false
		add_child(light)
	var e := environment
	e.background_mode = Environment.BG_COLOR
	e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	e.tonemap_mode = Environment.TONE_MAPPER_LINEAR
	e.ssao_power = 1.6
	_place.environment = e
	add_child(_place)
	_layer.layer = -2   # HdWipe is -1
	_finish.set_anchors_preset(Control.PRESET_FULL_RECT)
	_finish.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_layer.add_child(_finish)
	_over.set_anchors_preset(Control.PRESET_FULL_RECT)
	_over.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_over.material = ShaderMaterial.new()
	_over.material.shader = preload("shaders/hd_air.gdshader")
	_layer.add_child(_over)
	add_child(_layer)
	set_theme(null)


## theme: the scenery's HdTheme with its values under "light", or null. The same values as HdWorld.light_for_tests, so the
## game looks like the approved pictures. Only distances are converted: this camera stands farther away (THEIR_CAMERA).
## maker: a look with a builder of its own sets its light itself.
func set_theme(theme: HdTheme, maker: StyleWorld = null) -> void:
	_theme = theme
	sun.rotation_degrees = Vector3(_num("height", -52), _num("side", -28), 0)
	sun.light_color = _colour("light.sun", Color(1, 0.96, 0.88))
	sun.light_energy = _num("sun_power", 1.9)
	sun.shadow_opacity = _num("shadow_opacity", 1.0)
	sun.shadow_blur = _num("shadow_blur", 1.5)
	var e := environment
	e.background_color = _colour("sky.high", Color("4aa8ff"))
	e.ambient_light_color = _colour("light.sky", Color(0.75, 0.86, 1.0))
	e.ambient_light_energy = _num("sky_power", 0.42)
	e.reflected_light_source = Environment.REFLECTION_SOURCE_DISABLED
	e.tonemap_mode = [Environment.TONE_MAPPER_LINEAR, Environment.TONE_MAPPER_FILMIC, Environment.TONE_MAPPER_ACES, Environment.TONE_MAPPER_AGX][int(_num("tonemap", 0))]
	e.tonemap_exposure = _num("exposure", 1.0)
	e.tonemap_white = _num("white", 4.0)
	e.ssao_radius = _num("ao_radius", 10.0)
	e.ssao_intensity = _num("ao", 2.0)
	e.ssao_power = _num("ao_power", 1.6)
	e.ssao_light_affect = _num("ao_direct", 0.0)
	sun.shadow_normal_bias = _num("shadow_offset", 3.0)
	e.glow_intensity = _num("glow", 0.4)
	e.glow_bloom = _num("bloom", 0.03)
	var here := HdCamera.distance_for(192.0)
	var longer := here / THEIR_CAMERA
	# Shadow ranges, from the camera's near plane (just before the level): the level, and with far shadows the bushes,
	# the castle, the hills.
	_far_kept = maker == null or maker.inside
	_far_kept = _far_kept and HdBackground.keeps and HdTiles.possible() and not get_parent() is SubViewport
	if _num("far_shadows", 0) > 0.0 and not _far_kept:
		var end := 9000.0 * longer
		sun.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_4_SPLITS
		sun.directional_shadow_max_distance = end
		sun.directional_shadow_split_1 = (here + DEPTH * 0.5) / end
		sun.directional_shadow_split_2 = 0.40
		sun.directional_shadow_split_3 = 0.55
	else:
		sun.directional_shadow_mode = DirectionalLight3D.SHADOW_ORTHOGONAL
		sun.directional_shadow_max_distance = here + _num("shadow_depth", DEPTH * 0.5)
	_blur.dof_blur_far_distance = here + _behind(_num("blur_from", 1500.0) - THEIR_CAMERA, longer)
	_blur.dof_blur_far_transition = _behind(_num("blur_over", 2500.0), longer)
	_blur.dof_blur_amount = _num("blur", 0.0)
	_blur.dof_blur_near_enabled = false
	_wants_ao = true
	_wants_glow = true
	if maker:   # everything there stands close behind the level, so its distances only move with the camera
		maker.tune(sun, e, _blur)
		var farther := here - THEIR_CAMERA
		sun.directional_shadow_max_distance += farther
		_blur.dof_blur_far_distance += farther
		_blur.dof_blur_near_distance += farther
		sun.shadow_enabled = _can_shadow()
		_wants_ao = e.ssao_enabled
		_wants_glow = e.glow_enabled
	_finish.material = theme.material("finish") if theme and theme.get_at("materials.finish") != null else null
	_choose()


## A distance behind the level for this camera. The level itself is as deep as in the pictures. The scenery far behind it
## moves away together with the camera.
static func _behind(distance: float, longer: float) -> float:
	const NEAR := 300.0
	return distance if distance <= NEAR else NEAR + (distance - NEAR) * longer


func _num(name: String, otherwise: float) -> float:
	return _theme.num("light." + name, otherwise) if _theme else otherwise


func _colour(path: String, otherwise: Color) -> Color:
	return _theme.colour(path, otherwise) if _theme else otherwise


func set_quality(viewport: Viewport, q: Quality) -> void:
	viewport.msaa_3d = [Viewport.MSAA_2X, Viewport.MSAA_4X, Viewport.MSAA_4X, Viewport.MSAA_8X][q]
	if not get_parent() is SubViewport:
		GfxShaders.prepare_for(viewport.msaa_3d)
		main_quality = q
		shadow_quality(q)
	_quality = q
	_choose()


static var main_quality := Quality.HIGH      # of the picture on the screen. HdTiles takes its shots in High and gives this back
static var _shadows := -1
static func shadow_quality(q: Quality) -> void:
	if q == _shadows: return
	_shadows = q
	RenderingServer.directional_shadow_atlas_set_size([1024, 2048, 4096, 4096][q], false)
	RenderingServer.directional_soft_shadow_filter_set_quality([RenderingServer.SHADOW_QUALITY_SOFT_VERY_LOW, RenderingServer.SHADOW_QUALITY_SOFT_LOW,
		RenderingServer.SHADOW_QUALITY_SOFT_MEDIUM, RenderingServer.SHADOW_QUALITY_SOFT_HIGH][q])


## What depends on both the look and the quality.
func _choose() -> void:
	sun.light_angular_distance = _num("softness", 1.5) if _quality >= Quality.HIGH else 0.0
	_blur.dof_blur_far_enabled = _blur.dof_blur_amount > 0.0 and _quality >= Quality.HIGH and not _far_kept
	_place.camera_attributes = _blur if _blur.dof_blur_far_enabled else null
	environment.ssao_enabled = _quality >= Quality.MEDIUM and _wants_ao and not _far_kept   # from this far away it changes nothing that can be seen (measured in 5 levels), but costs up to 0.4 ms
	environment.ssil_enabled = _quality >= Quality.ULTRA
	environment.glow_enabled = _quality >= Quality.MEDIUM and _wants_glow
	_finish.visible = _finish.material != null and _quality >= Quality.MEDIUM
	_choose_air()


func _choose_air() -> void:
	if get_parent() is SubViewport: return               # the hidden world of HdTiles
	air = HdAir.make(_theme, environment, picture_size())
	environment.adjustment_enabled = air != null and air.table != null
	environment.adjustment_color_correction = air.table if air else null
	if air:
		air.fitted.connect(func() -> void: lay_over(_shown_air))
		environment.glow_enabled = false
		_finish.visible = false
	lay_over(air)
	air_changed.emit()


func picture_size() -> Vector2i:
	var vp := get_viewport()
	return Vector2i(vp.get_visible_rect().size * vp.scaling_3d_scale) if vp else Vector2i.ZERO


## What lies over the picture now: of the level, or HdMap has one of its own.
var _shown_air: HdAir
func lay_over(what: HdAir) -> void:
	_shown_air = what
	_over.visible = what != null and what.over != null
	(_over.material as ShaderMaterial).set_shader_parameter("over", what.over if what else null)


## The effect of the air goes to this camera, before those of others (HdRtx, GfxUpscale), which add themselves.
func give_air(camera: Camera3D, air := self.air) -> void:
	var list: Array[CompositorEffect] = []
	if camera.compositor:
		list = camera.compositor.compositor_effects.filter(func(x: CompositorEffect) -> bool: return not x is HdAir)
	if air and air.enabled: list.push_front(air)
	if camera.compositor == null and list.is_empty(): return
	var c := Compositor.new()
	c.compositor_effects = list
	camera.compositor = c if list.size() else null


static func _can_shadow() -> bool:
	return RenderingServer.get_current_rendering_method() != "gl_compatibility"


## The screen pass lies in a layer of its own, which does not follow this node's visibility.
func show_finish(on: bool) -> void:
	_layer.visible = on
