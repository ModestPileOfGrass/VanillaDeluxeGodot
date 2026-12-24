class_name FirstStart
extends UiScreen
## First start, one screen with two steps: 1. the player's DS game, 2. the player's Wii U files (not needed, also in
## Options). Both can be chosen or dropped on the window. Plain words for a wrong file. Then on to the game.
## Opened from Options (can_leave) it only asks for the DS game.

enum { ASK, CHECK, WRONG, READY }

const CARD := Vector2(570, 330)
const BAD := [Color8(255, 190, 170), Color8(255, 90, 60)]

var state := ASK                    # step 1
var message := ""
var maybe: Dictionary = {}          # the right game, but changed. May be used anyway
var can_leave := false              # opened from Options: Back is possible
var wiiu := ASK                     # step 2
var wiiu_message := ""
var _resting := false               # reading: nobody has chosen a button yet
var _work: Thread
var _result: Dictionary = {}
var _ready_at := 0.0


func build() -> void:
	title = UiText.t("start.title")
	add(UiItem.make("choose", UiText.t("start.choose"), Color8(70, 180, 40), choose))
	add(UiItem.make("use", UiText.t("start.use"), Color8(40, 120, 220), use_anyway))
	add(UiItem.make("folder", UiText.t("start.folder"), Color8(40, 120, 220), func(): app.pick_file("wii", take_wiiu)))
	add(UiItem.make("zip", UiText.t("start.zip"), Color8(40, 120, 220), func(): app.pick_file("zip", take_wiiu)))
	add(UiItem.make("stop", UiText.t("wiiu.cancel"), Color8(90, 90, 100), WiiUFiles.cancel))
	add(UiItem.make("play", UiText.t("start.play"), Color8(70, 180, 40), func(): app.rom_ready()))
	add(UiItem.make("quit", UiText.t("back" if can_leave else "quit"), Color8(90, 90, 100), leave))
	for id in ["choose", "use", "folder", "zip", "stop"]:
		item(id).scale = 0.44
	prompts = [["sides", "select"], ["accept", "ok"]]
	if not can_leave and WiiUFiles.root() != "":
		wiiu = READY
		wiiu_message = UiText.t("start.wiiu.kept")


## Left edge of a step's card. From Options there is only one, in the middle.
func _card(n: int) -> Rect2:
	var x := V.x / 2.0 - CARD.x / 2.0 if can_leave else V.x / 2.0 + (-CARD.x - 15.0 if n == 0 else 15.0)
	return Rect2(Vector2(x, y0() + 164), CARD)


func place() -> void:
	for i in items:
		i.rect = Rect2()
	var a := _card(0)
	var y := a.end.y - 74
	if state == WRONG and not maybe.is_empty():
		item("choose").rect = Rect2(a.position.x + 24, y, 255, 54)
		item("use").rect = Rect2(a.end.x - 279, y, 255, 54)
	elif state != CHECK and not (state == READY and can_leave):
		item("choose").rect = Rect2(a.position.x + CARD.x / 2.0 - 140, y, 280, 54)
	item("choose").label = UiText.t("start.choose" if state == ASK else "start.again")
	item("choose").color = Color8(90, 90, 100) if state == READY else Color8(70, 180, 40)
	if not can_leave:
		var b := _card(1)
		if wiiu != CHECK:
			item("folder").rect = Rect2(b.position.x + 24, y, 255, 54)
			item("zip").rect = Rect2(b.end.x - 279, y, 255, 54)
		else:
			item("stop").rect = Rect2(b.end.x - 214, b.position.y + 24, 190, 46)
		var bottom := y0() + 506
		if state == READY and wiiu != CHECK:
			item("play").rect = Rect2(V.x / 2.0 - 260, bottom, 320, 62)
			item("quit").rect = Rect2(V.x / 2.0 + 100, bottom, 160, 62)
		else:
			item("quit").rect = Rect2(V.x / 2.0 - 90, bottom, 180, 62)
	elif state != CHECK and state != READY:
		item("quit").rect = Rect2(V.x / 2.0 - 90, y0() + 506, 180, 62)
	face_part.queue_redraw()
	if focused() == null or not can_focus(focused()):
		focus = first_focus()


func lively() -> bool:
	return state == CHECK or wiiu == CHECK


func paint(d: MenuDraw) -> void:
	var body := UiText.t("start.body")
	match state:
		CHECK: body = UiText.t("start.busy" if _result.is_empty() else "start.reading")
		WRONG: body = message
		READY: body = UiText.t("start.ready")
	_paint_card(d, 0, UiText.t("start.head"), body, state)
	if can_leave:
		return
	var share := WiiUFiles.progress() if wiiu == CHECK else 0.0
	body = {ASK: UiText.t("start.wiiu.body"), CHECK: UiText.t("start.wiiu.busy") % roundi(share * 100.0)}.get(wiiu, wiiu_message)
	_paint_card(d, 1, UiText.t("start.wiiu.head"), body, wiiu)


