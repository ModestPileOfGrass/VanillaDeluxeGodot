extends RefCounted
## Lifting a friend looks like in the Wii U game: its four animations for holding a player (carryP_start, _wait, _walk, _throw)
## out of the player's own files, laid over the bones of the running game before anything is drawn with them. The game says who
## lifts whom (list coop_carry). Without these files the game's own pose stays: the arms of somebody who hangs from an edge.

const Clip := preload("clip.gd")
const Library := preload("library.gd")
const ARCHIVE := "P_rcha"
const CLIPS := ["carryP_start", "carryP_wait", "carryP_walk", "carryP_throw"]
const LIFT := 11                 # steps of carryP_start, as in core/coop/coop_player.cpp
const THROW := 22                # so long the throw is seen, then the game's own walking goes on
const MODEL := 12
const UPPER := "spin"            # chest, arms and head hang on this bone
const LEGS := 1.0 / 1.8          # hips of the DS models against those of the animations: the same for small and big
const ROOT := "skl_root"
const APART := {"arm_l1": -14.0, "arm_r1": 14.0}   # degrees the arms go further apart, and how much they stretch: past the big caps, up to the shoes
const REACH := {"arm_l2": 1.45, "arm_r2": 1.45, "wrist_l1": 1.45, "wrist_r1": 1.45}

var clips := {}                  # name -> Clip, empty until they are read
var _task := -1


## Reads the animations on another thread, once.
func prepare(library: Library) -> void:
	if _task != -1: return
	var path := library._path("wiiu", ARCHIVE) if library.available("wiiu") else ""
	if path == "": _task = -2; return
	_task = WorkerThreadPool.add_task(func() -> void:
		var files := Library._contents(path)
		for f in files:
			var r := Library._reader(files[f])
			if r == null: continue
			var all: Dictionary = r.clips()
			var found := {}
			for n in CLIPS:
				if all.has(n): found[n] = r.clip(n, all[n])
			if found.size() == CLIPS.size(): (func() -> void: clips = found).call_deferred())


func _notification(what: int) -> void:
	if what == NOTIFICATION_PREDELETE and _task >= 0: WorkerThreadPool.wait_for_task_completion(_task)


## Changes d3_bone_f of everybody who lifts, holds or throws. names: the lines of d3_names.
func apply(l: Dictionary, names: PackedStringArray, clip_id: Callable) -> void:
	var who: PackedInt32Array = l.get("coop_carry", PackedInt32Array())
	if who.is_empty() or clips.is_empty(): return
	var m: PackedInt32Array = l.d3_model
	var b: PackedFloat32Array = l.d3_bone_f
	var parents: PackedInt32Array = l.d3_bone
	for i in range(0, who.size(), 7):
		if who[i + 1] != 1: continue
		var body := -1
		var others := []
		for k in m.size() / MODEL:
			if m[k * MODEL + 2] != who[i]: continue
			if names[k].contains("\t" + ROOT): body = k
			else: others.append(k)
		if body < 0: continue
		var anim := ""
		var phase := 0.0
		var a: int = body * 6 * 4
		if l.d3_anim.size() > a + 3 and l.d3_anim[a + 3] > 0:
			var id: Array = clip_id.call(l.d3_anim[a + 1], l.d3_anim[a + 2]) if clip_id.is_valid() else []
			anim = id[1] if id.size() > 1 else ""
			phase = l.d3_anim_f[body * 6 * 3] / float(l.d3_anim[a + 3])
		var pick := _pick(who, i, anim, phase)
		if pick.is_empty(): continue
		var node := names[body].split("\t").slice(1)
		var first := m[body * MODEL + 6]
		var legs := LEGS
		var reach := 0.0 if pick[0] == "carryP_throw" else clampf(who[i + 2] / float(LIFT), 0.0, 1.0)
		for t in 2:                       # 0 = now, 1 = one step ago
			var at := t * 12
			var before := _read(b, (first + node.find("face_1")) * 24 + at) if node.has("face_1") else Transform3D.IDENTITY
			_pose(b, parents, first, node, at, clips[pick[0]], maxf(pick[1] - t * pick[3], 0.0), pick[2], legs, reach)
			if not node.has("face_1"): continue
			var turn := _read(b, (first + node.find("face_1")) * 24 + at) * before.affine_inverse()
			for k: int in others:          # head and cap sit on the neck
				for j in m[k * MODEL + 7]:
					var o := (m[k * MODEL + 6] + j) * 24 + at
					_write(b, o, turn * _read(b, o))
	l.d3_bone_f = b


# [clip, frame, only the upper body, frames per step]
func _pick(who: PackedInt32Array, i: int, anim: String, phase: float) -> Array:
	var lift := who[i + 2]; var letting := who[i + 3]
	if letting >= 0:
		return ["carryP_throw", float(letting) + 2.0, false, 1.0] if letting <= THROW and anim.contains("throw") else []
	if lift < LIFT: return ["carryP_start", float(lift), false, 1.0]
	var idle := fmod(float(lift - LIFT), float(clips["carryP_wait"].frames))
	if who[i + 4] == 0 or who[i + 6] != 0: return ["carryP_wait", idle, true, 1.0]    # in the air and ducking: only the arms
	if absi(who[i + 5]) > 0x200:
		var n := float(clips["carryP_walk"].frames)
		return ["carryP_walk", phase * n, false, n / 24.0]
	return ["carryP_wait", idle, false, 1.0]


func _pose(b: PackedFloat32Array, parents: PackedInt32Array, first: int, node: PackedStringArray, at: int, c: Clip, frame: float, upper: bool, legs: float, reach: float) -> void:
	var was: Array[Transform3D] = []
	for i in node.size(): was.append(_read(b, (first + i) * 24 + at))
	var now := was.duplicate()
	var moved := {}
	for i in node.size():
		var p := parents[(first + i) * 3]

		if p < 0 or p >= node.size() or p == i: continue
		var n := node[i]
		var own := was[p].affine_inverse() * was[i]
		var mine: bool = c.bones.has(n) and (not upper or n == UPPER or moved.has(p))
		if mine:
			var v: Array = c.bones[n]
			var turn := Vector3(deg_to_rad(Clip.sample(v[3], frame)), deg_to_rad(Clip.sample(v[4], frame)), deg_to_rad(Clip.sample(v[5], frame)))
			own = Transform3D(Basis.from_euler(turn, EULER_ORDER_ZYX), own.origin)
			if APART.has(n): own.basis = Basis(Vector3.UP, deg_to_rad(APART[n] * reach)) * own.basis
			if REACH.has(n): own.origin *= lerpf(1.0, REACH[n], reach)
			if n == ROOT: own.origin = Vector3(Clip.sample(v[6], frame), Clip.sample(v[7], frame), Clip.sample(v[8], frame)) * legs
		if mine or moved.has(p):
			now[i] = now[p] * own
			moved[i] = true
			_write(b, (first + i) * 24 + at, now[i])


static func _read(b: PackedFloat32Array, o: int) -> Transform3D:
	return Transform3D(Vector3(b[o], b[o + 1], b[o + 2]), Vector3(b[o + 3], b[o + 4], b[o + 5]), Vector3(b[o + 6], b[o + 7], b[o + 8]), Vector3(b[o + 9], b[o + 10], b[o + 11]))


static func _write(b: PackedFloat32Array, o: int, t: Transform3D) -> void:
	for k in 3:
		b[o + k] = t.basis.x[k]
		b[o + 3 + k] = t.basis.y[k]
		b[o + 6 + k] = t.basis.z[k]
		b[o + 9 + k] = t.origin[k]
