class_name ClassicDraw
extends RefCounted
## Draws the Classic picture on the graphics card at any size, from the frame block of core/ext/host/classic_feed.h.
## Not an upscaled picture: every background and sprite is redrawn on its own in clean lines, the 3D is drawn from its
## polygons at full size, then all of it is put together with the rules of the DS.
##
##     var d := ClassicDraw.new()          # needs a RenderingDevice (Forward+ or Mobile), see available()
##     d.take(block, core)                 # a new game frame. core: NsmbCore, it keeps the pictures of the block (classic_since)
##     d.draw(0.5, Vector2i(1920, 1080))   # any moment between the last two frames, as often as wanted
##     rect.texture = d.texture
##
## Backgrounds and sprites are kept drawn. Only 16 x 16 blocks that changed are drawn again, so a picture between two game
## frames costs only the last step. Nothing here waits for a later frame: no added delay.

enum Look { PIXELS, SMOOTH, REDRAWN }

const DIR := "res://scripts/core/classic/shaders/"
const LAYER_WORDS := 32
const SPRITE_WORDS := 24
const MASK := 256
const POINT := 0
const LINEAR := 1
const REPEAT := 2
const REPEAT_POINT := 3
const NET_BLOCKS := 128        # blocks the network draws in one go. More at once: more memory (0.22 MB each)

var look := Look.SMOOTH
var softness := 0.35          # Smooth: how different two colours may be and still flow into each other
var edge_level := 0.35        # Smooth: colour difference that counts as an edge
# Sprites and blocks are small and their colours are mixed from few: with the values above every stray pixel becomes a patch
# with a hard rim (the Koopa) and every joint between bricks a deep groove. So only strong edges and the outline count there.
var sprite_softness := 0.5
var sprite_edge := 0.5
var antialias := 4            # samples per pixel for the 3D part: 1, 2, 4, 8
var net_strength := 1.0       # Redrawn: 0 = like Smooth
var max_scale := 12           # largest size the redrawn pictures are kept at: less memory when smaller
var hide_counters := false    # without the game's coins and time
var texture := Texture2DRD.new()
var size := Vector2i.ZERO
var rd: RenderingDevice

var _block := RID()
var _block_size := 0
var _head := PackedInt32Array()
var _layers := PackedInt32Array()
var _batches := PackedInt32Array()
var _clear := Color()
var _view := RID()
var _exact := RID()
var _has_exact := false
var _edge := Vector2.ZERO      # DS columns that show something
var _poly_view := RID()
var _pic := []                # 4 backgrounds, then the atlas: {src, out, rules, dirty, list, size, scale, look, set..}
var _buffer: Array[RID] = [RID(), RID(), RID(), RID(), RID()]     # their pixels as the core sent them, see _receive
var _buffer_dim: Array[Vector2i] = [Vector2i.ZERO, Vector2i.ZERO, Vector2i.ZERO, Vector2i.ZERO, Vector2i.ZERO]
var _new := [true, true, true, true, true]
var _turn := 0
var _far := [{}, {}, {}, {}]    # backgrounds in the distance, see _glide
var _far_bits := 0
var fine := 1                  # Pixels look: so many times finer is the finished picture, for the distance alone
var _fine := 1
var _blank := RID()
var _samplers: Array[RID] = []
var _shader := {}
var _pipe := {}
var _out := RID()
var _sprites := {}            # index -> {tex, fb}
var _poly := {}
var _sets := {}               # cached uniform sets of this size
var _sprite_kinds := 0
var _net := {}                # weights and work space, only while the Redrawn look is on
var _fresh := 0               # game frames for which the network works harder: a new place


static func available() -> bool:
	return RenderingServer.get_rendering_device() != null


func _init(device: RenderingDevice = null) -> void:
	rd = device if device else RenderingServer.get_rendering_device()
	for s in ["unpack", "pick", "smooth_rules", "smooth_draw", "net_pick", "net", "net_draw", "compose"]:
		_shader[s] = rd.shader_create_from_spirv((load(DIR + s + ".glsl") as RDShaderFile).get_spirv())
		_pipe[s] = rd.compute_pipeline_create(_shader[s])
	for s in ["poly", "sprite"]:
		_shader[s] = rd.shader_create_from_spirv((load(DIR + s + ".glsl") as RDShaderFile).get_spirv())
	for k in 4:
		var st := RDSamplerState.new()
		var f := RenderingDevice.SAMPLER_FILTER_LINEAR if k in [LINEAR, REPEAT, REPEAT_POINT] else RenderingDevice.SAMPLER_FILTER_NEAREST
		st.min_filter = f; st.mag_filter = f
		if k >= REPEAT:
			st.repeat_u = RenderingDevice.SAMPLER_REPEAT_MODE_REPEAT; st.repeat_v = RenderingDevice.SAMPLER_REPEAT_MODE_REPEAT
		_samplers.append(rd.sampler_create(st))
	_blank = _make_texture(Vector2i(1, 1), RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM, RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_TO_BIT)
	rd.texture_clear(_blank, Color(0, 0, 0, 0), 0, 1, 0, 1)
	_view = rd.uniform_buffer_create(48 + 16 * 16 + 48)
	_exact = rd.storage_buffer_create(256 * 192 * 4)
	_poly_view = rd.uniform_buffer_create(80 + 144 + 128)
	_pic.resize(5)


