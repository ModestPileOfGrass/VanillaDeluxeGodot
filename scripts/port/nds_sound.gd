class_name PortSound
extends Node
## Sonido del juego original sacado de la ROM del jugador (`sound_data.sdat`): secuencias SSEQ
## (música) y SSAR (efectos), bancos SBNK e instrumentos con las muestras de los SWAR (PCM8, PCM16
## e IMA-ADPCM), más los canales PSG (onda cuadrada) y de ruido del DS.
## El secuenciador sigue el del DS: ~191,76 actualizaciones por segundo, tempo en negras por minuto
## con 48 pasos por negra, envolventes ADSR y volúmenes con la tabla de decibelios del sistema.
## Cada nota suena con un AudioStreamPlayer (la mezcla la hace Godot).

const SDAT := "/sound_data.sdat"
const FRAME := 64.0 * 2728.0 / 33513982.0   # periodo del secuenciador del DS (≈ 5,2 ms)
const VOICES := 24

## "mario" or "luigi", for the voices. It is here and not in PortMarioView (which passes it on), because that class loads
## the whole older port, more than a second at every start.
static var character := OS.get_environment("PLAYER") if OS.get_environment("PLAYER") != "" else "mario"
static var _d := PackedByteArray()
static var _ok := false
static var _seq_names := {}      # nombre -> índice
static var _sar_names := {}      # nombre -> [archivo, índice]
static var _wave_cache := {}     # "swar:swav" -> {stream, base_rate}
static var _bank_cache := {}
static var _psg_cache := {}

var _players: Array[AudioStreamPlayer] = []
var _voices := []                # estado por jugador
var _seqs := []                  # secuencias en curso
var _acc := 0.0
var _bgm: Dictionary = {}
var master_db := 0.0
## Volumen de Options (música y efectos por separado), en dB; lo pone PortGame.
static var music_db := 0.0
static var sfx_db := 0.0
var _last_pf := -1
static var instance: PortSound
## Golpes de la música ("¡bah!"): la secuencia del nivel pone su variable 2 a >0 y los Goombas dan
## un saltito (Goomba::updateMusicEvents en NSMB-Code-Reference; bgmVariables[2] medido en melonDS).
static var bgm_beat := 0
static var bgm_beat_frame := -100


static func se(name: String) -> void:
	if instance and is_instance_valid(instance):
		instance.play_se(name)


## Efecto de Mario vs Luigi / MMIM si el jugador tiene sus recursos; si no, el del DS.
static func mod_se(name: String, fallback := "") -> void:
	if not (instance and is_instance_valid(instance)):
		return
	var st := PortModAssets.sfx(name)
	if st == null:
		if fallback != "":
			instance.play_se(fallback)
		return
	if OS.get_environment("SELOG") != "":
		print("SE ", Engine.get_physics_frames(), " mod:", name)
	var p := AudioStreamPlayer.new()
	p.stream = st
	p.volume_db = instance.master_db + MOD_DB + sfx_db
	instance.add_child(p)
	p.finished.connect(p.queue_free)
	p.play()


const MOD_DB := -8.0  # a oído, para que no tapen a los del DS


## Efecto que solo existe en NSMB Wii (`wii_name`), tocado con la prioridad y el reproductor del efecto
## de DS `carrier`; si no están los archivos del Wii suena el de DS.
static func wii_se(wii_name: String, carrier: String) -> void:
	PortWiiSound.override[carrier] = wii_name
	se(carrier)
	PortWiiSound.override.erase(carrier)


## Nombre de la secuencia número `idx` del sound_data ("" si no existe).
static func seq_name(idx: int) -> String:
	if not ensure_loaded():
		return ""
	for k in _seq_names:
		if _seq_names[k] == idx:
			return k
	return ""


static func bgm(name: String) -> void:
	if instance and is_instance_valid(instance):
		instance.play_bgm(name)

const DB_TABLE := [-32768, -722, -721, -651, -601, -562, -530, -503, -480, -460, -442, -425, -410, -396, -383, -371,
	-360, -349, -339, -330, -321, -313, -305, -297, -289, -282, -276, -269, -263, -257, -251, -245,
	-239, -234, -229, -224, -219, -214, -210, -205, -201, -196, -192, -188, -184, -180, -176, -173,
	-169, -165, -162, -158, -155, -152, -149, -145, -142, -139, -136, -133, -130, -127, -125, -122,
	-119, -116, -114, -111, -109, -106, -103, -101, -99, -96, -94, -91, -89, -87, -85, -82,
	-80, -78, -76, -74, -72, -70, -68, -66, -64, -62, -60, -58, -56, -54, -52, -50,
	-49, -47, -45, -43, -42, -40, -38, -36, -35, -33, -31, -30, -28, -27, -25, -23,
	-22, -20, -19, -17, -16, -14, -13, -11, -10, -8, -7, -6, -4, -3, -1, 0]
