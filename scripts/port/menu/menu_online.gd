class_name MenuOnline
extends RefCounted
## The online pages of the main menu: Play a Friend, the room code, the two texts of friends without a service, and the room. They only know
## NetProvider (scripts/net/net_provider.gd), so every service looks and works the same.

const Config := preload("res://scripts/net/net_config.gd")

enum Page { HOME, CODE, ROOM, TEXT }
enum Step { GET, WAIT, SEND, SENT }     # the friend's way on the page TEXT
const LOOK := 0.4             # seconds between two looks into the clipboard
const GAMES := ["versus", "coop", "minigames"]
const KEYS := ["1234567890", "abcdefghij", "klmnopqrst", "uvwxyz-<+="]       # < delete, + paste, = join
const LONGEST := 16
const BUTTONS := [["online.create", Color8(70, 180, 40), "im_star_02"], ["online.join", Color8(40, 120, 220), "key"], ["online.game", Color8(220, 120, 40), "vs"], ["online.service", Color8(110, 90, 210), "globe"]]
const BAND := MenuDraw.BAND_T

var m: Variant                # the MainMenu this belongs to
var net: NetPlay
var list: Array[NetProvider] = []
var p: NetProvider
var page := Page.HOME
var game := 1                 # co-op first
var file := 0                 # co-op: the file of the host that is played, 0 to 2
var deluxe := false           # co-op: the Deluxe mode with its own files
var typed := ""
var cell := Vector2i(0, 1)
var problem := ""             # what went wrong last, in the provider's words
var _since := 0.0             # when the room was opened or the join began
var _check := ""              # sentence of Test My Connection, "" = not asked
var _said := ""               # what the page shows now, to draw it again when that changes
var clip := 0                 # may the game look for the friend's text in the clipboard? 0 = not asked yet, 1 = yes, -1 = no
var board: Array[String] = []  # tests: a made-up clipboard with one text, so that the real one is left alone
var _copied := ""             # the own text that is on its way to the friend
var _taken := ""              # the last text that was found in the clipboard
var _look_at := 0.0
var _late := false            # the ways out were shown
var _names := {}              # who was here, to say who left


func _init(menu: Variant) -> void:
	m = menu


func open() -> void:
	if list.is_empty():
		if m.app.make_providers.is_valid():
			list.assign(m.app.make_providers.call())
		else:
			net = NetPlay.new(null, RomCheck.keep_path)       # starts the game program by itself with the first room
			list.assign(net.providers().filter(func(q: NetProvider) -> bool: return q.id() != "local" and (q.id() != "yougame" or Config.yougame_id() != "")))   # switched off: not shown
	page = Page.HOME
	problem = ""
	if p == null:
		_use(maxi(0, list.find_custom(func(q: NetProvider) -> bool: return q.why_not() == "")))


## A service without codes works with invitations as text: copy and paste.
func by_text() -> bool:
	return p.has_method("take_answer")


func _use(i: int) -> void:
	if p:
		p.changed.disconnect(_changed)
		p.failed.disconnect(_failed)
		p.started.disconnect(_started)
		p.leave()
	p = list[i]
	p.changed.connect(_changed)
	p.failed.connect(_failed)
	p.started.connect(_started)


func poll() -> void:
	if m.state == m.S.ONLINE and page == Page.HOME and p:
		if _check != "":
			var t: Dictionary = p.connection_test()
			_check = t.text if t.get("done", false) else UiText.t("online.testing")
		if _check != _said:
			_said = _check
			m._build()
	if m.state == m.S.ONLINE and p and by_text() and page in [Page.TEXT, Page.ROOM]:
		_texts()
	if p and p.state != NetProvider.State.OFF:
		p.poll()


func close() -> void:
	if p and p.state != NetProvider.State.OFF:
		p.leave()
	CoreInput.shared().party = 1
	if net:                       # also ends the game program that ran for the room
		net.close()


## Games the core can play online now. The others would be shown and say so.
func _missing() -> String:
	return ""


## The host's settings for the room. Co-op goes on in his own file: it travels to the friend with them.
func _settings() -> Dictionary:
	var s := {"mode": GAMES[game]}
	if game == 2:
		s.luck = randi() & 0x3fffffff
	if game == 1:
		s.file = SaveVault.file_text("deluxe" if deluxe else "vanilla", file)
		if deluxe:
			s.deluxe = true
	return s


# --- What the provider says ---------------------------------------------------------------------

func _changed() -> void:
	if page != Page.ROOM and p.state == NetProvider.State.IN_ROOM:
		page = Page.ROOM
		_since = m.now
		_names = _here()
		UiSound.play("open")
		m._go(m.S.ONLINE)
		return
	if page == Page.ROOM:
		var here := _here()
		for id in here:
			if not _names.has(id):
				UiSound.play("world")
				m._say(UiText.t("online.came") % here[id])
		for id in _names:
			if not here.has(id):
				UiSound.play("no")
				m._say(UiText.t("online.left") % _names[id])
		_names = here
	_share_pads()
	m._build()


