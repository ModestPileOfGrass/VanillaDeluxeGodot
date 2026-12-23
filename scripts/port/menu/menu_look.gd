class_name MenuLook
extends RefCounted
## The page Deluxe Look: a whole style, or another style for each of its five parts, with a live view of real scenery.
## The styles are the theme files of scripts/core/hd/world/themes. A new file appears here by itself.

const NAMES := {"meadow": "Meadow", "clean": "Clean", "natural": "Natural", "vivid": "Vivid", "golden": "Golden Evening", "mist": "Morning Mist",
	"forest": "Lush Forest", "H_miniature": "Miniature", "I_clay": "Clay", "J_paper": "Papercraft", "K": "Storybook", "L": "Knitted Wool", "M": "Anime Sky"}
const BAND := MenuDraw.BAND_T
const LEFT := 500.0
const AREA := "A01_1"
const CELLS := 46              # columns of the level in the view
const WAIT := 0.12             # seconds without a change before the scenery is built

static var _list: Array[String] = []
static var _whole := {}        # styles that cannot be mixed

var m: Variant                 # the MainMenu this belongs to
var port: SubViewport
var camera: HdCamera
var light: HdLight
var world: HdWorld
var shown := ""                # style of the scenery on the screen
var _task := -1
var _made: HdWorld
var _making := ""
var _asked_at := 0.0
var _course: HdCourse


func _init(menu: Variant) -> void:
	m = menu


# --- Styles -------------------------------------------------------------------------------------

## All styles, in the order of NAMES, new ones at the end.
static func styles() -> Array[String]:
	if _list.is_empty():
		var there := Array(HdTheme.styles())
		for key: String in NAMES:
			for s: String in there:
				if (s == key or (key.length() == 1 and s.begins_with(key + "_"))) and not s in _list:
					_list.append(s)
		for s: String in there:
			if not s in _list:
				_list.append(s)
		for s in _list:
			_whole[s] = s.length() > 1 and s[1] == "_" and s[0] == s[0].to_upper()
	return _list


static func title(style: String) -> String:
	return NAMES.get(style, NAMES.get(style.left(1), style.trim_prefix(style.left(2)).capitalize()) if is_whole(style) else style.capitalize())


## Styles with a builder of their own only exist as a whole.
static func is_whole(style: String) -> bool:
	styles()
	return _whole.get(style, false)


static func parts_styles() -> Array[String]:
	return styles().filter(func(s: String) -> bool: return not is_whole(s))


## "golden, sky=meadow" -> {"": "golden", "sky": "meadow"}
static func read(text: String) -> Dictionary:
	var out := {"": HdTheme.DEFAULT}
	for word in text.split(",", false):
		var w := word.strip_edges().split("=")
		if w[-1] in styles():
			out["" if w.size() == 1 else w[0]] = w[-1]
	return out


static func write(d: Dictionary) -> String:
	var out: String = d[""]
	if not is_whole(d[""]):
		for part in HdTheme.PARTS:
			if d.get(part, d[""]) != d[""]:
				out += ", %s=%s" % [part, d[part]]
	return out


## What an option row shows: the name, and that parts of it were changed.
static func word(text: String) -> String:
	var d := read(text)
	return title(d[""]) + (" + Mix" if d.size() > 1 and write(d).contains("=") else "")


# --- Page ---------------------------------------------------------------------------------------

