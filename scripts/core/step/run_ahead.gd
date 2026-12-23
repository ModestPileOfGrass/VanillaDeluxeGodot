class_name CoreRunAhead
extends RefCounted
## The game on its own clock (NsmbCore.run). It runs in its own process, steps 60 times per second whatever is drawn here,
## and works ahead with real steps: what is shown is the state the game reaches at this very moment, and a press is in the
## next drawn frame. See docs/LATENCY.md.
##
##     ahead.begin(core)                  after load_rom
##     each drawn frame:  ahead.send(pads, touch)      the buttons now (the controller thread may have sent them already)
##                        if ahead.frame(): ...        afterwards core.get_lists() and get_screen() belong to this frame
##
## Rules for whoever draws
##   - Draw only from the lists of the current picture. fresh says that it is another one than last time. It can be the same
##     step again with other content (a press came in the middle of it), and steps can be skipped when drawing is slow.
##   - Things that are started once (a burst of particles, a sound of our own) belong to a step number. When the same step
##     comes again without the event, take them away. Steps up to final_step never change any more.
##   - steer: objects that a correction moved. Add these places to theirs, they run out by themselves within two frames.

enum Show { BLEND, CONSOLE, AHEAD, AHEAD_MORE }

var active := false
var fresh := false
var step := 0
var share := 1.0          # draw last + (now - last) * share
var steps := 0            # game steps since the last drawn frame
var final_step := 0
var steer := {}           # object id -> Vector3 in DS pixels, y up like the game. CAMERA for the camera
var press_ms := -1.0         # only in the first frame that shows a press: milliseconds since it was read, else -1
var chosen_usec := 0         # when this frame's picture was chosen (Time.get_ticks_usec): press_ms counts up to here
var press_to_frame := -1.0   # milliseconds from the newest press to the start of the first frame that shows it, recent average
var clock := CoreFrameClock.new()
var _core: RefCounted
var _show := Show.AHEAD
var _held := false

const CAMERA := 0xffffffff


## False when the core cannot do it (old program, test picture): then use NsmbCore.step().
func begin(core: RefCounted, show := Show.AHEAD) -> bool:
	_core = core
	_show = show
	_held = false
	step = 0
	press_to_frame = -1.0
	active = core.has_method("run") and core.run(1, show)
	return active


func end() -> void:
	if active and _core:
		_core.run(0, _show)
	active = false
	_core = null


func set_show(show: Show) -> void:
	if show != _show:
		_show = show
		if active:
			_core.run(2 if _held else 1, show)


## The game stands still and its time does not count.
func hold(on: bool) -> void:
	if active and on != _held:
		_held = on
		_core.run(2 if on else 1, _show)


func send(pads: PackedInt32Array, touch: Vector2i) -> void:
	_core.send_input(pads, touch)


## Once per drawn frame, as late as possible before drawing. False: no picture yet, or the game has ended.
func frame() -> bool:
	chosen_usec = Time.get_ticks_usec()
	var m: PackedFloat64Array = _core.moment(clock.offset(chosen_usec))
	if m.is_empty():
		fresh = false
		steps = 0
		return false
	fresh = m[0] != 0.0
	step = int(m[1])
	share = m[2]
	steps = int(m[3])
	final_step = int(m[5])
	press_ms = m[4] / 1000.0 if m[4] >= 0.0 else -1.0
	if press_ms >= 0.0:
		press_to_frame = press_ms if press_to_frame < 0.0 else lerpf(press_to_frame, press_ms, 0.1)
	steer.clear()
	for i in range(6, m.size(), 4):
		steer[int(m[i])] = Vector3(m[i + 1], m[i + 2], m[i + 3])
	return true
