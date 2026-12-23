class_name HdTheme
extends RefCounted
## Colours, sizes and materials of the Deluxe scenery. All numbers come from text files in themes/:
##   base.json            defaults and the common tiles
##   <tileset>.json       what the tiles of one ground tileset are, and its colours
##   style_<name>.json    an art direction: changes on top of both, in five parts that can be mixed (see PARTS)
## A value is found by its path, for example num("grass.drop"). Colours are written as "#rrggbb".

const DIR := "res://scripts/core/hd/world/themes/"
const SHADERS := "res://scripts/core/hd/world/shaders/"

var data := {}
var _materials := {}
static var low_detail := false  ## themes/detail_low.json on top of everything. Set it before a level is opened
static var _shared := {}


const PARTS := ["ground", "plants", "blocks", "hills", "sky"]
const DEFAULT := "golden"  # owner, 2026-12-22. First alternative: "natural"


## names: files without a style. style: one name for everything, or parts, for example "natural, sky=meadow, hills=clean".
## A style may start from another one: "from" in its file.
static func open(names: Array, style := DEFAULT) -> HdTheme:
	var t := HdTheme.new()
	for n in names:
		var chain := []
		while n != "":  # a tileset may start from another one
			var d := _read(n)
			chain.push_front(d)
			n = d.get("from", "")
		for d in chain: _mix(t.data, d)
	var chosen := {}
	for word in style.split(",", false):
		var w := word.strip_edges().split("=")
		for p in PARTS if w.size() == 1 else [w[0]]: chosen[p] = w[-1]
	for p in PARTS:
		var chain := []
		var n: String = chosen.get(p, DEFAULT)
		while n != "":
			var d := _read("style_" + n)
			chain.push_front(d.get(p, {}))
			n = d.get("from", "")
		for d in chain: _mix(t.data, d)
	# places under a roof or under water have their own light and air: "after", and "after_<sky style>" on top
	for k in ["after", "after_" + chosen.get("sky", DEFAULT)]:
		if t.data.get(k) is Dictionary: _mix(t.data, t.data[k])
	if low_detail:
		var had_finish: bool = t.get_at("materials.finish") != null
		_mix(t.data, _read("detail_low"))
		if not had_finish: t.data.materials.erase("finish")
	return t


static func styles() -> PackedStringArray:
	var out := PackedStringArray()
	for f in DirAccess.get_files_at(DIR):
		if f.begins_with("style_"): out.append(f.get_basename().trim_prefix("style_"))
	return out


static func _read(name: String) -> Dictionary:
	var text := FileAccess.get_file_as_string(DIR + name + ".json")
	var d = JSON.parse_string(text) if text != "" else null
	if d == null: push_error("theme %s cannot be read" % name)
	return d if d is Dictionary else {}


static func _mix(into: Dictionary, more: Dictionary) -> void:
	for k in more:
		if more[k] is Dictionary and into.get(k) is Dictionary: _mix(into[k], more[k])
		elif k == "things" and into.has(k): into[k] = into[k] + more[k]
		else: into[k] = more[k]


func get_at(path: String, otherwise = null) -> Variant:
	var d: Variant = data
	for k in path.split("."):
		if not d is Dictionary or not d.has(k): return otherwise
		d = d[k]
	return d


## A list, empty when there is none or a style switched it off with 0.
func list(path: String) -> Array:
	var x = get_at(path)
	return x if x is Array else []


func num(path: String, otherwise := 0.0) -> float:
	var x = get_at(path, otherwise)
	return float(x) if x is float or x is int or x is bool else otherwise   # some styles keep a list under the same name


func colour(path: String, otherwise := Color.MAGENTA) -> Color:
	var c = get_at(path)
	if c is String: return Color.html(c)
	if otherwise == Color.MAGENTA and OS.is_debug_build(): print("HD no colour ", path)
	return otherwise


## Material "name": shader <shader>.gdshader with the values under materials.<name>.
func material(name: String) -> Material:
	if _materials.has(name): return _materials[name]
	var d: Dictionary = get_at("materials." + name, {})
	var m := ShaderMaterial.new()
	m.shader = load(SHADERS + d.get("shader", name) + ".gdshader")
	if d.has("haze") and not d.has("haze_colour"): m.set_shader_parameter("haze_colour", colour("haze_of." + name, colour("haze")))
	var surface: Dictionary = get_at("surface", {})  # what the style does to all surfaces
	if not surface.is_empty() and "style.gdshaderinc" in m.shader.code:
		m.shader = _styled(m.shader)
		m.set_shader_parameter("style_noise", noise())
		for k in surface: m.set_shader_parameter("s_" + k, Color.html(surface[k]) if surface[k] is String else surface[k])
	for k in d:
		var x = d[k]
		if k == "shader": continue
		if x is String: x = Color.html(x)
		elif x is Array: x = Vector4(x[0], x[1], x[2] if x.size() > 2 else 0.0, x[3] if x.size() > 3 else 0.0)
		m.set_shader_parameter(k, x)
	m.set_shader_parameter("noise", noise())
	_materials[name] = m
	return m


static func _styled(from: Shader) -> Shader:
	if not _shared.has(from):
		var s := Shader.new()
		s.code = from.code.replace("shader_type spatial;", "shader_type spatial;\n#define STYLED").replace("#include \"", "#include \"" + SHADERS)
		_shared[from] = s
	return _shared[from]


## Shared picture for surface detail: r soft clouds, g cells (0 in the middle, 1 at the border), b fine grain, a cell number.
static func noise() -> Texture2D:
	if _shared.has("noise"): return _shared.noise
	var size := 256
	var n := FastNoiseLite.new()
	var layers := []
	n.noise_type = FastNoiseLite.TYPE_SIMPLEX_SMOOTH
	n.frequency = 0.02
	n.fractal_octaves = 4
	layers.append(n.get_seamless_image(size, size, false, false, 0.25))
	n.noise_type = FastNoiseLite.TYPE_CELLULAR
	n.fractal_type = FastNoiseLite.FRACTAL_NONE
	n.frequency = 0.05
	n.cellular_return_type = FastNoiseLite.RETURN_DISTANCE2_DIV
	layers.append(n.get_seamless_image(size, size, false, false, 0.25))
	n.noise_type = FastNoiseLite.TYPE_SIMPLEX
	n.fractal_type = FastNoiseLite.FRACTAL_FBM
	n.frequency = 0.16
	n.fractal_octaves = 3
	layers.append(n.get_seamless_image(size, size, false, false, 0.25))
	n.noise_type = FastNoiseLite.TYPE_CELLULAR
	n.fractal_type = FastNoiseLite.FRACTAL_NONE
	n.frequency = 0.05
	n.cellular_return_type = FastNoiseLite.RETURN_CELL_VALUE
	layers.append(n.get_seamless_image(size, size, false, false, 0.25))
	var px := PackedByteArray()
	px.resize(size * size * 4)
	for k in 4:
		var one: Image = layers[k]
		one.convert(Image.FORMAT_L8)
		var d := one.get_data()
		for i in size * size: px[i * 4 + k] = d[i]
	var img := Image.create_from_data(size, size, false, Image.FORMAT_RGBA8, px)
	img.generate_mipmaps()
	_shared.noise = ImageTexture.create_from_image(img)
	return _shared.noise
