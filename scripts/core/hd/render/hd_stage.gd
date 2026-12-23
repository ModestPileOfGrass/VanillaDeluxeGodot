class_name HdStage
extends Node3D
## Everything that acts in the level: players, enemies, items. It stands a little in front of the ground and all grass, so
## feet are always fully visible, and is made smaller by exactly the amount that being nearer to the camera makes it
## larger. On the screen everything is where the DS draws it, to the pixel.
##
## Its own light: scenery belongs to light layer 3, everything else gets the character lights of HdLight. The sun's
## shadows stay in the scenery. A character has one soft shadow on the ground below it (add_shadow).

const FRONT := 16.0             # the ground reaches to +10, its grass to about +14
const SHADOW_REACH := 56.0      # above the ground, in pixels: higher up there is no shadow any more

const SHADOW_SHADER := preload("shaders/hd_contact.gdshader")

var _shadows: Array[MeshInstance3D] = []
var _spots := []                # per shadow: [now, last] as Vector4(x, ground y, half width, strength)
var _given := []                # per shadow: [now, last] as given, [object id, box]
var _ground := Callable()
var _quad := QuadMesh.new()
var _material := ShaderMaterial.new()


func _init() -> void:
	_quad.size = Vector2(2, 2)
	_material.shader = SHADOW_SHADER


## camera: where the camera is now.
func line_up(camera: Vector3) -> void:
	var s := (camera.z - FRONT) / camera.z
	basis = Basis.from_scale(Vector3(s, s, 1.0))
	position = Vector3(camera.x * (1.0 - s), camera.y * (1.0 - s), FRONT)


## spots: one Vector4 per character, now: x, y of the feet (y up), half width, 1 = visible. last: the same one step ago.
## owners: object id for each, 0 = not known (or nothing at all).
func set_shadows(now: PackedVector4Array, last: PackedVector4Array, ground: Callable, owners := PackedInt64Array()) -> void:
	_spots.clear()
	_given.clear()
	_ground = ground
	for i in now.size():
		_given.append([now[i], last[i], owners[i] if i < owners.size() else 0])
		_spots.append([_spot(now[i], ground), _spot(last[i], ground)])
	while _shadows.size() < now.size():
		var m := MeshInstance3D.new()
		m.mesh = _quad
		m.material_override = _material
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		add_child(m)
		_shadows.append(m)
	for i in _shadows.size():
		_shadows[i].visible = i < now.size() and (_spots[i][0].w > 0.0 or _spots[i][1].w > 0.0)


func show_moment(t: float, feed: HdFeed = null) -> void:
	for i in _spots.size():
		var s: Vector4 = _spots[i][1].lerp(_spots[i][0], t)
		if _spots[i][0].w <= 0.0 or _spots[i][1].w <= 0.0:
			s = _spots[i][0]
		if feed and not feed.moves.is_empty():   # drawn somewhere else than the newest step has it: other ground
			var g: Vector4 = _given[i][0]
			var move := feed.move_of(_given[i][2], Rect2(g.x - g.z, g.y - 2.0, g.z * 2.0, 16.0))
			if move != Vector3.ZERO:
				var p: Vector4 = _given[i][1].lerp(g, t)
				s = _spot(Vector4(p.x + move.x, p.y + move.y, p.z, p.w), _ground)
				_shadows[i].visible = s.w > 0.0
		# Flat and wide: the ground is seen from the side. In front of all grass, behind the characters.
		_shadows[i].position = Vector3(s.x, s.y - 1.2, -1.0)
		_shadows[i].scale = Vector3(s.z * 1.5, 3.4, 1.0)
		_shadows[i].set_instance_shader_parameter("strength", s.w)


static func _spot(p: Vector4, ground: Callable) -> Vector4:
	var y: float = ground.call(p.x, p.y)
	var high := maxf(p.y - y, 0.0)
	if p.w <= 0.0 or is_nan(y) or high > SHADOW_REACH:
		return Vector4(p.x, p.y, p.z, 0.0)
	var k := 1.0 - high / SHADOW_REACH
	return Vector4(p.x, y, p.z * (0.75 + 0.25 * k), k * k)
