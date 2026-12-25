extends Node3D
## Swaps the DS models of the players (body, head, loose cap) and of single things ("solo": Star Coins) for better ones out of the player's own files. The game says
## which model it draws, where, and which animation file, number and frame it plays; the better model plays the same.
## A player is swapped only if every part, the form and the animation are covered. Otherwise the DS model stays, whole.
##
## Models with the DS skeleton (Wii U) take the bones straight from the running game (live_pose.gd), so every movement is
## covered. Others play clips of the same name.
##
## from_ds: also takes the DS ROM's own models as replacement. HD_SWAP_TEST=1 turns it on, to test without other files.

const Library := preload("library.gd")
const Character := preload("character.gd")
const Feed := preload("res://scripts/core/hd/render/hd_feed.gd")
const Frozen := preload("frozen.gd")
const LivePose := preload("live_pose.gd")
const CarryPose := preload("carry_pose.gd")

const MODEL := 12                 # numbers per row of d3_model, see core/ext/host/host_lists.cpp
const POWER := 40                 # column of the "state" list
const FIRE := 2
const SHELL := 5
## Face pictures of the DS (mario_eye.1 open, 2 half, 3 closed, 4 hurt) -> number of the newer game's picture.
const FACES := {1: 0, 2: 1, 3: 2, 4: 5}
## How the bosses with a skeleton of their own stand while they wait.
const WAITS := {"koopa": "kp_wait", "koopa_jr": "lkp_wait"}

var library: Library
var carry := CarryPose.new()
var face_keys := Callable()       # (file, number) -> [[frame, face number], ...]
var clip_id := Callable()         # (file, number) -> [path, clip name], empty = unknown
var from_ds := OS.get_environment("HD_SWAP_TEST") != ""
var swapped := 0                  # models swapped in the last step, for tests
var left := {}                    # why something was not swapped -> how often, for tests
var _palettes := {}               # DS body and palette -> true = fire colours
var _parts := {}                  # "key|n" -> {character, ...}


static func is_player(n: String) -> bool:
	return Library.entry(n).get("class", "") in ["SlotPlayer", "CapModel"] or Library.entry(n).get("solo", 0) == 1 or Library.Table.SAME_BONES.has(n) or Library.Table.BY_CLIPS.has(n)


