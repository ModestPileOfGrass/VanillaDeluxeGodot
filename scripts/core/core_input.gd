class_name CoreInput
extends RefCounted
## All input devices in one list: keyboard, everything the engine's gamepad support finds (XInput, DirectInput, Switch,
## PlayStation), and the ports of a GameCube adapter. One instance for the program: CoreInput.shared().
##
## Call poll() once per drawn frame (read_pads() does it too). Devices can come and go at any time.

signal devices_changed

const PLAYERS := 4
const PLAYERS_FILE := "players.json"
## An adapter with these ids that the engine also shows is the same device our module already reads.
const ADAPTER_VENDOR := 0x057e
const ADAPTER_PRODUCT := 0x0337


## The engine's own input, behind a small wall so that tests can replace it.
class EngineSource extends RefCounted:
	func pads() -> Array[int]: return Input.get_connected_joypads()
	func pad_name(i: int) -> String: return Input.get_joy_name(i)
	func pad_guid(i: int) -> String: return Input.get_joy_guid(i)
	func pad_info(i: int) -> Dictionary: return Input.get_joy_info(i)
	func pad_known(i: int) -> bool: return Input.is_joy_known(i)
	func key(code: int) -> bool: return Input.is_physical_key_pressed(code as Key)
	func button(i: int, n: int) -> bool: return Input.is_joy_button_pressed(i, n as JoyButton)
	func axis(i: int, n: int) -> float: return Input.get_joy_axis(i, n as JoyAxis)
	func rumble(i: int, strength: float, seconds: float) -> void:
		if strength <= 0.0:
			Input.stop_joy_vibration(i)
		else:
			Input.start_joy_vibration(i, strength, strength, seconds)


## Tells CoreInput when the program goes to the background, whatever scene is shown.
class FocusWatch extends Node:
	func _notification(what: int) -> void:
		if what == NOTIFICATION_APPLICATION_FOCUS_OUT or what == NOTIFICATION_APPLICATION_FOCUS_IN:
			CoreInput.shared().set_focused(what == NOTIFICATION_APPLICATION_FOCUS_IN)


static var _shared: CoreInput

var devices: Array[CoreDevice] = []
var front := 0            # engine-side actions held now (bits of CoreNames.ACTIONS from DS_ACTIONS up)
var front_pressed := 0    # the same, only those that went down since the last read_pads
var _engine: RefCounted
var _adapter: RefCounted
var _adapter_on := false
var _focused := true
var _profiles := {}
var _players := {}        # device id -> player
var party := 1            # how many play on this PC. 2: devices that belong to nobody are shared out, see seat()
var _motor_until := {}    # adapter port -> time when its motor stops


static func shared() -> CoreInput:
	if _shared == null:
		_shared = CoreInput.new()
		_shared.start(EngineSource.new(), CoreNative.new_adapter())
		Input.set_ignore_joypad_on_unfocused_application(true)   # a pad used in another program must not move Mario
		var tree := Engine.get_main_loop() as SceneTree
		if tree:
			tree.root.add_child.call_deferred(FocusWatch.new())
	return _shared


func start(engine: RefCounted, adapter: RefCounted) -> void:
	_engine = engine
	_adapter = adapter
	_load_players()
	CoreOptions.changed().connect(_on_option)
	_update_adapter()
	poll()


# ---------------------------------------------------------------- reading
## Buttons of the 4 players for NsmbCore.step, read at this moment.
func read_pads() -> PackedInt32Array:
	poll()
	var pads := PackedInt32Array([0, 0, 0, 0])
	var held := 0
	for d in devices:
		var bits := d.read_actions()
		d.latched.clear()
		held |= bits
		pads[seat(d)] |= bits & CoreNames.DS_MASK
	held &= ~CoreNames.DS_MASK
	front_pressed = held & ~front
	front = held
	return pads


func is_front_pressed(action: String) -> bool:
	return front_pressed >> CoreNames.ACTIONS.find(action) & 1 != 0


## Give every input event to this function. It remembers presses that are shorter than one game step.
func note_event(event: InputEvent) -> void:
	if not event.is_pressed() or event.is_echo():
		return
	if event is InputEventKey:
		for d in devices:
			if d.kind == CoreNames.KEYBOARD:
				d.latched["k%d" % event.physical_keycode] = true
	elif event is InputEventJoypadButton:
		for d in devices:
			if d.index == event.device and not d.kind in [CoreNames.KEYBOARD, CoreNames.ADAPTER]:
				d.latched["b%d" % event.button_index] = true


