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

## Online: where to draw every object in this frame, by object id. Empty in a game for one. A partner far away is drawn a little
## in the past, where nothing can be corrected any more; one close by in the present; and a jump that was seen late starts on the
## ground and catches up. See core/platform/partner_view.h.
var partner := {}            # object id -> Placed
var _drawn_usec := -1


class Placed extends RefCounted:
	var own := false         # the player's own character: steer as always
	var held := false        # it may be gone, but that is not certain yet: draw it, standing still
	var fresh := false       # drawn for the first time
	var step := 0.0          # draw its pose of this moment: between floor(step) and floor(step) + 1
	var place := Vector3.ZERO    # DS pixels, y up
	var move := Vector3.ZERO     # add this to what is drawn at its place in the present picture
	var kind := 0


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


## Sends the settings that travel with this command again (loudness).
func resend() -> void:
	if active:
		_core.run(2 if _held else 1, _show)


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
	_place_partner()
	return true


func _place_partner() -> void:
	partner.clear()
	if not _core.has_method("partner"):
		return
	var d: PackedFloat64Array = _core.partner(chosen_usec - _drawn_usec if _drawn_usec >= 0 else 16667)
	_drawn_usec = chosen_usec
	for i in range(0, d.size(), 10):
		var p := Placed.new()
		var flags := int(d[i + 1])
		p.own = flags & 1 != 0
		p.held = flags & 2 != 0
		p.fresh = flags & 4 != 0
		p.step = d[i + 2]
		p.place = Vector3(d[i + 3], d[i + 4], d[i + 5])
		p.move = Vector3(d[i + 6], d[i + 7], d[i + 8])
		p.kind = int(d[i + 9])
		partner[int(d[i])] = p


## The partner's models as they stood after `at` (Placed.step rounded down, and that + 1): the arrays d3_model, d3_model_f,
## d3_anim, d3_anim_f, d3_bone_f and d3_names of get_lists(), only his. Empty when it is not kept any more (48 steps).
func partner_lists(at: int) -> Dictionary:
	return _core.partner_lists(at) if _core.has_method("partner_lists") else {}


## Counters that may be shown: [lives, coins, score, stars, power, hurt] for both players. What a partner can still change looks
## as before until it is certain. Empty in a game for one.
func partner_results() -> PackedInt32Array:
	return _core.partner_results() if not partner.is_empty() else PackedInt32Array()
