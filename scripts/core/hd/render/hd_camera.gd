class_name HdCamera
extends Camera3D
## Perspective camera whose picture matches the DS picture pixel for pixel on the plane where the game plays (z = 0).
## Things in front of and behind that plane get real depth.

const DS := Vector2(256.0, 192.0)
const VIEW_ANGLE := 7.0         # a very long lens: blocks look straight on up to the borders of the picture
const NEAR_ROOM := 140.0        # what may stick out of the level towards the camera
const MAX_WIDTH := 512.0        # DS pixels, for very wide windows


func _init() -> void:
	fov = VIEW_ANGLE
	near = 1000.0
	far = 40000.0
	keep_aspect = Camera3D.KEEP_HEIGHT


## Distance at which a picture of this height (DS pixels) fills the view.
static func distance_for(height: float) -> float:
	return height * 0.5 / tan(deg_to_rad(VIEW_ANGLE) * 0.5)


## Left border of the wide view, counted from the DS picture's left border. The extra width goes to both sides, except
## where the level (or a secret room) ends: there the view stops and the game's own camera moves on inside it.
static func wide_left(width: float, room: Vector2) -> float:
	var extra := maxf(width - DS.x, 0.0)
	var left := extra * 0.5
	if room.x + room.y < extra:
		left = extra * 0.5 + (room.x - room.y) * 0.5   # the room is smaller than the view: in the middle
	else:
		left = clampf(left, extra - minf(room.y, extra), minf(room.x, extra))
	return -left


func follow(feed: HdFeed, t: float, window: Vector2) -> void:
	var zoom := lerpf(feed.last_zoom, feed.zoom, t)
	var corner := feed.last_camera.lerp(feed.camera, t)
	var width := minf(DS.y * window.x / maxf(window.y, 1.0), MAX_WIDTH)
	var middle := Vector2(wide_left(width, feed.last_room.lerp(feed.room, t)) + width * 0.5, DS.y * 0.5) * zoom
	position = Vector3(corner.x + middle.x, -(corner.y + middle.y), distance_for(DS.y * zoom))
	far = maxf(40000.0, position.z * 24.0)   # the sky stands 21 times as far away: with a wide view it was cut off
	near = position.z - NEAR_ROOM   # the shadow maps begin here, so nothing of them is wasted on empty air
