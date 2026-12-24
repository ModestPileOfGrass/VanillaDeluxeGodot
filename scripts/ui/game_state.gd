class_name GameState
extends RefCounted
## The only place that reads the core's state dictionary (docs/CORE_INTERFACE.md). Everything in the UI uses the
## fields below. Missing keys keep a safe value, so an older or newer core never breaks the UI.
## Keys marked "extra" are not in the interface document yet; docs/ONE_SCREEN.md explains each one.

const NODE_WORDS := {"A": 9, "B": 10, "C": 11, "ghost": 12, "tower": 13, "castle": 14, "tower2": 21, "castle2": 22, "house": 23, "cannon": 16, "pipe": 15}

var scene := "none"            # none, title, map, level, minigame, ending, intro
var sub := "none"              # what the bottom screen is for: none, panel, map, menu, touch, picture
var world := 1                 # 1..8
var node := 1                  # the game's own number for the kind of course (1..8, 9 A, 12 ghost house, 13 tower ...)
var lives := 0
var coins := 0
var score := 0
var time := 0
var star_coins: Array[bool] = [false, false, false]
var star_total := -1           # extra: Star Coins in hand, -1 unknown
var progress := 0.0
var checkpoint := -1.0         # extra: 0..1, below 0 for none
var character := 0             # extra: 0 Mario, 1 Luigi
var me := 0                    # co-op online: whose PC this is, 0 = player 1. Set from outside
var pair := false              # two play on this PC. Set from outside
var second := {}               # then player 2: {character, reserve, kind, ready}. Empty = he is not in the level
var reserve := 0               # 0 none, 1 mushroom, 2 fire flower, 3 shell, 4 mini, 5 mega
var battle: Array = []         # Mario vs. Luigi: own Big Stars, those of the other one, how many win
var reserve_kind := 0          # Deluxe mode, which flower: 0 fire, 1 ice, 2 propeller, 3 acorn
var reserve_ready := false     # extra: a touch would use the item now
var worlds: Array[bool] = [true, false, false, false, false, false, false, false]   # extra: worlds that can be touched
var panel: Array = []          # how the game draws them now: size of the three Star Coins, of the item, its turn, its height. Empty = not known
var alive := true
var paused := false            # extra: the game's own pause menu is open
var wallpaper := 0             # extra: 0..4
var challenge := false         # extra: Challenge mode marker
var mic := false               # extra: the game listens to the microphone
var hud_in_picture := true     # extra: coins and time are already part of the main picture

var bonus := false             # extra: Toad House and the like, no course and no Star Coins

var keys := {}                 # what the last dictionary held, so the HUD can leave out what nobody knows
var _known := false