const ATTACK_LUT := [0x00, 0x01, 0x05, 0x0E, 0x1A, 0x26, 0x33, 0x3F, 0x49, 0x54, 0x5C, 0x64, 0x6D, 0x74, 0x7B, 0x7F, 0x84, 0x89, 0x8F]
const ADPCM_INDEX := [-1, -1, -1, -1, 2, 4, 6, 8]
const ADPCM_STEP := [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80,
	88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
	876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
	5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086,
	29794, 32767]


# --- Lectura del SDAT -------------------------------------------------------------------------

static func _u8(o: int) -> int: return _d[o]
static func _u16(o: int) -> int: return _d[o] | (_d[o + 1] << 8)
static func _u32(o: int) -> int: return _d[o] | (_d[o + 1] << 8) | (_d[o + 2] << 16) | (_d[o + 3] << 24)
static func _s16(o: int) -> int:
	var v := _u16(o)
	return v - 65536 if v >= 32768 else v


static func ensure_loaded() -> bool:
	if _ok:
		return true
	_d = RomStore.get_file(SDAT)
	if _d.size() < 0x40:
		return false
	var symb := _u32(0x10)
	if symb != 0:
		var o := symb + _u32(symb + 8)
		for i in _u32(o):
			var so := _u32(o + 4 + i * 4)
			if so:
				_seq_names[_str(symb + so)] = i
		var oa := symb + _u32(symb + 12)
		for i in _u32(oa):
			var sub := _u32(oa + 4 + i * 8 + 4)
			if sub == 0:
				continue
			for j in _u32(symb + sub):
				var s2 := _u32(symb + sub + 4 + j * 4)
				if s2:
					_sar_names[_str(symb + s2)] = [i, j]
	_ok = true
	return true


static func _str(o: int) -> String:
	var e := o
	while e < _d.size() and _d[e] != 0:
		e += 1
	return _d.slice(o, e).get_string_from_ascii()


static func _info(rec: int, i: int) -> int:
	var info := _u32(0x18)
	var o := info + _u32(info + 8 + rec * 4)
	if i >= _u32(o):
		return -1
	var e := _u32(o + 4 + i * 4)
	return info + e if e else -1


static func _file(fid: int) -> int:
	var fat := _u32(0x20)
	return _u32(fat + 12 + fid * 16)


# --- Muestras -------------------------------------------------------------------------------

static func _wave(swar_id: int, swav: int) -> Dictionary:
	var key := "%d:%d" % [swar_id, swav]
	if _wave_cache.has(key):
		return _wave_cache[key]
	var info := _info(3, swar_id)
	var res := {}
	if info >= 0:
		var f := _file(_u16(info))
		if swav < _u32(f + 0x38):
			var o := f + _u32(f + 0x3C + swav * 4)
			var typ := _u8(o)
			var loop := _u8(o + 1)
			var timer := _u16(o + 4)
			var rate := int(round(16756991.0 / float(timer))) if timer > 0 else _u16(o + 2)
			var loop_ofs := _u16(o + 6)
			var nonloop := _u32(o + 8)
			var data := o + 12
			var words := loop_ofs + nonloop
			var pcm := PackedByteArray()
			var loop_begin := 0
			match typ:
				0:
					pcm.resize(words * 4 * 2)
					for k in words * 4:
						var v := _u8(data + k)
						v = v - 256 if v >= 128 else v
						pcm.encode_s16(k * 2, v << 8)
					loop_begin = loop_ofs * 4
				1:
					pcm = _d.slice(data, data + words * 4)
					loop_begin = loop_ofs * 2
				_:
					var s := _s16(data)
					var idx := clampi(_u8(data + 2), 0, 88)
					var n := (words - 1) * 8
					pcm.resize(n * 2)
					for k in n:
						var b := _u8(data + 4 + k / 2)
						var nib := (b >> 4) if (k & 1) else (b & 15)
						var step: int = ADPCM_STEP[idx]
						var diff := step >> 3
						if nib & 1: diff += step >> 2
						if nib & 2: diff += step >> 1
						if nib & 4: diff += step
						s = clampi(s - diff if nib & 8 else s + diff, -32768, 32767)
						idx = clampi(idx + ADPCM_INDEX[nib & 7], 0, 88)
						pcm.encode_s16(k * 2, s)
					loop_begin = maxi(0, (loop_ofs - 1) * 8)
			var st := AudioStreamWAV.new()
			st.format = AudioStreamWAV.FORMAT_16_BITS
			st.mix_rate = rate
			st.data = pcm
			var total := pcm.size() / 2
			if loop and total > loop_begin + 1:
				st.loop_mode = AudioStreamWAV.LOOP_FORWARD
				st.loop_begin = loop_begin
				st.loop_end = total
			res = {"stream": st, "rate": float(rate)}
	if info >= 0 and not res.is_empty():
		res["src"] = _file(_u16(info)) + _u32(_file(_u16(info)) + 0x3C + swav * 4)
	_wave_cache[key] = res
	return res


