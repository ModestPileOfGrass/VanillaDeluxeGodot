extends Node3D
## Draws what the DS shows as small flat pictures with real 3D models. Called by scripts/core/hd/render/hd_scene.gd:
##   open(rom)              once
##   step(feed)             after every game step; returns {object id: true} for everything drawn here
##   show_moment(feed, t)   every drawn frame, t = 0 the step before .. 1 this one
## 1 unit = 1 DS pixel, y up, z = 0 the plane the game plays on. Nothing here changes the game.
##
## Only models out of the player's own files are used (library.gd: Wii U, Wii, DS). What has none keeps its DS picture.
## Things the DS draws in 3D itself (players, bosses) stay with hd_pieces.gd: same model, same bones, same faces.
## sprite_reader.gd says what a flat picture is and which one; the model shows the moment that picture stands for.

const Library := preload("library.gd")
const Character := preload("character.gd")
const Reader := preload("sprite_reader.gd")
const Players := preload("players.gd")
const Frozen := preload("frozen.gd")
const FeatherWings := preload("feather_wings.gd")
const SmallThings := preload("small_things.gd")

## Items: number of the DS picture -> [model, height in pixels]. Number 3 (lightning) and 4 (shell of the versus game) keep it.
const ITEMS := {0: ["x:mushroom", 16.0], 1: ["x:star", 16.0], 2: ["x:flower", 16.0], 20: ["x:mushroom_mini", 9.0]}
## Deluxe mode: what a flower really is, by ExtraPower (core/deluxe/deluxe.h).
const EXTRAS := {1: ["x:flower_ice", 16.0], 2: ["x:propeller", 17.0], 3: ["x:acorn", 16.0]}
const GOOMBA_WINGS := Vector3(0, 3, -1)
const WING_PLACE := Vector3(0, 9.0, -2.5)
const OWN_WINGS := {"koopa": Vector3(0, 11.0, -5.5), "goomba": Vector3(0, 10.0, -3.0)}   # of feather_wings.gd on the DS models
const FIRST := ["kuribo_model", "nokonoko", "shell_green_b", "noko_shell_red", "x:koopa_red", "x:koopa_fly"]
const PLAYERS := ["small_model", "small_head_cap", "mario_model", "mario_head_cap", "s_luigi_model", "s_luigi_head_c", "luigi_model", "luigi_head_cap"]
const TURN_STEPS := 7.0          # a figure turns around in this many steps, the DS picture in one

var library := Library.new()
var players := Players.new()
var frozen := Frozen.new()
var small := SmallThings.new()    # what no file has a model of
var _extras := {}                 # object id of an item -> ExtraPower
var _rom
var _clip_ids := {}
var _flat := {}                   # object id -> row state
var _pool := {}                   # figure -> [Character, ...] not in use
var _reader := Reader.new()
var _next := -1                   # own numbers for sprites whose object is not known
## Sprites (row numbers of w_sprite) that are drawn here, for HdSprites when the object numbers are not there yet.
var hidden_sprites := {}
var _asked := 0
var _shown := 0                    # pieces so far, each looks a little different
var _first := FIRST.duplicate()
var _step := 0                    # turn of the game
var _gone := 1                    # turns since the last call, 0 = the same one again


func open(rom: PackedByteArray) -> void:
	add_child(small)
	var r = load("res://scripts/port/nds_rom.gd").new()
	if r.open(rom) == "":
		library.ds_file = r.get_file
		_rom = r
		players.library = library
		players.clip_id = _clip_id
		players.face_keys = _face_keys
		add_child(players)
		add_child(frozen)
		if library.available("wiiu") or library.available("wii"): _first = PLAYERS + FIRST + ["x:wing", "x:mushroom", "x:mushroom_1up", "x:mushroom_mini", "x:flower", "x:star", "x:coin", "x:piece", "coin", "blie_coin"] + Library.Table.SAME_BONES.keys() + Library.Table.BY_CLIPS.keys()
		_reader.open(r.get_file, Library.Packs.unpack)