## Which controller belongs to whom at this PC: shown on the cards, and the same in the game.
func _share_pads() -> void:
	CoreInput.shared().party = p.own_seats() if page == Page.ROOM and p.can_share() else 1


func _here() -> Dictionary:
	var out := {}
	for q in p.members:
		out[q.id] = short(q.name)
	return out


func _failed(message: String) -> void:
	problem = message
	UiSound.play("no")
	if page == Page.TEXT:
		_copied = ""
	elif page == Page.ROOM:
		if p.state == NetProvider.State.OFF:
			page = Page.HOME
			m._go(m.S.ONLINE, 0)
			return
		m._say(message)
	m._build()


func _started() -> void:
	var mode: String = p.settings.get("mode", GAMES[game])
	m.app.start_online(p, mode, file if mode == "coop" and p.is_host() else -1)


func working() -> bool:
	return p.state == NetProvider.State.WORKING


## The room can begin: a friend is here and everybody is ready.
func all_ready() -> bool:
	return p.members.size() > 1 and p.members.all(func(q: Dictionary) -> bool: return q.ready or q.host)


# --- Pages --------------------------------------------------------------------------------------

func fill() -> void:
	match page:
		Page.HOME: _home()
		Page.CODE: _code()
		Page.ROOM: _room()
		Page.TEXT: _text_page()


## The last button chooses the service. With only one there is nothing to choose.
func _rows() -> int:
	return 4 if list.size() > 1 else 3


func _home() -> void:
	m._header = UiText.t("online.title")
	var why := p.why_not() if p.why_not() != "" else _missing()
	for i in _rows():
		var b: Array = BUTTONS[i]
		var on: bool = i == m.sel
		var label: String = UiText.t(b[0])
		if i == 2:
			label = UiText.t("online." + GAMES[game]) + ("" if game != 1 else ", " + UiText.t("mode.deluxe" if deluxe else "mode.vanilla") + " %d" % (file + 1))
		elif i == 3:
			label = p.title()
		var usable := i > 1 or (why == "" and not working())
		m._p(Rect2(m.M, BAND + i * 86, 470, 76), 1, "sel" if on else "", func(d: MenuDraw):
			d.button(label, b[1], Rect2(0, 0, 470, 76), on, 0.56, b[2], usable)
			if i > 1:
				for s: float in [-1.0, 1.0]:
					d.triangle(Vector2(235 + s * 222, 38), 9, Vector2(s, 0), MenuDraw.YELLOW if on else Color(1, 1, 1, 0.75), MenuDraw.LINE),
			_press.bind(i), m._hover.bind(i)).sig = [i, on, label, usable]
	var x: float = m.V.x - m.M - 640
	m._p(Rect2(x, BAND - 4, 640, 276), 2, "pop", _picture, Callable(), Callable(), "online%d" % game).live = true
	var help: String = ["online.create.help", "online.join.help", "online.%s.help" % GAMES[game], "online.service.help"][mini(m.sel, 3)]
	var words := UiText.t(help)
	if problem != "":
		words = problem
	elif working():
		words = UiText.t("online.working")
	elif _check != "":
		words = _check
	elif why != "" and (m.sel != 2 or p.why_not() == ""):
		words = why
	var bad: bool = problem != "" or words == why
	m._p(Rect2(x, BAND + 282, 640, 68), 2, "", func(d: MenuDraw):
		d.plate(Rect2(0, 0, 640, 68))
		_lines(d, words, Vector2(320, 34), 600, MenuDraw.GOLD if bad else MenuDraw.WHITE2)).sig = [words, bad]
	m._hints = [["updown", "select"], ["accept", "ok"]] + ([["sides", "change"]] if m.sel > 1 else []) + ([["alt", "online.test"]] if _can_test() else [])


func _can_test() -> bool:
	return p.has_method("test_connection") and p.why_not() == "" and p.state == NetProvider.State.OFF


func test_connection() -> void:
	if not _can_test():
		return
	problem = ""
	UiSound.play("decide")
	_check = UiText.t("online.testing")
	if not p.test_connection():
		_check = ""
		problem = p.why_not() if p.why_not() != "" else p.link.error()
	m._build()


func _picture(d: MenuDraw) -> void:
	var r := Rect2(10, 10, 620, 256)
	d.card(r.grow(10), 26)
	MenuBack.view(d, r, 1 if game == 0 else 0, m.now)
	m._draw_character(d, 0, Vector2(150 if game == 0 else 210, 236), 0.19, false)
	m._draw_character(d, 1, Vector2(490 if game == 0 else 330, 236), 0.19, false)
	if game == 0:
		d.text("VS", Vector2(320, 132), 1.5, [Color8(255, 246, 130), Color8(255, 120, 0)], 1, 1)
	else:
		for n in 3:
			d.icon("block" if n == 1 else "brick", Vector2(446 + n * 48, 104), 48)
	d.line(r.grow(10), 26, 10, Color.WHITE, Color8(222, 232, 246))
	d.line(r, 16, 2, Color(0, 0.1, 0.3, 0.35), Color(0, 0.1, 0.3, 0.12))