## Canales PSG (onda cuadrada, 8 pasos por ciclo, como el hardware) y de ruido (LFSR de 15 bits).
const PSG_HOLD := 32
const OUTPUT_DB := -4.7

static func _psg(duty: int) -> Dictionary:
	if _psg_cache.has(duty):
		return _psg_cache[duty]
	var pcm := PackedByteArray()
	var st := AudioStreamWAV.new()
	st.format = AudioStreamWAV.FORMAT_16_BITS
	if duty < 0:
		var n := 32767
		pcm.resize(n * 2)
		var x := 0x7FFF
		for k in n:
			var bit := x & 1
			x >>= 1
			if bit:
				x ^= 0x6000
			pcm.encode_s16(k * 2, -0x7FFF if bit else 0x7FFF)
		st.mix_rate = 2093  # 16,76 MHz / 8006
	else:
		# El SPU no interpola: cada paso del ciclo de 8 se repite 32 veces para que el remuestreo
		# de Godot conserve los flancos rectos (si no, la onda cuadrada sale redondeada y sorda).
		pcm.resize(8 * PSG_HOLD * 2)
		for k in 8 * PSG_HOLD:
			pcm.encode_s16(k * 2, 0x7FFF if k / PSG_HOLD <= duty else -0x7FFF)
		st.mix_rate = 2093 * PSG_HOLD  # 8 pasos por ciclo -> 261,6 Hz (Do central) en la nota base
	st.data = pcm
	st.loop_mode = AudioStreamWAV.LOOP_FORWARD
	st.loop_begin = 0
	st.loop_end = pcm.size() / 2
	var res := {"stream": st, "rate": float(st.mix_rate)}
	_psg_cache[duty] = res
	return res


static var _oct_cache := {}


static func _octave(w: Dictionary, oct: int) -> AudioStreamWAV:
	if oct == 0:
		return w.stream
	var key := [w.stream.get_instance_id(), oct]
	if not _oct_cache.has(key):
		var st: AudioStreamWAV = w.stream.duplicate()
		st.mix_rate = int(w.stream.mix_rate * pow(2.0, oct))
		_oct_cache[key] = st
	return _oct_cache[key]


# --- Bancos ---------------------------------------------------------------------------------

static func _bank(bank_id: int) -> Dictionary:
	if _bank_cache.has(bank_id):
		return _bank_cache[bank_id]
	var info := _info(2, bank_id)
	var bank := {"instr": {}, "wars": []}
	if info >= 0:
		var f := _file(_u16(info))
		for k in 4:
			bank.wars.append(_s16(info + 4 + k * 2))
		var n := _u32(f + 0x38)
		for i in n:
			var rec := f + 0x3C + i * 4
			var typ := _u8(rec)
			var off := f + _u16(rec + 1)
			if typ == 0:
				continue
			bank.instr[i] = _read_instr(typ, off, bank.wars)
	_bank_cache[bank_id] = bank
	return bank


static func _region(typ: int, o: int, wars: Array) -> Dictionary:
	var r := {"type": typ, "note": _u8(o + 4), "a": _u8(o + 5), "d": _u8(o + 6), "s": _u8(o + 7), "r": _u8(o + 8), "pan": _u8(o + 9)}
	if typ == 1:
		var war: int = wars[_u16(o + 2)] if _u16(o + 2) < wars.size() else -1
		r.wave = _wave(war, _u16(o)) if war >= 0 else {}
	elif typ == 2:
		r.wave = _psg(_u16(o))
	elif typ == 3:
		r.wave = _psg(-1)
	return r


static func _read_instr(typ: int, o: int, wars: Array) -> Dictionary:
	if typ < 16:
		return {"kind": "single", "r": _region(typ, o, wars)}
	if typ == 16:
		var lo := _u8(o)
		var hi := _u8(o + 1)
		var regs := {}
		for k in hi - lo + 1:
			var ro := o + 2 + k * 12
			regs[lo + k] = _region(_u16(ro), ro + 2, wars)
		return {"kind": "drum", "regs": regs}
	var keys := []
	for k in 8:
		if _u8(o + k):
			keys.append(_u8(o + k))
	var parts := []
	for k in keys.size():
		var ro := o + 8 + k * 12
		parts.append([keys[k], _region(_u16(ro), ro + 2, wars)])
	return {"kind": "split", "parts": parts}


static func _pick(ins: Dictionary, key: int) -> Dictionary:
	match ins.kind:
		"single":
			return ins.r
		"drum":
			return ins.regs.get(key, {})
		_:
			for p in ins.parts:
				if key <= p[0]:
					return p[1]
			return ins.parts[-1][1] if not ins.parts.is_empty() else {}


# --- Reproducción ---------------------------------------------------------------------------

func _ready() -> void:
	process_physics_priority = -100
	instance = self
	ensure_loaded()
	for i in VOICES:
		var p := AudioStreamPlayer.new()
		# Panorámica del DS: un bus con panner por voz.
		var bus := "NdsVoice%d" % i
		if AudioServer.get_bus_index(bus) < 0:
			AudioServer.add_bus()
			var bi := AudioServer.bus_count - 1
			AudioServer.set_bus_name(bi, bus)
			AudioServer.set_bus_send(bi, "Master")
			AudioServer.add_bus_effect(bi, AudioEffectPanner.new())
		p.bus = bus
		add_child(p)
		_players.append(p)
		_voices.append({"on": false})


