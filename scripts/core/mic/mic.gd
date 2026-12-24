class_name CoreMic
extends RefCounted
## The player's microphone for the minigames that are played by blowing. Off until the player turns it on in Options, Audio.
## It is only open while such a minigame runs or while the player tests it in the options, and closed right after it. The
## sound is looked at at once (breath.gd) and forgotten: nothing is stored or sent. The game gets a number from 0 to 7.

## The engine's microphone, behind a small wall. Tests put their own in its place and never open a real one.
class EngineSource extends RefCounted:
	func names() -> PackedStringArray:
		return AudioServer.get_input_device_list()
	func open(name: String) -> bool:
		ProjectSettings.set_setting("audio/driver/enable_input", true)      # only now, and only in this run
		AudioServer.input_device = name if name in AudioServer.get_input_device_list() else "Default"
		return AudioServer.set_input_device_active(true) == OK
	func close() -> void:
		AudioServer.set_input_device_active(false)
		ProjectSettings.set_setting("audio/driver/enable_input", false)
	func rate() -> float:
		return AudioServer.get_input_mix_rate()
	func take() -> PackedVector2Array:
		return AudioServer.get_input_frames(AudioServer.get_input_frames_available())


static var _shared: CoreMic

var source: RefCounted
var breath := CoreBreath.new()
var is_open := false
var failed := false
var testing := 0.0              # seconds the test in the options still runs


static func shared() -> CoreMic:
	if _shared == null:
		_shared = CoreMic.new()
		# Runs without a window are tests and tools. Those never open a real device.
		if DisplayServer.get_name() != "headless" and OS.get_environment("VD_NO_USB") == "":
			_shared.source = EngineSource.new()
	return _shared


func names() -> PackedStringArray:
	return source.names() if source else PackedStringArray(["Default"])


## Once per drawn frame. wanted: a minigame that listens is running, and the player has the microphone on.
## Returns the strength of the breath, 0 to 7.
func step(delta: float, wanted: bool, device: String, sensitivity: int) -> int:
	testing = maxf(0.0, testing - delta)
	wanted = (wanted or testing > 0.0) and source != null
	if wanted and not is_open and not failed:
		breath.reset()
		is_open = source.open(device)
		failed = not is_open
	elif not wanted and is_open:
		close()
	if not wanted:
		failed = false
		return 0
	if not is_open:
		return 0
	breath.gain = gain_of(sensitivity)
	breath.feed(source.take(), source.rate())
	return breath.strength()


func close() -> void:
	if is_open:
		source.close()
	is_open = false
	breath.reset()


## 0 to 10: from the sound as it is to 32 times as loud. 5 fits microphones that are nearly full when somebody blows.
static func gain_of(sensitivity: int) -> float:
	return pow(2.0, sensitivity * 0.5)
