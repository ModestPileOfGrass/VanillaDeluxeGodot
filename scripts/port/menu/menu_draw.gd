class_name MenuDraw
extends RefCounted
## Draws the menu design (concept v17, New Super Mario Bros. Wii style) with the graphics card, at the real resolution of
## the window. All sizes are those of the concept: a picture 720 units high and at least 1280 wide.
##
## Shapes are small meshes with colour ramps and edges that fade over one screen pixel, so they are smooth at any size and
## with any renderer. Letters are rasterised at the exact size they are shown at. Pictures and letters come from the
## player's Wii files when they are there (wii_assets.gd). Otherwise the pictures are the ones of menu_icons.gd and the font
## is the open one in scripts/ui/fonts.
##
## Everything that does not change is kept, so drawing a screen again costs only a few calls per button.

const K := preload("res://scripts/port/menu/menu_kit.gd")
const FONT_PATH := "res://scripts/ui/fonts/menu.ttf"
const W := 1280.0
const H := 720.0
const TOP := 150.0             # end of the upper band
const MID0 := 170.0            # middle band
const MID1 := 590.0
const M := 48.0                # side margin
const BAND_T := MID0 + 21 + 24

const ORANGE := [Color8(255, 242, 96), Color8(255, 158, 8)]
const GOLD := [Color8(255, 246, 120), Color8(255, 178, 10)]
const WHITE2 := [Color8(255, 255, 255), Color8(228, 236, 248)]
const GREEN := [Color8(228, 255, 130), Color8(70, 208, 44)]
const INK := [Color8(64, 72, 104), Color8(40, 44, 72)]
const GREY := [Color8(168, 176, 196), Color8(138, 146, 170)]
const DARK := Color8(18, 26, 52)
const LINE := Color8(22, 24, 44)            # edge of the letters
const YELLOW := Color8(255, 214, 20)

const EM := 60.0               # font size at scale 1
const CAP := 0.76              # height of a capital letter, in font sizes
const EDGE := 0.082            # edge of the letters, in font sizes
const WII_ATLAS := Vector2i(1008, 1020)
const WII_CELL := Vector2i(84, 85)

var ci: CanvasItem
var k := 1.0                    # screen pixels per unit
var origin := Vector2.ZERO      # screen pixels
var off := Vector2.ZERO         # units
var alpha := 1.0
var light := 1.0                # above 1: brighter
var zoom := 1.0                 # size of what is drawn, around `pivot` (units, relative to off)
var pivot := Vector2.ZERO
var snap := true                # letters on whole pixels: off while they move
var halo := 0.35                # strength of the shadow around letters. More over a running game
var record := false
var texts: Array[Dictionary] = []
var jobs := {}                  # pictures and letters a recorded screen needs, for prepare()

static var _tex := {}           # pictures by name and height
static var _mesh_cache := {}
static var _group_cache := {}    # finished bars, plates and frames
static var _line_cache := {}     # finished lines of text with all their layers
static var _runs := {}          # shaped lines
static var _font: FontFile
static var _source := ""


static func on(item: CanvasItem, scale: float) -> MenuDraw:
	var d := MenuDraw.new()
	d.ci = item
	d.k = scale
	return d


static func recorder(scale: float) -> MenuDraw:
	var d := MenuDraw.new()
	d.k = scale
	d.record = true
	return d


## Call after the ROM or the Wii files changed.
static func refresh() -> void:
	_tex.clear()
	_runs.clear()
	_line_cache.clear()
	_wii.clear()
	_source = ""


## "wii": letters and pictures of the player's Wii files. "own": the open font and the pictures of this project.
static func source() -> String:
	if _source == "":
		_source = "wii" if PortWiiAssets.available() and PortWiiAssets.glyph("A") != null else "own"
	return _source


# --- Places and colours -------------------------------------------------------------------------

func c(col: Color) -> Color:
	if light != 1.0:
		col = Color(minf(1.0, col.r * light + (light - 1.0) * 0.35), minf(1.0, col.g * light + (light - 1.0) * 0.35), minf(1.0, col.b * light + (light - 1.0) * 0.35), col.a)
	col.a *= alpha
	return col


## Units to screen pixels.
func at_px(p: Vector2) -> Vector2:
	return origin + (off + (pivot + (p - pivot) * zoom if zoom != 1.0 else p)) * k


func px(r: Rect2) -> Rect2:
	return Rect2(at_px(r.position), r.size * k * zoom)


var _into := []                 # set while a group is made: points, colours, indices, places in the picture


