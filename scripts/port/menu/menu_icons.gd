class_name MenuIcons
## Pictures of the menu and the HUD, drawn from shapes at exactly the size they are shown at. They stand in for the ones of
## the player's Wii files, under the same names, and add the few the Wii files do not have. Everything here was drawn for
## this project.

const EDGE := "#1d1b33"
const HAND := "M25 14 C25 5 39 5 39 14 L39 42 C41 37 51 37 52 43 C54 39 63 40 64 46 C67 43 77 45 77 53 L77 68 C77 82 69 92 54 92 L46 92 C37 92 32 88 27 81 L10 58 C5 50 15 43 21 50 L25 54 Z"

## name: [width, height, body]
static var _shapes := {}


static func has(name: String) -> bool:
	_make()
	return _shapes.has(name)


## Width divided by height.
static func shape(name: String) -> float:
	_make()
	var s: Array = _shapes.get(name, [1.0, 1.0])
	return float(s[0]) / s[1]


static func image(name: String, height: int) -> Image:
	_make()
	if not _shapes.has(name):
		return null
	var s: Array = _shapes[name]
	var svg := "<svg xmlns='http://www.w3.org/2000/svg' width='%s' height='%s' viewBox='0 0 %s %s'>%s</svg>" % [s[0], s[1], s[0], s[1], s[2]]
	var img := Image.new()
	if img.load_svg_from_string(svg, float(height) / s[1]) != OK:
		return null
	img.convert(Image.FORMAT_RGBA8)
	img.fix_alpha_edges()
	return img


# --- Helpers ------------------------------------------------------------------------------------

## Colour ramp from top to bottom, or with `dir` "x1 y1 x2 y2".
static func _ramp(id: String, stops: Array, dir := "0 0 0 1") -> String:
	var v := dir.split(" ")
	var out := "<linearGradient id='%s' x1='%s' y1='%s' x2='%s' y2='%s'%s>" % [id, v[0], v[1], v[2], v[3], " gradientUnits='userSpaceOnUse'" if float(v[3]) > 1.0 else ""]
	for s in stops:
		out += "<stop offset='%s' stop-color='%s' stop-opacity='%s'/>" % [s[0], s[1], s[2] if s.size() > 2 else 1]
	return out + "</linearGradient>"


static func _glow(id: String, stops: Array, cx := 0.38, cy := 0.3, r := 0.75) -> String:
	var out := "<radialGradient id='%s' cx='%s' cy='%s' r='%s'>" % [id, cx, cy, r]
	for s in stops:
		out += "<stop offset='%s' stop-color='%s' stop-opacity='%s'/>" % [s[0], s[1], s[2] if s.size() > 2 else 1]
	return out + "</radialGradient>"


static func _defs(parts: Array) -> String:
	return "<defs>" + "".join(parts) + "</defs>"


static func _star(cx: float, cy: float, far: float, near: float) -> String:
	var d := ""
	for i in 10:
		var p := Vector2(cx, cy) + Vector2.from_angle(-PI / 2 + i * PI / 5) * (far if i % 2 == 0 else near)
		d += ("M" if i == 0 else "L") + "%.2f %.2f " % [p.x, p.y]
	return d + "Z"


static func _eyes(x: float, y: float, gap: float, h: float) -> String:
	var out := ""
	for s: float in [-1.0, 1.0]:
		out += "<ellipse cx='%s' cy='%s' rx='%s' ry='%s' fill='#241c2e'/><ellipse cx='%s' cy='%s' rx='%s' ry='%s' fill='#fff'/>" % [x + s * gap, y, h * 0.36, h, x + s * gap - h * 0.02, y - h * 0.45, h * 0.15, h * 0.32]
	return out


# --- Pictures -----------------------------------------------------------------------------------