# ---------------------------------------------------------------- devices
func poll() -> void:
	var list: Array[CoreDevice] = [_find_or_make("keyboard", CoreNames.KEYBOARD, -1, "Keyboard", "keyboard")]
	if _adapter_on:
		var ports: PackedInt32Array = _adapter.get_pads()
		for port in 4:
			var raw := ports.slice(port * 8, port * 8 + 8)
			if raw.size() == 8 and raw[0] != 0:
				var d := _find_or_make("adapter%d" % (port + 1), CoreNames.ADAPTER, port, "GameCube port %d" % (port + 1),
					"gamecube_port_%d" % (port + 1))
				d.raw = raw
				d.can_rumble = raw[0] == 1   # a wireless controller has no motor
				list.append(d)
	var adapter_connected: bool = _adapter_on and _adapter.get_status().state == "connected"
	var seen := {}
	for i: int in _engine.pads():
		var info: Dictionary = _engine.pad_info(i)
		var vendor := int(info.get("vendor_id", 0))
		var product := int(info.get("product_id", 0))
		if adapter_connected and vendor == ADAPTER_VENDOR and product == ADAPTER_PRODUCT:
			continue
		var guid: String = _engine.pad_guid(i)
		var pad_name: String = _engine.pad_name(i)
		seen[guid] = seen.get(guid, 0) + 1
		var kind := CoreNames.kind_of(pad_name, vendor, product)
		var d := _find_or_make("pad:%s:%d" % [guid, seen[guid]], kind, i, pad_name if pad_name != "" else CoreNames.KIND_NAMES[kind],
			"%s_%s" % [kind, guid if guid != "" else pad_name], kind == CoreNames.GENERIC and _engine.has_method("pad_known") and not _engine.pad_known(i))
		d.index = i   # the engine may give a returning pad another number
		d.can_rumble = true
		list.append(d)
	_stop_motors()
	var same := list.size() == devices.size()
	for i in list.size():
		same = same and list[i] == devices[i]
	devices = list
	if not same:
		devices_changed.emit()


func find(id: String) -> CoreDevice:
	for d in devices:
		if d.id == id:
			return d
	return null


func describe_devices() -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	for d in devices:
		out.append({"id": d.id, "name": d.name, "kind": d.kind, "player": d.player})
	return out


## Whose buttons a device gives, 0 = player 1. A choice made on the Players page always counts. With two players the rest is
## shared out: the first controller is player 1, the next one player 2. With one controller the keyboard is player 2.
func seat(d: CoreDevice) -> int:
	if not _kept.is_empty(): return _kept_seat(d)
	if d.player > 0 or party < 2:
		return maxi(d.player - 1, 0)
	var taken := {}
	var free: Array[CoreDevice] = []
	for q in devices:
		if q.player > 0: taken[q.player - 1] = true
		elif q.kind != CoreNames.KEYBOARD: free.append(q)
	for q in devices:
		if q.player == 0 and q.kind == CoreNames.KEYBOARD: free.append(q)
	var next := 0
	for q in free:
		while next < party - 1 and taken.has(next): next += 1
		if q == d: return 0 if q.kind == CoreNames.KEYBOARD and next == party - 1 and free.size() > party else next
		taken[next] = true
	return 0


## Online with several players at this PC the game goes on when a controller is gone. Everybody keeps his place then: a controller
## that comes back has the same one, a new one or the keyboard takes the place that is empty.
var _kept := {}           # device -> seat, empty = shared out anew at any time


func keep_seats(on: bool) -> void:
	_kept.clear()
	var now := {}
	if on and party > 1:
		for d in devices: now[_place_of(d)] = seat(d)
	_kept = now


## Two controllers of one kind have the same id but for a number that moves up. The engine's number stays with the controller.
func _place_of(d: CoreDevice) -> String:
	return d.id if d.kind in [CoreNames.KEYBOARD, CoreNames.ADAPTER] else "pad%d" % d.index


