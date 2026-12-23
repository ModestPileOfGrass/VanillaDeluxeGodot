class_name SaveVault
## Save data on disk: one 8 KB DS save per mode, with export, import and one step of undo.
## Layout and checksum follow core/game (save_blocks.cpp, WriteBackupBlockToBothHalves): two halves of 4 KB, each
## block starts at block number * 0x80 with a 16 bit checksum and the text "Mario2d".

const SIZE := 0x2000
const HALF := 0x1000
const MAGIC := [0x4d, 0x61, 0x72, 0x69, 0x6f, 0x32, 0x64, 0x00]
const FILES := [[2, 584], [7, 584], [12, 584]]       # the three files: [block number, size]
const OTHERS := [[0, 244], [17, 20]]                 # minigame records, settings
const VERSION_FILE := 0x30303037

static var folder := "user://saves"


static func path(mode: String) -> String:
	return "%s/%s/nsmb.sav" % [folder, mode]


static func _read(p: String) -> PackedByteArray:
	return FileAccess.get_file_as_bytes(p) if FileAccess.file_exists(p) else PackedByteArray()


## Writes in two steps, so a crash or a full disk never leaves half a save.
static func _write(p: String, bytes: PackedByteArray) -> bool:
	DirAccess.make_dir_recursive_absolute(p.get_base_dir())
	var f := FileAccess.open(p + ".new", FileAccess.WRITE)
	if f == null:
		return false
	f.store_buffer(bytes)
	var fine := f.get_error() == OK
	f.close()
	return fine and DirAccess.rename_absolute(p + ".new", p) == OK


static func load_save(mode: String) -> PackedByteArray:
	return _read(path(mode))


static func store(mode: String, bytes: PackedByteArray) -> bool:
	return _write(path(mode), bytes)


static func blank() -> PackedByteArray:
	var b := PackedByteArray()
	b.resize(SIZE)
	b.fill(0xFF)   # an unused DS save chip
	return b


## Nothing played yet. The block with Sound Mode and Button Layout does not count: it is there as soon as they were chosen.
static func is_blank(b: PackedByteArray) -> bool:
	if b.count(0xFF) == b.size() or b.count(0) == b.size():
		return true
	if b.size() != SIZE:
		return false
	var rest := b.duplicate()
	for half in [0, HALF]:
		for i in range(half + 17 * 0x80, half + 18 * 0x80):
			rest[i] = 0xFF
	return rest.count(0xFF) == SIZE


static func has_undo(mode: String) -> bool:
	return FileAccess.file_exists(path(mode) + ".old")


## Replaces the save and keeps the one before it.
static func _swap_in(mode: String, bytes: PackedByteArray) -> bool:
	var now := load_save(mode)
	if not _write(path(mode) + ".old", now if now.size() > 0 else blank()):
		return false
	return store(mode, bytes)


## The actions below return a UiText key that says what happened.
static func undo(mode: String) -> String:
	if not has_undo(mode):
		return "save.empty"
	return "save.undone" if _swap_in(mode, _read(path(mode) + ".old")) else "save.write"


static func erase(mode: String) -> String:
	return "save.erased" if _swap_in(mode, blank()) else "save.write"


static func export_to(mode: String, target: String) -> String:
	var b := load_save(mode)
	if is_blank(b):
		return "save.empty"
	if target.get_extension() == "":
		target += ".sav"
	var f := FileAccess.open(target, FileAccess.WRITE)
	if f == null:
		return "save.write"
	f.store_buffer(b)
	return "save.exported" if f.get_error() == OK else "save.write"


static func import_from(mode: String, source: String) -> String:
	var b := _read(source)
	var r := read_foreign(b)
	if r.is_empty():
		return "save.bad" if find_start(b) < 0 else "save.broken"
	return "save.imported" if _swap_in(mode, r) else "save.write"


## Finds the 8 KB save inside a .sav of any size. Flash cards pad it and some programs add a tail, both are fine.
static func find_start(b: PackedByteArray) -> int:
	for k in FILES + OTHERS:
		if _magic_at(b, k[0] * 0x80) or _magic_at(b, HALF + k[0] * 0x80):
			return 0
	return -1


## A clean 8 KB save, or empty when no file block has a right checksum.
static func read_foreign(b: PackedByteArray) -> PackedByteArray:
	if find_start(b) < 0:
		return PackedByteArray()
	var out := b.slice(0, mini(b.size(), SIZE))
	out.resize(SIZE)
	for k in FILES:
		if not block(out, k[0], k[1]).is_empty():
			return out
	return PackedByteArray()