## One or two lines around a point, as large as fits.
static func _lines(d: MenuDraw, s: String, at: Vector2, w: float, cols: Array) -> void:
	var sc := 0.42 if MenuDraw.text_w(s, 0.42) <= w else 0.32
	while sc > 0.24 and MenuDraw.lines_of(s, sc, w).size() > 2:
		sc -= 0.02
	var h := sc * 82.0
	d.text_box(s, at - Vector2(0, MenuDraw.lines_of(s, sc, w).size() * h / 2.0), sc, w, h, cols, 1)


func _code() -> void:
	m._header = UiText.t("online.code")
	var w := 760.0
	var x: float = (m.V.x - w) / 2.0
	m._p(Rect2(x, BAND - 10, w, 84), 4, "", func(d: MenuDraw):
		d.card(Rect2(0, 0, w, 84), 24)
		d.fill(Rect2(7, 7, w - 14, 70), 18, [[0.0, Color8(22, 34, 82)], [1.0, Color8(40, 66, 138)]])
		if typed == "":
			d.text(UiText.t("online.code.empty"), Vector2(w / 2.0, 42), 0.42, MenuDraw.GREY, 1, 1, w - 60)
		else:
			d.text(" ".join(typed.to_upper().split("")), Vector2(w / 2.0, 42), 0.8, MenuDraw.GOLD, 1, 1, w - 60)).sig = "typed " + typed
	var bw := (w - 9 * 8.0) / 10.0
	for y in KEYS.size():
		for cx in 10:
			var c: String = KEYS[y][cx]
			var on := cell == Vector2i(cx, y)
			var good := c != "=" or (typed.length() >= 4 and not working())
			m._p(Rect2(x + cx * (bw + 8), BAND + 92 + y * 60, bw, 50), 0, "sel" if on else "", func(d: MenuDraw):
				var q := Rect2(0, 0, bw, 50)
				d.soft(Rect2(0, 3, bw, 50), 15, 10, Color(0, 0, 0, 0.4))
				if on:
					d.chosen(q.grow(5), 20)
				d.bar(q, {"<": Color8(210, 50, 45), "+": Color8(110, 90, 210), "=": Color8(70, 180, 40) if good else Color8(110, 114, 128)}.get(c, Color8(62, 84, 150)), 1.0, 15)
				if c in "<+=":
					d.icon({"<": "delete", "+": "paste", "=": "check"}[c], q.get_center(), 32)
				else:
					d.text(c.to_upper(), q.get_center(), 0.5, MenuDraw.GOLD if on else MenuDraw.WHITE2, 1, 1),
				func(): cell = Vector2i(cx, y); _key(c), _to.bind(Vector2i(cx, y))).sig = [c, on, good]
	var words := problem if problem != "" else UiText.t("online.working" if working() else "online.code.help")
	m._p(Rect2(x, BAND + 330, w, 44), 0, "", func(d: MenuDraw): _lines(d, words, Vector2(w / 2.0, 14), w, MenuDraw.GOLD if problem != "" else MenuDraw.WHITE2)).sig = "words " + words
	m._hints = [["accept", "select"], ["alt", "online.delete"], ["alt2", "menu.start"]]


