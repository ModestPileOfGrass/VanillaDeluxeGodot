extends RefCounted
## Walls of cut stone for towers and castles. Every stone of the original tiles becomes one solid stone with worn edges, at
## the same place and of the same size. The theme says what the tiles show ("masonry"):
##   sets      colours of each kind of stone
##   joints    tile id -> sides with a joint (L R T B). Tiles without a joint between them are one stone of up to 2 x 2 tiles
##   set_of    kind of stone -> tile ids
##   bricks    {ids, set}: even bricks of 16 x 8, every second row moved by half a brick
##   parts     [{ids, list: [[x, y, w, h, set, out], ...]}]: anything else, in pixels inside the tile. The set "rail" is a round
##             bar of metal, the set "bricks" fills the rectangle with bricks
## Ground tiles the theme does not know become one stone each.

const HdRock := preload("hd_rock.gd")
const SLIPPERY := 0x11000  # kind of ground in the game's tile value
const ONLY_ICE := {"auto": true, "out": 7.0, "wear": 10, "gap": 0.3, "depth": 1.4, "vary": 0.1, "sets": {"plain": ["#9adcff"]}}
const NUMBERS := 4  # different stones of each size

static func on_ground(ground: HdGround, k: int) -> Array:
	var look := ground.look
	var w = load("res://scripts/core/hd/world/hd_masonry.gd").new()
	w.g = ground
	w.d = look.get_at("masonry", ONLY_ICE)
	w.front = look.num("ground.front") + float(w.d.get("out", 4.0))
	w._read()
	var some: bool = w.d.has("only")
	var ice := not look.get_at("masonry") is Dictionary   # rock with blocks of ice in it
	for c: Vector2i in ground.solid:
		if floori(float(c.x) / HdGround.CHUNK) != k or some and not ground._is_bare(c) or ice and not w._icy(c): continue
		if ground.cut.has(c): w._slope(c)
		else: w._cell(c)
	return HdRock.nodes(w.places, look.material("stones"), false) + HdRock.nodes(w.ices, look.material("ice"), false) + HdRock.nodes(w.rails, look.material("rail"), false)


var g: HdGround
var d: Dictionary
var front := 10.0
var places := {}
var ices := {}   # the same for stones of ice
var rails := {}
var _joint := {}  # id -> text
var _set := {}    # id -> name
var _parts := {}  # id -> list
var _bricks := {}
var _colours := {}


func _read() -> void:
	for id in d.get("joints", {}): _joint[int(id)] = d.joints[id]
	for s in d.get("set_of", {}):
		for id in d.set_of[s]: _set[int(id)] = s
	for p in d.get("parts", []):
		for id in p.ids: _parts[int(id)] = p.list
	if d.has("bricks"):
		for id in d.bricks.ids: _bricks[int(id)] = true
	for s in d.sets: _colours[s] = (d.sets[s] as Array).map(func(c): return Color.html(c))
	if d.get("auto", false) and g.pictures: _look_at_tiles()
	# Blocks of ice stand in castles, too: their pictures are light and blue
	if g.pictures:
		for id: int in g.values:
			if not _slips(int(g.values[id])) or id < 256 or id > 1023: continue
			var c: Array = _look_at_tile(id)
			if not c.is_empty() and c[1].v > 0.6 and c[1].b > c[1].r * 1.12: _set[id] = "ice"
	_colours["ice"] = [Color("#8fd4ff"), Color("#78c6f8"), Color("#a8e0ff"), Color("#84ccf6")]


# Joints and colours taken from the original pictures: a dark line at the border of a tile is a joint. For tilesets whose
# stones are not listed in the theme.
static var _seen := {}  # tileset pictures -> {id: [joints, colour, rows]}

