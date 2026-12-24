class_name PlayView
extends Control
## The running game: one or both pictures, the HUD, and touch by mouse, stick pointer or one button.
## One Screen: the HUD carries the bottom screen. When the bottom screen itself is needed (menus, minigames),
## both pictures are shown inside the same view.

const FOOT := 84.0            # units for the help bar below both pictures
const TAP := 0.06            # seconds one tap lasts, enough for the game to see it at any frame rate
const SHARP := "shader_type canvas_item;
// Whole-looking pixels at any size: each source pixel keeps a flat centre, only its edge is blended.
uniform float zoom = 1.0;
varying vec4 tint;
void vertex() { tint = COLOR; }
void fragment() {
	vec2 size = 1.0 / TEXTURE_PIXEL_SIZE;
	vec2 at = UV * size;
	vec2 cell = floor(at) + 0.5;
	vec2 edge = clamp((at - cell) * zoom, -0.5, 0.5);
	COLOR = texture(TEXTURE, (cell + edge) / size) * tint;
}"

var game: GameSource
var st := GameState.new()
var hud := HudView.new()
var top := TextureRect.new()
var bottom := TextureRect.new()
var walters := Control.new()       # a secret (UiEgg): Walter in place of every Super Mushroom, over the Classic picture
var over := Control.new()          # pointer, on top of everything
var help := Control.new()          # help bar, above the pictures
var peek := false                  # bottom screen shown on request
var pointer := Vector2(128, 96)    # on the bottom screen, 256 x 192
var pointer_seen := -9.0
var pointer_down := false
var mouse_down := false
var mouse_at := Vector2(-1, -1)    # on the bottom screen
var place := {}
var paper := Control.new()         # the wallpaper of the lower screen, behind everything
var own := false                   # the game draws the whole window itself (Deluxe graphics)
var now := 0.0
var stick := Vector2.ZERO          # set by UiApp every frame
var many := ConsolesView.new()     # minigames for several players on this PC
var told := Control.new()          # online: "Waiting for Anna" where the HUD is not shown: minigames, and the menus of Mario vs. Luigi
var _told := ""
var hands: Array[Dictionary] = []  # for them: what each player's controller does, set by UiApp every frame
var _taps: Array[Vector3i] = []    # x, y, player
var _tap_t := 0.0
var _key := ""


func _init() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	for t in [top, bottom]:
		t.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		t.mouse_filter = Control.MOUSE_FILTER_IGNORE
		var m := ShaderMaterial.new()
		m.shader = Shader.new()
		m.shader.code = SHARP
		t.material = m
		add_child(t)
	walters.mouse_filter = Control.MOUSE_FILTER_IGNORE
	walters.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	walters.draw.connect(_draw_walters)
	top.clip_contents = true
	top.add_child(walters)
	paper.mouse_filter = Control.MOUSE_FILTER_IGNORE
	paper.show_behind_parent = true
	paper.texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED
	paper.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	var pm := ShaderMaterial.new()
	pm.shader = Shader.new()
	pm.shader.code = SHARP
	paper.material = pm
	paper.draw.connect(_draw_paper)
	add_child(paper)
	hud.st = st
	add_child(hud)
	over.mouse_filter = Control.MOUSE_FILTER_IGNORE
	over.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	over.draw.connect(_draw_pointer)
	help.mouse_filter = Control.MOUSE_FILTER_IGNORE
	help.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	help.draw.connect(_draw_help)
	add_child(help)
	add_child(over)
	add_child(many)
	told.mouse_filter = Control.MOUSE_FILTER_IGNORE
	told.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	told.draw.connect(_draw_told)
	add_child(told)
	resized.connect(arrange)
	process_priority = 10


# --- Placing ------------------------------------------------------------------------------------

## True when the bottom picture must be visible in one-screen play.
func wants_sub() -> bool:
	return peek or st.sub in ["menu", "touch", "picture"]


## The picture that matters more gets more room.
func sub_first() -> bool:
	return st.sub == "touch"


