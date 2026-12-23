class_name MenuControls
extends RefCounted
## The page Controls: the device in use as a large live drawing, and beside it the list of actions, the settings, or all
## players side by side. The logic (devices, profiles, capture) is the one of scripts/core.

enum Tab { ACTIONS, SETTINGS, PLAYERS }
const BAND := MenuDraw.BAND_T
const LIST_W := 404.0
const ROW := 43.0
const ROWS := 7
const COLORS := {CoreNames.KEYBOARD: Color8(90, 100, 130), CoreNames.XBOX: Color8(60, 150, 50), CoreNames.PLAYSTATION: Color8(40, 90, 200),
	CoreNames.SWITCH: Color8(210, 50, 45), CoreNames.ADAPTER: Color8(110, 90, 210), CoreNames.GC_PAD: Color8(110, 90, 210), CoreNames.GENERIC: Color8(40, 150, 160)}
const WORDS := {CoreNames.KEYBOARD: "ctl.keyboard", CoreNames.XBOX: "ctl.xbox", CoreNames.PLAYSTATION: "ctl.playstation",
	CoreNames.SWITCH: "ctl.switch", CoreNames.ADAPTER: "ctl.port", CoreNames.GC_PAD: "ctl.gc", CoreNames.GENERIC: "ctl.other"}
const ADAPTER_WORDS := {"busy": "ctl.adapter.busy", "no_driver": "ctl.adapter.no_driver"}
const GENERAL := ["confirm", "pics", "pointer", "response", "lowdelay", "late", "adapter"]       # settings that belong to no device
## Modern: running on the right trigger, the stored item on the upper button, more keys for the left hand.
const MODERN := {
	"pad": {"y": ["b2", "a5+"], "x": ["a4+", ""], "use_item": ["b3", "a3-"], "l": ["b9", ""], "r": ["b10", ""]},
	CoreNames.ADAPTER: {"y": ["b1", "a5+"], "x": ["a4+", ""], "use_item": ["b3", "a3-"], "l": ["b11", ""], "r": ["b10", ""]},
	CoreNames.GC_PAD: {"y": ["b2", "a5+"], "x": ["a4+", ""], "use_item": ["b3", "a3-"], "l": ["", ""], "r": ["", ""]},
	CoreNames.KEYBOARD: {"up": [KEY_W, KEY_UP], "left": [KEY_A, KEY_LEFT], "down": [KEY_S, KEY_DOWN], "right": [KEY_D, KEY_RIGHT], "b": [KEY_SPACE, KEY_K],
		"y": [KEY_SHIFT, KEY_J], "a": [KEY_L, 0], "x": [KEY_I, 0], "use_item": [KEY_E, 0], "l": [KEY_1, 0], "r": [KEY_2, 0], "select": [KEY_BACKSPACE, 0]}}

var m: Variant                # the MainMenu this belongs to
var dev: CoreDevice
var capture := CoreCapture.new()
var tab := Tab.ACTIONS
var col := 0                  # first or second button of an action
var picked := ""              # button chosen on the picture that waits for an action
var swap := {}                # {action, slot, code}: what the last change took away, and what it can get instead
var _pinned := ""             # device used to choose another one: it does not take the picture back
var _down := {}               # device id -> something was pressed in the last frame
var _card := 0


func _init(menu: Variant) -> void:
	m = menu


# --- Devices ------------------------------------------------------------------------------------

static func devices() -> Array:
	return CoreInput.shared().devices.slice(0, 5)


static func title(d: CoreDevice) -> String:
	return UiText.t(WORDS[d.kind]) % (d.index + 1) if d.kind == CoreNames.ADAPTER else UiText.t(WORDS[d.kind])


func changed() -> void:
	if m.state != m.S.REMAP:
		return
	if dev and not dev in CoreInput.shared().devices:
		capture.cancel()
		dev = null
		m._say(UiText.t("ctl.gone"))
	m._build()


func _ensure() -> void:
	var list := devices()
	if dev == null or not dev in list:
		dev = list[mini(1, list.size() - 1)]


## The picture follows the hands: the device that is used takes the page.
func animate(delta: float) -> void:
	if capture.active:
		if capture.update(delta):
			_captured()
		return
	for d: CoreDevice in devices():
		var now_down := _any(d)
		if now_down and not _down.get(d.id, true) and d != dev and d.id != _pinned and picked == "":
			_pinned = ""
			dev = d
			swap = {}
			m._moved()
		_down[d.id] = now_down