func fill() -> void:
	m._header = UiText.t("look.title")
	var d0 := read(CoreOptions.deluxe_style())
	var whole := is_whole(d0[""])
	m.row = clampi(m.row, 0, HdTheme.PARTS.size())
	m._p(Rect2(m.M, BAND - 8, LEFT, 350), 1, "", func(d: MenuDraw): m._draw_panel(d, LEFT, 6, 0)).sig = "panel"
	for i in HdTheme.PARTS.size() + 1:
		var part: String = "" if i == 0 else HdTheme.PARTS[i - 1]
		var on: bool = i == m.row
		var usable := i == 0 or not whole
		var name := title(d0.get(part, d0[""]))
		var piece: Dictionary = m._p(Rect2(m.M + 14, BAND + 4 + i * 56, LEFT - 28, 60), 1, "pop" if on else "", _row.bind(i, name, on, usable), Callable(), func(): m._hover(i), "look%d%s" % [i, name] if on else "")
		piece.sig = [i, name, on, usable]
		piece.act = func():
			m.row = i
			_change(-1 if m._last_mouse.x / m.k - piece.r.position.x < 300.0 else 1)
	var x: float = m.M + LEFT + 34
	var w: float = m.V.x - m.M - x
	m._p(Rect2(x, BAND - 8, w, 350), 2, "", _view.bind(w)).live = true
	m._note(UiText.t("look.whole" if whole and m.row > 0 else ("look.style.help" if m.row == 0 else "look.part.help")))
	m._hints = [["updown", "menu.setting"], ["sides", "change"], ["alt", "look.reset"]]
	want()


func _row(d: MenuDraw, i: int, name: String, on: bool, usable: bool) -> void:
	var w := LEFT - 28
	m._row_back(d, on, usable, w)
	d.text(UiText.t("look.style" if i == 0 else "look." + HdTheme.PARTS[i - 1]), Vector2(24, 30), 0.42, MenuDraw.WHITE2 if usable else MenuDraw.GREY, 0, 1, 130)
	var c := 306.0
	if usable:
		for s: float in [-1.0, 1.0]:
			d.triangle(Vector2(c + s * 142, 30), 9, Vector2(s, 0), MenuDraw.YELLOW if on else Color(1, 1, 1, 0.75), MenuDraw.LINE)
	d.text(name, Vector2(c, 30), 0.4, (MenuDraw.GOLD if on else MenuDraw.WHITE2) if usable else MenuDraw.GREY, 1, 1, 250)


func _view(d: MenuDraw, w: float) -> void:
	var r := Rect2(0, 0, w, 350)
	d.card(r, 26)
	var inner := r.grow(-10)
	if port and world:
		d.image(port.get_texture(), inner)
	else:
		d.fill(inner, 16, [[0.0, Color8(40, 66, 138)], [1.0, Color8(22, 34, 82)]])
	d.line(r, 26, 10, Color.WHITE, Color8(222, 232, 246))
	d.line(inner, 16, 2, Color(0, 0.1, 0.3, 0.35), Color(0, 0.1, 0.3, 0.12))
	if shown != CoreOptions.deluxe_style():       # still being built
		d.plate(Rect2(w / 2.0 - 70, 150, 140, 50), MenuDraw.DARK, 0.75)
		for n in 3:
			d.circle(Vector2(w / 2.0 - 34 + n * 34, 178 - 9.0 * maxf(0.0, sin(m.now * 6.0 - n * 0.8))), 7, MenuDraw.YELLOW)


# --- Input --------------------------------------------------------------------------------------

func nav(a: StringName) -> void:
	match a:
		&"up", &"down":
			m.row = posmod(m.row + (1 if a == &"down" else -1), HdTheme.PARTS.size() + 1)
			m._moved()
		&"left": _change(-1)
		&"right", &"accept": _change(1)
		&"alt": _reset()


func _change(step: int) -> void:
	var d := read(CoreOptions.deluxe_style())
	if m.row == 0:
		d = {"": styles()[posmod(styles().find(d[""]) + step, styles().size())]}
	elif is_whole(d[""]):
		UiSound.play("no")
		return
	else:
		var part: String = HdTheme.PARTS[m.row - 1]
		var list := parts_styles()
		d[part] = list[posmod(list.find(d.get(part, d[""])) + step, list.size())]
	_store(write(d))


func _reset() -> void:
	var d := read(CoreOptions.deluxe_style())
	_store(d[""] if write(d) != d[""] else HdTheme.DEFAULT)


