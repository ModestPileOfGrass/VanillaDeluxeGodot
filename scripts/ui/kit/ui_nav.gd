class_name UiNav
extends RefCounted
## Turns keyboard, controller and stick input into menu steps: up, down, left, right, accept, back, tab_prev,
## tab_next, alt. Handles repeat, and remembers which device was used last so the right button pictures show.

const DELAY := 0.34      # seconds before a held direction repeats
const REPEAT := 0.085
const STICK_ON := 0.55
const STICK_OFF := 0.35

const KEYS := {
	KEY_UP: &"up", KEY_W: &"up", KEY_DOWN: &"down", KEY_S: &"down", KEY_LEFT: &"left", KEY_A: &"left", KEY_RIGHT: &"right", KEY_D: &"right",
	KEY_ENTER: &"accept", KEY_KP_ENTER: &"accept", KEY_SPACE: &"accept", KEY_Z: &"accept",
	KEY_ESCAPE: &"back", KEY_BACKSPACE: &"back", KEY_X: &"back",
	KEY_C: &"alt", KEY_DELETE: &"alt", KEY_V: &"alt2",
	KEY_Q: &"tab_prev", KEY_PAGEUP: &"tab_prev", KEY_E: &"tab_next", KEY_PAGEDOWN: &"tab_next", KEY_TAB: &"tab_next"}
const PAD := {
	JOY_BUTTON_DPAD_UP: &"up", JOY_BUTTON_DPAD_DOWN: &"down", JOY_BUTTON_DPAD_LEFT: &"left", JOY_BUTTON_DPAD_RIGHT: &"right",
	JOY_BUTTON_LEFT_SHOULDER: &"tab_prev", JOY_BUTTON_RIGHT_SHOULDER: &"tab_next", JOY_BUTTON_START: &"accept", JOY_BUTTON_BACK: &"back"}
## A GameCube controller has the big A in the middle and B at its left: the letters count there, not the places.
const GAMECUBE := {JOY_BUTTON_A: &"accept", JOY_BUTTON_X: &"back", JOY_BUTTON_B: &"alt", JOY_BUTTON_Y: &"alt2"}
## DS button bits, for controllers that are read outside the engine (see feed_bits)
const BITS := {1: &"accept", 2: &"back", 8: &"accept", 16: &"right", 32: &"left", 64: &"up", 128: &"down", 256: &"tab_next", 512: &"tab_prev", 1024: &"alt", 2048: &"alt2"}
const REPEATS := [&"up", &"down", &"left", &"right"]

static var device := "keys"            # keys, xbox, nintendo, playstation, mouse
static var confirm := "auto"           # auto, bottom, right
static var pictures := "auto"
static var gamecube := false           # the pad used last is a GameCube controller that the engine reads (adapter in PC mode)

var _held := {}        # source -> action
var _timer := {}       # action -> seconds until the next repeat
var _bits := 0


static func pad_kind(name: String) -> String:
	var n := name.to_lower()
	for w in ["nintendo", "switch", "joy-con", "pro controller", "gamecube", "mayflash", "wii"]:
		if w in n:
			return "nintendo"
	for w in ["playstation", "dualsense", "dualshock", "sony", "ps3", "ps4", "ps5", "wireless controller"]:
		if w in n:
			return "playstation"
	return "xbox"


static func picture_kind() -> String:
	if pictures != "auto":
		return pictures
	return "keys" if device == "mouse" else device


static func confirm_button() -> JoyButton:
	var right := confirm == "right" or (confirm == "auto" and device == "nintendo")
	return JOY_BUTTON_B if right else JOY_BUTTON_A


static func _used(index: int) -> void:
	var name := Input.get_joy_name(index)
	device = pad_kind(name)
	gamecube = is_gamecube(name)


static func is_gamecube(name: String) -> bool:
	var n := name.to_lower()
	return "gamecube" in n or "mayflash" in n


## Menu steps that this event starts. Empty when it is not menu input.
func event(e: InputEvent) -> Array[StringName]:
	var out: Array[StringName] = []
	if e is InputEventKey:
		if e.echo:
			return out
		var code: Key = e.physical_keycode if e.physical_keycode != KEY_NONE else e.keycode
		var a: StringName = KEYS.get(code, &"")
		if a == &"tab_next" and e.shift_pressed and code == KEY_TAB:
			a = &"tab_prev"
		if a != &"":
			if e.pressed:
				device = "keys"
			_change("k%d" % code, a, e.pressed, out)
	elif e is InputEventJoypadButton:
		if e.pressed:
			_used(e.device)
		var a: StringName = PAD.get(e.button_index, &"")
		if gamecube and GAMECUBE.has(e.button_index):
			a = GAMECUBE[e.button_index]
		elif e.button_index == JOY_BUTTON_A or e.button_index == JOY_BUTTON_B:
			a = &"accept" if e.button_index == confirm_button() else &"back"
		elif e.button_index in [JOY_BUTTON_X, JOY_BUTTON_Y]:
			# The letters X and Y swap places on Nintendo pads.
			a = &"alt" if (e.button_index == JOY_BUTTON_X) != (device == "nintendo") else &"alt2"
		if a != &"":
			_change("b%d.%d" % [e.device, e.button_index], a, e.pressed, out)
	elif e is InputEventJoypadMotion and gamecube and e.axis in [JOY_AXIS_TRIGGER_LEFT, JOY_AXIS_TRIGGER_RIGHT]:      # L and R
		var src := "t%d.%d" % [e.device, e.axis]
		if e.axis_value > STICK_ON or e.axis_value < STICK_OFF:
			_change(src, &"tab_prev" if e.axis == JOY_AXIS_TRIGGER_LEFT else &"tab_next", e.axis_value > STICK_ON, out)
	elif e is InputEventJoypadMotion and e.axis in [JOY_AXIS_LEFT_X, JOY_AXIS_LEFT_Y]:
		var pair := [&"left", &"right"] if e.axis == JOY_AXIS_LEFT_X else [&"up", &"down"]
		for i in 2:
			var v: float = e.axis_value * (1.0 if i else -1.0)
			var src := "s%d.%d.%d" % [e.device, e.axis, i]
			if v > STICK_ON and not _held.has(src):
				_used(e.device)
				_change(src, pair[i], true, out)
			elif v < STICK_OFF and _held.has(src):
				_change(src, pair[i], false, out)
	return out


## For controllers the engine does not see: DS button bits, once per frame.
func feed_bits(bits: int) -> Array[StringName]:
	var out: Array[StringName] = []
	for b: int in BITS:
		if (bits ^ _bits) & b:
			if bits & b:
				device = "nintendo"
			_change("d%d" % b, BITS[b], (bits & b) != 0, out)
	_bits = bits
	return out


func _change(src: String, a: StringName, down: bool, out: Array[StringName]) -> void:
	if down:
		if _held.has(src):
			return
		var fresh := not _held.values().has(a)
		_held[src] = a
		if fresh:
			out.append(a)
			if a in REPEATS:
				_timer[a] = DELAY
	elif _held.has(src):
		_held.erase(src)
		if not _held.values().has(a):
			_timer.erase(a)


## Repeats that are due.
func tick(delta: float) -> Array[StringName]:
	var out: Array[StringName] = []
	for a: StringName in _timer:
		_timer[a] -= delta
		if _timer[a] <= 0.0:
			_timer[a] = maxf(_timer[a] + REPEAT, 0.0)
			out.append(a)
	return out


func anything_held() -> bool:
	return not _held.is_empty()


func clear() -> void:
	_held.clear()
	_timer.clear()