static func _any(d: CoreDevice) -> bool:
	for e in MenuPads.elements(d.kind):
		for c: String in e.codes:
			if d.pressed(c):
				return true
	return false


func choose(d: CoreDevice) -> void:
	if d != dev:
		_pinned = dev.id if dev else ""
		dev = d
		m.row = 0
		picked = ""
		swap = {}
		m._moved()


# --- Presets ------------------------------------------------------------------------------------

static func preset(kind: String, modern: bool) -> Dictionary:
	var out := CoreNames.default_bindings(kind).duplicate(true)
	if modern:
		var more: Dictionary = MODERN.get(kind, MODERN.pad)
		for a: String in more:
			out[a] = more[a].map(func(c: Variant) -> String: return c if c is String else ("k%d" % c if c > 0 else ""))
	return out


## 0 Original, 1 Modern, 2 the player's own.
static func preset_of(p: CoreProfile) -> int:
	for i in 2:
		if p.bindings == preset(p.kind, i == 1):
			return i
	return 2


# --- Page ---------------------------------------------------------------------------------------

func fill() -> void:
	_ensure()
	m._header = UiText.t("menu.remap")
	var list := devices()
	var x: float = m.V.x - m.M
	for i in range(list.size() - 1, -1, -1):
		var d: CoreDevice = list[i]
		var w := MenuDraw.text_w(title(d), 0.36) + 74.0
		var on := d == dev
		x -= w
		m._p(Rect2(x, 50, w, 50), 0, "", func(q: MenuDraw):
			if on:
				q.chosen(Rect2(-5, -5, w + 10, 60), 24, 0.6)
			q.bar(Rect2(0, 0, w, 50), COLORS[d.kind])
			q.icon("keyboard" if d.kind == CoreNames.KEYBOARD else "controls", Vector2(30, 25), 32)
			q.text(title(d), Vector2(52, 25), 0.36, MenuDraw.GOLD if on else MenuDraw.WHITE2, 0, 1), choose.bind(d)).sig = ["dev", d.id, title(d), on, w]
		x -= 14.0
	if tab == Tab.PLAYERS:
		_players()
	else:
		_picture()
		_side()
	_tabs()
	m._hints = _hints()


func _hints() -> Array:
	if capture.active:
		return [["back", "ctl.cancel"]]
	if tab == Tab.PLAYERS:
		return [["sides", "ctl.device"], ["updown", "ctl.player.short"], ["alt2", "ctl.view"]]
	var out := [["accept", "ctl.set" if tab == Tab.ACTIONS else "change"], ["tabs", "ctl.device"], ["alt2", "ctl.view"]]
	if tab == Tab.ACTIONS:
		out.insert(1, ["alt", "ctl.swap" if not swap.is_empty() else ("ctl.reset.one" if _differs() else "ctl.clear")])
	return out


func _panel_w() -> float:
	return m.V.x - 2.0 * m.M - LIST_W - 20.0


func _scale() -> float:
	return minf((_panel_w() - 12.0) / MenuPads.SIZE.x, 1.12)


func _picture_at() -> Vector2:
	return Vector2((_panel_w() - MenuPads.SIZE.x * _scale()) / 2.0, (346.0 - 330.0 * _scale()) / 2.0 + 2.0)


func _picture() -> void:
	var w := _panel_w()
	m._p(Rect2(m.M, BAND - 22, w, 358), 1, "", func(d: MenuDraw):
		d.soft(Rect2(0, 6, w, 358), 26, 24, Color(0, 0.03, 0.1, 0.4))
		d.fill(Rect2(0, 0, w, 358), 26, [[0.0, Color(0.07, 0.14, 0.34, 0.86)], [1.0, Color(0.05, 0.09, 0.24, 0.8)]])
		d.line(Rect2(0, 0, w, 358), 26, 2, Color(1, 1, 1, 0.55), Color(1, 1, 1, 0.18))).sig = ["back", w]
	var on := _chosen_codes()
	var p: Dictionary = m._p(Rect2(m.M, BAND - 22, w, 358), 1, "", func(d: MenuDraw):
		MenuPads.draw(d, _picture_at(), _scale(), dev, on, _words)
		if dev.kind != CoreNames.KEYBOARD:
			d.text(dev.name.left(40), Vector2(w / 2.0, 338), 0.26, MenuDraw.GREY, 1, 1, w - 60)
		if capture.active:
			d.plate(Rect2(w / 2.0 - 230, 146, 460, 86), MenuDraw.DARK, 0.92, 24)
			d.text(UiText.t("ctl.press_now") % UiText.t("ctl." + capture_action()), Vector2(w / 2.0, 189), 0.44, MenuDraw.GOLD, 1, 1, 430))
	p.watch = func() -> Array: return [MenuPads.state(dev), capture.active, on]
	p.act = _click_picture


