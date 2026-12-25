extends Node3D
## Everything the DS game draws as small flat pictures in a Toad's house: the blocks that are hit there, the prizes in them, the
## cards that come out, the frames with wallpapers and their prices. All shapes are built here in code. Called by hd_scene.gd:
##   step(feed, world, sprites)   after every game step; marks what is drawn here, so that HdSprites leaves it out
##   show_moment(feed, t)
## A picture is known by its size and by how much of which colour it has, so nothing of the game has to be stored.

const C := HdSprites.Col
const F := HdSprites.Flag
const KINDS := {0x108: true, 0x20: true}    # the blocks of a house and what comes out of them
const BIG := 40.0
const RED := Color("#d8401c"); const GOLD := Color("#f2b81c"); const CREAM := Color("#fff6dc")

var _seen := {}                 # picture -> [name, size of the picture, middle of the visible part, turn]
var _made := {}                 # name -> Mesh
var _pool := {}                 # name -> [node, ..]
var _rows := []                 # [node, now, last, basis, turn now, turn last]
var _turn := {}                 # object -> turn of its block
var _of: HdWorld
var _wallpapers := {}           # name -> Image


func _know(d: PackedByteArray, at: int, w: int, h: int, key: String) -> Array:
	var lo := Vector2i(w, h); var hi := Vector2i(-1, -1)
	var n := 0; var part := {}
	var white := Vector2.ZERO; var row := {}
	for y in h: for x in w:
		var o := at + (y * w + x) * 4
		if d[o + 3] == 0: continue
		n += 1
		lo = Vector2i(mini(lo.x, x), mini(lo.y, y)); hi = Vector2i(maxi(hi.x, x), maxi(hi.y, y))
		var c := Color8(d[o], d[o + 1], d[o + 2]); var a := c.h * 360.0
		var k := "dark" if c.v < 0.25 else "white" if c.v > 0.85 and c.s < 0.14 else "grey" if c.s < 0.14 else "red" if a < 14.0 or a > 345.0 else "orange" if a < 40.0 else "yellow" if a < 68.0 else "green" if a < 170.0 else "blue" if a < 255.0 else "violet"
		part[k] = part.get(k, 0.0) + 1.0
		if k == "white": white += Vector2.from_angle(TAU * ((x - 12.0) / BIG if w == 64 else x / 15.0)); row[y] = row.get(y, 0) + 1
	if n == 0: return []
	for k in part: part[k] /= n
	var p := func(k: String) -> float: return part.get(k, 0.0)
	var size := hi - lo + Vector2i.ONE
	var full := float(n) / (size.x * size.y)
	var name := ""; var turn := 0.0
	if w == 64:
		if full < 0.3: name = "dashes"
		elif size.y > 50: name = "card big"
		elif p.call("grey") > 0.8: name = "frame grey"
		elif p.call("blue") > 0.8: name = "block blue"
		elif p.call("white") > 0.1:
			name = "block question"
			turn = wrapf(white.angle() - PI, -PI, PI) / 4.0    # the mark wanders over the front
		elif p.call("yellow") > 0.2 and p.call("red") > 0.2: name = "frame gold"
		else: name = "block red"
	elif h < w:                                          # how many lives: white on the card of three, coloured on the one that doubles
		name = "times three" if p.call("white") + p.call("dark") > 0.95 else "times two"
	elif w == 32:
		if size == Vector2i(32, 32) and full > 0.98:
			name = "paper " + key
			_wallpapers[name] = Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, d.slice(at, at + w * h * 4))
		elif size.y >= 30 and full > 0.9: name = "card red" if p.call("red") > 0.6 else "card"
		elif p.call("green") > 0.4: name = "mushroom green"
		elif p.call("green") > 0.2: name = "flower"
		elif p.call("blue") > 0.3: name = "shell" if size.x > 22 else "mushroom blue"
		elif p.call("yellow") > 0.45 and p.call("green") > 0.03: name = "bowser"
		elif p.call("red") > 0.35: name = "mushroom red"
		elif p.call("orange") + p.call("yellow") > 0.6 and p.call("white") < 0.03: name = "mushroom mega"
	elif w == 16:
		if p.call("white") + p.call("dark") > 0.95: name = "two" if row.values().max() >= 6 and row.get(12, 0) >= 5 else "nought"
		elif size.x >= 15 and p.call("red") > 0.6: name = "small red"
		elif p.call("white") > 0.15:
			name = "small question"
			turn = wrapf(white.angle() - PI, -PI, PI) / 4.0
		elif p.call("yellow") > 0.4: name = "coin"
	if name == "": return []
	return [name, Vector2(w, h), Vector2(lo + hi + Vector2i.ONE) * 0.5, turn]


