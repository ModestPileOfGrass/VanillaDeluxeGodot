class_name HdPanel
extends CanvasLayer
## Questions of the game over the 3D world map ("Save?"): its own pictures, large, sharp and in the middle of the window. Only
## what belongs to the panel is drawn, counters are the HUD's.

const DS := Vector2(256.0, 192.0)
const PLATE := Rect2(14, 40, 228, 112)   # where the DS darkens the picture
const SHADER := preload("shaders/hd_panel.gdshader")

var shown := false
var _pool: Array[TextureRect] = []
var _root := Control.new()
var _plate := Panel.new()       # the DS makes its dark plate with a window effect, not with pictures
var _box := StyleBoxFlat.new()


func _init() -> void:
	layer = -1            # over the 3D picture, under the HUD and every menu
	_root.set_anchors_preset(Control.PRESET_FULL_RECT)
	_root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(_root)
	_box.bg_color = Color(0.04, 0.03, 0.05, 0.74)
	_box.border_color = Color(0.95, 0.95, 0.92, 0.95)
	_box.anti_aliasing = true
	_plate.add_theme_stylebox_override("panel", _box)
	_plate.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_root.add_child(_plate)
	visible = false


## The large sprites of the panel, together. Empty without one.
static func frame(s: PackedInt32Array) -> Rect2:
	var out := Rect2()
	for o in range(0, s.size() - HdSprites.Col.SIZE + 1, HdSprites.Col.SIZE):
		if s[o + HdSprites.Col.W] < 64 or s[o + HdSprites.Col.H] < 32: continue
		var r := Rect2(s[o + HdSprites.Col.X] / 4096.0, s[o + HdSprites.Col.Y] / 4096.0, s[o + HdSprites.Col.W], s[o + HdSprites.Col.H])
		out = r if out.size == Vector2.ZERO else out.merge(r)
	return out


func update(feed: HdFeed, sprites: HdSprites) -> void:
	var s: PackedInt32Array = feed.lists.get("w_sprite", PackedInt32Array())
	var key: PackedInt64Array = feed.lists.get("w_sprite_key", PackedInt64Array())
	var panel := frame(s)
	shown = panel.size != Vector2.ZERO
	visible = shown
	if not shown: return
	panel = panel.merge(PLATE)
	var window := _root.get_viewport_rect().size if _root.is_inside_tree() else DS
	var k := window.y / DS.y
	var left := (window.x - DS.x * k) * 0.5
	_plate.position = Vector2(left, 0) + panel.position * k
	_plate.size = panel.size * k
	_box.set_corner_radius_all(int(5.0 * k))
	_box.set_border_width_all(maxi(1, int(1.2 * k)))
	panel = panel.grow(3.0)
	var n := 0
	for i in range(key.size() - 1, -1, -1):   # the list goes from front to back
		var o := i * HdSprites.Col.SIZE
		var at := Vector2(s[o + HdSprites.Col.X], s[o + HdSprites.Col.Y]) / 4096.0
		var size := Vector2(s[o + HdSprites.Col.W], s[o + HdSprites.Col.H])
		var box := Vector2(s[o + HdSprites.Col.BOX_W], s[o + HdSprites.Col.BOX_H])
		var middle := at + box * 0.5
		if not sprites._pictures.has(key[i]) or not panel.has_point(middle) or at.x + box.x > 241.0: continue   # that is the touch button
		if n == _pool.size():
			var t := TextureRect.new()
			t.material = ShaderMaterial.new()
			(t.material as ShaderMaterial).shader = SHADER
			t.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
			t.stretch_mode = TextureRect.STRETCH_SCALE
			t.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
			t.mouse_filter = Control.MOUSE_FILTER_IGNORE
			_root.add_child(t)
			_pool.append(t)
		var r := _pool[n]
		n += 1
		r.visible = true
		r.texture = (sprites._pictures[key[i]] as ShaderMaterial).get_shader_parameter("picture")
		r.flip_h = s[o + HdSprites.Col.FLAGS] & HdSprites.Flag.HFLIP != 0
		r.flip_v = s[o + HdSprites.Col.FLAGS] & HdSprites.Flag.VFLIP != 0
		var grow := Vector2.ONE   # the arrows grow and shrink a little
		if s[o + HdSprites.Col.FLAGS] & HdSprites.Flag.AFFINE:
			var a := s[o + HdSprites.Col.PA] / 256.0
			var d := s[o + HdSprites.Col.PD] / 256.0
			if absf(a) > 0.05 and absf(d) > 0.05:
				grow = Vector2(1.0 / absf(a), 1.0 / absf(d))
				r.flip_h = a < 0.0
				r.flip_v = d < 0.0
		r.size = size * grow * k
		r.position = Vector2(left, 0) + (middle - size * grow * 0.5) * k
		var alpha := s[o + HdSprites.Col.ALPHA]
		(r.material as ShaderMaterial).set_shader_parameter("strength", ((alpha + 1.0) / 16.0 if alpha > 0 else 0.72) if s[o + HdSprites.Col.FLAGS] & HdSprites.Flag.BLEND else 1.0)
	for i in range(n, _pool.size()): _pool[i].visible = false
