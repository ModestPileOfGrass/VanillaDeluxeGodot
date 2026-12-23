class_name CoreAudio
extends AudioStreamPlayer
## Plays the core's sound. A step makes 547.06 samples on average (32728.5 per second on a DS, at 59.83 pictures per
## second). Everything is played at 60 steps per second. The sound card's clock is never exactly right, so the playback
## speed changes by up to 0.5 % to keep the buffer at its level. That is too little to hear.
## Two ways. Direct (option direct_sound): the extension has a thread of its own for the sound card (core/hw/snd_out.h), which saves about
## 40 ms and does not depend on the drawing rate. The engine's way, below, is used when the device cannot be opened that way, when the direct
## way has too many gaps, or when the option direct_sound is off.
## No sound at all when the environment variable VD_MUTE is set. The core still makes it, so tests see the same game.

const PER_STEP := 547.06
const RATE := PER_STEP * CoreStepClock.RATE
const LENGTH := 0.25      # seconds the buffer can hold
const TARGET := 0.045     # seconds it should hold at first: enough for one late frame
const TARGET_MAX := 0.13  # some sound devices take large pieces at once. Each time it runs dry it holds a bit more
const TARGET_STEP := 0.02
const MAX_CORRECTION := 0.005

var muted := OS.get_environment("VD_MUTE") != ""
const PATIENCE := 180     # steps without a device before the engine's way is tried
const GAPS_MAX := 12      # so many gaps within GAPS_STEPS: this device does not get along with the direct way
const GAPS_STEPS := 900

var direct := false       # the direct way is in use
var last_frames := 0      # for tests
var refills := 0          # times the buffer ran dry
var target := TARGET
var _playback: AudioStreamGeneratorPlayback
var _capacity := 0
var _core: RefCounted
var _steps := 0
var _gaps := 0
var _silent := 0


static func set_levels(core: RefCounted) -> void:
	if core != null and core.has_method("set_sound_levels"):
		core.set_sound_levels(CoreOptions.music(), CoreOptions.effects())


func begin(core: RefCounted) -> void:
	core.set_muted(muted)
	set_levels(core)
	if muted:
		return
	_core = core
	direct = CoreOptions.direct_sound() and (AudioServer.get_driver_name() != "Dummy" or OS.has_environment("VD_SOUND_FAKE")) \
			and core.has_method("open_sound") and core.open_sound()
	if direct:
		_steps = 0
		_silent = 0
		_gaps = core.sound_info().gaps
		core.set_sound_volume(int(CoreOptions.volume() * 1000))
		return
	_begin_engine()


func _begin_engine() -> void:
	var generator := AudioStreamGenerator.new()
	generator.mix_rate = RATE
	generator.buffer_length = LENGTH
	stream = generator
	volume_linear = CoreOptions.volume()
	play()
	_playback = get_stream_playback()
	_capacity = _playback.get_frames_available()
	refills = 0
	_push_quiet(int(target * RATE), Vector2.ZERO)


func end() -> void:
	if direct:
		_core.close_sound()
		direct = false
	stop()
	_playback = null


## Once per game step.
func feed(core: RefCounted) -> void:
	if direct:
		_watch(core)
		return
	var sound: PackedVector2Array = core.take_audio(-1)
	last_frames = sound.size()
	if _playback == null:
		return
	var stored := _capacity - _playback.get_frames_available()
	if stored < PER_STEP / 4.0 and not sound.is_empty():
		# Ran dry after a stall. Fill it to its level at once: one short gap instead of a new one at every small delay.
		refills += 1
		target = minf(target + TARGET_STEP, TARGET_MAX)
		_push_quiet(int(target * RATE) - stored, sound[0])
		stored = int(target * RATE)
	pitch_scale = speed_for(stored, target)
	if _playback.can_push_buffer(sound.size()):
		_playback.push_buffer(sound)


## The safe way back: too many gaps or no device for a while.
func _watch(core: RefCounted) -> void:
	_steps += 1
	if _steps % 30:
		return
	var info: Dictionary = core.sound_info()
	_silent = 0 if info.rate > 0 else _silent + 30
	if _steps >= GAPS_STEPS:
		_steps = 0
		_gaps = info.gaps
	elif info.gaps - _gaps > GAPS_MAX or _silent > PATIENCE:
		core.close_sound()
		direct = false
		_begin_engine()


func set_level(volume: float) -> void:
	volume_linear = volume
	if direct:
		_core.set_sound_volume(int(volume * 1000))


func _push_quiet(samples: int, level: Vector2) -> void:
	var quiet := PackedVector2Array()
	quiet.resize(samples)
	quiet.fill(level)   # not zero: a jump in the level is heard as a click
	_playback.push_buffer(quiet)


## A full buffer is played a little faster, an empty one a little slower.
static func speed_for(stored: float, seconds := TARGET) -> float:
	var want := seconds * RATE
	return 1.0 + clampf((stored - want) / want, -1.0, 1.0) * MAX_CORRECTION
