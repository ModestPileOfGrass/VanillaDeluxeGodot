extends PanelContainer
## One minigame of the DS is played by blowing into the microphone. Here a button does it (core/game/src/ov127/mic_sampling.cpp).
## While such a game listens, this line says which button, in the words of the controller that was used last.

const EVERY := 0.25                # seconds between two looks at the game

var player: Node                   # the CorePlayer
var _label := Label.new()
var _next := 0.0
static var _last: CoreDevice       # the one that pressed something last


func _ready() -> void:
	mouse_filter = MOUSE_FILTER_IGNORE
	visible = false
	z_index = 20
	var box := StyleBoxFlat.new()
	box.bg_color = Color(0.05, 0.06, 0.1, 0.8)
	box.set_corner_radius_all(12)
	box.content_margin_left = 22
	box.content_margin_right = 22
	box.content_margin_top = 8
	box.content_margin_bottom = 8
	add_theme_stylebox_override("panel", box)
	_label.add_theme_font_size_override("font_size", 26)
	add_child(_label)
	set_anchors_and_offsets_preset(PRESET_CENTER_BOTTOM)
	grow_horizontal = GROW_DIRECTION_BOTH
	grow_vertical = GROW_DIRECTION_BEGIN
	offset_bottom = -18


func _process(delta: float) -> void:
	for d: CoreDevice in CoreInput.shared().devices:
		if visible and d != _last and d.read_actions() != 0:
			_last = d
	_next -= delta
	if _next > 0.0:
		return
	_next = EVERY
	var core: RefCounted = player.core if player else null
	visible = core != null and player.is_running() and bool(core.get_state().get("blow", false))
	if visible:
		_label.text = "Hold %s to blow" % button_name()


## The player's own button for X, from the device that moved last. A keyboard when there is nothing else.
static func button_name() -> String:
	var devices := CoreInput.shared().devices
	if devices.is_empty():
		return "X"
	var best: CoreDevice = _last if _last in devices else devices[-1]
	for action: String in ["x", "y", "l", "r"]:
		for slot in 2:
			var code := best.profile.binding(action, slot)
			if code != "":
				return CoreNames.code_name(best.kind, code)
	return "X"