func free_all() -> void:
	texture.texture_rd_rid = RID()
	_drop_size()
	for p in _pic: _drop_picture(p)
	_drop_net()
	for r in [_block, _view, _exact, _poly_view, _blank] + _buffer:
		if r.is_valid(): rd.free_rid(r)
	for r in _samplers: rd.free_rid(r)
	for k in _shader: rd.free_rid(_shader[k])


# ---------------------------------------------------------------- a new game frame
## bytes: the block of classic_feed(). Returns false if it is not one.
func take(bytes: PackedByteArray, core: Object) -> bool:
	if bytes.size() < 256 or bytes.decode_u32(0) != 0x31534c43 or bytes.decode_u32(4) != 2:
		return false
	_receive(core.classic_since(_turn))
	_head = bytes.slice(0, 256).to_int32_array()
	var n := _head[2]
	_layers = bytes.slice(_head[8], _head[8] + 4 * LAYER_WORDS * 4).to_int32_array()
	bytes = _glide(bytes)
	_batches = bytes.slice(_head[33], _head[33] + _head[32] * 64).to_int32_array()
	_clear = Color(bytes.decode_float(160), bytes.decode_float(164), bytes.decode_float(168), bytes.decode_float(172))
	_sprite_kinds = 0
	for i in _head[9]:
		var at := _head[10] + i * SPRITE_WORDS * 4
		var flags := bytes.decode_s32(at + 40)
		_sprite_kinds |= MASK if flags & 8 else 1 << ((bytes.decode_s32(at + 44) & 3) | (4 if flags & 4 else 0))
	if n > _block_size:
		if _block.is_valid(): rd.free_rid(_block)
		_block_size = n + n / 2 + 65536 & ~15
		_block = rd.storage_buffer_create(_block_size)
		_sets.clear()
		for p in _pic:
			if p: p.sets = {}
	rd.buffer_update(_block, 0, n, bytes)
	_fill_poly_view(bytes)
	if size != Vector2i.ZERO: _redraw_pictures()
	return true


## The DS moves its distant backgrounds by whole pixels: 0, 1, 0, 1, 1 .. On its small screen nobody sees it, on a big one they
## stutter while the level glides. So they are drawn between the pixels: where the game itself knows the fraction, with that, else
## at the average of their last GLIDE places. The level, the figures and what the game does stay as they are.
const GLIDE := 8
const GLIDE_JUMP := 6.0          # more than this in one step is another place, not a movement
func _glide(bytes: PackedByteArray) -> PackedByteArray:
	_far_bits = 0
	for n in 4:
		var o := n * LAYER_WORDS
		var far: Dictionary = _far[n]
		# a picture that scrolls as a whole and slower than the level
		if _head[3] & 1 == 0 or _layers[o] == 0 or _layers[o + 1] <= 1 or _layers[o + 4] == 0 or _layers[o + 6] != 0 or _layers[o + 29] >= 4096:
			far.clear()
			continue
		_far_bits |= 1 << n
		var table := _layers[o + 13]
		var many := 192 if table else 1
		if far.get("many", 0) != many:
			var none := PackedFloat32Array(); none.resize(many)
			far.many = many; far.at = none; far.sum = none.duplicate(); far.by = none.duplicate(); far.next = 0; far.known = false; far.ring = []
			for i in GLIDE: far.ring.append(none.duplicate())
		if table == 0 and (_layers[o + 16] | _layers[o + 18]) & 4095: far.known = true
		if far.known: continue
		var at: PackedFloat32Array = far.at; var sum: PackedFloat32Array = far.sum; var by: PackedFloat32Array = far.by
		var ring: PackedFloat32Array = far.ring[far.next]
		for i in many:
			var p := table + i * 16
			var now := bytes.decode_float(p) if table else _layers[o + 16] / 4096.0
			var before := bytes.decode_float(p + 8) if table else _layers[o + 18] / 4096.0
			var step := now - before
			var last := by[i]
			if absf(step) > GLIDE_JUMP:
				at[i] = 0.0; sum[i] = 0.0; by[i] = 0.0; last = 0.0
				for r: PackedFloat32Array in far.ring: r[i] = 0.0
				ring[i] = 0.0
			else:
				at[i] += step
				sum[i] += at[i] - ring[i]
				ring[i] = at[i]
				by[i] = sum[i] / GLIDE - at[i]
			if table:
				bytes.encode_float(p, now + by[i])
				bytes.encode_float(p + 8, before + last)
			else:
				_layers[o + 16] = roundi((now + by[i]) * 4096.0)
				_layers[o + 18] = roundi((before + last) * 4096.0)
		far.at = at; far.sum = sum; far.by = by; far.ring[far.next] = ring
		far.next = (far.next + 1) % GLIDE
	return bytes