func _room() -> void:
	var many := room_mode() == "minigames"
	m._header = UiText.t("online." + room_mode())
	var all := seated()
	for i in range(2, 4) if many else []:       # the third and the fourth player, only in the minigames
		var more: Dictionary = all[i] if i < all.size() else {}
		var side: float = m.V.x / 2.0 + [-628.0, 484.0][i - 2]
		m._p(Rect2(side, BAND + 26, 144, 212), 1 + i, "", _small_card.bind(i, more), _toggle if more.get("me", false) else Callable()).sig = ["small", i, more]
	for i in 2:
		var who: Dictionary = all[i] if i < all.size() else {}
		var x: float = m.V.x / 2.0 + [-472.0, 190.0][i]
		m._p(Rect2(x, BAND - 8, 282, 302), 1 + i, "", _card.bind(i, who), _toggle if who.get("me", false) else Callable()).sig = ["card", i, who]
		m._p(Rect2(x + 11, BAND + 302, 260, 48), 3, "", func(d: MenuDraw): d.info(short(who.get("name", UiText.t("online.free"))), Rect2(0, 0, 260, 48), 0.46, MenuDraw.WHITE2 if not who.is_empty() else MenuDraw.GREY)).sig = ["name", i, who.get("name", "")]
		if who.is_empty():      # still waiting: three dots that rise one after the other
			m._p(Rect2(x + 71, BAND + 100, 140, 60), 0, "", func(d: MenuDraw):
				for n in 3:
					d.circle(Vector2(30 + n * 40, 40 - 14.0 * maxf(0.0, sin(m.now * 5.0 - n * 0.8))), 9, Color(1, 1, 1, 0.9))).live = true
	var c: float = m.V.x / 2.0
	if p.can_share():           # one more player at this PC, or one less
		var here := p.own_seats()
		var more: bool = p.players() < 4 and here < 3
		m._p(Rect2(c - 165, BAND - 4, 330, 92), 4, "", func(d: MenuDraw):
			d.plate(Rect2(0, 0, 330, 92), MenuDraw.DARK, 0.85, 22)
			d.text(UiText.t("online.here"), Vector2(165, 20), 0.3, MenuDraw.WHITE2, 1, 1, 300)
			d.text(str(here), Vector2(165, 58), 0.82, MenuDraw.GOLD, 1, 1, 300)
			for s: float in [-1.0, 1.0]:
				d.triangle(Vector2(165 + s * 70, 58), 13, Vector2(s, 0), MenuDraw.YELLOW if (more if s > 0 else here > 1) else Color8(110, 122, 150)), Callable(), Callable()).sig = ["here", here, more]
		for s in [-1, 1]:
			m._p(Rect2(c + (-165 if s < 0 else 0), BAND + 28, 165, 60), 4, "", func(_d: MenuDraw): pass, seats.bind(s)).sig = ["seats", s]
	else: m._p(Rect2(c - 100, BAND - 6, 200, 96), 4, "pulse", func(d: MenuDraw): d.text("VS" if room_mode() != "coop" else "&", Vector2(100, 48), 1.15, [Color8(255, 245, 120), Color8(255, 120, 0)], 1, 1)).sig = "vs"
	var code := p.code
	var late := code == "" and by_text() and p.is_host() and p.invitation() == ""      # the addresses are still being found out
	m._p(Rect2(c - 165, BAND + 100, 330, 92), 3, "", func(d: MenuDraw):
		d.plate(Rect2(0, 0, 330, 92), MenuDraw.DARK, 0.85, 22)
		d.text(UiText.t("online.code" if code != "" else "online.invite"), Vector2(165, 20), 0.3, MenuDraw.WHITE2, 1, 1, 300)
		d.text(code.to_upper() if code != "" else UiText.t("online.getting" if late else "online.copy"), Vector2(165, 58), 0.82 if code != "" else 0.5, MenuDraw.GOLD, 1, 1, 300), copy).sig = ["code", code, late]
	m._p(Rect2(c - 165, BAND + 202, 330, 42), 3, "", func(d: MenuDraw):
		d.plate(Rect2(0, 0, 330, 42))
		_connection(d)).sig = "way " + _way()
	var alone := by_text() and p.is_host() and p.members.size() < 2
	var act := ("online.copy" if _copied == "" else "online.paste") if alone else "online.start" if p.is_host() else ("online.not_ready" if p.me().get("ready", false) else "menu.ready")
	m._p(Rect2(c - 135, BAND + 262, 270, 58), 3, "sel", func(d: MenuDraw):
		d.button(UiText.t(act), Color8(220, 120, 40) if act == "online.not_ready" else Color8(70, 180, 40), Rect2(0, 0, 270, 58), true, 0.5, "", _can_start() if act == "online.start" else not late), press_room).sig = [act, _can_start()]
	if p.id() == "direct":
		m._p(Rect2(c - 165, BAND + 326, 330, 24), 0, "", func(d: MenuDraw): d.text(UiText.t("online.address"), Vector2(165, 12), 0.25, MenuDraw.WHITE2, 1, 1, 330)).sig = "address"
	m._note(_status())
	m._hints = [["accept", "ok"]] + ([["sides", "online.here.short"]] if p.can_share() else []) + [["alt", "online.copy"]] + ([["alt2", "online.paste"]] if _free() and p.members.size() > 1 else []) + [["back", "online.leave"]]


## Who has which number: one Dictionary per player, that of his PC, with a name of his own and `pad`, the controller he has here.
func seated() -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	var same := {}               # two friends who gave no name are both called Luigi
	for q in p.members:
		for n in int(q.get("seats", 1)):
			var one := q.duplicate()
			same[q.name] = same.get(q.name, 0) + 1
			if same[q.name] > 1:
				one.name = UiText.t("online.player") % [short(q.name), same[q.name]]
			one.pad = ConsolesView.owner_of(n) if q.me and p.can_share() else ""
			out.append(one)
	return out


## One player more or less at this PC. The host gives the seats.
func seats(step: int) -> void:
	if not p.can_share():
		return
	var want := p.own_seats() + step
	if want < 1 or want > 3 or (step > 0 and p.players() > 3):
		UiSound.play("no")
		if step > 0:
			m._say(UiText.t("online.full"))
		return
	UiSound.play("cursor")
	p.set_seats(want)


