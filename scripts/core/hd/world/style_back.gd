class_name StyleBack
extends Node3D
## The distance of a style world. It reads the same list as HdBackground (what stands where, in pixels of the original
## background picture), but every layer stands on a stage close behind the level: "stage" in the style file gives its z.
## The layer is moved and sized so that it looks and scrolls exactly as far away as in the original. Light, shadows and
## lens blur then treat level and distance as one real scene of modest size.
## A style overrides sky(), dome(), cloud(), hill(), bush() and more().

const TOP_ROW := 288.0

var look: HdTheme
var shapes: HdShapes
var _layers := []  # [node, factor, vertical movement, z]
var _home := 0.0
var _moving := []  # [node, first x, pixels per second, period]
var _kept := {}


## width: level width in pixels. home: height of the camera (y) for which the picture is as in the original.
func build(theme: HdTheme, from: HdShapes, width: float, home: float) -> void:
	look = theme
	shapes = from
	_home = home
	var s := layer(0.0, 0.0, look.num("stage.sky", -420))
	sky(s)
	for l in look.get_at("background", []): _fill(l, width)
	more(width)
	_settle()
	for key in _kept.keys():   # the copies stand in the scene, the patterns nowhere
		if _kept[key] is Node:
			_kept[key].free()
			_kept.erase(key)


# A fixed place for the patterns of everything in the distance, see own_place in style_kit.gdshaderinc.
func _settle() -> void:
	for l in _layers:
		for n: GeometryInstance3D in l[0].find_children("*", "GeometryInstance3D", true, false):
			var at := n.position
			var up := n.get_parent()
			while up != l[0]:
				at += up.position
				up = up.get_parent()
			n.set_instance_shader_parameter("fixed_spot", at + Vector3(0.5, 0.5, 0.5))


func sky(_parent: Node3D) -> void: pass
func more(_width: float) -> void: pass


## An empty layer. factor: how fast it scrolls (1 = with the level). Inside: 1 unit = 1 DS pixel on the screen, x = 0 is
## the middle of the original picture, y = 0 the middle of the screen at the start.
func layer(factor: float, rise: float, z: float) -> Node3D:
	var node := Node3D.new()
	add_child(node)
	_layers.append([node, factor, rise, z])
	return node


## time: seconds since the level began, moves the clouds.
func look_at_view(camera: Vector3, time := 0.0) -> void:
	for m in _moving: m[0].position.x = m[1] - fposmod(time * m[2], m[3])
	for l in _layers:
		var size: float = (camera.z - l[3]) / camera.z
		l[0].scale = Vector3.ONE * size
		l[0].position = Vector3(camera.x + size * l[1] * (128.0 - camera.x), camera.y - size * l[2] * (camera.y - _home), l[3])


func _fill(l: Dictionary, width: float) -> void:
	var k: float = l.factor
	var far := k < 0.15
	var node := layer(k, float(l.get("rise", 0.1)), look.num("stage.far" if far else "stage.near", -300 if far else -160))
	var from := -230.0
	var to := width * k + 330.0
	for item in l.items:
		var every: float = item.get("every", 0.0)
		var n := ceili((from - item.x) / every) if every else 0
		while true:
			var x: float = item.x + n * every
			if every and x > to: break
			var gap: Array = item.get("skip", [1e9, 1e9])
			if x < gap[0] or x > gap[1]: _put(node, item, x, far)
			n += 1
			if not every: break


func _put(parent: Node3D, item: Dictionary, x: float, far: bool) -> void:
	var made := make(item)
	if made == null: return
	var deep := look.num("stage.depth", 1.0)  # stretches the distance between things of one layer
	made.position = Vector3(x - (123.0 if far else 118.0), TOP_ROW + 96.0 - float(item.y), float(item.get("z", 0)) * deep)
	parent.add_child(made)
	if item.has("drift"): _moving.append([made, made.position.x, float(item.drift) * 60.0, float(item.every)])


func make(item: Dictionary) -> Node3D:
	match item.shape:
		"dome": return dome(item)
		"cloud": return cloud(item)
		"hill": return hill(item)
		"bush": return bush(item)
		"box": return floor_box(item)
	return one(shapes.mesh(item.shape), null)


func one(mesh: Mesh, material: Material, shadow := true) -> MeshInstance3D:
	var m := MeshInstance3D.new()
	m.mesh = mesh
	m.material_override = material
	if not shadow: m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return m