static func _make() -> void:
	if not _shapes.is_empty():
		return
	var s := {}
	s["im_marioIcon_01"] = _cap(["#ff6a5c", "#ec1c24", "#b30b1a"], "#e0151f", "M51 42 L51 27 L60 37 L69 27 L69 42")
	s["im_luijiIcon_01"] = _cap(["#7fe36a", "#28a93a", "#0f7a30"], "#1c9a37", "M54 26 L54 43 L67 43")
	s["im_coin_01"] = _coin()
	s["im_collectionCoin_01"] = _star_coin(true)
	s["im_collectionOff_00"] = _star_coin(false)
	s["im_star_02"] = [100, 100, _defs([_ramp("a", [[0, "#fff9a8"], [0.45, "#ffe01c"], [1, "#ff9d00"]])]) +
		"<path d='%s' fill='%s' stroke='%s' stroke-width='22' stroke-linejoin='round'/>" % [_star(50, 54, 38, 21), EDGE, EDGE] +
		"<path d='%s' fill='url(#a)' stroke='url(#a)' stroke-width='12' stroke-linejoin='round'/>" % _star(50, 54, 38, 21) +
		"<path d='M47 17 L38 38 L18 42' fill='none' stroke='#fff' stroke-opacity='0.75' stroke-width='5' stroke-linecap='round' stroke-linejoin='round'/>" + _eyes(50, 57, 8.5, 10)]
	s["im_kinoko_02"] = _mushroom(["#ff7a62", "#ef2b20", "#bd0f16"], "#fff", 1.0)
	s["im_mameKinoko_02"] = _mushroom(["#8fd8ff", "#2f8df0", "#1a55bf"], "#fff", 0.78)
	s["im_mega_DS"] = _mushroom(["#ffe98a", "#ffb31c", "#ea7a00"], "#e8261d", 1.0)
	s["im_fireFlower_02"] = _flower()
	s["im_shell_DS"] = _shell()
	s["im_timer_00"] = _clock()
	s["flag"] = [70, 100, _defs([_ramp("a", [[0, "#ff7468"], [1, "#d4121f"]]), _ramp("b", [[0, "#ffffff"], [1, "#b9c4da"]], "0 0 1 0")]) +
		"<path d='M16 12 L16 92' stroke='%s' stroke-width='15' stroke-linecap='round'/><path d='M17 17 L60 33 L17 53 Z' fill='%s' stroke='%s' stroke-width='11' stroke-linejoin='round'/>" % [EDGE, EDGE, EDGE] +
		"<path d='M16 12 L16 92' stroke='#eef2fb' stroke-width='6' stroke-linecap='round'/><path d='M19 20 L56 33 L19 49 Z' fill='url(#a)' stroke='url(#a)' stroke-width='3' stroke-linejoin='round'/><circle cx='16' cy='11' r='6' fill='#ffd21c' stroke='%s' stroke-width='3'/>" % EDGE]
	s["castle"] = [100, 100, _defs([_ramp("a", [[0, "#f4f7ff"], [1, "#a9b7d6"]])]) +
		"<path d='M14 90 L14 44 L14 28 L27 28 L27 37 L37 37 L37 14 L46 14 L46 22 L54 22 L54 14 L63 14 L63 37 L73 37 L73 28 L86 28 L86 90 Z' fill='url(#a)' stroke='%s' stroke-width='7' stroke-linejoin='round'/>" % EDGE +
		"<path d='M40 90 L40 70 C40 56 60 56 60 70 L60 90 Z' fill='#2b2d4e'/><path d='M24 52 L24 62 M76 52 L76 62 M50 32 L50 42' stroke='#2b2d4e' stroke-width='6' stroke-linecap='round'/>"]
	# Signs of the option pages: white with a dark edge
	s["video"] = _sign("<rect x='12' y='18' width='76' height='50' rx='9'/><path d='M50 68 L50 82 M30 84 L70 84'/>", "<rect x='22' y='28' width='56' height='30' rx='3' fill='#3aa6f2'/>")
	s["audio"] = _sign("<path d='M14 40 L28 40 L48 22 L48 78 L28 60 L14 60 Z'/><path d='M62 36 C70 44 70 56 62 64' fill='none'/><path d='M73 24 C88 38 88 62 73 76' fill='none'/>")
	s["controls"] = _sign("<path d='M30 28 L70 28 C86 28 92 48 93 64 C94 78 80 80 74 70 L68 62 L32 62 L26 70 C20 80 6 78 7 64 C8 48 14 28 30 28 Z'/>",
		"<path d='M31 38 L31 52 M24 45 L38 45' stroke='#2a9d57' stroke-width='6' stroke-linecap='round'/><circle cx='65' cy='49' r='4.6' fill='#e33b32'/><circle cx='74' cy='41' r='4.6' fill='#2a9d57'/>")
	s["game"] = _sign("<path d='%s'/>" % _star(50, 53, 38, 19))
	s["save"] = _sign("<path d='M20 16 L70 16 L84 30 L84 84 L16 84 L16 20 Z'/>", "<rect x='32' y='17' width='32' height='21' rx='2' fill='#5a6078'/><rect x='52' y='20' width='7' height='15' fill='#fff'/><rect x='28' y='52' width='44' height='29' rx='3' fill='#7b84a4'/>")
	s["hand"] = [90, 100, _defs([_ramp("a", [[0, "#ffffff"], [1, "#ccd8ef"]])]) + "<g stroke-linejoin='round' stroke-linecap='round'><path d='%s' fill='%s' stroke='%s' stroke-width='12'/><path d='%s' fill='url(#a)' stroke='#fff' stroke-width='1.5'/></g><path d='M45 48 L45 58 M58 51 L58 60 M70 56 L70 64' stroke='#8d9bc0' stroke-width='4' stroke-linecap='round'/>" % [HAND, EDGE, EDGE, HAND]]
	s["globe"] = _sign("<circle cx='50' cy='50' r='34'/>", "<path d='M50 16 C32 34 32 66 50 84 C68 66 68 34 50 16 Z M18 42 L82 42 M18 60 L82 60' fill='none' stroke='#6d5bd0' stroke-width='5'/>")
	s["key"] = _sign("<circle cx='30' cy='50' r='17'/><path d='M46 50 L86 50 L86 64 M70 50 L70 62' fill='none'/>", "<circle cx='30' cy='50' r='7' fill='#2f6fd0'/>")
	s["delete"] = _sign("<path d='M34 24 L88 24 L88 76 L34 76 L12 50 Z'/>", "<path d='M50 40 L70 60 M70 40 L50 60' stroke='#c22a30' stroke-width='8' stroke-linecap='round'/>")
	s["paste"] = _sign("<rect x='20' y='20' width='60' height='68' rx='8'/>", "<rect x='34' y='12' width='32' height='16' rx='5' fill='#6d5bd0' stroke='#1d1b33' stroke-width='4'/><path d='M33 46 L67 46 M33 60 L67 60 M33 74 L54 74' stroke='#6d5bd0' stroke-width='6' stroke-linecap='round'/>")
	s["check"] = [100, 100, "<path d='M20 52 L42 74 L82 28' fill='none' stroke='%s' stroke-width='28' stroke-linecap='round' stroke-linejoin='round'/><path d='M20 52 L42 74 L82 28' fill='none' stroke='#fff' stroke-width='14' stroke-linecap='round' stroke-linejoin='round'/>" % EDGE]
	s["keyboard"] = _sign("<rect x='8' y='26' width='84' height='50' rx='9'/>", "<path d='M22 41 L24 41 M36 41 L38 41 M50 41 L52 41 M64 41 L66 41 M78 41 L79 41 M22 52 L24 52 M36 52 L38 52 M50 52 L52 52 M64 52 L66 52 M78 52 L79 52 M34 64 L66 64' stroke='#4a5578' stroke-width='8' stroke-linecap='round'/>")
	s["block"] = [100, 100, _defs([_ramp("a", [[0, "#ffe26a"], [1, "#f29a12"]])]) + "<rect x='1' y='1' width='98' height='98' rx='13' fill='%s'/><rect x='6' y='6' width='88' height='88' rx='9' fill='#fff3ae'/><rect x='10' y='11' width='84' height='83' rx='8' fill='#b05c06'/><rect x='10' y='10' width='79' height='79' rx='7' fill='url(#a)'/>" % EDGE +
		"<circle cx='19' cy='19' r='4' fill='#a85a08'/><circle cx='80' cy='19' r='4' fill='#a85a08'/><circle cx='19' cy='80' r='4' fill='#a85a08'/><circle cx='80' cy='80' r='4' fill='#a85a08'/>" +
		"<path d='M35 38 C35 20 67 20 67 38 C67 49 52 48 52 60' stroke='#8a4300' stroke-width='12' stroke-linecap='round' fill='none'/><circle cx='52' cy='77' r='6.6' fill='#8a4300'/><path d='M33 35 C33 17 65 17 65 35 C65 46 50 45 50 57' stroke='#fff' stroke-width='12' stroke-linecap='round' fill='none'/><circle cx='50' cy='74' r='6.6' fill='#fff'/>"]
	s["brick"] = [100, 100, _defs([_ramp("a", [[0, "#e88a4a"], [1, "#b0501c"]], "0 0 0 100")]) + "<rect x='1' y='1' width='98' height='98' rx='8' fill='%s'/>" % EDGE +
		"<path d='M6 6 L94 6 L94 31 L6 31 Z M6 36 L47 36 L47 63 L6 63 Z M52 36 L94 36 L94 63 L52 63 Z M6 68 L94 68 L94 94 L6 94 Z' fill='url(#a)'/><path d='M8 9 L92 9 M8 39 L45 39 M54 39 L92 39 M8 71 L92 71' stroke='#ffd2a0' stroke-width='4' stroke-opacity='0.85'/>"]
	s["lock"] = _sign("<path d='M32 46 L32 34 C32 12 68 12 68 34 L68 46' fill='none'/><rect x='22' y='44' width='56' height='42' rx='9'/>", "<circle cx='50' cy='62' r='6' fill='#444b6b'/><path d='M50 62 L50 73' stroke='#444b6b' stroke-width='6' stroke-linecap='round'/>")
	s["key_cross"] = [24, 24, "<path d='M5.5 5.5 L18.5 18.5 M18.5 5.5 L5.5 18.5' stroke='#3f6fd8' stroke-width='3.6' stroke-linecap='round'/>"]
	s["key_circle"] = [24, 24, "<circle cx='12' cy='12' r='7.6' fill='none' stroke='#dc3a4b' stroke-width='3.4'/>"]
	s["key_square"] = [24, 24, "<rect x='5' y='5' width='14' height='14' rx='1.5' fill='none' stroke='#c956a8' stroke-width='3.4'/>"]
	s["key_triangle"] = [24, 24, "<path d='M12 4.5 L20 18.5 L4 18.5 Z' fill='none' stroke='#22a38a' stroke-width='3.4' stroke-linejoin='round'/>"]
	_shapes = s