func _card(d: MenuDraw, i: int, who: Dictionary) -> void:
	var here := not who.is_empty()
	d.soft(Rect2(0, 7, 282, 302), 22, 22, Color(0, 0, 0, 0.45))
	var edge: Array = [[Color8(255, 110, 96), Color8(196, 24, 34)], [Color8(110, 214, 100), Color8(24, 124, 48)]][i] if here else [Color8(150, 166, 196), Color8(92, 106, 138)]
	var inside: Array = [[Color8(255, 226, 214), Color8(240, 120, 110)], [Color8(224, 252, 214), Color8(110, 205, 116)]][i] if here else [Color8(120, 138, 172), Color8(78, 94, 130)]
	d.fill(Rect2(0, 0, 282, 302), 24, [[0.0, edge[0]], [1.0, edge[1]]])
	d.line(Rect2(0, 0, 282, 302), 24, 2, Color(1, 1, 1, 0.7), Color(1, 1, 1, 0.2))
	d.fill(Rect2(11, 11, 260, 280), 14, [[0.0, inside[0]], [1.0, inside[1]]])
	d.text(["1P", "2P"][i], Vector2(26, 34), 0.46, MenuDraw.ORANGE, 0, 1)
	if not here:
		d.text(UiText.t("online.wait"), Vector2(141, 210), 0.42, MenuDraw.WHITE2, 1, 1, 230)
		return
	m._draw_character(d, i, Vector2(141, 262), 0.23, false)
	if who.me:
		d.text(UiText.t("online.you"), Vector2(256, 34), 0.34, MenuDraw.WHITE2, 2, 1)
		if who.pad != "":
			d.text(who.pad, Vector2(141, 62), 0.26, MenuDraw.WHITE2, 1, 1, 250)
	if who.ready and not who.host:
		d.plate(Rect2(21, 222, 240, 56))
		d.text(UiText.t("menu.ready"), Vector2(141, 250), 0.62, MenuDraw.GREEN, 1, 1, 220)


## What the room plays: the host's choice.
func room_mode() -> String:
	var mode: String = p.settings.get("mode", GAMES[game])
	return mode if mode in GAMES else GAMES[game]


func _small_card(d: MenuDraw, i: int, who: Dictionary) -> void:
	var here := not who.is_empty()
	var col: Color = ConsolesView.COLOURS[i] if here else Color8(120, 136, 166)
	d.soft(Rect2(0, 5, 144, 212), 16, 16, Color(0, 0, 0, 0.45))
	d.rrect(Rect2(0, 0, 144, 212), 18, col)
	d.fill(Rect2(8, 8, 128, 196), 12, [[0.0, Color(1, 1, 1, 0.75)], [1.0, Color(1, 1, 1, 0.35)]])
	d.text("%dP" % (i + 1), Vector2(18, 28), 0.4, MenuDraw.ORANGE, 0, 1)
	if not here:
		d.text(UiText.t("online.wait"), Vector2(72, 116), 0.3, MenuDraw.WHITE2, 1, 1, 120)
		return
	d.icon(["im_star_02", "im_mameKinoko_02"][i - 2], Vector2(72, 92 if who.pad == "" else 108), 74 if who.pad == "" else 52)
	d.text(short(who.name), Vector2(72, 154), 0.3, MenuDraw.WHITE2, 1, 1, 120)
	if who.ready:
		d.text(UiText.t("menu.ready"), Vector2(72, 184), 0.36, MenuDraw.GREEN, 1, 1, 120)
	if who.me:
		d.text(UiText.t("online.you"), Vector2(130, 28), 0.28, MenuDraw.WHITE2, 2, 1)
		if who.pad != "":
			_lines(d, who.pad, Vector2(72, 62), 124, MenuDraw.WHITE2)


func _way() -> String:
	for q in p.members:
		if not q.me:
			return q.way if q.way != "" else "none"
	return "wait"


func _connection(d: MenuDraw) -> void:
	var way := _way()
	draw_bars(d, Vector2(20, 31), 20.0, {"direct": 4, "none": 1}.get(way, 0))
	d.text(UiText.t("online.way." + way), Vector2(186, 21), 0.34, MenuDraw.WHITE2, 1, 1, 256)


## A name that fits everywhere.
static func short(name: String) -> String:
	return name if name.length() <= 14 else name.left(13) + "\u2026"


## Signal bars, `at` is their lower left corner. n: how many of the four are lit.
static func draw_bars(d: MenuDraw, at: Vector2, h: float, n: int) -> void:
	var col: Color = [MenuDraw.YELLOW, Color8(255, 84, 60), Color8(255, 178, 30), Color8(170, 224, 60), Color8(96, 220, 70)][n]
	for i in 4:
		var q := Rect2(at.x + i * h * 0.38, at.y - h * (0.4 + i * 0.2), h * 0.28, h * (0.4 + i * 0.2))
		d.rrect(q.grow(h * 0.07), h * 0.12, MenuDraw.LINE)
		d.rrect(q, h * 0.07, col if i < n else Color8(92, 104, 140))


## Lit bars for a running game. `ping` in milliseconds, `loss` 0..1.
static func quality(ping: float, loss: float) -> int:
	if ping <= 0.0:
		return 0
	if ping > 260.0 or loss > 0.1:
		return 1
	if ping > 170.0 or loss > 0.04:
		return 2
	return 3 if ping > 80.0 or loss > 0.01 else 4