## Takes the dictionary of the last step. Returns what changed: "coin", "life", "star0".."star2", "item_new",
## "item_used", "scene".
func update(d: Dictionary) -> Array[String]:
	var ev: Array[String] = []
	d = _plain(d)
	keys = d
	var old_scene := scene
	var old_stars := star_coins.duplicate()
	var old_reserve := reserve
	var old_lives := lives
	var old_coins := coins
	scene = str(d.get("scene", scene))
	world = clampi(_int(d, "world", world), 1, 8)
	node = _node(d)
	lives = clampi(_int(d, "lives", lives), 0, 99)
	coins = clampi(_int(d, "coins", coins), 0, 99)
	score = clampi(_int(d, "score", score), 0, 99999999)
	time = clampi(_int(d, "time", time), 0, 999)
	var part := _num(d, "progress", progress)
	if part >= 0.0:            # below 0: not on the course right now, the original keeps the last place
		progress = minf(part, 1.0)
	var stars = d.get("star_coins")
	if stars is Array:
		for i in 3:
			star_coins[i] = i < stars.size() and bool(stars[i])
	var players = d.get("players")
	battle = d.battle if d.get("battle") is Array and d.battle.size() == 3 else []
	second = {}
	var own := {}
	if players is Array and players.size() > 0 and players[0] is Dictionary:
		# Mario vs. Luigi: the own player comes first. Campaign: player 1 comes first
		var p: Dictionary = players[me if battle.is_empty() and me < players.size() else 0]
		own = p
		if pair and battle.is_empty() and players.size() > 1:
			var q: Dictionary = players[1 - me]
			second = {"character": clampi(_int(q, "character", 1), 0, 1), "reserve": clampi(_int(q, "reserve", 0), 0, 5), "kind": clampi(_int(q, "box_kind", 0), 0, 3), "ready": bool(q.get("ready", false))}
		reserve = clampi(_int(p, "reserve", reserve), 0, 5)
		reserve_kind = clampi(_int(p, "box_kind", 0), 0, 3) if reserve == 2 else 0
		alive = bool(p.get("alive", alive))
		character = clampi(_int(p, "character", character), 0, 1)
	elif d.has("character"):   # on the map nobody stands in a level
		character = clampi(_int(d, "character", 0), 0, 1) ^ me
	star_total = _int(d, "star_total", star_total)
	checkpoint = _num(d, "checkpoint", -1.0)
	paused = bool(d.get("paused", false))
	reserve_ready = bool(own.ready) if own.has("ready") else bool(d.get("reserve_ready", scene == "level" and reserve > 0 and alive and not paused))
	wallpaper = clampi(_int(d, "wallpaper", wallpaper), 0, 4)
	challenge = bool(d.get("challenge", false))
	mic = bool(d.get("blow", false))
	bonus = bool(d.get("bonus", node in [0, 17, 18, 19, 23]))
	hud_in_picture = bool(d.get("hud_in_picture", true))
	var p: Variant = d.get("panel", [])
	panel = p if p is Array and p.size() == 6 else []
	if not panel.is_empty():                    # a coin that was just taken appears when the game puts it there
		for i in 3: star_coins[i] = star_coins[i] and int(panel[i]) > 0
	var w = d.get("worlds")
	if w is Array:
		for i in 8:
			worlds[i] = i < w.size() and bool(w[i])
	worlds[world - 1] = true
	sub = str(d.get("sub", {"title": "menu", "map": "map", "level": "panel", "minigame": "touch", "ending": "picture"}.get(scene, "none")))
	if _known:
		if scene != old_scene:
			ev.append("scene")
		else:
			for i in 3:
				if star_coins[i] and not old_stars[i]:
					ev.append("star%d" % i)
			if reserve != old_reserve:
				ev.append("item_new" if reserve > 0 else "item_used")
			if lives > old_lives:
				ev.append("life")
			if coins != old_coins:
				ev.append("coin")
	_known = true
	return ev


## The core reports the game's own variables: worlds counted from 0, the time in 4096 parts of a second, and the place
## on the map instead of the kind of course. This turns them into the numbers of the interface document.
static func _plain(d: Dictionary) -> Dictionary:
	if not d.has("kind") or not d.has("turn"):
		return d
	d = d.duplicate()
	if d.has("world"):
		d.world = int(d.world) + 1
	if d.has("time"):
		d.time = (int(d.time) + 0xfff) >> 12     # rounding of CourseScene::RefreshCounterDigits
	if not d.has("node"):
		d.node = -1
	return d


func knows(key: String) -> bool:
	if key == "reserve":
		var p = keys.get("players")
		return p is Array and p.size() > 0 and p[0] is Dictionary and p[0].has("reserve")
	return keys.has(key)


## Pages of Mario vs. Luigi that can be used with buttons: rules and course, opponent, result. There A must stay A. All other
## touch parts, also the list of the minigames, only read the stylus.
const BUTTON_PAGES := [5, 6, 10]


func a_touches() -> bool:
	return sub == "touch" and not _int(keys, "kind", 0) in BUTTON_PAGES


## The original shows no place markers in ghost houses, cannons and Toad Houses (DrawPanel in sub_screen_panel.cpp).
func has_course() -> bool:
	return battle.is_empty() and not bonus and not node in [12, 16] and knows("progress")


func _node(d: Dictionary) -> int:
	if d.has("node"):
		return clampi(_int(d, "node", node), -1, 23)
	var l = d.get("level", node)
	if l is String:
		var s: String = l.get_slice("-", l.count("-"))
		return int(s) if s.is_valid_int() else int(NODE_WORDS.get(s, NODE_WORDS.get(s.to_lower(), 1)))
	return clampi(int(l), 0, 23) if l is int or l is float else node


static func _int(d: Dictionary, key: String, other: int) -> int:
	var v = d.get(key, other)
	return int(v) if v is int or v is float else other


static func _num(d: Dictionary, key: String, other: float) -> float:
	var v = d.get(key, other)
	return float(v) if v is int or v is float else other