## Only the strips of 16 lines that changed come from the core.
func _receive(what: Dictionary) -> void:
	_turn = what.turn
	var piece: PackedInt32Array = what.new
	for i in piece.size() / 6:
		var o := i * 6
		var n := piece[o]
		var dim := Vector2i(piece[o + 1], piece[o + 2])
		if _buffer_dim[n] != dim:
			if _buffer[n].is_valid(): rd.free_rid(_buffer[n])
			_buffer[n] = rd.storage_buffer_create(dim.x * dim.y * 4)
			_buffer_dim[n] = dim
			if _pic[n]: _pic[n].sets = {}
		var bytes := dim.x * piece[o + 4] * 4
		rd.buffer_update(_buffer[n], dim.x * piece[o + 3] * 4, bytes, what.px if piece.size() == 6 else what.px.slice(piece[o + 5], piece[o + 5] + bytes))
		_new[n] = true


## Pixels look: the finished DS picture of the same frame (RGBA, 256 x 192). Where its alpha is 0 the parts are used, as
## at the sides. Empty = parts everywhere.
func use_exact(picture: PackedByteArray) -> void:
	_has_exact = picture.size() == 256 * 192 * 4
	if _has_exact: rd.buffer_update(_exact, 0, picture.size(), picture)


func _fill_poly_view(bytes: PackedByteArray) -> void:
	var u := PackedByteArray(); u.resize(80 + 144 + 128)
	u.encode_s32(32, _head[29] >> 2); u.encode_s32(36, _head[31] >> 2)
	var fog := _head[35]
	if fog:
		for k in 4: u.encode_float(48 + k * 4, bytes.decode_float(fog + (33 + k) * 4))
		u.encode_float(64, bytes.decode_float(fog + 37 * 4)); u.encode_float(68, bytes.decode_float(fog + 38 * 4))
		u.encode_float(72, bytes.decode_float(fog + 39 * 4)); u.encode_float(76, bytes.decode_float(fog + 40 * 4))
		for k in 33: u.encode_float(80 + k * 4, bytes.decode_float(fog + k * 4))
	if _head[36]:
		for k in 32: u.encode_u32(224 + k * 4, bytes.decode_u32(_head[36] + k * 4))
	rd.buffer_update(_poly_view, 32, u.size() - 32, u.slice(32))


## Changed blocks of the backgrounds and the atlas.
func _redraw_pictures() -> void:
	var k := size.y / 192.0
	for n in 5:
		var dim := Vector2i.ZERO
		var s := 1
		if n < 4:
			var o := n * LAYER_WORDS
			if _layers[o] == 0 or _layers[o + 1] <= 1: continue
			dim = Vector2i(_layers[o + 8], _layers[o + 9])
			var zoom := maxf(absf(_layers[o + 20]) / 256.0, 0.25)
			s = clampi(ceili(k / zoom - 0.01), 1, max_scale)
		else:
			dim = Vector2i(_head[12], _head[13])
			s = clampi(ceili(k - 0.01), 1, mini(max_scale, 8 if dim.y <= 512 else 4))
		if look == Look.PIXELS: s = 0
		var p = _pic[n]
		if p == null or p.dim != dim or p.scale != s or p.look != look:
			_drop_picture(p)
			p = _make_picture(dim, s)
			_fresh = 8
			_pic[n] = p
			_sets.clear()
		if not _new[n] and p.force == 0 and look != Look.REDRAWN: continue      # the same as in the last frame
		if _buffer_dim[n] != dim: continue                   # it comes with the next frame
		_new[n] = false
		_redraw(p, 0, _buffer[n])
		if look == Look.REDRAWN:
			for i in 3 if _fresh > 0 else 1: _run_net(p)
	_fresh -= 1
	if look != Look.REDRAWN: _drop_net()


func _make_picture(dim: Vector2i, s: int) -> Dictionary:
	var f := RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM
	var use := RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_STORAGE_BIT
	var blocks := dim / 16
	var p := {dim = dim, scale = s, blocks = blocks, sets = {}, force = 1, look = look,
		src = _make_texture(dim, f, use | RenderingDevice.TEXTURE_USAGE_CAN_COPY_FROM_BIT), dirty = rd.storage_buffer_create(blocks.x * blocks.y * 4)}
	if s > 0:
		p.rules = _make_texture(dim, RenderingDevice.DATA_FORMAT_R32_UINT, use)
		p.out = _make_texture(dim * s, f, use)
		p.list = rd.storage_buffer_create(blocks.x * blocks.y * 4)
		p.todo = rd.storage_buffer_create(blocks.x * blocks.y * 4)
		p.args = rd.storage_buffer_create(32, PackedByteArray(), RenderingDevice.STORAGE_BUFFER_USAGE_DISPATCH_INDIRECT)
		if look == Look.REDRAWN:
			p.net_list = rd.storage_buffer_create(NET_BLOCKS * 4)
			p.net_args = rd.storage_buffer_create(48, PackedByteArray(), RenderingDevice.STORAGE_BUFFER_USAGE_DISPATCH_INDIRECT)
	return p


