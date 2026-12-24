class_name CoreNames
## Actions, kinds of device, names of their buttons, and the buttons each action starts with.
##
## One button or stick direction is written as a short code, the same everywhere (profiles, bindings, tests):
##     k<number>   key, by its place on the keyboard
##     b<number>   button
##     a<number>+  a<number>-   one direction of an axis. 0 1 left stick x y, 2 3 right stick x y, 4 5 triggers. y- is up

## Order = bit in the DS button word for the first 12 (PADB_ in core/hw/hw.h). The rest are for the engine side.
const ACTIONS: Array[String] = ["a", "b", "select", "start", "right", "left", "up", "down", "r", "l", "x", "y",
	"use_item", "swap_screens", "menu", "graphics"]
const DS_ACTIONS := 12
const DS_MASK := (1 << DS_ACTIONS) - 1

const ACTION_NAMES := {
	"up": "Up", "down": "Down", "left": "Left", "right": "Right",
	"a": "A (jump, OK)", "b": "B (jump, back)", "x": "X (run)", "y": "Y (run)",
	"l": "L", "r": "R", "start": "Start (pause)", "select": "Select",
	"use_item": "Use stored item", "swap_screens": "Other screen", "menu": "Options menu",
	"graphics": "Classic / Deluxe picture",
}
## The order in which a settings screen lists them.
const LIST_ORDER: Array[String] = ["up", "down", "left", "right", "a", "b", "x", "y", "l", "r", "start", "select",
	"use_item", "swap_screens", "menu", "graphics"]

const KEYBOARD := "keyboard"
const ADAPTER := "gamecube"          # a port of a GameCube adapter that our own module reads
const GC_PAD := "gamecube_pad"       # a GameCube controller that the engine reads (adapter in PC mode)
const XBOX := "xbox"
const PLAYSTATION := "playstation"
const SWITCH := "switch"
const GENERIC := "generic"

const STICKS := {"a0-": "Stick left", "a0+": "Stick right", "a1-": "Stick up", "a1+": "Stick down",
	"a2-": "R-stick left", "a2+": "R-stick right", "a3-": "R-stick up", "a3+": "R-stick down",
	"a4+": "Left trigger", "a5+": "Right trigger", "b11": "D-pad up", "b12": "D-pad down", "b13": "D-pad left",
	"b14": "D-pad right"}
const NAMES := {
	ADAPTER: {"b0": "A", "b1": "B", "b2": "X", "b3": "Y", "b4": "D-pad left", "b5": "D-pad right", "b6": "D-pad down",
		"b7": "D-pad up", "b8": "Start", "b9": "Z", "b10": "R click", "b11": "L click", "a4+": "L", "a5+": "R",
		"a2-": "C-stick left", "a2+": "C-stick right", "a3-": "C-stick up", "a3+": "C-stick down"},
	# Button places of the engine's GameCube mapping (A south, X east, B west, Y north, Z right shoulder), seen with the adapter's signals.
	GC_PAD: {"b0": "A", "b1": "X", "b2": "B", "b3": "Y", "b6": "Start", "b10": "Z", "a4+": "L", "a5+": "R",
		"a2-": "C-stick left", "a2+": "C-stick right", "a3-": "C-stick up", "a3+": "C-stick down"},
	XBOX: {"b0": "A", "b1": "B", "b2": "X", "b3": "Y", "b4": "View", "b5": "Xbox", "b6": "Menu", "b7": "LS", "b8": "RS",
		"b9": "LB", "b10": "RB", "b15": "Share", "a4+": "LT", "a5+": "RT"},
	PLAYSTATION: {"b0": "Cross", "b1": "Circle", "b2": "Square", "b3": "Triangle", "b4": "Create", "b5": "PS", "b6": "Options",
		"b7": "L3", "b8": "R3", "b9": "L1", "b10": "R1", "b15": "Mute", "b20": "Touchpad", "a4+": "L2", "a5+": "R2"},
	SWITCH: {"b0": "B", "b1": "A", "b2": "Y", "b3": "X", "b4": "Minus", "b5": "Home", "b6": "Plus", "b7": "Left stick press",
		"b8": "Right stick press", "b9": "L", "b10": "R", "b15": "Capture", "a4+": "ZL", "a5+": "ZR"},
	GENERIC: {},
}

const KIND_NAMES := {KEYBOARD: "Keyboard", ADAPTER: "GameCube controller", GC_PAD: "GameCube controller", XBOX: "Xbox controller",
	PLAYSTATION: "PlayStation controller", SWITCH: "Switch controller", GENERIC: "Controller"}


static func code_name(kind: String, code: String) -> String:
	if code == "":
		return ""
	if code.begins_with("k"):
		var key := int(code.substr(1)) as Key
		var here := DisplayServer.keyboard_get_keycode_from_physical(key) if DisplayServer.get_name() != "headless" else key
		var text := OS.get_keycode_string(here if here != KEY_NONE else key)
		return text if text != "" else "Key %d" % key
	var own: Dictionary = NAMES.get(kind, {})
	if own.has(code):
		return own[code]
	if kind != ADAPTER and STICKS.has(code) or code.begins_with("a") and STICKS.has(code):
		return STICKS[code]
	return "Button %d" % (int(code.substr(1)) + 1) if code.begins_with("b") else "Axis %s" % code.substr(1)


