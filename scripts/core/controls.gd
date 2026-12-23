class_name CoreControls
extends Control
## Controls screen: pick a device, see it live, press-to-bind every action, deadzone, rumble. Changes are saved at once.
## The look is left to the theme: this script never sets a colour, font or style. Rows are made from the two hidden
## template nodes DeviceTemplate and RowTemplate in the scene, so a theme or another scene can restyle them.
## Works with any controller (CoreUiNav), the keyboard and the mouse.

signal closed

@onready var _devices: Container = %Devices
@onready var _adapter: Label = %Adapter
@onready var _name: Label = %DeviceName
@onready var _picture: CoreControllerView = %Picture
@onready var _rows: Container = %Rows
@onready var _deadzone: Slider = %Deadzone
@onready var _deadzone_value: Label = %DeadzoneValue
@onready var _deadzone_row: Control = %DeadzoneRow
@onready var _rumble_row: Control = %RumbleRow
@onready var _rumble: Button = %Rumble
@onready var _player: Button = %Player
@onready var _recalibrate: Button = %Recalibrate
@onready var _reset: Button = %Reset
@onready var _hint: Label = %Hint
@onready var _nav: CoreUiNav = %Nav

const ADAPTER_TEXT := {
	"off": "", "missing": "", "searching": "", "connected": "GameCube adapter: %d reports per second",
	"busy": "The GameCube adapter is used by another program. Close it, this screen then finds the adapter by itself.",
	"no_driver": "A GameCube adapter is connected, but it has no driver this game can use (WinUSB, libusbK or HID).",
}

var device: CoreDevice
var capture := CoreCapture.new()
var _capture_action := ""
var _capture_slot := 0
var _buttons := {}          # action -> [Button, Button]
var _reset_armed := false
var _scale_before := []     # window scaling before this screen, when it is shown on its own


func _ready() -> void:
	if get_tree().current_scene == self:
		_use_full_resolution()
	for action in CoreNames.LIST_ORDER:
		_add_row(action)
	CoreInput.shared().devices_changed.connect(_list_devices)
	_deadzone.min_value = CoreProfile.DEADZONE_MIN
	_deadzone.max_value = CoreProfile.DEADZONE_MAX
	_deadzone.step = 0.05
	_deadzone.value_changed.connect(_on_deadzone)
	_rumble.toggled.connect(_on_rumble)
	%TestRumble.pressed.connect(func() -> void: CoreInput.shared().rumble(device, 1.0, 0.5))
	_player.pressed.connect(_on_player)
	_recalibrate.pressed.connect(func() -> void:
		CoreInput.shared().recalibrate(device)
		_say(tr("Let go of the sticks. The middle position is measured again.")))
	_reset.pressed.connect(_on_reset)
	%Back.pressed.connect(close)
	_list_devices()
	_first_focus()


func _exit_tree() -> void:
	if not _scale_before.is_empty():
		var w := get_window()
		w.content_scale_mode = _scale_before[0]
		w.content_scale_size = _scale_before[1]
		w.content_scale_aspect = _scale_before[2]
		w.content_scale_stretch = _scale_before[3]


## The project draws its scenes at DS size and enlarges them. This screen uses the real pixels of the window instead.
func _use_full_resolution() -> void:
	var w := get_window()
	_scale_before = [w.content_scale_mode, w.content_scale_size, w.content_scale_aspect, w.content_scale_stretch]
	w.content_scale_mode = Window.CONTENT_SCALE_MODE_CANVAS_ITEMS
	w.content_scale_size = Vector2i(1280, 720)
	w.content_scale_aspect = Window.CONTENT_SCALE_ASPECT_EXPAND
	w.content_scale_stretch = Window.CONTENT_SCALE_STRETCH_FRACTIONAL


func close() -> void:
	capture.cancel()
	closed.emit()


# ---------------------------------------------------------------- lists
func _add_row(action: String) -> void:
	var row: Control = %RowTemplate.duplicate()
	row.unique_name_in_owner = false
	row.name = action
	row.show()
	_rows.add_child(row)
	(row.get_node("Action") as Label).text = tr(CoreNames.ACTION_NAMES[action])
	var pair: Array[Button] = [row.get_node("First"), row.get_node("Second")]
	for slot in pair.size():
		pair[slot].pressed.connect(_start_capture.bind(action, slot))
		pair[slot].focus_entered.connect(_mark.bind(action))
		pair[slot].mouse_entered.connect(_mark.bind(action))
	var clear: Button = row.get_node("Clear")
	clear.pressed.connect(_clear.bind(action))
	clear.focus_entered.connect(_mark.bind(action))
	_buttons[action] = pair


func _list_devices() -> void:
	var devices := CoreInput.shared().devices
	if device == null or not device in devices:
		if capture.active:
			_end_capture()
		var gone := device != null
		device = devices[mini(1, devices.size() - 1)]   # a controller if there is one, else the keyboard
		if gone:
			_say(tr("The controller was disconnected."))
	var focused := get_viewport().gui_get_focus_owner() if is_inside_tree() else null
	var had_focus := focused != null and focused.get_parent() == _devices
	for child in _devices.get_children():
		_devices.remove_child(child)
		child.queue_free()
	for d in devices:
		var b: Button = %DeviceTemplate.duplicate()
		b.unique_name_in_owner = false
		b.text = d.name
		b.toggle_mode = true
		b.set_pressed_no_signal(d == device)
		b.pressed.connect(_choose.bind(d))
		b.show()
		_devices.add_child(b)
		if d == device and had_focus:
			b.grab_focus()
	_link_columns()
	_show_device()


