class_name MenuWall
## The five wallpapers of the lower screen, which the player buys with Star Coins. Read from the player's own ROM:
## tiles, colours and the map of tiles, as SubScreenPanel::LoadSubScreenGraphics loads them. 0 is the one of a new file.

const TILES := "/uiStudio/d_2d_UI_O_1P_game_in_b_d_ncg.bin"
const COLOURS := "/uiStudio/d_2d_UI_O_1P_game_in_b_d_ncl.bin"
const MAPS := ["kabe01", "kabe03", "kabe02", "kabe_sp1", "kabe_sp2"]      # order of gSubScreenPanelBg3FileIds
const SIZE := Vector2(256, 192)
const BIG_FACE := 3
const FIRST_COURSE := 4
const FACE := Rect2(-8, 82, 192, 110)       # Mario's face of dots, with some air around it
const PLAIN := 80.0                         # its upper lines have only stripes
const PIPE := 185.0                         # middle of the pipe in the first course

## The lower screen shows it darker than its colours: by 1/16 in the steps of the DS (BLDY 1 of the lower screen).
const SHADE := Color(0.92, 0.92, 0.93)

static var _images := {}
static var _pics := {}


static func refresh() -> void:
	_images.clear()
	_pics.clear()


static func image(which: int) -> Image:
	which = clampi(which, 0, 4)
	if not _images.has(which):
		_images[which] = _read(which)
	return _images[which]


static func texture(which: int) -> Texture2D:
	if image(which) == null:
		return null
	if not _pics.has(which):
		_pics[which] = ImageTexture.create_from_image(image(which))
	return _pics[which]


## Four times side by side and with double dots, for wide panels. null without the ROM.
static func strip(which: int) -> Texture2D:
	var key := "strip%d" % which
	if not _pics.has(key):
		var one := image(which)
		if one == null:
			return null
		var all := Image.create_empty(1024, 192, false, Image.FORMAT_RGBA8)
		for i in 4:
			all.blit_rect(one, Rect2i(0, 0, 256, 192), Vector2i(i * 256, 0))
		all.resize(2048, 384, Image.INTERPOLATE_NEAREST)
		_pics[key] = ImageTexture.create_from_image(all)
	return _pics[key]


static func _read(which: int) -> Image:
	var g := NdsRom.lz77(RomStore.get_file(TILES))
	var p := NdsRom.lz77(RomStore.get_file(COLOURS))
	var m := NdsRom.lz77(RomStore.get_file("/uiStudio/d_2d_UI_O_1P_game_in_%s_d_nsc.bin" % MAPS[which]))
	if g.is_empty() or p.size() < 288 or m.size() < 32 * 24 * 2:
		return null
	var cols := PackedByteArray()
	for i in p.size() / 2:
		var v := p.decode_u16(i * 2)
		for part in [v & 31, v >> 5 & 31, v >> 10 & 31]:
			cols.append(part << 3 | part >> 2)
	var out := PackedByteArray()
	out.resize(256 * 192 * 4)
	for t in 32 * 24:
		var v := m.decode_u16(t * 2)
		var from := (v & 1023) * 32
		if from + 32 > g.size():
			continue
		for y in 8:
			for x in 8:
				var tx := 7 - x if v & 0x400 else x
				var ty := 7 - y if v & 0x800 else y
				var c := g[from + ty * 4 + tx / 2]
				c = c >> 4 if tx & 1 else c & 15
				var at := ((t / 32 * 8 + y) * 256 + t % 32 * 8 + x) * 4
				var col := ((v >> 12) * 16 + c) * 3 if c else 0      # dot 0 lets the first colour through
				for n in 3:
					out[at + n] = cols[col + n] if col + n < cols.size() else 0
				out[at + 3] = 255
	return Image.create_from_data(256, 192, false, Image.FORMAT_RGBA8, out)


## What to draw behind the pictures: a list of [place in pixels, part of the wallpaper in dots]. Parts reach over the
## edges, so the texture must repeat. `gap`: free width on both sides of one picture, 0 when there are two pictures.
static func pieces(which: int, view: Vector2, main: Rect2, gap: float) -> Array:
	if which >= BIG_FACE and gap < 8.0:
		var cover := maxf(view.x / SIZE.x, view.y / SIZE.y)
		return [[Rect2(Vector2.ZERO, view), Rect2(Vector2(0, SIZE.y - view.y / cover), view / cover)]]
	if which == BIG_FACE:             # his whole face on both sides, between the corners of the HUD
		var out := []
		var k := gap / FACE.size.x
		var y0 := roundf(view.y * 0.5 - FACE.size.y * k * 0.5)
		var h := roundf(FACE.size.y * k)
		for x: float in [0.0, main.end.x]:
			var w := gap if x == 0.0 else view.x - x
			out.append([Rect2(x, y0, w, h), Rect2(FACE.position, Vector2(w / k, FACE.size.y))])
			for side in [[0.0, y0], [y0 + h, view.y]]:
				var y: float = side[0]
				while y < side[1]:
					var part := minf(roundf(PLAIN * k), side[1] - y)
					out.append([Rect2(x, y, w, part), Rect2(FACE.position.x, 0, w / k, part / k)])
					y += part
		for bar: Array in [[0.0, main.position.y], [main.end.y, view.y]]:       # above and below the picture
			var high: float = minf(bar[1] - bar[0], PLAIN * k)
			if high > 0.0:
				out.append([Rect2(gap, bar[0], main.size.x, high), Rect2(0, 0, main.size.x / k, high / k)])
		return out
	if which == FIRST_COURSE:         # the start of the course on the left, the pipe on the right, on the ground of the window
		var k := view.y / SIZE.y
		var w := gap / k
		return [[Rect2(0, 0, view.x - gap, view.y), Rect2(0, 0, (view.x - gap) / k, SIZE.y)],
			[Rect2(view.x - gap, 0, gap, view.y), Rect2(clampf(PIPE - w / 2.0, 0.0, maxf(0.0, SIZE.x - w)), 0, w, SIZE.y)]]
	var k := maxf(1.0, main.size.y / SIZE.y)       # patterns: dots as large as those of the picture
	return [[Rect2(Vector2.ZERO, view), Rect2(-main.position / k, view / k)]]