static func _sign(body: String, more := "") -> Array:
	return [100, 100, _defs([_ramp("a", [[0, "#ffffff"], [1, "#cbd8f0"]], "0 0 0 100")]) +
		"<g stroke='%s' stroke-width='22' stroke-linejoin='round' stroke-linecap='round' fill='%s'>%s</g>" % [EDGE, EDGE, body.replace("fill='none'", "fill-opacity='0'")] +
		"<g stroke='url(#a)' stroke-width='9' stroke-linejoin='round' stroke-linecap='round' fill='url(#a)'>%s</g>" % body.replace("fill='none'", "fill-opacity='0'") + more]


## A cap from the front with a letter on it.
static func _cap(col: Array, ink: String, letter: String) -> Array:
	var dome := "M13 60 C6 24 32 7 60 7 C88 7 114 24 107 60 C94 50 78 46 60 46 C42 46 26 50 13 60 Z"
	var peak := "M12 64 C26 44 94 44 108 64 C117 78 110 91 98 88 C74 78 46 78 22 88 C10 91 3 78 12 64 Z"
	return [120, 98, _defs([_ramp("a", [[0, col[0]], [0.5, col[1]], [1, col[2]]]), _ramp("b", [[0, col[0]], [0.35, col[1]], [1, col[2]]]), _ramp("c", [[0, "#ffffff"], [1, "#dfe5f2"]])]) +
		"<path d='%s' fill='%s' stroke='%s' stroke-width='11' stroke-linejoin='round'/><path d='%s' fill='%s' stroke='%s' stroke-width='11' stroke-linejoin='round'/>" % [dome, EDGE, EDGE, peak, EDGE, EDGE] +
		"<path d='%s' fill='url(#a)'/><path d='M27 30 C34 18 46 13 58 13' stroke='#fff' stroke-opacity='0.6' stroke-width='5' stroke-linecap='round' fill='none'/>" % dome +
		"<circle cx='60' cy='35' r='19' fill='%s' fill-opacity='0.55'/><circle cx='60' cy='34.5' r='17.5' fill='url(#c)'/><path d='%s' stroke='%s' stroke-width='5.6' stroke-linecap='round' stroke-linejoin='round' fill='none'/>" % [EDGE, letter, ink] +
		"<path d='%s' fill='%s'/><path d='M15 66 C28 50 92 50 105 66 C112 77 107 85 98 83 C74 73 46 73 22 83 C13 85 8 77 15 66 Z' fill='url(#b)'/>" % [peak, EDGE] +
		"<path d='M24 64 C40 54 80 54 96 64' stroke='#fff' stroke-opacity='0.5' stroke-width='4' stroke-linecap='round' fill='none'/>"]


