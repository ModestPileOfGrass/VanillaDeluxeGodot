class_name MenuPads
## Large drawings of controllers and a keyboard for the controls page, made from shapes. Everything that can be pressed is
## an element: {codes, type, at, size, side, row}. It lights up while it is pressed, sticks show where they are and how
## large their dead zone is, triggers fill up.

const SIZE := Vector2(760, 330)          # the drawing in units, with the words on both sides
const LEFT := 168.0                      # width of the words on each side
const BODY := {CoreNames.XBOX: ["#4a5068", "#23273a"], CoreNames.PLAYSTATION: ["#f4f6fc", "#b9c2d8"], CoreNames.SWITCH: ["#565b66", "#2a2d36"],
	CoreNames.ADAPTER: ["#8f7fe6", "#5546ae"], CoreNames.GC_PAD: ["#8f7fe6", "#5546ae"], CoreNames.GENERIC: ["#5b7fa8", "#30496e"]}
const GREY := Color8(196, 204, 222)
const INK := Color8(40, 46, 74)
const KEY_ROWS := [
	[[KEY_ESCAPE, 1.2], [KEY_1, 1], [KEY_2, 1], [KEY_3, 1], [KEY_4, 1], [KEY_5, 1], [KEY_6, 1], [KEY_7, 1], [KEY_8, 1], [KEY_9, 1], [KEY_0, 1], [KEY_BACKSPACE, 1.8]],
	[[KEY_TAB, 1.5], [KEY_Q, 1], [KEY_W, 1], [KEY_E, 1], [KEY_R, 1], [KEY_T, 1], [KEY_Y, 1], [KEY_U, 1], [KEY_I, 1], [KEY_O, 1], [KEY_P, 1], [KEY_BRACKETLEFT, 1.5]],
	[[KEY_CAPSLOCK, 1.75], [KEY_A, 1], [KEY_S, 1], [KEY_D, 1], [KEY_F, 1], [KEY_G, 1], [KEY_H, 1], [KEY_J, 1], [KEY_K, 1], [KEY_L, 1], [KEY_ENTER, 2.25]],
	[[KEY_SHIFT, 2.0], [KEY_Z, 1], [KEY_X, 1], [KEY_C, 1], [KEY_V, 1], [KEY_B, 1], [KEY_N, 1], [KEY_M, 1], [KEY_COMMA, 1], [KEY_PERIOD, 1], [KEY_UP, 1], [KEY_SLASH, 1]],
	[[KEY_CTRL, 1.4], [KEY_ALT, 1.4], [KEY_SPACE, 6.2], [KEY_LEFT, 1], [KEY_DOWN, 1], [KEY_RIGHT, 1], [KEY_END, 1]]]
const KEY_WORDS := {KEY_ESCAPE: "Esc", KEY_BACKSPACE: "Back", KEY_TAB: "Tab", KEY_CAPSLOCK: "Caps", KEY_ENTER: "Enter", KEY_SHIFT: "Shift", KEY_CTRL: "Ctrl", KEY_ALT: "Alt",
	KEY_SPACE: "Space", KEY_END: "End", KEY_BRACKETLEFT: "[", KEY_COMMA: ",", KEY_PERIOD: ".", KEY_SLASH: "/"}

static var _cache := {}
static var _small := false         # a drawing too small for words on the buttons
static var _bodies := {}


static func _e(codes: Array, type: String, x: float, y: float, w: float, h: float, side: int, row: float, col := GREY, word := "") -> Dictionary:
	return {"codes": codes, "type": type, "at": Vector2(x, y), "size": Vector2(w, h), "side": side, "row": row, "col": col, "word": word}


