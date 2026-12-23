class_name CoreView
extends Control
## Shows the core's picture and turns the mouse into the stylus.
##
## Today a step gives two finished DS screens. When the core also sends layers (docs/CORE_INTERFACE.md, get_draw_list),
## push_layers() keeps the last two steps and blend() gives the positions in between. That is the place to draw movement
## at any frame rate and to show more than 256 pixels of width (logical_size).

const DS := Vector2(256, 192)
const GAP := 8.0   # between the two screens, in DS pixels

var logical_size := DS          # size of the main picture in DS pixels, wider when the layers allow it
var layout := CoreOptions.Layout.MAIN
var sharp := true
var other_screen := false       # one-screen layout: show the screen without the action
var top_is_main := true
var _textures: Array[ImageTexture] = [null, null]
var _clean: ClassicView         # the Smooth and Redrawn looks, made when first needed
var _touch := Vector2i(-1, -1)
var _touching := false
var _touch_used := true         # false: this press was not part of a game step yet
var _before := {}               # layers of the step before the last one
var _now := {}


func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	resized.connect(queue_redraw)


# ---------------------------------------------------------------- picture
## lists: the core's lists of this step when somebody has read them already. The core sends every texture only until lists with it
## were read, so whoever reads them a second time takes textures away from the Deluxe scene.
func show_screens(core: RefCounted, lists := {}) -> void:
	top_is_main = core.get_info().top_is_main
	for screen: int in screens_shown():
		var bytes: PackedByteArray = core.get_screen(screen)
		if bytes.is_empty():
			continue
		var image := Image.create_from_data(int(DS.x), int(DS.y), false, Image.FORMAT_RGBA8, bytes)
		if _textures[screen] == null:
			_textures[screen] = ImageTexture.create_from_image(image)
		else:
			_textures[screen].update(image)
	_show_clean(core, lists)
	queue_redraw()


## Smooth and Redrawn: the main picture again, from its parts. Where that is not possible the DS picture below stays.
func _show_clean(core: RefCounted, lists: Dictionary) -> void:
	var look := CoreOptions.classic_look()
	var on_show := look > 0 and ClassicDraw.available()
	if on_show and _clean == null:
		_clean = ClassicView.new()
		add_child(_clean)
	if _clean:
		var main := 0 if top_is_main else 1
		var rects := rects_for(size, layout, screens_shown(), sharp, logical_size)
		if not on_show: _clean.rest()
		_clean.visible = on_show and rects.has(main) and _clean.show_frame(lists if not lists.is_empty() else core.get_lists(), look, rects[main])


## Which screens are on show: 0 = top, 1 = bottom.
## GUESS: the action is on the screen that the main 2D engine draws. It also draws the 3D picture.
func screens_shown() -> Array:
	match layout:
		CoreOptions.Layout.TOP: return [0]
		CoreOptions.Layout.BOTTOM: return [1]
		CoreOptions.Layout.MAIN: return [0 if top_is_main != other_screen else 1]
	return [0, 1]


func _draw() -> void:
	draw_rect(Rect2(Vector2.ZERO, size), Color.BLACK)   # around the DS screens
	var rects := rects_for(size, layout, screens_shown(), sharp, logical_size)
	for screen: int in rects:
		if _textures[screen]:
			var r: Rect2 = rects[screen]
			var whole := is_equal_approx(r.size.y / DS.y, roundf(r.size.y / DS.y))
			RenderingServer.canvas_item_set_default_texture_filter(get_canvas_item(),
				RenderingServer.CANVAS_ITEM_TEXTURE_FILTER_NEAREST if whole else RenderingServer.CANVAS_ITEM_TEXTURE_FILTER_LINEAR)
			draw_texture_rect(_textures[screen], r, false)


## Where each screen goes: {screen: Rect2}. Centred, as large as possible.
static func rects_for(area: Vector2, how: int, screens: Array, whole_scales: bool, main_size := DS) -> Dictionary:
	var total := main_size
	var step := Vector2.ZERO
	if screens.size() == 2:
		step = Vector2(0, DS.y + GAP) if how == CoreOptions.Layout.BOTH_VERTICAL else Vector2(DS.x + GAP, 0)
		total = DS + step
	var k := minf(area.x / total.x, area.y / total.y)
	if whole_scales and k >= 1.0:
		k = floorf(k)
	var origin := ((area - total * k) / 2.0).floor()
	var out := {}
	for i in screens.size():
		out[screens[i]] = Rect2(origin + step * k * i, (main_size if screens.size() == 1 else DS) * k)
	return out


# ---------------------------------------------------------------- stylus
## The stylus for this step, x below 0 when it is not down. A click shorter than one step still counts once.
func take_touch() -> Vector2i:
	if not _touching and _touch_used:
		return Vector2i(-1, -1)
	_touch_used = true
	return _touch


func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT:
		if event.pressed:
			var p := touch_point(_bottom_rect(), event.position, false)
			if p.x >= 0:
				_touch = p
				_touching = true
				_touch_used = false
				accept_event()
		else:
			_touching = false
	elif event is InputEventMouseMotion and _touching:
		_touch = touch_point(_bottom_rect(), event.position, true)


func release_touch() -> void:
	_touching = false
	_touch_used = true


func _bottom_rect() -> Rect2:
	return rects_for(size, layout, screens_shown(), sharp, logical_size).get(1, Rect2())


## Window position to DS position. A drag that leaves the screen stays at its edge, a new press outside does nothing.
static func touch_point(screen: Rect2, at: Vector2, drag: bool) -> Vector2i:
	if screen.size.x <= 0.0 or not drag and not screen.has_point(at):
		return Vector2i(-1, -1)
	return Vector2i(((at - screen.position) / screen.size * DS).floor().clamp(Vector2.ZERO, DS - Vector2.ONE))


# ---------------------------------------------------------------- layers, for when the core sends them
func push_layers(layers: Dictionary) -> void:
	_before = _now
	_now = layers


## Positions between the last two steps. alpha 0 = the step before, 1 = the newest one.
func blend(kind: String, alpha: float) -> Array:
	return blend_items(_before.get(kind, []), _now.get(kind, []), alpha)


## Items are dictionaries with id and pos. New items and items marked cut are not blended.
static func blend_items(before: Array, now: Array, alpha: float) -> Array:
	var old := {}
	for item: Dictionary in before:
		old[item.id] = item
	var out := []
	for item: Dictionary in now:
		if old.has(item.id) and not item.get("cut", false):
			item = item.duplicate()
			item.pos = old[item.id].pos.lerp(item.pos, alpha)
		out.append(item)
	return out
