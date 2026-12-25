class_name HdBackground
extends Node3D
## The scenery far behind the level, with real distance. The theme lists what stands where, in the pixels of the original
## background picture (512 x 512, row 288 is the top line of the screen). Each layer has the original's scroll factor:
## it stands at the distance where the camera shows exactly that movement.

const HdRock := preload("hd_rock.gd")
const HdMasonry := preload("hd_masonry.gd")
const HdWild := preload("hd_wild.gd")
const HdHouse := preload("hd_house.gd")
const TOP_ROW := 288.0
const CAMERA := 700.0  # distance of the camera this was made for. Another distance works, too, with tiny shifts
const SQUASH := 0.25   # round hills are flat in depth, so that they stay in their layer. Their light is that of round ones

var look: HdTheme
var shapes: HdShapes
var _layers := []  # [node, factor, vertical movement]
var _sky: MeshInstance3D
var far_shadows := false  ## castle and hills throw shadows (a second shadow range far away)
var _home := 0.0
var _left := 0.0
var _high := 192.0
var _mist := []    # [node, height on the screen]
var _moving := []  # [node, first x, pixels per second, period]
var tiles: HdTiles   # finished pictures of all that stands still here, see keep()
var _sheets := []    # [sheet, layer, pixels per second, period, depth in the layer]
const SAME_DEPTH := 4.0    # things that far apart get cards of their own, a tile's relief cannot jump
static var keeps := false  # OFF until far pyramids (2-1) and stems (1-3) sit exactly: everything is drawn again in every picture


## width: level width in pixels. home: height of the camera (y) for which the picture is as in the original.
func build(theme: HdTheme, from: HdShapes, width: float, home: float, high := 192.0) -> void:
	for c in get_children(): c.queue_free()
	_layers.clear()
	_moving.clear()
	_mist.clear()
	_kept.clear()
	look = theme
	shapes = from
	_home = home
	_high = high
	far_shadows = look.num("light.far_shadows") > 0.0
	_sky = MeshInstance3D.new()
	_sky.mesh = QuadMesh.new()
	_sky.mesh.size = Vector2(60000, 60000)
	_sky.material_override = look.material("sky")
	_sky.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(_sky)
	for l in look.get_at("background", []): _layer(l, width)
	for d in look.list("drift"):  # specks, bubbles, fish: they follow the camera by themselves
		var mm := MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		mm.use_colors = true
		mm.mesh = _quad2()
		mm.instance_count = int(d.count)
		for i in mm.instance_count:
			mm.set_instance_transform(i, Transform3D.IDENTITY)
			mm.set_instance_color(i, Color(fposmod(i * 0.6180340, 1.0), fposmod(i * 0.7548777, 1.0), fposmod(i * 0.5698403, 1.0), fposmod(i * 0.3819660 + 0.17, 1.0)))
		var node := MultiMeshInstance3D.new()
		node.multimesh = mm
		node.material_override = look.material(d.look)
		node.custom_aabb = AABB(Vector3(-1e5, -1e5, -1e5), Vector3(2e5, 2e5, 2e5))
		node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		node.sorting_offset = float(d.get("sort", 0))
		add_child(node)
	if look.get_at("outdoors", false):  # what an art direction adds in the open air
		for l in look.list("background_more"): _layer(l, width)
		for m in look.list("mist"):
			var sheet := MeshInstance3D.new()
			sheet.mesh = QuadMesh.new()
			var deep := 1.0 - float(m.z) / 700.0
			sheet.mesh.size = Vector2(900.0 * deep, float(m.h) * deep)
			sheet.material_override = look.material("mist").duplicate()
			sheet.material_override.set_shader_parameter("strength", m.strength)
			sheet.sorting_offset = float(m.z)
			sheet.position.z = m.z
			_mist.append([sheet, (96.0 - float(m.y)) * deep])
			add_child(sheet)
	for key in _kept.keys():   # the copies stand in the scene, the patterns nowhere
		if _kept[key] is Node:
			_kept[key].free()
			_kept.erase(key)


## The game counts the background's movement from the left and lower border of the camera zone the player is in.
func anchor(zone: Rect2i) -> void:
	_left = zone.position.x
	_home = 96.0 - zone.end.y


