class_name HdWipe
extends CanvasLayer
## The black mask that opens and closes a level (a hole in the shape of Mario, Bowser, a star ..). The game draws it with 3D
## pieces, here it lies on the finished picture: before water and lava, too, and really black in every style.

var _item: RID
var _points := []            # per step (now, last): PackedVector2Array in DS pixels, y down
var _colours := PackedColorArray()
var _uvs := PackedVector2Array()
var _index := PackedInt32Array()
var _picture: Texture2D
var _repeat := RenderingServer.CANVAS_ITEM_TEXTURE_REPEAT_DISABLED


## Among all pieces of the game only this one belongs to no object and is many screens wide.
static func is_wipe(b: PackedInt32Array, o: int, boxes: PackedFloat32Array) -> bool:
	var i := o / HdFeed.Batch.SIZE * 8
	return b[o + HdFeed.Batch.OBJECT_KIND] == 0 and b[o + HdFeed.Batch.OBJECT] == 0 and b[o + HdFeed.Batch.KIND] == HdPieces.Kind.SOFT and boxes[i + 3] - boxes[i + 1] > 1500.0


func _init() -> void:
	layer = -1   # over HdLight's finish, below counters and menus


func clear() -> void:
	_points.clear()


func take(feed: HdFeed, b: PackedInt32Array, o: int, picture: Texture2D) -> void:
	var l := feed.lists
	var n := b[o + HdFeed.Batch.VERTICES]
	var place := b[o + HdFeed.Batch.PLACE]
	var look := b[o + HdFeed.Batch.LOOK]
	var now := PackedVector2Array()
	var last := PackedVector2Array()
	_colours.clear()
	_uvs.clear()
	_index.clear()
	var a := feed.piece_offset(false)
	var z := feed.piece_offset(true)
	for i in n:
		var p := place + i * 12
		now.append(Vector2(l.d3_place.decode_float(p) + a.x - feed.camera.x, -(l.d3_place.decode_float(p + 4) + a.y) - feed.camera.y))
		var q := look + i * 24
		_colours.append(Color(0, 0, 0, l.d3_look.decode_u8(q + 3) / 255.0))
		_uvs.append(Vector2(l.d3_look.decode_float(q + 4), l.d3_look.decode_float(q + 8)))
		last.append(Vector2(l.d3_look.decode_float(q + 12) + z.x - feed.last_camera.x, -(l.d3_look.decode_float(q + 16) + z.y) - feed.last_camera.y))
	for i in b[o + HdFeed.Batch.INDICES]: _index.append(l.d3_index.decode_u16(b[o + HdFeed.Batch.INDEX] + i * 2))
	_picture = picture
	_repeat = [RenderingServer.CANVAS_ITEM_TEXTURE_REPEAT_DISABLED, RenderingServer.CANVAS_ITEM_TEXTURE_REPEAT_ENABLED, RenderingServer.CANVAS_ITEM_TEXTURE_REPEAT_MIRROR][clampi(b[o + HdFeed.Batch.WRAP_S], 0, 2)]
	_points = [now, last]


func show_moment(feed: HdFeed, t: float, window: Vector2) -> void:
	if not _item.is_valid():
		_item = RenderingServer.canvas_item_create()
		RenderingServer.canvas_item_set_parent(_item, get_canvas())
	RenderingServer.canvas_item_clear(_item)
	if _points.is_empty() or _index.is_empty():
		return
	var width := minf(HdCamera.DS.y * window.x / maxf(window.y, 1.0), HdCamera.MAX_WIDTH)
	var left := HdCamera.wide_left(width, feed.last_room.lerp(feed.room, t))
	var out := PackedVector2Array()
	for i in _points[0].size():
		var p: Vector2 = (_points[1][i] as Vector2).lerp(_points[0][i], t)
		out.append(Vector2((p.x - left) / width * window.x, p.y / HdCamera.DS.y * window.y))
	RenderingServer.canvas_item_set_default_texture_repeat(_item, _repeat)
	RenderingServer.canvas_item_set_default_texture_filter(_item, RenderingServer.CANVAS_ITEM_TEXTURE_FILTER_LINEAR)
	RenderingServer.canvas_item_add_triangle_array(_item, _index, out, _colours, _uvs, PackedInt32Array(), PackedFloat32Array(), _picture.get_rid() if _picture else RID())


func _exit_tree() -> void:
	if _item.is_valid(): RenderingServer.free_rid(_item)
	_item = RID()