func _process(_dt: float) -> void:        # one model after the other, the important ones first
	if _asked < _first.size() and (_asked == 0 or library.is_ready(_first[_asked - 1])):
		library.prepare(_first[_asked])
		_asked += 1


## New pictures of the lists: called with every step, also while something else is shown.
func receive(l: Dictionary) -> void:
	small.receive(l)
	var keys: PackedInt64Array = l.get("w_sprite_key", PackedInt64Array())
	if _rom and not keys.is_empty(): _reader.learn(l.w_sprite, keys, l.get("w_sprite_pixels", PackedByteArray()))


func step(feed) -> Dictionary:
	# The same step can come again with corrected content (run-ahead), and steps can be left out: count by the game's turn.
	var state: PackedInt32Array = feed.lists.get("state", PackedInt32Array())
	var turn := state[0] if state.size() else _step + 1
	_gone = clampi(turn - _step, 0, 8)
	if turn < _step: _gone = 1                # back to an earlier moment
	_step = turn
	var done := {}
	_extras = Frozen.rows(feed.lists, Frozen.ITEM)
	frozen.step(feed)
	if _rom and feed.lists.get("deluxe", PackedInt32Array()).size():
		for e in EXTRAS.values(): library.prepare(e[0])          # before the first one comes out of a block
	if _rom: players.step(feed)
	_pictures(feed, done)
	return done


# Face changes of the DS game: [[frame, number of the face picture], ...] from its texture animation file (BTP0).
func _face_keys(file: int, index: int) -> Array:
	var id := -1 - (file << 16 | index)
	if _clip_ids.has(id): return _clip_ids[id]
	var out := []
	_clip_ids[id] = out
	var path: String = _rom.path_of(file + _rom.data.decode_u32(0x54) / 32) if file >= 0 else ""
	if path == "": return out
	var d: PackedByteArray = Library.Packs.unpack(_rom.get_file(path))
	if d.slice(0, 4).get_string_from_ascii() != "BTP0": return out
	var j := d.decode_u32(16)
	var list: Array = NitroModel.namelist(d, j + 8)
	if index < 0 or index >= list.size(): return out
	var o: int = j + d.decode_u32(list[index][1])
	var names := o + d.decode_u16(o + 8)
	for m in NitroModel.namelist(d, o + 12):
		var at: int = o + d.decode_u16(m[1] + 6)
		for i in d.decode_u16(m[1]):
			var n := d.slice(names + 16 * d[at + 4 * i + 2], names + 16 * d[at + 4 * i + 2] + 16).get_string_from_ascii()
			out.append([d.decode_u16(at + 4 * i), int(n.get_slice(".", 1))])
	return out


# Path and clip name of an animation of the DS game, by its file number and its place in the file.
func _clip_id(file: int, index: int) -> Array:
	var id := file << 16 | index
	if not _clip_ids.has(id):
		var path: String = _rom.path_of(file + _rom.data.decode_u32(0x54) / 32) if file >= 0 else ""
		var a = load("res://scripts/port/nitro_anim.gd").new()
		_clip_ids[id] = []
		if path != "" and a.parse(Library.Packs.unpack(_rom.get_file(path))) and index >= 0 and index < a.anims.size():
			_clip_ids[id] = [path, a.anims.keys()[index]]
	return _clip_ids[id]


var _walters: Array[Sprite3D] = []
func _show_walters(t: float) -> void:
	var n := 0
	for r in _flat.values():
		if not r.seen or not r.get("walter", false): continue
		if n == _walters.size():
			var s := Sprite3D.new()
			s.texture = UiEgg.picture(true); s.pixel_size = 22.0 / s.texture.get_height()
			s.billboard = BaseMaterial3D.BILLBOARD_FIXED_Y; s.shaded = false; s.alpha_cut = SpriteBase3D.ALPHA_CUT_DISCARD
			s.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
			s.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			add_child(s); _walters.append(s)
		_walters[n].visible = true
		_walters[n].position = r.last_place.lerp(r.place, t) + Vector3(0, 8.5, 0)
		n += 1
	for i in range(n, _walters.size()): _walters[i].visible = false