## Pure layout in pixels: returns {main, sub, hud, area, gap, unit}. `gap`: free width on each side of the picture.
static func plan(view: Vector2, main: Vector2, sub: Vector2, layout: int, scaling: int, touch: int, both: bool, sub_big: bool) -> Dictionary:
	var s := UiScreen.scale_for(view)
	var out := {"main": Rect2(), "sub": Rect2(), "hud": "none", "area": Rect2(Vector2.ZERO, view), "gap": 0.0, "unit": s}
	if layout == 0 and not both:
		var k := _fit(view, main, scaling if main.x <= 256.0 else 1)      # a wide picture always fills the window
		var size := (main * k).round()
		out.main = Rect2(((view - size) / 2.0).floor(), size)
		out.gap = out.main.position.x
		if out.gap >= view.y * 0.13:
			out.hud = "side"         # in the corners of the window, beside the picture
		else:
			out.hud = "over"         # over the picture, and never on the black bars around it
			out.area = out.main
		return out
	var room := view - Vector2(0, FOOT * s if both and layout == 0 else 0.0)
	var stacked := layout == 1 or (layout == 0 and touch == 2)
	var gap := 16.0 * s if not stacked else (0.0 if layout == 1 else 8.0 * s)
	var a := main
	var b := sub
	var ka := 1.0
	var kb := 1.0
	if stacked:
		ka = minf(room.x / maxf(a.x, b.x), (room.y - gap) / (a.y + b.y))
		if scaling == 0:
			ka = maxf(1.0, floorf(ka))
		kb = ka
	else:
		var ratio := 1.0 if layout == 2 or touch == 1 else 0.75       # smaller picture : bigger picture
		var big := b if sub_big else a
		var small := a if sub_big else b
		var w := room.x - gap * 3.0
		var k := minf(w / (big.x + small.x * ratio), (room.y - gap) / big.y)
		var kk := k * ratio
		if scaling == 0:
			k = maxf(1.0, floorf(k))
			kk = k
			if ratio < 1.0:
				while kk > 1.0 and big.x * k + small.x * kk > w:
					kk -= 1.0
			# Use what is left for whichever picture can still grow by a whole step.
			if ratio < 1.0 and big.x * (k + 1.0) + small.x * kk <= w and big.y * (k + 1.0) <= room.y - gap:
				k += 1.0
		ka = kk if sub_big else k
		kb = k if sub_big else kk
	var sa := (a * ka + Vector2(0.01, 0.01)).floor()
	var sb := (b * kb + Vector2(0.01, 0.01)).floor()
	if stacked:
		var y := floorf((room.y - sa.y - sb.y - gap) / 2.0)
		out.main = Rect2(Vector2(floorf((room.x - sa.x) / 2.0), y), sa)
		out.sub = Rect2(Vector2(floorf((room.x - sb.x) / 2.0), y + sa.y + gap), sb)
	else:
		var x := floorf((room.x - sa.x - sb.x - gap) / 2.0)
		out.main = Rect2(Vector2(x, floorf((room.y - sa.y) / 2.0)), sa)
		out.sub = Rect2(Vector2(x + sa.x + gap, floorf((room.y - sb.y) / 2.0)), sb)
	return out


static func _fit(view: Vector2, size: Vector2, scaling: int) -> float:
	var k := minf(view.x / size.x, view.y / size.y)
	return maxf(1.0, floorf(k)) if scaling == 0 else k


func arrange() -> void:
	var b := game.sub_picture() if game else null
	var sa := game.main_size() if game else Vector2(256, 192)
	var sb := b.get_size() if b else Vector2(256, 192)
	var layout := UiSettings.num("layout")
	var scaling := UiSettings.num("scale")
	place = plan(size, sa, sb, layout, scaling, UiSettings.num("touch"), wants_sub(), sub_first())
	own = game != null and game.draws_itself() and layout == 0 and not wants_sub()
	if game:
		game.need_pictures(not own)
		var swapped := layout != 0 and not game.main_on_top()
		game.fit(size if layout == 0 and not wants_sub() else Vector2.ZERO, place.sub.size if swapped else place.main.size)
	if own:
		place.merge({"main": Rect2(Vector2.ZERO, size), "hud": "over", "area": Rect2(Vector2.ZERO, size), "gap": 0.0}, true)
	for pair in [[top, place.main, sa], [bottom, place.sub, sb]]:
		var t: TextureRect = pair[0]
		var r: Rect2 = pair[1]
		t.position = r.position
		t.size = r.size
		t.visible = r.has_area() and not own
		t.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR if scaling > 0 else CanvasItem.TEXTURE_FILTER_NEAREST
		(t.material as ShaderMaterial).set_shader_parameter("zoom", 1.0 if scaling == 2 else maxf(1.0, r.size.x / maxf(1.0, pair[2].x)))
	hud.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	over.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	help.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	help.queue_redraw()
	hud.how = place.hud
	hud.area = place.area
	hud.gap = place.gap
	hud.taken = 18.0 * place.main.size.y / maxf(1.0, sa.y) if st.hud_in_picture and not own else 0.0
	hud.counters = own or not st.hud_in_picture
	hud._drawn = []
	paper.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	paper.queue_redraw()
	queue_redraw()


