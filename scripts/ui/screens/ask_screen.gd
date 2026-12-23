class_name AskScreen
extends UiScreen
## A question with Yes and No, a message with OK, or a message with buttons of its own. The screen below stays visible.

const SC := 0.42
const ROW := 42.0
const W := 760.0

var text := ""
var head := ""
var choices: Array = []        # [[label, colour, what it does], ...]
var safe := 0                  # the choice that has the focus first, and that Back uses


static func ask(question: String, on_yes: Callable) -> AskScreen:
	return choose(question, [[UiText.t("yes"), Color8(70, 180, 40), on_yes], [UiText.t("no"), Color8(210, 50, 45), Callable()]], 1)


static func tell(message: String) -> AskScreen:
	return choose(message, [[UiText.t("ok"), Color8(70, 180, 40), Callable()]])


static func choose(message: String, list: Array, safe_choice := 0, heading := "") -> AskScreen:
	var s := AskScreen.new()
	s.text = message
	s.choices = list
	s.safe = safe_choice
	s.head = heading
	return s


func build() -> void:
	wall = false
	for n in choices.size():
		var c: Array = choices[n]
		add(UiItem.make("choice%d" % n, c[0], c[1], func():
			app.pop()
			if c[2].is_valid():
				c[2].call()))


func first_focus() -> int:
	return safe


func _box() -> Rect2:
	var h := MenuDraw.lines_of(text, SC, W - 100.0).size() * ROW + 168.0 + (62.0 if head != "" else 0.0)
	return Rect2((V.x - W) / 2.0, (V.y - h) / 2.0, W, h)


func place() -> void:
	var b := _box()
	var w := 0.0
	for i in items:
		w = maxf(w, MenuDraw.text_w(i.label, i.scale) + 70.0)
	w = clampf(w, 190.0, (W - 80.0) / items.size() - 30.0)
	for n in items.size():
		items[n].rect = Rect2(V.x / 2.0 + (n - (items.size() - 1) / 2.0) * (w + 36.0) - w / 2.0, b.end.y - 92.0, w, 58)


func paint(d: MenuDraw) -> void:
	var e := ease_out(now / 0.16)
	d.rect(Rect2(Vector2.ZERO, V), Color(0, 0.02, 0.08, 0.55 * e))
	var b := _box()
	d.card(b.grow(8), 36)
	d.fill(b, 28, [[0.0, Color8(40, 66, 138)], [1.0, Color8(22, 34, 82)]])
	d.line(b, 28, 1.5, Color8(12, 18, 50), Color8(12, 18, 50))
	var y := b.position.y + 34.0
	if head != "":
		d.text(head, Vector2(V.x / 2.0, y + 22.0), 0.62, MenuDraw.ORANGE, 1, 1, W - 80.0)
		y += 62.0
	d.text_box(text, Vector2(V.x / 2.0, y), SC, W - 100.0, ROW, MenuDraw.WHITE2, 1)


func back() -> void:
	UiSound.play("back")
	var c: Array = choices[safe]
	app.pop()
	if c[2].is_valid():
		c[2].call()