func step(feed) -> void:
	swapped = 0
	for p in _parts.values(): p.character.visible = false; p.on = false
	var l: Dictionary = feed.lists
	var m: PackedInt32Array = l.get("d3_model", PackedInt32Array())
	if m.is_empty() or not (from_ds or library.available("wiiu") or library.available("wii")): return
	var names := String(l.get("d3_names", "")).split("\n")
	if l.has("coop_carry"):
		carry.prepare(library)
		carry.apply(l, names, clip_id)
	if l.has("deluxe") and l.deluxe.size():
		carry.prepare(library)
		carry.suit_moves(l, names, clip_id, Frozen.rows(l, Frozen.PLAYER))
	var f: PackedFloat32Array = l.d3_model_f
	var bodies := []; var parts := []
	for i in m.size() / MODEL:
		var n := names[i].get_slice("\t", 0) if i < names.size() else ""
		if not is_player(n): continue
		var r := {"row": i, "name": n, "now": _place(f, i * 24), "last": _place(f, i * 24 + 12), "anims": _anims(l, m, i)}
		if Library.Table.SAME_BONES.has(n) or Library.Table.BY_CLIPS.has(n) or Library.entry(n).get("player", 0) or Library.entry(n).get("solo", 0): r.group = [r]; bodies.append(r)
		else: parts.append(r)
	for r in parts:                   # heads and caps belong to the nearest body
		var best = null
		for b in bodies:
			if Library.entry(b.name).get("player", 0) != 1: continue
			if best == null or b.now.origin.distance_to(r.now.origin) < best.now.origin.distance_to(r.now.origin): best = b
		if best: best.group.append(r)
	var state: PackedInt32Array = l.get("state", PackedInt32Array())
	var power := state[POWER] if state.size() > POWER else 0
	var skins := _skins_of(l, bodies, power)
	var suits: Dictionary = Frozen.rows(l, Frozen.PLAYER)       # Deluxe game mode: what the fire form really is
	if l.has("deluxe") and l.deluxe.size():      # read the suits before the first one is picked up
		for b in bodies:
			for k in Library.Table.SUITS:
				for n: String in Library.Table.SUITS[k]:
					if n.begins_with(b.name.get_slice("_", 0)) or b.name.begins_with("small") and n.begins_with("mario") or b.name.begins_with("s_luigi") and n.begins_with("luigi"): library.prepare("%s@%d" % [n, k])
	var drawn := {}                   # the game leaves somebody who was hit out of every other picture
	var parts_now: PackedInt32Array = l.d3_batch
	var hit := {}                     # those the game colours in this step
	for i in range(10, parts_now.size(), 20):
		drawn[parts_now[i]] = true
		if parts_now[i + 7] & 32: hit[parts_now[i]] = true
	var flash: Color = HdPieces.fog_of(l) if not hit.is_empty() else Color(0, 0, 0, 0)
	var hide := {}; var used := {}
	for b in bodies:
		var ok := true
		for r in b.group:
			r.suit = suits.get(m[b.row * MODEL + 2], 0) if power == FIRE else 0
			var why := _cover(r, power)
			if why != "": left[why] = left.get(why, 0) + 1; ok = false; break
		if not ok: continue
		var gone := not drawn.has(b.row)  # not in this picture, or
		# inside the blue shell the DS shows nothing of the player
		for a in b.anims:
			if a.kind == "J.AC" and power == SHELL and b.name.ends_with("_model"): gone = gone or "shell_in" in clip_id.call(a.file, a.index)
		var now := _shift(feed, b.now.origin.z, false); var last := _shift(feed, b.last.origin.z, true)
		if feed.inside.has(m[b.row * MODEL + 2]): now += Feed.INTO; last += Feed.INTO
		for r in b.group:
			used[r.key] = used.get(r.key, 0) + 1
			var id := "%s|%d" % [r.key, used[r.key]]
			hide[r.row] = true; r.id = id
			if r.live:
				_live(id, r, l, m, now, last, FIRE if skins.get(b.row, power == FIRE) else 0)
				_parts[id].character.set_instance_shader_parameter("hd_flash", flash if hit.has(r.row) else Color(0, 0, 0, 0))
				_note(_parts[id], m[r.row * MODEL + 2], feed)
				if gone: _parts[id].character.visible = false
				continue
			if not _parts.has(id):
				var c := library.character(r.key)
				add_child(c)
				c.view.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
				_parts[id] = {"character": c}
			var p: Dictionary = _parts[id]
			p.on = true; p.key = r.key; p.name = r.name; p.clips = r.clips; p.more = Library.Table.BY_CLIPS.get(r.name, 0.0)
			p.now = r.now.translated(now); p.last = r.last.translated(last)
			p.character.visible = not gone
			p.character.flash(flash if hit.has(r.row) else Color(0, 0, 0, 0))
			var kinds: Dictionary = Library.Table.BY_KIND.get(r.name, {})
			for k in kinds:                   # back to the model's own picture first: figures are used again
				for x in kinds[k]: p.character.picture(x, "_a0", kinds.get(m[r.row * MODEL + 3], {}).get(x, ""))
			_note(p, m[r.row * MODEL + 2], feed)
	for b in bodies:                  # parts the better body already has
		var whole: String = Library.Table.INSIDE.get(b.name, "")
		if whole == "" or not hide.has(b.row): continue
		for o in bodies:
			if o.name == whole and hide.has(o.row) and o.now.origin.distance_to(b.now.origin) < 12.0:
				if b.has("id"): _parts[b.id].character.visible = false
	swapped = hide.size()
	if hide.is_empty(): return
	var q: PackedInt32Array = l.d3_batch
	for i in range(0, q.size(), 20):
		if hide.has(q[i + 10]): q[i + 6] = 4      # a kind that HdPieces leaves out
	l.d3_batch = q


# Body row -> true if it is drawn in the fire colours. While the form changes, the game flickers between both, so its
# form alone is not enough: every palette of the DS is remembered with the form it was first seen in.
func _skins_of(l: Dictionary, bodies: Array, power: int) -> Dictionary:
	var out := {}
	var q: PackedInt32Array = l.d3_batch
	var tex: PackedInt64Array = l.get("d3_tex", PackedInt64Array())
	for b in bodies:
		for i in range(0, q.size(), 20):
			if q[i + 10] != b.row or q[i + 5] < 0 or q[i + 5] * 3 + 2 >= tex.size(): continue
			out[b.row] = _palettes.get_or_add("%s|%d" % [b.name, tex[q[i + 5] * 3 + 2]], power == FIRE)
			break
	return out