## Elements of a kind of device. side: 0 words on the left, 1 on the right, -1 none.
static func elements(kind: String) -> Array:
	if _cache.has(kind):
		return _cache[kind]
	var out := []
	var red := Color8(232, 74, 66)
	var green := Color8(82, 196, 82)
	var blue := Color8(70, 140, 238)
	var yellow := Color8(250, 200, 40)
	match kind:
		CoreNames.KEYBOARD:
			var unit := 57.0
			for y in KEY_ROWS.size():
				var x := 8.0
				for k in KEY_ROWS[y]:
					var w: float = k[1] * unit - 5.0
					out.append(_e(["k%d" % k[0]], "key", x + w / 2.0, 36.0 + y * 64.0, w, 58, -1, 0, GREY, KEY_WORDS.get(k[0], "")))
					x += w + 5.0
		CoreNames.ADAPTER, CoreNames.GC_PAD:
			var own := kind == CoreNames.ADAPTER
			var pad := ["b7", "b6", "b4", "b5"] if own else ["b11", "b12", "b13", "b14"]
			var x_y := ["b2", "b1"] if own else ["b1", "b2"]
			out = [_e(["a4+"], "trigger", 236, 30, 86, 30, 0, 0, GREY, "L"), _e(["a5+"], "trigger", 524, 30, 86, 30, 1, 0, GREY, "R"),
				_e(["b9" if own else "b10"], "box", 512, 62, 78, 15, 1, 1, Color8(120, 104, 214), "Z"),
				_e(["a1-", "a1+", "a0-", "a0+"], "stick", 250, 124, 68, 68, 0, 2.2), _e(pad, "dpad", 314, 214, 64, 64, 0, 5),
				_e(["a3-", "a3+", "a2-", "a2+"], "stick", 446, 214, 54, 54, 1, 7.3, yellow),
				_e(["b8" if own else "b6"], "round", 380, 128, 20, 20, 0, 1.0, GREY, ""),
				_e(["b0"], "round", 510, 130, 50, 50, 1, 4.8, green, "A"), _e([x_y[1]], "round", 468, 160, 28, 28, 1, 6, red, "B"),
				_e([x_y[0]], "round", 552, 118, 30, 30, 1, 3.6, GREY, "X"), _e(["b3"], "round", 500, 88, 30, 30, 1, 2.4, GREY, "Y")]
		_:
			var ps := kind == CoreNames.PLAYSTATION
			var sw := kind == CoreNames.SWITCH
			var stick := Vector2(322, 200) if ps else Vector2(262, 128)
			var cross := Vector2(256, 130) if ps else Vector2(322, 200)
			var words := ["cross", "circle", "square", "triangle"] if ps else (["B", "A", "Y", "X"] if sw else (["A", "B", "X", "Y"] if kind == CoreNames.XBOX else ["1", "2", "3", "4"]))
			var cols := [green, red, blue, yellow] if kind == CoreNames.XBOX else [GREY, GREY, GREY, GREY]
			var tops := ["L2", "R2", "L1", "R1"] if ps else (["ZL", "ZR", "L", "R"] if sw else ["LT", "RT", "LB", "RB"])
			out = [_e(["a4+"], "trigger", 236, 26, 76, 28, 0, 0, GREY, tops[0]), _e(["a5+"], "trigger", 524, 26, 76, 28, 1, 0, GREY, tops[1]),
				_e(["b9"], "box", 240, 60, 84, 18, 0, 1.15, GREY, tops[2]), _e(["b10"], "box", 520, 60, 84, 18, 1, 1.15, GREY, tops[3]),
				_e(["b4"], "round", 334, 92, 20, 20, 0, 2.4, GREY, ""), _e(["b6"], "round", 426, 92, 20, 20, 1, 2.3, GREY, ""),
				_e(["a1-", "a1+", "a0-", "a0+"], "stick", stick.x, stick.y, 62, 62, 0, 5.0 if ps else 3.6), _e(["b7"], "click", stick.x, stick.y, 26, 26, 0, 6.2 if ps else 4.7),
				_e(["b11", "b12", "b13", "b14"], "dpad", cross.x, cross.y, 62, 62, 0, 3.7 if ps else 6.0),
				_e(["a3-", "a3+", "a2-", "a2+"], "stick", 438, 200, 62, 62, 1, 7.6), _e(["b8"], "click", 438, 200, 26, 26, 1, 8.7),
				_e(["b3"], "round", 510, 100, 31, 31, 1, 3.4, cols[3], words[3]), _e(["b1"], "round", 541, 131, 31, 31, 1, 4.45, cols[1], words[1]),
				_e(["b0"], "round", 510, 162, 31, 31, 1, 5.5, cols[0], words[0]), _e(["b2"], "round", 479, 131, 31, 31, 1, 6.55, cols[2], words[2])]
	_cache[kind] = out
	return out


