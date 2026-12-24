class_name PickScreen
extends UiScreen
## Choosing a file or a folder with a controller. Windows' own window for that needs a mouse or keys, so UiApp.pick_file opens
## this one when the last input came from a controller. A list of eight rows: folders first, Back goes one folder up.

const ROWS := 8
const LONGEST := 46                 # letters of a name on a row
const SAVE_NAME := "New Super Mario Bros"
const ENDS := {"rom": ["nds", "zip"], "zip": ["zip"], "save_in": ["sav"]}      # other kinds choose a folder

static var last := {}               # kind -> folder where the last choice was made
static var start_places: Array = [] # tests: [[name, path], ...] in place of the player's folders and drives

var kind := "rom"
var done := Callable()
var folder := ""                    # "" = the list of places
var _names: Array = []              # [name, path, is a folder]
var _top := 0
var _came_from := ""


static func make(what: String, on_done: Callable) -> PickScreen:
	var s := PickScreen.new()
	s.kind = what
	s.done = on_done
	return s


func build() -> void:
	title = UiText.t("pick." + kind)
	for n in ROWS:
		var i := add(UiItem.make("row%d" % n, "", Color8(40, 120, 220), func(): _take(n)))
		i.scale = 0.38
	var here := add(UiItem.make("here", UiText.t("pick.here"), Color8(70, 180, 40), _here))
	here.scale = 0.44
	prompts = [["updown", "select"], ["accept", "ok"], ["back", "back"]]
	folder = last.get(kind, "")
	if folder != "" and not DirAccess.dir_exists_absolute(folder):
		folder = ""
	_read()


func takes_folder() -> bool: return not ENDS.has(kind)


static func places() -> Array:
	if not start_places.is_empty():
		return start_places
	var out := []
	for p in [["pick.downloads", OS.SYSTEM_DIR_DOWNLOADS], ["pick.desktop", OS.SYSTEM_DIR_DESKTOP], ["pick.documents", OS.SYSTEM_DIR_DOCUMENTS]]:
		var path := OS.get_system_dir(p[1])
		if path != "" and DirAccess.dir_exists_absolute(path):
			out.append([UiText.t(p[0]), path])
	out.append([UiText.t("pick.game"), OS.get_executable_path().get_base_dir()])
	for n in DirAccess.get_drive_count():
		var drive := DirAccess.get_drive_name(n)
		if drive != "":
			out.append([drive, drive + "/"])
	return out


func _read() -> void:
	_names.clear()
	_top = 0
	if folder == "":
		for p in places():
			_names.append([p[0], p[1], true])
	else:
		var dir := DirAccess.open(folder)
		if dir:
			var folders := Array(dir.get_directories()).filter(func(n: String) -> bool: return not n.begins_with(".") and not n.begins_with("$"))
			var files := Array(dir.get_files()).filter(func(n: String) -> bool: return n.get_extension().to_lower() in ENDS.get(kind, []))
			for list: Array in [folders, files]:
				list.sort_custom(func(a: String, b: String) -> bool: return a.naturalnocasecmp_to(b) < 0)
				for n: String in list:
					_names.append([n, folder.path_join(n), list == folders])
	place()
	focus = 0
	for n in _names.size():
		if _names[n][1] == _came_from:          # up again: on the folder that was left
			_show(n)
	if focused() == null or not can_focus(focused()):
		focus = first_focus()


func _show(n: int) -> void:
	_top = clampi(n - ROWS / 2, 0, maxi(_names.size() - ROWS, 0))
	place()
	set_focus(n - _top, false)


func place() -> void:
	for n in ROWS:
		var i := items[n]
		var there := _top + n < _names.size()
		i.rect = Rect2(V.x / 2.0 - 400.0, y0() + 170.0 + n * 47.0, 800, 40) if there else Rect2()
		if there:
			var e: Array = _names[_top + n]
			var text: String = e[0]
			i.label = text if text.length() <= LONGEST else text.left(LONGEST - 12) + "..." + text.right(9)
			i.color = Color8(40, 120, 220) if e[2] else Color8(70, 180, 40)
	item("here").rect = Rect2(V.x / 2.0 - 170.0, y0() + 556.0, 340, 48) if takes_folder() and folder != "" else Rect2()
	face_part.queue_redraw()


func nav(a: StringName, repeat := false) -> void:
	if a == &"down" and focus == ROWS - 1 and _top + ROWS < _names.size():
		_top += 1
	elif a == &"up" and focus == 0 and _top > 0:
		_top -= 1
	elif a == &"tab_next" or a == &"tab_prev":     # a page
		_top = clampi(_top + (ROWS if a == &"tab_next" else -ROWS), 0, maxi(_names.size() - ROWS, 0))
	else:
		super(a, repeat)
		return
	UiSound.play("cursor")
	place()


func _take(n: int) -> void:
	if _top + n >= _names.size():       # an empty row, as in a folder without a fitting file
		return
	var e: Array = _names[_top + n]
	if e[2]:
		_came_from = ""
		folder = e[1]
		_read()
	else:
		_finish(e[1])


func _here() -> void:
	var path := folder
	if kind == "save_out":            # never over a file that is there
		var n := 1
		path = folder.path_join(SAVE_NAME + ".sav")
		while FileAccess.file_exists(path):
			n += 1
			path = folder.path_join("%s (%d).sav" % [SAVE_NAME, n])
	_finish(path)


func _finish(path: String) -> void:
	last[kind] = folder
	app.pop()
	done.call(path)


func back() -> void:
	UiSound.play("back")
	if folder == "":
		app.pop()
		return
	_came_from = folder
	var up := folder.get_base_dir()
	folder = "" if up == folder or places().any(func(p: Array) -> bool: return p[1] == folder) else up
	_read()


func paint(d: MenuDraw) -> void:
	d.plate(Rect2(V.x / 2.0 - 430.0, y0() + 116.0, 860, 440), MenuDraw.DARK, 0.8, 28)
	var where := UiText.t("pick.places") if folder == "" else folder
	d.text(where if where.length() < 64 else "..." + where.right(60), Vector2(V.x / 2.0, y0() + 142.0), 0.34, MenuDraw.GOLD, 1, 1, 800)
	if _names.is_empty():
		d.text(UiText.t("pick.empty"), Vector2(V.x / 2.0, y0() + 330.0), 0.4, MenuDraw.WHITE2, 1, 1, 800)
	if _top > 0:
		d.text("...", Vector2(V.x / 2.0 + 415.0, y0() + 176.0), 0.4, MenuDraw.WHITE2, 1, 1)
	if _top + ROWS < _names.size():
		d.text("...", Vector2(V.x / 2.0 + 415.0, y0() + 520.0), 0.4, MenuDraw.WHITE2, 1, 1)