func _mesh_at(p: Vector2, m: Array, tex := RID()) -> void:
	if not _into.is_empty():
		var at := at_px(p)
		var first: int = _into[0].size()
		for q: Vector2 in m[0]:
			_into[0].append(q + at)
		_into[1].append_array(m[1])
		for i: int in m[2]:
			_into[2].append(i + first)
		_into[3].append_array(m[3])
		return
	var item := ci.get_canvas_item()
	RenderingServer.canvas_item_add_set_transform(item, Transform2D(0.0, Vector2(zoom, zoom), 0.0, at_px(p)))
	RenderingServer.canvas_item_add_triangle_array(item, m[2], m[0], m[1], m[3], PackedInt32Array(), PackedFloat32Array(), tex)
	RenderingServer.canvas_item_add_set_transform(item, Transform2D.IDENTITY)


## Several shapes that always look the same become one, which is made once and then costs a single call. `make` gets a
## MenuDraw and draws into the box (0, 0, size). `key` holds everything the look depends on besides size and scale.
func group(key: Array, r: Rect2, make: Callable) -> void:
	if ci == null:
		return
	var id := hash([key, r.size, k, alpha, light])
	if not _group_cache.has(id):
		if _group_cache.size() > 800:
			_group_cache.clear()
		var g := MenuDraw.new()
		g.ci = ci
		g.k = k
		g.alpha = alpha
		g.light = light
		g._into = [PackedVector2Array(), PackedColorArray(), PackedInt32Array(), PackedVector2Array()]
		make.call(g, Rect2(Vector2.ZERO, r.size))
		_group_cache[id] = g._into
	_mesh_at(r.position, _group_cache[id])


# --- Shapes -------------------------------------------------------------------------------------

## Rounded box in screen pixels, as triangles. `rings`: [distance to the inside, strength], from the outside in; the last one
## is filled when `fill`. `stops`: [0..1 from top to bottom, colour]. Two stops at one place make a hard line.
static func _mesh(size: Vector2, rt: float, rb: float, rings: Array, filled: bool, stops: Array, src := Rect2()) -> Array:
	var key := hash([size, rt, rb, rings, filled, stops, src])
	if _mesh_cache.has(key):
		return _mesh_cache[key]
	if _mesh_cache.size() > 1200:
		_mesh_cache.clear()
	rt = clampf(rt, 0.0, minf(size.x, size.y) / 2.0)
	rb = clampf(rb, 0.0, minf(size.x, size.y) / 2.0)
	var rows := []                 # [y without inset, angle or NAN, colour or null, order, lower corner]
	var n := clampi(ceili(sqrt(maxf(rt, rb)) * 1.7), 2, 20)
	for i in n + 1:
		var a := -PI / 2 + PI / 2 * i / n
		rows.append([rt + sin(a) * rt, a, null, 0, false])
		rows.append([size.y - rb + sin(a + PI / 2) * rb, a + PI / 2, null, 0, true])
	for i in stops.size():
		var y: float = stops[i][0] * size.y
		if i > 0 and i < stops.size() - 1:
			var a := NAN
			if y < rt:
				a = asin(clampf((y - rt) / rt, -1.0, 1.0))
			elif y > size.y - rb:
				a = asin(clampf((y - size.y + rb) / rb, -1.0, 1.0))
			rows.append([y, a, stops[i][1], i, y > size.y / 2.0])
	for i in rows.size():
		rows[i].append(i)
	rows.sort_custom(func(p, q):
		if absf(p[0] - q[0]) > 0.0001:
			return p[0] < q[0]
		if p[4] != q[4]:
			return not p[4]
		return p[3] < q[3] if p[3] != q[3] else p[5] < q[5])
	var pts := PackedVector2Array()
	var cols := PackedColorArray()
	var uvs := PackedVector2Array()
	var idx := PackedInt32Array()
	var per := rings.size() * 2
	for row: Array in rows:
		var col: Color = row[2] if row[2] != null else _ramp(stops, row[0] / size.y)
		for ring in rings:
			var d: float = ring[0]
			var p := Vector2(size.x - d, row[0])
			if not is_nan(row[1]):
				var r := rb if row[4] else rt
				var m := maxf(r, d)
				p = Vector2(size.x - m, size.y - m if row[4] else m) + Vector2.from_angle(row[1]) * maxf(r - d, 0.0)
			var cc := Color(col, col.a * ring[1])
			pts.append(Vector2(size.x - p.x, p.y))
			pts.append(p)
			cols.append(cc)
			cols.append(cc)
			uvs.append(src.position + Vector2(size.x - p.x, p.y) / size * src.size)
			uvs.append(src.position + p / size * src.size)
	for j in rows.size() - 1:
		var a := j * per
		var b := a + per
		for i in rings.size() - 1:
			for side in 2:
				var q := i * 2 + side
				idx.append_array(PackedInt32Array([a + q, a + q + 2, b + q, b + q, a + q + 2, b + q + 2]))
		if filled:
			var q := per - 2
			idx.append_array(PackedInt32Array([a + q, a + q + 1, b + q, b + q, a + q + 1, b + q + 1]))
	for cap in [0, (rows.size() - 1) * per]:          # the straight edges at the top and the bottom
		for i in rings.size() - 1:
			var q: int = cap + i * 2
			idx.append_array(PackedInt32Array([q, q + 1, q + 2, q + 2, q + 1, q + 3]))
	var out := [pts, cols, idx, uvs]
	_mesh_cache[key] = out
	return out


