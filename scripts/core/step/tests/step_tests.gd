extends Node
## Tests of scripts/core/step without a game:  godot --headless --path . res://scripts/core/step/tests/step_tests.tscn

var failures := 0


class FakeCore extends RefCounted:
	var modes := []
	var moments: Array[PackedFloat64Array] = []
	var controls := []
	var pads := []
	func run(mode: int, show: int) -> bool: modes.append([mode, show]); return true
	func moment(_offset: int) -> PackedFloat64Array: return moments.pop_front() if moments else PackedFloat64Array()
	func set_controls(list: PackedInt32Array, focused: bool) -> void: controls.append([list, focused])
	func control_stats() -> PackedInt32Array: return PackedInt32Array([1000, 0, 0])
	func send_input(p: PackedInt32Array, _touch: Vector2i) -> void: pads.append(p)


func check(ok: bool, what: String) -> void:
	if not ok:
		failures += 1
		printerr("FAILED: ", what)


func _ready() -> void:
	test_frame_clock()
	test_run_ahead()
	test_codes()
	print("step tests: ", "all passed" if failures == 0 else "%d failures" % failures)
	get_tree().quit(0 if failures == 0 else 1)


func test_frame_clock() -> void:
	var c := CoreFrameClock.new()
	check(c.offset(1000) == 0, "without V-Sync the real time is shown")
	for refresh: float in [59.94, 144.0, 199.0]:
		c.follow_monitor(refresh)
		var period := 1e6 / refresh
		var last := -1.0
		var worst := 0.0
		var lag := 0.0
		for i in 2000:
			var start := int(i * period + randf_range(-0.2, 0.2) * period) + 5000   # the engine starts unevenly
			var shown := float(start + c.offset(start))
			if i > 100:
				worst = maxf(worst, absf(shown - last - period))
				lag = maxf(lag, absf(shown - start))
			last = shown
		check(worst < period * 0.03, "%.0f Hz: shown times are even, %.0f us off" % [refresh, worst])
		check(lag < period * 0.5, "%.0f Hz: never far from the real time, %.0f us" % [refresh, lag])
		check(c.missed == 0, "%.0f Hz: no frame counted as missed" % refresh)
	var before := c.missed
	var t := 100000000
	c.offset(t)
	t += int(3e6 / 199.0)   # two frames missed
	var shown := t + c.offset(t)
	check(c.missed == before + 2 and absi(shown - t) < 600, "missed frames are skipped, not shown late")
	t += 2000000
	check(absi(c.offset(t)) < 10, "goes on after a pause")


func test_run_ahead() -> void:
	var core := FakeCore.new()
	var a := CoreRunAhead.new()
	check(a.begin(core, CoreRunAhead.Show.AHEAD) and a.active, "begins")
	check(not a.frame() and not a.fresh, "no picture yet")
	core.moments = [PackedFloat64Array([1, 10, 0.25, 0, -1, 8]), PackedFloat64Array([1, 10, 0.5, 0, 3500, 8, 7, 1.5, -2, 0, CoreRunAhead.CAMERA, 0.5, 0, 0]),
		PackedFloat64Array([1, 12, 0.1, 2, -1, 10])]
	check(a.frame() and a.step == 10 and a.fresh and a.share == 0.25 and a.press_ms < 0.0, "first picture")
	check(a.frame() and a.steer[7] == Vector3(1.5, -2, 0) and a.steer[CoreRunAhead.CAMERA].x == 0.5, "the same step again, with steering")
	check(is_equal_approx(a.press_ms, 3.5) and is_equal_approx(a.press_to_frame, 3.5), "the press is in this frame")
	check(a.frame() and a.steps == 2 and a.steer.is_empty() and a.press_ms < 0.0 and a.final_step == 10, "two steps later")
	a.hold(true); a.hold(true); a.set_show(CoreRunAhead.Show.CONSOLE); a.hold(false); a.end()
	check(core.modes == [[1, 2], [2, 2], [2, 1], [1, 1], [0, 1]], "hold and options, each once: %s" % [core.modes])


func test_codes() -> void:
	check(CoreFastControls.code_number("b5") == 1005 and CoreFastControls.code_number("a0+") == 2000, "buttons and axes")
	check(CoreFastControls.code_number("a3-") == 3003 and CoreFastControls.code_number("k65") == 1000065 and CoreFastControls.code_number("") == 0, "keys and nothing")
	var d := CoreDevice.new()
	d.profile = CoreProfile.new()
	d.profile.bindings = CoreNames.default_bindings(CoreNames.ADAPTER)
	d.player = 2
	var n := CoreFastControls._numbers(1, 3, d, 2)
	check(n.size() == 28 and n[1] == 3 and n[2] == 2 and n[3] == 350, "28 numbers per device")
	# The same list as in core/input/tests/test_fast.cpp
	check(n.slice(4) == PackedInt32Array([1000, 0, 1002, 0, 1009, 0, 1008, 0, 1005, 2000, 1004, 3000, 1007, 3001, 1006, 2001, 2005, 1010, 2004, 1011, 1003, 0, 1001, 0]),
		"GameCube bindings: %s" % [n.slice(4)])
