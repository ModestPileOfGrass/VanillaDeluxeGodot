class_name FirstStart
extends UiScreen
## First start: choose or drop the ROM, plain words for a wrong file, then on to the game.

enum { ASK, CHECK, WRONG, READY }

var state := ASK
var message := ""
var maybe: Dictionary = {}          # the right game, but changed. May be used anyway
var can_leave := false              # opened from Options: Back is possible
var _work: Thread
var _result: Dictionary = {}
var _ready_at := 0.0


func build() -> void:
	title = UiText.t("start.title")
	add(UiItem.make("choose", UiText.t("start.choose"), Color8(70, 180, 40), choose))
	add(UiItem.make("use", UiText.t("start.use"), Color8(40, 120, 220), use_anyway))
	add(UiItem.make("quit", UiText.t("back" if can_leave else "quit"), Color8(90, 90, 100), leave))
	prompts = [["sides", "select"], ["accept", "ok"]]


func place() -> void:
	var busy := state == CHECK or state == READY
	var list: Array = [] if busy else ([["choose", 330], ["use", 330], ["quit", 180]] if not maybe.is_empty() else [["choose", 360], ["quit", 180]])
	for i in items:
		i.rect = Rect2()
	var w := -40.0
	for e in list:
		w += e[1] + 40
	var x := (V.x - w) / 2.0
	for e in list:
		item(e[0]).rect = Rect2(x, y0() + 494, e[1], 62)
		x += e[1] + 40
	face_part.queue_redraw()
	item("choose").label = UiText.t("start.again" if state == WRONG else "start.choose")
	if focused() == null or not can_focus(focused()):
		focus = first_focus()


func lively() -> bool:
	return state == CHECK


func paint(d: MenuDraw) -> void:
	var r := Rect2(V.x / 2.0 - 520, y0() + 212, 1040, 250)
	d.soft(Rect2(r.position + Vector2(0, 6), r.size), 28, 24, Color(0, 0.03, 0.1, 0.45))
	d.plate(r, MenuDraw.DARK, 0.8, 28)
	var head := UiText.t("start.head")
	var body := UiText.t("start.body")
	var cols: Array = MenuDraw.GOLD
	match state:
		CHECK:
			head = UiText.t("start.busy" if _result.is_empty() else "start.reading")
			body = ""
		WRONG:
			head = UiText.t("start.wrong" if maybe.is_empty() else "start.maybe")
			body = message
			cols = [Color8(255, 190, 170), Color8(255, 90, 60)]
		READY:
			head = UiText.t("start.ready")
			body = ""
			cols = MenuDraw.GREEN
	var lines := MenuDraw.lines_of(body, 0.38, 950).size() if body != "" else 0
	var y := r.get_center().y - lines * 19.0 - 6.0
	d.text(head, Vector2(V.x / 2.0, y), 0.62, cols, 1, 1, 980)
	if body != "":
		d.text_box(body, Vector2(V.x / 2.0, y + 34), 0.38, 950, 38, MenuDraw.WHITE2, 1)
	if state == CHECK:
		for i in 8:      # eight lights, one after the other
			var on := posmod(int(now * 10.0) - i, 8)
			d.circle(Vector2(V.x / 2.0 - 105 + i * 30, y + 62), 9, [Color8(255, 214, 20), Color8(170, 140, 30)][on] if on < 2 else Color(1, 1, 1, 0.25))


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


## A chosen or dropped file. The check runs on a worker thread, so the screen keeps moving.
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


func _begin(work: Callable) -> void:
	state = CHECK
	maybe = {}
	_result = {}
	place()
	_work = Thread.new()
	_work.start(work)


func _process(delta: float) -> void:
	super(delta)
	if _work and not _work.is_alive():
		var r: Dictionary = _work.wait_to_finish()
		_work = null
		_done(r)
	if state == READY and now - _ready_at > 0.5:
		state = ASK
		app.rom_ready()


func _done(r: Dictionary) -> void:
	var key: String = r.get("saved", r.key)
	if r.has("saved") and key == "":
		MenuDraw.refresh()
		MenuBack.refresh()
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


func _exit_tree() -> void:
	if _work:
		_work.wait_to_finish()
