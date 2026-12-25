class_name HdFeed
extends RefCounted
## What the game does right now, for the Deluxe scene. Filled once per game step from NsmbCore.get_lists().
## Column numbers follow core/ext/host/host_lists.cpp.
##
## Space of the Deluxe scene: 1 unit = 1 DS pixel. x = level x, y = -level y, z = 0 is the plane the game plays on,
## z grows towards the camera. Everything has a value for this step and one for the step before (last_...). A moment t
## (0..1) between two steps is last + (now - last) * t.

const EMPTY := 1                # tile number of an empty cell, like 0
const LEVEL := 3                # scene number of a running level
const PLAY_Z := 256.0           # the game's own z of the player. Its camera stands at 1024
const EYE_Z := 1024.0
const RAISE := 0.6              # the DS rounds the corners of its 3D models up to whole lines: measured over recorded runs
const NEAR_SPRITE := 8.0        # GUESS: a picture without a number belongs to an object this close to it
const JUMP := 64.0              # a camera that moves farther than this in one step has jumped

enum Flag { LEVEL = 1, WIDEN = 2, CUT = 4, PLAIN = 8, FROZEN = 16, WRAP = 32, EXACT = 64 }
enum Obj { ID, KIND, ORDER, PARAM, FLAGS, X, Y, Z, LAST_X, LAST_Y, LAST_Z, VX, VY, ROT_X, ROT_Y, ROT_Z, LAST_ROT_X, LAST_ROT_Y, LAST_ROT_Z,
	SCALE_X, SCALE_Y, SCALE_Z, FACING, SLOT, POWER, BEHAVIOUR, STEP, ACTION, HALF_W, HALF_H, MODEL, ANIMATION, FRAME, FIRST_SPRITE, SPRITES, SPARE, SIZE }
enum ObjFlag { VISIBLE = 1, NEW = 2, JUMP = 4, PLAYER = 8, REACTIVE = 16, DEFEATED = 32, MODEL = 64, SPRITE = 128 }
enum Batch { PLACE, LOOK, INDEX, VERTICES, INDICES, TEXTURE, KIND, MODE, WRAP_S, WRAP_T, MODEL, CAMERA, OBJECT, OBJECT_KIND, ID, DEPTH_WRITE,
	DEPTH_EQUAL, FLAGS, ORDER, LIT, SIZE }
## Columns of the "state" list (core/platform/sys_state.cpp), used while the level lists are not there.
enum State { SCENE = 1, COURSE_FRAMES = 2, ZOOM = 12, LEFT = 13, TOP = 14, AREA = 17, X = 18, Y = 19 }

var lists := {}
var step := 0
var scene := 0
var ring := 0                  # the level is a ring sideways: its width in tiles, 0 = it has ends
var area_name := ""             # file name of the running area, for example "A01_1", "" = no level
var camera := Vector2.ZERO      # level position of the DS picture's upper left corner, y down
var last_camera := Vector2.ZERO
var zoom := 1.0
var last_zoom := 1.0
var room := Vector2(1e6, 1e6)   # DS pixels that may be shown left and right of the DS picture
var last_room := Vector2(1e6, 1e6)
var cut := true                 # another place than one step ago
var has_level_lists := false
var geometry_is_new := false
var objects := PackedInt32Array()
var changes := {}               # cells whose tile changed with this step: {cell: number now}, set by HdScene
var time := 0.0                 # seconds the level has been running. Stands still while the game holds the action
var last_time := 0.0
var switches := 0               # which switches count now, see level_tiles in core/platform/sys_tiles.cpp
var _area := -1
var _known := {}
var _tiles := PackedInt32Array()
var _next_camera := Vector2.ZERO
var _pieces_in_level := false