func _kept_seat(d: CoreDevice) -> int:
	var id := _place_of(d)
	if d.kind != CoreNames.KEYBOARD and _kept.has(id): return _kept[id]
	var taken := {}
	for q in devices:
		if q.kind == CoreNames.KEYBOARD: continue
		if d.kind == CoreNames.KEYBOARD: taken[_kept_seat(q)] = true       # a new controller comes before the keyboard
		elif _kept.has(_place_of(q)): taken[_kept[_place_of(q)]] = true
	if d.kind == CoreNames.KEYBOARD and not taken.has(_kept.get(id, -1)) and _kept.has(id): return _kept[id]
	for s in party:
		if not taken.has(s):
			if d.kind != CoreNames.KEYBOARD: _kept[id] = s
			return s
	return 0 if d.kind == CoreNames.KEYBOARD else party - 1


## True when somebody needs the keyboard and the mouse to play: there are fewer controllers than players.
func keyboard_plays() -> bool:
	return devices.filter(func(d: CoreDevice) -> bool: return d.kind != CoreNames.KEYBOARD).size() < party


func set_player(id: String, player: int) -> void:
	_players[id] = clampi(player, 0, PLAYERS)
	var d := find(id)
	if d:
		d.player = _players[id]
	keep_seats(not _kept.is_empty())
	DirAccess.make_dir_recursive_absolute(CoreProfile.folder)
	var f := FileAccess.open(CoreProfile.folder.path_join(PLAYERS_FILE), FileAccess.WRITE)
	if f:
		f.store_string(JSON.stringify(_players))


## {state, reports_per_second}. state: off, searching, busy (another program has it), no_driver, connected, missing.
func adapter_status() -> Dictionary:
	return _adapter.get_status() if _adapter else {"state": "missing", "reports_per_second": 0}


func recalibrate(d: CoreDevice) -> void:
	if d.kind == CoreNames.ADAPTER and _adapter:
		_adapter.recalibrate(d.index)


func _find_or_make(id: String, kind: String, index: int, name: String, profile_id: String, raw := false) -> CoreDevice:
	var d := find(id)
	if d and d.kind == kind:
		return d
	d = CoreDevice.new()
	d.id = id
	d.kind = kind
	d.index = index
	d.name = name
	d.source = _engine
	d.player = _players.get(id, 0)
	if not _profiles.has(profile_id):
		_profiles[profile_id] = CoreProfile.open(profile_id, kind, raw)
	d.profile = _profiles[profile_id]
	return d


func _load_players() -> void:
	var path := CoreProfile.folder.path_join(PLAYERS_FILE)
	if not FileAccess.file_exists(path):
		return
	var data: Variant = JSON.parse_string(FileAccess.get_file_as_string(path))
	if data is Dictionary:
		for id: Variant in data:
			if id is String and data[id] is float:
				_players[id] = clampi(int(data[id]), 0, PLAYERS)


# ---------------------------------------------------------------- rumble
func rumble(d: CoreDevice, strength: float, seconds: float) -> void:
	if not d.can_rumble or not d.profile.rumble:
		return
	if d.kind == CoreNames.ADAPTER:
		_adapter.rumble(d.index, strength > 0.0)   # its motors are only on or off
		_motor_until[d.index] = Time.get_ticks_msec() + int(seconds * 1000.0)
	else:
		_engine.rumble(d.index, strength, seconds)


## For the game: every controller of one player (1 to 4).
func rumble_player(player: int, strength: float, seconds: float) -> void:
	for d in devices:
		if seat(d) == player - 1:
			rumble(d, strength, seconds)


func _stop_motors() -> void:
	for port: int in _motor_until.keys():
		if Time.get_ticks_msec() >= _motor_until[port]:
			_motor_until.erase(port)
			_adapter.rumble(port, false)


# ---------------------------------------------------------------- the adapter and other programs
## FocusWatch calls this. In the background the adapter is given back, so another program can use it.
func set_focused(on: bool) -> void:
	_focused = on
	_update_adapter()


func _on_option(key: String) -> void:
	if key in ["adapter", "share_adapter"]:
		_update_adapter()


func _update_adapter() -> void:
	if _adapter == null:
		return
	# Without a window this is a test or a tool, and those never open a real device.
	var allowed := DisplayServer.get_name() != "headless" or _adapter.has_method("is_test_adapter")
	var want := allowed and CoreOptions.adapter() and (_focused or not CoreOptions.share_adapter())
	_adapter_on = _adapter.set_enabled(want) and want