func play_bgm(name: String) -> void:
	stop_bgm(false)
	_bgm = _start_seq_by_name(name, true)


## Como en el original (trazas del SPU al tocar la meta): la música no se corta en seco,
## sus canales se liberan en unos 11 fotogramas.
const BGM_STOP_RELEASE := 2400

func stop_bgm(fade := true) -> void:
	if _bgm.is_empty():
		return
	if fade:
		_bgm.done = true
		for v in _voices:
			if v.on and is_same(v.seq, _bgm):
				v.phase = 3
				v.held = false
				v.release = maxi(int(v.release), BGM_STOP_RELEASE)
		_seqs.erase(_bgm)
	else:
		_stop_seq(_bgm)
	_bgm = {}


## Detiene un efecto con liberación (como el juego), no con un corte.
func stop_se(name: String) -> void:
	for sq in _seqs.duplicate():
		if sq.get("name", "") == name:
			sq.done = true
			for v in _voices:
				if v.on and is_same(v.seq, sq):
					v.phase = 3
					v.held = false
			_seqs.erase(sq)


func play_se(name: String) -> void:
	# voces: con Luigi, su versión (SE_VOC_MA_… → SE_VOC_LU_…) si existe
	if character == "luigi" and name.begins_with("SE_VOC_MA_") and ensure_loaded():
		var lu := "SE_VOC_LU_" + name.substr(10)
		if _sar_names.has(lu):
			name = lu
	if not ensure_loaded() or not _sar_names.has(name):
		return
	if OS.get_environment("SELOG") != "":
		print("SE ", Engine.get_physics_frames(), " ", name)
	play_se_at(_sar_names[name], name)


## Efecto por (archivo SSAR, índice), también los que no tienen nombre en el SDAT.
func play_se_at(a: Array, name := "") -> void:
	if not ensure_loaded():
		return
	var info := _info(1, a[0])
	if info < 0:
		return
	var f := _file(_u16(info))
	var data := f + _u32(f + 0x18)
	if int(a[1]) >= _u32(f + 0x1C):
		return
	var rec := f + 0x20 + int(a[1]) * 12
	var seq_off := _u32(rec)
	if seq_off == 0xFFFFFFFF:
		return
	# Reproductor del efecto (como en NNS): cada uno admite un número máximo de efectos a la vez;
	# si está lleno, el nuevo corta al de menor prioridad (o al más antiguo). Así una moneda nueva
	# corta la anterior en vez de sumarse, igual que en la consola.
	var prio := _u8(rec + 8)
	var player := _u8(rec + 9)
	var pinfo := _info(4, player)
	var max_seq := _u16(pinfo) if pinfo >= 0 else 0
	if max_seq > 0:
		var same := []
		for q in _seqs:
			if not q.bgm and q.get("player", -1) == player:
				same.append(q)
		if same.size() >= max_seq:
			var victim = null
			for q in same:
				if victim == null or q.prio < victim.prio:
					victim = q
			if victim.prio > prio:
				if OS.get_environment("SELOG") != "": print("SE_REJECT ", name, " prio ", prio, " por ", victim.get("name","?"), " prio ", victim.prio, " player ", player, " max ", max_seq)
				return
			_stop_seq(victim)
	var sq := {}
	if PortWiiSound.wants(name):
		var w := PortWiiSound.seq(name)
		if not w.is_empty():
			if not w.has("base"):
				w["base"] = _d.size()
				_d.append_array(w.bytes)
			var bid: int = 100000 + int(w.bank)
			if not _bank_cache.has(bid):
				_bank_cache[bid] = PortWiiSound.bank(int(w.bank))
			sq = _start_seq(w.base, w.base + int(w.start), bid, int(w.vol), false)
	if sq.is_empty():
		sq = _start_seq(data, data + seq_off, _u16(rec + 4), _u8(rec + 6), false)
	sq["name"] = name
	sq["prio"] = prio
	sq["player"] = player


func _start_seq_by_name(name: String, bgm: bool) -> Dictionary:
	if not ensure_loaded() or not _seq_names.has(name):
		return {}
	var info := _info(0, _seq_names[name])
	if info < 0:
		return {}
	var f := _file(_u16(info))
	var data := f + _u32(f + 0x18)
	return _start_seq(data, data, _u16(info + 4), _u8(info + 6), bgm)


func _start_seq(base: int, start: int, bank_id: int, vol: int, bgm: bool) -> Dictionary:
	var s := {"base": base, "bank": _bank(bank_id), "vol": vol, "vdb": int(round(200.0 * log(maxf(vol, 1) / 127.0) / log(10.0))), "mvol": 127, "tempo": 120, "tcount": 0,
		"tracks": [], "bgm": bgm, "done": false, "vars": _vars()}
	s.tracks.append(_new_track(start))
	_seqs.append(s)
	return s


