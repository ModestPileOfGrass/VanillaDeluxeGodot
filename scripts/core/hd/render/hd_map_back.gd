class_name HdMapBack
extends Node3D
## What lies behind each world map: own hills, needles, clouds and sea instead of the game's small painted stripes. Everything
## stands where those stripes stand (z about -130 to -200), behind all places one can walk to.

const HdWild := preload("../world/hd_wild.gd")
const LEFT := -760.0
const RIGHT := 1080.0

# per world: sky from the horizon up, floor behind the map, and rows of things: [shape, every, z, foot, sizes, colours]
const PLACES := [
	{"sky": ["#ffe0b0", "#f0b0a0", "#7f8cc8"], "floor": "#6f9a48", "rows": [["dome", 47, -182, -4, [46, 84], ["#e8bca8", "#dca89c", "#c08898"]], ["dome", 58, -152, -6, [44, 62], ["#e8b840", "#d89c34", "#b8642c"]], ["ridge", 512, -160, 12, [512, 60], ["#7fa858", "#6f9a48"]], ["ridge", 512, -134, 9, [512, 60], ["#6f9c44", "#5c8838"]]]},
	{"sky": ["#ffe6a8", "#f4bc7c", "#c98a90"], "floor": "#d8a050", "rows": [["pyramid", 360, -230, -8, [190, 92], ["#8a4a20", "#b87830"]], ["pyramid", 170, -170, -4, [60, 34], ["#8a5a38", "#b89058"]], ["ridge", 512, -196, 22, [512, 60], ["#d8a058", "#b87c3c"]], ["ridge", 512, -140, 14, [512, 60], ["#c88840", "#a06430"]]]},
	{"sky": ["#ffe4c0", "#e8b4b4", "#8aa4dc"], "floor": "#3f9cb0", "low": -17.5, "rows": [["cloud", 120, -190, 16, [210, 84], []], ["cloud", 170, -180, 8, [170, 60], []]]},
	{"sky": ["#b8c890", "#3f7c68", "#123c3c"], "floor": "#2a6a34", "rows": [["leaves", 64, -172, 26, [46, 64], []], ["leaves", 58, -146, 8, [30, 40], []]]},
	{"sky": ["#ffdccc", "#b4a4d4", "#4a6cb8"], "floor": "#c4d2f0", "rows": [["ice_dome", 104, -186, 0, [66, 74], ["#4fa8e0", "#d4e0f8"]], ["pine", 66, -160, -4, [44, 74], ["#2f7f94", "#c4d2f0"]], ["ridge", 512, -134, 6, [512, 50], ["#d4def6", "#94acdc"]]]},
	{"sky": ["#ffe6b0", "#a8c4ac", "#3f8488"], "floor": "#9c9484", "deep": "#3a8f80", "foot": "#a09c70", "rows": [["needle", 74, -190, -6, [40, 84], ["#6c625c", "#a89884"]], ["needle", 52, -152, -6, [24, 46], ["#787068", "#b0a08c"]], ["ridge", 512, -164, 14, [512, 60], ["#8c8470", "#7c7464"]], ["ridge", 512, -136, 10, [512, 60], ["#7c7464", "#6c6456"]]]},
	{"sky": ["#ffe8d0", "#d8b4d4", "#6c94dc"], "floor": "#e8ecfa", "low": -60, "rows": [["dome", 88, -196, -30, [56, 76], ["#3cb8a0", "#38a098", "#f4e8b0"]], ["cloud", 90, -176, -8, [190, 86], []], ["cloud", 110, -150, -26, [210, 80], []]]},
	{"sky": ["#f08c60", "#8c3c70", "#2c1848"], "floor": "#5c4c58", "rows": [["needle", 60, -190, -8, [34, 92], ["#4c3058", "#7c4c70"]], ["needle", 46, -154, -8, [20, 50], ["#3c2844", "#64405f"]], ["ridge", 512, -166, 14, [512, 60], ["#4c3448", "#3c2838"]], ["ridge", 512, -136, 10, [512, 60], ["#443440", "#382a34"]]]}]

var _look: HdTheme
var _shapes: HdShapes


static func hides(low: Vector3, high: Vector3) -> bool:  # the painted stripes far behind
	return high.x - low.x >= 590.0 and high.z <= -90.0


func build(number: int, look: HdTheme, shapes: HdShapes) -> void:
	_look = look
	_shapes = shapes
	for c in get_children(): c.queue_free()
	var d: Dictionary = PLACES[clampi(number, 0, 7)]
	var sky := HdMesh.new()
	var rows := [[-140.0, 0], [40.0, 0], [110.0, 1], [300.0, 2], [700.0, 2]]
	for r in rows:
		for x in [LEFT * 2.0, RIGHT * 2.0]: sky.vert(Vector3(x, r[0], -260), Vector3.BACK, Vector2.ZERO, Color(d.sky[r[1]]))
	sky.grid(0, rows.size(), 2, true)
	_add(sky.build(), _plain())
	var low := float(d.get("low", -1.0))
	var floor_ := HdMesh.new()
	for r in [[-80.0, 0.0], [-262.0, 0.55]]:
		for x in [LEFT * 2.0, RIGHT * 2.0]: floor_.vert(Vector3(x, low - (0.0 if r[1] > 0.0 else 0.6), r[0]), Vector3.UP, Vector2.ZERO, Color(d.floor).lerp(Color(d.sky[0]), r[1]))
	floor_.grid(0, 2, 2)
	_add(floor_.build(), _plain())
	var deep := HdMesh.new()   # under and beside the map, where a wide window looks past its end
	var bottom := Color(d.get("deep", d.floor)).darkened(0.12)
	var foot := Color(d.get("foot", d.get("deep", d.floor))).darkened(0.12)   # below the cliffs, fades into the depth in front of them
	for r in [[-262.0, foot], [30.0, foot], [70.0, bottom], [500.0, bottom]]:
		for x in [LEFT * 2.0, RIGHT * 2.0]: deep.vert(Vector3(x, -75.0, r[0]), Vector3.UP, Vector2.ZERO, r[1])
	deep.grid(0, 4, 2)
	_add(deep.build(), _plain())
	for n in d.rows.size(): _row(d.rows[n], n, Color(d.sky[0]))