## time: seconds since the level began, moves the clouds.
func look_at_view(camera: Vector3, time := 0.0) -> void:
	if tiles == null:
		for m in _moving: m[0].position.x = m[1] - fposmod(time * m[2], m[3])
	for l in _layers:
		var node: Node3D = l[0]
		var k: float = l[1]
		node.scale = Vector3.ONE / k
		node.position = Vector3(_left + 128.0, camera.y - l[2] * (camera.y - _home) / k, -camera.z * (1.0 / k - 1.0))
	if tiles: _show_sheets(camera, time)
	for m in _mist: m[0].position = Vector3(camera.x, camera.y + m[1], m[0].position.z)
	_sky.position = Vector3(camera.x, camera.y, -11000.0)


## From now on only finished pictures of the hills, clouds, walls .. are drawn. What moves by itself (flames, lava) stays as it is.
## Clouds that drift equally fast are one picture. maker: a look with a builder of its own, for its light.
func keep(maker: StyleWorld = null) -> void:
	if tiles or not keeps or not HdTiles.possible(): return
	tiles = HdTiles.new()
	add_child(tiles)
	tiles.open(look, maker, 110)
	look_at_view(Vector3(_left + 128.0, _home, HdCamera.distance_for(192.0)))   # everything as at the start of the level
	for at in _layers.size():
		var node: Node3D = _layers[at][0]
		var groups := []          # [speed, depth, period, nodes]: what drifts equally fast at the same depth is one picture
		for c in node.get_children():
			if _alive(c): continue
			var speed := 0.0
			var every := 0.0
			for m in _moving:
				if m[0] == c:
					c.position.x = m[1]
					speed = m[2]
					every = m[3]
			var mine := []
			for g: Array in groups:
				if g[0] == speed and g[2] == every and absf(g[1] - c.position.z) < SAME_DEPTH: mine = g
			if mine.is_empty():
				mine = [speed, c.position.z, every, []]
				groups.append(mine)
			mine[3].append(c)
		groups.sort_custom(func(a: Array, b: Array) -> bool: return a[1] < b[1])
		for i in groups.size():
			var g: Array = groups[i]
			var part := Node3D.new()
			var boxes: Array[Rect2] = []
			for c: Node3D in g[3]:
				node.remove_child(c)
				c.position.z -= g[1]
				part.add_child(c)
				var box := _box(c, c.transform)
				if box.has_area(): boxes.append(box)
			part.transform = node.transform.translated_local(Vector3(0, 0, g[1]))
			var s := tiles.add_sheet(part, _layers[at][1], boxes, -110 + at * 20 + mini(i, 19))
			if g[0] != 0.0 and fmod(g[2], HdTiles.TILE) == 0.0: s.period = int(g[2] / HdTiles.TILE)
			_sheets.append([s, _layers[at], g[0], g[2], g[1]])
	_moving.clear()


## Does it change without anybody telling it? Wind in far leaves is too small to see.
static func _alive(node: Node) -> bool:
	for n: Node in [node] + node.find_children("*", "GeometryInstance3D", true, false):
		var m: Material = n.material_override if n is GeometryInstance3D else null
		if m == null and n is MeshInstance3D and n.mesh:
			for i in n.mesh.get_surface_count():
				if _runs(n.mesh.surface_get_material(i)): return true
		elif _runs(m): return true
	return false


static func _runs(m: Material) -> bool:
	return m is ShaderMaterial and m.shader and m.shader.code.contains("TIME") and not m.shader.code.contains("wind")


static func _box(node: Node3D, place: Transform3D) -> Rect2:
	var r := Rect2()
	if node is VisualInstance3D and not node is Light3D:
		var b: AABB = place * node.get_aabb()
		r = Rect2(b.position.x, b.position.y, b.size.x, b.size.y).grow(1.0)
	for c in node.get_children():
		if c is Node3D:
			var x := _box(c, place * c.transform)
			if x.has_area(): r = r.merge(x) if r.has_area() else x
	return r


func _show_sheets(camera: Vector3, time: float) -> void:
	var size := get_viewport().get_visible_rect().size
	var half := 96.0 * camera.z / HdCamera.distance_for(192.0)
	var wide := half * minf(size.x / maxf(size.y, 1.0), HdCamera.MAX_WIDTH / 192.0)
	for x in _sheets:
		var s: HdTiles.Sheet = x[0]
		var layer: Node3D = x[1][0]
		var k: float = x[1][1]
		var move := -fposmod(time * x[2], x[3]) if x[3] > 0.0 else 0.0
		var z: float = x[4]
		s.node_out.transform = layer.transform.translated_local(Vector3(move, 0, z))
		var middle := Vector2(camera.x - s.node_out.position.x, camera.y - s.node_out.position.y) * k
		var more := 1.0 - z / camera.z                 # a card farther back shows more of itself
		tiles.show_part(s, Rect2(middle.x - wide * more, middle.y - half * more, wide * 2.0 * more, half * 2.0 * more))


