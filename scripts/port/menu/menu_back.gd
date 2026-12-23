class_name MenuBack
## The background of the menu, in the layout of the concept: sky band above, hills out of focus and darkened with fine lines
## in the middle, ground below, and the two golden separators. The title screen shows the same hills in focus.
## Everything is drawn from shapes at the resolution of the window, in layers that repeat sideways and drift slowly at
## different speeds.

const TILE := 1280.0           # width of a layer in units
const LAYERS := {              # name: [height, units per second]
	"clouds": [262.0, 5.0], "far": [250.0, 2.0], "hills": [330.0, 0.0], "near": [170.0, 0.0]}
const GROUND := 340.0          # width of a piece of ground
const GROUND_H := 150.0
const SOFT := 0.25             # size of the pictures that are out of focus

static var _pics := {}
static var _k := 0.0


static func refresh() -> void:
	_pics.clear()


## Makes the pictures for a scale, so the first frame has no delay.
static func prepare(scale: float) -> void:
	if not is_equal_approx(_k, scale):
		_pics.clear()
		_k = scale


static func _pic(name: String, size: Vector2, body: Callable, scale: float) -> Texture2D:
	if not _pics.has(name):
		_pics[name] = _make(size, body.call(), scale)
	return _pics[name]


static func _make(size: Vector2, body: String, scale: float) -> ImageTexture:
	var img := Image.new()
	if img.load_svg_from_string("<svg xmlns='http://www.w3.org/2000/svg' width='%d' height='%d' viewBox='0 0 %d %d'>%s</svg>" % [size.x, size.y, size.x, size.y, body], scale) != OK:
		img = Image.create_empty(4, 4, false, Image.FORMAT_RGBA8)
	img.convert(Image.FORMAT_RGBA8)
	return ImageTexture.create_from_image(img)


## A layer out of focus: made small, blurred, and enlarged softly by the graphics card.
static func _blurred(name: String) -> Texture2D:
	var key := name + "~"
	if _pics.has(key):
		return _pics[key]
	var t := _blur(name)
	if OS.get_thread_caller_id() != OS.get_main_thread_id():
		(func(): _pics[key] = t).call_deferred()
	else:
		_pics[key] = t
	return t


static func _blur(name: String) -> Texture2D:
	var src := _make(Vector2(TILE, LAYERS[name][0] + 60.0), "<g transform='translate(0 30)'>" + _body(name) + "</g>", SOFT).get_image()
	var w := src.get_width()
	var full := Vector2i(w * 2, src.get_height())
	# Twice side by side, so the blur also works across the ends and the picture still repeats.
	var alpha := Image.create_empty(full.x, full.y, false, Image.FORMAT_RGBA8)
	for x in [-w / 2, w / 2, w * 3 / 2]:
		alpha.blit_rect(src, Rect2i(0, 0, w, full.y), Vector2i(x, 0))
	# Colours without see-through parts, so nothing dark comes in at the edges.
	var colour := Image.create_empty(full.x, full.y, false, Image.FORMAT_RGBA8)
	colour.fill(Color(FAR_COLOR[name]))
	colour.blend_rect(alpha, Rect2i(Vector2i.ZERO, full), Vector2i.ZERO)
	var small := full / 4
	for img: Image in [alpha, colour]:
		img.resize(small.x, small.y, Image.INTERPOLATE_LANCZOS)
	for y in small.y:
		for x in small.x:
			var c := colour.get_pixel(x, y)
			c.a = alpha.get_pixel(x, y).a
			colour.set_pixel(x, y, c)
	colour.resize(full.x, full.y, Image.INTERPOLATE_CUBIC)
	return ImageTexture.create_from_image(colour.get_region(Rect2i(w / 2, 0, w, full.y)))


const FAR_COLOR := {"clouds": "#eaf6ff", "far": "#a6dfce", "hills": "#8ed860", "near": "#52b844"}


# --- Shapes of the scenery ----------------------------------------------------------------------

static func _body(name: String, w: Array = WORLDS[0]) -> String:
	match name:
		"clouds": return _clouds()
		"far": return _hills([[90, 300, 190, 0], [360, 380, 245, 1], [660, 300, 180, 0], [930, 360, 225, 1], [1190, 320, 200, 0]], 250, w[2], "#ffffff", 0.16)
		"hills": return _hills([[210, 330, 300, 1], [480, 300, 205, 0], [800, 380, 320, 1], [1085, 330, 235, 0]], 330, w[3], w[4], 0.42)
		"near": return _bushes()
	return ""


