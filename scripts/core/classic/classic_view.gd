class_name ClassicView
extends TextureRect
## The Classic picture in the Smooth or Redrawn look, laid exactly over the DS picture. See ClassicDraw.

var draws := 0                  # pictures drawn so far, for tests
var _draw: ClassicDraw
var _look := -1
var _blocks := 0               # since it was switched on


func _init() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST   # one texel is one pixel of the screen


## Draws the newest step. False when the core sent no parts (menus of the DS, fades to white): show the DS picture then.
func show_frame(lists: Dictionary, look: int, place: Rect2) -> bool:
	var block: PackedByteArray = lists.get("classic", PackedByteArray())
	if block.size() < 256 or block.decode_u32(12) & WIDE_PLAIN:
		_blocks = 0
		return false
	_blocks += 1
	if _blocks <= FIRST: return false     # the game's 3D list starts a few steps later than the rest
	if _draw == null:
		_draw = ClassicDraw.new()
		texture = _draw.texture
	if look != _look:
		_look = look
		_draw.look = look as ClassicDraw.Look
	position = place.position
	size = place.size
	var pixels := (place.size * get_viewport().get_final_transform().get_scale()).round()
	if not _draw.take(block): return false
	_draw.draw(1.0, Vector2i(pixels))
	draws += 1
	return true


## The look was switched off: the DS picture stays for the first steps next time.
func rest() -> void: _blocks = 0


const FIRST := 8
const WIDE_PLAIN := 8           # core/hw/wide.h


func _exit_tree() -> void:
	if _draw:
		texture = null
		_draw.free_all()
		_draw = null