static func _coin() -> Array:
	return [80, 100, _defs([_ramp("a", [[0, "#fff6a0"], [0.5, "#ffcf14"], [1, "#e08a00"]]), _ramp("b", [[0, "#e59a00"], [1, "#ffe25a"]]), _ramp("c", [[0, "#ffe97a"], [1, "#ffb400"]])]) +
		"<ellipse cx='40' cy='50' rx='37' ry='47' fill='%s'/><ellipse cx='40' cy='50' rx='32' ry='42' fill='url(#a)'/><ellipse cx='40' cy='50' rx='25.5' ry='35' fill='url(#b)'/><ellipse cx='40' cy='50.5' rx='23' ry='32.5' fill='url(#c)'/>" % EDGE +
		"<rect x='32' y='28' width='16' height='45' rx='6' fill='#a85c00'/><rect x='35' y='30.5' width='13' height='42.5' rx='5' fill='#ffe67a'/><path d='M15 38 C18 25 25 17 34 13' stroke='#fff' stroke-width='4.6' stroke-linecap='round' fill='none' stroke-opacity='0.9'/>"]


static func _star_coin(got: bool) -> Array:
	var st := _star(50, 52, 25, 13.5)
	if not got:
		return [100, 100, "<circle cx='50' cy='50' r='47' fill='#0d1330' fill-opacity='0.62' stroke='#1d1b33' stroke-width='5'/><circle cx='50' cy='50' r='42' fill='none' stroke='#eef3ff' stroke-opacity='0.95' stroke-width='5'/>" +
			"<path d='%s' fill='#dfe8ff' fill-opacity='0.34' stroke='#dfe8ff' stroke-opacity='0.34' stroke-width='8' stroke-linejoin='round'/>" % st]
	return [100, 100, _defs([_ramp("a", [[0, "#fff7a6"], [0.5, "#ffcb10"], [1, "#d87f00"]], "0.2 0 0.8 1"), _ramp("b", [[0, "#d98a00"], [1, "#ffe771"]], "0.2 0 0.8 1"), _ramp("c", [[0, "#ffe05a"], [1, "#ffae00"]]), _ramp("d", [[0, "#fffbd0"], [0.5, "#ffe64a"], [1, "#ffb000"]])]) +
		"<circle cx='50' cy='50' r='49' fill='%s'/><circle cx='50' cy='50' r='44.5' fill='url(#a)'/><circle cx='50' cy='50' r='36.5' fill='url(#b)'/><circle cx='50' cy='50' r='34' fill='url(#c)'/>" % EDGE +
		"<path d='%s' fill='#a65a00' stroke='#a65a00' stroke-width='12' stroke-linejoin='round'/><path d='%s' fill='url(#d)' stroke='url(#d)' stroke-width='6.5' stroke-linejoin='round'/>" % [_star(50, 53, 25, 13.5), st] +
		"<path d='M12.5 42 C16 27 27 15.5 42 12' stroke='#fff' stroke-width='4.6' stroke-linecap='round' fill='none' stroke-opacity='0.95'/>"]


