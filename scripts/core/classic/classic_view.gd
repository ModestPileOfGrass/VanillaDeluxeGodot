class_name ClassicView
extends TextureRect
## The Classic picture drawn from its parts (ClassicDraw): the Smooth and Redrawn looks, and every look when more of the
## level is shown than on the DS. It lies exactly over the DS picture of CoreView, or the UI takes its texture.

const FIRST := 8               # steps with the DS picture after switching on: the core's 3D list starts a little later
const LEVEL := 3               # core/hw/wide.h: WIDE_LEVEL and WIDE_WIDEN, a level with something beside the DS picture
const WIDE_PLAIN := 8          # and no layers this time
const BATCHES := 128           # place of ClassicHead.batch_count: pieces of the 3D picture
const DS := Vector2i(256, 192)
const COUNTERS := [Rect2i(0, 0, 96, 24), Rect2i(160, 0, 96, 24)]   # where the game writes coins and time

var draws := 0                 # pictures drawn so far, for tests
var fine := 1                  # pixels of the screen for one of the DS, see ClassicDraw.fine
var _draw: ClassicDraw
var _look := -1
var _blocks := 0               # since it was switched on


func _init() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST   # one texel is one pixel of the screen


## The parts of this step, empty when the core sent none (menus of the DS, fades to white): then show the DS picture.
func parts(lists: Dictionary) -> PackedByteArray:
	var block: PackedByteArray = lists.get("classic", PackedByteArray())
	if block.size() < 256:
		_blocks = 0
		return PackedByteArray()
	_blocks += 1
	# After Deluxe the 3D list is there from the first step on
	var complete := _blocks > FIRST or block.decode_u32(12) & LEVEL == LEVEL and block.decode_s32(BATCHES) > 0
	return block if complete and not block.decode_u32(12) & WIDE_PLAIN else PackedByteArray()


## The parts of this step are missing although the level goes on: the last picture may stay for a moment.
static func only_missing(lists: Dictionary) -> bool:
	var block: PackedByteArray = lists.get("classic", PackedByteArray())
	return block.size() < 256 or block.decode_u32(12) & 1 != 0


## True when there is more of the level than the DS picture shows.
static func is_wide(block: PackedByteArray) -> bool:
	return block.size() >= 256 and block.decode_u32(12) & LEVEL == LEVEL


## to: size in pixels. ds_picture: the finished DS picture, for the Original Pixels look. hide: without the game's counters.
func show_parts(core: Object, block: PackedByteArray, look: int, to: Vector2i, ds_picture := PackedByteArray(), hide := false) -> bool:
	if _draw == null:
		_draw = ClassicDraw.new()
		texture = _draw.texture
	if look != _look:
		_look = look
		_draw.look = look as ClassicDraw.Look
	_draw.hide_counters = hide
	if look == ClassicDraw.Look.PIXELS:
		if hide and not ds_picture.is_empty():     # there the sides' way of drawing goes on
			var image := Image.create_from_data(DS.x, DS.y, false, Image.FORMAT_RGBA8, ds_picture)
			for r: Rect2i in COUNTERS: image.fill_rect(r, Color(0, 0, 0, 0))
			ds_picture = image.get_data()
		_draw.use_exact(ds_picture)
	if not _draw.take(block, core): return false
	_draw.fine = fine
	_draw.draw(1.0, to)
	draws += 1
	return true


## Logical pixels left of the DS picture's corner in the picture drawn last.
func ds_left(wide: float) -> float: return _draw._origin(wide, 1.0) if _draw and wide > DS.x else 0.0


## The look was switched off: the DS picture stays for the first steps next time.
func rest() -> void: _blocks = 0


func _exit_tree() -> void:
	if _draw:
		texture = null
		_draw.free_all()
		_draw = null
