class_name CoreAudio
extends AudioStreamPlayer
## Plays the core's sound. A step makes 547.06 samples on average (32728.5 per second on a DS, at 59.83 pictures per
## second). Everything is played at 60 steps per second. The sound card's clock is never exactly right, so the playback
## speed changes by up to 0.5 % to keep the buffer at its level. That is too little to hear.
## No sound at all when the environment variable VD_MUTE is set. The core still makes it, so tests see the same game.

const PER_STEP := 547.06
const RATE := PER_STEP * CoreStepClock.RATE
const LENGTH := 0.25      # seconds the buffer can hold
const TARGET := 0.045     # seconds it should hold at first: enough for one late frame
const TARGET_MAX := 0.13  # some sound devices take large pieces at once. Each time it runs dry it holds a bit more
const TARGET_STEP := 0.02
const MAX_CORRECTION := 0.005

var muted := OS.get_environment("VD_MUTE") != ""
var last_frames := 0      # for tests
var refills := 0          # times the buffer ran dry
var target := TARGET
var _playback: AudioStreamGeneratorPlayback
var _capacity := 0


func begin(core: RefCounted) -> void:
	core.set_muted(muted)
	if muted:
		return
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
	stop()
	_playback = null


## Once per game step.
func feed(core: RefCounted) -> void:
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


func _push_quiet(samples: int, level: Vector2) -> void:
	var quiet := PackedVector2Array()
	quiet.resize(samples)
	quiet.fill(level)   # not zero: a jump in the level is heard as a click
	_playback.push_buffer(quiet)


## A full buffer is played a little faster, an empty one a little slower.
static func speed_for(stored: float, seconds := TARGET) -> float:
	var want := seconds * RATE
	return 1.0 + clampf((stored - want) / want, -1.0, 1.0) * MAX_CORRECTION