func _drop_picture(p: Variant) -> void:
	if p == null: return
	for k in ["src", "dirty", "rules", "out", "list", "args", "todo", "net_args", "net_list"]:
		if p.has(k): rd.free_rid(p[k])


func _redraw(p: Dictionary, at: int, from: RID) -> void:
	if p.sets.is_empty():
		p.sets.unpack = _uniforms("unpack", [[0, from], [1, p.src, -1], [2, p.dirty]])
		if p.scale > 0:
			p.sets.pick = _uniforms("pick", [[0, p.dirty], [1, p.args], [2, p.list], [3, p.todo]])
			p.sets.rules = _uniforms("smooth_rules", [[0, p.src, POINT], [1, p.rules, -1], [2, p.list]])
			p.sets.draw = _uniforms("smooth_draw", [[0, p.src, POINT], [1, p.rules, POINT], [2, p.list], [3, p.out, -1]])
	if p.scale > 0:
		rd.buffer_update(p.args, 0, 32, PackedInt32Array([1, 0, 1, 0, p.scale * p.scale, 0, 1, 0]).to_byte_array())
	# One list per step: a picture that is written in one step and read in the next needs the change in between
	var c := rd.compute_list_begin()
	_dispatch(c, "unpack", p.sets.unpack, PackedInt32Array([at, p.dim.x, p.blocks.x, p.force]).to_byte_array(), p.blocks)
	p.force = 0
	if p.scale > 0:
		rd.compute_list_end(); c = rd.compute_list_begin()
		_dispatch(c, "pick", p.sets.pick, PackedInt32Array([p.blocks.x, p.blocks.y, 0, 0]).to_byte_array(), (p.blocks + Vector2i(7, 7)) / 8)
		rd.compute_list_end(); c = rd.compute_list_begin()
		var a := PackedInt32Array([p.dim.x, p.dim.y]).to_byte_array(); a.append_array(PackedFloat32Array([sprite_edge if p == _pic[4] else edge_level, 0]).to_byte_array())
		_bind(c, "smooth_rules", p.sets.rules, a)
		rd.compute_list_dispatch_indirect(c, p.args, 0)
		rd.compute_list_end(); c = rd.compute_list_begin()
		a = PackedInt32Array([p.dim.x, p.dim.y, p.scale]).to_byte_array(); a.append_array(PackedFloat32Array([sprite_softness if p == _pic[4] else softness]).to_byte_array())
		_bind(c, "smooth_draw", p.sets.draw, a)
		rd.compute_list_dispatch_indirect(c, p.args, 16)
	rd.compute_list_end()


## The network on up to NET_BLOCKS changed blocks of one picture.
func _run_net(p: Dictionary) -> void:
	if _net.is_empty():
		var w := ClassicNet.weights()
		_net.weights = rd.storage_buffer_create(w.size(), w)
		_net.light = rd.storage_buffer_create(NET_BLOCKS * 68 * 68 * 4)
		_net.features = rd.storage_buffer_create(NET_BLOCKS * 48 * 48 * 32 * 3)
	if not p.sets.has("net"):
		p.sets.net_pick = _uniforms("net_pick", [[0, p.todo], [1, p.net_args], [2, p.net_list]])
		p.sets.net = _uniforms("net", [[0, p.src, POINT], [1, p.net_list], [2, _net.weights], [3, _net.light], [4, _net.features]])
		p.sets.net_draw = _uniforms("net_draw", [[0, p.net_list], [1, _net.light], [2, p.out, -1]])
	rd.buffer_update(p.net_args, 0, 48, PackedInt32Array([25, 0, 1, 0, 36, 0, 1, 0, p.scale * p.scale, 0, 1, 0]).to_byte_array())
	var c := rd.compute_list_begin()
	_dispatch(c, "net_pick", p.sets.net_pick, PackedInt32Array([p.blocks.x, p.blocks.y, NET_BLOCKS, 0]).to_byte_array(), (p.blocks + Vector2i(7, 7)) / 8)
	rd.compute_list_end(); c = rd.compute_list_begin()
	rd.compute_list_bind_compute_pipeline(c, _pipe.net)
	rd.compute_list_bind_uniform_set(c, p.sets.net, 0)
	for round in 2:
		var side := 48 if round else 38
		if round == 0: _net_step(c, p, 0, side, 0, 0, 0)
		_net_step(c, p, 1, side, 0, 2, 0)                      # set 2 keeps the first layer for the last step
		for i in 5: _net_step(c, p, 2 if i == 4 else 10, side, 2 if i == 0 else (i + 1) % 2, i % 2, 40 + i * 580)
		_net_step(c, p, 3, side, 0, 0, 40 + 5 * 580)
	rd.compute_list_end(); c = rd.compute_list_begin()
	# Half for sprites and blocks: a Koopa is 14 pixels wide, and the full effect washes out what little it has.
	var a := PackedInt32Array([p.scale]).to_byte_array(); a.append_array(PackedFloat32Array([net_strength * (0.5 if p == _pic[4] else 1.0), 0, 0]).to_byte_array())
	_bind(c, "net_draw", p.sets.net_draw, a)
	rd.compute_list_dispatch_indirect(c, p.net_args, 32)
	rd.compute_list_end()


