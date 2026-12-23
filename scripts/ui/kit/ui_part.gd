class_name UiPart
extends Node2D
## One button, panel or picture of a screen. It is drawn once; moving, fading and glowing only change its place and colour.

var draw_it := Callable()
var seen: Variant = null         # what the drawing depended on the last time


func _draw() -> void:
	if draw_it.is_valid():
		draw_it.call()


## Draws again only when `now_seen` is different from the last time.
func watch(now_seen: Variant) -> void:
	if now_seen != seen:
		seen = now_seen
		queue_redraw()


func pose(at: Vector2, light: float, alpha: float) -> void:
	position = at
	modulate = Color(light, light, light, alpha)