func _new_track(pc: int) -> Dictionary:
	return {"pc": pc, "wait": 0, "stack": [], "loops": [], "prog": 0, "vol": 127, "expr": 127, "pan": 64,
		"transpose": 0, "bend": 0, "range": 2, "a": -1, "d": -1, "s": -1, "r": -1, "notewait": true,
		"tie": false, "tievoice": -1, "end": false, "sweep": 0, "porta": false, "porta_key": 60,
		"porta_time": 0, "cond": true, "mod_depth": 0, "mod_speed": 16, "mod_type": 0, "mod_range": 1, "mod_delay": 0}


func _stop_seq(s: Dictionary) -> void:
	s.done = true
	for i in VOICES:
		if _voices[i].on and is_same(_voices[i].seq, s):
			_voices[i].on = false
			_players[i].stop()
	_seqs.erase(s)


func _physics_process(_delta: float) -> void:
	# El secuenciador avanza en el fotograma de física, antes que los actores (prioridad -100):
	# en el original el "¡bah!" (variable 2) ya está puesto cuando los enemigos se actualizan.
	if not _ok:
		return
	# El juego lee la variable 2 de la música (el "¡bah!") y la vuelve a poner a 0 (en la RAM del
	# original dura 1 fotograma); sin esto, las músicas que la suben con "addvar" (BGM_WATER3)
	# solo daban el primer golpe.
	for sq in _seqs:
		if sq.get("bgm", false) and sq.vars[2] != 0:
			sq.vars[2] = 0
	# El reloj del sonido avanza 1/59,8261 s por fotograma de juego (la DS va a 59,8261 Hz): así la
	# música va al mismo paso que el juego que en el original (golpes de música medidos en melonDS).
	var pf := Engine.get_physics_frames()
	if _last_pf < 0:
		_last_pf = pf
	_acc += minf((pf - _last_pf) / 59.8261, 0.1) if pf > _last_pf else 0.0
	_last_pf = pf
	while _acc >= FRAME:
		_acc -= FRAME
		_sound_frame()


func _process(_delta: float) -> void:
	if not _ok:
		return
	for i in VOICES:
		var v: Dictionary = _voices[i]
		if v.on:
			_apply_voice(i)


var _dbg := OS.get_environment("SNDDBG") != ""
var _dbg_f := 0

func _sound_frame() -> void:
	# Envolventes
	for i in VOICES:
		var v: Dictionary = _voices[i]
		if not v.on:
			continue
		if not _players[i].playing:
			v.on = false  # la muestra (sin bucle) ha terminado
			continue
		var tr: Dictionary = v.track
		if tr.mod_depth > 0:
			if v.mod_cnt < tr.mod_delay:
				v.mod_cnt += 1
			else:
				v.mod_phase = (v.mod_phase + (int(tr.mod_speed) << 6)) & 0x7FFF
		match v.phase:
			0:
				v.env = -((v.attack * -v.env) >> 8)
				if v.env >= 0:
					v.env = 0
					v.phase = 1
			1:
				v.env -= v.decay
				if v.env <= v.sustain:
					v.env = v.sustain
					v.phase = 2
			3:
				v.env -= v.release
				if v.env <= -92544:
					v.on = false
					_players[i].stop()
	if _dbg:
		_dbg_f += 1
		if _dbg_f % 15 == 0:
			var o := []
			for v in _voices:
				if v.on:
					o.append("%s:%d:%d:%d" % [v.seq.get("name", "bgm"), v.key, v.phase, v.env >> 7])
			print("SV ", _dbg_f, " ", o)
	# Secuencias
	for s in _seqs.duplicate():
		s.tcount += s.tempo
		while s.tcount >= 240 and not s.done:
			s.tcount -= 240
			_tick(s)
		if s.done:
			continue
		var alive := false
		for t in s.tracks:
			if not t.end:
				alive = true
		if not alive:
			var playing := false
			for v in _voices:
				if v.on and is_same(v.seq, s):
					playing = true
			if not playing:
				_seqs.erase(s)


func _tick(s: Dictionary) -> void:
	for v in _voices:
		if v.on and is_same(v.seq, s) and v.len > 0:
			v.len -= 1
			if v.len == 0 and not v.held:
				v.phase = 3
		if v.on and is_same(v.seq, s) and v.sweep_cnt < v.sweep_len:
			v.sweep_cnt += 1
	var i := 0
	while i < s.tracks.size():
		var t: Dictionary = s.tracks[i]
		i += 1
		if t.end:
			continue
		if t.wait > 0:
			t.wait -= 1
			if t.wait > 0:
				continue
		var guard := 0
		while not t.end and t.wait == 0 and guard < 512:
			guard += 1
			_command(s, t)


func _varlen(t: Dictionary) -> int:
	var v := 0
	while true:
		var b := _u8(t.pc)
		t.pc += 1
		v = (v << 7) | (b & 0x7F)
		if not (b & 0x80):
			break
	return v


