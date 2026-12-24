class_name CoreBreath
extends RefCounted
## Finds out from sound whether somebody blows into the microphone, and how strong: the rules of the original
## (ComputeMicLevelFromSamples in core/game/src/ov127/mic_sample_analysis.cpp, limit level 1, as the climbing game sets it),
## for 8000 samples per second of 8 bits, the last 1024 of them, 60 times per second. A breath is loud and has many
## crossings of the middle line at irregular distances. Voices and music have regular ones.
## The original's numbers are measured on the microphone of the DS. Others give a breath more or less deep tones, so a loud
## sound with very irregular distances also counts, as a steady breath.

const RATE := 8000
const WINDOW := 1024
const CHUNK := 133              # new samples between two looks, one step of the game
const TABLE := [0, 12, 24, 36, 48, 80, 128, 200]     # kMicLevels in core/platform/sys_services.cpp

## Per row: crossings from, to, least peak, then least and most for the periods up to 25, 50, 75 and 100 samples, the least
## and most longest period, least number of loud samples
const RULES := [
	[100, 200, 70, 1, 9, 1, 14, 0, 7, 0, 7, 80, 600, 0],
	[200, 300, 90, 9, 32, 2, 14, 1, 6, 0, 4, 79, 500, 0],
	[300, 400, 100, 20, 40, 2, 19, 1, 5, 0, 3, 61, 400, 0],
	[400, 500, 115, 22, 89, 6, 18, 0, 4, 0, 3, 35, 400, 0],
	[500, 600, 127, 41, 109, 1, 14, 0, 4, 0, 1, 30, 400, 1],
	[600, 700, 127, 61, 130, 1, 14, 0, 3, 0, 0, 30, 400, 6],
	[700, 800, 127, 66, 142, 1, 14, 0, 1, 0, 0, 15, 200, 7],
	[800, 900, 127, 76, 150, 1, 9, 0, 1, 0, 0, 15, 125, 7],
	[900, 1100, 127, 90, 160, 0, 7, 0, 1, 0, 0, 20, 115, 8],
	[1100, 1300, 127, 120, 169, 0, 4, 0, 1, 0, 0, 32, 100, 9],
	[1300, 1500, 127, 150, 190, 0, 2, 0, 0, 0, 0, 32, 100, 15],
	[1500, 1883, 127, 180, 9999, 0, 2, 0, 0, 0, 0, 28, 100, 28],
	[1883, 99999, 127, 0, 9999, 0, 0, 0, 0, 0, 0, 29, 100, 28],
]

var level := 0                  # of the original, 0 to 255
var peak := 0                   # loudest sample of the last look, 0 to 127
var gain := 8.0
var _ring := PackedInt32Array()
var _at := 0                    # next place in the ring
var _fresh := 0                 # samples since the last look
var _matches := 0
var _sum := 0.0                 # for bringing the sound down to 8000 per second
var _parts := 0.0
var _middle := 0.0              # the microphone's own zero line, follows slowly


func _init() -> void:
	reset()


func reset() -> void:
	_ring.resize(WINDOW)
	_ring.fill(0)
	_at = 0
	_fresh = 0
	_matches = 0
	level = 0
	peak = 0
	_sum = 0.0
	_parts = 0.0


## Strength for the core: 0 to 7
func strength() -> int:
	if level <= 0:
		return 0
	var out := 1
	for i in range(2, 8):
		if level >= (TABLE[i - 1] + TABLE[i]) / 2:
			out = i
	return out


func feed(frames: PackedVector2Array, rate: float) -> void:
	var step := RATE / maxf(rate, 1.0)
	for f in frames:
		_sum += (f.x + f.y) * 0.5
		_parts += step
		if _parts < 1.0:
			continue
		var v := _sum * step / _parts          # the mean of the samples that belong together
		_sum = 0.0
		_parts -= 1.0
		_middle += (v - _middle) * 0.002
		_ring[_at] = clampi(roundi((v - _middle) * gain * 127.0), -127, 127)
		_at = (_at + 1) % WINDOW
		_fresh += 1
		if _fresh >= CHUNK:
			_fresh = 0
			_look()


func _look() -> void:
	peak = 0
	var loud := 0
	for i in WINDOW / 8:
		var v := absi(_ring[(_at + WINDOW - 1 - i) % WINDOW])
		peak = maxi(peak, v)
		loud += int(v >= 125)
	var buckets := [0, 0, 0, 0]
	var crossings := 0
	var longest := 0
	var last := -1
	var before := 0
	var sum := 0.0
	var squares := 0.0
	var count := 0
	if peak > 30:
		for i in WINDOW:
			var v := _ring[(_at + i) % WINDOW]
			if v > 0 and before <= 0:
				crossings += 1
				# The original leaves the first two distances out
				if last >= 0 and crossings >= 3:
					var period := i - last
					longest = maxi(longest, period)
					sum += period
					squares += period * period
					count += 1
					if period > 0 and period <= 100:
						buckets[(period - 1) / 25] += 1
				last = i
			before = v
	var rate := crossings * 8          # the original's scales cancel out for this window and rate
	level = 0
	var mean := sum / maxi(count, 1)
	var uneven := count >= 4 and peak >= 110 and squares / count - mean * mean > pow(mean * 0.55, 2.0)
	if (rate > 99 and _fits(rate, buckets, longest, loud)) or uneven:
		if _matches >= 2:
			level = 255 if rate >= 1883 else maxi(24, rate / 7 - 13)
		else:
			_matches += 1
	else:
		_matches = 0


func _fits(rate: int, b: Array, longest: int, loud: int) -> bool:
	for r: Array in RULES:
		if rate < r[0] or rate >= r[1]:
			continue
		if peak < r[2] or loud < r[13] or longest < r[11] or longest > r[12]:
			return false
		for i in 4:
			if b[i] < r[3 + i * 2] or b[i] > r[4 + i * 2]:
				return false
		return true
	return false
