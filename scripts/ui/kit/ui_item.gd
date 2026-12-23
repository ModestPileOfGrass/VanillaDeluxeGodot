class_name UiItem
extends RefCounted
## One button of a kit screen. It knows how to draw itself; the screen decides which one has the focus.

const WHITE := Color8(255, 255, 255)
const YELLOW := Color8(255, 255, 0)
const GREY := Color8(150, 150, 150)

var id := ""
var rect := Rect2()           # units, without the yellow frame
var label := ""
var color := Color8(70, 180, 40)
var enabled := true
var scale := 0.5
var press := Callable()
var pressed_at := -10.0       # screen time of the last press
var refused_at := -10.0
var part: UiPart


static func make(item_id: String, text: String, tint: Color, on_press := Callable()) -> UiItem:
	var i := UiItem.new()
	i.id = item_id
	i.label = text
	i.color = tint
	i.press = on_press
	return i


## Draws the button at rest, with (0, 0) at its corner.
func draw(d: MenuDraw, focused: bool) -> void:
	d.button(label, color, Rect2(Vector2.ZERO, rect.size), focused, scale, "", enabled)


## Movement (x, y in units) and brightness (z). `since`: seconds since the focus came here. `now`: screen time.
func pose(focused: bool, since: float, now: float) -> Vector3:
	var out := Vector3(0, 0, 1)
	if focused:
		out.z += 0.06 * (0.5 + 0.5 * sin(now * 3.5))
		if since < 0.3:
			out.y -= 4.0 * sin(PI * since / 0.3)
			out.z += 0.18 * (1.0 - since / 0.3)
	if now - pressed_at < 0.16:
		out.y += 4.0 * sin(PI * (now - pressed_at) / 0.16)
	if now - refused_at < 0.3:
		out.x += sin((now - refused_at) * 60.0) * 5.0 * (1.0 - (now - refused_at) / 0.3)
	return out