static func _ramp(stops: Array, t: float) -> Color:
	for i in range(1, stops.size()):
		if t <= stops[i][0]:
			var a: Array = stops[i - 1]
			var b: Array = stops[i]
			return b[1] if b[0] <= a[0] else (a[1] as Color).lerp(b[1], clampf((t - a[0]) / (b[0] - a[0]), 0.0, 1.0))
	return stops[-1][1]


func _stops(stops: Array) -> Array:
	return stops.map(func(s): return [s[0], c(s[1])]) if alpha != 1.0 or light != 1.0 else stops


## Rounded box with a colour ramp from top to bottom. `low`: another radius for the lower corners.
func fill(r: Rect2, radius: float, stops: Array, low := -1.0) -> void:
	if ci:
		_mesh_at(r.position, _mesh(r.size * k, radius * k, (radius if low < 0.0 else low) * k, [[-0.5, 0.0], [0.5, 1.0]], true, _stops(stops)))


func rrect(r: Rect2, radius: float, col: Color) -> void:
	fill(r, radius, [[0.0, col], [1.0, col]])


## Line along the inside of a rounded box, with a colour ramp.
func line(r: Rect2, radius: float, width: float, top: Color, bottom: Color, inset := 0.0) -> void:
	if ci:
		var a := inset * k
		var b := a + maxf(1.0, width * k)
		_mesh_at(r.position, _mesh(r.size * k, radius * k, radius * k, [[a - 0.5, 0.0], [a + 0.5, 1.0], [b - 0.5, 1.0], [b + 0.5, 0.0]], false, _stops([[0.0, top], [1.0, bottom]])))


## Rounded box without a hard edge: shadows and glows. `blur`: width of the soft edge.
func soft(r: Rect2, radius: float, blur: float, col: Color) -> void:
	if ci == null:
		return
	var rings := []
	for i in 9:
		var t := i / 8.0
		rings.append([lerpf(-blur * 0.6, blur * 0.4, t) * k, t * t * (3.0 - 2.0 * t)])
	_mesh_at(r.position, _mesh(r.size * k, radius * k, radius * k, rings, true, _stops([[0.0, col], [1.0, col]])))


func rect(r: Rect2, col: Color) -> void:
	if ci:
		ci.draw_rect(px(r), c(col))


func grad(r: Rect2, top: Color, bottom: Color) -> void:
	ramp(r, [[0.0, top], [1.0, bottom]])


## Box with straight corners and a colour ramp.
func ramp(r: Rect2, stops: Array) -> void:
	if ci:
		_mesh_at(r.position, _mesh(r.size * k, 0.0, 0.0, [[0.0, 1.0]], true, _stops(stops)))


## Picture with round corners. `src` in 0..1 of the picture.
func photo(t: Texture2D, r: Rect2, radius: float, src := Rect2(0, 0, 1, 1), mod := Color.WHITE) -> void:
	if ci and t:
		_mesh_at(r.position, _mesh(r.size * k, radius * k, radius * k, [[-0.5, 0.0], [0.5, 1.0]], true, _stops([[0.0, mod], [1.0, mod]]), src), t.get_rid())


func circle(at: Vector2, radius: float, col: Color) -> void:
	rrect(Rect2(at - Vector2(radius, radius), Vector2(radius, radius) * 2.0), radius, col)


## Convex shape with smooth edges.
func poly(points: Array, col: Color) -> void:
	if ci == null:
		return
	var n := points.size()
	var mid := Vector2.ZERO
	for p: Vector2 in points:
		mid += p / n
	var pts := PackedVector2Array()
	var cols := PackedColorArray()
	var idx := PackedInt32Array()
	var a := c(col)
	for i in n:
		var p: Vector2 = points[i]
		var before: Vector2 = (p - points[i - 1]).normalized()
		var after: Vector2 = (points[(i + 1) % n] - p).normalized()
		var out := Vector2(before.y + after.y, -before.x - after.x)
		out = out / maxf(0.4, out.length_squared() / 2.0)
		if out.dot(p - mid) < 0.0:
			out = -out
		pts.append(at_px(p) - out * 0.5)
		pts.append(at_px(p) + out * 0.5)
		cols.append(a)
		cols.append(Color(a, 0.0))
		var j := (i + 1) % n
		idx.append_array(PackedInt32Array([i * 2, i * 2 + 1, j * 2, j * 2, i * 2 + 1, j * 2 + 1]))
		if i > 1:
			idx.append_array(PackedInt32Array([0, i * 2 - 2, i * 2]))
	RenderingServer.canvas_item_add_triangle_array(ci.get_canvas_item(), idx, pts, cols)