func _look_at_tiles() -> void:
	var key := g.pictures.get_instance_id()
	if not _seen.has(key):
		_seen.clear()
		_seen[key] = {}
	var known: Dictionary = _seen[key]
	var used := {}
	for c in g.solid: used[g.ids.get(c, 0)] = true
	for id: int in used:
		if id < 256 or _joint.has(id) or _parts.has(id) or _bricks.has(id): continue
		if not known.has(id): known[id] = _look_at_tile(id)
		if known[id].is_empty(): continue
		_joint[id] = known[id][0]
		var c: Color = known[id][1]
		var boost := float(d.get("bright", 1.12))
		c = Color.from_hsv(c.h, minf(c.s * float(d.get("vivid", 0.95)), 1.0), clampf(c.v * boost, 0.0, 1.0))
		var name := "auto%02d%02d%02d" % [int(c.r * 7), int(c.g * 7), int(c.b * 7)]
		_colours[name] = [c, c.darkened(0.10), c.lightened(0.07)]
		_set[id] = name
		if known[id][2].size() > 0:  # several courses inside the tile
			var list := []
			var y := 0
			for cut in known[id][2] + [16]:
				list.append([0, y, 16, cut - y, name])
				y = cut
			_parts[id] = list


func _look_at_tile(id: int) -> Array:
	var img := Image.create_empty(16, 16, false, Image.FORMAT_RGBA8)
	if not g.pictures.paint(id, img, Vector2i.ZERO): return []
	var light := []
	var all := []
	for y in 16:
		for x in 16:
			var c := img.get_pixel(x, y)
			light.append(c.get_luminance())
			all.append([c.get_luminance(), c])
	all.sort_custom(func(a, b): return a[0] < b[0])
	var middle: float = all[128][0]
	var row := func(y: int) -> float:
		var sum := 0.0
		for x in 16: sum += light[y * 16 + x]
		return sum / 16.0
	var col := func(x: int) -> float:
		var sum := 0.0
		for y in 16: sum += light[y * 16 + x]
		return sum / 16.0
	var dark := middle * 0.74
	var j := ""
	if minf(col.call(0), col.call(1)) < dark: j += "L"
	if minf(col.call(15), col.call(14)) < dark: j += "R"
	if minf(row.call(0), row.call(1)) < dark: j += "T"
	if minf(row.call(15), row.call(14)) < dark: j += "B"
	var cuts := []
	for y in range(5, 12):
		if row.call(y) < dark * 0.95 and row.call(y) <= row.call(y - 1) and row.call(y) < row.call(y + 1): cuts.append(y)
	var sum := Color(0, 0, 0)
	for i in range(110, 200): sum += all[i][1]
	return [j, sum / 90.0, cuts.slice(0, 1)]


static func _slips(v: int) -> bool: return v & 0x1f000 == SLIPPERY or v & 0x21f000 == 0x201000      # the second is a slope


## One slips on this tile, and its picture is light and blue.
func _icy(c: Vector2i) -> bool: return _slips(int(g.values.get(g.ids.get(c, 0), 0))) and _set.get(g.ids.get(c, 0), "") == "ice"


func _id(c: Vector2i) -> int:
	return g.ids.get(c, 0) if g.solid.has(c) and not g.cut.has(c) else -1


# Is there no joint between c and the next tile?
func _one(c: Vector2i, to: Vector2i) -> bool:
	var a := _id(c)
	var b := _id(c + to)
	if not _joint.has(a) or not _joint.has(b) or _set.get(a) != _set.get(b): return false
	return not ("R" if to.x else "B") in _joint[a] and not ("L" if to.x else "T") in _joint[b]


# How many tiles in this direction hang together with c: long rows without joints are cut into pairs.
func _before(c: Vector2i, way: Vector2i) -> int:
	var n := 0
	while n < 64 and _one(c + way * (n + 1), -way): n += 1
	return n


func _cell(c: Vector2i) -> void:
	var id := _id(c)
	var o := Vector2(c) * 16.0
	if _parts.has(id):
		for p in _parts[id]:
			if p[4] == "rail": _rail(o, p)
			elif p[4] == "bricks": _brickwork(c, Rect2(p[0], p[1], p[2], p[3]))
			elif p[4] == "peak": HdRock._put(places, "16x16x24x9", HdRock.PEAK, Transform3D(Basis.IDENTITY, Vector3(o.x + 8, -o.y - 8, front - 9.0)), Color(Color.html(p[5]), 0.0))
			else: _stone(Rect2(o.x + p[0], o.y + p[1], p[2], p[3]), p[4], p[5] if p.size() > 5 else 0.0)
	elif _bricks.has(id): _brickwork(c, Rect2(0, 0, 16, 16))
	else:
		var step := Vector2i(_before(c, Vector2i.LEFT) % 2, _before(c, Vector2i.UP) % 2)
		var size := Vector2(16, 16)
		if step == Vector2i.ZERO: size = Vector2(32 if _one(c, Vector2i.RIGHT) else 16, 32 if _one(c, Vector2i.DOWN) else 16)
		else:   # belongs to another one, if that really reaches this far
			var a := c - step
			var whole := _before(a, Vector2i.LEFT) % 2 == 0 and _before(a, Vector2i.UP) % 2 == 0
			if whole and (step.x == 0 or _one(a, Vector2i.RIGHT)) and (step.y == 0 or _one(a, Vector2i.DOWN)): return
		_stone(Rect2(o, size), _set.get(id, d.sets.keys()[0]), 0.0)


