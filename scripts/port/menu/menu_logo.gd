class_name MenuLogo
## The title logo of the player's ROM as smooth shapes. Its pixels are split into how much white, yellow and black they
## hold (the soft pixels on its edges tell where an edge really runs), the borders between the three are traced
## (menu_trace.gd), and the result is painted at the resolution of the window with light colour ramps.

const K := preload("res://scripts/port/menu/menu_kit.gd")
const AREA := Rect2(20, 6, 217, 116)        # part of the DS screen with the logo
const PAD := 6.0             # room around it for the shadow
const SIZE := AREA.size + Vector2(PAD, PAD) * 2.0
const SHINE := "shader_type canvas_item;
uniform float shine = -1.0;    // 0..1 across the logo
void fragment() {
	vec3 c = COLOR.rgb;        // the picture, already read by the engine
	float run = UV.x * 0.86 + UV.y * 0.14;
	float beam = smoothstep(0.05, 0.0, abs(run - shine)) + 0.5 * smoothstep(0.018, 0.0, abs(run - shine + 0.085));
	float yellow = clamp((c.r - c.b) * 1.4, 0.0, 1.0);
	COLOR.rgb = c + beam * 0.6 * mix(vec3(0.13, 0.15, 0.2), vec3(0.7), yellow);
}"

static var _svg := ""
static var _tex: ImageTexture
static var _shadow: ImageTexture
static var _px := 0.0


static func refresh() -> void:
	_svg = ""
	_px = 0.0


## Finds the shapes. Takes a moment, so it can run on another thread before the title is shown.
static func prepare() -> void:
	if _svg != "" or not RomStore.is_ready():
		return
	var src := K._objs_image(range(6, K.TITLE_OBJS.size())).get_region(Rect2i(AREA))
	src.convert(Image.FORMAT_RGBA8)
	var b := src.get_data()
	var n := src.get_width() * src.get_height()
	var whole := PackedFloat32Array()
	var bright := PackedFloat32Array()
	var yellow := PackedFloat32Array()
	for f: PackedFloat32Array in [whole, bright, yellow]:
		f.resize(n)
	for i in n:
		var red := b[i * 4]
		var blue := b[i * 4 + 2]
		if b[i * 4 + 3] == 0:
			continue
		if maxi(b[i * 4 + 1], blue) > red + 24:       # half see-through pixels of the outer edge
			whole[i] = 0.5
			continue
		whole[i] = 1.0
		bright[i] = red / 255.0
		yellow[i] = maxi(0, red - blue) / 255.0
	var w := src.get_width()
	var h := src.get_height()
	var out := "<defs><linearGradient id='w' gradientUnits='userSpaceOnUse' x1='0' y1='20' x2='0' y2='112'><stop offset='0.1' stop-color='#ffffff'/><stop offset='1' stop-color='#c9dcff'/></linearGradient>"
	out += "<linearGradient id='y' gradientUnits='userSpaceOnUse' x1='0' y1='6' x2='0' y2='54'><stop offset='0' stop-color='#fff25a'/><stop offset='0.45' stop-color='#ffcf14'/><stop offset='1' stop-color='#ff9a00'/></linearGradient>"
	out += "<linearGradient id='k' gradientUnits='userSpaceOnUse' x1='0' y1='6' x2='0' y2='112'><stop offset='0' stop-color='#1b2040'/><stop offset='1' stop-color='#070814'/></linearGradient></defs>"
	for layer in [[whole, "k", ""], [bright, "w", "k"], [yellow, "y", "k"]]:
		var shapes := MenuTrace.trace(layer[0], w, h)
		shapes.sort_custom(func(p, q): return absf(p[0]) > absf(q[0]))
		for s in shapes:
			if s[0] > 0.0:
				out += "<path d='%s' fill='url(#%s)'/>" % [s[1], layer[1]]
			elif layer[2] != "":
				out += "<path d='%s' fill='url(#%s)'/>" % [s[1], layer[2]]
	_svg = out


static func _paint(px: float) -> void:
	if is_equal_approx(_px, px):
		return
	prepare()
	_px = px
	var img := Image.new()
	if img.load_svg_from_string("<svg xmlns='http://www.w3.org/2000/svg' width='%d' height='%d' viewBox='%d %d %d %d'>%s</svg>" % [SIZE.x, SIZE.y, -PAD, -PAD, SIZE.x, SIZE.y, _svg], px) != OK:
		img = Image.create_empty(4, 4, false, Image.FORMAT_RGBA8)
	img.convert(Image.FORMAT_RGBA8)
	_tex = ImageTexture.create_from_image(img)
	var s := Vector2i(SIZE)
	var dark := Image.create_empty(s.x, s.y, false, Image.FORMAT_RGBA8)
	var small := img.duplicate() as Image
	small.resize(s.x, s.y, Image.INTERPOLATE_LANCZOS)
	for i in 2:
		small.resize(s.x / 2, s.y / 2, Image.INTERPOLATE_BILINEAR)
		small.resize(s.x, s.y, Image.INTERPOLATE_CUBIC)
	for y in s.y:
		for x in s.x:
			dark.set_pixel(x, y, Color(0.0, 0.1, 0.32, small.get_pixel(x, y).a))
	dark.resize(s.x * 4, s.y * 4, Image.INTERPOLATE_CUBIC)
	_shadow = ImageTexture.create_from_image(dark)


## The logo for a size in screen pixels per DS pixel.
static func texture(px: float) -> Texture2D:
	_paint(px)
	return _tex


static func shadow(px: float) -> Texture2D:
	_paint(px)
	return _shadow


static func material() -> ShaderMaterial:
	var m := ShaderMaterial.new()
	m.shader = Shader.new()
	m.shader.code = SHINE
	return m
