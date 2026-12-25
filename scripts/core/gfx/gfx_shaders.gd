class_name GfxShaders
extends RefCounted
## Finished shaders that came with the program. The engine knows a finished shader by a fingerprint of its text, and the ones its
## export makes for our own shaders have another fingerprint than those of the running game. So the package brings what the game itself
## has made (data/shaders.zip, see tools/package) and lays it into the engine's store before the first shader is needed.
## On a graphics card with other abilities the fingerprints differ: then nothing fits, and the shaders are made as before.

const PACK := "res://data/shaders.zip"
const STORE := "user://shader_cache"

static var _done := false


static func lay_out() -> int:
	if _done or DisplayServer.get_name() == "headless" or not FileAccess.file_exists(PACK): return 0
	_done = true
	var zip := ZIPReader.new()
	if zip.open(PACK) != OK: return 0
	var n := 0
	for name in zip.get_files():
		if name.ends_with("/") or ".." in name: continue
		var to := STORE.path_join(name)
		if FileAccess.file_exists(to): continue
		DirAccess.make_dir_recursive_absolute(to.get_base_dir())
		var f := FileAccess.open(to, FileAccess.WRITE)
		if f == null: break      # a full disk or a folder that may not be written: the engine makes them itself
		f.store_buffer(zip.read_file(name))
		n += 1
	zip.close()
	return n


## The engine prepares every shader for ONE kind of edge smoothing, and it takes that from the project's settings, not from the picture it
## draws in. If the two differ, everything is prepared for nothing and made again while the picture stands still (0.1 to 3 s each time).
## So whoever changes the smoothing of the main picture says it here first. Nothing is saved.
static func prepare_for(msaa: Viewport.MSAA) -> void:
	const SETTING := "rendering/anti_aliasing/quality/msaa_3d"
	if int(ProjectSettings.get_setting(SETTING, 0)) != msaa: ProjectSettings.set_setting(SETTING, msaa)


## Tells when the engine's threads have FINISHED what they had to do, not only taken it. Small jobs look for each other: only when as many as
## there are threads are there AT THE SAME TIME is none of the threads still busy with a shader.
## They look for a moment only and let go again. A picture that needs a thread meanwhile would stand still as long as they hold on.
class Rest extends RefCounted:
	const LOOK := 25              # ms
	const PAUSE := 40             # ms between two looks
	const LONGEST := 60000        # ms, then something else keeps the threads busy: it does not wait any more
	var _task := -1
	var _met := [false]
	var _next := 0
	var _until := Time.get_ticks_msec() + LONGEST
	# First behind everything that waits in the slow queue, where the shaders are, on the threads that may do slow work. Then on all threads:
	# one that waits for the parts of its shader takes other work meanwhile, the parts themselves are made on the others.
	var _all_threads := false

	## Ask once per picture. It never waits.
	func is_there() -> bool:
		if _task >= 0:
			if not WorkerThreadPool.is_group_task_completed(_task): return false
			close()
			if _met[0] and _all_threads: return true
			_all_threads = _met[0]
			_next = 0 if _all_threads else Time.get_ticks_msec() + PAUSE
		if Time.get_ticks_msec() > _until: return true
		if Time.get_ticks_msec() >= _next: _look()
		return false

	func _look() -> void:
		var threads := OS.get_processor_count()
		var all := threads if _all_threads else int(clampf(threads * float(ProjectSettings.get_setting("threading/worker_pool/low_priority_thread_ratio", 0.3)), 1, maxi(1, threads - 1)))
		var here := [0]               # how many are there right now
		var met := [false]
		_met = met
		var lock := Mutex.new()
		var until := [0]
		_task = WorkerThreadPool.add_group_task(func(_i: int) -> void:
			lock.lock()
			if until[0] == 0: until[0] = Time.get_ticks_msec() + LOOK      # from the first one that is there
			here[0] += 1
			if here[0] >= all: met[0] = true
			lock.unlock()
			while not met[0] and Time.get_ticks_msec() < until[0]: OS.delay_msec(1)
			lock.lock()
			here[0] -= 1
			lock.unlock(), all, all, _all_threads)

	## The engine wants every job to be taken back. At most a moment.
	func close() -> void:
		if _task >= 0: WorkerThreadPool.wait_for_group_task_completion(_task)
		_task = -1

	func _notification(what: int) -> void:
		if what == NOTIFICATION_PREDELETE and _task >= 0: WorkerThreadPool.wait_for_group_task_completion(_task)