func _note(p: Dictionary, object: int, feed) -> void:
	p.object = object
	p.home = feed.others.get(object)      # where the newest step has it, null in a game for one


## Corrections (HdFeed.moves and held): the figure is drawn beside its newest place, or stands still while it may be gone.
func show_moment(feed, t0: float) -> void:
	for p in _parts.values():
		var t := t0
		var move: Vector3 = feed.moves.get(p.get("object", 0), Vector3.ZERO)
		if not p.on:
			if p.get("home") == null or not feed.held.has(p.object): continue
			t = 1.0; move = feed.held[p.object] - p.home
			p.character.visible = true
		if p.has("live"):
			p.character.position = move
			p.character.moment(t)
			continue
		var c: Character = p.character
		c.transform = p.last.interpolate_with(p.now, t) * (library.fit(p.key) if p.more == 0.0 else Transform3D(Basis.from_scale(Vector3.ONE * p.more), Vector3.ZERO))
		c.position += move
		if Library.Table.PLACED.has(p.get("name", "")):
			var by: Array = Library.Table.PLACED[p.name]
			c.transform *= Transform3D(Basis(Vector3.UP, deg_to_rad(by[0])), Vector3.ZERO) * Transform3D(Basis.IDENTITY, by[1])
		c.pose("", 0.0); c.blend("", 0.0, 0.0)
		for i in mini(p.clips.size(), 2):
			var k: Array = p.clips[i]             # clip, last frame, frame, frames of the DS animation, share
			var from: float = k[1]
			if absf(k[2] - from) > k[3] * 0.5: from += k[3] if k[2] > from else -k[3]     # over the end of a loop
			var at := library.frame_for(p.key, k[0], fposmod(lerpf(from, k[2], t), k[3]), k[3])
			if i == 0:
				c.pose(k[0], at)
				if Library.Table.FEET.has(p.get("name", "")): c.translate_object_local(Vector3(0, -_lift(c, Library.Table.FEET[p.name]), 0))
				var own = c.model.clip(k[0])
				if own and own.textures.size(): c.values(k[0], at)      # eyes that blink
			else: c.blend(k[0], at, k[4])


# Finds model and clips. "" = covered, else the reason why not.
func _cover(r: Dictionary, power: int) -> String:
	# shell form: the body is the usual one, its blue shell is a model only the DS has and stays with hd_pieces.gd
	if not library.is_ready(r.name):
		library.prepare(r.name)
		return "still reading"
	var better: bool = library._models.get(r.name) != null and library._models[r.name].data.source != "ds"
	if not better and not from_ds: return "no model for " + r.name
	r.key = r.name + ("#fire" if power == FIRE and not better else "")
	r.suited = false
	if better and Library.Table.SUITS.get(r.suit, {}).has(r.name):
		var in_suit := "%s@%d" % [r.name, r.suit]
		if not library.is_ready(in_suit): library.prepare(in_suit)         # the usual body until it is read
		elif library._models.get(in_suit) != null: r.key = in_suit; r.suited = true
	if not library.is_ready(r.key):
		library.prepare(r.key)
		return "still reading"
	if library._models.get(r.key) == null: return "cannot read " + r.name
	r.live = false; r.enemy = false; r.by_clips = false
	var ds = library._ds_model(r.name)
	if better and Library.Table.BY_CLIPS.has(r.name): r.by_clips = true
	elif better and ds:
		var d = library._models[r.key].data
		var body: bool = Library.entry(r.name).get("player", 0) == 1
		r.live = (d.bone("skl_root") >= 0 and d.bone("face_1") >= 0) if body else d.source == "wiiu"
		r.enemy = Library.Table.SAME_BONES.has(r.name)
	if r.live: return ""
	if r.enemy: return "no Wii U model for " + r.name
	if better and power == FIRE and not r.by_clips: return "fire colours of another source"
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
	if r.clips.is_empty() and r.by_clips and WAITS.has(r.name):      # the game has not started a movement yet: never the stiff pose the model was built in
		r.clips.append([WAITS[r.name], 0.0, 0.0, 1.0, 1.0])
	return ""