func _click_picture() -> void:
	var at: Vector2 = (m._last_mouse / m.k - Vector2(m.M, m.y0() + BAND - 22) - _picture_at()) / _scale()
	var e := MenuPads.element_at(dev.kind, at)
	if e.is_empty() or capture.active:
		return
	pick(e.codes[0] if e.codes.size() == 1 else _part_of(e, at))


## The direction of a stick or cross that was clicked.
static func _part_of(e: Dictionary, at: Vector2) -> String:
	var v: Vector2 = at - e.at
	if absf(v.x) > absf(v.y):
		return e.codes[3 if v.x > 0.0 else 2]
	return e.codes[1 if v.y > 0.0 else 0]


## A button of the picture was chosen: the next chosen action gets it.
func pick(code: String) -> void:
	picked = "" if picked == code else code
	swap = {}
	tab = Tab.ACTIONS
	for i in CoreNames.LIST_ORDER.size():
		for s in 2:
			if dev.profile.binding(CoreNames.LIST_ORDER[i], s) == code:
				m.row = i
				col = s
	UiSound.play("decide")
	m._moved()


func _chosen_codes() -> Array:
	if picked != "":
		return [picked]
	if tab != Tab.ACTIONS or m.row >= CoreNames.LIST_ORDER.size():
		return []
	return [dev.profile.binding(CoreNames.LIST_ORDER[m.row], col)].filter(func(c: String) -> bool: return c != "")


## What an element does, in short words. The four directions of a stick or cross together are "Move".
func _words(e: Dictionary) -> String:
	var found := []
	for c: String in e.codes:
		for a in CoreNames.LIST_ORDER:
			if dev.profile.binding(a, 0) == c or dev.profile.binding(a, 1) == c:
				found.append(a)
	if found.size() == 4 and found.all(func(a: String) -> bool: return a in ["up", "down", "left", "right"]):
		return UiText.t("ctl.short.move")
	return ", ".join(found.map(func(a: String) -> String: return UiText.t("ctl.short." + a)))


func _tabs() -> void:
	var names := ["ctl.tab.buttons", "ctl.tab.settings", "ctl.tab.players"]
	var x: float = m.V.x - m.M - LIST_W
	for i in 3:
		var on := i == tab
		m._p(Rect2(x + i * (LIST_W + 8.0) / 3.0, BAND - 22, (LIST_W - 16.0) / 3.0, 36), 0, "", func(d: MenuDraw):
			var w := (LIST_W - 16.0) / 3.0
			d.bar(Rect2(0, 0, w, 36), Color8(40, 160, 90) if on else Color8(66, 78, 112), 1.0, 13)
			d.text(UiText.t(names[i]), Vector2(w / 2.0, 18), 0.3, MenuDraw.GOLD if on else MenuDraw.WHITE2, 1, 1, w - 12), show_tab.bind(i)).sig = ["tab", i, on]


func show_tab(i: int) -> void:
	tab = i as Tab
	m.row = 0
	picked = ""
	swap = {}
	m._moved()


func rows() -> Array:
	if tab == Tab.ACTIONS:
		return CoreNames.LIST_ORDER
	var out := ["preset"]
	if dev.kind != CoreNames.KEYBOARD:
		out.append("deadzone")
	if dev.can_rumble:
		out.append("rumble")
	if dev.kind == CoreNames.ADAPTER:
		out.append("centre")
	return out + ["player", "reset"] + GENERAL


