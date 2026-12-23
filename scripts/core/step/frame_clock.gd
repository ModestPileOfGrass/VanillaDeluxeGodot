class_name CoreFrameClock
extends RefCounted
## Which moment of the game a drawn frame should show. With V-Sync the monitor shows frames at perfectly even times, but
## the engine starts to work on them a little early or late. Showing the moment of the start would make even motion shake.
## So with V-Sync the shown time goes on by exactly one monitor frame each time and is pulled slowly to the real time.
## Without V-Sync (or with a variable refresh rate) a frame is shown as soon as it is ready: then the real time is right.
## It only knows the times it is given, so tests can use a made-up clock.

const PULL := 0.05          # part of the difference to the real time that is corrected per frame
const LOST := 0.7           # monitor frames: further behind than this, a frame was missed

var missed := 0             # monitor frames without a new picture
var _period := 0.0          # microseconds of a monitor frame, 0 = no V-Sync
var _time := -1.0           # shown last


## refresh: monitor rate when V-Sync is on and sets the pace, else 0.
func follow_monitor(refresh: float) -> void:
	_period = 1000000.0 / refresh if refresh > 1.0 else 0.0
	_time = -1.0


## Once per drawn frame. Returns microseconds to add to `now`.
func offset(now_usec: int) -> int:
	if _period <= 0.0:
		return 0
	if _time < 0.0:
		_time = now_usec
		return 0
	_time += _period
	var error := now_usec - _time
	if absf(error) > _period * 8.0:
		_time = now_usec   # a pause or a long stall
		return 0
	while error > _period * LOST:
		_time += _period
		error -= _period
		missed += 1
	_time += error * PULL
	return roundi(_time - now_usec)
