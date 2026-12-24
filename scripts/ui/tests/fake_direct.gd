class_name FakeDirect
extends FakeProvider
## Made-up friends without a service: two texts, as scripts/net/providers/provider_direct.gd has them. Nothing is sent.

var answered := false
var share := false            # minigames: several players at one PC. full: somebody else took the last seat
var text := ""                # the own invitation or answer
var now := {"own": "easy", "friend": "", "open": false, "friend_open": false, "port": 47653, "home": "192.168.0.5"}


func title() -> String: return "Direct"
func invitation(_place := 1) -> String: return text if is_host() else ""
func answer() -> String: return text if not is_host() else ""
func routers() -> Dictionary: return now
func find_text(t: String) -> String: return NetProviderDirect.find_text(t)


func can_share() -> bool: return share
func set_seats(count: int) -> void:
	ways["seats"] = count
	me().seats = count
	changed.emit()


func take_answer(t: String) -> bool:
	ways["answer"] = t
	answered = true
	return true


func opened(as_host := true) -> void:
	super(as_host)
	code = ""