func show_moment(feed, t: float) -> void:
	_show_walters(t)
	for id in _flat:
		_place(_flat[id], t)
		if not feed.moves.is_empty() and _flat[id].character != null and _flat[id].seen:   # beside its newest place
			var at: Vector3 = _flat[id].place
			_flat[id].character.position += feed.move_of(id >> 12 if id > 0 else 0, Rect2(at.x - 8.0, at.y - 4.0, 16.0, 24.0))
	players.show_moment(feed, t)
	frozen.show_moment(t)
	small.show_moment(feed, t)


# ---------------------------------------------------------------- flat pictures of the DS

func _pictures(feed, done: Dictionary) -> void:
	hidden_sprites.clear()
	var s: PackedInt32Array = feed.lists.get("w_sprite", PackedInt32Array())
	var keys: PackedInt64Array = feed.lists.get("w_sprite_key", PackedInt64Array())
	for r in _flat.values(): r.seen = false
	var extra := []
	for i in keys.size():
		var k := i * 24
		var flags := s[k + 4]
		if flags & 1 or flags & 128: continue            # counters, masks
		var w := small.boo(keys[i]) if s[k + 2] == 0x29 and _has_boo() else _reader.what(keys[i])
		if w.is_empty(): continue
		if w[1] < 0: extra.append([i, k]); continue
		var half := Vector2(s[k + 11], s[k + 12]) * 0.5
		var now := Vector2(s[k + 5], s[k + 6]) / 4096.0 + half
		var last := Vector2(s[k + 7], s[k + 8]) / 4096.0 + half
		if not feed.has_level_lists: now += feed.camera; last += feed.last_camera
		var grow := 1.0; var roll := 0.0; var right := flags & 16 != 0
		if flags & 8:                                    # turned or scaled: the matrix goes from the screen to the picture
			var x := Vector2(s[k + 17], s[k + 19]) / 256.0; var y := Vector2(s[k + 18], s[k + 20]) / 256.0
			var det := x.x * y.y - x.y * y.x
			grow = 1.0 / maxf(sqrt(absf(det)), 0.05)
			right = det < 0.0
			roll = atan2(x.y, absf(x.x) if absf(x.x) > 0.001 else 0.001) if not right else atan2(x.y, -x.x)
		# from the middle of the picture to the object's place (feet), y up
		var foot := Vector2(-w[2] if not right else w[2], w[3]).rotated(-roll) * grow
		now = Vector2(now.x, -now.y) + foot; last = Vector2(last.x, -last.y) + foot
		var r := _row(s[k + 1], w[0], now, last)
		r.seen = true
		r.extra = _extras.get(s[k + 1], 0)
		r.name = w[0]; r.number = w[1]; r.color = w[4]; r.shade = w[7]
		r.grow = grow; r.right = right
		r.last_roll = r.get("roll", roll); r.roll = roll
		var z := -18.0 if s[k + 13] >= 2 else 1.0          # behind the ground on the DS: inside the block it comes out of
		r.last_place = Vector3(last.x, last.y, z); r.place = Vector3(now.x, now.y, z)
		r.walter = UiEgg.walters and w[0] == "item" and w[1] == 0 and w[7] != "green"      # the secret: no mushroom
		if r.walter:
			_drop(r)
			hidden_sprites[i] = true
		elif _pose(r):
			hidden_sprites[i] = true
			if s[k + 1] != 0 and r.name != "coin": done[s[k + 1]] = true   # a coin can come with a bubble around it
		else: _drop(r)                                   # the DS picture is shown, so nothing else at the same place
	for e in extra:                                       # loose parts belong to the figure they touch
		var p := Vector2(s[e[1] + 5], -s[e[1] + 6]) / 4096.0
		if not feed.has_level_lists: p += Vector2(feed.camera.x, -feed.camera.y)
		for r in _flat.values():
			if r.seen and r.character != null and Vector2(r.place.x, r.place.y).distance_to(p) < 48.0:
				var part: int = _reader.what(keys[e[0]])[1]
				if r.name == "goomba" and part <= -27:           # wings of the flying one: the DS ones stay if there are no better
					r.flown = _step; r.flap = (-27 - part) / 8.0
				hidden_sprites[e[0]] = true
				if r.wings and r.name == "koopa": r.flap = clampf((-30 - _reader.what(keys[e[0]])[1]) / 8.0, 0.0, 0.875)      # wings up or down, for the next step
	for i in hidden_sprites: s[i * 24 + 4] |= 128            # HdSprites leaves masks out
	small.step(feed, s, keys, _reader, _extras)
	if not keys.is_empty(): feed.lists.w_sprite = s
	for id in _flat.keys():
		if not _flat[id].seen:
			_drop(_flat[id])
			_flat.erase(id)


