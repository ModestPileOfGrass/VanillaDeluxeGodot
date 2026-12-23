extends RefCounted
## One animation of a model, source independent. Holds curves; bake() works them out for every whole frame.

var name := ""
var frames := 1          # length. A looping clip is again at its start at frame == frames
var loop := false

# bone name -> Array of 9 (scale xyz, turn xyz in degrees, place xyz): null = as in the model, else a curve
var bones := {}
var quats := {}          # bone name -> PackedFloat32Array xyzw per frame, instead of the turn curves (Wii U)
var textures := {}       # material name -> {slot number: Array [frame, texture, palette, ...]} picture swaps
var tex_moves := {}      # material name -> {layer: Array of 5 curves (scale u v, turn, place u v)}
var colors := {}         # material name -> {target: {mask: Color, values: PackedColorArray}}
var shown := {}          # bone name -> PackedByteArray, 1 = drawn
var world := Callable()  # instead of curves: world.call(frame) gives the place of every bone (DS and carried over poses)


## Curves are small arrays: [KEYS, frames f32[], values f32[], slopes f32[]] or [EVERY, values f32[]] or [FIXED, value].
enum { FIXED, KEYS, EVERY }


static func sample(c: Array, f: float) -> float:
	match c[0]:
		FIXED: return c[1]
		EVERY:
			var v: PackedFloat32Array = c[1]
			var i := clampi(int(f), 0, v.size() - 1)
			return lerpf(v[i], v[mini(i + 1, v.size() - 1)], f - i)
	var fr: PackedFloat32Array = c[1]
	var n := fr.size()
	if n == 0: return 0.0
	if f <= fr[0]: return c[2][0]
	if f >= fr[n - 1]: return c[2][n - 1]
	return _hermite(c, fr.bsearch(f, false) - 1, f)


static func _hermite(c: Array, k: int, f: float) -> float:
	var f0: float = c[1][k]; var f1: float = c[1][k + 1]
	var v0: float = c[2][k]; var v1: float = c[2][k + 1]
	var d := f1 - f0
	if d <= 0.0: return v1
	var t := (f - f0) / d
	var u := t - 1.0
	return v0 + (v0 - v1) * (2.0 * t - 3.0) * t * t + (f - f0) * u * (u * c[3][k] + t * c[3][k + 1])


## Values at frames 0 .. count-1.
static func all(c: Array, count: int) -> PackedFloat32Array:
	var out := PackedFloat32Array()
	out.resize(count)
	if c[0] == FIXED:
		out.fill(c[1])
		return out
	if c[0] == EVERY:
		var v: PackedFloat32Array = c[1]
		var last := v.size() - 1
		for i in count: out[i] = v[mini(i, last)]
		return out
	var fr: PackedFloat32Array = c[1]
	var n := fr.size()
	if n == 0: return out
	var k := 0
	for i in count:
		if i <= fr[0]: out[i] = c[2][0]
		elif i >= fr[n - 1]: out[i] = c[2][n - 1]
		else:
			while fr[k + 1] <= i: k += 1
			out[i] = _hermite(c, k, i)
	return out


## Rows of the pose table: for every frame 0 .. frames, for every bone, 3 texels (4 floats): the rows of the basis of
## (bone now * inverse bind) and beside them x, y, z of the joint now. frames + 1 rows, so a loop can be blended across its end.
func bake(m: RefCounted) -> PackedFloat32Array:
	var nb: int = m.bone_name.size()
	var rows := frames + 1
	var tracks := []        # per bone: null or 9 arrays
	for i in nb:
		var cur = bones.get(m.bone_name[i])
		if cur == null:
			tracks.append(null)
			continue
		var t := []
		for k in 9: t.append(null if cur[k] == null else all(cur[k], rows))
		tracks.append(t)
	var qt := []
	for i in nb: qt.append(quats.get(m.bone_name[i]))
	var euler := PackedByteArray()          # a clip may turn by angles although the skeleton itself uses quaternions
	for i in nb: euler.append(1 if tracks[i] != null and qt[i] == null and (tracks[i][3] != null or tracks[i][4] != null or tracks[i][5] != null) else 0)
	var out := PackedFloat32Array()
	out.resize(rows * nb * 12)
	var s: PackedVector3Array = m.bone_scale.duplicate()
	var r: PackedVector3Array = m.bone_rot.duplicate()
	var p: PackedVector3Array = m.bone_pos.duplicate()
	var q: Array = m.bone_quat.duplicate()
	for i in nb:
		if euler[i]: q[i] = null
	var o := 0
	for f in rows:
		for i in nb:
			var t = tracks[i]
			if t != null:
				var v := s[i]
				if t[0] != null: v.x = t[0][f]
				if t[1] != null: v.y = t[1][f]
				if t[2] != null: v.z = t[2][f]
				s[i] = v
				v = r[i]
				if t[3] != null: v.x = t[3][f]
				if t[4] != null: v.y = t[4][f]
				if t[5] != null: v.z = t[5][f]
				r[i] = v
				v = p[i]
				if t[6] != null: v.x = t[6][f]
				if t[7] != null: v.y = t[7][f]
				if t[8] != null: v.z = t[8][f]
				p[i] = v
			if qt[i] != null:
				var a: PackedFloat32Array = qt[i]
				var g := mini(f * 4, a.size() - 4)
				q[i] = Quaternion(a[g], a[g + 1], a[g + 2], a[g + 3]).normalized()
		var w: Array = world.call(f) if world.is_valid() else m.pose_world(s, r, p, q)
		for i in nb:
			var b: Basis = w[i].basis * m.bind_inv[i].basis
			var at: Vector3 = w[i].origin
			out[o] = b.x.x; out[o + 1] = b.y.x; out[o + 2] = b.z.x; out[o + 3] = at.x
			out[o + 4] = b.x.y; out[o + 5] = b.y.y; out[o + 6] = b.z.y; out[o + 7] = at.y
			out[o + 8] = b.x.z; out[o + 9] = b.y.z; out[o + 10] = b.z.z; out[o + 11] = at.z
			o += 12
	return out