func _command(s: Dictionary, t: Dictionary) -> void:
	var c := _u8(t.pc)
	t.pc += 1
	if c < 0x80:
		var vel := _u8(t.pc)
		t.pc += 1
		var dur := _varlen(t)
		_note_on(s, t, c + t.transpose, vel, dur)
		if t.notewait:
			t.wait = dur
		return
	match c:
		0x80:
			t.wait = _varlen(t)
		0x81:
			t.prog = _varlen(t)
		0x93:
			var off := _u16(t.pc + 1) | (_u8(t.pc + 3) << 16)
			t.pc += 4
			s.tracks.append(_new_track(s.base + off))
		0x94:
			t.pc = s.base + (_u16(t.pc) | (_u8(t.pc + 2) << 16))
			# Los efectos que se repiten (p. ej. la bandera de la meta) los para el juego.
		0x95:
			t.stack.append(t.pc + 3)
			t.pc = s.base + (_u16(t.pc) | (_u8(t.pc + 2) << 16))
		0xA0, 0xA1:
			# Prefijos "aleatorio" (mín./máx. s16) y "variable" (nº de variable): sustituyen el
			# último argumento del comando siguiente.
			var c2 := _u8(t.pc)
			t.pc += 1
			var first := 0
			if c2 < 0x80 or (c2 >= 0xB0 and c2 <= 0xBD):
				first = _u8(t.pc)
				t.pc += 1
			var value := 0
			if c == 0xA0:
				value = randi_range(_s16(t.pc), _s16(t.pc + 2))
				t.pc += 4
			else:
				value = int(s.vars[_u8(t.pc) & 31])
				t.pc += 1
			_exec_value(s, t, c2, first, value)
		0xA2:
			# "Si": el comando siguiente solo se ejecuta si la última comparación fue cierta.
			if not t.cond:
				_skip_command(t)
		0xC0:
			t.pan = _u8(t.pc)
			t.pc += 1
		0xC1:
			t.vol = _u8(t.pc)
			t.pc += 1
		0xC2:
			s.mvol = _u8(t.pc)
			t.pc += 1
		0xC3:
			var tr := _u8(t.pc)
			t.transpose = tr - 256 if tr >= 128 else tr
			t.pc += 1
		0xC4:
			var b := _u8(t.pc)
			t.bend = b - 256 if b >= 128 else b
			t.pc += 1
		0xC5:
			t.range = _u8(t.pc)
			t.pc += 1
		0xC7:
			t.notewait = _u8(t.pc) != 0
			t.pc += 1
		0xC8:
			t.tie = _u8(t.pc) != 0
			t.pc += 1
			if not t.tie:
				_release_track(s, t)
		0xC9:
			t.porta_key = _u8(t.pc) + t.transpose
			t.porta = true
			t.pc += 1
		0xCA:
			t.mod_depth = _u8(t.pc)
			t.pc += 1
		0xCB:
			t.mod_speed = _u8(t.pc)
			t.pc += 1
		0xCC:
			t.mod_type = _u8(t.pc)
			t.pc += 1
		0xCD:
			t.mod_range = _u8(t.pc)
			t.pc += 1
		0xCE:
			t.porta = _u8(t.pc) != 0
			t.pc += 1
		0xCF:
			t.porta_time = _u8(t.pc)
			t.pc += 1
		0xC6, 0xD6:
			t.pc += 1
		0xD0:
			t.a = _u8(t.pc)
			t.pc += 1
		0xD1:
			t.d = _u8(t.pc)
			t.pc += 1
		0xD2:
			t.s = _u8(t.pc)
			t.pc += 1
		0xD3:
			t.r = _u8(t.pc)
			t.pc += 1
		0xD4:
			t.loops.append([t.pc + 1, _u8(t.pc)])
			t.pc += 1
		0xD5:
			t.expr = _u8(t.pc)
			t.pc += 1
		0xE0:
			t.mod_delay = _u16(t.pc)
			t.pc += 2
		0xE3:
			t.sweep = _s16(t.pc)
			t.pc += 2
		0xE1:
			s.tempo = _u16(t.pc)
			t.pc += 2
		0xFC:
			if not t.loops.is_empty():
				var l: Array = t.loops[-1]
				if l[1] == 0:
					t.pc = l[0]
				else:
					l[1] -= 1
					if l[1] > 0:
						t.pc = l[0]
					else:
						t.loops.pop_back()
		0xFD:
			if t.stack.is_empty():
				t.end = true
			else:
				t.pc = t.stack.pop_back()
		0xFE:
			t.pc += 2
		0xFF:
			t.end = true
			_release_track(s, t)
		_:
			if c >= 0xB0 and c <= 0xBD:
				var vi := _u8(t.pc)
				var val := _s16(t.pc + 1)
				t.pc += 3
				_var_op(s, t, c, vi, val)
			else:
				if _dbg:
					print("SND comando desconocido %02x en %s" % [c, s.get("name", "")])
				t.end = true  # comando desconocido: se para la pista


