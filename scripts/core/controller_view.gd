class_name CoreControllerView
extends Control
## Live picture of one device, made of plain shapes: buttons light up, sticks and triggers move.
## Colours and font come from the theme, so any theme can restyle it. Theme type "CoreControllerView", colours: body,
## line, idle, knob, lit, mark, text. Without them the colours of Label and Button are used.

const SIZE := Vector2(100, 66)   # all positions below are in this space
## The large parts per kind: left stick, D-pad, right stick, middle of the face buttons.
const PLACES := {
	CoreNames.XBOX: [Vector2(25, 27), Vector2(37, 43), Vector2(63, 43), Vector2(75, 27)],
	CoreNames.SWITCH: [Vector2(25, 27), Vector2(37, 43), Vector2(63, 43), Vector2(75, 27)],
	CoreNames.PLAYSTATION: [Vector2(37, 43), Vector2(24, 28), Vector2(63, 43), Vector2(76, 28)],
	CoreNames.GENERIC: [Vector2(37, 43), Vector2(24, 28), Vector2(63, 43), Vector2(76, 28)],
	CoreNames.ADAPTER: [Vector2(24, 28), Vector2(37, 45), Vector2(63, 45), Vector2(75, 28)],
	CoreNames.GC_PAD: [Vector2(24, 28), Vector2(37, 45), Vector2(63, 45), Vector2(75, 28)],
}
const FACE := {"b0": Vector2(0, 7), "b1": Vector2(7, 0), "b2": Vector2(-7, 0), "b3": Vector2(0, -7)}
## GameCube: place and radius of A, B, X, Y, by the names in CoreNames.
const GC_FACE := {"A": [Vector2(0, 0), 5.5], "B": [Vector2(-8.5, 4.5), 3.2], "X": [Vector2(8.5, -1), 3.2], "Y": [Vector2(-2, -9), 3.2]}

var device: CoreDevice
var marked: Array = []   # codes of the action that is selected in the list, drawn with a ring


func _process(_delta: float) -> void:
	if is_visible_in_tree():
		queue_redraw()


func _colour(item: String, fallback: String, type: String, alpha := 1.0) -> Color:
	if has_theme_color(item, &"CoreControllerView"):
		return get_theme_color(item, &"CoreControllerView")
	var c := get_theme_color(fallback, type)
	return Color(c, c.a * alpha)


func _draw() -> void:
	if device == null:
		return
	var k := minf(size.x / SIZE.x, size.y / SIZE.y)
	draw_set_transform((size - SIZE * k) / 2.0, 0.0, Vector2(k, k))
	if device.kind == CoreNames.KEYBOARD:
		_draw_keys()
	else:
		_draw_pad()


func _draw_pad() -> void:
	var gc := device.kind in [CoreNames.ADAPTER, CoreNames.GC_PAD]
	var at: Array = PLACES.get(device.kind, PLACES[CoreNames.GENERIC])
	var body := _colour("body", "font_color", "Label", 0.12)
	# One outline, so that a see-through colour does not add up where the parts meet.
	var shape := PackedVector2Array()
	for part: Array in [[Vector2(20, 24), 14.0, PI, 1.5 * PI], [Vector2(80, 24), 14.0, 1.5 * PI, TAU], [Vector2(83, 48), 13.0, 0.0, 0.75 * PI],
			[Vector2(17, 48), 13.0, 0.25 * PI, PI]]:
		for i in 13:
			shape.append(part[0] + Vector2.from_angle(lerpf(part[2], part[3], i / 12.0)) * part[1])
	draw_colored_polygon(shape, body)
	shape.append(shape[0])
	draw_polyline(shape, _colour("line", "font_color", "Label", 0.6), 0.5, true)

	_trigger("a4+", Rect2(14, 0, 18, 6))
	_trigger("a5+", Rect2(68, 0, 18, 6))
	if gc:
		var right_bumper := "b9" if device.kind == CoreNames.ADAPTER else "b10"
		_box(right_bumper, Rect2(70, 8, 16, 3))
	else:
		_box("b9", Rect2(14, 7.5, 18, 3.5))
		_box("b10", Rect2(68, 7.5, 18, 3.5))

	_stick(at[0], 0, 7.5, "b7" if not gc else "")
	_stick(at[2], 2, 5.5 if gc else 7.5, "b8" if not gc else "")
	var pad := ["b7", "b6", "b4", "b5"] if device.kind == CoreNames.ADAPTER else ["b11", "b12", "b13", "b14"]
	for i in 4:
		var d: Vector2 = [Vector2.UP, Vector2.DOWN, Vector2.LEFT, Vector2.RIGHT][i]
		_box(pad[i], Rect2(at[1] + d * 4.0 - Vector2(2, 2), Vector2(4, 4)), false)

	if gc:
		for code: String in ["b0", "b1", "b2", "b3"]:
			var part: Array = GC_FACE[CoreNames.code_name(device.kind, code)]
			_round(code, at[3] + part[0], part[1])
		_round("b8" if device.kind == CoreNames.ADAPTER else "b6", Vector2(50, 28), 2.4, false)
	else:
		for code: String in FACE:
			_round(code, at[3] + FACE[code], 3.6)
		_round("b4", Vector2(43, 25), 2.0, false)
		_round("b6", Vector2(57, 25), 2.0, false)
		_round("b5", Vector2(50, 19), 2.6, false)