## Arrow head with round corners.
func triangle(at: Vector2, size: float, dir: Vector2, col: Color, edge := Color(0, 0, 0, 0)) -> void:
	var n := Vector2(-dir.y, dir.x)
	var corners := [at + dir * size * 0.62, at - dir * size * 0.5 + n * size * 0.92, at - dir * size * 0.5 - n * size * 0.92]
	if edge.a > 0.0:
		poly(_round(corners, size * 0.42), edge)
	poly(_round(corners, size * 0.18), col)


## The outline at a distance `r` around a triangle.
static func _round(p: Array, r: float) -> Array:
	var out := []
	for i in 3:
		var a: Vector2 = (p[i] - p[i - 1]).normalized()
		var b: Vector2 = (p[(i + 1) % 3] - p[i]).normalized()
		var from := Vector2(a.y, -a.x).angle()
		var turn := wrapf(Vector2(b.y, -b.x).angle() - from, 0.0, TAU)
		for s in 7:
			out.append(p[i] + Vector2.from_angle(from + turn * s / 6.0) * r)
	return out


# --- Pictures -----------------------------------------------------------------------------------

## A picture by its Wii name: from the Wii files, or drawn at `px_h` pixels height by menu_icons.gd.
static func pic(name: String, px_h: int) -> Texture2D:
	if source() == "wii":
		if not _tex.has(name):
			_tex[name] = null
			for a in [K.GS, K.SI]:
				var t := PortWiiAssets.texture(a, name + ".tpl")
				if t:
					var img := t.get_image()
					img.convert(Image.FORMAT_RGBA8)
					img.fix_alpha_edges()
					img.generate_mipmaps()
					_tex[name] = ImageTexture.create_from_image(img)
					break
		if _tex[name]:
			return _tex[name]
	var key := "%s@%d" % [name, px_h]
	if not _tex.has(key):
		var img := MenuIcons.image(name, px_h)
		if img:
			img.generate_mipmaps()
		_tex[key] = ImageTexture.create_from_image(img) if img else null
	return _tex[key]


## Width of a picture for a height.
static func icon_w(name: String, h: float) -> float:
	if source() == "wii":
		var t := pic(name, 64)
		if t:
			return h * t.get_width() / t.get_height()
	return h * MenuIcons.shape(name)


## Draws a picture around a point, `h` units high. `squeeze`: 0..1 of its width, for turning coins.
func icon(name: String, at: Vector2, h: float, mod := Color.WHITE, squeeze := 1.0) -> void:
	if ci == null:
		jobs["i|%s|%d" % [name, maxi(4, roundi(h * k))]] = [name, maxi(4, roundi(h * k))]
		return
	var t := pic(name, maxi(4, roundi(h * k)))
	if t == null:
		return
	var s := Vector2(icon_w(name, h) * squeeze, h)
	var r := px(Rect2(at - s / 2.0, s))
	if snap and squeeze == 1.0 and zoom == 1.0:
		r = Rect2(r.position.round(), Vector2(t.get_size()) if source() == "own" else r.size)
	ci.draw_texture_rect(t, r, false, c(mod))


func image(t: Texture2D, r: Rect2, mod := Color.WHITE) -> void:
	if ci and t:
		ci.draw_texture_rect(t, px(r), false, c(mod))


# --- Letters ------------------------------------------------------------------------------------

static func font() -> FontFile:
	if _font == null:
		_font = FontFile.new()
		if ResourceLoader.exists(FONT_PATH):
			_font.data = (load(FONT_PATH) as FontFile).data
		else:
			_font.data = FileAccess.get_file_as_bytes(FONT_PATH)
		_font.antialiasing = TextServer.FONT_ANTIALIASING_GRAY
		_font.hinting = TextServer.HINTING_NONE
		_font.subpixel_positioning = TextServer.SUBPIXEL_POSITIONING_ONE_QUARTER
		_font.fallbacks = [ThemeDB.fallback_font]        # for letters of file and device names it does not have
	return _font


## One line, ready for the graphics card: {w: width in pixels, parts: [[texture, points, uvs, indices], ...]}
static func _run(s: String, size: int, edge: int) -> Dictionary:
	var key := "%d|%d|%s" % [size, edge, s]
	if _runs.has(key):
		return _runs[key]
	if _runs.size() > 2500:
		_runs.clear()
	var out := _wii_run(s, size, edge) if source() == "wii" else _font_run(s, size, edge)
	_runs[key] = out
	return out


