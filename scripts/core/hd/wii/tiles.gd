extends RefCounted
## Pictures of the common tiles out of the level files of the player's Wii U game: pieces of broken bricks, and the
## question block, brick and used block. Only what is asked for is cut out, nothing is kept on the disk.

const Packs := preload("packs.gd")
const Gx2 := preload("gx2_texture.gd")

const LEVEL := "course_res_pack/1-1.szs"        # beside the folder "actor"
const SET := "Pa0_jyotyu"
const CELL := 64                                # 60 for the tile and 2 around it
## name -> [file, column, row] in cells, or [file, frame] of a moving picture (128 x 128 each)
const NAMES := {
	"piece.0": ["Pa0_jyotyu", 7, 2], "piece.1": ["Pa0_jyotyu", 8, 2], "piece.2": ["Pa0_jyotyu", 9, 2],
	"used": ["Pa0_jyotyu", 18, 1],
}

var path := ""
var _sheets := {}
var _files := {}


## actor: the folder with the characters, as Library.folder_of() gives it.
static func open(actor: String) -> RefCounted:
	var t = new()
	t.path = actor.get_base_dir().path_join(LEVEL)
	return t if FileAccess.file_exists(t.path) else null


func has_image(n: String) -> bool: return NAMES.has(n)


func image(n: String, _pal := "") -> Image:
	var at: Array = NAMES[n]
	var s := sheet(at[0])
	return s.get_region(Rect2i(at[1] * CELL, at[2] * CELL, CELL, CELL)) if s else null


## A whole picture file of the tile set, null if it is not there.
func sheet(n: String) -> Image:
	if _sheets.has(n): return _sheets[n]
	_sheets[n] = null
	if _files.is_empty():
		var all := Packs.files(Packs.unpack(FileAccess.get_file_as_bytes(path)))
		if all.has(SET): _files = Packs.files(Packs.unpack(all[SET]))
	var d: PackedByteArray = _files.get("BG_tex/%s.gtx" % n, PackedByteArray())
	if d.size() < 64 or d.slice(0, 4).get_string_from_ascii() != "Gfx2": return null
	var o := _u(d, 4); var s := -1
	while o + 32 <= d.size():                    # blocks: 11 describes the picture, 12 holds it
		var head := _u(d, o + 4); var kind := _u(d, o + 16)
		if head < 32: break
		if kind == 11: s = o + head
		elif kind == 12 and s >= 0:
			_sheets[n] = Gx2.decode(d, o + head, _u(d, s + 4), _u(d, s + 8), _u(d, s + 60), _u(d, s + 20), _u(d, s + 48), _u(d, s + 52), d.slice(s + 0x84, s + 0x88))
			break
		o += head + _u(d, o + 20)
	return _sheets[n]


static func _u(d: PackedByteArray, o: int) -> int: return d[o] << 24 | d[o + 1] << 16 | d[o + 2] << 8 | d[o + 3]