func update(core: RefCounted) -> void:
	lists = core.get_lists()
	step += 1
	var state: PackedInt32Array = lists.get("state", PackedInt32Array())
	var info: PackedInt32Array = lists.get("w_info", PackedInt32Array())
	var was := area_name
	var before := camera
	var zoom_before := zoom
	has_level_lists = info.size() >= 17 and info[1] & Flag.LEVEL != 0
	if has_level_lists:
		var c: PackedFloat64Array = lists.w_camera
		scene = info[2]
		area_name = _name(info[3], info[4], info[5])
		ring = roundi((c[7] - c[6]) / 16.0) if info[1] & Flag.WRAP else 0
		camera = Vector2(c[0], c[1])
		last_camera = Vector2(c[2], c[3])
		zoom = c[4]
		last_zoom = c[5]
		room = Vector2(c[10], c[11])
		last_room = Vector2(c[14], c[15]) if c.size() > 15 else room
		cut = info[1] & Flag.CUT != 0
		objects = lists.get("w_object", PackedInt32Array())
	elif state.size() > State.Y:
		scene = state[State.SCENE]
		if scene != LEVEL:
			area_name = ""
		elif info.size() < 17 and (area_name == "" or state[State.AREA] != _area):   # with the level lists: wait for them, the numbers here can still be old
			var s: Dictionary = core.get_state()   # slow, only when the place changes
			area_name = _name(int(s.get("world", 0)), int(s.get("level", 0)), state[State.AREA])
		_area = state[State.AREA]
		# The picture shows the step before: the DS needs one more frame until its 3D picture is on the screen.
		camera = _next_camera
		_next_camera = Vector2(state[State.LEFT], state[State.TOP]) / 4096.0
		zoom = maxf(state[State.ZOOM] / 4096.0, 0.1)
		room = Vector2(maxf(camera.x, 0.0), 1e6)
		last_room = room
		if area_name != was:
			camera = _next_camera
		cut = area_name != was or camera.distance_to(before) > JUMP
		last_camera = camera if cut else before
		last_zoom = zoom if cut else zoom_before
		objects = PackedInt32Array()
	last_time = time
	if state.size() > State.COURSE_FRAMES:
		time = state[State.COURSE_FRAMES] / 60.0
		if time < last_time or time > last_time + 0.1:
			last_time = time
	var d3: PackedInt32Array = lists.get("d3_info", PackedInt32Array())
	geometry_is_new = d3.size() > 1 and d3[1] != 0
	_pieces_in_level = d3.size() > 6 and d3[6] != 0
	_find_inside()


## Things that stand behind the level: Mario in a pipe, a plant that comes out of one. The DS then draws the tiles in front of them once
## more as 3D squares. Here they really go into the pipe: id -> true, see INTO.
const LEVEL_MAP := 0x12f        # class of the object that draws those squares
const INTO := Vector3(0, 0, -15)
var inside := {}

func _find_inside() -> void:
	inside.clear()
	if objects.is_empty() or not lists.has("d3_batch_f"):
		return
	var b: PackedInt32Array = lists.d3_batch
	var f: PackedFloat32Array = lists.d3_batch_f
	var squares: Array[Rect2] = []
	var boxes := {}
	for i in b.size() / Batch.SIZE:
		var o := i * Batch.SIZE
		var box := Rect2(f[i * 8 + 1], f[i * 8 + 2], f[i * 8 + 3] - f[i * 8 + 1], f[i * 8 + 4] - f[i * 8 + 2])
		if b[o + Batch.OBJECT_KIND] == LEVEL_MAP:
			squares.append(box.grow(-2.0))
		elif b[o + Batch.OBJECT] != 0 and b[o + Batch.VERTICES] > 0:
			var id := b[o + Batch.OBJECT]
			boxes[id] = boxes[id].merge(box) if boxes.has(id) else box
	if squares.is_empty():
		return
	for row in object_count():
		var id := object(row, Obj.ID)
		if object(row, Obj.Z) < 0 and boxes.has(id):
			for s in squares:
				if s.intersects(boxes[id]):
					inside[id] = true
					break


func in_level() -> bool:
	return area_name != ""


static func _name(world: int, level: int, area: int) -> String:
	return "%s%02d_%d" % [char(65 + world), level, area + 1]


# ---------------------------------------------------------------- tiles
## The cells around the view (more than the picture shows on both sides) that differ from `known` (cell -> tile number):
## {cell: number now}. It compares what is there, it does not add up the game's list of changes: with run-ahead a step can
## come again with other content, and steps can be skipped. So a block that was only hit in a wrong preview comes back.
## behaviour: tile number -> the game's tile value. The game mixes several pictures of the same soil: that is no change.
func tiles_unlike(known: Dictionary, behaviour := {}) -> Dictionary:
	var out := {}
	var tile: PackedInt32Array = lists.get("level_tiles", PackedInt32Array())
	if tile.size() < 4 or is_same(known, _known) and tile == _tiles:
		return out
	_known = known   # the caller puts the answer into it
	_tiles = tile
	var at := 4
	var end := 4 + tile[2] * tile[3]
	switches = tile[end] if tile.size() > end else 0
	for y in range(tile[1], tile[1] + tile[3]):
		for x in range(tile[0], tile[0] + tile[2]):
			var now := tile[at] if tile[at] != EMPTY else 0
			if switches and now: now = _switched(now, switches, behaviour)
			at += 1
			var cell := Vector2i(x, y)
			var was: int = known.get(cell, 0)
			if now != was and (now == 0 or was == 0 or behaviour.get(now, 0) == 0 or behaviour[now] != behaviour.get(was, 0)):
				out[cell] = now
	return out


