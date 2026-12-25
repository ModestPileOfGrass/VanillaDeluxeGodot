extends RefCounted
## Lifting a friend looks like in the Wii U game: its four animations for holding a player (carryP_start, _wait, _walk, _throw)
## out of the player's own files, laid over the bones of the running game before anything is drawn with them. The game says who
## lifts whom (list coop_carry). Without these files the game's own pose stays: the arms of somebody who hangs from an edge.

const Clip := preload("clip.gd")
const Library := preload("library.gd")
const ARCHIVE := "P_rcha"
const CLIPS := ["carryP_start", "carryP_wait", "carryP_walk", "carryP_throw"]
const GLIDE := "M_glide"         # Super Acorn: arms and legs stretched, the skin of the suit open
const FLAP := "M_flutter"       # and the push up in the air
const SPIN := "PL_spin_jump"    # Propeller Mushroom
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
			if found.size() < CLIPS.size(): continue
			for n in [GLIDE, FLAP, SPIN]:
				if all.has(n): found[n] = r.clip(n, all[n])
			(func() -> void: clips = found).call_deferred())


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


# [turn of the game, clip, its frame, share one step ago, share now, height of that step] per object
var _moves := {}

## The movements of the suits, out of the player's own files. suits: object -> suit (2 propeller, 3 acorn).
## Propeller: the spin up with both arms out. Acorn: who holds jump falls 1.25 pixels per step, step after step (deluxe_powers.cpp:
## GLIDE_FALL and one step of weight), who presses run in the air is pushed up once more and flaps.
func suit_moves(l: Dictionary, names: PackedStringArray, clip_id: Callable, suits: Dictionary) -> void:
	if not clips.has(GLIDE): return
	var m: PackedInt32Array = l.d3_model
	var f: PackedFloat32Array = l.d3_model_f
	var turn := int(l.get("state", PackedInt32Array([0]))[0])
	for k in m.size() / MODEL:
		var id := m[k * MODEL + 2]
		var suit: int = suits.get(id, 0)
		if suit < 2 or not names[k].contains("\t" + ROOT): continue
		var had: Array = _moves.get(id, [turn - 1, GLIDE, 0.0, 0.0, 0.0, 0.0])
		if turn != had[0]:
			var up := f[k * 24 + 10] - f[k * 24 + 22]
			var a := k * 6 * 4
			var anim := ""
			if l.d3_anim.size() > a + 3 and l.d3_anim[a + 3] > 0 and clip_id.is_valid():
				var n: Array = clip_id.call(l.d3_anim[a + 1], l.d3_anim[a + 2])
				anim = n[1] if n.size() > 1 else ""
			var air := not ("run" in anim or "walk" in anim or "wait" in anim or "slip" in anim)
			var want := ""
			if suit == 2 and "spin" in anim and absf(up) > 0.01: want = SPIN
			elif suit == 3 and air:
				if absf(up + 1.25) < 0.02 and absf(had[5] + 1.25) < 0.02: want = GLIDE
				elif up > 2.0 and had[5] < 1.0 and had[5] != 0.0 or had[1] == FLAP and had[4] > 0.0 and up > 0.0: want = FLAP
			if want != "" and not clips.has(want): want = ""
			var frame: float = had[2] + (1.0 if had[1] == FLAP else 0.5) if want == "" or want == had[1] else 0.0
			had = [turn, want if want != "" else had[1], frame, had[4], move_toward(had[4], 1.0 if want != "" else 0.0, 0.2), up]
			_moves[id] = had
		if had[3] <= 0.0 and had[4] <= 0.0: continue
		var c: Clip = clips[had[1]]
		var b: PackedFloat32Array = l.d3_bone_f
		var node := names[k].split("\t").slice(1)
		var first := m[k * MODEL + 6]
		for t in 2:                       # 0 = now, 1 = one step ago
			var at := t * 12
			var share: float = had[4 - t]
			if share <= 0.0: continue
			var neck: int = (first + node.find("face_1")) * 24 + at
			var before := _read(b, neck)
			var frame := maxf(had[2] - t * (1.0 if had[1] == FLAP else 0.5), 0.0)
			frame = minf(frame, c.frames) if had[1] == SPIN else fposmod(frame, c.frames)
			_pose(b, l.d3_bone, first, node, at, c, frame, false, LEGS, 0.0, share)
			if not node.has("face_1"): continue
			var change := _read(b, neck) * before.affine_inverse()
			for o in m.size() / MODEL:     # head and cap sit on the neck
				if o == k or m[o * MODEL + 2] != id: continue
				for j in m[o * MODEL + 7]:
					var x := (m[o * MODEL + 6] + j) * 24 + at
					_write(b, x, change * _read(b, x))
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


func _pose(b: PackedFloat32Array, parents: PackedInt32Array, first: int, node: PackedStringArray, at: int, c: Clip, frame: float, upper: bool, legs: float, reach: float, share := 1.0) -> void:
	var was: Array[Transform3D] = []
	for i in node.size(): was.append(_read(b, (first + i) * 24 + at))
	var now := was.duplicate()
	var moved := {}
	for i in node.size():
		var p := parents[(first + i) * 3]

		if p < 0 or p >= node.size() or p == i: continue
		var n := node[i]
		var own := was[p].affine_inverse() * was[i]
		var game := own
		var mine: bool = c.bones.has(n) and (not upper or n == UPPER or moved.has(p))
		if mine:
			var v: Array = c.bones[n]
			var turn := Vector3(deg_to_rad(Clip.sample(v[3], frame)), deg_to_rad(Clip.sample(v[4], frame)), deg_to_rad(Clip.sample(v[5], frame)))
			own = Transform3D(Basis.from_euler(turn, EULER_ORDER_ZYX), own.origin)
			if APART.has(n): own.basis = Basis(Vector3.UP, deg_to_rad(APART[n] * reach)) * own.basis
			if REACH.has(n): own.origin *= lerpf(1.0, REACH[n], reach)
			if n == ROOT: own.origin = Vector3(Clip.sample(v[6], frame), Clip.sample(v[7], frame), Clip.sample(v[8], frame)) * legs
			if share < 1.0: own = Transform3D(game.basis.orthonormalized().slerp(own.basis.orthonormalized(), share), game.origin.lerp(own.origin, share))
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