# Slanted tile: one stone with the slope of the tile.
func _slope(c: Vector2i) -> void:
	var top: Array = g.solid[c]
	var low: Array = g.under.get(c, [16.0, 16.0])
	var set_: String = _set.get(g.ids.get(c, 0), d.sets.keys()[0])
	var list: Array = _colours[set_]
	var kind := "slope:%d:%d:%d:%d" % [int(top[0]), int(top[1]), int(low[0]), int(low[1])]
	HdRock._put(ices if set_ == "ice" else places, kind, 0, Transform3D(Basis.IDENTITY, Vector3(c.x * 16.0, -c.y * 16.0, front - 1.0)), Color(list[0], 0.0))


func _brickwork(c: Vector2i, r: Rect2) -> void:
	var o := Vector2(c) * 16.0
	var set_: String = d.bricks.set
	for row in 2:
		var y0 := maxf(row * 8.0, r.position.y)
		var y1 := minf(row * 8.0 + 8.0, r.end.y)
		if y1 - y0 < 3.0: continue
		if row == 0: _stone(Rect2(o.x + r.position.x, o.y + y0, r.size.x, y1 - y0), set_, 0.0)
		else:
			var next := _bricks.has(_id(c + Vector2i.RIGHT)) and r.end.x > 15.0
			if not _bricks.has(_id(c + Vector2i.LEFT)) or r.position.x > 0.0: _stone(Rect2(o.x + r.position.x, o.y + y0, 8.0 - r.position.x, y1 - y0), set_, 0.0)
			_stone(Rect2(o.x + 8, o.y + y0, 16.0 if next else r.end.x - 8.0, y1 - y0), set_, 0.0)


func _stone(r: Rect2, set_: String, out: float) -> void:
	if r.size.x < 1.0 or r.size.y < 1.0: return
	var salt := r.position.x * 0.71 + r.position.y * 1.93
	var wear := float(d.get("wear", 12)) * clampf(minf(r.size.x, r.size.y) / 14.0, 0.55, 1.25)
	var kind := "%dx%dx24x%d" % [roundi(r.size.x), roundi(r.size.y), roundi(wear)]
	# small gaps between neighbours. On the outline the stone ends exactly at the line
	var gap := float(d.get("gap", 0.35))
	var a := r.position
	var b := r.end
	if g._is_wall(Vector2(a.x - 1, r.get_center().y)): a.x += gap
	if g._is_wall(Vector2(b.x + 1, r.get_center().y)): b.x -= gap
	if g._is_wall(Vector2(r.get_center().x, a.y - 1)): a.y += gap
	if g._is_wall(Vector2(r.get_center().x, b.y + 1)): b.y -= gap
	var mid := (a + b) * 0.5
	var list: Array = _colours[set_]
	var c: Color = list[int(HdRock.rnd(salt, 1.0) * 0.999 * list.size())]
	c = c * (1.0 + (HdRock.rnd(salt, 2.0) - 0.5) * float(d.get("vary", 0.2)))
	var inside := smoothstep(6.0, 52.0, HdRock.room(g, mid)) * float(d.get("inside", 0.0))
	c = c.lerp(Color.html(d.get("deep", "#20202c")), inside)
	var z := front - 12.0 + out + (HdRock.rnd(salt, 3.0) - 0.5) * float(d.get("depth", 2.4))
	HdRock._put(ices if set_ == "ice" else places, kind, int(HdRock.rnd(salt, 4.0) * 0.999 * NUMBERS), Transform3D(Basis.from_scale(Vector3((b.x - a.x) / roundi(r.size.x), (b.y - a.y) / roundi(r.size.y), 1)), Vector3(mid.x, -mid.y, z)), Color(c, 0.0))