func _status() -> String:
	if p.members.size() < 2:
		if not by_text():
			return UiText.t("online.send")
		if p.invitation() == "":
			return UiText.t("online.host.0")
		if p.answered:
			return UiText.t("online.host.3")
		if _copied == "" or _copied != _invitation():
			return UiText.t("online.host.1" if _copied == "" else "online.host.new")
		return UiText.t("online.host.2" if clip == 1 else "online.host.2b")
	if all_ready():
		return UiText.t("online.all_ready" if p.is_host() else "online.host_starts")
	for q in p.members:
		if not q.ready and not q.me and not q.host:
			return UiText.t("online.waits") % short(q.name)
	return UiText.t("online.press_ready")


# --- Input --------------------------------------------------------------------------------------

func _can_start() -> bool:
	return p.is_host() and all_ready()


func _press(i: int) -> void:
	m.sel = i
	if i > 1:
		_change(i, 1)
		return
	var why := p.why_not() if p.why_not() != "" else _missing()
	if why != "" or working():
		problem = "" if working() else why
		UiSound.play("no")
		m._build()
		return
	problem = ""
	UiSound.play("decide")
	m._press_at = m.now
	if i == 0:
		_copied = ""
		_late = false
		p.create_room(_settings())
		m._build()
	elif by_text():
		page = Page.TEXT
		_copied = ""
		_taken = ""
		m._go(m.S.ONLINE)
		_ask_clip("online.clip.join")
	else:
		page = Page.CODE
		typed = ""
		cell = Vector2i(0, 1)
		m._go(m.S.ONLINE)


func _change(i: int, step: int) -> void:
	if working():
		UiSound.play("no")
		return
	problem = ""
	if i == 2:
		# Mario vs. Luigi, then co-op with file 1, 2, 3 of Vanilla and of Deluxe, then the minigames
		var pick := posmod((0 if game == 0 else 7 if game == 2 else 1 + file + (3 if deluxe else 0)) + step, 8)
		game = 2 if pick == 7 else mini(pick, 1)
		file = maxi(pick - 1, 0) % 3
		deluxe = game == 1 and pick > 3
	else:
		_use(posmod(list.find(p) + step, list.size()))
	m._moved()


func _to(at: Vector2i) -> void:
	if at != cell:
		cell = at
		m._moved()


func _key(c: String) -> void:
	match c:
		"<":
			typed = typed.left(-1)
			UiSound.play("back")
		"+": paste(_clipboard())
		"=": _join()
		_:
			if typed.length() < LONGEST:
				typed += c
				UiSound.play("cursor")
	if c != "=":
		problem = ""
	m._build()


## A code goes into the field. A whole invitation or a link is used at once.
func paste(text: String) -> void:
	text = text.strip_edges()
	if text == "":
		UiSound.play("no")
	elif text.length() > LONGEST:
		UiSound.play("decide")
		problem = ""
		_enter_room(text)
	else:
		typed = text
		UiSound.play("cursor")


func _enter_room(text: String) -> void:
	_since = m.now
	_copied = ""
	_late = false
	if by_text():
		page = Page.TEXT
	p.join(text)


func _join() -> void:
	if typed.length() < 4 or working():
		UiSound.play("no")
		return
	problem = ""
	UiSound.play("decide")
	_enter_room(typed)


func _toggle() -> void:
	UiSound.play("decide")
	p.set_ready(not p.me().get("ready", false))


func press_room() -> void:
	m._press_at = m.now
	if _can_start():
		UiSound.play("decide")
		p.start()
	elif by_text() and p.is_host() and p.members.size() < 2:
		if _copied == "" or _copied != _invitation():
			copy()
		else:
			answer()
	elif p.is_host():
		UiSound.play("no")
		m._say(_status())
	else:
		_toggle()


## The text for the next friend: in the minigames each one gets his own, for the first place that is free.
func _invitation() -> String:
	for n in [1, 2, 3] if room_mode() == "minigames" else [1]:
		if not p.members.any(func(q: Dictionary) -> bool: return q.id == str(n)):
			return p.invitation(n)
	return p.invitation(1)


## A friend without a service can still come: the host takes answers.
func _free() -> bool:
	return by_text() and p.is_host() and p.players() < (4 if room_mode() == "minigames" else 2)


# --- The two texts of friends without a service -------------------------------------------------

## Where the friend is: gets the invitation, waits a moment, sends the answer, waits for the host.
func step() -> Step:
	if not working():
		return Step.GET
	if _copied != "" and _copied == p.answer():
		return Step.SENT
	# A host whose router lets everybody in needs no answer: most of the time the room is there before anybody reads this
	return Step.WAIT if p.answer() == "" or m.now - _since < (6.0 if p.routers().friend_open else 2.5) else Step.SEND