func _layer(l: Dictionary, width: float) -> void:
	var node := Node3D.new()
	add_child(node)
	var k: float = l.factor
	_layers.append([node, k, float(l.get("rise", 0.1))])
	var from := -300.0
	var to := width * k + 400.0
	for item in l.items:
		var every: float = item.get("every", 0.0)
		var down: float = item.get("every_y", 0.0)
		var rows := maxi(1, ceili((_high * k + 260.0) / down) + 1) if down else 1   # one more: the camera may also look a little above the zone
		var n := ceili((from - float(item.get("w", 0.0)) - item.x) / every) if every else 0      # a hill begins at its x: the one that reaches into the picture from the left, too
		while true:
			var x: float = item.x + n * every
			if every and x > to: break
			var gap: Array = item.get("skip", [1e9, 1e9])  # nothing between these two
			if x < gap[0] or x > gap[1]:
				for r in rows: _place(node, item, x, float(item.y) - r * down, l)
			n += 1
			if not every: break


func _place(parent: Node3D, item: Dictionary, x: float, y: float, l: Dictionary) -> void:
	var made := _make(item, l)
	if made == null: return
	# z only sorts things inside a layer. Size and height are corrected for it, so they stay as in the original picture.
	var deep := (CAMERA - float(item.get("z", 0))) / CAMERA
	made.scale *= deep
	made.position = Vector3(x - 128.0, (TOP_ROW + 96.0 - y) * deep, float(item.get("z", 0)))
	for c in [made] + made.get_children():
		if c is GeometryInstance3D and far_shadows and item.shape != "cloud": continue
		if c is GeometryInstance3D: c.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	parent.add_child(made)
	if item.has("drift"): _moving.append([made, made.position.x, float(item.drift) * 60.0, float(item.every)])


var _kept := {}

func _make(item: Dictionary, l: Dictionary) -> Node3D:
	var m := MeshInstance3D.new()
	var made := _shape(item, l, m)
	if made != m: m.free()   # bushes, trees and lamps are other nodes
	return made