static func _mushroom(col: Array, dot: String, size: float) -> Array:
	var cap := "M6 57 C2 22 26 5 50 5 C74 5 98 22 94 57 C93 68 80 70 50 70 C20 70 7 68 6 57 Z"
	var stem := "M27 60 C24 84 26 95 50 95 C74 95 76 84 73 60 Z"
	var m := (1.0 - size) * 50.0
	return [100, 100, _defs([_ramp("a", [[0, col[0]], [0.45, col[1]], [1, col[2]]]), _ramp("b", [[0, "#e8c79a"], [0.35, "#fff3dc"], [1, "#f0cf9f"]]), _ramp("c", [[0, dot], [1, "#dfe6f4" if dot == "#fff" else "#a90f14"]]), "<clipPath id='k'><path d='%s'/></clipPath>" % cap]) +
		"<g transform='translate(%s %s) scale(%s)'>" % [m, m * 1.9, size] +
		"<path d='%s' fill='%s' stroke='%s' stroke-width='10' stroke-linejoin='round'/><path d='%s' fill='%s' stroke='%s' stroke-width='10' stroke-linejoin='round'/>" % [stem, EDGE, EDGE, cap, EDGE, EDGE] +
		"<path d='%s' fill='url(#b)'/><path d='%s' fill='url(#a)'/>" % [stem, cap] +
		"<g clip-path='url(#k)'><ellipse cx='50' cy='33' rx='18' ry='17' fill='url(#c)'/><ellipse cx='7' cy='47' rx='13' ry='16' fill='url(#c)'/><ellipse cx='93' cy='47' rx='13' ry='16' fill='url(#c)'/></g>" +
		"<path d='M21 25 C27 17 34 12.5 43 10.5' stroke='#fff' stroke-opacity='0.8' stroke-width='5' stroke-linecap='round' fill='none'/>" + _eyes(50, 80, 9.5, 8.5) + "</g>"]