static func _dome(cx: float, base: float, w: float, h: float) -> String:
	var t := base - h
	var a := w / 2.0
	return "M%.1f %.1f C%.1f %.1f %.1f %.1f %.1f %.1f C%.1f %.1f %.1f %.1f %.1f %.1f Z" % [cx - a, base, cx - a * 0.92, t + h * 0.22, cx - a * 0.5, t, cx, t, cx + a * 0.5, t, cx + a * 0.92, t + h * 0.22, cx + a, base]


## Round hills, some with spots and some with bands. Each: [middle, width, height, kind]. Repeats sideways.
static func _hills(list: Array, base: float, cols: Array, mark: String, strength: float) -> String:
	var out := "<defs><linearGradient id='g' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='%s'/><stop offset='1' stop-color='%s'/></linearGradient>" % cols
	out += "<radialGradient id='l' cx='0.32' cy='0.16' r='0.62'><stop offset='0' stop-color='#fff' stop-opacity='0.55'/><stop offset='1' stop-color='#fff' stop-opacity='0'/></radialGradient>"
	out += "<linearGradient id='s' x1='0' y1='0' x2='1' y2='0'><stop offset='0.55' stop-color='#0b5a4a' stop-opacity='0'/><stop offset='1' stop-color='#0b5a4a' stop-opacity='0.34'/></linearGradient>"
	var body := ""
	var n := 0
	for h in list:
		for shift in [-TILE, 0.0, TILE]:
			var cx: float = h[0] + shift
			if cx + h[1] / 2.0 < 0.0 or cx - h[1] / 2.0 > TILE:
				continue
			var d := _dome(cx, base, h[1], h[2])
			out += "<clipPath id='c%d'><path d='%s'/></clipPath>" % [n, d]
			body += "<path d='%s' fill='url(#g)'/><g clip-path='url(#c%d)' fill='%s' fill-opacity='%s'>" % [d, n, mark, strength]
			var top: float = base - h[2]
			if h[3] == 0:
				for p in [[-0.2, 0.2, 0.085], [0.14, 0.3, 0.11], [-0.3, 0.5, 0.1], [0.02, 0.62, 0.12], [0.33, 0.62, 0.09], [-0.17, 0.86, 0.1], [0.22, 0.92, 0.1]]:
					body += "<ellipse cx='%.1f' cy='%.1f' rx='%.1f' ry='%.1f'/>" % [cx + p[0] * h[1], top + p[1] * h[2], p[2] * h[1] * 0.62, p[2] * h[1] * 0.78]
			else:
				for i in 5:
					var y: float = top + h[2] * (0.16 + i * 0.19)
					body += "<path d='M%.1f %.1f Q%.1f %.1f %.1f %.1f L%.1f %.1f Q%.1f %.1f %.1f %.1f Z'/>" % [cx - h[1], y - 40, cx, y + 46, cx + h[1], y - 40, cx + h[1], y - 22, cx, y + 64, cx - h[1], y - 22]
			body += "</g><path d='%s' fill='url(#l)'/><path d='%s' fill='url(#s)'/>" % [d, d]
			n += 1
	return out + "</defs>" + body


static func _clouds() -> String:
	var out := "<defs><linearGradient id='g' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='#ffffff'/><stop offset='1' stop-color='#d3ecfb'/></linearGradient></defs>"
	for c in [[150, 80, 1.0], [430, 170, 0.62], [720, 60, 0.8], [980, 150, 1.05], [1215, 60, 0.6]]:
		for shift in [-TILE, 0.0, TILE]:
			var puffs := ""
			for p in [[-78, 14, 32], [-36, -10, 44], [18, -24, 54], [66, 0, 40], [100, 18, 26]]:
				puffs += "M%.1f %.1f a%.1f %.1f 0 1 1 %.1f 0 a%.1f %.1f 0 1 1 %.1f 0 " % [p[0] - p[2], p[1], p[2], p[2], p[2] * 2, p[2], p[2], -p[2] * 2]
			puffs += "M-87 0 L103 0 a23 23 0 0 1 0 46 L-87 46 a23 23 0 0 1 0 -46 Z"
			out += "<g transform='translate(%.1f %.1f) scale(%.2f)'><path d='%s' fill='url(#g)'/></g>" % [c[0] + shift, c[1] + 40, c[2], puffs]
	return out