func step(feed: HdFeed, world: HdWorld, sprites: HdSprites) -> void:
	_rows.clear()
	var used := {}
	if world != _of:
		_of = world
		for n: String in _pool:
			for m: Node in _pool[n]: m.queue_free()
		_pool.clear(); _made.clear(); _turn.clear()
	if world and feed.area_name.begins_with("I0"):
		var s: PackedInt32Array = feed.lists.get("w_sprite", PackedInt32Array())
		var keys: PackedInt64Array = feed.lists.get("w_sprite_key", PackedInt64Array())
		var any := false
		for i in keys.size():
			var o := i * C.SIZE
			if not KINDS.has(s[o + C.KIND]) or s[o + C.FLAGS] & (F.SCREEN | F.WINDOW): continue
			if not _seen.has(keys[i]):
				var known: ShaderMaterial = sprites._pictures.get(keys[i])
				if known == null: continue
				var picture: Image = known.get_shader_parameter("picture").get_image()
				_seen[keys[i]] = _know(picture.get_data(), 0, picture.get_width(), picture.get_height(), "%x" % keys[i])
			var q: Array = _seen[keys[i]]
			if q.is_empty(): continue
			s[o + C.FLAGS] |= F.WINDOW
			any = true
			var node := _take(q[0], used)
			var basis := Basis.IDENTITY
			var flags := s[o + C.FLAGS]
			if flags & F.AFFINE:                           # the DS matrix goes from the screen to the picture
				var m := Transform2D(Vector2(s[o + C.PA], s[o + C.PC]) / 256.0, Vector2(s[o + C.PB], s[o + C.PD]) / 256.0, Vector2.ZERO)
				if absf(m.determinant()) > 0.0001:
					m = m.affine_inverse()
					basis = Basis(Vector3(m.x.x, -m.x.y, 0), Vector3(-m.y.x, m.y.y, 0), Vector3.BACK * sqrt(absf(m.determinant())))
			var middle := Vector2(s[o + C.BOX_W], s[o + C.BOX_H]) * 0.5
			var now := Vector2(s[o + C.X], s[o + C.Y]) / 4096.0 + middle
			var last := Vector2(s[o + C.LAST_X], s[o + C.LAST_Y]) / 4096.0 + middle
			if not feed.has_level_lists: now += feed.camera; last += feed.last_camera
			var off: Vector2 = q[2] - q[1] * 0.5
			var z := _depth(q[0], s[o + C.KIND])
			var shift := basis * Vector3(off.x, -off.y, 0) + Vector3(0, 0, z)
			var id := s[o + C.OBJECT]
			var turn: float = q[3]
			var turned: float = _turn.get(id, turn) if q[0].ends_with(" question") else turn
			if q[0].ends_with(" question"): _turn[id] = turn
			if turn < turned - PI / 4: turned -= PI / 2      # the next side of the block comes round
			_rows.append([node, Vector3(now.x, -now.y, 0) + shift, Vector3(last.x, -last.y, 0) + shift, basis, turn, turned])
		if any: feed.lists.w_sprite = s
	for n: String in _pool:
		for k in range(used.get(n, 0), _pool[n].size()): _pool[n][k].visible = false


# Things stand on each other: block, prize on its front, card behind its prize.
func _depth(name: String, kind: int) -> float:
	if name.begins_with("card"): return 1.0
	if name.begins_with("times"): return 15.0
	if kind == 0x20: return 10.0
	if name.begins_with("paper"): return 3.0
	if name.begins_with("block") or name.begins_with("frame") or name.begins_with("small") or name in ["dashes", "two", "nought", "coin"]: return 1.0
	return 14.5                                          # the prize a block shows on its front