static func _vars() -> Array:
	var a := []
	a.resize(32)
	a.fill(0)
	return a


func _var_op(s: Dictionary, t: Dictionary, c: int, vi: int, val: int) -> void:
	var v: Array = s.vars
	vi &= 31
	var before: int = v[vi]
	_var_op2(s, t, c, vi, val, v)
	if _dbg and s.get("bgm", false) and vi == 2:
		print("SND var2 op %02x val %d antes %d después %d f %d" % [c, val, before, v[2], Engine.get_physics_frames()])
	if s.get("bgm", false) and vi == 2 and v[2] > 0 and c <= 0xB6 and (before <= 0 or c == 0xB0):
		bgm_beat += 1
		bgm_beat_frame = Engine.get_physics_frames()


func _var_op2(s: Dictionary, t: Dictionary, c: int, vi: int, val: int, v: Array) -> void:
	match c:
		0xB0: v[vi] = val
		0xB1: v[vi] += val
		0xB2: v[vi] -= val
		0xB3: v[vi] *= val
		0xB4:
			if val != 0:
				v[vi] = int(v[vi] / val)
		0xB5: v[vi] = (v[vi] << val) if val >= 0 else (v[vi] >> -val)
		0xB6: v[vi] = randi_range(mini(0, val), maxi(0, val))
		0xB8: t.cond = v[vi] == val
		0xB9: t.cond = v[vi] >= val
		0xBA: t.cond = v[vi] > val
		0xBB: t.cond = v[vi] <= val
		0xBC: t.cond = v[vi] < val
		0xBD: t.cond = v[vi] != val


## Ejecuta un comando cuyo último argumento viene dado (prefijos aleatorio/variable).
func _exec_value(s: Dictionary, t: Dictionary, c: int, first: int, value: int) -> void:
	if c < 0x80:
		_note_on(s, t, c + t.transpose, first, value)
		if t.notewait:
			t.wait = value
		return
	if c >= 0xB0 and c <= 0xBD:
		_var_op(s, t, c, first, value)
		return
	match c:
		0x80: t.wait = value
		0x81: t.prog = value
		0xC0: t.pan = clampi(value, 0, 127)
		0xC1: t.vol = clampi(value, 0, 127)
		0xC2: s.mvol = clampi(value, 0, 127)
		0xC3: t.transpose = value
		0xC4: t.bend = value
		0xC5: t.range = value
		0xD5: t.expr = clampi(value, 0, 127)
		0xE1: s.tempo = value
		0xE3: t.sweep = value


func _skip_command(t: Dictionary) -> void:
	var c := _u8(t.pc)
	t.pc += 1
	if c < 0x80:
		t.pc += 1
		_varlen(t)
	elif c == 0x80 or c == 0x81:
		_varlen(t)
	elif c == 0x93:
		t.pc += 4
	elif c == 0x94 or c == 0x95:
		t.pc += 3
	elif c >= 0xB0 and c <= 0xBD:
		t.pc += 3
	elif (c >= 0xC0 and c <= 0xCF) or (c >= 0xD0 and c <= 0xD6):
		t.pc += 1
	elif c == 0xE0 or c == 0xE1 or c == 0xE3 or c == 0xFE:
		t.pc += 2


## Las notas ligadas (tie) se sueltan al acabar la pista o al quitar la ligadura.
func _release_track(s: Dictionary, t: Dictionary) -> void:
	for v in _voices:
		if v.on and is_same(v.seq, s) and is_same(v.track, t):
			v.held = false
			# Una nota de duración 0 (sin ligadura) suena entera, como en el original (p. ej. la voz
			# de Mario al final del nivel); solo se sueltan las ligadas.
			if v.len == 0 and not v.get("oneshot", false):
				v.phase = 3
	t.tievoice = -1


