class_name NetProvider
extends RefCounted
## An online service: who plays with whom, and how the PCs find each other. One subclass per service.
##
## The game (rollback, core/net) never knows which provider is used. A provider only has to bring three things to NetLink:
## a secret key that everybody in the room has, a place (0 = host) for each player, and the addresses of the others.
##
## To add a service: extend this class, override what is marked OVERRIDE, add the script to NetPlay.PROVIDERS.
## Rules for every provider:
##   - A room is private unless the player clearly asked for a public one. Tests only ever make private rooms.
##   - build_id() is part of the room, so PCs with different versions cannot meet.
##   - Nothing is sent to a service before the player chose it.
##   - Errors are sentences for players: what happened and what to do.

signal changed                      ## members, settings, code or state are different now
signal failed(message: String)      ## a sentence for the player. The state is OFF or IN_ROOM again
signal started                      ## everybody was told to begin: NetLink has all it needs

enum State { OFF, WORKING, IN_ROOM, PLAYING }

var link: NetLink
var state := State.OFF
## One Dictionary per PC: id (String), name, ready (bool), host (bool), me (bool), way ("", "direct"), and seats when several
## players can sit at one PC: how many do
var members: Array[Dictionary] = []
var settings := {}                  ## of the host: mode, level and so on. Plain values only
var code := ""                      ## what a friend has to type, empty = this provider uses something else
var error := ""                     ## the last failure, empty = none
var player_name := "Player"
var max_players := 2


## OVERRIDE. Short name for menus and logs.
func id() -> String:
	return ""


## OVERRIDE. What players read.
func title() -> String:
	return ""


## OVERRIDE. Empty = can be used now, else a sentence that says why not.
func why_not() -> String:
	return ""


## OVERRIDE. Opens a room as its host. public: strangers may join, only when the service has that.
func create_room(_settings := {}, _public := false) -> void:
	pass


## OVERRIDE. text: a code, an invitation or a link, as the friend sent it.
func join(_text: String) -> void:
	pass


## OVERRIDE
func leave() -> void:
	pass


## OVERRIDE
func set_ready(_on: bool) -> void:
	pass


## OVERRIDE. Host only.
func set_settings(_values: Dictionary) -> void:
	pass


## OVERRIDE. Host only: everybody who is here and ready plays. Emits `started` on every PC.
func start() -> void:
	pass


## OVERRIDE. Text to send to a friend. place: 1..3, for providers whose invitations are personal.
func invitation(_place := 1) -> String:
	return code


## OVERRIDE. Call once per frame while the provider is in use.
func poll() -> void:
	pass


## OVERRIDE. Called once per frame while the game runs.
func playing() -> void:
	pass


func is_host() -> bool:
	for m in members:
		if m.me:
			return m.host
	return false


## OVERRIDE when several players can sit at one PC: how many of this one play. Only in the minigames, 1 to 3.
func set_seats(_count: int) -> void:
	pass


## True when this room and this service can have more than one player at a PC.
func can_share() -> bool:
	return false


## Players at all PCs together
func players() -> int:
	return members.reduce(func(n: int, m: Dictionary) -> int: return n + int(m.get("seats", 1)), 0)


func own_seats() -> int:
	return maxi(1, int(me().get("seats", 1)))


## Number of the first player at this PC, 0 = player 1. The players of a PC come one after the other.
func own_first() -> int:
	var n := 0
	for m in members:
		if m.me:
			return n
		n += int(m.get("seats", 1))
	return 0


func me() -> Dictionary:
	for m in members:
		if m.me:
			return m
	return {}


## Core and protocol version as one short word. Same word = can play together.
func build_id() -> String:
	return link.build_id() if link else "none"


func _fail(message: String, still_in_room := false) -> void:
	error = message
	if not still_in_room:
		state = State.OFF
		members.clear()
		code = ""
	failed.emit(message)
	changed.emit()
