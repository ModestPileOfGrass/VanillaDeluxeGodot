class_name CoreFastControls
extends RefCounted
## Gives the controls of the player's devices to the controller thread of the native module (core/input/fast_input.h).
## That thread reads them about 1000 times per second and tells the game about a press at once, so drawing slowly does not
## make the controls slow. Devices it cannot read (PlayStation, Switch, unknown pads) are read here once per drawn frame.

const KEYBOARD := 0
const ADAPTER := 1
const XPAD := 2

var _core: RefCounted
var _sent := PackedInt32Array()
var _focused := true
var _fast := {}            # id of the devices the thread reads


func begin(core: RefCounted) -> void:
	_core = core
	_sent = PackedInt32Array([-1])
	_fast.clear()


## Once per drawn frame, before CoreInput.read_pads(): sends new controls when something changed, and the buttons of the
## other devices.
func update(input: CoreInput, touch: Vector2i, focused: bool) -> void:
	input.poll()
	if _core.has_method("set_controls"):
		var list := _list(input.devices, input)
		if list != _sent or focused != _focused:
			_sent = list
			_focused = focused
			_core.set_controls(list, focused)
	var pads := PackedInt32Array([0, 0, 0, 0])
	for d in input.devices:
		if not _fast.has(d.id):
			pads[input.seat(d)] |= d.read_actions() & CoreNames.DS_MASK
	pads[0] |= CoreDsOptions.pad_bits()
	CoreDsOptions.sent()
	_core.send_input(pads, touch)


func is_fast(d: CoreDevice) -> bool:
	return _fast.has(d.id)


func _list(devices: Array[CoreDevice], input: CoreInput) -> PackedInt32Array:
	var out := PackedInt32Array()
	var xboxes := 0
	for d in devices:
		xboxes += int(d.kind == CoreNames.XBOX)
	_fast.clear()
	for d in devices:
		var kind := -1
		var index := 0
		if d.kind == CoreNames.KEYBOARD:
			kind = KEYBOARD
		elif d.kind == CoreNames.ADAPTER:
			kind = ADAPTER
			index = d.index
		elif d.kind == CoreNames.XBOX and xboxes == 1:
			# The engine does not say which XInput number a pad has. With one of each there is no doubt.
			kind = XPAD
			index = _core.control_stats()[2]
			if index < 0:
				out.append_array(_numbers(kind, 0, d, input.seat(d) + 1))   # the thread has to look for it first
				continue
		if kind < 0 or out.size() >= 16 * 28:
			continue
		_fast[d.id] = true
		out.append_array(_numbers(kind, index, d, input.seat(d) + 1))
	return out


static func _numbers(kind: int, index: int, d: CoreDevice, player: int) -> PackedInt32Array:
	var out := PackedInt32Array([kind, index, player, roundi(d.profile.deadzone * 1000.0)])
	for i in CoreNames.DS_ACTIONS:
		for slot in 2:
			out.append(code_number(d.profile.binding(CoreNames.ACTIONS[i], slot)))
	return out


## "b5" -> 1005, "a0+" -> 2000, "a0-" -> 3000, "k65" -> 1000065, "" -> 0
static func code_number(code: String) -> int:
	if code.length() < 2:
		return 0
	var n := int(code.substr(1))
	match code[0]:
		"b": return 1000 + n
		"a": return (2000 if code[-1] == "+" else 3000) + n
		"k": return 1000000 + n
	return 0