func _net_step(c: int, p: Dictionary, step: int, side: int, from: int, to: int, weights: int) -> void:
	rd.compute_list_set_push_constant(c, PackedInt32Array([p.dim.x, p.dim.y, step, side, from, to, weights, NET_BLOCKS]).to_byte_array(), 32)
	rd.compute_list_dispatch_indirect(c, p.net_args, 16 if side == 48 else 0)
	rd.compute_list_add_barrier(c)


func _drop_net() -> void:
	for k in _net: rd.free_rid(_net[k])
	_net = {}


# ---------------------------------------------------------------- one picture
## t: 0 = the game frame before the last, 1 = the last one. to: output pixels.
func draw(t: float, to: Vector2i) -> void:
	if _head.is_empty() or to.x < 1 or to.y < 1: return
	var finer := clampi(fine, 1, 6) if look == Look.PIXELS and to.x > 256 else 1
	if to != size or finer != _fine:
		_drop_size()
		size = to; _fine = finer
		_out = _make_texture(to * _fine, RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM, RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_STORAGE_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_FROM_BIT)
		if rd == RenderingServer.get_rendering_device(): texture.texture_rd_rid = _out
		_redraw_pictures()
	var k := to.y / 192.0
	var origin := _origin(to.x / k, t)
	# Everything in the level moves by whole output pixels, by one and the same number: no shimmer, no drifting apart.
	var cam := Vector2(lerpf(_head[18], _head[16], t), lerpf(_head[19], _head[17], t)) / 4096.0
	var zoom := lerpf(_head[21], _head[20], t) / 4096.0
	var level := _head[3] & 1 != 0 and zoom == 1.0
	var snap := Vector2.ZERO
	if level:
		var at := (cam - Vector2(origin, 0)) * k
		snap = at - (at + (Vector2(0.001, 0.001) if look == Look.PIXELS else Vector2(0.5, 0.5))).floor()   # the DS cuts the fraction off
	var drew_poly := _draw_poly(t, k, origin, Vector2.ZERO if look == Look.PIXELS else snap)
	_draw_sprites(t, k, origin, snap, cam, zoom)
	_compose(t, k, origin, snap, level, drew_poly)


## DS pixels left of the DS picture's corner, the rule of wide_origin() in core/hw/wide.h.
func _origin(width: float, t: float) -> float:
	var total := width - 256.0
	_edge = Vector2(-1e6, 1e6)
	if total <= 0.0: return total / 2.0
	var l := lerpf(_head[46], _head[44], t) / 4096.0; var r := lerpf(_head[47], _head[45], t) / 4096.0
	if look == Look.PIXELS: l = floorf(l); r = floorf(r)
	if l + r < total:
		_edge = Vector2(-l, 256.0 + r)
		return floorf((total - l - r) / 2.0) + l
	return clampf(total / 2.0, total - r, l)


