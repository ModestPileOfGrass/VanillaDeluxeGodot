extends Node3D
## A pair of white feather wings, built here in code: for the flying Koopa and Goomba when the player has no newer files with wings.
## Used like a Character by actors.gd: pose(name, frame), 0 = up .. 23 = once around.

const LONG := [[9.0, 0.55], [11.5, 0.24], [11.0, -0.08], [8.5, -0.42]]   # feathers from the top down: length, angle
static var _mesh: ArrayMesh
static var _white: ShaderMaterial
var _sides: Array[MeshInstance3D] = []


func _init() -> void:
	if _mesh == null:
		_mesh = _build()
		_white = ShaderMaterial.new()
		_white.shader = preload("../render/shaders/hd_piece_solid.gdshader")
		_white.set_shader_parameter("rough", 0.8)
	for k in 2:
		var m := MeshInstance3D.new()
		m.mesh = _mesh
		m.material_override = _white
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		m.position = Vector3(-1.5 if k else 1.5, 0, 0)
		add_child(m)
		_sides.append(m)
	pose("", 0.0)


func pose(_name: String, frame: float) -> void:
	var lift := 0.35 + 0.62 * cos(frame / 23.0 * TAU)
	for k in 2:
		var side := -1.0 if k else 1.0
		# out to the side, a little back, beating up and down
		_sides[k].basis = Basis(Vector3.UP, side * 0.42) * Basis(Vector3.BACK, side * lift) * Basis.from_scale(Vector3(side, 1, 1))


static func _build() -> ArrayMesh:
	var m := HdMesh.new()
	for i in LONG.size():
		var long: float = LONG[i][0]
		var way := Vector2.from_angle(LONG[i][1])
		m.tint = Color(1, 1, 1).darkened(0.05 * i)
		m.xf = Transform3D(Basis(Vector3(way.x, way.y, 0), Vector3(-way.y, way.x, 0), Vector3.BACK), Vector3(way.x, way.y, 0) * long * 0.5 + Vector3(0, 0.6 - i * 0.9, -0.25 * i))
		m.add_blob(Vector3(long * 0.56, 2.0, 0.85), 14)
	m.tint = Color(1, 1, 1)
	m.xf = Transform3D(Basis.IDENTITY, Vector3(1.2, 0, 0.2))
	m.add_blob(Vector3(2.8, 3.2, 1.3), 14)
	return m.build()