static func _body_svg(kind: String) -> String:
	var c: Array = BODY.get(kind, BODY[CoreNames.GENERIC])
	var path := "M250 58 C292 40 330 48 346 60 L414 60 C430 48 468 40 510 58 C556 82 590 196 594 258 C596 306 560 322 530 300 C502 278 482 248 452 238 L308 238 C278 248 258 278 230 300 C200 322 164 306 166 258 C170 196 204 82 250 58 Z"
	var more := ""
	match kind:
		CoreNames.PLAYSTATION:
			more = "<path d='M318 70 L442 70 L432 140 L328 140 Z' fill='#e4e8f4' stroke='#8f9ab8' stroke-width='2.5' stroke-linejoin='round'/><path d='M292 168 C330 150 430 150 468 168 L470 238 L290 238 Z' fill='#20232f'/>"
		CoreNames.ADAPTER, CoreNames.GC_PAD:
			path = "M232 66 C290 40 330 64 346 74 L414 74 C430 64 470 40 528 66 C586 96 588 206 580 268 C574 316 536 318 520 284 C512 264 500 244 484 236 C470 262 424 268 408 236 L352 236 C336 268 290 262 276 236 C260 244 248 264 240 284 C224 318 186 316 180 268 C172 206 174 96 232 66 Z"
			more = "<ellipse cx='250' cy='124' rx='46' ry='46' fill='#000' fill-opacity='0.16'/><ellipse cx='512' cy='126' rx='72' ry='60' fill='#000' fill-opacity='0.13'/>"
		CoreNames.XBOX:
			more = "<circle cx='380' cy='70' r='12' fill='#e8edf8' fill-opacity='0.9'/>"
	return "<svg xmlns='http://www.w3.org/2000/svg' width='760' height='330' viewBox='0 0 760 330'><defs><linearGradient id='a' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='%s'/><stop offset='1' stop-color='%s'/></linearGradient><linearGradient id='b' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='#fff' stop-opacity='0.5'/><stop offset='0.4' stop-color='#fff' stop-opacity='0'/></linearGradient></defs>" % c \
		+ "<path d='%s' fill='#000' fill-opacity='0.28' transform='translate(0 7)' stroke='#000' stroke-opacity='0.12' stroke-width='12'/><path d='%s' fill='url(#a)' stroke='#14172a' stroke-width='5' stroke-linejoin='round'/><path d='%s' fill='none' stroke='url(#b)' stroke-width='5' transform='translate(9.5 5) scale(0.975)'/>" % [path, path, path] + more + "</svg>"


static func _body(kind: String, k: float) -> Texture2D:
	var key := "%s@%.3f" % [kind, k]
	if not _bodies.has(key):
		if _bodies.size() > 12:
			_bodies.clear()
		var img := Image.new()
		if img.load_svg_from_string(_body_svg(kind), k) != OK:
			img = Image.create_empty(4, 4, false, Image.FORMAT_RGBA8)
		img.convert(Image.FORMAT_RGBA8)
		_bodies[key] = ImageTexture.create_from_image(img)
	return _bodies[key]


## What the drawing depends on: draw it again only when this changes.
static func state(dev: CoreDevice) -> Array:
	var out := [dev.id, dev.profile.deadzone]
	for e in elements(dev.kind):
		match e.type:
			"stick": out.append(_stick(dev, e).snappedf(0.02))
			"trigger": out.append(snappedf(dev.value(e.codes[0]), 0.04))
			_:
				for c in e.codes:
					out.append(dev.pressed(c))
	return out


static func _stick(dev: CoreDevice, e: Dictionary) -> Vector2:
	var n := int((e.codes[2] as String).substr(1))
	return Vector2(dev.axis(n), dev.axis(n + 1)).limit_length(1.0)


## `size`: how large, 1 = SIZE. `chosen`: codes with a yellow ring. `words`: codes -> what is written beside them.
static func draw(d: MenuDraw, at: Vector2, size: float, dev: CoreDevice, chosen: Array = [], words := Callable()) -> void:
	var keep := d.origin
	var kk := d.k
	d.origin += (d.off + at) * kk
	var off := d.off
	d.off = Vector2.ZERO
	d.k = kk * size
	_small = size < 0.6
	if dev.kind != CoreNames.KEYBOARD and d.ci:
		d.image(_body(dev.kind, d.k), Rect2(Vector2.ZERO, SIZE))
	for e in elements(dev.kind):
		if words.is_valid() and e.side >= 0:
			_word(d, e, words.call(e), e.codes.any(func(c: String) -> bool: return c in chosen))
	for e in elements(dev.kind):
		_element(d, e, dev, e.codes.any(func(c: String) -> bool: return c in chosen), words)
	d.k = kk
	d.origin = keep
	d.off = off


