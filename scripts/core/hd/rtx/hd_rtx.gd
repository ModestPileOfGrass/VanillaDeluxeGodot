class_name HdRtx
extends Node
## Ray traced and path traced light for the Deluxe scene, as an option. Off by default and free when off. docs/RTX.md
##
##   HdRtx.possible()     the graphics card and driver can do it (Vulkan ray queries)
##   scene = hd_scene     an HdScene, or anything with camera, light, stage, pieces, actors, world and feed
##   preset = ...    any time. The normal picture stays until everything for the new one is ready
##   step()               after every game step
##   show_moment(t)       every drawn frame, last of all, when everything has its place

enum Preset { OFF, RAY_TRACED, PATH_TRACED, MAXIMUM }
const NAMES := ["Off", "Ray traced", "Path traced", "Path traced maximum"]
const VALUES := {
	Preset.RAY_TRACED: {"paths": 1, "bounces": 0, "add_up": 24, "smooth_steps": 4},
	Preset.PATH_TRACED: {"paths": 2, "bounces": 2, "add_up": 32, "smooth_steps": 4},
	Preset.MAXIMUM: {"paths": 6, "bounces": 4, "add_up": 48, "smooth_steps": 3},
}
const FIRST_WORK := 2500         # microseconds per picture for building while the normal picture is shown
const LATER_WORK := 900          # and while playing with rays
const LOOK_EVERY := 48.0         # pixels the camera moves until the surroundings are searched again

var scene: Node
var preset := Preset.OFF:
	set(v):
		preset = v if v == Preset.OFF or possible() else Preset.OFF
		if preset == Preset.OFF: _give_back()
		elif effect: _choose()
var active := false              # rays make the light of the picture now
var effect: HdRtxEffect
var geometry: HdRtxGeometry
var cost := 0.0                  # milliseconds of processor time for the last picture, for tests

var _world: Node3D
var _kept := {}                  # what the scene had before
var _looked := Vector3(INF, 0, 0)
var _look_again := 0
var _lamps := {}                 # OmniLight3D -> it was visible


static func possible() -> bool: return HdRtxEffect.possible()


func step() -> void:
	if preset == Preset.OFF or geometry == null: return
	geometry.new_step()
	if scene.world and scene.feed and scene.feed.changes.size(): geometry.tiles_changed()


func show_moment(t: float) -> void:
	if preset == Preset.OFF or scene == null: return
	var from := Time.get_ticks_usec()
	if scene.world == null or not scene.is_visible_in_tree():
		_give_back()
		return
	if effect == null:
		effect = HdRtxEffect.new()
		geometry = HdRtxGeometry.new(RenderingServer.get_rendering_device())
		effect.geometry = geometry
		_choose()
	if _world != scene.world:                # another area or another style
		_give_back()
		_world = scene.world
		_looked.x = INF
	_look_again -= 1
	var eye: Vector3 = scene.camera.global_position
	if absf(eye.x - _looked.x) > LOOK_EVERY or _look_again <= 0:
		_looked = eye
		_look_again = 20
		geometry.look_for(_world, scene.actors, eye)
		_find_lamps()
	var ready := geometry.work(LATER_WORK if active else FIRST_WORK)
	if active or ready:
		geometry.turn = _coin_turn()
		geometry.place(scene.feed, scene.pieces, t)
	if ready and not active: _take_over()
	if active: _follow_scene()
	cost = (Time.get_ticks_usec() - from) / 1000.0


func _exit_tree() -> void:
	_give_back()
	if geometry: geometry.free_all()
	geometry = null
	effect = null


func _choose() -> void:
	for k in VALUES[preset]: effect.set(k, VALUES[preset][k])


func _coin_turn() -> float:
	var m: Material = _world.look.material("coin") if _world is HdWorld else null
	var clock = m.get_shader_parameter("clock") if m is ShaderMaterial else null
	var half = m.get_shader_parameter("half_turn") if m is ShaderMaterial else null
	return (clock if clock is float else 0.0) / (half if half is float else 0.53333) * PI


# ---------------------------------------------------------------- from the engine's light to rays and back
# The engine then draws the surfaces in plain white light. Its own sun, sky and corner shadows rest.
const REST := {"ambient_light_source": Environment.AMBIENT_SOURCE_COLOR, "ambient_light_color": Color.WHITE, "ambient_light_energy": 1.0,
	"ssao_enabled": false, "ssil_enabled": false, "ssr_enabled": false}