func show_moment(_feed: HdFeed, t: float) -> void:
	for r: Array in _rows:
		r[0].transform = Transform3D(r[3] * Basis(Vector3.UP, lerpf(r[5], r[4], t)), (r[2] as Vector3).lerp(r[1], t))


func _take(name: String, used: Dictionary) -> MeshInstance3D:
	var n: int = used.get(name, 0)
	used[name] = n + 1
	if not _pool.has(name): _pool[name] = []
	if n == _pool[name].size():
		var m := MeshInstance3D.new()
		if not _made.has(name): _made[name] = _mesh(name)
		m.mesh = _made[name]
		m.layers = HdLight.SCENERY
		m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
		add_child(m)
		_pool[name].append(m)
	_pool[name][n].visible = true
	return _pool[name][n]


# ---------------------------------------------------------------- shapes, middle at the origin

func _mesh(name: String) -> ArrayMesh:
	var m := HdMesh.new()
	var look := _of.look
	var paint := look.material("paint")
	match name.get_slice(" ", 0):
		"block", "small":
			var size := BIG if name.begins_with("block") else 16.0
			var kind := name.get_slice(" ", 1)
			var c: Color = {"red": RED, "blue": Color("#4cb4f4"), "question": GOLD}[kind]
			_block(m, size, c)
			var out := m.build(null, look.material("gold") if kind == "question" else paint)
			if kind == "question":
				m = HdMesh.new()
				for side in 4: _question(m, size, side)
				m.build(out, paint)
			return out
		"card": _card(m, 50.0 if name == "card big" else 24.0, 56.0 if name == "card big" else 31.0, name == "card red")
		"frame": _frame(m, name == "frame gold")
		"dashes": _dashes(m)
		"paper": _paper(m, _wallpapers[name])
		"two", "nought": _digit(m, name)
		"times":
			var two := name == "times two"
			var c := Color("#ff9a1c") if two else Color("#fffdf2")
			var k := 1.15 if two else 0.72
			for shade in 2: for q in 2:                    # the cross: first both dark bars, then both bright ones
				m.tint = Color("#1a1420") if shade == 0 else c
				m.xf = Transform3D(Basis.IDENTITY, Vector3(-4.4 * k, -1.0 * k, shade * 1.1 - 0.6))
				m.add_stroke(PackedVector2Array([Vector2(-2.6, 2.6 - q * 5.2) * k, Vector2(2.6, -2.6 + q * 5.2) * k]), (4.2 if shade == 0 else 2.2) * k, 1.6, 0.5)
			_digit(m, "two" if two else "three", Vector2(3.4 * k, 0), k, c)
		"coin":
			m.tint = Color(1, 1, 1)
			m.xf = Transform3D(Basis(Vector3.RIGHT, PI / 2), Vector3.ZERO)
			var ring := PackedVector2Array([Vector2(0, 1.0), Vector2(5.4, 1.0), Vector2(5.7, 1.7), Vector2(7.2, 1.7), Vector2(7.7, 1.0), Vector2(7.7, -1.0), Vector2(7.2, -1.7), Vector2(0, -1.7)])
			m.tint = Color("#ffc21f")
			m.add_lathe(ring, 40)
			m.xf = Transform3D(Basis.IDENTITY, Vector3(0, -0.2, 1.1))
			m.tint = Color("#ffe05a")
			_of.things.shapes._star(m, 5.0, 1.4)
			return m.build(null, paint)
		"mushroom":
			var kind := name.get_slice(" ", 1)
			if kind == "mega": _mushroom(m, 29.0, 25.0, Color("#f0a81c"), Color("#e02818"))
			elif kind == "red": _mushroom(m, 25.0, 24.0, Color("#e0241c"), CREAM)
			else: _mushroom(m, 16.0, 16.0, Color("#2cbc34") if kind == "green" else Color("#2c94f0"), CREAM)
		"flower": _flower(m)
		"shell": _shell(m)
		"bowser": _bowser(m)
	return m.build(null, paint)