static func _bushes() -> String:
	var out := "<defs><linearGradient id='g' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='#8fe04e'/><stop offset='1' stop-color='#1f8f3a'/></linearGradient><radialGradient id='l' cx='0.35' cy='0.15' r='0.55'><stop offset='0' stop-color='#fff' stop-opacity='0.5'/><stop offset='1' stop-color='#fff' stop-opacity='0'/></radialGradient></defs>"
	for b in [[0, 130, 96], [96, 110, 70], [330, 120, 82], [415, 150, 118], [505, 110, 74], [905, 130, 92], [990, 110, 66], [1190, 120, 76]]:
		for shift in [-TILE, 0.0, TILE]:
			var d := _dome(b[0] + shift, 170, b[1], b[2])
			out += "<path d='%s' fill='url(#g)' stroke='#126a35' stroke-opacity='0.55' stroke-width='4'/><path d='%s' fill='url(#l)'/>" % [d, d]
	return out


## A piece of ground: grass with a round lower edge over earth with stones.
static func _ground(world: Array = WORLDS[0]) -> String:
	var w := GROUND
	var g: Array = world[5]
	var e: Array = world[6]
	var out := "<defs><linearGradient id='e' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='%s'/><stop offset='1' stop-color='%s'/></linearGradient><linearGradient id='g' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='%s'/><stop offset='0.45' stop-color='%s'/><stop offset='1' stop-color='%s'/></linearGradient><linearGradient id='t' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='%s'/><stop offset='1' stop-color='%s'/></linearGradient></defs>" % [e[0], e[1], g[0], g[1], g[2], MenuDraw.shade(Color(e[0]), 0.3).to_html(false).insert(0, "#"), MenuDraw.shade(Color(e[0]), 0.06).to_html(false).insert(0, "#")]
	out += "<rect width='%d' height='%d' fill='url(#e)'/>" % [w, GROUND_H]
	for s in [[38, 74, 26, 17], [104, 62, 17, 11], [160, 88, 30, 19], [232, 66, 22, 14], [292, 92, 27, 18], [84, 116, 24, 15], [214, 128, 26, 16], [340, 60, 16, 10], [140, 142, 18, 11], [12, 128, 20, 12], [306, 140, 18, 11]]:
		for shift in [-w, 0.0, w]:
			out += "<ellipse cx='%.1f' cy='%.1f' rx='%d' ry='%d' fill='#000' fill-opacity='0.28'/><ellipse cx='%.1f' cy='%.1f' rx='%d' ry='%d' fill='url(#t)' fill-opacity='0.8'/>" % [s[0] + shift, s[1] + 3, s[2], s[3], s[0] + shift, s[1], s[2] - 1, s[3] - 1]
	var edge := "M-10 -5 L%d -5 L%d 26 " % [w + 10, w + 10]
	var n := 10
	for i in range(n, -1, -1):
		var x := w * i / n
		edge += "Q%.1f %.1f %.1f 26 " % [x, 44 if i % 2 == 0 else 37, x - w / n / 2.0]
		edge += "Q%.1f 21 %.1f 26 " % [x - w / n / 2.0, x - w / n / 2.0]
	out += "<path d='%s Z' fill='#000' fill-opacity='0.25' transform='translate(0 6)'/><path d='%s Z' fill='%s'/><path d='%s Z' fill='url(#g)' transform='translate(0 -4)'/>" % [edge, edge, MenuDraw.shade(Color(g[2]), -0.35).to_html(false).insert(0, "#"), edge]
	return out + "<rect width='%d' height='4' fill='#fff' fill-opacity='0.55'/>" % w


# --- Drawing ------------------------------------------------------------------------------------

static func _repeat(d: MenuDraw, t: Texture2D, r: Rect2, step: float, shift: float, mod: Color, clip := Rect2()) -> void:
	var x := r.position.x - fposmod(shift, step)
	while x < r.end.x:
		_put(d, t, Rect2(x, r.position.y, step, r.size.y), clip if clip.has_area() else r, mod)
		x += step


## Draws the part of a picture that is inside `clip`.
static func _put(d: MenuDraw, t: Texture2D, r: Rect2, clip: Rect2, mod: Color) -> void:
	var q := r.intersection(clip)
	if not q.has_area():
		return
	var f := t.get_size() / r.size
	var p := d.px(q)
	if q.size.y == r.size.y:
		p.position.y = roundf(p.position.y)
	d.ci.draw_texture_rect_region(t, p, Rect2((q.position - r.position) * f, q.size * f), d.c(mod), false, true)