# --- Running ------------------------------------------------------------------------------------

func open(source: GameSource) -> void:
	game = source
	st = GameState.new()
	hud.st = st
	hud.picking = -1
	peek = false
	many.open(source)
	game.collect()
	refresh()


## Start of a drawn frame, before the game steps. `input` is false while a menu is on top.
func step(delta: float, input: bool) -> void:
	now += delta
	if game == null:
		return
	_listen(delta, input)
	if many.visible:
		game.advance(delta, many.step(delta, hands, input), input)       # a tap on the item: see ConsolesView
		return
	_move_pointer(delta, input)
	var pens: Array[Vector2i] = [GameSource.NO_TOUCH, GameSource.NO_TOUCH, GameSource.NO_TOUCH, GameSource.NO_TOUCH]
	if input:
		var t := _touch(delta)
		pens[t.z] = Vector2i(t.x, t.y)
	game.advance(delta, pens, input and hud.picking < 0)


## The microphone, only while the game listens to it and the player has turned it on. With several players on this PC it is
## that of the one with the keyboard and the mouse, else player 1's.
func _listen(delta: float, input: bool) -> void:
	var on := UiSettings.num("mic") == 1
	var strength := CoreMic.shared().step(delta, on and st.mic and input, UiSettings.values.micname, UiSettings.num("micgain"))
	if on or strength > 0:
		var who := 0
		if many.visible and CoreInput.shared().keyboard_plays():
			for d in CoreInput.shared().devices:
				if d.kind == CoreNames.KEYBOARD: who = CoreInput.shared().seat(d)
		game.blow(who, strength)


## How to blow, with the button of the controller used last.
static func blow_words() -> String:
	return UiText.t("hud.blow.mic" if UiSettings.num("mic") == 1 else "hud.blow") % (preload("res://scripts/core/blow_hint.gd") as GDScript).button_name()


## Runs after the runner (see process_priority), so a new picture is shown in the same drawn frame.
func _process(_delta: float) -> void:
	if game:
		game.collect()
		refresh()


func refresh() -> void:
	hud.friend = game.connection()
	var old := st.reserve
	st.me = game.own_place()
	st.pair = game.two_here()
	var ev := st.update(game.state())
	var words: String = hud.friend.get("message", "") if many.visible or not hud.shown() else ""
	if words != _told:
		_told = words
		told.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
		told.queue_redraw()
	if many.visible:
		many.blowing = st.mic
		many.refresh()
		return
	hud.happened(ev, old)
	if ev.has("scene"):
		peek = false
		hud.picking = -1
	# One Screen follows the action. The two DS layouts keep the screens where they are on a DS.
	var follow := UiSettings.num("layout") == 0 or game.main_on_top()
	top.texture = game.main_picture() if follow else game.sub_picture()
	bottom.texture = game.sub_picture() if follow else game.main_picture()
	var key := "%s|%s|%s|%s|%s|%s|%s|%s|%s" % [game.draws_itself(), st.sub, st.mic, peek, size, game.main_size(), st.hud_in_picture, game.main_on_top(), side_paper()]
	if key != _key:
		_key = key
		arrange()
	if wants_sub() or UiSettings.num("layout") != 0:
		over.queue_redraw()
	if UiEgg.walters or walters.visible:
		walters.visible = UiEgg.walters and not own and (UiSettings.num("layout") == 0 or game.main_on_top())
		walters.queue_redraw()


## 22 high over a mushroom of 16, so nothing of it looks out. He leans the way he walks.
func _draw_walters() -> void:
	var spots = game.state().get("mushrooms", []) if game else []
	var face := UiEgg.picture(true)
	if not spots is Array or face == null: return
	var k := top.size.y / maxf(game.main_size().y, 1.0)
	var s := Vector2(face.get_size()) * (22.0 * k / face.get_height())
	for i in range(0, spots.size() - 1, 2):
		var at := Vector2(float(spots[i]) / 4096.0 + game.ds_left(), float(spots[i + 1]) / 4096.0 - 8.5) * k
		walters.draw_set_transform(at, sin(now * 7.0 + i) * 0.12)
		walters.draw_texture_rect(face, Rect2(-s / 2.0, s), false)
	walters.draw_set_transform(Vector2.ZERO)