func _ball(m: HdMesh, x: float, y: float, z: float, r: Vector3, c: Color, turn := 0.0) -> void:
	m.tint = c
	m.xf = Transform3D(Basis(Vector3.BACK, turn), Vector3(x, y, z))
	m.add_blob(r, 24)


func _bar(m: HdMesh, x: float, y: float, z: float, size: Vector3, c: Color, r := 1.0) -> void:
	m.tint = c
	m.xf = Transform3D(Basis.IDENTITY, Vector3(x, y, z))
	m.add_round_box(size, r, 3)


func _block(m: HdMesh, size: float, c: Color) -> void:
	var e := size * 0.075
	_bar(m, 0, 0, 0, Vector3(size - e, size - e, minf(size, 24.0) - e), c * 0.80, 1.0)
	for k in 4:                                          # the raised border on all four sides, so it can turn
		var deep := minf(size, 24.0) * 0.5
		for side: float in [-1.0, 1.0]:
			var turn := Basis(Vector3.UP, PI / 2 * k)
			var half := deep if k % 2 == 0 else size * 0.5
			var wide := size if k % 2 == 0 else deep * 2.0
			m.tint = c.lightened(0.28) if side > 0.0 else c * 0.72
			m.xf = Transform3D(turn, turn * Vector3(0, side * (size - e) * 0.5, half - 0.4))
			m.add_round_box(Vector3(wide, e, 2.6), 0.8, 3)
			m.tint = c.lightened(0.10)
			m.xf = Transform3D(turn, turn * Vector3(side * (wide - e) * 0.5, 0, half - 0.4))
			m.add_round_box(Vector3(e, size - e * 1.6, 2.6), 0.8, 3)
			for up: float in [-1.0, 1.0]:                 # rivets
				m.tint = c * 0.55
				m.xf = Transform3D(turn, turn * Vector3(side * (wide * 0.5 - size * 0.16), up * size * 0.34, half - 0.7))
				m.add_blob(Vector3(size * 0.042, size * 0.042, 0.9), 12)


func _question(m: HdMesh, size: float, side: int) -> void:
	var k := size / 16.0
	var half := (minf(size, 24.0) if side % 2 == 0 else size) * 0.5
	var turn := Basis(Vector3.UP, PI / 2 * side)
	var line := PackedVector2Array([Vector2(-3.5, 2.2)])
	for i in 13:
		var a := lerpf(PI * 0.97, -PI * 0.42, i / 12.0)
		line.append(Vector2(cos(a) * 3.4, 2.7 + sin(a) * 2.7))
	line.append_array([Vector2(0.2, -0.5), Vector2(0.0, -2.0)])
	for q in line.size(): line[q] *= k
	for shade in 2:
		m.tint = Color("#a85a08") if shade == 0 else Color("#fffdf2")
		m.xf = Transform3D(turn, turn * Vector3(0.45 * k * (1 - shade), -0.45 * k * (1 - shade), half + 0.1 + 0.5 * shade))
		m.add_stroke(line, 2.6 * k, 1.4, 0.6)
		m.xf = Transform3D(turn, turn * Vector3(0.45 * k * (1 - shade), -4.6 * k - 0.45 * k * (1 - shade), half + 0.1 + 0.5 * shade))
		m.add_round_box(Vector3(2.8 * k, 2.4 * k, 1.4), 0.6, 2)


func _card(m: HdMesh, w: float, h: float, red: bool) -> void:
	var rim := Color("#8c1810") if red else Color("#f4c860")
	var body := Color("#e82418") if red else CREAM
	_bar(m, 0, 0, 0, Vector3(w, h, 3.0), Color("#ff7848") if red else Color("#f6dca4"), 1.4)
	var g := w * 0.11
	_bar(m, 0, 0, 0.7, Vector3(w - g, h - g, 2.6), rim, 1.2)
	_bar(m, 0, 0, 1.1, Vector3(w - g * 1.9, h - g * 1.9, 2.6), body, 1.2)
	_ball(m, 0, -h * 0.24, 2.3, Vector3(w * 0.29, h * 0.10, 0.25), body.lerp(rim, 0.55))


