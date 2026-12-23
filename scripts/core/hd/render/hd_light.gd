class_name HdLight
extends Node3D
## Sun, sky light, shadows, ambient occlusion and glow of the Deluxe scene.
## A fully lit surface shows about its own colour, so the art keeps the colours it was made with.

enum Quality { LOW, MEDIUM, HIGH, ULTRA }

var sun := DirectionalLight3D.new()
var environment := Environment.new()
var _place := WorldEnvironment.new()


func _init() -> void:
	sun.rotation_degrees = Vector3(-52, -28, 0)
	sun.shadow_enabled = true
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_ORTHOGONAL
	sun.directional_shadow_max_distance = 1000.0
	sun.directional_shadow_pancake_size = 0.0
	sun.shadow_bias = 0.6
	sun.shadow_normal_bias = 1.2
	add_child(sun)
	var e := environment
	e.background_mode = Environment.BG_COLOR
	e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	e.tonemap_mode = Environment.TONE_MAPPER_LINEAR
	e.ssao_radius = 10.0
	e.ssao_intensity = 2.0
	e.ssao_power = 1.6
	e.glow_intensity = 0.4
	e.glow_bloom = 0.03
	_place.environment = e
	add_child(_place)
	set_theme(null)


## theme: the scenery's HdTheme with its values under "light", or null.
func set_theme(theme: HdTheme) -> void:
	sun.rotation_degrees = Vector3(theme.num("light.height", -52), theme.num("light.side", -28), 0) if theme else Vector3(-52, -28, 0)
	sun.light_color = theme.colour("light.sun", Color(1, 0.96, 0.88)) if theme else Color(1, 0.96, 0.88)
	sun.light_energy = theme.num("light.sun_power", 1.9) if theme else 1.9
	environment.background_color = theme.colour("sky.high", Color("4aa8ff")) if theme else Color("4aa8ff")
	environment.ambient_light_color = theme.colour("light.sky", Color(0.75, 0.86, 1.0)) if theme else Color(0.75, 0.86, 1.0)
	environment.ambient_light_energy = theme.num("light.sky_power", 0.42) if theme else 0.42


func set_quality(viewport: Viewport, q: Quality) -> void:
	viewport.msaa_3d = [Viewport.MSAA_2X, Viewport.MSAA_4X, Viewport.MSAA_4X, Viewport.MSAA_8X][q]
	RenderingServer.directional_shadow_atlas_set_size([1024, 2048, 4096, 4096][q], false)
	RenderingServer.directional_soft_shadow_filter_set_quality([RenderingServer.SHADOW_QUALITY_SOFT_VERY_LOW, RenderingServer.SHADOW_QUALITY_SOFT_LOW,
		RenderingServer.SHADOW_QUALITY_SOFT_MEDIUM, RenderingServer.SHADOW_QUALITY_SOFT_HIGH][q])
	sun.light_angular_distance = 1.5 if q >= Quality.HIGH else 0.0   # soft only where things are far from the ground
	sun.shadow_blur = 1.5
	environment.ssao_enabled = q >= Quality.MEDIUM
	environment.ssil_enabled = q >= Quality.ULTRA
	environment.glow_enabled = q >= Quality.MEDIUM