# A part that follows the DS bones. Its face, colours and cap are those of the DS model it replaces.
func _live(id: String, r: Dictionary, l: Dictionary, m: PackedInt32Array, now: Vector3, last: Vector3, power: int) -> void:
	if not _parts.has(id):
		var e := Library.entry(r.name)
		var body: bool = e.get("player", 0) == 1
		var c := LivePose.new()
		var ds = library._ds_model(r.name)
		var by := 0.0
		if r.enemy: by = Library.Table.SAME_BONES[r.name].get("size", -1.0)
		elif not body:                      # heads and caps were made in the size of their body
			if e.get("solo", 0): by = 1.0 / library.fit(r.key).basis.x.x
			else: by = 0.9834 if r.name.begins_with("s_") or r.name.begins_with("small") else 1.8
		c.setup(library._models[r.key], ds.data, not body and not r.enemy, by, Library.Table.SAME_BONES.get(r.name, {}).get("names", {}))
		add_child(c)
		_parts[id] = {"character": c, "live": true, "look": ""}
		if e.has("bone"):                 # with a cap the hair under it is not shown
			c.hide_part("mat_player_hat", e.get("bare", 0) == 1)
			c.hide_part("mat_player_hair", e.get("bare", 0) != 1)
	var p: Dictionary = _parts[id]
	p.on = true; p.key = r.key
	var c: LivePose = p.character
	c.visible = true
	if r.suited and r.suit == 2: _propeller(c, r, l)
	c.pose(l.d3_bone_f, m[r.row * MODEL + 6] * 24, last, now)
	if r.enemy:
		var by: Array = Library.Table.SAME_BONES[r.name].get("by_param", [])
		if by.is_empty(): return
		var look: Dictionary = by[1].get(_param_of(l, m[r.row * MODEL + 2]) & by[0], {})
		if p.look == str(look): return
		p.look = str(look)
		for one in by[1].values():
			for x in one: c.picture(x, look.get(x, ""))
		return
	var face := 5 if r.name.contains("dead") else 0
	for a in r.anims:
		if a.kind != "M.PT" and a.kind != "M.TP": continue
		for k in face_keys.call(a.file, a.index):
			if k[0] <= a.frame + 0.01: face = FACES.get(k[1], 0)
	var look := "%d|%d|%d" % [face, power, r.suit]
	if p.look == look: return
	p.look = look
	c.picture("mat_player_eye", "player_eye.%d" % face)
	if r.suited: return
	var skin := 0 if power != FIRE else 2 if r.suit == Library.Table.ICE else 1
	c.picture("mat_player_body", "player_body.%d" % skin)
	for x in ["mat_player_face", "mat_player_hair", "mat_player_hat"]: c.picture(x, "player_head.%d" % skin)


# The propeller on the helmet: fast while its wearer goes up or floats with it, else it runs out.
func _propeller(c: LivePose, r: Dictionary, l: Dictionary) -> void:
	var turn := int(l.get("state", PackedInt32Array([0]))[0])
	var steps := clampi(turn - int(c.get_meta("turn", turn - 1)), 0, 4)
	c.set_meta("turn", turn)
	if steps == 0: return
	var flies: bool = absf(r.now.origin.y - r.last.origin.y) > 0.3
	var speed: float = move_toward(c.get_meta("speed", 0.0), 0.9 if flies else 0.0, (0.2 if flies else 0.02) * steps)
	c.set_meta("speed", speed)
	c.spin = Vector2(fposmod(c.spin.y, TAU), fposmod(c.spin.y, TAU) + speed * steps)


# How far the lower foot is above its place when the figure stands.
static func _lift(c: Character, feet: Array) -> float:
	var now := INF; var still := INF
	for n: String in feet:
		var i := c.model.data.bone(n)
		if i < 0: return 0.0
		now = minf(now, c.bone_place(n).origin.y); still = minf(still, c.model.data.bind[i].origin.y)
	return maxf(now - still, 0.0)


# What the level data says about an object of the game.
static func _param_of(l: Dictionary, id: int) -> int:
	var o: PackedInt32Array = l.get("w_object", PackedInt32Array())
	if id != 0:
		for i in range(0, o.size(), Feed.Obj.SIZE):
			if o[i + Feed.Obj.ID] == id: return o[i + Feed.Obj.PARAM]
	return 0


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