# --- Touch --------------------------------------------------------------------------------------

func tap(p: Vector2i, who := 0) -> void:
	_taps.append(Vector3i(p.x, p.y, who))


## x, y and whose touch it is.
func _touch(delta: float) -> Vector3i:
	const NONE := Vector3i(-1, -1, 0)
	if UiSettings.num("layout") == 0 and game and not game.main_on_top():
		_taps.clear()
		return NONE    # the action is on the lower screen, where the original has nothing to touch
	if not _taps.is_empty():
		_tap_t += minf(delta, TAP * 0.5)    # one slow picture must not swallow the whole tap
		var p := _taps[0]
		if _tap_t > TAP * 1.5:      # a short pause after each tap, so the next one counts as new
			_taps.pop_front()
			_tap_t = 0.0
		return p if _tap_t > 0.0 and _tap_t <= TAP else NONE
	if mouse_down and mouse_at.x >= 0:
		return Vector3i(int(mouse_at.x), int(mouse_at.y), 0)
	if pointer_down and place.get("sub", Rect2()).has_area():
		return Vector3i(int(pointer.x), int(pointer.y), 0)
	return NONE


func sub_visible() -> bool:
	return bottom.visible


func to_sub(px: Vector2) -> Vector2:
	var r: Rect2 = place.get("sub", Rect2())
	if not r.has_area() or not r.has_point(px):
		return Vector2(-1, -1)
	return ((px - r.position) / r.size * Vector2(256, 192)).clamp(Vector2.ZERO, Vector2(255, 191))


func _move_pointer(delta: float, input: bool) -> void:
	if not input or not sub_visible():
		pointer_down = false
		return
	push_pointer(stick, delta)


## Stick to pointer: slow near the centre for aiming, fast at the edge.
static func pushed(at: Vector2, v: Vector2, delta: float) -> Vector2:
	var n := v.length()
	var k := clampf((n - 0.18) / 0.8, 0.0, 1.0)
	var speed := (0.4 + 0.12 * UiSettings.num("pointer")) * 300.0 * k * k
	return (at + v / maxf(n, 0.001) * speed * delta).clamp(Vector2.ZERO, Vector2(255, 191))


func push_pointer(v: Vector2, delta: float) -> void:
	if v.length() < 0.18:
		return
	pointer = pushed(pointer, v, delta)
	pointer_seen = now
	UiNav.device = "xbox" if UiNav.device in ["mouse", "keys"] else UiNav.device


## The one Touch button: uses the item in a level, opens the world list on the map, presses the pointer elsewhere.
## who: the player whose controller it was, when two play on this PC.
func touch_button(down: bool, who := 0) -> void:
	if not down:
		pointer_down = false
		return
	if sub_visible():
		pointer_down = true
		pointer_seen = now
	elif st.scene == "level":
		tap(HudView.ITEM_SPOT, who)
	elif st.scene == "map":
		pick(hud.picking < 0)


func pick(on: bool) -> void:
	hud.picking = st.world - 1 if on else -1
	UiSound.play("open" if on else "back")


## Menu steps for the world list. True when used.
func nav(a: StringName) -> bool:
	if hud.picking < 0:
		return false
	match a:
		&"left", &"up", &"right", &"down":
			var d := 1 if a in [&"right", &"down"] else -1
			var i := hud.picking
			for n in 8:
				i = posmod(i + d, 8)
				if st.worlds[i]:
					break
			if i != hud.picking:
				hud.picking = i
				UiSound.play("cursor")
		&"accept":
			choose_world(hud.picking)
		&"back", &"alt":
			pick(false)
	return true


func choose_world(i: int) -> void:
	if not st.worlds[i]:
		UiSound.play("no")
		return
	hud.picking = -1
	tap(HudView.WORLD_SPOTS[i])


func set_mouse(px: Vector2) -> void:
	if many.visible:
		many.mouse(px)
		return
	mouse_at = to_sub(px)
	if hud.picking >= 0:
		var a := hud.area_at(px)
		if a.begins_with("world") and a != "worlds" and st.worlds[int(a[5])]:
			hud.picking = int(a[5])