# Frame of a wallpaper with slanted stripes, 40 wide, open in the middle (32 x 32).
func _frame(m: HdMesh, chosen: bool) -> void:
	var a := Color("#ffd428") if chosen else Color("#d4d6dc")
	var b := Color("#c42850") if chosen else Color("#73757f")
	_bar(m, 0, 0, -1.5, Vector3(38, 38, 4), b * 0.6, 1.0)
	for side in 4:
		var turn := Basis(Vector3.BACK, PI / 2 * side)
		for k in 9:                                       # stripes run on around the corners
			var x := -18.0 + k * 4.5
			m.tint = a if k % 2 == 0 else b
			var from := maxf(x - 2.0, -20.0); var to := minf(x + 2.5, 20.0)
			m.xf = Transform3D(turn, turn * Vector3(0, 0, 2.0))
			m.add_plate(PackedVector2Array([Vector2(clampf(from - 2.0, -20, 20), 16), Vector2(clampf(to - 2.0, -20, 20), 16), Vector2(clampf(to + 2.0, -20, 20), 20), Vector2(clampf(from + 2.0, -20, 20), 20)]), 4.0, 0.5)


func _dashes(m: HdMesh) -> void:
	for side in 4:
		var turn := Basis(Vector3.BACK, PI / 2 * side)
		for k in 6:
			m.tint = Color("#fff8e4")
			m.xf = Transform3D(turn, turn * Vector3(-14.6 + k * 5.85, 17.4, 0))
			m.add_round_box(Vector3(3.9, 2.0, 2.4), 0.9, 3)


# A wallpaper as a relief of small tiles, in the colours of the picture that is in the player's own file.
func _paper(m: HdMesh, picture: Image) -> void:
	for y in 32:
		var x := 0
		while x < 32:
			var c := picture.get_pixel(x, y)
			var to := x + 1
			while to < 32 and picture.get_pixel(to, y).is_equal_approx(c): to += 1      # equal neighbours are one long tile
			var up := c.get_luminance() * 1.2
			m.tint = c
			m.xf = Transform3D(Basis.IDENTITY, Vector3((x + to) * 0.5 - 16.0, 15.5 - y, -2.0 + up * 0.5))
			var w := (to - x) * 0.5; var z := 0.5 + up * 0.5
			var f := m.v.size()
			for q in [[-w, 0.5], [w, 0.5], [w, -0.5], [-w, -0.5]]: m.vert(Vector3(q[0], q[1], z), Vector3(signf(q[0]) * 0.12, signf(q[1]) * 0.12, 1))
			m.quad(f, f + 1, f + 2, f + 3)
			for e in 4:                                   # its sides, down to the plate behind
				var p: Array = [[-w, 0.5], [w, 0.5], [w, -0.5], [-w, -0.5]][e]; var r: Array = [[-w, 0.5], [w, 0.5], [w, -0.5], [-w, -0.5]][(e + 1) % 4]
				var out: Vector3 = [Vector3.UP, Vector3.RIGHT, Vector3.DOWN, Vector3.LEFT][e]
				m.quad(m.vert(Vector3(p[0], p[1], -2), out), m.vert(Vector3(r[0], r[1], -2), out), m.vert(Vector3(r[0], r[1], z), out), m.vert(Vector3(p[0], p[1], z), out))
			x = to


# A line of a sign: dark border, bright body.
func _line(m: HdMesh, line: PackedVector2Array, at: Vector2, k: float, c: Color) -> void:
	m.tint = Color("#1a1420")
	m.xf = Transform3D(Basis.IDENTITY, Vector3(at.x, at.y, -0.6))
	m.add_stroke(line, 4.4 * k, 1.6, 0.6)
	m.tint = c
	m.xf = Transform3D(Basis.IDENTITY, Vector3(at.x, at.y, 0.5))
	m.add_stroke(line, 2.2 * k, 1.6, 0.6)