static func _font_run(s: String, size: int, edge: int) -> Dictionary:
	var ts := TextServerManager.get_primary_interface()
	var shaped := ts.create_shaped_text()
	ts.shaped_text_add_string(shaped, s, font().get_rids(), size)
	var parts := {}
	var x := 0.0
	var fs := Vector2i(size, edge)
	for g: Dictionary in ts.shaped_text_get_glyphs(shaped):
		var f: RID = g.font_rid
		if f.is_valid() and g.index != 0:
			# Quarter pixel steps, as the engine's own text: bits 27 and 28 of the glyph number.
			var pen: float = x + g.offset.x + 0.125
			var glyph: int = g.index | (int(floorf(4.0 * pen) - 4.0 * floorf(pen)) << 27)
			var tex := ts.font_get_glyph_texture_rid(f, fs, glyph)
			if tex.is_valid():
				var box := ts.font_get_glyph_uv_rect(f, fs, glyph)
				var whole := ts.font_get_glyph_texture_size(f, fs, glyph)
				var r := Rect2(Vector2(floorf(pen), roundf(g.offset.y)) + ts.font_get_glyph_offset(f, fs, glyph), ts.font_get_glyph_size(f, fs, glyph))
				if not parts.has(tex):
					parts[tex] = [tex, PackedVector2Array(), PackedVector2Array(), PackedInt32Array()]
				var p: Array = parts[tex]
				var n: int = p[1].size()
				for q: Vector2 in [Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1)]:
					p[1].append(r.position + q * r.size)
					p[2].append((box.position + q * box.size) / whole)
				p[3].append_array(PackedInt32Array([n, n + 1, n + 2, n, n + 2, n + 3]))
		x += g.advance + size * (0.12 if s[g.start] == " " else 0.018)
	ts.free_rid(shaped)
	return {"w": x, "parts": parts.values()}


## Width of a line in units.
static func text_w(s: String, scale: float) -> float:
	return _run(s, roundi(EM), 0).w * scale


static func text_size(s: String, scale: float) -> Vector2:
	return Vector2(text_w(s, scale), CAP * EM * scale)


## Draws a line. align: 0 left, 1 centre, 2 right. valign: 0 the capitals start at `at`, 1 they are centred on it, so lines
## with and without long letters sit on the same height. Shrinks when wider than max_w. Returns the size used.
func text(s: String, at: Vector2, scale: float, cols: Array = ORANGE, align := 0, valign := 0, max_w := 0.0, edge := LINE, drop := -1.0) -> Vector2:
	if drop < 0.0:
		drop = halo
	if s == "":
		return Vector2.ZERO
	var w := text_w(s, scale)
	if max_w > 0.0 and w > max_w:
		scale *= max_w / w
		w = max_w
	var size := Vector2(w, CAP * EM * scale)
	var p := at - Vector2(size.x * align / 2.0, size.y / 2.0 if valign == 1 else 0.0)
	if record:
		texts.append({"text": s, "px": px(Rect2(p, size)), "scale": scale})
	var fs := maxi(4, roundi(EM * scale * k))
	var o := maxi(1, roundi(EM * EDGE * scale * k)) if edge.a > 0.0 else 0
	if ci == null:
		jobs["t|%s|%d|%d|%s" % [s, fs, o, drop > 0.0]] = [s, fs, o, drop > 0.0]
		return size
	var base := at_px(p + Vector2(0, size.y))
	if snap and zoom == 1.0:
		base = base.round()
	var key := "%d|%d|%s|%s|%s|%s" % [fs, o, drop, edge.to_html(), cols, s]
	var parts: Array = _line_cache.get(key, [])
	var still := alpha == 1.0 and light == 1.0
	if parts.is_empty() or not still:
		parts = []
		if drop > 0.0:            # soft shadow: thin copies, each a little wider, more of them for large letters
			var down := Vector2(0, fs * 0.055)
			_letters(parts, s, fs, maxi(1, o), down * 1.2, [Color(0, 0, 0, drop)])
			var n := _soft_steps(fs)
			for i in n:
				_letters(parts, s, fs, _soft_edge(fs, o, i), down * (1.2 + 0.5 * (i + 1) / n), [Color(0, 0, 0, drop * 0.42 / n)])
		if o > 0:
			_letters(parts, s, fs, o, Vector2.ZERO, [edge])
		_letters(parts, s, fs, 0, Vector2.ZERO, cols)
		if still:
			if _line_cache.size() > 1200:
				_line_cache.clear()
			_line_cache[key] = parts
	var item := ci.get_canvas_item()
	for part: Array in parts:
		RenderingServer.canvas_item_add_set_transform(item, Transform2D(0.0, Vector2(zoom, zoom), 0.0, base + part[0]))
		RenderingServer.canvas_item_add_triangle_array(item, part[1], part[2], part[3], part[4], PackedInt32Array(), PackedFloat32Array(), part[5])
	RenderingServer.canvas_item_add_set_transform(item, Transform2D.IDENTITY)
	return size


static func _soft_steps(fs: int) -> int:
	return 1 if fs < 34 else (3 if fs < 80 else 6)


static func _soft_edge(fs: int, edge: int, i: int) -> int:
	return edge + maxi(1, roundi(fs * 0.075 * (i + 1) / _soft_steps(fs)))


