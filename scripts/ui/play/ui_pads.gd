class_name UiPads
## The devices of scripts/core for the UI: GameCube adapters in menus, the player's own bindings for the three extra
## buttons, and the sticks for the pointer.

const TOUCH := 1
const PEEK := 2
const MENU := 4
const TOUCH_2 := 8       # the item button of player 2, when two play on this PC
const SHORT := {"b7": "LS", "b8": "RS", "a2-": "C left", "a2+": "C right", "a3-": "C up", "a3+": "C down"}
const KINDS := {"keys": [CoreNames.KEYBOARD], "xbox": [CoreNames.XBOX, CoreNames.GENERIC], "playstation": [CoreNames.PLAYSTATION],
	"nintendo": [CoreNames.SWITCH, CoreNames.ADAPTER, CoreNames.GC_PAD]}
## DS bits that UiNav understands, for the fixed menu buttons of CoreUiNav and three more of a GameCube controller
const BITS := {"ui_up": 64, "ui_down": 128, "ui_left": 32, "ui_right": 16, "ui_accept": 1, "ui_cancel": 2}
const GC_MORE := {"b2": 1024, "b3": 2048, "a4+": 512, "a5+": 256, "b8": 8}


## Buttons of the controllers that only scripts/core can read. The others already send engine events. The buttons are the
## fixed ones of CoreUiNav, so menus work even with badly bound controls.
static func menu_bits() -> int:
	var bits := 0
	for d in CoreInput.shared().devices:
		if d.kind != CoreNames.ADAPTER:
			continue
		var own: Dictionary = CoreUiNav.OTHER[CoreNames.ADAPTER]
		for a: String in BITS:
			if d.pressed(own.get(a, CoreUiNav.PAD[a])) or d.pressed(CoreUiNav.STICK.get(a, "")):
				bits |= BITS[a]
		for code: String in GC_MORE:
			if d.pressed(code):
				bits |= GC_MORE[code]
	return bits


## Which of the three extra buttons are held. With the pointer on screen the sticks only move it, and A also touches,
## because minigames use no buttons.
static func held(pointer: bool, a_touches: bool) -> int:
	var out := 0
	for d in CoreInput.shared().devices:
		if _on(d, "use_item", pointer) or (a_touches and d.kind != CoreNames.KEYBOARD and d.action_pressed("a")):
			out |= TOUCH if CoreInput.shared().seat(d) == 0 else TOUCH_2
		if _on(d, "swap_screens", pointer):
			out |= PEEK
		# Select does nothing in the original game, so it opens the menu while no other button is set for it.
		if _on(d, "menu", false) or (_free(d, "menu") and _on(d, "select", false)):
			out |= MENU
	return out


## Name of the button that uses the item of a player, 0 or 1, on his own controller. Two on this PC.
static func item_word(player: int) -> String:
	for d in CoreInput.shared().devices:
		if CoreInput.shared().seat(d) == player:
			for slot in [1, 0]:
				var code := d.profile.binding("use_item", slot)
				if code != "":
					return SHORT[code] if SHORT.has(code) and d.kind != CoreNames.PLAYSTATION else CoreNames.code_name(d.kind, code)
	return ""


static func _free(d: CoreDevice, action: String) -> bool:
	return d.profile.binding(action, 0) == "" and d.profile.binding(action, 1) == ""


static func _on(d: CoreDevice, action: String, no_sticks: bool) -> bool:
	for slot in CoreProfile.SLOTS:
		var code := d.profile.binding(action, slot)
		if no_sticks and code.length() == 3 and code[0] == "a" and code[1] in "0123":
			continue
		if d.pressed(code):
			return true
	return false


## The stick that is pushed furthest. `both`: the left stick may move the pointer too.
static func stick(both: bool) -> Vector2:
	var best := Vector2.ZERO
	for d in CoreInput.shared().devices:
		for first in ([2, 0] if both else [2]):
			var v := Vector2(d.axis(first), d.axis(first + 1))
			if v.length() > best.length():
				best = v
	return best


## For several consoles on this PC: what the controllers of each player do, {stick, down}. The D-pad and the keys move the
## pointer, too. A, B and the Touch button hold it down: these games read no buttons.
static func hands(players: int) -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	for i in players:
		out.append({"stick": Vector2.ZERO, "down": false, "item": false})
	for d in CoreInput.shared().devices:
		var h := out[mini(CoreInput.shared().seat(d), players - 1)]
		for first in [0, 2]:
			var v := Vector2(d.axis(first), d.axis(first + 1)) if d.kind != CoreNames.KEYBOARD else Vector2.ZERO
			if v.length() > h.stick.length():
				h.stick = v
		var keys := Vector2(int(d.action_pressed("right")) - int(d.action_pressed("left")), int(d.action_pressed("down")) - int(d.action_pressed("up")))
		if keys != Vector2.ZERO and h.stick.length() < 0.3:
			h.stick = keys.normalized() * 0.75
		h.item = h.item or d.action_pressed("use_item")
		h.down = h.down or d.action_pressed("a") or d.action_pressed("b") or d.action_pressed("use_item")
	return out


## Names of the extra buttons for the button line, for the kind of device used last.
static func words(kind: String) -> Dictionary:
	var out := {}
	for d in CoreInput.shared().devices:
		if not d.kind in KINDS.get(kind, []):
			continue
		for pair in [["touch", "use_item"], ["peek", "swap_screens"], ["menu", "menu" if not _free(d, "menu") else "select"]]:
			for slot in [1, 0]:
				var code := d.profile.binding(pair[1], slot)
				if code != "":
					out[pair[0]] = (SHORT[code] if SHORT.has(code) and d.kind != CoreNames.PLAYSTATION else CoreNames.code_name(d.kind, code)).replace(" ", "\u00a0")
	return out