func _draw_poly(t: float, k: float, origin: float, snap: Vector2) -> bool:
	if _head[32] == 0: return false
	var smooth := 1 if look == Look.PIXELS else antialias
	var samples: int = {1: RenderingDevice.TEXTURE_SAMPLES_1, 2: RenderingDevice.TEXTURE_SAMPLES_2, 4: RenderingDevice.TEXTURE_SAMPLES_4, 8: RenderingDevice.TEXTURE_SAMPLES_8}.get(smooth, RenderingDevice.TEXTURE_SAMPLES_4)
	if _poly.is_empty() or _poly.samples != samples:
		_drop_poly()
		_poly = {samples = samples, pipes = {}}
		var cf := RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM
		var df := RenderingDevice.DATA_FORMAT_D24_UNORM_S8_UINT
		if not rd.texture_is_format_supported_for_usage(df, RenderingDevice.TEXTURE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT): df = RenderingDevice.DATA_FORMAT_D32_SFLOAT_S8_UINT
		_poly.color = _make_texture(size, cf, RenderingDevice.TEXTURE_USAGE_COLOR_ATTACHMENT_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_FROM_BIT | RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT, samples)
		_poly.depth = _make_texture(size, df, RenderingDevice.TEXTURE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, samples)
		_poly.flat = _poly.color
		if samples != RenderingDevice.TEXTURE_SAMPLES_1:
			_poly.flat = _make_texture(size, cf, RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT | RenderingDevice.TEXTURE_USAGE_CAN_COPY_TO_BIT)
		_poly.fb = rd.framebuffer_create([_poly.color, _poly.depth])
		_poly.format = rd.framebuffer_get_format(_poly.fb)
		_sets.erase("compose"); _sets.erase("poly")
	if not _sets.has("poly"):
		var atlas = _pic[4]
		_sets.poly = _uniforms("poly", [[0, _block], [1, _poly_view, -2], [2, atlas.out if atlas.scale > 0 else atlas.src, LINEAR], [3, atlas.src, LINEAR]])
	rd.buffer_update(_poly_view, 0, 32, PackedFloat32Array([256.0 * k / size.x, 192.0 * k / size.y, ((128.0 + origin) * k + snap.x) * 2.0 / size.x - 1.0, (96.0 * k + snap.y) * 2.0 / size.y - 1.0,
		t, 1.0 if look == Look.PIXELS else 0.0, 0, 0]).to_byte_array())
	var l := rd.draw_list_begin(_poly.fb, RenderingDevice.DRAW_CLEAR_ALL, [Color(_clear.r * _clear.a, _clear.g * _clear.a, _clear.b * _clear.a, 1.0 - _clear.a)], 1.0, 0)
	var last := RID()
	var clipped := false
	for i in _head[32]:
		var o := i * 16
		var flags := _batches[o + 6]
		if flags & 512: continue  # GUESS: shadow volumes are not used by this game
		var pipe := _poly_pipe(i >= _head[34], flags, _batches[o + 9])
		if pipe != last:
			rd.draw_list_bind_render_pipeline(l, pipe)
			rd.draw_list_bind_uniform_set(l, _sets.poly, 0)
			last = pipe
		if flags & 128:
			var xy := _batches[o + 12]; var wh := _batches[o + 13]
			rd.draw_list_enable_scissor(l, Rect2(((xy << 16 >> 16) + origin) * k, (xy >> 16) * k, (wh & 0xffff) * k, (wh >> 16) * k))
			clipped = true
		elif clipped:
			rd.draw_list_disable_scissor(l)
			clipped = false
		var pc := PackedInt32Array([_batches[o], flags, _batches[o + 7], _batches[o + 8], _batches[o + 2], _batches[o + 3], _batches[o + 4], _batches[o + 5], _batches[o + 10], _batches[o + 11], 0, 0]).to_byte_array()
		if i < _head[34] and flags & 1 and _poly.samples != RenderingDevice.TEXTURE_SAMPLES_1: pc.encode_float(40, antialias)
		rd.draw_list_set_push_constant(l, pc, 48)
		rd.draw_list_draw(l, false, 1, _batches[o + 1])
	rd.draw_list_end()
	if _poly.flat != _poly.color: rd.texture_resolve_multisample(_poly.color, _poly.flat)
	return true


func _poly_pipe(soft: bool, flags: int, id: int) -> RID:
	var key := [soft, flags & (1 | 4 | 8), id if soft else 0]
	if _poly.pipes.has(key): return _poly.pipes[key]
	var ds := RDPipelineDepthStencilState.new()
	ds.enable_depth_test = true
	ds.enable_depth_write = not soft or flags & 8 != 0
	ds.depth_compare_operator = RenderingDevice.COMPARE_OP_LESS_OR_EQUAL if soft or flags & 4 else RenderingDevice.COMPARE_OP_LESS
	var bs := RDPipelineColorBlendState.new()
	var a := RDPipelineColorBlendStateAttachment.new()
	var ms := RDPipelineMultisampleState.new(); ms.sample_count = _poly.samples
	# The picture's alpha is what shines through: 1 = nothing there. So alpha to coverage can leave 0 behind.
	a.enable_blend = true
	a.src_color_blend_factor = RenderingDevice.BLEND_FACTOR_ONE; a.dst_color_blend_factor = RenderingDevice.BLEND_FACTOR_ZERO
	a.src_alpha_blend_factor = RenderingDevice.BLEND_FACTOR_ZERO; a.dst_alpha_blend_factor = RenderingDevice.BLEND_FACTOR_ZERO
	if soft or flags & 1 and _poly.samples == RenderingDevice.TEXTURE_SAMPLES_1:
		a.dst_color_blend_factor = RenderingDevice.BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; a.dst_alpha_blend_factor = RenderingDevice.BLEND_FACTOR_ONE_MINUS_SRC_ALPHA
	if soft:
		# The DS paints every polygon number only once per pixel
		ds.enable_stencil = true
		for side in ["front", "back"]:
			ds.set(side + "_op_compare", RenderingDevice.COMPARE_OP_NOT_EQUAL); ds.set(side + "_op_reference", id + 1)
			ds.set(side + "_op_compare_mask", 255); ds.set(side + "_op_write_mask", 255)
			ds.set(side + "_op_pass", RenderingDevice.STENCIL_OP_REPLACE)
	elif flags & 1:
		ms.enable_alpha_to_coverage = _poly.samples != RenderingDevice.TEXTURE_SAMPLES_1
	bs.attachments.append(a)
	var p := rd.render_pipeline_create(_shader.poly, _poly.format, RenderingDevice.INVALID_FORMAT_ID, RenderingDevice.RENDER_PRIMITIVE_TRIANGLES, RDPipelineRasterizationState.new(), ms, ds, bs)
	_poly.pipes[key] = p
	return p


