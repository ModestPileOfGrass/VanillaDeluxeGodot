class_name GfxFit
extends RefCounted
## Finds graphics that a PC can play with, so that nobody has to look for an option first. It stops for good as soon as the
## player chooses a graphics option himself.
##
##   GfxFit.first_values()      what a new player starts with on this graphics card
##   GfxFit.greeting()          one line about that for the first menu, "" when there is nothing to say
##   watch(viewport)            every drawn picture of Deluxe. "" or what was changed, in plain English
##
## Only the graphics card is judged here, by the time it needs for a picture. The game itself runs in a process of its own
## and keeps its 60 steps per second whatever is drawn.

const PICTURES := 60          # measured together
const SLOW := 14.0            # milliseconds of the graphics card for one picture. 60 pictures per second need less than 16.7
const GOAL := 11.0            # what a new size is chosen for: some room for busier places
const EASY := 6.5             # less than this: a small picture may become larger again
const FAR_TOO_SLOW := 35.0    # then once is enough
const TIMES := 2              # so often in a row: one slow moment, or another program, changes nothing
const TIMES_EASY := 5
const TIMES_STRONG := 8       # on a card with ray tracing it is more likely that another program is busy
const WARM := 45              # the first pictures of a place are never counted
const LEAST := 40             # percent. Less looks worse than Classic
const FIRST_PIXELS := 1152.0 * 648.0     # what built-in graphics start with. ESTIMATE for an Intel UHD 630, not measured on one

static var test_factor := 1.0    # tests: a card that is this many times slower
static var _greeting := ""

var _times := PackedFloat32Array()
var _skip := WARM
var _slow := 0
var _easy := 0
var _most := 100              # sizes above this were too slow already
var _measured: Viewport
var _last := 0
var _began := 0               # of the rest, then of the pictures that are measured


static func first_values() -> Dictionary:
	if DisplayServer.get_name() == "headless":
		return {}
	var out := values_for(GfxStart.card(), RenderingServer.get_current_rendering_method(), OS.get_memory_info().get("physical", 0),
		DisplayServer.screen_get_size(DisplayServer.window_get_current_screen()))
	if out.get("graphics", CoreOptions.Graphics.DELUXE) == CoreOptions.Graphics.CLASSIC:
		_greeting = "This PC starts with Classic graphics. You can switch on Deluxe in the options."
	elif not out.is_empty():
		_greeting = "Deluxe graphics are set to Low, to run smoothly on this PC. You can change that in the options."
	return out


static func greeting() -> String:
	var line := _greeting
	_greeting = ""
	return line


static func values_for(card: int, method: String, memory: int, screen := Vector2i(1920, 1080)) -> Dictionary:
	# Without Vulkan or Direct3D 12 it is a card of about 2012 or older, or there is none.
	if method == "gl_compatibility" or card == RenderingDevice.DEVICE_TYPE_CPU or memory > 0 and memory < 5 << 30:
		return {"graphics": CoreOptions.Graphics.CLASSIC, "deluxe_quality": 0}
	if GfxStart.is_small(card):
		return {"deluxe_quality": 0, "deluxe_share": _step(100.0 * sqrt(FIRST_PIXELS / maxf(screen.x * screen.y, 1.0)))}
	return {}


static func strong_card() -> bool:
	return test_factor == 1.0 and HdRtx.possible() and RenderingServer.get_video_adapter_type() == RenderingDevice.DEVICE_TYPE_DISCRETE_GPU


## Sizes go in steps of 5 percent.
static func _step(share: float) -> int:
	return clampi(int(share / 5.0) * 5, LEAST, 100)


## The place changed or the game rested: the next pictures say nothing.
func rest() -> void:
	_times.clear()
	_skip = WARM
	_last = Time.get_ticks_usec()
	_began = _last


func watch(viewport: Viewport) -> String:
	if not CoreOptions.fits_itself():
		stop()
		return ""
	if _measured != viewport:
		stop()
		_measured = viewport
		RenderingServer.viewport_set_measure_render_time(viewport.get_viewport_rid(), true)
		return ""
	var now := Time.get_ticks_usec()
	var gap := (now - _last) / 1000.0
	_last = now
	if _skip > 0 and now - _began < 700000:
		_skip -= 1
		return ""
	if _times.is_empty(): _began = now
	_skip = 0
	var time := RenderingServer.viewport_get_measured_render_time_gpu(viewport.get_viewport_rid()) * test_factor
	if time <= 0.0:                                 # a driver without this clock: only slow pictures are seen then
		time = gap if gap > 20.0 else GOAL
	_times.append(time)
	# On a PC that makes 10 pictures per second nobody waits for 60 of them
	if _times.size() < PICTURES and (_times.size() < 8 or now - _began < 1000000):
		return ""
	_times.sort()
	var middle := _times[_times.size() / 2]
	_times.clear()
	var share := CoreOptions.deluxe_share()
	_slow = _slow + 1 if middle > SLOW else 0
	_easy = _easy + 1 if middle < EASY and share < _most else 0
	if _easy >= TIMES_EASY:                         # sharper again. Nothing to tell
		_easy = 0
		var more := mini(_step(share * sqrt(GOAL * 0.8 / maxf(middle, 0.5))), _most)
		if more > share:
			CoreOptions.fit({"deluxe_share": more})
			rest()
		return ""
	if _slow < (TIMES_STRONG if strong_card() else 1 if middle > FAR_TOO_SLOW else TIMES):
		return ""
	_slow = 0
	rest()
	return _easier(middle)


func stop() -> void:
	if is_instance_valid(_measured):
		RenderingServer.viewport_set_measure_render_time(_measured.get_viewport_rid(), false)
	_measured = null
	_slow = 0
	_easy = 0
	rest()


func _easier(time: float) -> String:
	var quality := CoreOptions.deluxe_quality()
	var share := CoreOptions.deluxe_share()
	if quality == 0 and strong_card(): return ""
	print("Deluxe needs %.0f ms of the graphics card for a picture (quality %d, size %d %%): made easier" % [time, quality, share])
	if quality > 0:
		CoreOptions.fit({"deluxe_quality": 0 if time > SLOW * 1.6 else quality - 1})     # the next lower one costs about two thirds
		return "Deluxe Quality is now %s, for a smooth picture." % CoreOptions.QUALITY_NAMES[CoreOptions.deluxe_quality()]
	if share > LEAST:
		_most = mini(_most, share - 5)
		CoreOptions.fit({"deluxe_share": mini(_step(share * sqrt(GOAL / time)), _most)})
		return "Deluxe is drawn a little smaller now, for a smooth picture."
	CoreOptions.fit({"graphics": CoreOptions.Graphics.CLASSIC, "fits_itself": false})     # who switches back wants Deluxe, slow or not
	return "Classic graphics are on now, they run smoothly on this PC. F8 switches Deluxe back on."