func _clipboard() -> String:
	if not board.is_empty():
		return board[0]
	return DisplayServer.clipboard_get() if DisplayServer.has_feature(DisplayServer.FEATURE_CLIPBOARD) else ""


func _to_clipboard(text: String) -> void:
	if not board.is_empty():
		board[0] = text
	elif DisplayServer.has_feature(DisplayServer.FEATURE_CLIPBOARD):
		DisplayServer.clipboard_set(text)


## Asked once, before the first look: the clipboard belongs to the player.
func _ask_clip(question: String) -> void:
	if clip == 0 and (not board.is_empty() or DisplayServer.has_feature(DisplayServer.FEATURE_CLIPBOARD)):
		m.app.push(AskScreen.ask(UiText.t(question), func():
			clip = 1
			m._build()))
		clip = -1             # until somebody says Yes


## Once per frame on these pages: takes the friend's text as soon as it is copied, and draws the page again when something changed.
func _texts() -> void:
	var host := page == Page.ROOM and _free() and p.invitation() != ""
	if clip == 1 and m.now >= _look_at and (host and _copied != "" or page == Page.TEXT and step() == Step.GET):
		_look_at = m.now + LOOK
		var word: String = p.find_text(_clipboard())
		if word != "" and word != _taken and word != _copied:
			_taken = word
			use_text(word)
	if page == Page.TEXT and clip == 1 and step() == Step.SEND:
		answer()
	if not _late and _waited() > (20.0 if _hopeless() else 45.0):
		_late = true
		m._build()
		if page == Page.ROOM:
			m.app.push(AskScreen.tell(ways_out()))
	var now := str([step(), _late, p.invitation() == "", _status(), seated().map(func(q: Dictionary) -> String: return q.pad)] if page == Page.ROOM else [step(), _late, p.answer() == ""])
	if now != _said:
		_said = now
		m._build()


## Seconds since both PCs know each other and still found no way. 0 = one of them does not know yet.
func _waited() -> float:
	if page == Page.ROOM:
		return m.now - _since if p.is_host() and p.answered and p.members.size() < 2 else 0.0
	return m.now - _since if step() == Step.SENT else 0.0


## Two difficult routers do not find each other, but for one kind whose ports can be calculated.
func _hopeless() -> bool:
	var r: Dictionary = p.routers()
	return r.own in ["hard", "steps"] and r.friend in ["hard", "steps"] and not (r.own == "steps" and r.friend == "steps") and not r.open and not r.friend_open


## What the players can change when there is no way
func ways_out() -> String:
	var r: Dictionary = p.routers()
	var how := UiText.t("online.out.how") % [r.port, r.home]
	if _hopeless():
		return UiText.t("online.out.both") + " " + how
	if r.own in ["hard", "steps"]:
		return UiText.t("online.out.own") + " " + how
	return UiText.t("online.out.friend" if r.friend in ["hard", "steps"] else "online.out.none") + (" " + how if not r.friend in ["hard", "steps"] else "")


## The friend's text, from the clipboard or a key press: an invitation on the page TEXT, an answer in the own room
func use_text(text: String) -> void:
	problem = ""
	if page == Page.ROOM:
		if p.take_answer(text):
			_since = m.now
			_late = false
			UiSound.play("decide")
			m._say(UiText.t("online.host.3"))
	else:
		UiSound.play("decide")
		_enter_room(text)
	m._build()


func _text_page() -> void:
	m._header = UiText.t("online.join")
	var at := step()
	var w := 860.0
	var x: float = (m.V.x - w) / 2.0
	var names := ["online.friend.get", "online.friend.send", "online.friend.wait"]
	var on: int = {Step.GET: 0, Step.WAIT: 1, Step.SEND: 1, Step.SENT: 2}[at]
	for i in 3:                   # three steps, the one that counts now is bright
		m._p(Rect2(x, BAND - 6 + i * 62, w, 54), 1, "", func(d: MenuDraw):
			d.plate(Rect2(0, 0, w, 54), MenuDraw.DARK, 0.9 if i == on else 0.45, 18)
			d.circle(Vector2(32, 27), 18, Color8(70, 180, 40) if i < on else Color8(220, 120, 40) if i == on else Color8(92, 106, 138))
			d.text(str(i + 1), Vector2(32, 27), 0.42, MenuDraw.WHITE2, 1, 1)
			d.text(UiText.t(names[i]), Vector2(66, 27), 0.42, MenuDraw.GOLD if i == on else MenuDraw.WHITE2 if i < on else MenuDraw.GREY, 0, 1, w - 90)).sig = ["step", i, on]
	var words := problem
	if words == "":
		words = ways_out() if _late else UiText.t(["online.get.help" if clip == 1 else "online.get.key", "online.friend.near", "online.send.help", "online.sent.help"][at])
	m._p(Rect2(x, BAND + 188, w, 104), 2, "", func(d: MenuDraw):
		d.plate(Rect2(0, 0, w, 104))
		var sc := 0.36
		while sc > 0.2 and MenuDraw.lines_of(words, sc, w - 40).size() * sc * 82.0 > 96.0:
			sc -= 0.02
		var h := sc * 82.0
		d.text_box(words, Vector2(w / 2.0, 52 - MenuDraw.lines_of(words, sc, w - 40).size() * h / 2.0), sc, w - 40, h, MenuDraw.GOLD if problem != "" else MenuDraw.WHITE2, 1)).sig = ["words", words]
	var act: String = ["online.paste.invite", "", "online.copy.answer", "online.copy.again"][at]
	if act != "":
		m._p(Rect2(m.V.x / 2.0 - 220, BAND + 304, 440, 58), 3, "sel", func(d: MenuDraw): d.button(UiText.t(act), Color8(70, 180, 40), Rect2(0, 0, 440, 58), true, 0.46), answer).sig = act
	else:
		m._p(Rect2(m.V.x / 2.0 - 70, BAND + 304, 140, 58), 0, "", func(d: MenuDraw):
			for n in 3:
				d.circle(Vector2(30 + n * 40, 40 - 14.0 * maxf(0.0, sin(m.now * 5.0 - n * 0.8))), 9, Color(1, 1, 1, 0.9))).live = true
	m._hints = ([["accept", act]] if act != "" else []) + [["back", "online.leave"]]