static func _word(d: MenuDraw, e: Dictionary, s: String, on: bool) -> void:
	if s == "":
		return
	var y: float = 24.0 + e.row * 33.0
	var x: float = LEFT if e.side == 0 else SIZE.x - LEFT
	var dir := 1.0 if e.side == 0 else -1.0
	var end: Vector2 = e.at - Vector2(dir * e.size.x * 0.5, 0)
	var bend := Vector2(x + dir * 14.0, y)
	var col := MenuDraw.YELLOW if on else Color(1, 1, 1, 0.42)
	_line(d, Vector2(x + dir * 2.0, y), bend, 2.0, col)
	_line(d, bend, end, 2.0, col)
	d.text(s, Vector2(x - dir * 6.0, y), 0.37, MenuDraw.GOLD if on else MenuDraw.WHITE2, 2 if e.side == 0 else 0, 1, LEFT - 8.0)


static func _line(d: MenuDraw, a: Vector2, b: Vector2, w: float, col: Color) -> void:
	if a.distance_to(b) < 0.5:
		return
	var n := (b - a).normalized().orthogonal() * w / 2.0
	d.poly([a + n, b + n, b - n, a - n], col)


static func _element(d: MenuDraw, e: Dictionary, dev: CoreDevice, on: bool, words: Callable) -> void:
	var at: Vector2 = e.at
	var s: Vector2 = e.size
	var held: bool = e.codes.any(func(c: String) -> bool: return dev.pressed(c))
	var lit := Color8(120, 255, 90)
	match e.type:
		"round", "click":
			var r := s.x / 2.0
			if e.type == "click":
				if held or on:
					d.circle(at, r + 2, lit if held else MenuDraw.YELLOW)
				return
			if on:
				d.circle(at, r + 7, MenuDraw.YELLOW)
			if held:
				d.soft(Rect2(at - Vector2(r, r), s), r, 26, Color(lit, 0.9))
			d.circle(at + Vector2(0, 2), r + 2.5, Color8(18, 20, 36))
			var c: Color = lit if held else e.col
			var push := Vector2(0, 1.5) if held else Vector2.ZERO
			d.fill(Rect2(at - Vector2(r, r) + push, s), r, [[0.0, MenuDraw.shade(c, 0.35)], [0.5, c], [1.0, MenuDraw.shade(c, -0.3)]])
			_mark(d, e, at + push, r)
		"box", "trigger":
			var q := Rect2(at - s / 2.0, s)
			var rad := minf(s.y * 0.45, 13.0)
			if on:
				d.rrect(q.grow(6), rad + 6, MenuDraw.YELLOW)
			if held:
				d.soft(q, rad, 24, Color(lit, 0.8))
			d.rrect(q.grow(2.5), rad + 2.5, Color8(18, 20, 36))
			var c: Color = lit if held and e.type == "box" else e.col
			d.fill(q, rad, [[0.0, MenuDraw.shade(c, 0.3)], [1.0, MenuDraw.shade(c, -0.25)]])
			if e.type == "trigger":
				var v := dev.value(e.codes[0])
				if v > 0.02:
					d.fill(Rect2(q.position, Vector2(maxf(rad * 2.0, s.x * v), s.y)), rad, [[0.0, MenuDraw.shade(lit, 0.3)], [1.0, MenuDraw.shade(lit, -0.2)]])
				var edge := q.position.x + s.x * CoreDevice.TRIGGER_ON      # from here on it counts
				d.rect(Rect2(edge, q.end.y - 8, 2.5, 7), Color(0.75, 0.1, 0.1, 0.9))
			if not _small:
				d.text(e.word, at, 0.27 if s.y > 20 else 0.23, [INK, INK], 1, 1, s.x - 8, Color(0, 0, 0, 0), 0.0)
		"dpad":
			var w := s.x * 0.34
			if on:
				d.circle(at, s.x * 0.62, MenuDraw.YELLOW)
			for q in [Rect2(at.x - s.x / 2.0, at.y - w / 2.0, s.x, w), Rect2(at.x - w / 2.0, at.y - s.y / 2.0, w, s.y)]:
				d.rrect((q as Rect2).grow(3), 7, Color8(18, 20, 36))
			for q in [Rect2(at.x - s.x / 2.0, at.y - w / 2.0, s.x, w), Rect2(at.x - w / 2.0, at.y - s.y / 2.0, w, s.y)]:
				d.fill(q, 5, [[0.0, Color8(214, 222, 240)], [1.0, Color8(150, 160, 186)]])
			var dirs := [Vector2.UP, Vector2.DOWN, Vector2.LEFT, Vector2.RIGHT]
			for i in 4:
				var p: Vector2 = at + dirs[i] * s.x * 0.33
				if dev.pressed(e.codes[i]):
					d.soft(Rect2(p - Vector2(w, w) / 2.0, Vector2(w, w)), 5, 18, Color(lit, 0.9))
					d.rrect(Rect2(p - Vector2(w, w) / 2.0, Vector2(w, w)), 5, lit)
				d.triangle(p, 6, dirs[i], INK)
		"stick":
			var r := s.x / 2.0
			if on:
				d.circle(at, r + 9, MenuDraw.YELLOW)
			d.circle(at, r + 4, Color8(18, 20, 36))
			d.circle(at, r + 1, Color8(58, 64, 88))
			var v := _stick(dev, e)
			var p := at + v * r * 0.62
			var c: Color = lit if held else e.col
			d.soft(Rect2(p - Vector2(r, r) * 0.6 + Vector2(0, 3), s * 0.6), r * 0.6, 12, Color(0, 0, 0, 0.5))
			d.fill(Rect2(p - Vector2(r, r) * 0.6, s * 0.6), r * 0.6, [[0.0, MenuDraw.shade(c, 0.25)], [1.0, MenuDraw.shade(c, -0.35)]])
			d.fill(Rect2(p - Vector2(r, r) * 0.4, s * 0.4), r * 0.4, [[0.0, MenuDraw.shade(c, -0.18)], [1.0, MenuDraw.shade(c, 0.12)]])
			var zone := r * dev.profile.deadzone              # the dead zone, always on top
			d.circle(at, zone, Color8(255, 70, 60, 46))
			d.line(Rect2(at - Vector2(zone, zone), Vector2(zone, zone) * 2.0), zone, 2.0, Color8(255, 84, 70), Color8(255, 84, 70))
			if v.length() > 0.02:
				d.circle(at + v * r, 6.0, MenuDraw.LINE)
				d.circle(at + v * r, 4.5, MenuDraw.YELLOW if v.length() >= dev.profile.deadzone else Color.WHITE)
		"key":
			var q := Rect2(at - s / 2.0, s)
			var used: String = words.call(e) if words.is_valid() else ""
			if on:
				d.rrect(q.grow(4), 13, MenuDraw.YELLOW)
			if held:
				d.soft(q, 10, 20, Color(lit, 0.9))
			var c := lit if held else (Color8(255, 226, 120) if used != "" else Color8(214, 222, 240))
			d.rrect(q, 10, Color8(18, 20, 36))
			d.fill(Rect2(q.position + Vector2(1.5, 1.5), Vector2(s.x - 3, s.y - 7)), 8.5, [[0.0, Color.WHITE if used == "" and not held else MenuDraw.shade(c, 0.35)], [1.0, c]])
			var name: String = e.word if e.word != "" else CoreNames.code_name(CoreNames.KEYBOARD, e.codes[0])
			if e.codes[0] in ["k%d" % KEY_UP, "k%d" % KEY_DOWN, "k%d" % KEY_LEFT, "k%d" % KEY_RIGHT]:
				d.triangle(at + Vector2(0, -12 if used != "" else -3), 8, {KEY_UP: Vector2.UP, KEY_DOWN: Vector2.DOWN, KEY_LEFT: Vector2.LEFT, KEY_RIGHT: Vector2.RIGHT}[int(e.codes[0].substr(1))], INK)
			elif not _small:
				d.text(name, at + Vector2(0, -13 if used != "" else -3), 0.3, [INK, INK], 1, 1, s.x - 8, Color(0, 0, 0, 0), 0.0)
			if used != "":
				d.text(used, at + Vector2(0, 11), 0.24, [Color8(150, 40, 20), Color8(150, 40, 20)], 1, 1, s.x - 5, Color(0, 0, 0, 0), 0.0)


static func _mark(d: MenuDraw, e: Dictionary, at: Vector2, r: float) -> void:
	if e.word in ["cross", "circle", "square", "triangle"]:
		d.icon("key_" + e.word, at, r * 1.35)
	elif e.word != "" and not _small:
		d.text(e.word, at, r / 38.0, [INK, INK] if e.col == GREY else MenuDraw.WHITE2, 1, 1, 0.0, Color(0, 0, 0, 0) if e.col == GREY else MenuDraw.LINE, 0.0)


## The element under a point of the drawing, {} when there is none.
static func element_at(kind: String, p: Vector2) -> Dictionary:
	var list := elements(kind)
	for i in range(list.size() - 1, -1, -1):
		var e: Dictionary = list[i]
		if e.type != "click" and Rect2(e.at - e.size / 2.0, e.size).grow(5).has_point(p):
			return e
	return {}
