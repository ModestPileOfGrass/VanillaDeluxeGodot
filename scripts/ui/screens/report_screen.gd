class_name ReportScreen
extends UiScreen
## "Report a Bug", at any time with F1 and in the menus. The player types a sentence, or nothing, and presses Send. A picture of
## the moment, the place in the game and the log go with it (BugReport). Everything works with a controller, too.

const SC := 0.42
const ROW := 38.0
const MOST := 600
const W := 940.0

var shot: Image
var text := ""
var place_now := ""            # taken when it was opened: while the player types the game stands still
var _small: Texture2D


static func make(picture: Image, where: String) -> ReportScreen:
	var s := ReportScreen.new()
	s.shot = picture
	s.place_now = where
	return s


func build() -> void:
	wall = false
	if shot:
		_small = ImageTexture.create_from_image(shot)
	add(UiItem.make("send", UiText.t("bug.send"), Color8(70, 180, 40), _send))
	add(UiItem.make("cancel", UiText.t("bug.cancel"), Color8(90, 90, 100), back))
	prompts = [["sides", "select"], ["accept", "ok"], ["back", "bug.cancel"]]


func _box() -> Rect2:
	return Rect2((V.x - W) / 2.0, V.y / 2.0 - 270.0, W, 540)


func place() -> void:
	var b := _box()
	items[0].rect = Rect2(V.x / 2.0 - 330, b.end.y - 90, 310, 60)
	items[1].rect = Rect2(V.x / 2.0 + 20, b.end.y - 90, 310, 60)


func paint(d: MenuDraw) -> void:
	d.rect(Rect2(Vector2.ZERO, V), Color(0, 0.02, 0.08, 0.6 * ease_out(now / 0.16)))
	var b := _box()
	d.card(b.grow(8), 36)
	d.fill(b, 28, [[0.0, Color8(40, 66, 138)], [1.0, Color8(22, 34, 82)]])
	d.line(b, 28, 1.5, Color8(12, 18, 50), Color8(12, 18, 50))
	d.text(UiText.t("bug.title"), Vector2(V.x / 2.0, b.position.y + 50), 0.72, MenuDraw.ORANGE, 1, 1)
	var wide := W - 80.0 - (330.0 if _small else 0.0)
	var f := Rect2(b.position.x + 40, b.position.y + 96, wide, 238)
	d.fill(f, 16, [[0.0, Color8(12, 18, 50)], [1.0, Color8(18, 26, 66)]])
	d.line(f, 16, 2.0, MenuDraw.YELLOW, MenuDraw.YELLOW)
	var lines := MenuDraw.lines_of(text + "_", SC, wide - 36.0)
	if text == "":
		d.text_box(UiText.t("bug.hint"), f.position + Vector2(18, 16), SC, wide - 36.0, ROW, MenuDraw.WHITE2)
	else:
		d.text_box("\n".join(lines.slice(maxi(0, lines.size() - 5))), f.position + Vector2(18, 16), SC, wide - 36.0, ROW, MenuDraw.WHITE2)
	if _small:
		var h := 310.0 * _small.get_height() / _small.get_width()
		d.image(_small, Rect2(b.end.x - 350, f.position.y + (238.0 - h) / 2.0, 310, h))
	d.text_box(UiText.t("bug.what"), Vector2(V.x / 2.0, b.position.y + 350), 0.32, W - 90.0, 30, MenuDraw.WHITE2, 1)


## What is typed goes into the text. Enter sends, Esc closes, the arrow keys and controllers move between the buttons.
func grab(e: InputEvent) -> bool:
	var k_ := e as InputEventKey
	if k_ == null:
		return false
	if k_.ctrl_pressed and not k_.alt_pressed and k_.keycode == KEY_V:
		if k_.pressed:
			_type(DisplayServer.clipboard_get())
		return true
	if k_.physical_keycode == KEY_BACKSPACE:
		if k_.pressed and text != "":
			text = text.left(-1)
			face_part.queue_redraw()
		return true
	if k_.pressed and k_.unicode >= 32:
		_type(char(k_.unicode))
		return true
	return not k_.pressed and k_.keycode >= 32 and k_.keycode < KEY_SPECIAL


func _type(more: String) -> void:
	text = (text + more.replace("\r", "").replace("\n", " ").replace("\t", " ")).left(MOST)
	face_part.queue_redraw()


func _send() -> void:
	var a: UiApp = app
	a.bug.send(text.strip_edges(), shot, place_now)
	a.pop()
	a.toast(UiText.t("bug.thanks"))


func back() -> void:
	UiSound.play("back")
	app.pop()
