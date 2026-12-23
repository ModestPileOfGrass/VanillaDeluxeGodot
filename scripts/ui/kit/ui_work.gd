class_name UiWork
## Work of the menus on other threads. The program must not close while one of them runs: a thread that makes a picture
## waits for the main thread to hand it to the graphics card, and the main thread waits for the thread for ever.

static var stop := false            # long work looks at this between its steps
static var _tasks: Array[int] = []


static func add(work: Callable) -> int:
	_tasks = _tasks.filter(func(id: int) -> bool: return not done(id))
	var id := WorkerThreadPool.add_task(work)
	_tasks.append(id)
	return id


static var _over := {}


## True when it has ended. Ended tasks are given back to the engine once.
static func done(id: int) -> bool:
	if _over.has(id):
		return true
	if not WorkerThreadPool.is_task_completed(id):
		return false
	WorkerThreadPool.wait_for_task_completion(id)
	_over[id] = true
	return true


## Waits for one task and does what it needs from this thread meanwhile.
static func finish(id: int) -> void:
	while not done(id):
		RenderingServer.force_sync()
		OS.delay_usec(500)


## Before the program closes.
static func finish_all() -> void:
	stop = true
	for id in _tasks:
		finish(id)
	_tasks.clear()