## Hills out of focus over a whole area: the middle band, and beside a running game.
## `what`: "low" the sky, "live" what drifts, "top" the rest, "" everything.
static func _scene(d: MenuDraw, r: Rect2, now: float, dark: float, what := "") -> void:
	var tone := Color(dark * 0.86, dark * 0.98, dark * 1.1)
	var f := r.size.y / 420.0
	if what in ["", "low"]:
		d.ramp(r, [[0.0, Color8(96, 190, 246) * tone], [0.6, Color8(176, 232, 255) * tone], [1.0, Color8(150, 226, 190) * tone]])
	for name in {"": ["clouds", "far", "hills", "near"], "live": ["clouds", "far"], "top": ["hills", "near"]}.get(what, []):
		var h: float = (LAYERS[name][0] + 60.0) * f
		var top := r.end.y - h + 30.0 * f if name != "clouds" else r.position.y - 60.0 * f
		_repeat(d, _blurred(name), Rect2(r.position.x, top, r.size.x, h), TILE * f, now * LAYERS[name][1], tone if name != "clouds" else Color(tone, 0.5), r)


## A small window into one of the 8 worlds, in focus.
static func view(d: MenuDraw, r: Rect2, world: int, now := 0.0) -> void:
	world = clampi(world, 0, 7)
	if d.ci == null:
		d.jobs["v|%d|%d" % [world, r.size.y]] = [world, r.size.y]
		return
	var w: Array = WORLDS[world]
	d.ramp(r, [[0.0, Color(w[0])], [1.0, Color(w[1])]])
	var f := r.size.y / 420.0
	var t := view_pics(world, r.size.y)
	for i in 3:
		var name: String = ["clouds", "far", "hills"][i]
		var h: float = LAYERS[name][0] * f * 1.15
		var top := r.end.y - 60.0 * f - h if name != "clouds" else r.position.y + 10.0
		_repeat(d, t[i], Rect2(r.position.x, top, r.size.x, h), TILE * f * 1.15, now * (LAYERS[name][1] + 2.0) + 40.0, Color.WHITE, r)
	_repeat(d, t[3], Rect2(r.position.x, r.end.y - 62.0 * f, r.size.x, GROUND_H * f * 1.1), GROUND * f * 1.1, 0.0, Color.WHITE, r)


## Clouds, far hills, hills and ground of a world for a view of this height.
static func view_pics(world: int, high: float) -> Array:
	var key := "view%d@%d" % [world, high]
	if not _pics.has(key):
		var w: Array = WORLDS[world]
		var f := high / 420.0
		var out := ["clouds", "far", "hills"].map(func(name): return _make(Vector2(TILE, LAYERS[name][0]), _body(name, w), _k * f * 1.15))
		out.append(_make(Vector2(GROUND, GROUND_H), _ground(w), _k * f * 1.1))
		if OS.get_thread_caller_id() != OS.get_main_thread_id():
			(func(): _pics[key] = out).call_deferred()
			return out
		_pics[key] = out
	return _pics[key]


## Colours of the 8 worlds: sky above and below, far hills, near hills, marks on them, grass, earth.
const WORLDS := [
	["#3f9ff0", "#d4f3ff", ["#b9ecd2", "#7fcfc4"], ["#c0f06a", "#3fb24a"], "#f4ffb0", ["#b4f25c", "#62cf3a", "#2f9c2c"], ["#a8682f", "#74421c"]],
	["#48b4f0", "#ffeec4", ["#f7dca0", "#e8b878"], ["#ffd978", "#e79a3c"], "#fff2c0", ["#ffe9a0", "#f5c65a", "#d9953a"], ["#d08f48", "#9a5f28"]],
	["#2aa8ec", "#c8fbff", ["#a6eadd", "#62c8d8"], ["#a4f0a0", "#2fae86"], "#e6ffd8", ["#fff2c0", "#f6d98c", "#dcae5c"], ["#d8a866", "#a87440"]],
	["#4f7fc0", "#d6e6c8", ["#8fc0a4", "#5a9484"], ["#7fce5a", "#23703f"], "#d8f0a0", ["#a0da58", "#4fa53a", "#226b2c"], ["#7c5432", "#4c3018"]],
	["#6fb4ee", "#f2fbff", ["#dcecfb", "#a6c8ea"], ["#ffffff", "#a8cdf2"], "#d2e6fb", ["#ffffff", "#e4f2ff", "#a9cdf0"], ["#8aa8cc", "#56759c"]],
	["#4a94dc", "#ffe6c8", ["#d8c8b4", "#ac9a94"], ["#d8b488", "#8c6246"], "#f2dcb8", ["#bfe068", "#74b43c", "#40822c"], ["#9c7048", "#684628"]],
	["#2f86ea", "#ffffff", ["#e2f2ff", "#b0d6f8"], ["#ffffff", "#bfe0fa"], "#e4f4ff", ["#ffffff", "#eaf6ff", "#bcdcf6"], ["#cfe6f8", "#9cc4e8"]],
	["#2a1830", "#c8442c", ["#6a3040", "#4a2032"], ["#5c4452", "#2c1c28"], "#8a5a58", ["#8a7480", "#5c4a56", "#362a34"], ["#4c3038", "#28161c"]]]


