class_name FakeGame
extends GameSource
## Made-up game for building and testing the UI without the core. The pictures are test cards, the numbers move by
## themselves, and touches do what the original bottom screen would do.

var d := {}
var t := 0.0
var blown := []                          # player and strength of the last blow()
var versus := false
var minigames := 0                       # players of open_minigames
var pens: Array[Vector2i] = []           # of the last frame
var touches: Array[Vector2i] = []       # every new touch, for tests
var inputs := 0                          # frames in which the game was allowed to see buttons
var auto := true
var wide := false
var paused := false
var started_with := {}
var stopped := ""
var opened := []
var can_open := true
var swapped := false
var own := false
var friend := {}
var _main: ImageTexture
var _sub: ImageTexture
var _down := false


func _init(scene := "level", wide_picture := false) -> void:
	wide = wide_picture
	show_scene(scene)


func show_scene(scene: String) -> void:
	d = {"scene": scene, "world": 1, "level": 1, "area": 1, "lives": 5, "coins": 27, "score": 41350, "time": 287,
		"star_coins": [true, false, false], "players": [{"position": [0, 0], "power": 1, "reserve": 2, "alive": true}],
		"progress": 0.32, "camera": [0, 0], "checkpoint": 0.55, "star_total": 14,
		"worlds": [true, true, false, true, false, false, false, false], "hud_in_picture": not wide}
	_main = null
	_sub = null


func start(mode: String, rom_path: String, _host: Node) -> String:
	started_with = {"mode": mode, "rom": rom_path}
	return ""


func open_file(file: int, who: int) -> bool:
	opened = [file, who]
	if can_open:
		show_scene("map")
	return can_open


func open_minigames(players: int) -> bool:
	minigames = players
	CoreInput.shared().party = players
	show_scene("minigame")
	return true


func open_versus() -> bool:
	versus = true
	CoreInput.shared().party = 2
	show_scene("level")
	return true


func is_versus() -> bool:
	return versus


func consoles() -> int:
	return 2 if versus else maxi(1, minigames)


func console_screens(_player: int) -> Array[Texture2D]:
	return [main_picture(), sub_picture()]


func blow(who: int, strength: int) -> void:
	blown = [who, strength]


func stop(keep_save := true) -> void:
	stopped = "kept" if keep_save else "dropped"


## In `touches` player 2 has 256 more in x, player 3 has 512 more ...
func advance(delta: float, list: Array[Vector2i], input: bool) -> void:
	pens = list.duplicate()
	var touch := NO_TOUCH
	for i in 4:
		if pens[i] != NO_TOUCH:
			touch = pens[i] + Vector2i(256 * i, 0)
	if paused:
		return
	inputs += 1 if input else 0
	if auto:
		t += delta
		d.time = maxi(0, 287 - int(t * 2.4))
		if d.scene == "level":
			d.progress = fposmod(0.32 + t * 0.02, 1.0)
	var down := touch != NO_TOUCH
	if down and not _down:
		touches.append(touch)
		_touched(touch)
	_down = down


func _touched(p: Vector2i) -> void:
	if d.scene == "level" and p.x >= 184 and p.y >= 120 and p.x >> 8 < d.players.size():
		d.players[p.x >> 8].reserve = 0
	elif d.scene == "map":
		for i in 8:
			if Rect2i(HudView.WORLD_SPOTS[i] - Vector2i(16, 16), Vector2i(33, 33)).has_point(p):
				if d.worlds[i]:
					d.world = i + 1


func set_paused(on: bool) -> void:
	paused = on


func state() -> Dictionary:
	return d


func connection() -> Dictionary:
	return friend


func draws_itself() -> bool:
	return own


func main_on_top() -> bool:
	return not swapped


func main_picture() -> Texture2D:
	if _main == null:
		_main = _card(Vector2i(426 if wide else 256, 240 if wide else 192), false)
	return _main


func sub_picture() -> Texture2D:
	if _sub == null:
		_sub = _card(Vector2i(256, 192), true)
	return _sub


## Test card: sky, hills and blocks in flat colours, with a one pixel grid mark to judge scaling.
func _card(size: Vector2i, bottom: bool) -> ImageTexture:
	var img := Image.create_empty(size.x, size.y, false, Image.FORMAT_RGBA8)
	if bottom and d.scene != "minigame":
		img.fill(Color8(226, 218, 210))
		img.fill_rect(Rect2i(8, 40, 240, 60), Color8(178, 178, 178))
	elif d.scene == "map":
		img.fill(Color8(60, 140, 220))
		img.fill_rect(Rect2i(0, size.y / 2 - 30, size.x, 60), Color8(110, 190, 80))
		img.fill_rect(Rect2i(20, size.y / 2 - 4, size.x - 40, 8), Color8(236, 214, 150))
		for i in 6:
			img.fill_rect(Rect2i(30 + i * (size.x - 80) / 5, size.y / 2 - 8, 16, 16), Color8(220, 50, 40))
	else:
		for y in size.y:
			img.fill_rect(Rect2i(0, y, size.x, 1), Color8(110, 170, 250).lerp(Color8(190, 225, 255), float(y) / size.y))
		for i in range(0, size.x, 90):
			for y in 60:
				var w := int(80 * sqrt(1.0 - pow(1.0 - y / 60.0, 2)))
				img.fill_rect(Rect2i(i + 40 - w / 2, size.y - 90 + y, w, 1), Color8(90, 190, 110))
		img.fill_rect(Rect2i(0, size.y - 32, size.x, 32), Color8(196, 124, 60))
		img.fill_rect(Rect2i(0, size.y - 32, size.x, 6), Color8(70, 190, 40))
		for i in 4:
			img.fill_rect(Rect2i(size.x / 2 + i * 16, size.y - 90, 15, 15), Color8(240, 180, 40))
	img.fill_rect(Rect2i(size.x / 2 - 40, size.y / 2, 1, 16), Color.BLACK)
	for i in 8:
		img.set_pixel(size.x / 2 - 36 + i * 2, size.y / 2, Color.BLACK)
	return ImageTexture.create_from_image(img)