func _note_on(s: Dictionary, t: Dictionary, key: int, vel: int, dur: int) -> void:
	var ins = s.bank.instr.get(t.prog)
	if ins == null:
		return
	var r := _pick(ins, key)
	if r.has("wii") and r.wave.is_empty():
		r.wave = PortWiiSound.lazy_wave(r.wii)
	if r.is_empty() or not r.has("wave") or r.wave.is_empty():
		return
	# Barrido de tono (E3) y portamento (C9/CE/CF), como el secuenciador del DS (1/64 de semitono).
	var sweep: int = t.sweep
	if t.porta:
		sweep += (int(t.porta_key) - key) << 6
	var sweep_len: int = dur if t.porta_time == 0 else (int(t.porta_time) * int(t.porta_time) * absi(sweep)) >> 11
	if t.porta:
		t.porta_key = key
	if t.tie and t.tievoice >= 0 and _voices[t.tievoice].on and is_same(_voices[t.tievoice].seq, s):
		# Nota ligada: el mismo canal cambia de nota (con su barrido/portamento).
		var tv: Dictionary = _voices[t.tievoice]
		tv.key = key
		tv.base = r.note
		tv.sweep = sweep
		tv.sweep_len = sweep_len
		tv.sweep_cnt = 0
		return
	var idx := _free_voice()
	var a: int = t.a if t.a >= 0 else r.a
	var d: int = t.d if t.d >= 0 else r.d
	var su: int = t.s if t.s >= 0 else r.s
	var re: int = t.r if t.r >= 0 else r.r
	_voices[idx] = {"on": true, "seq": s, "track": t, "key": key, "base": r.note, "rate": r.wave.rate,
		"vel": vel, "rpan": r.pan, "len": 0 if t.tie else dur, "held": t.tie, "phase": 0, "env": -92544,
		"attack": (ATTACK_LUT[0x7F - a] if a >= 0x6D else 0xFF - a),
		"decay": _fall(d), "sustain": DB_TABLE[su] << 7, "release": _fall(re),
		"sweep": sweep, "sweep_len": sweep_len, "sweep_cnt": 0, "mod_cnt": 0, "mod_phase": 0, "wave": r.wave,
		"oneshot": dur == 0 and not t.tie}
	if t.tie:
		t.tievoice = idx
	if OS.get_environment("VOLLOG") != "":
		print("NOTE ", Engine.get_physics_frames(), " ", s.get("name", "bgm" if s.get("bgm", false) else "?"), " ", (DB_TABLE[t.vol] + DB_TABLE[t.expr] + s.vdb + DB_TABLE[s.mvol] + DB_TABLE[vel]) / 10.0, " ch", idx, " mv", s.mvol, " tv", t.vol, " ex", t.expr, " sv", s.vol, " vel", vel, " su", su, " a", a, " pan", clampi(int(t.pan) + int(r.pan) - 64, 0, 127))
	var p := _players[idx]
	p.stream = r.wave.stream
	_voices[idx].oct = 0
	_apply_voice(idx)
	p.play()


static func _fall(x: int) -> int:
	if x == 0x7F: return 0xFFFF
	if x == 0x7E: return 0x3C00
	if x < 0x32: return x * 2 + 1
	return 0x1E00 / (0x7E - x)


func _free_voice() -> int:
	for i in VOICES:
		if not _voices[i].on:
			return i
	# Sin voces libres: la que esté más baja (en liberación o con menos envolvente).
	var best := 0
	var lo := 1 << 30
	for i in VOICES:
		var v: Dictionary = _voices[i]
		var score: int = v.env - (100000 if v.phase == 3 else 0)
		if score < lo:
			lo = score
			best = i
	_players[best].stop()
	return best


func _apply_voice(i: int) -> void:
	var v: Dictionary = _voices[i]
	var t: Dictionary = v.track
	var s: Dictionary = v.seq
	var mod := 0.0
	if t.mod_depth > 0 and v.mod_cnt >= t.mod_delay:
		mod = sin(float(v.mod_phase) / 32768.0 * TAU) * 127.0 * float(t.mod_depth) * float(t.mod_range)
	var db10: int = DB_TABLE[t.vol] + DB_TABLE[t.expr] + s.vdb + DB_TABLE[s.mvol] + DB_TABLE[v.vel] + (v.env >> 7)
	if t.mod_type == 1:
		db10 += int(mod * 60.0 / 16384.0 * 10.0)
	db10 = maxi(db10, -723)
	var p := _players[i]
	# Nivel por voz igual al de los registros del SPU; OUTPUT_DB iguala el volumen final
	# (RMS de la música del nivel medido en melonDS: -5,2 dB respecto a la mezcla directa).
	p.volume_db = float(db10) / 10.0 + master_db + OUTPUT_DB + (music_db if s.get("bgm", false) else sfx_db)
	var bi := AudioServer.get_bus_index(p.bus)
	if bi >= 0:
		var pan: int = clampi(int(t.pan) + int(v.rpan) - 64, 0, 127)
		(AudioServer.get_bus_effect(bi, 0) as AudioEffectPanner).pan = (float(pan) - 64.0) / 64.0
	var p64 := float(v.key - v.base) * 64.0 + float((int(t.bend) * int(t.range)) >> 1)
	if v.sweep_cnt < v.sweep_len and v.sweep_len > 0:
		p64 += float(v.sweep) * float(v.sweep_len - v.sweep_cnt) / float(v.sweep_len)
	if t.mod_type == 0:
		p64 += mod * 60.0 / 16384.0
	var ratio := pow(2.0, p64 / 768.0)
	# Godot limita pitch_scale a 4: para notas muy agudas se usa una copia de la muestra a más Hz.
	var oct := 0
	while ratio / pow(2.0, oct) > 4.0 and oct < 6:
		oct += 1
	if oct != int(v.get("oct", 0)) and v.has("wave"):
		v.oct = oct
		var pos := p.get_playback_position()
		p.stream = _octave(v.wave, oct)
		p.play(pos)
	p.pitch_scale = clampf(ratio / pow(2.0, oct), 0.01, 4.0)
