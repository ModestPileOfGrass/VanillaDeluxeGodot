class_name ConsolesView
extends Control
## Minigames for 2 to 4 players on one PC, and Mario vs. Luigi for two: every player has a console of his own in the picture,
## upper screen above the lower one, and his own pointer. A controller moves the pointer of its player (stick or D-pad) and touches with A or the
## Touch button. The mouse touches the lower screen it is on.

const GAP := 14.0            # units between two consoles
const HEAD := 34.0           # units above each for the player's name plate
const COLOURS := [Color8(226, 44, 44), Color8(52, 176, 60), Color8(244, 178, 20), Color8(48, 120, 230)]
const FACES := ["im_marioIcon_01", "im_luijiIcon_01"]
const EDGE := Vector2(255, 191)

var game: GameSource
var first := 0                              # online: number of the first player on this PC, 0 = player 1
var versus := false                         # Mario vs. Luigi: large upper screens, the buttons play, the item has a button
var places: Array[Dictionary] = []          # per player {head, top, bottom} in pixels
var pointer: Array[Vector2] = []            # on the player's lower screen
var down: Array[bool] = []
var seen: Array[float] = []                 # when it moved last
var mouse_at := Vector2.ZERO
var mouse_on := -1                          # the console the mouse button went down on
var now := 0.0
var _item: Array[float] = [0.0, 0.0, 0.0, 0.0]      # versus: how long the tap on the item still lasts
var _screens: Array[TextureRect] = []       # upper and lower one of each player
var _marks := Control.new()                 # pointers, above the screens


func _init() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_marks.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_marks.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	_marks.draw.connect(_draw_marks)
	add_child(_marks)
	resized.connect(arrange)
	visible = false


## Where everything goes: all consoles side by side, as large as fits. In pixels.
static func plan(view: Vector2, players: int, foot: float) -> Array[Dictionary]:
	var s := UiScreen.scale_for(view)
	var room := view - Vector2(GAP * s * (players + 1), foot * s + HEAD * s + GAP * 1.5 * s)
	var k := minf(room.x / players / 256.0, room.y / 384.0)
	var one := (Vector2(256, 192) * k).floor()
	var x := floorf((view.x - one.x * players - GAP * s * (players - 1)) / 2.0)
	var y := ceilf((HEAD + GAP * 0.5) * s + maxf(0.0, (room.y - one.y * 2.0) / 2.0))
	var out: Array[Dictionary] = []
	for i in players:
		var at := Vector2(floorf(x + i * (one.x + GAP * s)), y)
		out.append({"head": Rect2(at - Vector2(0, HEAD * s), Vector2(one.x, HEAD * s)), "top": Rect2(at, one), "bottom": Rect2(at + Vector2(0, one.y), one)})
	return out


## Mario vs. Luigi: the upper screens as large as possible, the lower ones half as large. split 0: side by side, 1: one player
## above the other. In pixels.
static func plan_two(view: Vector2, split: int) -> Array[Dictionary]:
	var s := UiScreen.scale_for(view)
	var gap := GAP * s
	var head := HEAD * s
	var out: Array[Dictionary] = []
	if split == 0:
		var k := minf((view.x - gap * 3.0) / 512.0, (view.y - head - gap * 2.0) / 288.0)
		var big := (Vector2(256, 192) * k).floor()
		var small := (big * 0.5).floor()
		var y := ceilf(head + maxf(0.0, (view.y - head - gap * 2.0 - big.y - small.y) / 2.0))
		for i in 2:
			var x := floorf(view.x / 2.0 + (-gap / 2.0 - big.x if i == 0 else gap / 2.0))
			out.append({"head": Rect2(x, y - head, big.x, head), "top": Rect2(Vector2(x, y), big),
				"bottom": Rect2(Vector2(floorf(x + (big.x - small.x) / 2.0), y + big.y + floorf(gap / 2.0)), small)})
	else:
		var k := minf((view.x - gap * 3.0) / 384.0, (view.y - gap * 2.0 - head * 2.0) / 384.0)
		var big := (Vector2(256, 192) * k).floor()
		var small := (big * 0.5).floor()
		var x := floorf((view.x - big.x - small.x - gap) / 2.0)
		for i in 2:
			var y := ceilf(head + i * (big.y + head + gap) + maxf(0.0, (view.y - 2.0 * (big.y + head) - gap * 2.0) / 2.0))
			out.append({"head": Rect2(x, y - head, big.x, head), "top": Rect2(Vector2(x, y), big),
				"bottom": Rect2(Vector2(x + big.x + gap, y + big.y - small.y), small)})
	return out


func open(source: GameSource) -> void:
	game = source
	versus = source != null and source.is_versus()
	first = source.first_player() if source else 0
	_item = [0.0, 0.0, 0.0, 0.0]
	var n := source.consoles() if source else 1
	visible = n > 1
	for t in _screens:
		t.queue_free()
	_screens.clear()
	pointer.clear()
	down.clear()
	seen.clear()
	mouse_on = -1
	if not visible:
		places.clear()
		return
	for i in n:
		pointer.append(Vector2(128, 96))
		down.append(false)
		seen.append(-9.0)
		for s in 2:
			var t := TextureRect.new()
			t.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
			t.mouse_filter = Control.MOUSE_FILTER_IGNORE
			var m := ShaderMaterial.new()
			m.shader = Shader.new()
			m.shader.code = PlayView.SHARP
			t.material = m
			t.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
			add_child(t)
			_screens.append(t)
	move_child(_marks, -1)
	arrange()


