extends RefCounted
## Talks to the YouGame app, which starts the game and holds the player's account. Requests go out as lines on stdout,
## "yg {"id":1,"type":"hello"}", answers and news come in on stdin as "yg {"re":1,"ok":true,"result":{}}" and
## "yg {"push":{}}" (YouGame SDK, "Native builds"). The game never sees the account's password or token.

signal pushed(what: Dictionary)
signal quit_asked

var _next := 1
var _waiting := {}          # id -> Callable(ok: bool, result: Variant)
var _lines: Array[String] = []
var _lock := Mutex.new()
var _reader: Thread


## Started by the YouGame app?
func present() -> bool:
	return OS.get_environment("YOUGAME_STDIO") == "1"


func game() -> String:
	return OS.get_environment("YOUGAME_GAME")


func request(type: String, body: Dictionary, done: Callable) -> void:
	if not _reader:
		_reader = Thread.new()
		_reader.start(_read)
	var ask := body.duplicate()
	ask["id"] = _next
	ask["type"] = type
	_waiting[_next] = done
	_next += 1
	send_line("yg " + JSON.stringify(ask))


## Tests replace this
func send_line(line: String) -> void:
	print(line)


func _read() -> void:
	while true:
		var line := OS.read_string_from_stdin(1 << 20)
		if line == "":
			return            # the app closed the pipe
		_lock.lock()
		_lines.append_array(line.split("\n", false))
		_lock.unlock()


## Once per frame
func poll() -> void:
	_lock.lock()
	var now := _lines
	_lines = []
	_lock.unlock()
	for line in now:
		take_line(line.strip_edges())


func take_line(line: String) -> void:
	if line == "embed quit":
		quit_asked.emit()
	if not line.begins_with("yg "):
		return
	var json := JSON.new()
	if json.parse(line.substr(3)) != OK or not json.data is Dictionary:
		return
	var m: Dictionary = json.data
	if m.has("push") and m.push is Dictionary:
		pushed.emit(m.push)
	elif m.has("re") and _waiting.has(int(m.re)):
		var done: Callable = _waiting[int(m.re)]
		_waiting.erase(int(m.re))
		done.call(m.get("ok", false) == true, m.get("result") if m.get("ok", false) else m.get("error", ""))
