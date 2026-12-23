class_name CoreCapture
extends RefCounted
## Press-to-bind: waits for the next button of one device. Buttons that are already held, and sticks or triggers that do
## not rest at zero, are ignored until they change.

const WAIT_SECONDS := 6.0
const AXIS_ON := 0.6
const BUTTONS := 32
const AXES := 6

var device: CoreDevice
var code := ""          # the result
var active := false
var time_left := 0.0
var _held := {}         # buttons down at the start
var _rest := PackedFloat32Array()


func start(d: CoreDevice) -> void:
	device = d
	code = ""
	active = true
	time_left = WAIT_SECONDS
	_held.clear()
	_rest.clear()
	if d.kind == CoreNames.KEYBOARD:
		return
	for n in BUTTONS:
		if d.button(n):
			_held[n] = true
	for n in AXES:
		_rest.append(d.axis(n))


func cancel() -> void:
	active = false


## Keyboard only. Returns true if the event was used.
func take_event(event: InputEvent) -> bool:
	if not active or device.kind != CoreNames.KEYBOARD or not event is InputEventKey or not event.pressed or event.echo:
		return false
	code = "k%d" % event.physical_keycode
	active = false
	return true


## Call every frame. Returns true when the wait is over: code has the result, or is empty when the time ran out.
func update(delta: float) -> bool:
	if not active:
		return true
	time_left -= delta
	if time_left <= 0.0:
		active = false
		return true
	if device.kind == CoreNames.KEYBOARD:
		return false
	for n in BUTTONS:
		if not device.button(n):
			_held.erase(n)
		elif not _held.has(n):
			return _done("b%d" % n)
	# The click of a GameCube trigger comes after its travel, so the travel is what gets bound.
	for n in AXES:
		var moved := device.axis(n) - _rest[n]
		if absf(moved) >= AXIS_ON:
			return _done("a%d%s" % [n, "+" if moved > 0.0 else "-"])
		# A stick that was held at the start and went back to the middle now rests there.
		if absf(device.axis(n)) < 0.2:
			_rest[n] = 0.0
	return false


func _done(result: String) -> bool:
	code = result
	active = false
	return true