func _digit(m: HdMesh, name: String, at := Vector2.ZERO, k := 1.0, c := Color("#fffdf2")) -> void:
	var line := PackedVector2Array()
	if name == "nought":
		for i in 25: line.append(Vector2(sin(TAU * i / 24.0) * 2.0, cos(TAU * i / 24.0) * 4.9))
	elif name == "three":
		for part in 2:                                    # two bows
			for i in 9:
				var a := lerpf(PI * 0.80, -PI * 0.5, i / 8.0) if part == 0 else lerpf(PI * 0.5, -PI * 0.80, i / 8.0)
				line.append(Vector2(cos(a) * 2.2, (2.6 if part == 0 else -2.4) + sin(a) * 2.4))
	else:
		line.append(Vector2(-2.1, 3.0))
		for i in 9:
			var a := lerpf(PI * 0.85, -PI * 0.22, i / 8.0)
			line.append(Vector2(cos(a) * 2.2, 3.0 + sin(a) * 2.1))
		line.append_array([Vector2(-2.1, -4.6), Vector2(-2.0, -4.9), Vector2(2.6, -4.9)])
	for i in line.size(): line[i] *= k
	_line(m, line, at, k, c)


# w x h over all, middle at the origin.
func _mushroom(m: HdMesh, w: float, h: float, cap: Color, spot: Color) -> void:
	var r := w * 0.5
	var foot := -h * 0.5
	var mega := w > 27.0
	m.tint = CREAM.darkened(0.08)
	m.xf = Transform3D(Basis.from_scale(Vector3(1, 1, 0.8)), Vector3(0, foot, 0))
	var b := r * (0.52 if mega else 0.62)
	m.add_lathe(PackedVector2Array([Vector2(b * 0.8, h * 0.42), Vector2(b, h * 0.26), Vector2(b * 1.04, h * 0.14), Vector2(b * 0.86, h * 0.03), Vector2(b * 0.5, 0), Vector2(0, 0)]), 32)
	m.tint = cap
	m.xf = Transform3D(Basis.from_scale(Vector3(1, 1, 0.8)), Vector3(0, foot + h * 0.34, 0))
	var p := PackedVector2Array([Vector2(0, h * 0.66)])
	for i in range(1, 13):
		var a := PI / 2 * i / 12.0
		p.append(Vector2(sin(a) * r, cos(a) * h * 0.66))
	p.append_array([Vector2(r * 0.97, -h * 0.05), Vector2(r * 0.86, -h * 0.10), Vector2(b * 0.8, -h * 0.05)])
	m.add_lathe(p, 40)
	var place := func(x: float, y: float, size: float) -> void:      # a flat round spot on the cap: x round it, y up
		var n := Vector3(sin(x) * cos(y), sin(y), cos(x) * cos(y))
		var at := Vector3(n.x * r, n.y * h * 0.66, n.z * r * 0.8)
		var up := Vector3(n.x / r, n.y / (h * 0.66), n.z / (r * 0.8)).normalized()
		m.tint = spot
		m.xf = Transform3D(Basis(Quaternion(Vector3.BACK, up)), at + Vector3(0, foot + h * 0.34, 0) - up * 0.25)
		m.add_blob(Vector3(size, size, size * 0.24), 20)
	place.call(0.0, 0.72, r * 0.46)
	place.call(-1.25, 0.32, r * 0.36); place.call(1.25, 0.32, r * 0.36)
	place.call(PI, 0.6, r * 0.4)
	for x: float in [-1.0, 1.0]: _ball(m, x * b * 0.34, foot + h * 0.19, b * 0.80, Vector3(w * 0.030, h * 0.085, 0.6), Color("#201810"))


func _flower(m: HdMesh) -> void:
	m.tint = Color("#38a828")
	m.xf = Transform3D.IDENTITY
	m.add_stroke(PackedVector2Array([Vector2(0, -12), Vector2(0, -2)]), 2.6, 2.6, 1.2)
	for x: float in [-1.0, 1.0]: _ball(m, x * 6.0, -7.4, 0.4, Vector3(5.6, 2.8, 1.4), Color("#58cc34"), x * 0.5)
	_ball(m, 0, 4.5, 0, Vector3(11, 7.8, 2.6), Color("#e83418"))
	_ball(m, 0, 4.5, 0.9, Vector3(8.8, 6.0, 2.6), Color("#f88c1c"))
	_ball(m, 0, 4.5, 1.9, Vector3(7.0, 4.6, 2.3), Color("#ffe038"))
	_ball(m, 0, 4.5, 2.9, Vector3(4.8, 3.3, 2.0), CREAM)
	for x: float in [-1.7, 1.7]: _ball(m, x, 4.7, 4.6, Vector3(0.7, 1.7, 0.5), Color("#201810"))


