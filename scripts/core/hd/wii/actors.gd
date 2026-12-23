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

const FIRST := ["kuribo_model", "nokonoko", "shell_green_b", "noko_shell_red"]
const TURN_STEPS := 7.0          # a figure turns around in this many steps, the DS picture in one

var library := Library.new()
var players := Players.new()
var _rom
var _clip_ids := {}
var _flat := {}                   # object id -> row state
var _pool := {}                   # figure -> [Character, ...] not in use
var _reader := Reader.new()
var _next := -1                   # own numbers for sprites whose object is not known
## Sprites (row numbers of w_sprite) that are drawn here, for HdSprites when the object numbers are not there yet.
var hidden_sprites := {}
var _asked := 0
var _step := 0


func open(rom: PackedByteArray) -> void:
	var r = load("res://scripts/port/nds_rom.gd").new()
	if r.open(rom) == "":
		library.ds_file = r.get_file
		_rom = r
		players.library = library
		players.clip_id = _clip_id
		add_child(players)
		_reader.open(r.get_file, Library.Packs.unpack)


func _process(_dt: float) -> void:        # one figure after the other, the important ones first
	if _asked < FIRST.size() and (_asked == 0 or library.is_ready(FIRST[_asked - 1])):
		library.prepare(FIRST[_asked])
		_asked += 1


func step(feed) -> Dictionary:
	_step += 1
	var done := {}
	if _rom: players.step(feed)
	_pictures(feed, done)
	return done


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


func show_moment(_feed, t: float) -> void:
	for s in _flat.values(): _place(s, t)
	players.show_moment(t)


# ---------------------------------------------------------------- flat pictures of the DS

func _pictures(feed, done: Dictionary) -> void:
	hidden_sprites.clear()
	var s: PackedInt32Array = feed.lists.get("w_sprite", PackedInt32Array())
	var keys: PackedInt64Array = feed.lists.get("w_sprite_key", PackedInt64Array())
	if not keys.is_empty(): _reader.learn(s, keys, feed.lists.get("w_sprite_pixels", PackedByteArray()))
	for r in _flat.values(): r.seen = false
	var extra := []
	for i in keys.size():
		var k := i * 24
		var flags := s[k + 4]
		if flags & 1 or flags & 128: continue            # counters, masks
		var w := _reader.what(keys[i])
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
		r.name = w[0]; r.number = w[1]; r.color = w[4]; r.shade = w[7]
		r.grow = grow; r.right = right
		r.last_roll = r.get("roll", roll); r.roll = roll
		r.last_place = Vector3(last.x, last.y, 1.0); r.place = Vector3(now.x, now.y, 1.0)
		r.spin_last = r.get("spin", 0.0)
		if _pose(r):
			hidden_sprites[i] = true
			if s[k + 1] != 0: done[s[k + 1]] = true
	for e in extra:                                       # loose parts belong to the figure they touch
		var p := Vector2(s[e[1] + 5], -s[e[1] + 6]) / 4096.0
		if not feed.has_level_lists: p += Vector2(feed.camera.x, -feed.camera.y)
		for r in _flat.values():
			if r.seen and r.character != null and Vector2(r.place.x, r.place.y).distance_to(p) < 48.0: hidden_sprites[e[0]] = true
	for i in hidden_sprites: s[i * 24 + 4] |= 128            # HdSprites leaves masks out
	if not hidden_sprites.is_empty(): feed.lists.w_sprite = s
	for id in _flat.keys():
		if not _flat[id].seen:
			_drop(_flat[id])
			_flat.erase(id)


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
	if not _flat.has(id): _flat[id] = {"yaw": NAN, "character": null, "figure": "", "clip": "", "place": Vector3(now.x, now.y, 5.0), "seen": false, "name": n}
	return _flat[id]


# Chooses figure and movement for a picture. False while the figure is not ready.
func _pose(r: Dictionary) -> bool:
	var figure := ""; var tall := 16.0; var n: int = r.number
	r.clip_last = r.clip; r.frame_last = r.get("frame", 0.0)
	r.clip = ""; r.frame = 0.0
	r.squash = Vector3.ONE
	r.faces = true                                       # looks left or right; else it shows its front
	r.up = 0.0
	match r.name:
		"goomba":
			figure = "kuribo_model"; tall = 19.0
			r.clip = "walk"
			r.frame = (n % 8) * 30.0 / 8.0 if n < 8 or n >= 26 else 0.0
			if n == 8: r.squash = Vector3(1.2, 0.5, 1.1)
			elif n == 9: r.squash = Vector3(1.4, 0.3, 1.2)
			elif n == 13: r.squash = Vector3(1.05, 0.86, 1.05); r.faces = false
			elif n == 11: r.faces = false
		"koopa":
			if n >= 16 and n <= 19:
				figure = "noko_shell_red" if r.shade == "red" else "shell_green_b"; tall = 15.0
				r.faces = false
				r.spin = r.get("spin", 0.0) + (0.52 if absf(r.place.x - r.last_place.x) > 1.0 else 0.0)
			elif n < 16 and r.shade == "green":      # the ROM's model is the green one; others keep their picture
				figure = "nokonoko"; tall = 30.0
				r.clip = "walk"
				r.frame = n * 30.0 / 16.0
			else: return false
		_: return false
	if not library.is_ready(figure):
		library.prepare(figure)
		return false
	if r.figure != figure:
		_drop(r)
		r.figure = figure
		r.character = _take(figure)
		if r.character == null: return false
		r.size = tall / maxf(Library._tall(r.character.model.data), 1.0)
		if r.clip != "": r.character.model.prepare(r.clip)
	return r.character != null


func _place(r: Dictionary, t: float) -> void:
	var c: Character = r.character
	if c == null or not r.seen: return
	var p: Vector3 = r.last_place.lerp(r.place, t)
	var want := (52.0 if r.right else -52.0) if r.faces else 0.0
	if is_nan(r.yaw): r.yaw = want
	r.yaw = move_toward(r.yaw, want, 110.0 / TURN_STEPS * get_process_delta_time() * 60.0)
	var yaw: float = deg_to_rad(r.yaw)
	if not r.faces: yaw = lerpf(r.spin_last, r.get("spin", 0.0), t) if r.has("spin") else 0.0
	var b := Basis(Vector3.BACK, lerp_angle(r.last_roll, r.roll, t)) * Basis(Vector3.UP, yaw) * Basis.from_scale(r.squash * r.size * r.grow)
	c.transform = Transform3D(b, p + b.orthonormalized().y * r.up * r.grow)
	if r.clip != "":
		var f: float = r.frame
		var cl = c.model.clip(r.clip)
		if r.clip_last == r.clip and cl:         # smooth between two DS pictures, also across the end of the loop
			var d: float = fposmod(r.frame - r.frame_last + cl.frames * 0.5, cl.frames) - cl.frames * 0.5
			f = r.frame_last + d * t
		c.pose(r.clip, f)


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
