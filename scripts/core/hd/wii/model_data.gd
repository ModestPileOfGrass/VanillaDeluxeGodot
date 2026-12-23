extends RefCounted
## One 3D model as plain data, the same for every source (Wii U, Wii, DS). A reader fills it, model.gd turns it into
## engine resources. No engine objects in here except images, so it can be built on a worker thread.
##
## Space: the source's own units, x right, y up, z to the viewer. scale_to_px in the table turns them into DS pixels.
## Corners are stored in the bind pose of the whole model. A pose is one matrix per bone (bone now * inverse bind).

enum { SCALE_PLAIN, SCALE_SOFT, SCALE_MAYA }  # how a bone's scale reaches its children

var name := ""
var source := ""                 # "wiiu", "wii", "ds"

# bones, parents always before children
var bone_name := PackedStringArray()
var bone_parent := PackedInt32Array()
var bone_scale := PackedVector3Array()
var bone_rot := PackedVector3Array()    # degrees, turned around x, then y, then z
var bone_pos := PackedVector3Array()
var bone_quat := []                     # used instead of bone_rot where not null (Wii U)
var bone_comp := PackedByteArray()      # 1 = does not take the parent's own scale (Maya segment scale compensate)
var bone_billboard := PackedByteArray() # 0 no, 1 faces the viewer, 2 only turns around y
var bone_shown := PackedByteArray()
var scale_rule := SCALE_PLAIN
var bind: Array[Transform3D] = []
var bind_inv: Array[Transform3D] = []

# surfaces: {name, pos, nrm, col (or empty), uv: [PackedVector2Array], bones (4 bytes per corner), weights (same),
#   idx, material (number), bone (whose visibility counts), order, soft (translucent)}
var surfaces: Array[Dictionary] = []

# materials: {name, code (body of the shader, see materials.gd), modes: [], uniforms: {name: value},
#   textures: [{name, palette, wrap_u, wrap_v}], soft, slots}
var materials: Array[Dictionary] = []

# clips: name -> clip.gd
var clips := {}

var texture_source: RefCounted   # has image(name, palette) -> Image


func bone(n: String) -> int:
	return bone_name.find(n)


## Bind pose from the bones' own numbers. Readers with stored bind matrices fill bind and bind_inv themselves.
func make_bind() -> void:
	bind = pose_world(bone_scale, bone_rot, bone_pos, bone_quat)
	bind_inv.clear()
	for t in bind: bind_inv.append(t.affine_inverse())


## Where all bones are for the given local values. Follows the source's rule for scales.
func pose_world(s: PackedVector3Array, r: PackedVector3Array, t: PackedVector3Array, q := []) -> Array[Transform3D]:
	var out: Array[Transform3D] = []
	var n := bone_name.size()
	out.resize(n)
	var soft: PackedVector3Array  # scales kept apart from the turns
	var frame: Array[Transform3D] = []
	if scale_rule == SCALE_SOFT:
		soft.resize(n); frame.resize(n)
	for i in n:
		var p := bone_parent[i]
		var b: Basis
		if i < q.size() and q[i] != null: b = Basis(q[i])
		else:
			var e := r[i] * (PI / 180.0)
			b = Basis.from_euler(e, EULER_ORDER_ZYX)
		if scale_rule == SCALE_SOFT:
			var up: Transform3D = frame[p] if p >= 0 else Transform3D.IDENTITY
			var us: Vector3 = soft[p] if p >= 0 else Vector3.ONE
			frame[i] = up * Transform3D(b, t[i] * us)
			soft[i] = us * s[i]
			out[i] = Transform3D(frame[i].basis * Basis.from_scale(soft[i]), frame[i].origin)
			continue
		if p >= 0 and bone_comp[i]:
			var ps := s[p]
			b = Basis.from_scale(Vector3(1.0 / ps.x if ps.x else 0.0, 1.0 / ps.y if ps.y else 0.0, 1.0 / ps.z if ps.z else 0.0)) * b
		var l := Transform3D(b * Basis.from_scale(s[i]), t[i])
		out[i] = out[p] * l if p >= 0 else l
	return out
