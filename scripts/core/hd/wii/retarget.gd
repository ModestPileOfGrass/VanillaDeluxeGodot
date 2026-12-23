extends RefCounted
## Carries an animation over from one skeleton to another, for movements only the DS game has. Both models are first
## looked at in a pose they share (the reference, for example the first frame of "wait"). After that every bone turns as
## much as its partner turns, limbs keep their own length, and the hips move by the partner's way times the size ratio.

const Data := preload("model_data.gd")
const Clip := preload("clip.gd")


## Pairs of bones with the same name (upper and lower case do not matter), plus the ones given in extra (own -> other).
static func pairs(own: Data, other: Data, extra := {}) -> PackedInt32Array:
	var out := PackedInt32Array()
	var low := {}
	for i in other.bone_name.size(): low[other.bone_name[i].to_lower()] = i
	for n in own.bone_name: out.append(low.get(String(extra.get(n, n)).to_lower(), -1))
	return out


## from: clip of the other model. own_ref, other_ref: all bones of both in the shared pose.
static func run(own: Data, own_ref: Array, other: Data, other_ref: Array, from: Clip, pair: PackedInt32Array) -> Clip:
	var c := Clip.new()
	c.name = from.name; c.frames = from.frames; c.loop = from.loop
	var size := _height(own, own_ref) / maxf(_height(other, other_ref), 0.001)
	var source := func(f: float) -> Array:
		if from.world.is_valid(): return from.world.call(f)
		return world_at(other, from, f)
	c.world = func(f: float) -> Array:
		var now: Array = source.call(f)
		var out := []
		var moved := false
		for i in own.bone_name.size():
			var p := own.bone_parent[i]
			var ref: Transform3D = own_ref[i]
			var at: Vector3 = ref.origin
			var turn := ref.basis
			if p >= 0:
				var step: Transform3D = out[p] * (own_ref[p] as Transform3D).affine_inverse()
				at = step * ref.origin
				turn = step.basis * ref.basis
			var k := pair[i]
			if k >= 0:
				var a: Basis = (now[k] as Transform3D).basis.orthonormalized() * (other_ref[k] as Transform3D).basis.orthonormalized().inverse()
				turn = a * ref.basis
				if p < 0 or not moved:    # the first partner carries the whole body
					at = ref.origin + (now[k].origin - other_ref[k].origin) * size
					moved = true
			out.append(Transform3D(turn, at))
		return out
	return c


static func world_at(m: Data, c: Clip, f: float) -> Array:
	var s := m.bone_scale.duplicate(); var r := m.bone_rot.duplicate(); var p := m.bone_pos.duplicate(); var q := m.bone_quat.duplicate()
	for i in m.bone_name.size():
		var cur = c.bones.get(m.bone_name[i])
		if cur != null:
			var v := [s[i], r[i], p[i]]
			for k in 9:
				if cur[k] != null: v[k / 3][k % 3] = Clip.sample(cur[k], f)
			s[i] = v[0]; r[i] = v[1]; p[i] = v[2]
			if cur[3] != null or cur[4] != null or cur[5] != null: q[i] = null
		var qs = c.quats.get(m.bone_name[i])
		if qs != null:
			var g := mini(int(f) * 4, qs.size() - 4)
			q[i] = Quaternion(qs[g], qs[g + 1], qs[g + 2], qs[g + 3]).normalized()
	return m.pose_world(s, r, p, q)


static func _height(m: Data, ref: Array) -> float:
	var lo := INF; var hi := -INF
	for t in ref: lo = minf(lo, t.origin.y); hi = maxf(hi, t.origin.y)
	return hi - lo
