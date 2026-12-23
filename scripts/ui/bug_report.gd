class_name BugReport
extends Node
## Sends a bug report that the player wrote and sent. Only then, never by itself. Without a connection it waits on the disk and
## goes out later. It holds the text, a picture of the game, the place in the game and the log, without names and folders.

const ADDRESS := "https://vanilla-deluxe-look.pages.dev/api/bug"
const FOLDER := "user://reports/"
const AGAIN := 60.0                 # seconds between two tries
const WAITING := 20                 # reports kept on the disk at most

var post := Callable()              # tests: gets the text of the report instead of the network, returns true when it arrived
var _http: HTTPRequest
var _file := ""                     # the one that is on its way
var _wait := 5.0


## The picture on the screen now, small. null when there is none.
static func picture(from: Viewport) -> Image:
	if DisplayServer.get_name() == "headless":
		return null
	var i := from.get_texture().get_image()
	if i == null or i.is_empty():
		return null
	i.convert(Image.FORMAT_RGB8)
	var w := mini(1280, i.get_width())
	i.resize(w, maxi(1, i.get_height() * w / i.get_width()), Image.INTERPOLATE_BILINEAR)
	return i


func send(text: String, shot: Image, place: String) -> void:
	var log := ""
	var kept := get_node_or_null("/root/VdReport")        # only in the packaged game
	if kept:
		log = kept.for_report()
	var r := {"id": "%08x%08x" % [randi(), randi()], "version": str(ProjectSettings.get_setting("application/config/version", "")), "text": text,
		"place": place, "log": log, "pic": Marshalls.raw_to_base64(shot.save_jpg_to_buffer(0.75)) if shot else ""}
	DirAccess.make_dir_recursive_absolute(FOLDER)
	var f := FileAccess.open("%sunsent-%d-%s.json" % [FOLDER, int(Time.get_unix_time_from_system()), r.id], FileAccess.WRITE)
	if f:
		f.store_string(JSON.stringify(r))
		f.close()
	_wait = 0.0


func waiting() -> PackedStringArray:
	var out := PackedStringArray()
	if not DirAccess.dir_exists_absolute(FOLDER):
		return out
	for n in DirAccess.get_files_at(FOLDER):
		if n.begins_with("unsent-"):
			out.append(n)
	out.sort()
	return out


func _process(delta: float) -> void:
	if _file != "":
		return
	_wait -= delta
	if _wait > 0.0:
		return
	_wait = AGAIN
	var list := waiting()
	for n in list.size() - WAITING:
		DirAccess.remove_absolute(FOLDER + list[n])
	if list.is_empty():
		return
	_file = FOLDER + list[-1]
	var body := FileAccess.get_file_as_string(_file)
	if post.is_valid():
		_done(0 if post.call(body) else 1, 200)
		return
	if DisplayServer.get_name() == "headless":            # tests never send anything
		_file = ""
		return
	if _http == null:
		_http = HTTPRequest.new()
		_http.timeout = 30.0
		_http.request_completed.connect(func(result: int, code: int, _h: PackedStringArray, _b: PackedByteArray) -> void: _done(result, code))
		add_child(_http)
	if _http.request(ADDRESS, ["Content-Type: application/json"], HTTPClient.METHOD_POST, body) != OK:
		_file = ""


func _done(result: int, code: int) -> void:
	if result == HTTPRequest.RESULT_SUCCESS and (code == 200 or code == 400 or code == 413):      # there, or never wanted
		DirAccess.remove_absolute(_file)
		_wait = 1.0
	_file = ""