func players() -> int:
	return pointer.size()


func arrange() -> void:
	if not visible:
		return
	places = plan_two(size, UiSettings.num("split")) if versus else plan(size, players(), 66.0 if blowing else 0.0)
	for i in places.size():
		for s in 2:
			var r: Rect2 = places[i][["top", "bottom"][s]]
			var t := _screens[i * 2 + s]
			t.position = r.position
			t.size = r.size
			(t.material as ShaderMaterial).set_shader_parameter("zoom", maxf(1.0, r.size.x / 256.0))
	_marks.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	queue_redraw()
	_marks.queue_redraw()


var blowing := false: set = _set_blowing        # the game listens: say how to blow


func _set_blowing(on: bool) -> void:
	if on != blowing:
		blowing = on
		arrange()


func refresh() -> void:
	for i in players():
		var two := game.console_screens(i)
		for s in 2:
			_screens[i * 2 + s].texture = two[s] if two.size() > s else null
	_marks.queue_redraw()


## One drawn frame. hands: see UiPads.hands(). Returns where each player touches.
func step(delta: float, hands: Array[Dictionary], input: bool) -> Array[Vector2i]:
	now += delta
	var out: Array[Vector2i] = []
	for i in 4:
		out.append(GameSource.NO_TOUCH)
	for i in players():
		var h: Dictionary = hands[i] if input and i < hands.size() else {}
		if versus:                    # the buttons belong to the game. The Touch button is a tap on the stored item
			if h.get("item", false):
				if not down[i]: _item[i] = PlayView.TAP
				down[i] = true
			else:
				down[i] = false
			if _item[i] > 0.0:
				_item[i] -= minf(delta, PlayView.TAP * 0.5)
				out[i] = HudView.ITEM_SPOT
			continue
		down[i] = h.get("down", false)
		var v: Vector2 = h.get("stick", Vector2.ZERO)
		if v.length() >= 0.18:
			pointer[i] = PlayView.pushed(pointer[i], v, delta)
			seen[i] = now
		if down[i]:
			seen[i] = now
			out[i] = Vector2i(pointer[i])
	if mouse_on >= 0 and input:
		pointer[mouse_on] = to_lower(mouse_on, mouse_at)
		out[mouse_on] = Vector2i(pointer[mouse_on])
	if not input:
		mouse_on = -1
	return out


func to_lower(who: int, px: Vector2) -> Vector2:
	var r: Rect2 = places[who].bottom
	return ((px - r.position) / r.size * Vector2(256, 192)).clamp(Vector2.ZERO, EDGE)


func mouse(px: Vector2) -> void:
	mouse_at = px


func click(px: Vector2, on: bool) -> void:
	mouse_at = px
	mouse_on = -1
	if on:
		for i in places.size():
			if (places[i].bottom as Rect2).has_point(px):
				mouse_on = i


func _draw() -> void:
	var d := MenuDraw.on(self, UiScreen.scale_for(size))
	MenuBack.prepare(d.k)
	MenuBack.draw_side(d, size / d.k, now)
	for i in places.size():
		var p := places[i]
		var both := Rect2((p.top as Rect2).position / d.k, Vector2(p.top.size.x, p.top.size.y * (1.0 if versus else 2.0)) / d.k)
		var low := Rect2((p.bottom as Rect2).position / d.k, (p.bottom as Rect2).size / d.k)
		for r: Rect2 in [both, low] if versus else [both]:
			d.soft(r, 4, 30, Color(0, 0.02, 0.08, 0.7))
			d.rrect(r.grow(4), 5, COLOURS[(first + i) % 4])
		var plate := Rect2(both.position - Vector2(4, HEAD), Vector2(132, HEAD + 4))
		d.bar(plate, COLOURS[(first + i) % 4], 1.0, 10)
		d.text("%dP" % (first + i + 1), plate.position + Vector2(18, HEAD / 2.0 + 1), 0.42, MenuDraw.WHITE2, 0, 1)
		var who := owner_of(i)
		if who != "":
			d.text(who, Vector2(plate.end.x + 12, plate.position.y + HEAD / 2.0 + 1), 0.28, MenuDraw.WHITE2, 0, 1, both.size.x - 150)


## Name of the device that belongs to this player.
static func owner_of(player: int) -> String:
	var input := CoreInput.shared()
	for d in input.devices:
		if input.seat(d) == player and (d.kind != CoreNames.KEYBOARD or input.keyboard_plays()):
			return UiText.t("mini.mouse") if d.kind == CoreNames.KEYBOARD else d.name
	return UiText.t("mini.nobody")


func _draw_marks() -> void:
	var d := MenuDraw.on(_marks, UiScreen.scale_for(size))
	if blowing:
		var words := PlayView.blow_words()
		var w := MenuDraw.text_w(words, 0.36) + 50.0
		d.info(words, Rect2((size.x / d.k - w) / 2.0, size.y / d.k - 66, w, 46), 0.36, MenuDraw.GOLD)
	d.snap = false
	for i in places.size():
		if versus or now - seen[i] > 4.0 or (UiNav.device == "mouse" and mouse_on == i):
			continue
		var r: Rect2 = places[i].bottom
		var at := (r.position + pointer[i] / Vector2(256, 192) * r.size) / d.k
		if down[i]:
			d.line(Rect2(at - Vector2(15, 15), Vector2(30, 30)), 15, 3.5, COLOURS[(first + i) % 4], COLOURS[(first + i) % 4])
		d.icon("hand", at + Vector2(5, 18.0 + (2.0 if down[i] else 0.0)), 40)
