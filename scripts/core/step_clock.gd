class_name CoreStepClock
extends RefCounted
## Decides how many game steps are due. The game always runs 60 steps per second, whatever the drawing rate is.
## It only knows the times it is given, so tests can use a made-up clock.
##
## - Drawing faster than 60: most drawn frames get 0 steps, some get 1.
## - Drawing slower than 60: some drawn frames get 2 or more steps.
## - After a long stall at most MAX_STEPS run at once and the rest of the lost time is forgotten. The game then
##   continues late instead of racing to catch up.
## - With V-Sync on a 60, 120, 180 or 240 Hz monitor (or 59.94 and so on) the steps follow the monitor exactly. Two clocks that
##   almost agree would otherwise give a frame with 0 steps and one with 2 every few seconds.

const RATE := 60.0
const STEP_USEC := 1000000.0 / RATE
const MAX_STEPS := 3
const LOCK_RANGE := 0.01   # the monitor counts as a multiple of 60 Hz when it is this close
const MAX_DRIFT := 3.0 * STEP_USEC   # further from the real time than this: the monitor is not setting the pace

var alpha := 0.0       # 0..1: how far the time is between the last step and the next one, for blending
var dropped := 0       # steps forgotten after stalls
var _last := -1
var _owed := 0.0       # time not yet turned into steps
var _refresh := 0.0    # monitor rate to follow, 0 = follow the clock
var _per_step := 0     # drawn frames per step while following the monitor
var _drift := 0.0      # recent difference between counted monitor frames and real time


## refresh: monitor rate when V-Sync is on, 0 when it is off or unknown.
func follow_monitor(refresh: float) -> void:
	var n := roundi(refresh / RATE)
	var ok := n >= 1 and absf(refresh / (n * RATE) - 1.0) <= LOCK_RANGE
	_refresh = refresh if ok else 0.0
	_per_step = n if ok else 0
	_drift = 0.0


func is_following_monitor() -> bool:
	return _per_step > 0


## Call after a pause or a scene change, so the time in between does not count.
func reset() -> void:
	_last = -1
	_owed = 0.0
	alpha = 0.0


## Call once per drawn frame. Returns the number of steps to run now.
func advance(now_usec: int) -> int:
	if _last < 0:
		_last = now_usec
		return 1
	var passed := float(maxi(now_usec - _last, 0))
	_last = now_usec
	if _per_step > 0:
		# Count monitor frames instead of microseconds. One monitor frame is exactly 1 / _per_step of a step.
		var frames := maxf(roundf(passed * _refresh / 1000000.0), 1.0)
		_drift = _drift * 0.99 + frames * 1000000.0 / _refresh - passed
		if absf(_drift) > MAX_DRIFT:
			follow_monitor(0.0)   # V-Sync is not really on (turned off in the graphics driver, for example)
		else:
			passed = frames * STEP_USEC / _per_step
	_owed += passed
	var steps := int((_owed + 0.5) / STEP_USEC)
	_owed = maxf(_owed - steps * STEP_USEC, 0.0)
	if steps > MAX_STEPS:
		dropped += steps - MAX_STEPS
		steps = MAX_STEPS
	alpha = clampf(_owed / STEP_USEC, 0.0, 1.0)
	return steps


## Microseconds until the next step is due (0 while following the monitor).
func time_to_next() -> int:
	return 0 if _per_step > 0 else int(STEP_USEC - _owed)