## The DS file has only a Boo that hides its face, so without the newer files small_things.gd draws both.
var _boo_here := -1
func _has_boo() -> bool:
	if _boo_here < 0: _boo_here = 0 if library.find("balloon_teresa").is_empty() else 1
	return _boo_here == 1


# The same thing as in the step before: by the game's own number, or the nearest one of its kind.
func _row(object: int, n: String, now: Vector2, last: Vector2) -> Dictionary:
	var id := object * 4096
	if object != 0:                                       # one object can have several pictures (coin trails)
		while _flat.has(id) and _flat[id].seen: id += 1
	else:
		var near := 20.0; id = 0
		for k in _flat:
			var r: Dictionary = _flat[k]
			if r.seen or r.name != n: continue
			var d := minf(Vector2(r.place.x, r.place.y).distance_to(last), Vector2(r.place.x, r.place.y).distance_to(now))
			if d < near: near = d; id = k
		if id == 0: id = _next; _next -= 1
	if not _flat.has(id): _flat[id] = {"yaw": NAN, "clip_last": "", "frame_last": 0.0, "spin_last": 0.0, "character": null, "figure": "", "clip": "", "place": Vector3(now.x, now.y, 5.0), "seen": false, "name": n}
	return _flat[id]


## Feet of everything drawn here that can stand on the ground, for the ground shadows of HdScene:
## [now, last], a Vector4 each (x, y up, half width, 1). Coins and things inside blocks are left out.
func shadow_spots() -> Array:
	var now := PackedVector4Array(); var last := PackedVector4Array()
	for r in _flat.values():
		if not r.seen or r.character == null or r.name == "coin": continue
		if r.name == "item" and r.grow < 0.9: continue
		var half: float = {"goomba": 8.0, "koopa": 7.5}.get(r.name, 7.0) * r.grow
		var y: float = r.get("up", 0.0)
		now.append(Vector4(r.place.x, r.place.y + y, half, 1.0)); last.append(Vector4(r.last_place.x, r.last_place.y + y, half, 1.0))
	var more := small.shadow_spots()
	now.append_array(more[0]); last.append_array(more[1])
	return [now, last]


