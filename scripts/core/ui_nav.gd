class_name CoreUiNav
extends Node
## Lets every controller move through ordinary menus. Put one in a menu scene: it turns the D-pad, the left stick and the
## OK / back buttons of all pads into the engine's ui_ actions. The keyboard already has them.
## The buttons are fixed, so a menu can still be used after someone bound their buttons badly.

const FIRST_REPEAT := 0.4
const REPEAT := 0.09
const STICK := {"ui_up": "a1-", "ui_down": "a1+", "ui_left": "a0-", "ui_right": "a0+"}
const PAD := {"ui_up": "b11", "ui_down": "b12", "ui_left": "b13", "ui_right": "b14", "ui_accept": "b0", "ui_cancel": "b1"}
const OTHER := {   # where a kind differs from PAD
	CoreNames.ADAPTER: {"ui_up": "b7", "ui_down": "b6", "ui_left": "b4", "ui_right": "b5"},
	CoreNames.GC_PAD: {"ui_cancel": "b2"},
	CoreNames.SWITCH: {"ui_accept": "b1", "ui_cancel": "b0"},
}

var enabled := true:
	set(on):
		enabled = on
		_wait_release = true
		_release_all()
var _down := {}             # action -> seconds until the next repeat
var _wait_release := true   # a button held since the last screen must not press something here


func _process(delta: float) -> void:
	CoreInput.shared().poll()
	if enabled:
		update(CoreInput.shared().devices, delta)


func _exit_tree() -> void:
	_release_all()


func update(devices: Array[CoreDevice], delta: float) -> void:
	var held := {}
	for d in devices:
		if d.kind == CoreNames.KEYBOARD:
			continue
		var other: Dictionary = OTHER.get(d.kind, {})
		for action: String in PAD:
			if d.pressed(other.get(action, PAD[action])) or d.pressed(STICK.get(action, "")):
				held[action] = true
	if _wait_release:
		_wait_release = not held.is_empty()
		return
	for action: String in PAD:
		if not held.has(action):
			if _down.erase(action):
				_send(action, false)
		elif not _down.has(action):
			_down[action] = FIRST_REPEAT
			_send(action, true)
		elif STICK.has(action):
			_down[action] -= delta
			if _down[action] <= 0.0:
				_down[action] = REPEAT
				_send(action, true)


func _release_all() -> void:
	for action: String in _down:
		_send(action, false)
	_down.clear()


func _send(action: String, pressed: bool) -> void:
	var e := InputEventAction.new()
	e.action = action
	e.pressed = pressed
	Input.parse_input_event(e)