func _row(r: Array, n: int, air: Color) -> void:
	var x := LEFT + 37.0 * n
	var i := 0
	var haze := clampf((-r[2] - 125.0) / 130.0, 0.05, 0.5)
	var made := {}
	while x < RIGHT:
		var a := HdGround._rnd(i * 3.7, n + 2.0)
		var size := lerpf(0.78, 1.15, a)
		if r[0] == "cloud":
			var key := i % 5
			if not made.has(key): made[key] = _puff(r[4][0], r[4][1], key + n * 7, air, haze)
			var m := _add(made[key], _plain())
			m.scale = Vector3.ONE * size
			m.position = Vector3(x, r[3] - r[4][1] * 0.45, r[2] + 6.0 * a)
		elif r[0] == "leaves":
			var key := i % 3
			if not made.has(key):
				var balls := []
				for k in 7: balls.append([Vector3((k - 3) * r[4][0] * 0.33, r[4][1] * (0.35 + 0.3 * HdGround._rnd(k, key)), 5.0 * (k % 2)), r[4][0] * 0.42])
				made[key] = _shapes.bush(balls, key + 3, "leaf", 0.6, 7.0, 0.07)
			var b: Node3D = made[key].duplicate()
			b.position = Vector3(x, r[3] - 30.0, r[2])
			add_child(b)
		else:
			var key := i % 4
			if not made.has(key):
				var look := _look.data.get("colours", {}) as Dictionary
				for k in r[5].size(): look["map_back%d" % k] = "#" + Color(r[5][k]).lerp(air, haze).to_html(false)
				made[key] = _dome(r, air, haze) if r[0] == "dome" else HdWild.new(_shapes).make({"shape": r[0], "w": r[4][0], "h": r[4][1], "seed": key + 1, "colour": "map_back0", "colour2": "map_back1", "look": "matte", "amp": 8.0, "waves": 3, "sharp": 0.4})
			var m := _add(made[key], null)
			if r[0] != "ridge": m.scale = Vector3.ONE * size
			var top: bool = r[0] in ["ice_dome", "dome"]
			m.position = Vector3(x, r[3] + (r[4][1] * size if top else 0.0), r[2])
		x += float(r[1]) * (1.0 if r[0] == "ridge" else lerpf(0.8, 1.25, HdGround._rnd(i, n + 7.0)))
		i += 1
	for v in made.values(): if v is Node: v.free()          # only its copies are in the scene. Left over it breaks the program's end


# Heap of soft balls, light above and violet below, w wide and h high.
func _puff(w: float, h: float, seed: int, air: Color, haze: float) -> ArrayMesh:
	var m := HdMesh.new()
	for i in 13:
		var f := (i + 0.5) / 13.0 * 2.0 - 1.0
		var r := h * lerpf(0.26, 0.46, HdGround._rnd(i, seed)) * (1.0 - 0.45 * f * f)
		m.xf.origin = Vector3(f * w * 0.5, (h * 0.42) * (1.0 - f * f) * HdGround._rnd(i + 3.0, seed), 5.0 * HdGround._rnd(i + 9.0, seed))
		m.add_blob(Vector3(r * 1.25, r, 4.0), 24)
	for i in m.v.size():
		var light := smoothstep(-0.7, 0.75, m.n[i].y * 0.75 + m.v[i].y / h * 0.6)
		m.col[i] = Color("#b08cb8").lerp(Color("#fff4e4"), light).lerp(air, haze * 0.6)
	return m.build()


func _dome(r: Array, air: Color, haze: float) -> ArrayMesh:
	var m := HdMesh.new()
	var w: float = r[4][0] * 0.5
	var p := PackedVector2Array()
	for i in 17: p.append(Vector2(w * sin(PI / 2 * i / 16.0), -w * 0.92 * (1.0 - cos(PI / 2 * i / 16.0))))
	p.append(Vector2(w, -r[4][1] - 30.0))
	m.add_lathe(p, 40)
	for i in m.v.size(): m.v[i].z *= 0.25
	var material := _look.material("dome_gold").duplicate() as ShaderMaterial
	var spots: bool = r[5][2] == "#f4e8b0"
	for k in 3: material.set_shader_parameter(["colour", "colour_low", "band"][k], Color(r[5][k]))
	material.set_shader_parameter("dots", 1.0 if spots else 0.0)
	material.set_shader_parameter("radius", w)
	material.set_shader_parameter("haze", haze)
	material.set_shader_parameter("haze_colour", air)
	return m.build(null, material)


func _plain() -> StandardMaterial3D:  # shows exactly the colours of its corners
	var m := StandardMaterial3D.new()
	m.vertex_color_use_as_albedo = true
	m.vertex_color_is_srgb = true
	m.cull_mode = BaseMaterial3D.CULL_DISABLED
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.roughness = 1.0
	return m


func _add(mesh: Mesh, material: Material) -> MeshInstance3D:
	var m := MeshInstance3D.new()
	m.mesh = mesh
	m.material_override = material
	m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(m)
	return m
