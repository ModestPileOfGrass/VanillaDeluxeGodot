extends Node3D
## Swaps the DS models of the players (body, head, loose cap) for better ones out of the player's own files. The game says
## which model it draws, where, and which animation file, number and frame it plays; the better model plays the same.
## A player is swapped only if every part, the form and the animation are covered. Otherwise the DS model stays, whole.
##
## from_ds: also takes the DS ROM's own models as replacement. HD_SWAP_TEST=1 turns it on, to test without other files.

const Library := preload("library.gd")
const Character := preload("character.gd")

const MODEL := 12                 # numbers per row of d3_model, see core/ext/host/host_lists.cpp
const POWER := 40                 # column of the "state" list
const FIRE := 2
const SHELL := 5

var library: Library
var clip_id := Callable()         # (file, number) -> [path, clip name], empty = unknown
var from_ds := OS.get_environment("HD_SWAP_TEST") != ""
var swapped := 0                  # models swapped in the last step, for tests
var left := {}                    # why something was not swapped -> how often, for tests
var _parts := {}                  # "key|n" -> {character, ...}


static func is_player(n: String) -> bool:
	return Library.entry(n).get("class", "") in ["SlotPlayer", "CapModel", "ShellModel"]


func step(feed) -> void:
	swapped = 0
	for p in _parts.values(): p.character.visible = false; p.on = false
	var l: Dictionary = feed.lists
	var m: PackedInt32Array = l.get("d3_model", PackedInt32Array())
	if m.is_empty() or not (from_ds or library.available("wiiu") or library.available("wii")): return
	var names := String(l.get("d3_names", "")).split("\n")
	var f: PackedFloat32Array = l.d3_model_f
	var bodies := []; var parts := []
	for i in m.size() / MODEL:
		var n := names[i].get_slice("\t", 0) if i < names.size() else ""
		if not is_player(n): continue
		var r := {"row": i, "name": n, "now": _place(f, i * 24), "last": _place(f, i * 24 + 12), "anims": _anims(l, m, i)}
		if Library.entry(n).get("player", 0): r.group = [r]; bodies.append(r)
		else: parts.append(r)
	for r in parts:                   # heads and caps belong to the nearest body
		var best = null
		for b in bodies:
			if best == null or b.now.origin.distance_to(r.now.origin) < best.now.origin.distance_to(r.now.origin): best = b
		if best: best.group.append(r)
	var state: PackedInt32Array = l.get("state", PackedInt32Array())
	var power := state[POWER] if state.size() > POWER else 0
	var hide := {}; var used := {}
	for b in bodies:
		var ok := true
		for r in b.group:
			var why := _cover(r, power)
			if why != "": left[why] = left.get(why, 0) + 1; ok = false; break
		if not ok: continue
		var now := _shift(feed, b.now.origin.z, false); var last := _shift(feed, b.last.origin.z, true)
		for r in b.group:
			used[r.key] = used.get(r.key, 0) + 1
			var id := "%s|%d" % [r.key, used[r.key]]
			if not _parts.has(id):
				var c := library.character(r.key)
				add_child(c)
				c.view.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
				_parts[id] = {"character": c}
			var p: Dictionary = _parts[id]
			p.on = true; p.key = r.key; p.clips = r.clips
			p.now = r.now.translated(now); p.last = r.last.translated(last)
			p.character.visible = true
			hide[r.row] = true
	swapped = hide.size()
	if hide.is_empty(): return
	var q: PackedInt32Array = l.d3_batch
	for i in range(0, q.size(), 20):
		if hide.has(q[i + 10]): q[i + 6] = 4      # a kind that HdPieces leaves out
	l.d3_batch = q


func show_moment(t: float) -> void:
	for p in _parts.values():
		if not p.on: continue
		var c: Character = p.character
		c.transform = p.last.interpolate_with(p.now, t) * library.fit(p.key)
		c.pose("", 0.0); c.blend("", 0.0, 0.0)
		for i in mini(p.clips.size(), 2):
			var k: Array = p.clips[i]             # clip, last frame, frame, frames of the DS animation, share
			var from: float = k[1]
			if absf(k[2] - from) > k[3] * 0.5: from += k[3] if k[2] > from else -k[3]     # over the end of a loop
			var at := library.frame_for(p.key, k[0], fposmod(lerpf(from, k[2], t), k[3]), k[3])
			if i == 0: c.pose(k[0], at)
			else: c.blend(k[0], at, k[4])


# Finds model and clips. "" = covered, else the reason why not.
func _cover(r: Dictionary, power: int) -> String:
	if power == SHELL: return "shell form"        # no other game has it
	var better := not library.find(r.name).is_empty()
	if not better and not from_ds: return "no model for " + r.name
	r.key = r.name + ("#fire" if power == FIRE else "")
	if better and power == FIRE: return "fire colours"   # until the names of the colour textures are known
	if not library.is_ready(r.key):
		library.prepare(r.key)
		return "still reading"
	if library._models.get(r.key) == null: return "cannot read " + r.name
	r.clips = []
	for a in r.anims:
		if a.kind != "J.AC": continue
		var id: Array = clip_id.call(a.file, a.index)
		if id.is_empty(): return "unknown animation %d #%d" % [a.file, a.index]
		var c := ""
		if better: c = library.clip_for(r.key, id[1])
		elif library._models[r.key].has_clip("%s#%d" % [id[0], a.index]): c = "%s#%d" % [id[0], a.index]
		if c == "": return "no clip for " + id[1]
		r.clips.append([c, a.last, a.frame, maxf(a.frames, 1.0), a.weight])
	return ""


static func _place(f: PackedFloat32Array, o: int) -> Transform3D:
	return Transform3D(Vector3(f[o], f[o + 1], f[o + 2]), Vector3(f[o + 3], f[o + 4], f[o + 5]), Vector3(f[o + 6], f[o + 7], f[o + 8]), Vector3(f[o + 9], f[o + 10], f[o + 11]))


static func _anims(l: Dictionary, m: PackedInt32Array, i: int) -> Array:
	var out := []
	for k in m[i * MODEL + 8]:
		var o := (i * 6 + k) * 4; var g := (i * 6 + k) * 3
		out.append({"kind": l.d3_anim.slice(o, o + 1).to_byte_array().get_string_from_ascii(), "file": l.d3_anim[o + 1], "index": l.d3_anim[o + 2],
			"frames": float(l.d3_anim[o + 3]), "frame": l.d3_anim_f[g], "last": l.d3_anim_f[g + 1], "weight": l.d3_anim_f[g + 2]})
	return out


# Large distances in depth are pressed together as in HdFeed.depth, by the same amount for all parts of one player.
static func _shift(feed, z: float, last: bool) -> Vector3:
	var o: Vector3 = feed.piece_offset(last)
	var d := z + o.z
	o.z += 5.0 + (-1.0 if d < 0.0 else 1.0) * 7.0 * (1.0 - exp(-absf(d) / 110.0)) - d
	return o