## The button of the friend's page, and the host's button for the answer
func answer() -> void:
	if not by_text():
		return
	if page == Page.ROOM or step() == Step.GET:
		var text := _clipboard()
		_taken = p.find_text(text)
		if _taken == "" or _taken == _copied:
			UiSound.play("no")
			problem = "" if page == Page.ROOM else UiText.t("online.get.none")
			m._say(UiText.t("online.host.none" if page == Page.ROOM else "online.get.none"))
			m._build()
		else:
			use_text(text)
	elif p.answer() != "":
		_copied = p.answer()
		_since = m.now
		_to_clipboard(_copied)
		UiSound.play("decide")
		m._say(UiText.t("online.answer.copied"))
		m._build()


func copy() -> void:
	if room_mode() == "minigames" and p.is_host() and p.players() > 3:
		UiSound.play("no")
		m._say(UiText.t("online.full"))
		return
	var text := _invitation()
	if text == "":
		UiSound.play("no")
		return
	_to_clipboard(text)
	_copied = text
	UiSound.play("decide")
	m._say(UiText.t("online.copied"))
	m._build()
	if _free():
		_ask_clip("online.clip.host")


func nav(a: StringName) -> void:
	var step: int = {&"left": -1, &"up": -1, &"right": 1, &"down": 1}.get(a, 0)
	var side := a in [&"left", &"right"]
	match page:
		Page.HOME:
			if step != 0 and not side:
				m.sel = posmod(m.sel + step, _rows())
				problem = ""
				_check = ""
				m._moved()
			elif side and m.sel > 1:
				_change(m.sel, step)
			elif a == &"accept":
				_check = ""
				_press(m.sel)
			elif a == &"alt":
				test_connection()
		Page.CODE:
			if step != 0:
				_to(Vector2i(posmod(cell.x + (step if side else 0), 10), posmod(cell.y + (0 if side else step), KEYS.size())))
			elif a == &"accept":
				_key(KEYS[cell.y][cell.x])
			elif a == &"alt":
				_key("<")
			elif a == &"alt2":
				_join()
		Page.ROOM:
			if a == &"accept":
				press_room()
			elif a == &"alt":
				copy()
			elif a == &"alt2" and _free():
				answer()
			elif side:
				seats(step)
		Page.TEXT:
			if a == &"accept":
				answer()


## Typing on the keyboard writes the code. True when the event was used.
func grab(e: InputEvent) -> bool:
	if page in [Page.TEXT, Page.ROOM] and by_text() and e is InputEventKey and e.pressed and e.keycode == KEY_V and e.is_command_or_control_pressed():
		if page == Page.TEXT and step() == Step.GET or page == Page.ROOM and _free():
			answer()
		return true
	if page != Page.CODE or not e is InputEventKey or not e.pressed:
		return false
	if e.keycode in [KEY_ENTER, KEY_KP_ENTER]:
		_join()
	elif e.keycode == KEY_BACKSPACE:
		_key("<")
	elif e.keycode == KEY_V and e.is_command_or_control_pressed():
		_key("+")
	else:
		var c := char(e.unicode).to_lower() if e.unicode > 32 else ""
		if c == "" or not c in "abcdefghijklmnopqrstuvwxyz0123456789-":
			return false
		_key(c)
	return true


func back() -> void:
	match page:
		Page.HOME:
			close()
			m._go(m.S.WITH, 0)
		Page.CODE, Page.TEXT:
			close()
			problem = ""
			page = Page.HOME
			m._go(m.S.ONLINE, 1)
		Page.ROOM:
			m.app.push(AskScreen.ask(UiText.t("online.leave.sure"), func():
				p.leave()
				page = Page.HOME
				m._go(m.S.ONLINE, 0)))