func _side() -> void:
	var x: float = m.V.x - m.M - LIST_W
	var list := rows()
	m.row = clampi(m.row, 0, list.size() - 1)
	var top := clampi(m.row - 3, 0, maxi(0, list.size() - ROWS))
	for i in mini(ROWS, list.size()):
		var n := top + i
		var id: String = list[n]
		var on: bool = n == m.row
		var p: Dictionary = m._p(Rect2(x, BAND + 22 + i * ROW, LIST_W - 12, ROW - 2), 2, "", _row.bind(id, on), Callable(), func(): m._hover(n))
		p.sig = [id, on, col if on else 0, _row_state(id), capture.active and on, picked]
		if tab == Tab.ACTIONS:
			p.watch = func() -> Array: return [dev.pressed(dev.profile.binding(id, 0)), dev.pressed(dev.profile.binding(id, 1))]
		p.act = _click_row.bind(n, p)
	var h := ROWS * ROW
	if list.size() > ROWS:
		m._p(Rect2(x + LIST_W - 7, BAND + 22, 6, h), 0, "", func(d: MenuDraw):
			d.rrect(Rect2(0, 0, 6, h), 3, Color(0, 0.05, 0.2, 0.45))
			d.rrect(Rect2(0, h * top / list.size(), 6, h * ROWS / list.size()), 3, Color.WHITE)).sig = ["bar", top, list.size()]
	m._p(Rect2(m.M, 559, m.V.x - 2.0 * m.M, 24), 0, "", func(d: MenuDraw): d.text(note(), Vector2((m.V.x - 2.0 * m.M) / 2.0, 13), 0.32, MenuDraw.GOLD if not swap.is_empty() or picked != "" else MenuDraw.WHITE2, 1, 1, m.V.x - 2.0 * m.M)).sig = "note " + note()


func _row_state(id: String) -> Variant:
	if tab == Tab.ACTIONS:
		return dev.profile.bindings[id].duplicate()
	return _value(id)


## The line below the page: what happens now, or what the chosen row does.
func note() -> String:
	if picked != "":
		return UiText.t("ctl.pick") % CoreNames.code_name(dev.kind, picked)
	if not swap.is_empty():
		var what := UiText.t("ctl." + swap.action)
		return UiText.t("ctl.swap.now") % [what, CoreNames.code_name(dev.kind, swap.code)] if swap.code != "" else UiText.t("ctl.swap.empty") % what
	var state: String = CoreInput.shared().adapter_status().state
	if ADAPTER_WORDS.has(state):
		return UiText.t(ADAPTER_WORDS[state])
	var id: String = rows()[m.row]
	for key in ["ctl.%s.help" % id, "opt.%s.help" % id]:
		if UiText.has(key):
			return UiText.t(key)
	return UiText.t("ctl.how")


func _row(d: MenuDraw, id: String, on: bool) -> void:
	var w := LIST_W - 12
	var h := ROW - 2
	if on:
		d.chosen(Rect2(0, 0, w, h), 14, 0.7)
	d.plate(Rect2(3, 3, w - 6, h - 6), Color8(26, 44, 96), 0.94 if on else 0.82, 12)
	if tab == Tab.SETTINGS:
		_setting(d, id, on, w, h)
		return
	d.text(UiText.t("ctl." + id), Vector2(16, h / 2.0), 0.32, MenuDraw.WHITE2, 0, 1, 150)
	for slot in 2:
		var code := dev.profile.binding(id, slot)
		var r := Rect2(w - 218 + slot * 106, 6, 102, h - 12)
		var here := on and slot == col
		var waiting := here and capture.active
		var held := not capture.active and dev.pressed(code)
		d.bar(r, Color8(210, 50, 45) if waiting else (Color8(60, 176, 60) if held else (Color8(120, 98, 224) if here else Color8(74, 84, 122))), 1.0, 10)
		var s := "..." if waiting else ("-" if code == "" else short(CoreNames.code_name(dev.kind, code)))
		d.text(s, r.get_center(), 0.27, MenuDraw.GOLD if here else MenuDraw.WHITE2, 1, 1, 94)


static func short(name: String) -> String:
	return name.replace("R-stick", "RS").replace("C-stick", "C").replace("D-pad", "Pad").replace("Left stick press", "LS").replace("Right stick press", "RS")


# --- Settings -----------------------------------------------------------------------------------

func _value(id: String) -> String:
	var p := dev.profile
	match id:
		"preset": return UiText.t("ctl.preset.%d" % preset_of(p))
		"deadzone": return "%d %%" % roundi(p.deadzone * 100)
		"rumble": return UiText.t("on" if p.rumble else "off")
		"centre": return UiText.t("ctl.centre.do")
		"player": return UiText.t("ctl.everyone") if dev.player == 0 else UiText.t("ctl.player.n") % dev.player
		"reset": return UiText.t("ctl.reset.do")
	var r := _general(id)
	return str(r.words[r.value]) if not r.is_empty() else ""


func _general(id: String) -> Dictionary:
	for r in m._rows_of(2):
		if r.id == id:
			return r
	return {}