func _rail(o: Vector2, p: Array) -> void:
	var lying: bool = p[2] > p[3]
	var b := Basis.IDENTITY if lying else Basis(Vector3.BACK, PI / 2)
	b = b * Basis.from_scale(Vector3((p[2] if lying else p[3]) / 16.0, (p[3] if lying else p[2]) / 4.0, 1.0))
	HdRock._put(rails, "rail", 0, Transform3D(b, Vector3(o.x + p[0] + p[2] * 0.5, -(o.y + p[1] + p[3] * 0.5), front)), Color.WHITE)


# ---------------------------------------------------------------- walls in the background

## A wall of cut stones, w x h, repeats in both directions. Origin = upper left corner. high, wide: [smallest, largest] of a
## course and of a stone. even: all stones alike, every second course moved. split: share of small stones in pairs.
static func back_wall(look: HdTheme, item: Dictionary) -> ArrayMesh:
	var m := HdMesh.new()
	var w: float = item.w
	var h: float = item.h
	var seed := float(item.get("seed", 1))
	var colours: Array = (item.colours as Array).map(func(c): return Color.html(c))
	var others: Array = (item.get("colours_small", item.colours) as Array).map(func(c): return Color.html(c))
	var wear := roundi(float(item.get("wear", 1.5)) * 10.0)
	var even: bool = item.get("even", false)
	var y := 0.0
	var row := 0
	var add := func(x0: float, y0: float, sw: float, sh: float, salt: float) -> void:
		var some: Array = colours if sw * sh > float(item.high[0]) * float(item.wide[1]) * 0.62 else others
		var c: Color = some[int(HdRock.rnd(salt, 1.0) * 0.999 * some.size())]
		c = c * (1.0 + (HdRock.rnd(salt, 2.0) - 0.5) * float(item.get("vary", 0.25)))
		var kw := maxi(4, snappedi(int(sw), 4))
		var kh := maxi(4, snappedi(int(sh), 4))
		var at := Transform3D(Basis.from_scale(Vector3((sw - 0.8) / kw, (sh - 0.8) / kh, 1)), Vector3(x0 + sw * 0.5, -y0 - sh * 0.5, -10.0 + (HdRock.rnd(salt, 3.0) - 0.5) * float(item.get("depth", 3.0))))
		HdRock.into(m, "%dx%dx20x%d" % [kw, kh, wear], int(HdRock.rnd(salt, 4.0) * 0.999 * NUMBERS), at, Color(c, 0))
	while y < h - 1.0:
		var sh := lerpf(item.high[0], item.high[1], HdRock.rnd(seed + row * 3.0, 11.0)) if not even else float(item.high[0])
		if h - y - sh < float(item.high[0]) * 0.7: sh = h - y
		var x := -float(item.wide[0]) * 0.5 * (row % 2) if even else -18.0 * HdRock.rnd(seed + row, 12.0)
		var from := x
		var n := 0
		while x < from + w - 1.0:
			var salt := seed * 31.0 + row * 17.0 + n * 5.3
			var sw := lerpf(item.wide[0], item.wide[1], HdRock.rnd(salt, 13.0)) if not even else float(item.wide[0])
			if from + w - x - sw < float(item.wide[0]) * 0.8: sw = from + w - x
			if not even and sw < float(item.wide[1]) * 0.6 and HdRock.rnd(salt, 14.0) < float(item.get("split", 0.4)):  # two on top of each other
				var cut := sh * lerpf(0.35, 0.65, HdRock.rnd(salt, 15.0))
				add.call(x, y, sw, cut, salt + 0.5)
				add.call(x, y + cut, sw, sh - cut, salt + 0.9)
			else: add.call(x, y, sw, sh, salt)
			x += sw
			n += 1
		y += sh
		row += 1
	var first := m.v.size()  # the dark behind it
	for q in [[0, 0], [w, 0], [w, -h], [0, -h]]: m.vert(Vector3(q[0], q[1], -6), Vector3.BACK, Vector2.ZERO, Color(0.02, 0.02, 0.03, 0))
	m.quad(first, first + 1, first + 2, first + 3)
	return m.build(null, look.material(item.look))
