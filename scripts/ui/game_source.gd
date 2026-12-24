class_name GameSource
extends RefCounted
## What the UI needs from the running game. RunnerSource does it for the real game, FakeGame for tests. The UI calls
## nothing else, and never changes the game except through touch and buttons.

const NO_TOUCH := Vector2i(-1, -1)

var online: NetProvider           # set before start() when this is an online game
var online_file := -1             # co-op as the host: the own file 0 to 2 that keeps the progress
var on_note := Callable()          # (text): something the player should be told in one line
var on_crash := Callable()        # called with the reason when the game ended by itself. What it had saved is on disk


## Starts the game with a ROM and the save of a mode. Nodes go below `host`. Returns "" or what went wrong.
func start(_mode: String, _rom_path: String, _host: Node) -> String: return ""
## Loads file 0 to 2 of the save, new or not, with Mario (0) or Luigi (1), and goes straight to the world map. Called right
## after start(). False when this is not possible: then the game shows its own title and file screens.
func open_file(_file: int, _player: int) -> bool: return false
## The minigames for 1 to 4 players, each with a console of his own on this PC. Called right after start().
func open_minigames(_players: int) -> bool: return false
## Mario vs. Luigi for two on this PC, each with a view of his own.
func open_versus() -> bool: return false
func is_versus() -> bool: return false
## How many consoles are on this PC: more than 1 only in the minigames and in Mario vs. Luigi.
func consoles() -> int: return 1
## Upper and lower screen of one of them.
func console_screens(_player: int) -> Array[Texture2D]: return []
## Called once per drawn frame before the game steps. `pens`: where each of the 4 players touches the bottom screen (256 x 192),
## or NO_TOUCH.
## `input` is false while a menu is open or while the button that closed it is still held.
func advance(_delta: float, _pens: Array[Vector2i], _input: bool) -> void: pass
## Called once per drawn frame after the game steps.
func collect() -> void: pass
## How strong a player blows, 0 to 7, for the next steps.
func blow(_player: int, _strength: int) -> void: pass
func set_paused(_on: bool) -> void: pass
## keep_save false: the save on disk was just replaced and must not be written over.
func stop(_keep_save := true) -> void: pass
## Picture with the action: 256 x 192, or wider when the core draws more of the level. The other one is the "sub" picture.
func main_picture() -> Texture2D: return null
func sub_picture() -> Texture2D: return null
## Its size in DS pixels. The texture may have more pixels than that.
func main_size() -> Vector2:
	var t := main_picture()
	return t.get_size() if t else Vector2(256, 192)
## How many of these pixels lie left of the corner of the DS picture.
func ds_left() -> float: return 0.0
## Told by the UI: what a single picture may fill (ZERO: both are on show) and how large the main one is now, in pixels.
func fit(_room: Vector2, _now: Vector2) -> void: pass
## False while the game shows its action on the lower screen (bonus rooms). One Screen always follows the action.
func main_on_top() -> bool: return true
func state() -> Dictionary: return {}
## True while the game draws its own whole picture behind the UI (Deluxe graphics). Then the pictures above are not shown.
func draws_itself() -> bool: return false
## Asks for the two DS pictures also while the game draws itself, for example to show the bottom screen.
func need_pictures(_on: bool) -> void: pass
## Co-op online: whose PC this is, 0 = player 1
func own_place() -> int:
	return int(online.link.status().get("room", {}).get("place", 0)) if online and online.link else 0
## Number of the first player on this PC, 0 = player 1. Another one only online with several players at the other PCs.
func first_player() -> int: return 0
## Two play on this PC.
func two_here() -> bool: return online == null and CoreInput.shared().party > 1
## The other player of an online game, for the small display: {name, ping (milliseconds), loss (0..1), message}. {} = offline.
func connection() -> Dictionary:
	if online == null or online.link == null:
		return {}
	var s := online.link.status()
	for q: Dictionary in s.get("game", {}).get("players", []):       # one per PC
		if int(q.place) != int(s.game.get("own", s.get("room", {}).get("place", 0))):
			return {"name": q.name, "ping": float(q.ping), "loss": float(q.loss), "message": s.game.get("message", "")}
	return {}