static func is_code(kind: String, code: String) -> bool:
	if code.length() < 2 or code.length() > 12:
		return false
	var number := code.substr(1)
	match code[0]:
		"k": return kind == KEYBOARD and number.is_valid_int() and int(number) > 0
		"b": return kind != KEYBOARD and number.is_valid_int() and int(number) in range(0, 64)
		"a": return kind != KEYBOARD and number[-1] in "+-" and number.left(-1).is_valid_int() and int(number.left(-1)) in range(0, 10)
	return false


## Which kind of controller the engine found. ids: from Input.get_joy_info.
static func kind_of(name: String, vendor: int, product: int) -> String:
	var n := name.to_lower()
	if n.contains("gamecube") or vendor == 0x0079 and product in [0x1843, 0x1844, 0x1846] or vendor == 0x057e and product == 0x0337:
		return GC_PAD
	if vendor == 0x054c or n.contains("playstation") or n.contains("dualsense") or n.contains("dualshock") or n.begins_with("ps3") \
			or n.begins_with("ps4") or n.begins_with("ps5"):
		return PLAYSTATION
	if vendor == 0x057e or n.contains("switch") or n.contains("joy-con") or n.contains("nintendo"):
		return SWITCH
	if vendor == 0x045e or n.contains("xbox") or n.contains("xinput") or n.contains("x-box"):
		return XBOX
	return GENERIC


## Two bindings per action. On a pad the buttons are taken by place: DS A is the right one, B the lower one.
## On a GameCube controller A and X jump, B and Y run.
## raw: the engine has no table for this pad, so its buttons come in the order of the maker. Old pads agree on this much: the two
## in the middle (2, 3) are the lower and the right one, 5 to 8 are at the shoulders, 9 is Select, 10 is Start.
static func default_bindings(kind: String, raw := false) -> Dictionary:
	if raw:
		return {"up": ["b11", "a1-"], "down": ["b12", "a1+"], "left": ["b13", "a0-"], "right": ["b14", "a0+"], "a": ["b2", ""],
			"b": ["b1", ""], "x": ["b3", ""], "y": ["b0", ""], "l": ["b4", "b6"], "r": ["b5", "b7"], "start": ["b9", ""],
			"select": ["b8", ""], "use_item": ["a3-", ""], "swap_screens": ["a3+", ""], "menu": ["", ""], "graphics": ["", ""]}
	match kind:
		KEYBOARD:
			return {"up": _keys(KEY_UP, KEY_W), "down": _keys(KEY_DOWN, KEY_S), "left": _keys(KEY_LEFT, KEY_A),
				"right": _keys(KEY_RIGHT, KEY_D), "b": _keys(KEY_SPACE, KEY_Z), "y": _keys(KEY_SHIFT, KEY_X), "a": _keys(KEY_C),
				"x": _keys(KEY_V), "l": _keys(KEY_COMMA), "r": _keys(KEY_PERIOD), "start": _keys(KEY_ENTER),
				"select": _keys(KEY_BACKSPACE), "use_item": _keys(KEY_Q), "swap_screens": _keys(KEY_TAB), "menu": _keys(KEY_ESCAPE), "graphics": _keys(KEY_G)}
		ADAPTER:
			return {"up": ["b7", "a1-"], "down": ["b6", "a1+"], "left": ["b4", "a0-"], "right": ["b5", "a0+"], "a": ["b0", ""],
				"y": ["b1", ""], "b": ["b2", ""], "x": ["b3", ""], "l": ["a4+", "b11"], "r": ["a5+", "b10"], "start": ["b8", ""],
				"select": ["b9", ""], "use_item": ["a3-", ""], "swap_screens": ["a3+", ""], "menu": ["", ""], "graphics": ["", ""]}
		GC_PAD:
			return {"up": ["b11", "a1-"], "down": ["b12", "a1+"], "left": ["b13", "a0-"], "right": ["b14", "a0+"], "a": ["b0", ""],
				"y": ["b2", ""], "b": ["b1", ""], "x": ["b3", ""], "l": ["a4+", ""], "r": ["a5+", ""], "start": ["b6", ""],
				"select": ["b10", ""], "use_item": ["a3-", ""], "swap_screens": ["a3+", ""], "menu": ["", ""], "graphics": ["", ""]}
	return {"up": ["b11", "a1-"], "down": ["b12", "a1+"], "left": ["b13", "a0-"], "right": ["b14", "a0+"], "a": ["b1", ""],
		"b": ["b0", ""], "x": ["b3", ""], "y": ["b2", ""], "l": ["b9", "a4+"], "r": ["b10", "a5+"], "start": ["b6", ""],
		"select": ["b4", ""], "use_item": ["b8", "a3-"], "swap_screens": ["b7", "a3+"], "menu": ["", ""], "graphics": ["", ""]}


static func _keys(first: Key, second := KEY_NONE) -> Array:
	return ["k%d" % first, "k%d" % second if second != KEY_NONE else ""]