## Left and right move between the columns. Without this the engine picks the slider, which keeps left and right for itself.
func _link_columns() -> void:
	var first_row: Button = _buttons[CoreNames.LIST_ORDER[0]][0]
	for left: Control in _devices.get_children() + [_rumble, %TestRumble, _player, _recalibrate]:
		if left != _rumble:
			left.focus_neighbor_right = left.get_path_to(first_row)
	for child in _devices.get_children():
		if (child as Button).button_pressed:
			for action: String in _buttons:
				(_buttons[action][0] as Button).focus_neighbor_left = _buttons[action][0].get_path_to(child)


func _choose(d: CoreDevice) -> void:
	device = d
	_reset_armed = false
	for i in _devices.get_child_count():
		(_devices.get_child(i) as Button).set_pressed_no_signal(CoreInput.shared().devices[i] == d)
	_link_columns()
	_say("")
	_show_device()


func _show_device() -> void:
	var pad := device.kind != CoreNames.KEYBOARD
	_name.text = device.name
	_picture.device = device
	_deadzone_row.visible = pad
	_deadzone.set_value_no_signal(device.profile.deadzone)
	_deadzone_value.text = "%d %%" % roundi(device.profile.deadzone * 100.0)
	_rumble_row.visible = device.can_rumble
	_rumble.set_pressed_no_signal(device.profile.rumble)
	%TestRumble.disabled = not device.profile.rumble
	_recalibrate.visible = device.kind == CoreNames.ADAPTER
	_player.text = tr("Controls: everyone") if device.player == 0 else tr("Controls: player %d") % device.player
	for action: String in _buttons:
		for slot in CoreProfile.SLOTS:
			var code := device.profile.binding(action, slot)
			(_buttons[action][slot] as Button).text = CoreNames.code_name(device.kind, code) if code != "" else "-"


func _first_focus() -> void:
	for child in _devices.get_children():
		if (child as Button).button_pressed:
			(child as Button).grab_focus()


func _mark(action: String) -> void:
	_picture.marked = device.profile.bindings[action]


func _say(text: String) -> void:
	_hint.text = text


# ---------------------------------------------------------------- binding
func _start_capture(action: String, slot: int) -> void:
	_capture_action = action
	_capture_slot = slot
	_nav.enabled = false
	capture.start(device)
	(_buttons[action][slot] as Button).text = "..."


func _end_capture() -> void:
	capture.cancel()
	_nav.enabled = true
	_show_device()


func _process(delta: float) -> void:
	var status := CoreInput.shared().adapter_status()
	var text: String = tr(ADAPTER_TEXT.get(status.state, ""))
	_adapter.text = text % status.reports_per_second if text.contains("%d") else text
	if not capture.active:
		return
	_say(tr("Press a button on %s for %s (%d)") % [device.name, tr(CoreNames.ACTION_NAMES[_capture_action]), ceili(capture.time_left)])
	if capture.update(delta):
		_finish_capture()


func _finish_capture() -> void:
	var code := capture.code
	if code == "":
		_say(tr("Nothing was pressed. The old button stays."))
	else:
		var taken := device.profile.bind(_capture_action, _capture_slot, code)
		_say("" if taken == "" else tr("%s was used for %s. It now does only %s.") % [CoreNames.code_name(device.kind, code),
			tr(CoreNames.ACTION_NAMES[taken]), tr(CoreNames.ACTION_NAMES[_capture_action])])
	_end_capture()
	_mark(_capture_action)


func _clear(action: String) -> void:
	for slot in CoreProfile.SLOTS:
		device.profile.bind(action, slot, "")
	_show_device()
	_mark(action)


func _input(event: InputEvent) -> void:
	if not capture.active:
		return
	if capture.take_event(event):
		_finish_capture()
		get_viewport().set_input_as_handled()
	elif event is InputEventKey:
		if event.is_action_pressed("ui_cancel"):
			_say("")
			_end_capture()
		get_viewport().set_input_as_handled()
	elif event is InputEventMouseButton and event.pressed:
		_say("")
		_end_capture()
		get_viewport().set_input_as_handled()


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("ui_cancel"):
		get_viewport().set_input_as_handled()
		close()


# ---------------------------------------------------------------- the other options
func _on_deadzone(value: float) -> void:
	device.profile.deadzone = value
	device.profile.save()
	_show_device()


func _on_rumble(on: bool) -> void:
	if not on:
		CoreInput.shared().rumble(device, 0.0, 0.0)
	device.profile.rumble = on
	device.profile.save()
	_show_device()


func _on_player() -> void:
	CoreOptions.set_device_player(device.id, (device.player + 1) % (CoreInput.PLAYERS + 1))
	_show_device()


func _on_reset() -> void:
	if not _reset_armed:
		_reset_armed = true
		_say(tr("Press again to put all controls of %s back to normal.") % device.name)
		return
	_reset_armed = false
	device.profile.reset()
	device.profile.save()
	_say(tr("The normal controls are back."))
	_show_device()