# Chooses figure and movement for a picture. False while the figure is not ready.
func _pose(r: Dictionary) -> bool:
	var figure := ""; var tall := 16.0; var n: int = r.number
	if _gone > 0:                                        # values of the step before; stay when the same step comes again
		r.clip_last = r.clip; r.frame_last = r.get("frame", 0.0); r.spin_last = r.get("spin", 0.0)
	r.clip = ""; r.frame = 0.0
	r.phase = 0.0                                        # how far through one pair of steps
	r.squash = Vector3.ONE
	r.wings = false
	r.last_turn = r.get("turn", 0.0); r.turn = 0.0
	r.faces = true                                       # looks left or right; else it shows its front
	r.up = 0.0
	match r.name:
		"goomba":
			figure = "kuribo_model"; tall = 19.0
			r.wings = _step - int(r.get("flown", -99)) <= 4
			r.clip = "walk"
			r.phase = (n % 8) / 8.0 if n < 8 or n >= 26 else 0.0
			if n == 8: r.squash = Vector3(1.2, 0.5, 1.1)
			elif n == 9: r.squash = Vector3(1.4, 0.3, 1.2)
			elif n == 13: r.squash = Vector3(1.05, 0.86, 1.05); r.faces = false
			elif n == 11: r.faces = false
		"koopa":
			if n >= 16 and n <= 19 or n >= 23 and n <= 28:
				figure = "noko_shell_red" if r.shade == "red" else "shell_green_b"; tall = 15.0
				r.faces = false
				if n >= 23: r.turn = 0.16 if n % 2 else -0.16          # wants to get up: it rocks
				r.spin = r.spin_last + (0.52 * _gone if absf(r.place.x - r.last_place.x) > 1.0 else 0.0)
			else:
				r.wings = n in [29, 37, 38]          # the head of the flying one; its body with the wings comes as extra parts 29 to 36. 37, 38: it turns
				figure = "x:koopa_red" if r.shade == "red" else "x:koopa_fly" if r.wings else "nokonoko"; tall = 30.0
				r.clip = "fly" if r.wings else "walk"
				r.phase = n / 16.0 if n < 16 else r.get("flap", 0.0) if r.wings else 0.0
				if n in [21, 38, 41]: r.faces = false
		"boo":
			figure = "balloon_teresa"; tall = 21.0
			r.up = -tall * 0.5
			r.phase = fposmod(_step / 60.0, 1.0)
			r.clip = "hide" if n else "wait"
		"coin":
			figure = "x:coin"; tall = 15.0
			r.faces = false; r.up = -7.5
			r.spin = r.spin_last + TAU / 64.0 * _gone    # half around while the DS shows its 4 pictures of 8 steps
		"piece":
			var c: Color = r.color                           # only bricks: other blocks have pieces in their own colours
			if c.r < c.g * 1.25 or c.g < c.b * 1.1: return false
			figure = "x:piece"; tall = 16.0
			r.faces = false
			r.turn = -TAU * n / 32.0                         # the DS has 8 pictures of a turning piece
			r.up = 0.0
		"item":
			var e: Array = EXTRAS[r.extra] if n == 2 and EXTRAS.has(r.extra) else ITEMS.get(n, [])
			if e.is_empty(): return false
			figure = e[0]; tall = e[1]
			if figure == "x:mushroom" and r.shade == "green": figure = "x:mushroom_1up"
			r.faces = false; r.up = -tall * 0.5
		_: return false
	if not library.is_ready(figure):
		library.prepare(figure)
		return false
	if library._models[figure] == null: return false      # nobody has it in 3D: the DS picture stays
	if r.figure != figure:
		_drop(r)
		r.figure = figure
		r.character = _take(figure)
		if r.character == null: return false
		r.size = tall / maxf(Library._tall(r.character.model.data), 1.0)
		if figure in ["nokonoko", "x:koopa_red", "x:koopa_fly"] and r.character.model.data.source == "ds": r.size = 1.12      # its rest pose is far taller than it walks
	if r.character == null: return false
	if r.get("dressed", "") != figure:
		r.dressed = figure
		var look: Dictionary = Library.entry(figure).get("picture", {})
		if r.character.model.data.source == "wiiu":
			for m in look: r.character.picture(m, "_a0", look[m])
		if figure == "x:piece": r.character.picture("broken", "_a0", "piece.%d" % (_shown % 3)); _shown += 1
	_wings(r, r.get("wings", false))
	if r.clip != "":
		var m = r.character.model
		var e: Dictionary = Library.entry(figure)
		if r.name == "boo":
			r.play = "shay_teresaB_wait" if r.clip == "hide" and m.clip("shay_teresaB_wait") else "wait"
			r.cycle = float(maxi(m.clip(r.play).frames, 1))
		else:
			r.play = Library.Table.match_clip(r.clip, e, Array(m.clip_names()))
			r.cycle = _cycle(figure, m, r.play)
		r.frame = r.phase * r.cycle
		if m.clip(r.play).textures.size(): r.character.values(r.play, _step % maxi(m.clip(r.play).frames, 1))
	return true


