class_name UiPrompt
## Button pictures for the button line, for the device used last.

const LETTERS := {
	"xbox": {"accept": "A", "back": "B", "tabs": "LB RB", "touch": "RS", "peek": "LS", "menu": "View", "sides": "lr", "updown": "ud", "alt": "X", "alt2": "Y"},
	"nintendo": {"accept": "A", "back": "B", "tabs": "L R", "touch": "RS", "peek": "LS", "menu": "-", "sides": "lr", "updown": "ud", "alt": "X", "alt2": "Y"},
	"playstation": {"accept": "cross", "back": "circle", "tabs": "L1 R1", "touch": "R3", "peek": "L3", "menu": "Create", "sides": "lr", "updown": "ud", "alt": "square", "alt2": "triangle"},
	"keys": {"accept": "Enter", "back": "Esc", "tabs": "Q E", "touch": "Q", "peek": "Tab", "menu": "Esc", "sides": "lr", "updown": "ud", "alt": "C", "alt2": "V"}}

## The real bindings, from UiPads.words: action name -> text
static var override := {}


static func words(action: String) -> PackedStringArray:
	var kind := UiNav.picture_kind()
	var w: String = override.get(action, LETTERS.get(kind, LETTERS.keys).get(action, "?"))
	if kind != "keys" and action in ["accept", "back"] and not override.has(action) and kind != "nintendo":
		# Bottom and right button swapped by the player's setting
		var swapped := UiNav.confirm_button() == JOY_BUTTON_B
		var other: String = LETTERS[kind]["back" if action == "accept" else "accept"]
		w = other if swapped else w
	if kind == "nintendo" and action in ["accept", "back"] and UiNav.confirm == "bottom" and not UiNav.gamecube:
		w = "B" if action == "accept" else "A"
	return w.split(" ")   # a hard space stays inside one button