static func _premultiplied(a: RDPipelineColorBlendStateAttachment) -> void:
	a.enable_blend = true
	a.src_color_blend_factor = RenderingDevice.BLEND_FACTOR_ONE; a.dst_color_blend_factor = RenderingDevice.BLEND_FACTOR_ONE_MINUS_SRC_ALPHA
	a.src_alpha_blend_factor = RenderingDevice.BLEND_FACTOR_ONE; a.dst_alpha_blend_factor = RenderingDevice.BLEND_FACTOR_ONE_MINUS_SRC_ALPHA


func _draw_sprites(t: float, k: float, origin: float, snap: Vector2, cam: Vector2, zoom: float) -> void:
	for pick in 9:
		if _sprite_kinds & 1 << pick == 0: continue
		if not _sprites.has(pick):
			var tex := _make_texture(size, RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM, RenderingDevice.TEXTURE_USAGE_COLOR_ATTACHMENT_BIT | RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT)
			_sprites[pick] = {tex = tex, fb = rd.framebuffer_create([tex])}
			_sets.erase("compose")
		if not _pipe.has("sprite"):
			var bs := RDPipelineColorBlendState.new(); var a := RDPipelineColorBlendStateAttachment.new(); _premultiplied(a); bs.attachments.append(a)
			_pipe.sprite = rd.render_pipeline_create(_shader.sprite, rd.framebuffer_get_format(_sprites[pick].fb), RenderingDevice.INVALID_FORMAT_ID, RenderingDevice.RENDER_PRIMITIVE_TRIANGLE_STRIPS, RDPipelineRasterizationState.new(), RDPipelineMultisampleState.new(), RDPipelineDepthStencilState.new(), bs)
		if not _sets.has("sprite"):
			var atlas = _pic[4]
			_sets.sprite = _uniforms("sprite", [[0, _block], [1, atlas.out if atlas.scale > 0 else atlas.src, LINEAR], [2, atlas.src, LINEAR]])
		var pc := PackedFloat32Array([2.0 / size.x, 2.0 / size.y, k, t, cam.x, cam.y, zoom, origin, snap.x, snap.y, 0, 0, _head[12], _head[13], 1.0 if look == Look.PIXELS else 0.0, 1.0 if hide_counters else 0.0]).to_byte_array()
		pc.encode_s32(40, _head[10] >> 2); pc.encode_s32(44, pick)
		var l := rd.draw_list_begin(_sprites[pick].fb, RenderingDevice.DRAW_CLEAR_ALL, [Color(0, 0, 0, 0)])
		rd.draw_list_bind_render_pipeline(l, _pipe.sprite)
		rd.draw_list_bind_uniform_set(l, _sets.sprite, 0)
		rd.draw_list_set_push_constant(l, pc, 64)
		rd.draw_list_draw(l, false, _head[9], 4)
		rd.draw_list_end()