func _take_over() -> void:
	active = true
	var e: Environment = scene.light.environment
	var camera: Camera3D = scene.camera
	_kept = {"values": {}, "compositor": camera.compositor, "msaa": camera.get_viewport().msaa_3d, "camera": camera, "environment": e, "lights": {}, "stage": true}
	for k in REST: _kept.values[k] = e.get(k)
	var c := Compositor.new()
	# First ours, then what others have there (DLSS works on the finished light)
	var list: Array[CompositorEffect] = [effect]
	if camera.compositor: list.append_array(camera.compositor.compositor_effects)
	c.compositor_effects = list
	camera.compositor = c
	effect.restart()
	_follow_scene()


# Options and themes may change under us: their values are taken over, then put to rest again.
func _follow_scene() -> void:
	var e: Environment = _kept.environment
	for k in REST:
		if e.get(k) != REST[k]:
			if _kept.seen if _kept.has("seen") else false: _kept.values[k] = e.get(k)
			e.set(k, REST[k])
	_kept.seen = true
	var viewport: Viewport = _kept.camera.get_viewport()
	if viewport.msaa_3d != Viewport.MSAA_DISABLED:
		_kept.msaa = viewport.msaa_3d
		viewport.msaa_3d = Viewport.MSAA_DISABLED
	for l in [scene.light.sun, scene.light.key, scene.light.fill, scene.light.rim]:
		if l.visible:
			_kept.lights[l] = true
			l.visible = false
	for l in _lamps: if is_instance_valid(l) and l.visible: l.visible = false
	for m in scene.stage._shadows: m.visible = false         # rays draw the shadows
	_read_light()


func _give_back() -> void:
	if not active: return
	active = false
	for l in _kept.lights: if is_instance_valid(l): l.visible = true
	for l in _lamps: if is_instance_valid(l): l.visible = true
	_lamps.clear()
	for k in _kept.values: _kept.environment.set(k, _kept.values[k])
	if is_instance_valid(_kept.camera):
		var left: Array[CompositorEffect] = _kept.camera.compositor.compositor_effects.filter(func(e: CompositorEffect) -> bool: return e != effect)
		var c := Compositor.new()
		c.compositor_effects = left
		_kept.camera.compositor = c if left.size() > 0 else null
		_kept.camera.get_viewport().msaa_3d = _kept.msaa
	_kept = {}


func _find_lamps() -> void:
	for l in _lamps.keys(): if not is_instance_valid(l): _lamps.erase(l)
	for l in _world.find_children("*", "OmniLight3D", true, false):
		if l.visible: _lamps[l] = true
	var x: float = scene.camera.global_position.x
	var near := _lamps.keys().filter(func(l): return l.light_energy > 0.0 and l.is_inside_tree())
	near.sort_custom(func(a, b): return absf(a.global_position.x - x) < absf(b.global_position.x - x))
	effect.lamps = near.slice(0, HdRtxEffect.MOST_LAMPS)


func _read_light() -> void:
	var look: HdTheme = _world.look
	var sun: DirectionalLight3D = scene.light.sun
	effect.sun_to = sun.global_basis.z.normalized()
	effect.sun = sun.light_color.srgb_to_linear() * sun.light_energy
	effect.sun_size = deg_to_rad(maxf(look.num("light.softness", 1.5), 0.5) * 0.5)
	var ambient: Color = _kept.values.ambient_light_color.srgb_to_linear()
	effect.hall = not look.get_at("outdoors", false)
	if effect.hall:
		var a := ambient * float(_kept.values.ambient_light_energy) * 1.6      # some of it is lost in corners now
		effect.sky = {"high": a, "middle": a, "horizon": a, "glow": Color.BLACK, "glow_size": 0.1, "below": a, "power": 1.0}
		return
	var from := func(path: String, other: Color) -> Color: return look.colour(path, other).srgb_to_linear()
	effect.sky = {"high": from.call("materials.sky.high", ambient), "middle": from.call("materials.sky.middle", ambient),
		"horizon": from.call("materials.sky.horizon", ambient), "glow": from.call("materials.sky.sun", Color.WHITE) * 1.5, "glow_size": 0.12,
		"below": from.call("haze", ambient) * 0.25, "power": 1.0}
