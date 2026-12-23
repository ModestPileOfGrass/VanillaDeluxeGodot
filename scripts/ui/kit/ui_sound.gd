class_name UiSound
## Menu sounds, played from the ROM's own sound archive. Silent without a ROM and in headless runs.

const NAMES := {"cursor": "SE_SYS_CURSOR", "decide": "SE_SYS_DECIDE", "back": "SE_SYS_BACK", "open": "SE_SYS_WINDOW_OPEN",
	"close": "SE_SYS_WINDOW_CLOSE", "pause": "SE_SYS_PAUSE", "no": "SE_SYS_WARNING", "world": "SE_SYS_WORLD_CHG"}

static var player: Node
static var last := ""          # for tests
static var count := 0


## Creates the player once, below `parent`. Never in a headless run, so tests make no sound.
static func start(parent: Node) -> void:
	if DisplayServer.get_name() == "headless" or not RomStore.is_ready():
		return
	if player == null or not is_instance_valid(player):
		player = PortSound.new()
		player.process_mode = Node.PROCESS_MODE_ALWAYS
		parent.add_child(player)


static func play(name: String) -> void:
	last = name
	count += 1
	if player and is_instance_valid(player) and NAMES.has(name):
		player.play_se(NAMES[name])
