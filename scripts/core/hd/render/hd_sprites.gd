class_name HdSprites
extends Node3D
## Things the DS draws as small flat pictures. LAST FALLBACK, for what has no 3D model yet: the picture stands upright in
## the scene, with a smooth outline, light and a shadow. `used` lists what was drawn like this, so it can be replaced.
## Counters and menus (sprites that belong to the screen) are left to the HUD.

enum Col { ID, OBJECT, KIND, PART, FLAGS, X, Y, LAST_X, LAST_Y, W, H, BOX_W, BOX_H, PRIORITY, PALETTE, ALPHA, TILE, PA, PB, PC, PD, SLOT, PIXELS,
	SPARE, SIZE }
enum Flag { SCREEN = 1, NEW = 2, JUMP = 4, AFFINE = 8, HFLIP = 16, VFLIP = 32, BLEND = 64, WINDOW = 128 }

const SHADER := preload("shaders/hd_sprite.gdshader")
const FRONT := 8.0              # before the DS models
const LAYER := 0.02
const POINTS := 0x145           # numbers for points: before everything, also before a Star Coin that turns

var hidden_objects := {}
var used := {}                  # object class -> how often
var _pictures := {}             # key -> ShaderMaterial
var _pool: Array[MeshInstance3D] = []
var _places := PackedVector3Array()   # now and last, two per sprite in use
var _owners := PackedInt32Array()     # object id per sprite in use, 0 = not known
var _quad := QuadMesh.new()


## New pictures of the lists. HdScene calls it with every step.
func receive(l: Dictionary) -> void:
	var s: PackedInt32Array = l.get("w_sprite", PackedInt32Array())
	var key: PackedInt64Array = l.get("w_sprite_key", PackedInt64Array())
	for i in key.size():
		var o := i * Col.SIZE
		if s[o + Col.PIXELS] >= 0:
			_take_picture(key[i], s[o + Col.W], s[o + Col.H], s[o + Col.PIXELS], l.w_sprite_pixels)


func update(feed: HdFeed) -> void:
	var s: PackedInt32Array = feed.lists.get("w_sprite", PackedInt32Array())
	var key: PackedInt64Array = feed.lists.get("w_sprite_key", PackedInt64Array())
	_places.clear()
	_owners.clear()
	var n := 0
	for i in key.size():
		var o := i * Col.SIZE
		var flags := s[o + Col.FLAGS]
		if flags & (Flag.SCREEN | Flag.WINDOW) or hidden_objects.has(s[o + Col.OBJECT]) and s[o + Col.OBJECT] != 0 or not _pictures.has(key[i]):
			continue
		if n == _pool.size():
			var m := MeshInstance3D.new()
			m.mesh = _quad
			m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
			add_child(m)
			_pool.append(m)
		var node := _pool[n]
		node.material_override = _pictures[key[i]]
		node.visible = true
		var w := s[o + Col.W]
		var h := s[o + Col.H]
		var basis := Basis.from_scale(Vector3(-w if flags & Flag.HFLIP else w, -h if flags & Flag.VFLIP else h, 1.0))
		if flags & Flag.AFFINE:
			# The DS matrix goes from the screen to the picture, so the picture needs its inverse. y points down there.
			var m2 := Transform2D(Vector2(s[o + Col.PA], s[o + Col.PC]) / 256.0, Vector2(s[o + Col.PB], s[o + Col.PD]) / 256.0, Vector2.ZERO)
			if absf(m2.determinant()) > 0.0001:
				m2 = m2.affine_inverse()
				basis = Basis(Vector3(m2.x.x, -m2.x.y, 0.0) * w, Vector3(-m2.y.x, m2.y.y, 0.0) * h, Vector3.BACK)
		node.basis = basis
		var middle := Vector2(s[o + Col.BOX_W], s[o + Col.BOX_H]) * 0.5
		var now := Vector2(s[o + Col.X], s[o + Col.Y]) / 4096.0 + middle
		var last := Vector2(s[o + Col.LAST_X], s[o + Col.LAST_Y]) / 4096.0 + middle
		if not feed.has_level_lists:   # positions on the screen: put them into the level
			now += feed.camera
			last += feed.last_camera
		var z := FRONT - float(i) * LAYER + (14.0 if s[o + Col.KIND] == POINTS else 0.0)
		_places.append(Vector3(now.x, -now.y, z))
		_places.append(Vector3(last.x, -last.y, z))
		_owners.append(s[o + Col.OBJECT])
		var kind := s[o + Col.KIND]
		used[kind] = used.get(kind, 0) + 1
		n += 1
	for i in range(n, _pool.size()):
		_pool[i].visible = false


## Pictures that touch each other belong to one thing. One Rect2 per thing, y up, for the shadows on the ground.
func boxes(last: bool) -> Array[Rect2]:
	var out: Array[Rect2] = []
	for i in _places.size() / 2:
		var p := _places[i * 2 + int(last)]
		var half := Vector2(absf(_pool[i].basis.x.x) + absf(_pool[i].basis.y.x), absf(_pool[i].basis.x.y) + absf(_pool[i].basis.y.y)) * 0.5
		var r := Rect2(Vector2(p.x, p.y) - half, half * 2.0)
		var joined := false
		for k in out.size():
			if out[k].grow(0.5).intersects(r):
				out[k] = out[k].merge(r)
				joined = true
				break
		if not joined:
			out.append(r)
	return out


func show_moment(feed: HdFeed, t: float) -> void:
	for i in _places.size() / 2:
		var p := _places[i * 2 + 1].lerp(_places[i * 2], t)
		if not feed.moves.is_empty():
			var now := _places[i * 2]
			var half := Vector2(absf(_pool[i].basis.x.x) + absf(_pool[i].basis.y.x), absf(_pool[i].basis.x.y) + absf(_pool[i].basis.y.y)) * 0.5
			p += feed.move_of(_owners[i], Rect2(Vector2(now.x, now.y) - half, half * 2.0))
		_pool[i].position = p


func _take_picture(key: int, w: int, h: int, at: int, all: PackedByteArray) -> void:
	var image := Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, all.slice(at, at + w * h * 4))
	var m := ShaderMaterial.new()
	m.shader = SHADER
	m.set_shader_parameter("picture", ImageTexture.create_from_image(image))
	_pictures[key] = m
