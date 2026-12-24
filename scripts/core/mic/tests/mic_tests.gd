extends SceneTree
## Tests of the microphone with made-up sound. No real device is used.
## Run: engine --headless --path . --script res://scripts/core/mic/tests/mic_tests.gd

class Fake extends RefCounted:
	var opened := 0
	var closed := 0
	var kind := "silence"
	var hz := 48000.0
	var r := RandomNumberGenerator.new()
	var low := 0.0
	var deep := 300.0        # tones above this one get weaker
	var t := 0
	func names() -> PackedStringArray: return PackedStringArray(["Default", "Made up"])
	func open(_name: String) -> bool:
		opened += 1
		return true
	func close() -> void: closed += 1
	func rate() -> float: return hz
	func noise() -> float:          # as loud at every rate
		var a := 1.0 - exp(-TAU * deep / hz)
		low += (r.randfn() - low) * a
		return low / sqrt(a / (2.0 - a))
	func take() -> PackedVector2Array:
		var out := PackedVector2Array()
		for i in int(hz / 60.0):
			var v := 0.0
			match kind:
				"breath":             # noise, strongest at low tones, that nearly fills the microphone
					v = clampf(noise() * 0.6, -0.9, 0.9)
				"far":                # the same from far away
					v = noise() * 0.008
				"voice":              # a loud steady tone with overtones
					v = 0.4 * sin(TAU * 140.0 * t / hz) + 0.2 * sin(TAU * 280.0 * t / hz)
				"tone": v = 0.5 * sin(TAU * 1000.0 * t / hz)
				"hum": v = 0.02 * sin(TAU * 60.0 * t / hz) + 0.3      # with a shifted zero line
			t += 1
			out.append(Vector2(v, v))
		return out

var passed := 0
var failed := 0


func ok(cond: bool, what: String) -> void:
	passed += int(cond)
	failed += int(not cond)
	if not cond:
		print("FAIL ", what)


func part(m: CoreMic, f: Fake, kind: String, seconds := 2.0) -> float:
	f.kind = kind
	var hits := 0
	var n := int(seconds * 60.0)
	for i in n:
		hits += int(m.step(1.0 / 60.0, true, "Default", 6) > 0)
	return float(hits) / n


func _init() -> void:
	var m := CoreMic.new()
	ok(m.step(0.016, true, "", 5) == 0 and not m.is_open, "without a source nothing is opened")
	ok(CoreMic.shared().source == null, "a run without a window has no real microphone")
	for hz in [48000.0, 44100.0, 16000.0]:
		var f := Fake.new()
		f.hz = hz
		m = CoreMic.new()
		m.source = f
		for i in 100:
			ok(m.step(1.0 / 60.0, false, "Default", 6) == 0, "not wanted")
		ok(f.opened == 0, "closed as long as no game listens")
		for deep: float in [60.0, 120.0, 600.0, 1500.0]:
			f.deep = deep
			print("  breath with tones up to %d: %.0f %%, level %d" % [deep, part(m, f, "breath", 3.0) * 100.0, m.breath.level])
		f.deep = 300.0
		var share := part(m, f, "breath", 4.0)
		print("breath at %d: %.0f %% of the steps, level %d" % [hz, share * 100.0, m.breath.level])
		ok(share > 0.6, "blowing is heard at %d Hz" % hz)
		ok(f.opened == 1 and m.is_open, "opened once")
		m.breath.reset()
		for kind in ["silence", "voice", "tone", "hum", "far"]:
			var s := part(m, f, kind)
			print("  %s: %.0f %%" % [kind, s * 100.0])
			ok(s < 0.12, "%s is no breath at %d Hz" % [kind, hz])
		m.step(0.016, false, "Default", 6)
		ok(f.closed == 1 and not m.is_open, "closed right after it")
		m.testing = 0.5
		for i in 10: m.step(0.1, false, "Default", 6)
		ok(f.opened == 2 and f.closed == 2, "the test in the options opens it for a moment")
	var b := CoreBreath.new()
	for i in 256:
		b.level = i
		var s := b.strength()
		ok(s >= 0 and s < 8 and (s > 0) == (i > 0), "strength of %d" % i)
	print("%d passed, %d failed" % [passed, failed])
	quit(1 if failed else 0)