static func _magic_at(b: PackedByteArray, at: int) -> bool:
	return b.size() >= at + 10 and b.slice(at + 2, at + 10) == PackedByteArray(MAGIC)


static func checksum(data: PackedByteArray) -> int:
	var s := 0
	for m: int in MAGIC:
		s += m
	for v in data:
		s = (s << 1 & 0xfffe | s >> 15 & 1) ^ v
	return s & 0xffff


## One block, from the first half or else the second, as the game reads it. Empty when both are bad.
static func block(b: PackedByteArray, number: int, size: int) -> PackedByteArray:
	for half in [0, HALF]:
		var at: int = half + number * 0x80
		if at + 10 + size <= b.size() and _magic_at(b, at):
			var data := b.slice(at + 10, at + 10 + size)
			if checksum(data) == b.decode_u16(at):
				return data
	return PackedByteArray()


## Writes a block into both halves, as WriteBackupBlockToBothHalves does.
static func put_block(b: PackedByteArray, number: int, data: PackedByteArray) -> void:
	for half in [0, HALF]:
		var at: int = half + number * 0x80
		b.encode_u16(at, checksum(data))
		for i in 8:
			b[at + 2 + i] = MAGIC[i]
		for i in data.size():
			b[at + 10 + i] = data[i]


## An unused file, exactly as ResetSlotSaveBlock makes it.
static func empty_file() -> PackedByteArray:
	var d := PackedByteArray()
	d.resize(584)
	d.encode_u32(0, VERSION_FILE)
	d.encode_u32(0x0C, 5)                       # lives
	for world in 8:
		d[0x70 + world * 25] = 0xd0             # first course entry of each world
		d[0x138 + world * 30] = 0xd0            # first path of each world
	return d


## Changes one file of the three. The other two, the records and the settings stay. Undo brings the old save back.
static func _change_file(mode: String, number: int, data: PackedByteArray) -> bool:
	var b := load_save(mode)
	if b.size() != SIZE:
		return false
	put_block(b, FILES[number][0], data)
	return _swap_in(mode, b)


static func erase_file(mode: String, number: int) -> bool:
	return _change_file(mode, number, empty_file())


static func copy_file(mode: String, from: int, to: int) -> bool:
	var data := block(load_save(mode), FILES[from][0], FILES[from][1])
	return not data.is_empty() and _change_file(mode, to, data)


## One file as short text for the friend who plays it with us: runs of zeros packed, then base64 with - and _. The game program
## reads it (save_put_file in core/platform/host_save.cpp). "" for an unused file: both begin a new game.
static func file_text(mode: String, number: int) -> String:
	var d := block(load_save(mode), FILES[number][0], FILES[number][1])
	if d.size() != 584 or d.decode_u32(4) & 1 == 0:
		return ""
	var packed := PackedByteArray()
	var i := 0
	while i < d.size():
		packed.append(d[i])
		i += 1
		if packed[-1] != 0:
			continue
		var run := 1
		while i < d.size() and run < 255 and d[i] == 0:
			i += 1
			run += 1
		packed.append(run)
	return Marshalls.raw_to_base64(packed).replace("+", "-").replace("/", "_").trim_suffix("=").trim_suffix("=")


## The common game has saved: its first file becomes ours. An unused one is never taken.
static func take_file(mode: String, number: int, chip: PackedByteArray) -> bool:
	var d := block(chip, FILES[0][0], FILES[0][1])
	if d.size() != 584 or d.decode_u32(4) & 1 == 0:
		return false
	var b := load_save(mode)
	if b.size() != SIZE:
		b = blank()
	put_block(b, FILES[number][0], d)
	return store(mode, b)


## The three files for the menus: {used, world, lives, coins, score, stars (in hand), found (of 240), done, wall}
static func summary(b: PackedByteArray) -> Array[Dictionary]:
	var out: Array[Dictionary] = []
	for k in FILES:
		var d := block(b, k[0], k[1])
		if d.is_empty() or d.decode_u32(0) != VERSION_FILE or not d.decode_u32(4) & 1:
			out.append({"used": false})
			continue
		out.append({"used": true, "done": (d.decode_u32(8) & 0x20) != 0, "lives": d.decode_u32(0x0C), "coins": d.decode_u32(0x10),
			"score": d.decode_u32(0x14), "found": d.decode_u32(0x18), "stars": maxi(0, d.decode_u32(0x18) - d.decode_u32(0x1C)), "world": d.decode_u32(0x20) + 1,
			"wall": d.decode_u32(0x38)})
	return out