static func _flower() -> Array:
	return [100, 100, _defs([_ramp("a", [[0, "#ff8a4a"], [1, "#e6251a"]]), _ramp("b", [[0, "#ffe978"], [1, "#ffb400"]]), _ramp("c", [[0, "#8ff06a"], [1, "#1f9a34"]])]) +
		"<path d='M50 58 L50 94' stroke='%s' stroke-width='17' stroke-linecap='round'/><path d='M50 90 C30 92 18 82 15 68 C32 66 46 74 50 90 C54 74 68 66 85 68 C82 82 70 92 50 90 Z' fill='%s' stroke='%s' stroke-width='9' stroke-linejoin='round'/>" % [EDGE, EDGE, EDGE] +
		"<path d='M50 58 L50 92' stroke='#2bab3c' stroke-width='8' stroke-linecap='round'/><path d='M50 90 C30 92 18 82 15 68 C32 66 46 74 50 90 C54 74 68 66 85 68 C82 82 70 92 50 90 Z' fill='url(#c)'/>" +
		"<ellipse cx='50' cy='34' rx='45' ry='32' fill='%s'/><ellipse cx='50' cy='34' rx='40.5' ry='27.5' fill='url(#a)'/><ellipse cx='50' cy='34' rx='31' ry='20' fill='url(#b)'/><ellipse cx='50' cy='34' rx='21.5' ry='13' fill='#fffdf0'/>" % EDGE +
		_eyes(50, 34, 8, 7.5) + "<path d='M17 23 C24 14 34 10 44 9.5' stroke='#fff' stroke-opacity='0.65' stroke-width='4' stroke-linecap='round' fill='none'/>"]


static func _shell() -> Array:
	var top := "M8 62 C8 26 26 9 50 9 C74 9 92 26 92 62 Z"
	return [100, 100, _defs([_ramp("a", [[0, "#8fd0ff"], [0.5, "#2b7df0"], [1, "#1546ae"]]), _ramp("b", [[0, "#ffffff"], [1, "#cbd5ea"]])]) +
		"<path d='%s' fill='%s' stroke='%s' stroke-width='11' stroke-linejoin='round'/><rect x='6' y='56' width='88' height='32' rx='16' fill='%s' stroke='%s' stroke-width='8'/>" % [top, EDGE, EDGE, EDGE, EDGE] +
		"<path d='%s' fill='url(#a)'/><path d='M50 22 L67 35 L61 56 L39 56 L33 35 Z' fill='#4b9bff' fill-opacity='0.75' stroke='#123c98' stroke-width='4' stroke-linejoin='round'/>" % top +
		"<path d='M50 22 L50 10 M67 35 L82 27 M61 56 L66 62 M39 56 L34 62 M33 35 L18 27' stroke='#123c98' stroke-width='4' stroke-linecap='round'/>" +
		"<path d='M18 42 C21 30 27 22 36 17' stroke='#fff' stroke-opacity='0.75' stroke-width='5' stroke-linecap='round' fill='none'/><rect x='8' y='58' width='84' height='27' rx='13.5' fill='url(#b)'/>"]


static func _clock() -> Array:
	return [100, 100, _defs([_ramp("a", [[0, "#ff8172"], [1, "#d11320"]]), _ramp("b", [[0, "#ffffff"], [1, "#dbe4f5"]])]) +
		"<circle cx='50' cy='50' r='48' fill='%s'/><circle cx='50' cy='50' r='43' fill='url(#a)'/><circle cx='50' cy='50' r='32' fill='url(#b)'/>" % EDGE +
		"<path d='M50 29 L50 51 L64 59' stroke='%s' stroke-width='8.5' stroke-linecap='round' stroke-linejoin='round' fill='none'/><path d='M14 40 C18 27 27 18 40 13.5' stroke='#fff' stroke-opacity='0.7' stroke-width='4.5' stroke-linecap='round' fill='none'/>" % EDGE]
