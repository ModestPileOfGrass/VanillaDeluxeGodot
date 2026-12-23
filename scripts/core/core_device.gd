class_name CoreDevice
extends RefCounted
## One keyboard, controller or adapter port. value() gives 0..1 for any code of CoreNames.

const TRIGGER_ON := 0.3
const SECTOR := 0.3827   # sin(22.5 degrees): splits the stick into 8 equal directions
const STICK_FULL := 100.0    # what a GameCube stick reaches from its neutral position, about
const TRIGGER_FULL := 180.0

var id := ""             # unique while the program runs
var name := ""
var kind := CoreNames.GENERIC
var index := -1          # engine device number, or adapter port 0..3
var player := 0          # 0 = everybody, 1..4 = only this player
var can_rumble := false
var profile: CoreProfile
var source: RefCounted   # CoreInput.Engine for keyboard and pads
var raw := PackedInt32Array()   # adapter ports: the 8 numbers of NsmbAdapter.get_pads
var latched := {}        # codes pressed since the last step, so a very short press is not lost


func value(code: String) -> float:
	if code.length() < 2:
		return 0.0
	var n := int(code.substr(1))
	match code[0]:
		"k": return 1.0 if kind == CoreNames.KEYBOARD and source.key(n) else 0.0
		"b": return 1.0 if button(n) else 0.0
		"a": return maxf(axis(n) * (1.0 if code[-1] == "+" else -1.0), 0.0)
	return 0.0


func button(n: int) -> bool:
	if kind == CoreNames.ADAPTER:
		return raw.size() == 8 and raw[1] >> n & 1 != 0
	return kind != CoreNames.KEYBOARD and source.button(index, n)


## Sticks -1..1 with y down, triggers 0..1.
func axis(n: int) -> float:
	if kind != CoreNames.ADAPTER:
		return 0.0 if kind == CoreNames.KEYBOARD else source.axis(index, n)
	if raw.size() != 8 or n > 5:
		return 0.0
	if n >= 4:
		return clampf(raw[2 + n] / TRIGGER_FULL, 0.0, 1.0)
	return clampf(raw[2 + n] / STICK_FULL, -1.0, 1.0) * (-1.0 if n % 2 == 1 else 1.0)


## Whether this counts as pressed. A stick direction needs the stick outside the deadzone and within 67.5 degrees of
## that direction, so diagonals work and a slightly crooked push to the right does not duck.
func pressed(code: String) -> bool:
	if code == "":
		return false
	if latched.has(code):
		return true
	if code[0] != "a":
		return value(code) > 0.5
	var n := int(code.substr(1))
	if n > 3:
		return value(code) >= TRIGGER_ON
	var stick := Vector2(axis(n & ~1), axis(n | 1))
	var length := stick.length()
	return length >= profile.deadzone and value(code) >= length * SECTOR


func action_pressed(action: String) -> bool:
	return pressed(profile.binding(action, 0)) or pressed(profile.binding(action, 1))


## Bits in the order of CoreNames.ACTIONS.
func read_actions() -> int:
	var bits := 0
	for i in CoreNames.ACTIONS.size():
		if action_pressed(CoreNames.ACTIONS[i]):
			bits |= 1 << i
	return bits
