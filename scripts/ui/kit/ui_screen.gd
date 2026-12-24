class_name UiScreen
extends Control
## Base of the screens around the main menu: first start, questions, the menu over the game. The main menu extends it too.
## It gives a canvas in units (at least 1280 x 720, any resolution), focus with keyboard, controller and mouse that goes
## around at the ends and is never lost, the shared background and the help bar.
## Nothing here waits for an animation: input always works on the final positions.
##
## Every button and panel is a UiPart: it is drawn once, and movement, fading and glow only change its place and colour. So a
## screen costs almost nothing per frame, and moves smoothly at any frame rate.


var app: Node                       # UiApp
var items: Array[UiItem] = []
var focus := 0
var k := 1.0                        # screen pixels per unit
var V := Vector2(1280, 720)         # size in units
var now := 0.0                      # seconds since the screen opened
var focus_at := -1.0
var title := ""
var wall := true                    # false: what is below stays visible
var prompts: Array = []             # [[button, text key], ...]
var _last_mouse := Vector2(-1, -1)
var back_parts: Array[UiPart] = []      # background: sky, what drifts, the rest
var face_part := UiPart.new()          # title, words and panels, help bar


func _init() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	mouse_filter = Control.MOUSE_FILTER_IGNORE   # UiApp hands over the input
	for what in ["low", "live", "top"]:
		var p := UiPart.new()
		p.draw_it = func(): draw_back(MenuDraw.on(p, k), what)
		add_child(p)
		back_parts.append(p)
	face_part.draw_it = func(): draw_face(MenuDraw.on(face_part, k))
	add_child(face_part)


func _ready() -> void:
	build()
	resized.connect(fit)
	fit()
	focus = first_focus()


static func scale_for(view: Vector2) -> float:
	return maxf(0.1, minf(view.x / MenuDraw.W, view.y / MenuDraw.H))


func fit() -> void:
	k = scale_for(size)
	V = size / k
	if wall:
		MenuBack.prepare(k)
	place()
	face_part.queue_redraw()
	for p in back_parts:
		p.queue_redraw()


## Upper edge of the 720 units high design. Above 0 on screens that are less wide than 16:9.
func y0() -> float:
	return (V.y - MenuDraw.H) / 2.0


# --- For the screens ----------------------------------------------------------------------------

func build() -> void: pass
func place() -> void: pass
func paint(_d: MenuDraw) -> void: pass           # below the buttons
func back() -> void: pass
func opened() -> void: pass                      # shown again after another screen closed
func grab(_e: InputEvent) -> bool: return false  # true: this event was used before it became a menu step


func add(i: UiItem) -> UiItem:
	items.append(i)
	return i


func item(id: String) -> UiItem:
	for i in items:
		if i.id == id:
			return i
	return null


func can_focus(i: UiItem) -> bool:
	return i.rect.has_area()


func first_focus() -> int:
	for n in items.size():
		if can_focus(items[n]):
			return n
	return 0


func focused() -> UiItem:
	return items[focus] if focus >= 0 and focus < items.size() else null


func set_focus(n: int, sound := true) -> void:
	if n == focus or n < 0 or n >= items.size() or not can_focus(items[n]):
		return
	focus = n
	focus_at = now
	if sound:
		UiSound.play("cursor")


func focus_id(id: String) -> void:
	for n in items.size():
		if items[n].id == id:
			set_focus(n, false)


# --- Input --------------------------------------------------------------------------------------

func nav(a: StringName, _repeat := false) -> void:
	match a:
		&"left": set_focus(neighbour(Vector2.LEFT))
		&"right": set_focus(neighbour(Vector2.RIGHT))
		&"up": set_focus(neighbour(Vector2.UP))
		&"down": set_focus(neighbour(Vector2.DOWN))
		&"accept":
			if focused() and can_focus(focused()):       # a hidden button is never pressed
				accept(focused())
		&"back": back()