## Makes what recorded screens need on another thread, so these screens open without a delay later.
static func prepare(list: Dictionary) -> void:
	source()
	font()
	var todo := []
	for key: String in list:
		var j: Array = list[key]
		if key[0] == "i" and source() == "own" and not _tex.has("%s@%d" % j):
			todo.append(j)
		elif key[0] == "t" and source() == "own":
			var edges := [0, j[2]] if j[2] > 0 else [0]
			if j[3]:
				edges.append(maxi(1, j[2]))
				edges.append_array(range(_soft_steps(j[1])).map(func(i): return _soft_edge(j[1], j[2], i)))
			for e in edges:
				if not _runs.has("%d|%d|%s" % [j[1], e * EDGE_UNIT, j[0]]):
					todo.append([j[0], j[1], e * EDGE_UNIT])
		elif key[0] == "v":
			todo.append(j)
		elif key[0] == "b":
			todo.push_front(j)
	if todo.is_empty():
		return
	UiWork.add(func():
		for j in todo:
			if UiWork.stop:
				return
			if j.is_empty():
				for name in MenuBack.LAYERS:
					MenuBack._blurred(name)
			elif j[0] is int:
				MenuBack.view_pics(j[0], j[1])
			elif j.size() == 3:
				var key := "%d|%d|%s" % [j[1], j[2], j[0]]
				var run := _font_run(j[0], j[1], j[2])
				(func(): _runs[key] = run).call_deferred()
			else:
				var img := MenuIcons.image(j[0], j[1])
				if img:
					img.generate_mipmaps()
					var t := ImageTexture.create_from_image(img)
					(func(): _tex["%s@%d" % j] = t).call_deferred())


## Adds one layer of a line to `parts`: [place, indices, points, colours, places in the atlas, atlas]
func _letters(parts: Array, s: String, fs: int, edge: int, at: Vector2, cols: Array) -> void:
	var high := fs * CAP
	var top := c(cols[0])
	var low := c(cols[-1])
	for part: Array in _run(s, fs, edge * EDGE_UNIT).parts:
		var cc := PackedColorArray()
		cc.resize(part[1].size())
		for n in cc.size():
			cc[n] = top.lerp(low, 1.0 + part[1][n].y / high)
		parts.append([at, part[3], part[1], cc, part[2], part[0]])


const EDGE_UNIT := 4             # the engine counts the edge of letters in quarters of a pixel


## Several lines, broken at words. Returns the height used.
func text_box(s: String, at: Vector2, scale: float, max_w: float, line_h: float, cols: Array = WHITE2, align := 0) -> float:
	var n := 0
	for l in lines_of(s, scale, max_w):
		text(l, Vector2(at.x, at.y + n * line_h + line_h / 2.0), scale, cols, align, 1, max_w)
		n += 1
	return n * line_h


static func lines_of(s: String, scale: float, max_w: float) -> PackedStringArray:
	var out := PackedStringArray()
	for para in s.split("\n"):
		var now := ""
		for word in para.split(" "):
			var next := word if now == "" else now + " " + word
			if now != "" and text_w(next, scale) > max_w:
				out.append(now)
				now = word
			else:
				now = next
		out.append(now)
	return out


# --- Letters of the Wii files -------------------------------------------------------------------

static var _wii := {}            # fill, line: images and textures; glyphs: code -> [slot, left, advance, seen]


static func _wii_glyph(code: int) -> Array:
	if _wii.is_empty():
		_wii = {"glyphs": {}, "fill": Image.create_empty(WII_ATLAS.x, WII_ATLAS.y, false, Image.FORMAT_RGBA8), "fill_tex": null, "line_tex": null}
		_wii.fill.fill(Color(1, 1, 1, 0))
		_wii.line = _wii.fill.duplicate()
	if _wii.glyphs.has(code):
		return _wii.glyphs[code]
	var per := WII_ATLAS / WII_CELL
	var n: int = _wii.glyphs.size() % (per.x * per.y)
	var slot := Vector2i(n % per.x, n / per.x) * WII_CELL
	var d: PackedByteArray = PortWiiAssets._font["_d"]
	var gi := PortWiiAssets._cmap(d, code)
	var w3: Array = K._widths().get(gi, [0, 60, 60])
	var t := PortWiiAssets.glyph(char(code)) if gi >= 0 else null
	if t:
		var im := t.get_image()
		im.convert(Image.FORMAT_RGBA8)
		# Brightness of the letter: 1 filling, 0 edge.
		var b := im.get_data()
		var f := b.duplicate()
		for i in range(0, b.size(), 4):
			f[i + 3] = b[i] * b[i + 3] / 255
			for j in 3:
				f[i + j] = 255
				b[i + j] = 255
		var box := Rect2i(Vector2i.ZERO, im.get_size())
		_wii.fill.blit_rect(Image.create_from_data(im.get_width(), im.get_height(), false, Image.FORMAT_RGBA8, f), box, slot)
		_wii.line.blit_rect(Image.create_from_data(im.get_width(), im.get_height(), false, Image.FORMAT_RGBA8, b), box, slot)
		for name in ["fill", "line"]:
			var m := (_wii[name] as Image).duplicate() as Image
			m.generate_mipmaps()
			if _wii[name + "_tex"]:
				_wii[name + "_tex"].update(m)
			else:
				_wii[name + "_tex"] = ImageTexture.create_from_image(m)
	_wii.glyphs[code] = [slot, int(w3[0]), int(w3[2]), t != null]
	return _wii.glyphs[code]