## Every bound key as a small key cap with its action below it.
func _draw_keys() -> void:
	var columns := 5
	var cell := Vector2(SIZE.x / columns, SIZE.y / 3.0)
	for i in CoreNames.LIST_ORDER.size():
		var action := CoreNames.LIST_ORDER[i]
		var corner := Vector2(i % columns, i / columns) * cell + Vector2(1, 2)
		for slot in CoreProfile.SLOTS:
			var code := device.profile.binding(action, slot)
			var r := Rect2(corner + Vector2(slot * (cell.x - 2) / 2.0, 0), Vector2((cell.x - 3) / 2.0, 9))
			_box(code, r, true) if code != "" else draw_rect(r, _colour("line", "font_color", "Label", 0.25), false, 0.3)
		_text(tr(CoreNames.ACTION_NAMES[action]).get_slice(" (", 0), Rect2(corner + Vector2(0, 9.5), Vector2(cell.x - 2, 5)), 3.0)


# ---------------------------------------------------------------- parts
func _fill(code: String) -> Color:
	if device.value(code) > 0.5:
		return _colour("lit", "font_focus_color", "Button")
	return _colour("idle", "font_color", "Label", 0.2)


func _text_colour(code: String) -> Color:
	var c := _colour("text", "font_color", "Label")
	return c if device.value(code) <= 0.5 else Color(c.inverted(), 1.0)


func _round(code: String, at: Vector2, radius: float, named := true) -> void:
	draw_circle(at, radius, _fill(code), true, -1.0, true)
	draw_circle(at, radius, _colour("line", "font_color", "Label", 0.6), false, 0.4, true)
	if code in marked:
		draw_circle(at, radius + 1.0, _colour("mark", "font_hover_color", "Button"), false, 0.7, true)
	if named:
		_text(CoreNames.code_name(device.kind, code), Rect2(at - Vector2(radius, radius), Vector2(radius, radius) * 2.0), 3.4, _text_colour(code))
	else:
		_text(CoreNames.code_name(device.kind, code), Rect2(at + Vector2(-7, radius + 0.5), Vector2(14, 3.5)), 2.8)


func _box(code: String, r: Rect2, named := true) -> void:
	draw_rect(r, _fill(code))
	draw_rect(r, _colour("line", "font_color", "Label", 0.6), false, 0.4)
	if code in marked:
		draw_rect(r.grow(0.8), _colour("mark", "font_hover_color", "Button"), false, 0.7)
	if named:
		_text(CoreNames.code_name(device.kind, code), r, 3.0, _text_colour(code))


func _trigger(code: String, r: Rect2) -> void:
	draw_rect(r, _colour("idle", "font_color", "Label", 0.2))
	draw_rect(Rect2(r.position, Vector2(r.size.x * device.value(code), r.size.y)), _colour("lit", "font_focus_color", "Button"))
	_outline(code, r)
	var beside := Vector2(-10, 0) if r.position.x < SIZE.x / 2.0 else Vector2(r.size.x + 1, 0)
	_text(CoreNames.code_name(device.kind, code), Rect2(r.position + beside, Vector2(9, r.size.y)), 3.4)


func _outline(code: String, r: Rect2) -> void:
	draw_rect(r, _colour("line", "font_color", "Label", 0.6), false, 0.4)
	if code in marked:
		draw_rect(r.grow(0.8), _colour("mark", "font_hover_color", "Button"), false, 0.7)


## The knob moves with the stick. The thin circle is the deadzone.
func _stick(at: Vector2, first_axis: int, radius: float, click: String) -> void:
	var line := _colour("line", "font_color", "Label", 0.6)
	var place := Vector2(device.axis(first_axis), device.axis(first_axis + 1)).limit_length(1.0)
	draw_circle(at, radius, _colour("idle", "font_color", "Label", 0.2), true, -1.0, true)
	draw_circle(at, radius, line, false, 0.4, true)
	draw_circle(at, radius * device.profile.deadzone, Color(line, line.a * 0.5), false, 0.25, true)
	var knob := _colour("knob", "font_color", "Label", 0.45)
	if place.length() >= device.profile.deadzone or click != "" and device.value(click) > 0.5:
		knob = _colour("lit", "font_focus_color", "Button")
	draw_circle(at + place * radius * 0.6, radius * 0.5, knob, true, -1.0, true)
	for i in 4:
		if "a%d%s" % [first_axis + int(i / 2.0), "-+"[i % 2]] in marked:
			var d: Vector2 = [Vector2.LEFT, Vector2.RIGHT, Vector2.UP, Vector2.DOWN][i]
			draw_arc(at, radius + 1.0, d.angle() - 0.6, d.angle() + 0.6, 12, _colour("mark", "font_hover_color", "Button"), 0.9, true)
	if click != "" and click in marked:
		draw_circle(at, radius + 1.0, _colour("mark", "font_hover_color", "Button"), false, 0.7, true)


## Text is drawn at the real screen size, so it is sharp at any resolution. It gets smaller if it does not fit.
func _text(text: String, r: Rect2, height: float, colour := _colour("text", "font_color", "Label")) -> void:
	var font := get_theme_font("font", "Label")
	var k := minf(size.x / SIZE.x, size.y / SIZE.y)
	var px := maxi(int(height * k), 1)
	var width := font.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, px).x
	if width > r.size.x * k * 0.92:
		px = maxi(int(px * r.size.x * k * 0.92 / width), 1)
	width = font.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, px).x
	var origin := (size - SIZE * k) / 2.0 + r.get_center() * k
	draw_set_transform(Vector2.ZERO)
	draw_string(font, (origin + Vector2(-width / 2.0, (font.get_ascent(px) - font.get_descent(px)) / 2.0)).round(), text,
		HORIZONTAL_ALIGNMENT_LEFT, -1, px, colour)
	draw_set_transform((size - SIZE * k) / 2.0, 0.0, Vector2(k, k))