func accept(i: UiItem) -> void:
	if not i.enabled or not i.press.is_valid():
		i.refused_at = now
		UiSound.play("no")
		return
	i.pressed_at = now
	UiSound.play("decide")
	i.press.call()


## Next button in a direction. At the end it goes around to the other side. Always returns a usable one.
func neighbour(d: Vector2) -> int:
	if focused() == null:
		return focus
	var from := focused().rect
	var best := focus
	var best_score := INF
	var wrap := focus
	var wrap_score := INF
	for n in items.size():
		if n == focus or not can_focus(items[n]):
			continue
		var to := items[n].rect
		var delta := to.get_center() - from.get_center()
		var ahead := delta.dot(d)
		var gap := maxf(maxf(to.position.y - from.end.y, from.position.y - to.end.y), 0.0) if d.x != 0.0 \
			else maxf(maxf(to.position.x - from.end.x, from.position.x - to.end.x), 0.0)
		if d.x != 0.0 and gap > 0.0:
			continue   # left and right only reach buttons on the same line
		if ahead > 1.0 and ahead + gap * 4.0 < best_score:
			best_score = ahead + gap * 4.0
			best = n
		elif ahead < -1.0 and ahead * 10.0 + gap * 4.0 < wrap_score:
			wrap_score = ahead * 10.0 + gap * 4.0
			wrap = n
	return best if best_score < INF else wrap


func item_at(at: Vector2) -> int:
	for n in range(items.size() - 1, -1, -1):
		if can_focus(items[n]) and items[n].rect.grow(6.0).has_point(at):
			return n
	return -1


func mouse_move(px: Vector2) -> void:
	if not px.is_equal_approx(_last_mouse):
		_last_mouse = px
		set_focus(item_at(px / k))


func mouse_down(px: Vector2) -> void:
	var n := item_at(px / k)
	if n >= 0:
		set_focus(n, false)
		accept(items[n])


func mouse_up() -> void: pass


func mouse_wheel(d: int) -> void:
	nav(&"down" if d > 0 else &"up")


# --- Drawing ------------------------------------------------------------------------------------

func _process(delta: float) -> void:
	now += delta
	if visible:
		animate()


## True while the panels and words themselves change every frame.
func lively() -> bool:
	return false


func animate() -> void:
	move_back()
	if now < 0.5 or lively():
		face_part.queue_redraw()
	face_part.watch([UiNav.picture_kind(), size])
	for n in items.size():
		var i := items[n]
		if i.part == null:
			i.part = UiPart.new()
			i.part.draw_it = func(): i.draw(MenuDraw.on(i.part, k), items.find(i) == focus)
			add_child(i.part)
		i.part.visible = can_focus(i)
		i.part.watch([i.rect.size, i.label, i.enabled, n == focus, k])
		var move := i.pose(n == focus, now - focus_at, now)
		i.part.pose((i.rect.position * k).round() + Vector2(move.x, move.y) * k, move.z, 1.0)


func move_back() -> void:
	if wall:
		back_parts[1].queue_redraw()


static func ease_out(x: float) -> float:
	return 1.0 - pow(1.0 - clampf(x, 0.0, 1.0), 3.0)


func draw_back(d: MenuDraw, what: String) -> void:
	if wall:
		MenuBack.draw(d, V, now, what)


func draw_face(d: MenuDraw) -> void:
	if title != "":
		d.text(title, Vector2(MenuDraw.M, y0() + 78), 1.0, MenuDraw.ORANGE, 0, 1)
	paint(d)
	if not prompts.is_empty():
		d.hint(prompts.map(func(p): return [p[0], UiText.t(p[1])]), Vector2(MenuDraw.M, V.y - y0() - 80))


## The whole screen at rest, for the layout tests.
func draw_with(d: MenuDraw) -> void:
	draw_face(d)
	for n in items.size():
		if can_focus(items[n]):
			d.off = items[n].rect.position
			items[n].draw(d, n == focus)
			d.off = Vector2.ZERO