func _shape(item: Dictionary, l: Dictionary, m: MeshInstance3D) -> Node3D:
	match item.shape:
		"dome":  # x = middle, y = top, w, h
			var key := "dome%s_%s" % [item.w, item.h]
			if not _kept.has(key):
				var b := HdMesh.new()
				var r: float = item.w * 0.5
				var p := PackedVector2Array()
				for i in 17:
					var a := PI / 2 * i / 16.0
					p.append(Vector2(r * sin(a), -r * 0.92 * (1.0 - cos(a))))
				p.append(Vector2(r, -float(item.h)))
				b.add_lathe(p, 48)
				for i in b.v.size(): b.v[i].z *= SQUASH
				_kept[key] = b.build()
			m.mesh = _kept[key]
			m.material_override = look.material(item.look)
			(m.material_override as ShaderMaterial).set_shader_parameter("radius", item.w * 0.5)
		"cloud":  # x, y = middle, w, h
			m.mesh = _quad()
			m.scale = Vector3(item.w, item.h, 1)
			m.material_override = look.material("cloud").duplicate()
			var c: Color = Color(fposmod(item.x * 0.137 + item.y * 0.311, 1.0), item.get("alpha", 1.0), item.get("haze", 0.0))
			m.mesh = _quad(c)
		"hill":  # x = middle, y = top
			var b := HdMesh.new()
			b.xf.origin = Vector3(0, -item.h, 0)
			b.add_blob(Vector3(item.w * 0.5, item.h, item.w * 0.25), 96)
			for i in b.v.size(): b.v[i].z *= SQUASH
			m.mesh = b.build()
			var mat: ShaderMaterial = look.material(item.look)
			var way := PackedVector3Array()
			for q in item.get("path", []): way.append(Vector3(q[0] - item.x, item.y - q[1], q[2]))
			mat.set_shader_parameter("point_count", way.size())
			while way.size() < 10: way.append(Vector3.ZERO)
			mat.set_shader_parameter("points", way)
			m.material_override = mat
		"bush":  # x, y = lower middle, balls as in the things list
			var key := "bush%s" % hash(item.balls)
			if not _kept.has(key):
				var balls := []
				for b in item.balls: balls.append([Vector3(b[0], b[1], b[2]), float(b[3])])
				var leaf: Array = item.get("leaf", [0.0, 0.0])  # size and number of the leaves, 0 = as the style says
				_kept[key] = shapes.bush(balls, 7, item.look, 1.0, leaf[0], leaf[1], item.get("hangs", false))
			return _kept[key].duplicate()
		"box":  # fills the ground: x, y = upper left corner
			var b := HdMesh.new()
			b.tint = look.colour("colours." + item.colour)
			b.xf.origin = Vector3(item.w * 0.5, -item.h * 0.5, 0)
			b.add_round_box(Vector3(item.w, item.h, 4), 1, 1)
			m.mesh = b.build()
			m.material_override = look.material(item.look)
		"wall":  # x, y = upper left corner
			m.mesh = HdHalls.wall(item.w, item.h)
			m.material_override = look.material(item.look)
		"glow":  # flame, beam or ball: x, y = middle of the upper edge
			m.mesh = HdHalls.pane(item.w, item.h, item.get("slant", 0.0), item.get("wider", 1.0))
			m.material_override = look.material(item.look)
			m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		"light":
			var o := OmniLight3D.new()
			o.light_color = look.colour("colours." + item.colour)
			o.light_energy = item.power
			o.omni_range = float(item.range) / float(l.factor)
			o.omni_attenuation = 0.9
			return o
		"rock_column":
			var key := str("rock", item.r, item.h, item.get("seed", 1))
			if not _kept.has(key): _kept[key] = shapes.halls.rock_column(item.r, item.h, int(item.get("seed", 1)), item.look)
			m.mesh = _kept[key]
		"block_wall":
			var key := str("blocks", item.get("seed", 1), item.w, item.look)
			if not _kept.has(key): _kept[key] = HdMasonry.back_wall(look, item)
			m.mesh = _kept[key]
		"rubble":
			if not _kept.has("rubble"): _kept.rubble = HdRock.rubble(look)
			m.mesh = _kept.rubble
		"cave_wall", "chamber", "chamber_far":
			var key := str(item.shape, item.get("seed", 1))
			if not _kept.has(key):
				_kept[key] = HdRock.cave_wall(look) if item.shape == "cave_wall" else HdRock.chamber(look, int(item.get("seed", 1)), item.look, item.shape == "chamber_far")
			m.mesh = _kept[key]
		_ when item.shape in HdWild.NAMES or item.shape in HdHouse.NAMES:
			var plain := item.duplicate()
			for k in ["x", "y", "z", "every", "every_y", "skip", "drift", "size", "mirror"]: plain.erase(k)
			var key := str(plain)
			if not _kept.has(key): _kept[key] = (HdWild if item.shape in HdWild.NAMES else HdHouse).new(shapes).make(item)
			m.mesh = _kept[key]
			m.scale = Vector3.ONE * float(item.get("size", 1.0))
			if item.get("mirror", false): m.scale.x *= -1.0
		"spike", "coral":
			var key := str(item.shape, item.get("r", 0), item.get("h", 0), item.get("seed", 1), item.look)
			if not _kept.has(key):
				_kept[key] = shapes.halls.spike(item.r, item.h, int(item.get("seed", 1)), item.look) if item.shape == "spike" else shapes.halls.coral(item.h, int(item.get("seed", 1)), item.look)
			m.mesh = _kept[key]
		"tree":  # x, y = foot
			var key := "tree%s" % item.get("seed", 1)
			if not _kept.has(key): _kept[key] = shapes.tree(int(item.get("seed", 1)), item.look)
			var t: Node3D = _kept[key].duplicate()
			t.scale = Vector3.ONE * float(item.get("size", 1.0))
			return t
		_:
			if item.has("look"): m.material_override = look.material(item.look)
			m.scale = Vector3.ONE * float(item.get("size", 1.0))
			if item.get("mirror", false): m.scale.x *= -1.0
			m.mesh = shapes.mesh(item.shape)
	return m


static func _quad(c := Color.WHITE) -> ArrayMesh:
	var b := HdMesh.new()
	b.tint = c
	for q in [[-0.5, 0.5, 0, 0], [0.5, 0.5, 1, 0], [0.5, -0.5, 1, 1], [-0.5, -0.5, 0, 1]]:
		b.vert(Vector3(q[0], q[1], 0), Vector3.BACK, Vector2(q[2], q[3]))
	b.quad(0, 1, 2, 3)
	return b.build()


static func _quad2() -> ArrayMesh:  # 2 x 2 around 0
	var b := HdMesh.new()
	for q in [[-1, 1, 0, 0], [1, 1, 1, 0], [1, -1, 1, 1], [-1, -1, 0, 1]]: b.vert(Vector3(q[0], q[1], 0), Vector3.BACK, Vector2(q[2], q[3]))
	b.quad(0, 1, 2, 3)
	return b.build()