func _setting(d: MenuDraw, id: String, on: bool, w: float, h: float) -> void:
	var usable: bool = not id in GENERAL or _general(id).get("on", false)
	d.text(UiText.t(("ctl." if not id in GENERAL else "opt.") + id), Vector2(16, h / 2.0), 0.32, MenuDraw.WHITE2 if usable else MenuDraw.GREY, 0, 1, 186)
	var c := w - 96.0
	var opens := id in ["centre", "reset"]
	if usable:
		for s: float in ([1.0] if opens else [-1.0, 1.0]):
			d.triangle(Vector2(c + s * 80, h / 2.0), 7.5, Vector2(s, 0), MenuDraw.YELLOW if on else Color(1, 1, 1, 0.75), MenuDraw.LINE)
	d.text(_value(id), Vector2(c, h / 2.0), 0.3, (MenuDraw.GOLD if on else MenuDraw.WHITE2) if usable else MenuDraw.GREY, 1, 1, 138)


func _use(id: String, dir: int) -> void:
	var p := dev.profile
	var step := dir if dir != 0 else 1
	match id:
		"preset":
			p.bindings = preset(p.kind, preset_of(p) != 1)
			p.save()
		"deadzone":
			var v := clampf(snappedf(p.deadzone + 0.05 * step, 0.05), CoreProfile.DEADZONE_MIN, CoreProfile.DEADZONE_MAX)
			if is_equal_approx(v, p.deadzone):
				UiSound.play("no")
				return
			p.deadzone = v
			p.save()
		"rumble":
			if dir != 0:
				p.rumble = not p.rumble
				p.save()
			CoreInput.shared().rumble(dev, 1.0 if p.rumble else 0.0, 0.4)       # A tests it
		"player":
			CoreOptions.set_device_player(dev.id, posmod(dev.player + step, CoreInput.PLAYERS + 1))
		"centre":
			if dir == 0:
				CoreInput.shared().recalibrate(dev)
				m._say(UiText.t("ctl.centre.done"))
		"reset":
			if dir == 0:
				m.app.push(AskScreen.ask(UiText.t("ctl.reset.sure") % dev.name, func():
					p.reset()
					p.save()
					m._say(UiText.t("ctl.reset.done"))
					m._build()))
				return
		_:
			m._use_row(_general(id), dir)
			return
	m._moved()


# --- Actions ------------------------------------------------------------------------------------

func capture_action() -> String:
	return CoreNames.LIST_ORDER[clampi(m.row, 0, CoreNames.LIST_ORDER.size() - 1)]


func _differs() -> bool:
	var a := capture_action()
	return dev.profile.bindings[a] != CoreNames.default_bindings(dev.kind)[a]


func _click_row(n: int, p: Dictionary) -> void:
	var x: float = m._last_mouse.x / m.k - p.r.position.x
	m.row = n
	if tab == Tab.ACTIONS:
		col = 1 if x > LIST_W - 12 - 114 else 0
		accept()
	else:
		_use(rows()[n], 0 if rows()[n] in ["centre", "reset", "rumble"] and x < LIST_W - 60 else (-1 if x < LIST_W - 108 else 1))


func accept() -> void:
	if tab == Tab.SETTINGS:
		_use(rows()[m.row], 0)
	elif picked != "":
		var code := picked
		picked = ""
		_give(code)
	else:
		swap = {}
		UiSound.play("decide")
		capture.start(dev)
		m._build()


## Puts a button on the chosen field. What had it before loses it, and can get the old one with one press.
func _give(code: String) -> void:
	var a := capture_action()
	var old := dev.profile.binding(a, col)
	swap = {}
	if old == code:
		m._moved()
		return
	var from := -1
	for other in CoreNames.LIST_ORDER:
		for s in 2:
			if other != a and dev.profile.binding(other, s) == code:
				from = s
	var taken := dev.profile.bind(a, col, code)
	if taken != "":
		swap = {"action": taken, "slot": maxi(from, 0), "code": old}
		UiSound.play("no")
	else:
		UiSound.play("decide")
	m._sel_at = m.now
	m._build()


func _captured() -> void:
	if capture.code == "":
		m._say(UiText.t("ctl.nothing"))
		m._build()
	else:
		_give(capture.code)


## One press: swap after a conflict, else back to normal, else empty.
func other() -> void:
	var p := dev.profile
	if not swap.is_empty():
		if swap.code != "":
			p.bind(swap.action, swap.slot, swap.code)
			UiSound.play("decide")
		swap = {}
	elif _differs():
		var a := capture_action()
		var normal: Array = CoreNames.default_bindings(dev.kind)[a]
		for s in 2:
			p.bind(a, s, normal[s])
		UiSound.play("decide")
	else:
		p.bind(capture_action(), col, "")
		UiSound.play("back")
	m._sel_at = m.now
	m._build()


