extends Node3D
## Deluxe mode: a block of ice around everything that is frozen (list "deluxe" of the core, see core/deluxe/deluxe.h).

const PLAYER := 0
const ITEM := 1
const FROZEN := 2
const TALL := {0x55: 12.0, 0x5e: 28.0, 0x5f: 28.0, 0x60: 26.0, 0x65: 26.0, 0x44: 30.0, 0x58: 30.0, 0x59: 30.0, 0x91: 24.0}   # height of a thing by its kind, else 18
const ROW := 36                   # numbers per object of w_object: 0 id, 1 kind, 5 x, 6 y down

var _blocks := {}                 # object id -> MeshInstance3D
var _places := {}                 # object id -> [last, now, steps left]
var _ice: Material


static func rows(lists: Dictionary, what: int) -> Dictionary:
	var out := {}
	var l: PackedInt32Array = lists.get("deluxe", PackedInt32Array())
	for i in range(0, l.size() - 2, 3):
		if l[i] == what: out[l[i + 1]] = l[i + 2]
	return out


func step(feed) -> void:
	var now := rows(feed.lists, FROZEN)
	for id in _blocks.keys():
		if not now.has(id):
			_blocks[id].queue_free()
			_blocks.erase(id); _places.erase(id)
	if now.is_empty(): return
	var o: PackedInt32Array = feed.lists.get("w_object", PackedInt32Array())
	for i in range(0, o.size(), ROW):
		var id := o[i]
		if not now.has(id): continue
		var at := Vector3(o[i + 5], -o[i + 6], 0.0) / 4096.0
		if not _blocks.has(id): _blocks[id] = _block(TALL.get(o[i + 1], 18.0))
		_places[id] = [_places[id][1] if _places.has(id) else at, at, now[id]]


func show_moment(t: float) -> void:
	for id in _blocks:
		if not _places.has(id): continue
		var p: Array = _places[id]
		var shake := sin(p[2] * 2.1) * 0.7 if p[2] < 60 else 0.0       # it trembles before it breaks open
		_blocks[id].position = p[0].lerp(p[1], t) + Vector3(shake, _blocks[id].get_meta("tall") * 0.5, 2.0)


func _block(tall: float) -> MeshInstance3D:
	if _ice == null:
		var m := StandardMaterial3D.new()
		m.albedo_color = Color(0.55, 0.85, 1.0, 0.45)
		m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		m.roughness = 0.08; m.metallic_specular = 0.9
		m.rim_enabled = true; m.rim = 1.0; m.rim_tint = 0.2
		m.emission_enabled = true; m.emission = Color(0.25, 0.5, 0.7); m.emission_energy_multiplier = 0.35
		_ice = m
	var n := MeshInstance3D.new()
	var b := BoxMesh.new()
	b.size = Vector3(maxf(18.0, tall * 0.8), tall + 2.0, 16.0)
	n.mesh = b; n.material_override = _ice
	n.set_meta("tall", tall)
	add_child(n)
	return n