## The Wii letters have one fixed edge, so `edge` only says which of the two layers is wanted.
static func _wii_run(s: String, size: int, edge: int) -> Dictionary:
	var f := size / EM
	var part := [RID(), PackedVector2Array(), PackedVector2Array(), PackedInt32Array()]
	var x := 0.0
	for i in s.length():
		var g := _wii_glyph(s.unicode_at(i))
		if g[3]:
			var n: int = part[1].size()
			for q: Vector2 in [Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1)]:
				part[1].append((Vector2(x + g[1], -56.0) + q * Vector2(WII_CELL)) * f)
				part[2].append((Vector2(g[0]) + q * Vector2(WII_CELL)) / Vector2(WII_ATLAS))
			part[3].append_array(PackedInt32Array([n, n + 1, n + 2, n, n + 2, n + 3]))
		x += g[2]
	var t: Texture2D = _wii.get("line_tex" if edge > 0 else "fill_tex")
	part[0] = t.get_rid() if t else RID()
	return {"w": x * f, "parts": [part] if t else []}


# --- Parts of the design ------------------------------------------------------------------------

static func shade(col: Color, by: float) -> Color:
	return col.lightened(by) if by > 0.0 else col.darkened(-by)


## The glossy bar: dark rim, colour ramp, light on the upper half and along the lower edge.
func bar(r: Rect2, col: Color, a := 1.0, radius := -1.0) -> void:
	group(["bar", col, a, radius], r, func(g: MenuDraw, q: Rect2): g._bar(q, col, a, radius))


func _bar(r: Rect2, col: Color, a: float, radius: float) -> void:
	var rad := r.size.y * 0.42 if radius < 0.0 else radius
	var rim := maxf(1.5, minf(3.0, r.size.y * 0.045))
	fill(r, rad, [[0.0, Color(shade(col, -0.35), a)], [1.0, Color(shade(col, -0.55), a)]])
	var q := r.grow(-rim)
	fill(q, rad - rim, [[0.0, Color(shade(col, 0.3), a)], [0.12, Color(shade(col, 0.12), a)], [0.55, Color(col, a)], [1.0, Color(shade(col, -0.22), a)]])
	var g := Rect2(q.position + Vector2(rim * 1.4, rim * 0.9), Vector2(q.size.x - rim * 2.8, q.size.y * 0.42))
	fill(g, minf(rad - rim * 2.0, g.size.y * 0.7), [[0.0, Color(1, 1, 1, 0.5 * a)], [1.0, Color(1, 1, 1, 0.1 * a)]], g.size.y * 0.35)
	line(q, rad - rim, 1.4, Color(1, 1, 1, 0.0), Color(1, 1, 1, 0.3 * a))


## Dark see-through bar for words and rows.
func plate(r: Rect2, col := DARK, a := 0.82, radius := -1.0) -> void:
	group(["plate", col, a, radius], r, func(g: MenuDraw, q: Rect2):
		var rad := q.size.y * 0.42 if radius < 0.0 else radius
		g.fill(q, rad, [[0.0, Color(shade(col, 0.06), a)], [1.0, Color(shade(col, -0.12), a)]])
		g.line(q, rad, 1.5, Color(1, 1, 1, 0.26), Color(1, 1, 1, 0.07)))


## Yellow frame around what is chosen, with a glow.
func chosen(r: Rect2, radius: float, glow := 1.0) -> void:
	group(["chosen", radius, glow], r, func(g: MenuDraw, q: Rect2):
		g.soft(q.grow(3), radius + 3, 20, Color(1.0, 0.88, 0.25, 0.55 * glow))
		g.fill(q, radius, [[0.0, Color8(255, 252, 170)], [0.35, Color8(255, 224, 40)], [1.0, Color8(255, 170, 0)]])
		g.line(q, radius, 1.5, Color8(196, 120, 0), Color8(150, 78, 0)))