func _paint_card(d: MenuDraw, n: int, head: String, body: String, how: int) -> void:
	var r := _card(n)
	d.soft(Rect2(r.position + Vector2(0, 6), r.size), 28, 24, Color(0, 0.03, 0.1, 0.45))
	d.plate(r, MenuDraw.DARK, 0.8, 28)
	var badge := r.position + Vector2(48, 46)
	d.circle(badge, 24, Color8(70, 190, 50) if how == READY else (Color8(230, 80, 60) if how == WRONG else MenuDraw.YELLOW))
	if how == READY:
		d.text("OK", badge, 0.34, MenuDraw.WHITE2, 1, 1)
	else:
		d.text(str(n + 1), badge, 0.5, MenuDraw.WHITE2, 1, 1)
	d.text(head, r.position + Vector2(88, 46), 0.52, BAD if how == WRONG else (MenuDraw.GREEN if how == READY else MenuDraw.GOLD), 0, 1, CARD.x - 110)
	d.text_box(body, r.position + Vector2(28, 92), 0.34, CARD.x - 56, 33, MenuDraw.WHITE2)
	if how == CHECK:
		for i in 8:      # eight lights, one after the other
			var on := posmod(int(now * 10.0) - i, 8)
			d.circle(Vector2(r.get_center().x - 105 + i * 30, r.end.y - 48), 9, [Color8(255, 214, 20), Color8(170, 140, 30)][on] if on < 2 else Color(1, 1, 1, 0.25))


func choose() -> void:
	app.pick_file("rom", take_path)


func leave() -> void:
	if can_leave:
		app.pop()
	else:
		app.quit()


func back() -> void:
	if can_leave and state != CHECK:
		UiSound.play("back")
		app.pop()


## Something dropped on the window: each thing goes to its own step.
func dropped(paths: PackedStringArray) -> void:
	for path in paths:
		if not can_leave and _looks_like_wiiu(path):
			take_wiiu(path)
		else:
			take_path(path)


## A folder or a zip is for step 2, unless a DS game is in it. So are the encrypted forms of the game: step 2 explains them.
static func _looks_like_wiiu(path: String) -> bool:
	if path.get_extension().to_lower() in WiiUFiles.LOCKED:
		return true
	if path.get_extension().to_lower() != "zip" and not DirAccess.dir_exists_absolute(path):
		return false
	return WiiUFiles.is_ours(path) or RomCheck.find_in(path) == ""


## A chosen or dropped DS game. The check runs on a worker thread, so the screen keeps moving.
func take_path(path: String) -> void:
	if state == CHECK or path == "":
		return
	_begin(func():
		var r := RomCheck.check(path)
		if r.ok:
			_result = {"busy": true}
			r["saved"] = RomCheck.take(r.bytes)
			_logo()
		return r)


## The title logo is prepared here, while the screen shows that it is working.
func _logo() -> void:
	MenuLogo.refresh()
	MenuLogo.prepare()


func use_anyway() -> void:
	var r := maybe
	if r.is_empty():
		return
	_begin(func():
		_result = {"busy": true}
		r["saved"] = RomCheck.take(r.bytes)
		_logo()
		return r)


## While the game file is read the focus stands on the Wii U step by itself. OK works there only after the player went to it.
func nav(a: StringName, repeat := false) -> void:
	if a == &"accept" and _resting:
		return
	if a in [&"left", &"right", &"up", &"down"]:
		_resting = false
	super(a, repeat)


func _begin(work: Callable) -> void:
	state = CHECK
	_resting = true
	maybe = {}
	_result = {}
	place()
	_work = Thread.new()
	_work.start(work)


func take_wiiu(path: String) -> void:
	if wiiu == CHECK or path == "":
		return
	WiiUFiles.start(path)
	wiiu = CHECK
	place()


func _process(delta: float) -> void:
	super(delta)
	if _work and not _work.is_alive():
		var r: Dictionary = _work.wait_to_finish()
		_work = null
		_done(r)
	if wiiu == CHECK and not WiiUFiles.busy():
		var r := WiiUFiles.result()
		var fine: bool = r.get("key", "none") in ["", "some"]
		wiiu = READY if fine else WRONG
		wiiu_message = r.get("text", "")
		UiSound.play("decide" if fine else "no")
		place()
		if fine and state == READY and not can_leave:
			focus_id("play")
	if can_leave and state == READY and now - _ready_at > 0.5:
		state = ASK
		app.rom_ready()


func _done(r: Dictionary) -> void:
	_resting = false
	var key: String = r.get("saved", r.key)
	if r.has("saved") and key == "":
		MenuDraw.refresh()
		MenuBack.refresh()
		for part in back_parts:        # their pictures are new, also those of the parts that stand still
			part.queue_redraw()
		UiSound.start(app)
		UiSound.play("decide")
		state = READY
		_ready_at = now
	else:
		state = WRONG
		message = UiText.t(key) % r.args if "%s" in UiText.t(key) else UiText.t(key)
		maybe = r if key == "rom.changed" else {}
		UiSound.play("no")
	place()
	if state == WRONG:
		focus_id("choose")
	elif not can_leave:
		focus_id("play")


func _exit_tree() -> void:
	if _work:
		_work.wait_to_finish()
	if wiiu == CHECK:
		WiiUFiles.cancel()