## Round striped hill: x = middle, y = top, w, h. Origin at the top.
func dome(item: Dictionary) -> Node3D:
	var key := "dome%s_%s" % [item.w, item.h]
	if not _kept.has(key):
		var b := HdMesh.new()
		b.add_lathe(dome_profile(item.w * 0.5, float(item.h)), 64)
		_kept[key] = b.build()
	var m := one(_kept[key], look.material(item.look))
	(m.material_override as ShaderMaterial).set_shader_parameter("radius", item.w * 0.5)
	return m


static func dome_profile(r: float, h: float, steps := 16) -> PackedVector2Array:
	var p := PackedVector2Array()
	for i in steps + 1:
		var a := PI / 2 * i / steps
		p.append(Vector2(r * sin(a), -r * 0.92 * (1.0 - cos(a))))
	var y := p[-1].y
	while y > -h:
		y = maxf(y - 6.0, -h)
		p.append(Vector2(r, y))
	return p


func cloud(item: Dictionary) -> Node3D:
	var m := one(quad(item.w, item.h, Color(fposmod(item.x * 0.137 + item.y * 0.311, 1.0), item.get("alpha", 1.0), item.get("haze", 0.0))), look.material("cloud"), false)
	return m


## Meadow hill with the castle path: x = middle, y = top.
func hill(item: Dictionary) -> Node3D:
	var b := HdMesh.new()
	b.xf.origin = Vector3(0, -item.h, 0)
	b.add_blob(Vector3(item.w * 0.5, item.h, item.w * 0.25), 96)
	var mat: ShaderMaterial = look.material(item.look)
	var way := PackedVector3Array()
	for q in item.get("path", []): way.append(Vector3(q[0] - item.x, item.y - q[1], q[2]))
	mat.set_shader_parameter("point_count", way.size())
	while way.size() < 10: way.append(Vector3.ZERO)
	mat.set_shader_parameter("points", way)
	return one(b.build(), mat)


static func balls_of(item: Dictionary) -> Array:
	var balls := []
	for b in item.balls: balls.append([Vector3(b[0], b[1], b[2]), float(b[3])])
	return balls


func bush(item: Dictionary) -> Node3D:
	var key := "bush%s" % hash(item.balls)
	if not _kept.has(key): _kept[key] = shapes.bush(balls_of(item), 7, item.look)
	return _kept[key].duplicate()


func floor_box(item: Dictionary) -> Node3D:
	var b := HdMesh.new()
	b.tint = look.colour("colours." + item.colour)
	b.xf.origin = Vector3(item.w * 0.5, -item.h * 0.5, 0)
	b.add_round_box(Vector3(item.w, item.h, 4), 1, 1)
	return one(b.build(), look.material(item.look))


## Upright rectangle around 0. UV 0..1, colour as given.
static func quad(w: float, h: float, c := Color.WHITE) -> ArrayMesh:
	var b := HdMesh.new()
	b.tint = c
	for q in [[-0.5, 0.5, 0, 0], [0.5, 0.5, 1, 0], [0.5, -0.5, 1, 1], [-0.5, -0.5, 0, 1]]:
		b.vert(Vector3(q[0] * w, q[1] * h, 0), Vector3.BACK, Vector2(q[2], q[3]))
	b.quad(0, 1, 2, 3)
	return b.build()


## A sheet that covers the whole view. UV = place in screen pixels, y down, 0 = top of the picture at the start.
static func screen_quad() -> ArrayMesh:
	var b := HdMesh.new()
	for q in [[-700, 400], [700, 400], [700, -400], [-700, -400]]: b.vert(Vector3(q[0], q[1], 0), Vector3.BACK, Vector2(q[0], 96 - q[1]))
	b.quad(0, 1, 2, 3)
	return b.build()


## Endless ground of a layer from its front edge back to the horizon: y = height, z0 near .. z1 far.
static func slab(w: float, y0: float, z0: float, y1: float, z1: float, steps := 1) -> ArrayMesh:
	var b := HdMesh.new()
	for r in 2:
		for i in steps + 1:
			var x := lerpf(-w / 2, w / 2, float(i) / steps)
			b.vert(Vector3(x, y1 if r == 0 else y0, z1 if r == 0 else z0), Vector3(0, absf(z0 - z1), y1 - y0), Vector2(x, r))
	b.grid(0, 2, steps + 1)
	return b.build()