## A switch counts: the game leaves the numbers of the tiles and gives them another meaning (ComputeRemappedTileFlags in the core).
const COIN := 34
const BRICK := 80
const BLUE_COIN := 2002         # those that are only there while the P switch counts, see base.json
const RED_BLOCK := 2001         # the solid red block of the ! switch has no number of its own, see base.json

static func _switched(tile: int, switches: int, behaviour: Dictionary) -> int:
	if switches & 6 and (tile == 29 or tile == 30): return RED_BLOCK
	if switches & 2 and (tile == 39 or tile == 40): return COIN
	if switches & 1:
		if tile == 36 or tile == 37: return BLUE_COIN
		if tile == BRICK: return COIN
		if tile < 256 and behaviour.get(tile, 0) == 0x20000: return BRICK
	return tile


# ---------------------------------------------------------------- objects
func object_count() -> int:
	return objects.size() / Obj.SIZE


func object(row: int, column: Obj) -> int:
	return objects[row * Obj.SIZE + column]


func object_place(row: int, t: float) -> Vector3:
	var o := row * Obj.SIZE
	var now := Vector3(objects[o + Obj.X], -objects[o + Obj.Y], objects[o + Obj.Z]) / 4096.0
	var last := Vector3(objects[o + Obj.LAST_X], -objects[o + Obj.LAST_Y], objects[o + Obj.LAST_Z]) / 4096.0
	var p := last.lerp(now, t)
	return Vector3(p.x, p.y, depth(p.z))


## The game puts things far behind each other (up to hundreds of pixels) only to sort them. The Deluxe camera has real
## perspective, so that distance is pressed together. The same rule as find_depth() in core/ext/host/host_lists.cpp.
static func depth(game_z: float) -> float:
	var d := game_z - PLAY_Z
	return 5.0 + (-1.0 if d < 0.0 else 1.0) * 7.0 * (1.0 - exp(-absf(d) / 110.0))


# ---------------------------------------------------------------- corrections
## Run-ahead and online play guess, and guesses get corrected. Then a thing is not drawn where the newest step has it, but
## a little beside it, and the difference runs out within some frames. Set before every show_moment(), all by object id:
##   moves   Vector3 to add to everything of this object (DS pixels, y up), also to its shadow
##   held    Vector3 place: the object is missing in the newest step, but it may still come back. Draw it there, standing still
var moves := {}
var held := {}
var own := 0                    # object id of the player's own character, 0 = not known
var others := {}                # online: object id -> place in the newest step, everything but the own character
var _spots := []                # per object with a move, for things without a number: [place now, move]


## steer and partner: CoreRunAhead. partner says it for every object but the player's own one.
func set_corrections(steer: Dictionary, partner: Dictionary) -> void:
	moves.clear()
	held.clear()
	_spots.clear()
	others.clear()
	own = 0
	for id: int in steer:
		if not partner.has(id) or partner[id].own:
			moves[id] = Vector3(steer[id].x, steer[id].y, 0.0)
	for id: int in partner:
		var p: Object = partner[id]
		if p.own:
			own = id
			continue
		if p.held:
			held[id] = Vector3(p.place.x, p.place.y, 0.0)
			continue
		others[id] = Vector3(p.place.x - p.move.x, p.place.y - p.move.y, 0.0)
		if p.move.length_squared() > 0.0001:
			moves[id] = Vector3(p.move.x, p.move.y, 0.0)
			_spots.append([Vector2(p.place.x - p.move.x, p.place.y - p.move.y), moves[id]])


## object: number in the list, 0 = not known. Then the nearest object with a move whose place lies in or at `box` (y up).
func move_of(id: int, box := Rect2()) -> Vector3:
	if id != 0:
		return moves.get(id, Vector3.ZERO)
	var best := Vector3.ZERO
	var near := 1e9
	for s: Array in _spots:
		var d: float = s[0].distance_squared_to(box.get_center())
		if d < near and box.grow(NEAR_SPRITE).has_point(s[0]):
			near = d
			best = s[1]
	return best


## Does the game draw this object with a 3D model? Also when another module shows a better one.
func has_model(id: int) -> bool:
	var m: PackedInt32Array = lists.get("d3_model", PackedInt32Array())
	for i in range(2, m.size(), 12):
		if m[i] == id:
			return true
	return false


# ---------------------------------------------------------------- 3D pieces
## Added to the positions of the 3D pieces: they come in level coordinates, or as the DS camera sees them.
func piece_offset(last: bool) -> Vector3:
	if _pieces_in_level:
		return Vector3(0.0, RAISE, -PLAY_Z)
	var c := last_camera if last else camera
	return Vector3(c.x, -c.y - 192.0 + RAISE, EYE_Z - PLAY_Z)