## Button with a yellow frame when chosen. `r` is the button without the frame.
func button(label: String, col: Color, r: Rect2, on_it: bool, sc := 0.58, picture := "", enabled := true) -> void:
	var rad := r.size.y * 0.42
	soft(Rect2(r.position + Vector2(0, 5), r.size).grow(4 if on_it else 0), rad, 14, Color(0, 0, 0, 0.42))
	if on_it:
		chosen(r.grow(7), rad + 7)
	bar(r, col if enabled else col.lerp(Color8(110, 114, 128), 0.8))
	var x0 := 0.0
	if picture != "":
		x0 = r.size.y * 1.45
		if picture == "vs":
			icon("im_luijiIcon_01", r.position + Vector2(r.size.y * 1.24, r.size.y * 0.42), r.size.y * 0.54)
			icon("im_marioIcon_01", r.position + Vector2(r.size.y * 0.72, r.size.y * 0.56), r.size.y * 0.54)
			x0 = r.size.y * 1.6
		else:
			icon(picture, r.position + Vector2(r.size.y * 0.9, r.size.y / 2.0), r.size.y * 0.7)
	text(label, Vector2(r.position.x + x0 + (r.size.x - x0) / 2.0, r.get_center().y), sc, GOLD if on_it else WHITE2, 1, 1, r.size.x - x0 - 34.0)


## Dark bar with one line of text.
func info(s: String, r: Rect2, sc := 0.42, cols: Array = WHITE2) -> void:
	plate(r)
	text(s, r.get_center(), sc, cols, 1, 1, r.size.x - 40.0)


func pill(label: String, col: Color, r: Rect2, sc := 0.55, on_it := false) -> void:
	soft(Rect2(r.position + Vector2(0, 4), r.size), r.size.y * 0.42, 12, Color(0, 0, 0, 0.35))
	if on_it:
		chosen(r.grow(5), r.size.y * 0.42 + 5, 0.6)
	bar(r, col)
	text(label, r.get_center(), sc, GOLD if on_it else WHITE2, 1, 1, r.size.x - 28.0)


const SHAPES := ["pad", "cross", "circle", "square", "triangle", "ud", "lr", "<>"]


static func _key_w(w: String) -> float:
	return 42.0 if w.length() == 1 or w in SHAPES else text_w(w, 0.3) + 26.0


## Button picture of the help bar. `what`: accept, back, alt, alt2, tabs, sides, updown, touch, peek, menu
func key(what: String, at: Vector2) -> float:
	var x := at.x
	var pad := UiNav.picture_kind() != "keys"
	for w in UiPrompt.words(what):
		w = w.replace("\u00a0", " ")
		var wide := _key_w(w)
		var r := Rect2(x, at.y, wide, 42)
		var rad := 21.0 if pad and (w.length() == 1 or w in ["cross", "circle", "square", "triangle"]) else 12.0
		soft(Rect2(r.position + Vector2(0, 2), r.size), rad, 6, Color(0, 0, 0, 0.5))
		fill(r, rad, [[0.0, Color8(150, 158, 182)], [1.0, Color8(92, 100, 128)]])
		fill(Rect2(x + 1.5, at.y + 1.5, wide - 3, 36), rad - 1.5, [[0.0, Color.WHITE], [1.0, Color8(212, 220, 236)]])
		var m := r.get_center() - Vector2(0, 1.5)
		var ink := Color8(48, 56, 92)
		match w:
			"ud", "pad":
				triangle(m + Vector2(0, -8), 8, Vector2.UP, ink)
				triangle(m + Vector2(0, 8), 8, Vector2.DOWN, ink)
			"lr", "<>":
				triangle(m + Vector2(-8, 0), 8, Vector2.LEFT, ink)
				triangle(m + Vector2(8, 0), 8, Vector2.RIGHT, ink)
			"cross", "circle", "square", "triangle":
				icon("key_" + w, m, 24)
			_:
				text(w, m, 0.4 if w.length() == 1 else 0.3, [ink, ink], 1, 1, wide - 8.0, Color(0, 0, 0, 0), 0.0)
		x += wide + 5
	return x - at.x - 5


func key_width(what: String) -> float:
	var x := 0.0
	for w in UiPrompt.words(what):
		x += _key_w(w.replace("\u00a0", " ")) + 5
	return x - 5


## Help bar at the bottom left: [[button, words], ...]
func hint(parts: Array, at: Vector2) -> Rect2:
	var w := 16.0
	for p in parts:
		w += key_width(p[0]) + 12 + text_w(p[1], 0.4) + 30
	var r := Rect2(at.x, at.y, w - 6, 56)
	plate(r)
	var x := at.x + 16
	for p in parts:
		x += key(p[0], Vector2(x, at.y + 7)) + 12
		x += text(p[1], Vector2(x, at.y + 28), 0.4, WHITE2, 0, 1).x + 30
	return r


## White card with a soft shadow.
func card(r: Rect2, radius: float, on_it := false) -> void:
	soft(Rect2(r.position + Vector2(0, 7), r.size), radius, 22, Color(0, 0, 0, 0.45))
	if on_it:
		chosen(r, radius)
	else:
		fill(r, radius, [[0.0, Color.WHITE], [1.0, Color8(222, 232, 246)]])


## White frame with round corners around a picture.
func framed(t: Texture2D, r: Rect2, radius := 16.0, pad := 10.0, src := Rect2(0, 0, 1, 1)) -> void:
	card(r.grow(pad), radius + pad)
	photo(t, r, radius, src)