# Wings sit on the back of the body and beat with those of the DS, once in 23 frames in their own file, in 8 pictures on the DS.
func _wings(r: Dictionary, on: bool) -> void:
	var c: Character = r.character
	var had = c.get_meta("wings") if c.has_meta("wings") else null
	if on and had == null:
		if c.model.data.source == "wiiu":
			had = library.character("x:wing")
			if had == null: return
			had.view.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			had.position = WING_PLACE if r.name == "koopa" else GOOMBA_WINGS
		else:
			had = FeatherWings.new()
			had.position = OWN_WINGS.get(r.name, Vector3(0, 10, -3))
		c.add_child(had)
		c.set_meta("wings", had)
	if had: had.visible = on; had.pose("wing_kuri" if r.name == "goomba" else "wing_pata", r.get("flap", 0.0) * 23.0)


# Frames of one pair of steps: a clip can hold several, so that the face can blink now and then.
var _cycles := {}
func _cycle(figure: String, m, n: String) -> float:
	var id := figure + "|" + n
	if _cycles.has(id): return _cycles[id]
	var c = m.clip(n)
	var out := float(maxi(c.frames, 1))
	var leg := -1
	for i in m.data.bone_name.size():
		if leg < 0 and m.data.bone_name[i].to_lower().begins_with("leg"): leg = i
	if leg >= 0:
		m.prepare(n)
		for k in range(12, 1, -1):
			if c.frames % k: continue
			var p := float(c.frames) / k
			var off := 0.0; var far := 0.0
			for f in range(0, int(p), 3):
				var a: Vector3 = m.bone_place(n, f, leg) * Vector3(1, 1, 1)
				off = maxf(off, a.distance_to(m.bone_place(n, f + p, leg) * Vector3(1, 1, 1)))
				far = maxf(far, a.distance_to(m.bone_place(n, 0, leg) * Vector3(1, 1, 1)))
			if far > 0.1 and off < far * 0.12:
				out = p
				break
	_cycles[id] = out
	return out


func _place(r: Dictionary, t: float) -> void:
	var c: Character = r.character
	if c == null or not r.seen: return
	var p: Vector3 = r.last_place.lerp(r.place, t)
	var want := (52.0 if r.right else -52.0) if r.faces else 0.0
	if is_nan(r.yaw): r.yaw = want
	r.yaw = move_toward(r.yaw, want, 110.0 / TURN_STEPS * get_process_delta_time() * 60.0)
	var yaw: float = deg_to_rad(r.yaw)
	if not r.faces: yaw = lerpf(r.spin_last, r.get("spin", 0.0), t) if r.has("spin") else 0.0
	var b := Basis(Vector3.BACK, lerp_angle(r.last_roll, r.roll, t) + lerp_angle(r.last_turn, r.turn, t)) * Basis(Vector3.UP, yaw) * Basis.from_scale(r.squash * r.size * r.grow)
	c.transform = Transform3D(b, p + b.orthonormalized().y * r.up * r.grow)
	if r.clip != "":
		var f: float = r.frame
		if r.clip_last == r.clip and r.frame_last != r.frame:         # smooth between two DS pictures, also across the end of the loop
			var d: float = fposmod(r.frame - r.frame_last + r.cycle * 0.5, r.cycle) - r.cycle * 0.5
			f = r.frame_last + d * t
		c.pose(r.play, f)


func _take(figure: String) -> Character:
	var free: Array = _pool.get(figure, [])
	var c: Character = free.pop_back() if not free.is_empty() else library.character(figure)
	if c == null: return null
	if c.get_parent() == null: add_child(c)
	c.view.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	c.visible = true
	return c


func _drop(r: Dictionary) -> void:
	if r.character == null: return
	r.character.visible = false
	_pool.get_or_add(r.figure, []).append(r.character)
	r.character = null
	r.figure = ""
	r.dressed = ""
