extends Node
## Only in the packaged game (tools/package puts it there as the autoload VdReport). It writes a short log and, after a
## crash, a crash note that a player can send. Both leave out user names, computer names and folders.
##
##   user://reports/log.txt            this session
##   user://reports/log-before.txt     the session before
##   user://reports/crash-*.txt        crash notes, the newest 10

const FOLDER := "user://reports/"
const LOG := FOLDER + "log.txt"
const BEFORE := FOLDER + "log-before.txt"
const OPEN := FOLDER + "running.txt"
const CORE_LOG := "user://core/core.log"
const LOG_MAX := 256 * 1024
const KEEP := 10
const TAIL := 6000


## Receives everything the engine and the scripts print, from any thread.
class Sink extends Logger:
	var file: FileAccess
	var clean: Callable
	var lock := Mutex.new()
	var last := ""
	var again := 0
	var size := 0

	func add(text: String) -> void:
		text = clean.call(text.strip_edges())
		if text == "":
			return
		lock.lock()
		if file == null:
			pass
		elif text == last:
			again += 1
		elif size < LOG_MAX:
			if again > 0:
				file.store_line("          (%d more times)" % again)
			var line := "%8.2f  %s" % [Time.get_ticks_msec() / 1000.0, text]
			file.store_line(line)
			file.flush()
			size += line.length()
			last = text
			again = 0
		lock.unlock()

	func close() -> void:
		lock.lock()
		file = null
		lock.unlock()

	func _log_message(message: String, _error: bool) -> void:
		add(message)

	func _log_error(function: String, source: String, line: int, code: String, rationale: String, _editor: bool,
			kind: int, _traces: Array[ScriptBacktrace]) -> void:
		add("%s: %s (%s, %s:%d)" % ["WARNING" if kind == ERROR_TYPE_WARNING else "ERROR",
			rationale if rationale != "" else code, function, source.get_file(), line])


static var _private: Array[PackedStringArray] = []
static var _folders := RegEx.create_from_string("(?:[A-Za-z]:|[/\\\\])[/\\\\](?:[^/\\\\:*?\"<>|\\r\\n]+[/\\\\])+")

var version: String = ProjectSettings.get_setting("application/config/version", "?")
var title: String = ProjectSettings.get_setting("application/config/name", "")
var slow_frames := 0
var frames := 0
var unclean := false          # the session before did not end normally
var sink := Sink.new()


func _enter_tree() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	_learn_private_words()
	DirAccess.make_dir_recursive_absolute(FOLDER)
	unclean = FileAccess.file_exists(OPEN)
	if FileAccess.file_exists(LOG):
		DirAccess.rename_absolute(LOG, BEFORE)
	if unclean:
		_write_note("The game did not close normally the last time.", "log of that session:\n" + _tail(BEFORE))
	var mark := FileAccess.open(OPEN, FileAccess.WRITE)
	if mark:
		mark.close()
	sink.clean = _clean
	sink.file = FileAccess.open(LOG, FileAccess.WRITE)
	OS.add_logger(sink)
	for line in facts():
		sink.add(line)
	get_tree().node_added.connect(_node_added)
	get_window().title = "%s %s" % [title, version]


func _exit_tree() -> void:
	var by_force := not _empty_queue()
	sink.add("ended by force after %d s, waiting for jobs of the worker threads (shaders or scenery still being made)" % (LONGEST_END / 1000) if by_force else "closed normally after %d drawn frames, %d of them slow" % [frames, slow_frames])
	OS.remove_logger(sink)
	sink.close()
	DirAccess.remove_absolute(OPEN)
	if by_force:
		if ClassDB.class_exists(&"NsmbVkHook"): ClassDB.instantiate(&"NsmbVkHook").end_program(FORCED)
		OS.kill(OS.get_process_id())      # without the graphics library there is no own exit code, only the line above


## Godot 4.8 can wait forever at its end when jobs still stand in the queue of its worker threads (exit_languages_threads: a
## thread that falls asleep while one is queued is never counted). It happened when the game was closed while Deluxe was
## getting ready. Jobs are taken in order, so when this last one has run, the queue is empty. Saves are written already.
## At the very first start the graphics driver still translates shaders then, which nobody can stop and which is kept for the next
## start. It took 5 to 25 seconds on a busy PC. The window goes away at once, the player does not wait for it.
const LONGEST_END := 120000            # milliseconds
const FORCED := 77                     # exit code, so that no test takes a forced end for a good one
func _empty_queue() -> bool:
	var last := WorkerThreadPool.add_task(func() -> void: pass)
	var since := Time.get_ticks_msec()
	var hidden := false
	while not WorkerThreadPool.is_task_completed(last):
		if Time.get_ticks_msec() - since > LONGEST_END: return false
		if not hidden and Time.get_ticks_msec() - since > 60 and ClassDB.class_exists(&"NsmbVkHook"):
			hidden = true
			ClassDB.instantiate(&"NsmbVkHook").hide_windows()
		RenderingServer.force_sync()       # a thread that makes a mesh or a picture waits for this one
		OS.delay_msec(5)
	WorkerThreadPool.wait_for_task_completion(last)
	if Time.get_ticks_msec() - since > 300: sink.add("waited %d ms for jobs of the worker threads" % (Time.get_ticks_msec() - since))
	return true


func _process(delta: float) -> void:
	frames += 1
	if frames == 2:
		sink.add("first picture after %d ms" % Time.get_ticks_msec())
	if delta > 0.034 and frames > 120:
		slow_frames += 1


