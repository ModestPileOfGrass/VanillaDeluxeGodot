class_name GfxFit
extends RefCounted
## Finds graphics that a slow PC can play with, so that nobody has to look for an option first. It only ever goes down,
## and it stops for good as soon as the player chooses a graphics option.
##
##   GfxFit.first_values()      what a new player starts with on this graphics card
##   watch(viewport, size)      every drawn picture of Deluxe. "" or what was changed, in plain English

const PICTURES := 60          # measured together
const SLOW := 14.0            # milliseconds of the graphics card for one picture. 60 pictures per second need less than 16.7
const FAR_TOO_SLOW := 40.0
const TIMES := 3              # so often in a row: one slow moment, or another program, changes nothing
const TIMES_STRONG := 8       # on a card with ray tracing it is more likely that another program is busy
const WARM := 90              # the first pictures of a level are never counted

static var test_factor := 1.0    # tests: a card that is this many times slower

var _times := PackedFloat32Array()
var _skip := WARM
var _slow := 0
var _measured: Viewport


static func first_values() -> Dictionary:
	if DisplayServer.get_name() == "headless":
		return {}
	return values_for(RenderingServer.get_video_adapter_type(), RenderingServer.get_current_rendering_method(), OS.get_memory_info().get("physical", 0))


static func values_for(card: int, method: String, memory: int) -> Dictionary:
	# Without Vulkan or Direct3D 12 it is a card of about 2012 or older. Deluxe needs up to 3 GB of memory.
	if method == "gl_compatibility" or card == RenderingDevice.DEVICE_TYPE_CPU or memory > 0 and memory < 5 << 30:
		return {"graphics": CoreOptions.Graphics.CLASSIC, "deluxe_quality": 0}
	if card in [RenderingDevice.DEVICE_TYPE_INTEGRATED_GPU, RenderingDevice.DEVICE_TYPE_VIRTUAL_GPU]:
		return {"deluxe_quality": 0}
	return {}


static func strong_card() -> bool:
	return test_factor == 1.0 and HdRtx.possible() and RenderingServer.get_video_adapter_type() == RenderingDevice.DEVICE_TYPE_DISCRETE_GPU


## The place changed or the game rested: the next pictures say nothing.
func rest() -> void:
	_times.clear()
	_skip = WARM


func watch(viewport: Viewport) -> String:
	if not CoreOptions.fits_itself():
		stop()
		return ""
	if _measured != viewport:
		stop()
		_measured = viewport
		RenderingServer.viewport_set_measure_render_time(viewport.get_viewport_rid(), true)
		return ""
	if _skip > 0:
		_skip -= 1
		return ""
	_times.append(RenderingServer.viewport_get_measured_render_time_gpu(viewport.get_viewport_rid()) * test_factor)
	if _times.size() < PICTURES:
		return ""
	_times.sort()
	var middle := _times[PICTURES / 2]
	_times.clear()
	_slow = _slow + 1 if middle > SLOW else 0
	if _slow < (TIMES_STRONG if strong_card() else TIMES):
		return ""
	_slow = 0
	rest()
	return _easier(middle)


func stop() -> void:
	if is_instance_valid(_measured):
		RenderingServer.viewport_set_measure_render_time(_measured.get_viewport_rid(), false)
	_measured = null
	rest()


func _easier(time: float) -> String:
	var quality := CoreOptions.deluxe_quality()
	var share := CoreOptions.deluxe_share()
	if quality == 0 and strong_card(): return ""
	print("Deluxe needs %.0f ms of the graphics card for a picture (quality %d, size %d %%): made easier" % [time, quality, share])
	if quality > 0:
		CoreOptions.fit({"deluxe_quality": 0 if time > FAR_TOO_SLOW else quality - 1})
		return "Deluxe Quality is now %s, for a smooth picture." % CoreOptions.QUALITY_NAMES[CoreOptions.deluxe_quality()]
	if share > 50:
		CoreOptions.fit({"deluxe_share": 50 if time > FAR_TOO_SLOW else share - 25})
		return "Deluxe is drawn a little smaller now, for a smooth picture."
	CoreOptions.fit({"graphics": CoreOptions.Graphics.CLASSIC})
	return "This PC is too slow for Deluxe. Classic graphics are on now. F8 switches back."
