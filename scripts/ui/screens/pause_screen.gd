class_name PauseScreen
extends UiScreen
## The menu of this port, over the running game. The original pause menu (Start) is not touched: this one only stops the
## core from stepping while it is open.


func build() -> void:
	wall = false
	for e in [["resume", Color8(70, 180, 40), func(): app.resume()], ["graphics", Color8(220, 120, 40), _graphics],
			["options", Color8(110, 90, 210), func(): app.push(MainMenu.options())], ["controls", Color8(40, 160, 90), func(): app.push(MainMenu.controls())],
			["bug", Color8(210, 60, 60), func(): app.report_bug()],
			["menu", Color8(40, 150, 160), func(): app.push(AskScreen.ask(UiText.t("pause.leave.online" if app.online_with else "pause.leave"), app.leave_game))],
			["quit", Color8(90, 90, 100), func(): app.push(AskScreen.ask(UiText.t("pause.leave.online" if app.online_with else "pause.leave"), app.quit))]]:
		add(UiItem.make(e[0], UiText.t("pause." + e[0]), e[1], e[2]))
	prompts = [["updown", "select"], ["accept", "ok"], ["back", "pause.resume"]]
	opened()


func opened() -> void:
	item("graphics").label = UiText.t("pause.graphics") + ": " + UiText.t("opt.graphics.classic" if UiSettings.num("graphics") == 0 else "opt.graphics.deluxe")


func _graphics() -> void:
	app.switch_graphics()
	opened()


func place() -> void:
	for n in items.size():
		items[n].rect = Rect2(V.x / 2.0 - 220.0, V.y / 2.0 - 196.0 + n * 62.0, 440, 52)


func paint(d: MenuDraw) -> void:
	var e := ease_out(now / 0.16)
	d.rect(Rect2(Vector2.ZERO, V), Color(0, 0.02, 0.08, 0.5 * e))
	var b := Rect2(V.x / 2.0 - 262.0, V.y / 2.0 - 284.0, 524, 540)
	d.card(b.grow(8), 40)
	d.fill(b, 32, [[0.0, Color8(40, 66, 138)], [1.0, Color8(22, 34, 82)]])
	d.line(b, 32, 1.5, Color8(12, 18, 50), Color8(12, 18, 50))
	if app.online_with:
		d.info(UiText.t("pause.online"), Rect2(V.x / 2.0 - 260.0, V.y / 2.0 - 342.0, 520, 46), 0.34, MenuDraw.GOLD)
	d.text(UiText.t("pause.title"), Vector2(V.x / 2.0, V.y / 2.0 - 236.0), 0.76, MenuDraw.ORANGE, 1, 1)


func back() -> void:
	UiSound.play("pause")
	app.resume()