## What a bug report needs to know about the program and the PC.
func facts() -> PackedStringArray:
	var out := PackedStringArray()
	out.append("%s %s, engine %s" % [title, version, Engine.get_version_info().string])
	out.append("system: %s %s, %s" % [OS.get_name(), OS.get_version(), OS.get_locale()])
	out.append("processor: %s, %d threads" % [OS.get_processor_name(), OS.get_processor_count()])
	var memory := OS.get_memory_info()
	out.append("memory: %d MB, %d MB free" % [memory.physical / 1048576, memory.free / 1048576])
	if DisplayServer.get_name() != "headless":
		out.append("graphics: %s, %s" % [RenderingServer.get_video_adapter_name(), RenderingServer.get_video_adapter_api_version()])
		out.append("renderer: %s, %s" % [RenderingServer.get_current_rendering_driver_name(), RenderingServer.get_current_rendering_method()])
		out.append("screen: %s at %.1f Hz, scale %.2f, %d screens" % [DisplayServer.screen_get_size(),
			DisplayServer.screen_get_refresh_rate(), DisplayServer.screen_get_scale(), DisplayServer.get_screen_count()])
	out.append("sound: %s, %d Hz" % [AudioServer.get_driver_name(), AudioServer.get_mix_rate()])
	for file: String in [CoreNative.GAME, CoreNative.LIBRARY]:
		var f := FileAccess.open(CoreNative.file_path(file), FileAccess.READ)
		out.append("%s: %s" % [file, "%d bytes" % f.get_length() if f else "MISSING"])
	return out


## Everything a bug report of the player holds besides his own words. No names, no folders.
func for_report() -> String:
	var out := "\n".join(facts()) + "\n%d drawn frames, %d slow\n\nlog:\n%s\n\ngame log:\n%s" % [frames, slow_frames, _tail(LOG), _tail(CORE_LOG)]
	if unclean:
		out += "\n\nthe session before did not end normally:\n" + _tail(BEFORE)
	for file in DirAccess.get_files_at(FOLDER):
		if file.begins_with("crash-") and Time.get_unix_time_from_system() - FileAccess.get_modified_time(FOLDER + file) < 86400.0:
			out += "\n\n%s:\n%s" % [file, _tail(FOLDER + file)]
	return _clean(out).left(60000)


# ---------------------------------------------------------------- the running game
func _node_added(node: Node) -> void:
	if not node is CorePlayer:
		return
	node.started.connect(func() -> void: sink.add("game started"))
	node.stopped.connect(func(reason: String) -> void: sink.add("game did not start: " + reason))
	node.crashed.connect(_crashed.bind(node))
	node.tree_exiting.connect(func() -> void: sink.add("game closed after %d steps" % node.steps_done))


func _crashed(reason: String, node: CorePlayer) -> void:
	var why := reason.get_slice("\n\n", 0)
	sink.add("game crashed: " + why)
	var note := _write_note(why, "step %d, %d drawn frames, %d slow\n\nlog:\n%s\ngame log:\n%s" % [node.steps_done, frames,
		slow_frames, _tail(LOG), _tail(CORE_LOG)])
	if note != "":
		node.message.text += "\n\n" + tr("A crash note was saved: %s") % note.get_file()


func _write_note(why: String, details: String) -> String:
	var path := "%scrash-%s.txt" % [FOLDER, Time.get_datetime_string_from_system().replace(":", "").replace("T", "-")]
	var f := FileAccess.open(path, FileAccess.WRITE)
	if f == null:
		return ""
	f.store_line("Crash note of %s %s" % [title, version])
	f.store_line("Please send this file with a sentence about what you did just before. It holds no names and no folders.\n")
	f.store_line(_clean(why) + "\n")
	f.store_line("\n".join(facts()) + "\n")
	f.store_line(_clean(details))
	f.close()
	var notes := PackedStringArray()
	for file in DirAccess.get_files_at(FOLDER):
		if file.begins_with("crash-"):
			notes.append(file)
	notes.sort()
	for i in notes.size() - KEEP:
		DirAccess.remove_absolute(FOLDER + notes[i])
	return path


# ---------------------------------------------------------------- privacy
static func _learn_private_words() -> void:
	_private.clear()
	for entry: Array in [[OS.get_executable_path().get_base_dir(), "<game>"], [OS.get_user_data_dir(), "<user files>"],
			[OS.get_environment("APPDATA"), "<appdata>"], [OS.get_environment("USERPROFILE"), "<home>"],
			[OS.get_environment("HOME"), "<home>"]]:
		if entry[0].length() > 3:
			_private.append(PackedStringArray([entry[0].replace("\\", "/"), entry[1]]))
			_private.append(PackedStringArray([entry[0].replace("/", "\\"), entry[1]]))
	for key in ["USERNAME", "USER", "COMPUTERNAME", "USERDOMAIN"]:
		if OS.get_environment(key).length() > 2:
			_private.append(PackedStringArray([OS.get_environment(key), "<private>"]))


## The text without the player's folders, user name and computer name. Addresses inside the game (res://, user://) stay.
static func _clean(text: String) -> String:
	for pair in _private:
		text = text.replacen(pair[0], pair[1])
	text = text.replace("res://", "\u0001").replace("user://", "\u0002")
	text = _folders.sub(text, "<folder>/", true)
	return text.replace("\u0001", "res://").replace("\u0002", "user://")


static func _tail(path: String) -> String:
	var f := FileAccess.open(path, FileAccess.READ)
	if f == null:
		return "(none)"
	f.seek(maxi(0, f.get_length() - TAIL))
	return f.get_buffer(TAIL).get_string_from_utf8()
