class_name NetPlay
extends RefCounted
## Entry for the menu: which ways to play online there are, and the one in use.
##     var net := NetPlay.new(core)
##     for p in net.providers(): add_button(p.title(), p.why_not())
##     net.use("direct"); net.provider.create_room({"mode": "coop", "level": "1-1"})
## Call poll() once per frame.

const PROVIDERS: Array[Script] = [
	preload("res://scripts/net/providers/provider_yougame.gd"),
	preload("res://scripts/net/providers/provider_direct.gd"),
	preload("res://scripts/net/providers/provider_local.gd"),
]

var link: NetLink
var provider: NetProvider
var _all: Array[NetProvider] = []


func _init(core: Object = null) -> void:
	link = NetLink.new(core)
	for script in PROVIDERS:
		var p: NetProvider = script.new()
		p.link = link
		_all.append(p)


func providers() -> Array[NetProvider]:
	return _all


func use(id: String) -> NetProvider:
	for p in _all:
		if p.id() == id and p != provider:
			if provider:
				provider.leave()
			provider = p
	return provider


func poll() -> void:
	if provider:
		provider.poll()


## The sentence for the middle of the screen while a game runs: "Waiting for Anna". Empty = nothing to say.
func game_message() -> String:
	return link.status().get("game", {}).get("message", "")