func _compose(t: float, k: float, origin: float, snap: Vector2, level: bool, has_poly: bool) -> void:
	var u := PackedByteArray(); u.resize(48 + 16 * 16 + 48)
	var f := PackedFloat32Array([size.x, size.y, k, origin, t, 1.0 if look == Look.PIXELS else 0.0, 1.0 if size.x <= 256.0 * k + 1.0 else 0.0, _far_bits]).to_byte_array()
	for i in f.size(): u[i] = f[i]
	u.encode_s32(32, _head[11] >> 2); u.encode_u32(36, _head[4] & 0xffffffff)
	var aside := origin - (size.x / k - 256.0) / 2.0
	var exact := _far_bits == 0 and _has_exact and look == Look.PIXELS and absf(aside) < 0.01
	for i in 4: u.encode_float(320 + i * 4, [_edge.x, _edge.y, _head[48], 1.0 if exact else 0.0][i])
	for n in 4:
		var o := n * LAYER_WORDS
		var kind := 0
		if _layers[o]: kind = 2 if _layers[o + 1] != 1 else (1 if has_poly else 0)
		if kind == 2:
			var slide := (1.0 - _layers[o + 29] / 4096.0) * aside if _head[3] & 1 else 0.0
			var far := _far_bits >> n & 1 != 0
			if look == Look.PIXELS and not far: slide = roundf(slide)
			elif _layers[o + 4]: slide = roundf(slide * k) / k
			u.encode_float(304 + n * 4, slide)
			var pos := Vector2(lerpf(_layers[o + 18], _layers[o + 16], t), lerpf(_layers[o + 19], _layers[o + 17], t)) / 4096.0
			if _layers[o + 4]:  # not turned or zoomed: whole output pixels
				if look == Look.PIXELS and not far: pos = (pos + Vector2(0.001, 0.001)).floor()
				elif level and _layers[o + 6]: pos -= snap / k
				elif look != Look.PIXELS: pos = (((pos - Vector2(origin, 0)) * k + Vector2(0.5, 0.5)).floor()) / k + Vector2(origin, 0)
			u.encode_float(48 + n * 16, pos.x); u.encode_float(52 + n * 16, pos.y)
			u.encode_float(56 + n * 16, 1.0 / _layers[o + 8]); u.encode_float(60 + n * 16, 1.0 / _layers[o + 9])
			for m in 4: u.encode_float(112 + n * 16 + m * 4, lerpf(_layers[o + 24 + m], _layers[o + 20 + m], t) / 256.0)
		u.encode_s32(176 + n * 16, kind); u.encode_s32(180 + n * 16, _layers[o + 2]); u.encode_s32(184 + n * 16, _layers[o + 13] >> 2); u.encode_s32(188 + n * 16, _layers[o + 5])
		u.encode_s32(240 + n * 16, _layers[o + 8]); u.encode_s32(244 + n * 16, _layers[o + 9]); u.encode_s32(248 + n * 16, _layers[o + 14]); u.encode_s32(252 + n * 16, _layers[o + 15])
	u.encode_u32(336, _sprite_kinds); u.encode_u32(340, _fine)
	rd.buffer_update(_view, 0, u.size(), u)
	if not _sets.has("compose"):
		var drawn := []; var source := []; var spr := []
		for n in 4:
			var p = _pic[n]
			drawn.append(p.out if p and p.scale > 0 else _blank); source.append(p.src if p else _blank)
		for n in 9: spr.append(_sprites[n].tex if _sprites.has(n) else _blank)
		_sets.compose = _uniforms("compose", [[0, _block], [1, _view, -2], [2, drawn, REPEAT], [3, source, REPEAT], [4, _poly.flat if not _poly.is_empty() else _blank, POINT], [5, spr, POINT], [6, _out, -1], [7, _exact]])
	var c := rd.compute_list_begin()
	_dispatch(c, "compose", _sets.compose, PackedByteArray(), (size * _fine + Vector2i(7, 7)) / 8)
	rd.compute_list_end()


# ---------------------------------------------------------------- helpers
func _make_texture(dim: Vector2i, format: int, usage: int, samples := RenderingDevice.TEXTURE_SAMPLES_1) -> RID:
	var f := RDTextureFormat.new()
	f.width = dim.x; f.height = dim.y; f.format = format; f.usage_bits = usage; f.samples = samples
	return rd.texture_create(f, RDTextureView.new())


## parts: [binding, rid or list of rids, how]. how: none = storage buffer, -1 = image, -2 = uniform buffer, else the sampler.
func _uniforms(shader: String, parts: Array) -> RID:
	var list: Array[RDUniform] = []
	for p in parts:
		var u := RDUniform.new()
		u.binding = p[0]
		if p.size() == 2: u.uniform_type = RenderingDevice.UNIFORM_TYPE_STORAGE_BUFFER; u.add_id(p[1])
		elif p[2] == -1: u.uniform_type = RenderingDevice.UNIFORM_TYPE_IMAGE; u.add_id(p[1])
		elif p[2] == -2: u.uniform_type = RenderingDevice.UNIFORM_TYPE_UNIFORM_BUFFER; u.add_id(p[1])
		else:
			u.uniform_type = RenderingDevice.UNIFORM_TYPE_SAMPLER_WITH_TEXTURE
			for r in (p[1] if p[1] is Array else [p[1]]): u.add_id(_samplers[p[2]]); u.add_id(r)
		list.append(u)
	return rd.uniform_set_create(list, _shader[shader], 0)


func _bind(c: int, shader: String, uniforms: RID, push: PackedByteArray) -> void:
	rd.compute_list_bind_compute_pipeline(c, _pipe[shader])
	rd.compute_list_bind_uniform_set(c, uniforms, 0)
	if push.size(): rd.compute_list_set_push_constant(c, push, push.size())


func _dispatch(c: int, shader: String, uniforms: RID, push: PackedByteArray, groups: Vector2i) -> void:
	_bind(c, shader, uniforms, push)
	rd.compute_list_dispatch(c, groups.x, groups.y, 1)


func _drop_poly() -> void:
	if _poly.is_empty(): return
	if _poly.flat != _poly.color: rd.free_rid(_poly.flat)
	rd.free_rid(_poly.color); rd.free_rid(_poly.depth)
	_poly = {}


func _drop_size() -> void:
	texture.texture_rd_rid = RID()
	if _out.is_valid(): rd.free_rid(_out)
	_out = RID()
	for k in _sprites: rd.free_rid(_sprites[k].tex)
	_sprites.clear()
	_drop_poly()
	_sets.clear()
	size = Vector2i.ZERO
