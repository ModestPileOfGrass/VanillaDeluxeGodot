class_name WiiUImport
extends AskScreen
## Shown while the player's Wii U files are copied: how far it is, and Cancel. Closes itself and hands the result on.

var _done: Callable


func _init(done := Callable()) -> void:
	_done = done
	head = UiText.t("opt.wiiu")
	text = UiText.t("start.wiiu.busy") % 0
	choices = [[UiText.t("wiiu.cancel"), Color8(90, 90, 100), Callable()]]


func build() -> void:
	wall = false
	add(UiItem.make("choice0", choices[0][0], choices[0][1], WiiUFiles.cancel))


func lively() -> bool: return true


func back() -> void: WiiUFiles.cancel()


func _process(delta: float) -> void:
	super(delta)
	if app.top() != self: return
	if WiiUFiles.busy():
		text = UiText.t("start.wiiu.busy") % roundi(WiiUFiles.progress() * 100.0)
		return
	app.pop()
	if _done.is_valid(): _done.call(WiiUFiles.result())