func _store(text: String) -> void:
	CoreOptions.set_deluxe_style(text)
	m._moved()


# --- The live view ------------------------------------------------------------------------------

## Asks for the scenery of the style that is set now.
func want() -> void:
	_asked_at = m.now
	if port == null and RomStore.is_ready() and DisplayServer.get_name() != "headless":
		port = SubViewport.new()
		port.own_world_3d = true
		port.render_target_update_mode = SubViewport.UPDATE_ALWAYS
		m.add_child(port)
		camera = HdCamera.new()
		light = HdLight.new()
		port.add_child(camera)
		port.add_child(light)
		light.set_quality(port, CoreOptions.deluxe_quality())
		camera.make_current()
	if port:
		port.render_target_update_mode = SubViewport.UPDATE_ALWAYS


func leave() -> void:
	if port:
		port.render_target_update_mode = SubViewport.UPDATE_DISABLED
	light_off(false)


func light_off(on: bool) -> void:
	if light:
		light.show_finish(on)


## Every drawn frame while the page is open.
func animate() -> void:
	if port == null:
		return
	light_off(true)
	var w: float = m.V.x - 2.0 * m.M - LEFT - 34 - 20
	var size := Vector2i(roundi(w * m.k), roundi(330 * m.k))
	if port.size != size:
		port.size = size
	if _task >= 0 and WorkerThreadPool.is_task_completed(_task):
		WorkerThreadPool.wait_for_task_completion(_task)
		_task = -1
		_show()
	if _task < 0 and shown != CoreOptions.deluxe_style() and m.now - _asked_at >= (WAIT if world else 0.0):
		_make(CoreOptions.deluxe_style())
	if world:
		var high := 176.0
		var wide := high * size.x / size.y
		var zone: Rect2i = _course.views[0]
		var pan := 60.0 + 60.0 * sin(m.now * 0.16 - 1.2)
		var at := Vector2(zone.position.x + 24.0 + pan + wide / 2.0, zone.end.y - high / 2.0)
		camera.position = Vector3(at.x, -at.y, HdCamera.distance_for(high))
		camera.near = camera.position.z - HdCamera.NEAR_ROOM
		world.look_at_view(camera.position, m.now)
		if world.background and world.background._sky:
			world.background._sky.position.z = -camera.position.z * 20.0


func _make(style: String) -> void:
	RomStore.level_table("unt", 0)      # reads its table now, so the thread only looks things up
	HdTheme.low_detail = CoreOptions.deluxe_quality() == 0
	_making = style
	_task = WorkerThreadPool.add_task(func() -> void:
		if _course == null:
			_course = _piece()
		_made = null
		if _course:
			var w := StyleWorld.make(read(style)[""])
			w.open(_course, style)
			_made = w)


## The first columns of World 1-1: enough for the view, and built in a moment.
static func _piece() -> HdCourse:
	var c := HdCourse.open(AREA, RomStore.get_file, RomStore.level_table)
	if c == null or c.views.is_empty():
		return null
	var from := c.views[0].position.x / 16
	for cell: Vector2i in c.cells.keys():
		if cell.x < from - 4 or cell.x > from + CELLS:
			c.cells.erase(cell)
	c.views = [Rect2i(c.views[0].position, Vector2i(CELLS * 16, c.views[0].size.y))]
	return c


func _show() -> void:
	shown = _making
	if _made == null:
		return
	if world:
		world.queue_free()
	world = _made
	_made = null
	port.add_child(world)
	for n: VisualInstance3D in world.find_children("*", "VisualInstance3D", true, false):
		n.layers = HdLight.SCENERY
	light.set_theme(world.look)


func close() -> void:
	if _task >= 0:
		WorkerThreadPool.wait_for_task_completion(_task)
		_task = -1
	if _made:
		_made.free()
		_made = null