func _shell(m: HdMesh) -> void:
	m.tint = Color("#f4e2ac")
	m.xf = Transform3D(Basis.from_scale(Vector3(1, 1, 0.8)), Vector3(0, -4, 0))
	m.add_blob(Vector3(12.0, 8.0, 12.0), 28)
	m.tint = Color("#f8f8ff")
	m.xf.origin = Vector3(0, -1.6, 0)
	m.add_lathe(PackedVector2Array([Vector2(11, 1.8), Vector2(13.4, 1.4), Vector2(14.0, 0), Vector2(13.4, -1.4), Vector2(11, -1.8)]), 40)
	m.tint = Color("#1c58e8")
	var p := PackedVector2Array([Vector2(0, 14)])
	for i in range(1, 13): p.append(Vector2(sin(PI / 2 * i / 12.0) * 12.6, cos(PI / 2 * i / 12.0) * 14.0))
	m.add_lathe(p, 40)
	for q in [[0.0, 0.62, 4.6], [-0.95, 0.42, 3.8], [0.95, 0.42, 3.8]]:    # plates of the shell
		var n := Vector3(sin(q[0]) * cos(q[1]), sin(q[1]), cos(q[0]) * cos(q[1]))
		m.tint = Color("#4c8cff")
		m.xf = Transform3D(Basis(Quaternion(Vector3.BACK, Vector3(n.x, n.y * 0.9, n.z / 0.8).normalized())), Vector3(n.x * 12.4, -1.6 + n.y * 13.8, n.z * 10.0))
		m.add_blob(Vector3(q[2], q[2] * 0.95, 0.7), 6)
	for x: float in [-1.0, 1.0]: _ball(m, x * 5.6, -6.4, 7.6, Vector3(2.4, 2.4, 1.2), Color("#2c2018"))


# The face on the card nobody wants.
func _bowser(m: HdMesh) -> void:
	var skin := Color("#f0b428"); var hair := Color("#f04818"); var light := Color("#fce4a0")
	for q in [[0.0, 9.0, 2.2, 5.4, 0.0], [-3.0, 7.6, 1.8, 4.0, 0.5], [3.0, 7.6, 1.8, 4.0, -0.5]]: _ball(m, q[0], q[1], -0.4, Vector3(q[2], q[3], 1.8), hair, q[4])
	_ball(m, 0, 1.0, 0, Vector3(7.4, 7.2, 3.0), skin)
	_ball(m, 0, 4.2, 1.4, Vector3(4.6, 2.6, 2.2), Color("#3ca434"))
	for x: float in [-1.0, 1.0]:
		_ball(m, x * 8.0, 6.6, 0.4, Vector3(1.5, 3.6, 1.4), Color("#fff4d8"), -x * 0.35)      # horns
		_ball(m, x * 8.0, 0.6, 0, Vector3(2.0, 1.6, 1.2), skin, x * 0.6)                        # ears
		_ball(m, x * 3.0, 2.4, 2.6, Vector3(2.0, 1.7, 1.0), Color("#fffdf2"), -x * 0.4)
		_ball(m, x * 2.5, 2.3, 3.4, Vector3(0.8, 1.0, 0.5), Color("#c81808"))
		_ball(m, x * 3.4, 4.2, 3.0, Vector3(2.8, 0.95, 1.0), hair, x * 0.45)                     # brows
	_ball(m, 0, -3.2, 2.0, Vector3(6.4, 4.0, 3.2), light)
	for x: float in [-1.5, 1.5]: _ball(m, x, -1.2, 4.8, Vector3(0.7, 0.55, 0.4), Color("#5a2c10"))
	_ball(m, 0, -4.5, 4.3, Vector3(5.0, 0.55, 0.8), Color("#5a1c10"))
	for x: float in [-3.4, 3.4]: _ball(m, x, -3.7, 4.6, Vector3(0.7, 1.2, 0.5), Color("#fffdf2"))
	_ball(m, 0, -8.0, 1.6, Vector3(4.6, 2.2, 2.4), light)