# --- Players ------------------------------------------------------------------------------------

func _players() -> void:
	var list := devices()
	_card = clampi(_card, 0, list.size() - 1)
	var n := mini(4, list.size())
	var first := clampi(_card - 3, 0, maxi(0, list.size() - 4))
	var gap := 16.0
	var w := minf(400.0, (m.V.x - 2.0 * m.M - gap * (n - 1)) / n)
	var x: float = (m.V.x - w * n - gap * (n - 1)) / 2.0
	for i in n:
		var d: CoreDevice = list[first + i]
		var on := first + i == _card
		var p: Dictionary = m._p(Rect2(x + i * (w + gap), BAND + 26, w, 320), 3, "", func(q: MenuDraw):
			var all := Rect2(0, 0, w, 320)
			q.card(all, 24, on)
			q.fill(all.grow(-7), 18, [[0.0, Color8(40, 66, 138)], [1.0, Color8(20, 32, 78)]])
			q.text(UiText.t("ctl.everyone") if d.player == 0 else UiText.t("ctl.player.n") % d.player, Vector2(w / 2.0, 40), 0.46, MenuDraw.GOLD if on else MenuDraw.WHITE2, 1, 1, w - 70)
			if on:
				q.triangle(Vector2(w / 2.0, 17), 7, Vector2.UP, MenuDraw.YELLOW, MenuDraw.LINE)
				q.triangle(Vector2(w / 2.0, 65), 7, Vector2.DOWN, MenuDraw.YELLOW, MenuDraw.LINE)
			var s := (w - 24.0) / (MenuPads.SIZE.x if d.kind == CoreNames.KEYBOARD else 470.0)
			MenuPads.draw(q, Vector2(12.0 - (0.0 if d.kind == CoreNames.KEYBOARD else 145.0 * s), 170.0 - 165.0 * s), s, d)
			q.text(title(d), Vector2(w / 2.0, 288), 0.34, MenuDraw.WHITE2, 1, 1, w - 30), func(): _pick_card(first + i), func(): _pick_card(first + i))
		p.watch = func() -> Array: return [MenuPads.state(d), d.player, on]


func _pick_card(i: int) -> void:
	if i != _card:
		_card = i
		m._moved()


# --- Input --------------------------------------------------------------------------------------

func nav(a: StringName) -> void:
	var step: int = {&"left": -1, &"up": -1, &"right": 1, &"down": 1}.get(a, 0)
	var side := a in [&"left", &"right"]
	if a in [&"tab_prev", &"tab_next"]:
		var list := devices()
		if tab == Tab.PLAYERS:
			_pick_card(posmod(_card + (1 if a == &"tab_next" else -1), list.size()))
		else:
			choose(list[posmod(list.find(dev) + (1 if a == &"tab_next" else -1), list.size())])
	elif a == &"alt2":
		show_tab(posmod(tab + 1, 3))
	elif tab == Tab.PLAYERS:
		var d: CoreDevice = devices()[clampi(_card, 0, devices().size() - 1)]
		if side:
			_pick_card(posmod(_card + step, devices().size()))
		elif step != 0 or a == &"accept":
			CoreOptions.set_device_player(d.id, posmod(d.player + (-step if step != 0 else 1), CoreInput.PLAYERS + 1))
			m._moved()
	elif step != 0 and not side:
		m.row = posmod(m.row + step, rows().size())
		swap = {}
		m._moved()
	elif side:
		if tab == Tab.ACTIONS:
			col = posmod(col + step, 2)
			swap = {}
			m._moved()
		else:
			_use(rows()[m.row], step)
	elif a == &"accept":
		accept()
	elif a == &"alt" and tab == Tab.ACTIONS:
		other()


## While waiting for a button every event belongs to it. Esc keeps the old one.
func grab(e: InputEvent) -> bool:
	if not capture.active:
		return false
	if (e is InputEventKey and e.pressed and not e.echo and e.physical_keycode == KEY_ESCAPE and capture_action() != "menu") or (e is InputEventMouseButton and e.pressed):
		capture.cancel()
		UiSound.play("back")
		m._build()
	elif capture.take_event(e):
		_captured()
	return true


## True when Back only ended something on this page.
func back() -> bool:
	if picked != "" or not swap.is_empty():
		picked = ""
		swap = {}
		m._build()
		return true
	return false