static func _lines(d: MenuDraw, r: Rect2) -> void:
	var y := r.position.y
	while y < r.end.y:
		d.rect(Rect2(r.position.x, y, r.size.x, 1.2), Color(0, 0, 0, 0.1))
		y += 4.0


## Beside the running game.
static func draw_side(d: MenuDraw, v: Vector2, now := 0.0) -> void:
	if d.ci:
		_scene(d, Rect2(Vector2.ZERO, v), now, 0.5)


## Golden separator with a shadow below it.
static func _bar(d: MenuDraw, y: float, w: float) -> void:
	d.ramp(Rect2(0, y + 21, w, 16), [[0.0, Color(0, 0, 0, 0.42)], [1.0, Color(0, 0, 0, 0)]])
	d.ramp(Rect2(0, y, w, 21), [[0.0, Color8(122, 86, 10)], [0.1, Color8(122, 86, 10)], [0.1, Color8(255, 240, 140)], [0.3, Color8(255, 214, 60)],
		[0.62, Color8(240, 178, 26)], [0.9, Color8(206, 140, 10)], [0.9, Color8(110, 74, 6)], [1.0, Color8(110, 74, 6)]])


## The background of the menu in three layers. Only "live" has to be drawn again every frame.
static func draw(d: MenuDraw, v: Vector2, now: float, what: String) -> void:
	if d.ci == null:
		return
	var y0 := (v.y - MenuDraw.H) / 2.0
	var mid := Rect2(0, y0 + MenuDraw.MID0, v.x, MenuDraw.MID1 - MenuDraw.MID0)
	_scene(d, mid, now, 0.62, what)
	match what:
		"low":
			d.grad(Rect2(0, 0, v.x, y0 + MenuDraw.TOP + 1), Color8(98, 196, 246), Color8(188, 240, 252))
		"live":
			_repeat(d, _blurred("clouds"), Rect2(0, y0 - 100, v.x, 322), TILE, now * 7.0 + 300.0, Color(1, 1, 1, 0.55), Rect2(0, 0, v.x, y0 + MenuDraw.TOP + 1))
		"top":
			_lines(d, mid)
			d.ramp(Rect2(0, mid.end.y - 90, v.x, 90), [[0.0, Color(0, 0.03, 0.1, 0)], [1.0, Color(0, 0.03, 0.1, 0.3)]])
			ground(d, y0 + MenuDraw.MID1 + 21, v)
			_bar(d, y0 + MenuDraw.TOP, v.x)
			_bar(d, y0 + MenuDraw.MID1, v.x)


static func ground(d: MenuDraw, y: float, v: Vector2) -> void:
	var t := _pic("ground", Vector2(GROUND, GROUND_H), _ground, _k)
	_repeat(d, t, Rect2(0, y, v.x, GROUND_H), GROUND, 0.0, Color.WHITE)
	if v.y > y + GROUND_H:
		d.rect(Rect2(0, y + GROUND_H - 1, v.x, v.y - y - GROUND_H + 1), Color8(116, 66, 28))


## The title: the same hills in focus, in the same three layers.
static func draw_title(d: MenuDraw, v: Vector2, now: float, what: String) -> void:
	if d.ci == null:
		return
	var y0 := (v.y - MenuDraw.H) / 2.0
	var base := y0 + 612.0
	if what == "low":
		d.ramp(Rect2(0, 0, v.x, base + 4), [[0.0, Color8(46, 146, 238)], [0.55, Color8(126, 208, 252)], [1.0, Color8(222, 248, 255)]])
	var middle := (v.x - TILE) / 2.0
	for name in {"live": ["clouds", "far"], "top": ["hills", "near"]}.get(what, []):
		var h: float = LAYERS[name][0]
		var t := _pic(name, Vector2(TILE, h), _body.bind(name), _k)
		_repeat(d, t, Rect2(0, base - h if name != "clouds" else y0 + 30.0, v.x, h), TILE, now * LAYERS[name][1] * 1.6 - middle, Color.WHITE)
	if what == "top":
		ground(d, base, v)