func click(px: Vector2, down: bool) -> void:
	if many.visible:
		many.click(px, down)
		return
	set_mouse(px)
	if not down:
		mouse_down = false
		return
	if mouse_at.x >= 0:
		mouse_down = true
		return
	var a := hud.area_at(px)
	if a == "item" or a == "item2":
		tap(HudView.ITEM_SPOT, int(a == "item2"))
	elif a == "worlds":
		pick(hud.picking < 0)
	elif a.begins_with("world"):
		choose_world(int(a[5]))
	elif hud.picking >= 0:
		pick(false)


# --- Drawing ------------------------------------------------------------------------------------

## The wallpaper beside the pictures, -1 when something else is shown there. A match of Mario vs. Luigi has none on the DS.
func side_paper() -> int:
	return st.wallpaper if UiSettings.num("wall") == 0 and st.wallpaper > 0 and st.battle.is_empty() and MenuWall.image(st.wallpaper) else -1


func _draw_paper() -> void:
	var which := side_paper()
	if own or which < 0 or place.is_empty():
		return
	var list := MenuWall.pieces(which, size, place.main, 0.0 if place.sub.has_area() else place.main.position.x)
	(paper.material as ShaderMaterial).set_shader_parameter("zoom", maxf(1.0, list[0][0].size.x / list[0][1].size.x))
	for one: Array in list:
		paper.draw_texture_rect_region(MenuWall.texture(which), one[0], one[1], MenuWall.SHADE, false, false)


## Beside the pictures: the wallpaper, the scene of the menu out of focus and dark, or black.
func _draw() -> void:
	var over_all: bool = place.get("hud", "none") == "over" and place.main.size.x >= size.x - 2.0 and place.main.size.y >= size.y - 2.0
	if over_all or own:
		return
	var d := MenuDraw.on(self, UiScreen.scale_for(size))
	if UiSettings.num("wall") == 1:
		d.rect(Rect2(Vector2.ZERO, size / d.k), Color.BLACK)
		return
	if side_paper() < 0:
		MenuBack.prepare(d.k)
		MenuBack.draw_side(d, size / d.k, now)
	for r: Rect2 in [place.get("main", Rect2()), place.get("sub", Rect2())]:
		if r.has_area():
			var u := Rect2(r.position / d.k, r.size / d.k)
			d.soft(u, 0, 40, Color(0, 0.02, 0.08, 0.7))
			d.rrect(u.grow(3), 3, Color8(12, 16, 34))


func foot() -> Array:
	var f := []
	if st.sub == "touch" or (peek and st.scene in ["level", "map"]):
		f.append(["touch", "hud.point"])
	if peek or st.sub == "touch":
		f.append(["peek", "back" if peek else "hud.swap"])
	f.append(["menu", "hud.menu"])
	return f


## Help bar below both pictures.
func _draw_told() -> void:
	if _told == "":
		return
	var d := MenuDraw.on(told, UiScreen.scale_for(size))
	var w := minf(MenuDraw.text_w(_told, 0.46) + 80.0, size.x / d.k - 20.0)
	d.info(_told, Rect2((size.x / d.k - w) / 2.0, size.y / d.k / 2.0 - 32, w, 64), 0.46)


func _draw_help() -> void:
	if wants_sub() and UiSettings.num("layout") == 0:
		var d := MenuDraw.on(help, UiScreen.scale_for(size))
		if st.mic:
			var words := blow_words()
			var w := MenuDraw.text_w(words, 0.36) + 50.0
			d.info(words, Rect2(size.x / d.k - MenuDraw.M - w, size.y / d.k - 70, w, 46), 0.36, MenuDraw.GOLD)
		d.hint(foot().map(func(f): return [f[0], UiText.t(f[1])]), Vector2(MenuDraw.M, size.y / d.k - 70))


func _draw_pointer() -> void:
	if not sub_visible() or (now - pointer_seen > 4.0 and not pointer_down) or UiNav.device == "mouse":
		return
	var r: Rect2 = place.sub
	var d := MenuDraw.on(over, UiScreen.scale_for(size))
	var at := (r.position + pointer / Vector2(256, 192) * r.size) / d.k
	d.snap = false
	if pointer_down:
		d.line(Rect2(at - Vector2(17, 17), Vector2(34, 34)), 17, 3.5, Color(1, 1, 1, 0.9), Color(1, 1, 1, 0.9))
	d.icon("hand", at + Vector2(6.3, 22.0 + (2.0 if pointer_down else 0.0)), 50)
