class_name PortMarioView
extends Node2D
## Dibuja a Mario con su modelo 3D y animaciones originales, extraídos del ROM del jugador,
## renderizado en un SubViewport y mostrado como sprite 2D (como hace NSMB DS).

const V := 128                 # resolución del render interno
const BIG_PX := 32.0           # altura de Mario grande medida en el original (px)
const SMALL_PX := 22.0         # Mario pequeño medido en el original (px)
const MARGIN := 0.04
const FIRE := 100
## Brillo de las mallas de los mods: medido contra melonDS en el mismo fotograma (Mario quieto al empezar
## el 1-1), el rojo y el azul del modelo de MvL salían a 0,87 de los del original con la misma luz; se
## compensa para que se vean igual de claros que el Mario de la DS.
const MOD_GAIN := 1.15
const ICE := 101
const LEAF := 102
const HAMMER := 103
const PROPELLER := 104
var _last_throw := 0              # clave del modelo de fuego en _models

var mario: PortMario
var _viewport := SubViewport.new()
var _sprite := Sprite2D.new()
var _pivot := Node3D.new()
## Personaje elegido en el menú ("mario" o "luigi"). En la DS, para un jugador, Luigi se maneja igual
## que Mario: cambian el modelo y las animaciones propias (pl_luigi: L_wait, L_walk, L_run).
static var character: String:
	get: return PortSound.character
	set(value): PortSound.character = value

var _camera := Camera3D.new()
var _models := {}             # Size -> {root, skel, rests, height, min_y}
var _anims := []              # [NitroAnim]
var _anim_name := ""
var _frame := 0.0
var _ok := false


## Gorra suelta (la de Luigi si es él y se puede leer).
static func _capm(index: int, ov := {}) -> NitroModel:
	if character == "luigi":
		var m := RomStore.get_model("/player/luigi_cap_LZ.bin", index, ov)
		if m != null:
			return m
	return RomStore.get_model("/player/cap_model_LZ.bin", index, ov)


## Archivo del personaje elegido (p. ej. "model" → /player/luigi_model_LZ.bin).
static func _p(part: String) -> String:
	return "/player/%s_%s_LZ.bin" % [character, part]


static func load_assets() -> Dictionary:
	# Cuerpo y cabeza tienen versión grande (índice 0) y pequeña (índice 1) en el ROM.
	# Cabezas: matriz de textura del material (los ojos usan escala 2 con espejo: sin ella sale un solo ojo).
	var T := {"@texmtx": 1}
	var big := RomStore.get_model(_p("model"), 0)
	var small := RomStore.get_model(_p("model"), 1)
	var head := RomStore.get_model(_p("head_cap"), 0, T)
	var small_head := RomStore.get_model(_p("head_cap"), 1, T)
	var anims := []
	if character == "luigi":
		var la := RomStore.get_anim("/player/pl_luigi_LZ.bin")
		if la:
			for nm in ["wait", "walk", "run"]:   # mismos nombres que los de Mario
				if la.anims.has("L_" + nm) and not la.anims.has(nm):
					la.anims[nm] = la.anims["L_" + nm]
	for f in ["/player/pl_%s_LZ.bin" % character, "/player/pl_LZ.bin", "/player/pl2_LZ.bin", "/player/plnovs_LZ.bin"]:
		var a := RomStore.get_anim(f)
		if a:
			anims.append(a)
	# Mario de fuego: misma malla con la segunda paleta (512 bytes después) de cuerpo y cabeza,
	# comprobado en la VRAM de texturas del original.
	var fire_body := RomStore.get_model(_p("model"), 0, {"@n_%s_body" % character: 512})
	var fire_head := RomStore.get_model(_p("head_cap"), 0, {"@n_%s_head" % character: 512, "@texmtx": 1})
	var dead_head := RomStore.get_model(_p("deadhead"), 0, T)
	var small_dead_head := RomStore.get_model(_p("deadhead"), 1, T)
	# Meta: cabeza sin gorra + gorra suelta animada (`cap_LZ`), como en el original.
	var caps := {}
	for i in 2:
		caps[i] = [RomStore.get_model(_p("head_nocap"), i, T), _capm(i, T)]
	caps[2] = [RomStore.get_model(_p("head_nocap"), 0, {"@n_%s_head" % character: 512, "@texmtx": 1}), _capm(0, {"@n_%s_head" % character: 512, "@texmtx": 1})]
	# Mario de hielo (flor de hielo de Mario vs Luigi): mismas mallas con los colores de hielo.
	var I := {"~recolor": "ice", "@texmtx": 1}
	var ice_body := RomStore.get_model(_p("model"), 0, {"~recolor": "ice"})
	var ice_head := RomStore.get_model(_p("head_cap"), 0, I)
	caps[3] = [RomStore.get_model(_p("head_nocap"), 0, I), _capm(0, I)]
	# Super Hoja = traje de tanuki de MMIM: textura del traje sobre el mismo modelo.
	var K := {"~recolor": "tanooki", "@texmtx": 1}
	var leaf_body := RomStore.get_model(_p("model"), 0, {"~recolor": "tanooki"})
	var leaf_head := RomStore.get_model(_p("head_cap"), 0, K)
	caps[4] = [RomStore.get_model(_p("head_nocap"), 0, K), _capm(0, K)]
	var ok := big != null and small != null and head != null and small_head != null
	return {"ok": ok, "leaf_body": leaf_body, "leaf_head": leaf_head, "ice_body": ice_body, "ice_head": ice_head, "fire_body": fire_body, "fire_head": fire_head, "big": big, "small": small, "head": head, "small_head": small_head,
		"dead_head": dead_head, "small_dead_head": small_dead_head, "anims": anims, "caps": caps,
		"cap_anim": RomStore.get_anim("/player/cap_LZ.bin")}


func _ready() -> void:
	var assets := load_assets()
	if not assets.ok:
		push_warning("No se pudo leer el modelo de Mario del ROM; se usa el dibujo provisional.")
		return
	_anims = assets.anims
	_viewport.size = Vector2i(V, V)
	_viewport.transparent_bg = true
	_viewport.own_world_3d = true
	_viewport.msaa_3d = Viewport.MSAA_2X
	_viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	add_child(_viewport)
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color(1, 1, 1)
	env.environment.ambient_light_energy = 0.55
	_viewport.add_child(env)
	var light := DirectionalLight3D.new()
	light.rotation_degrees = Vector3(-35, 25, 0)
	light.light_energy = 0.9
	_viewport.add_child(light)
	_camera.projection = Camera3D.PROJECTION_ORTHOGONAL
	_viewport.add_child(_camera)
	_viewport.add_child(_pivot)
	_models[PortMario.Size.BIG] = _make(assets.big, assets.head, assets.dead_head, assets.caps[0])
	_models[PortMario.Size.SMALL] = _make(assets.small, assets.small_head, assets.small_dead_head, assets.caps[1])
	if assets.fire_body and assets.fire_head:
		_models[FIRE] = _make(assets.fire_body, assets.fire_head, assets.dead_head, assets.caps[2])
	if assets.ice_body and assets.ice_head:
		_models[ICE] = _make(assets.ice_body, assets.ice_head, assets.dead_head, assets.caps[3])

	# Traje de Martillo y Champiñón de Hélice (MvL): mismo Mario con su textura; el casco, el caparazón y la
	# hélice son piezas rígidas (se añaden en _use_mvl).
	if PortModAssets.available() and PortModAssets.tex("mvl_all_hammersuit.png") and PortModAssets.tex("mvl_all_propellersuit.png"):
		_models[HAMMER] = _make(assets.big, assets.head, assets.dead_head, assets.caps[0])
		_models[PROPELLER] = _make(assets.big, assets.head, assets.dead_head, assets.caps[0])
	if assets.leaf_body and assets.leaf_head and PortModAssets.available():
		_models[LEAF] = _make(assets.leaf_body, assets.leaf_head, assets.dead_head, assets.caps[4])

		_tail = _make_tail(_models[LEAF])
	_cap_anim = assets.cap_anim
	# Modelo base: el Mario de Mario vs Luigi (mallas, texturas y animaciones de la copia del jugador)
	# sobre los esqueletos de la DS. Sin esos recursos se queda el de la ROM.
	var mvl = PortModAssets.json("mvl_mario.json")
	# Luigi del MMIM/MvL (mod_assets/luigi/, sacado por import_mod_assets.py): mismas piezas que Mario.
	PortModAssets.character_dir = ""
	_mm_eyes = null
	var char_mesh := character == "mario"
	var mvl_models: Dictionary = mvl.models if mvl != null else {}
	if character == "luigi" and PortModAssets.json("luigi/mmim_large.json") != null:
		PortModAssets.character_dir = "luigi/"
		char_mesh = true
		# En MvL, Luigi usa las mallas de Mario con sus texturas (mvl_all… de luigi/)
		var lm = PortModAssets.json("luigi/mvl_models.json")
		if lm != null and not (lm.models.get("large", {}) as Dictionary).is_empty():
			mvl_models = lm.models
	if mvl != null:
		var forms := {PortMario.Size.BIG: "mvl_all.png", PortMario.Size.SMALL: "mvl_all.png", FIRE: "mvl_all_fireflower.png",
			ICE: "mvl_all_iceflower.png", LEAF: "mmim_tanooki.png", HAMMER: "mvl_all_hammersuit.png",
			PROPELLER: "mvl_all_propellersuit.png"}
		# Con el Animator del MMIM, los trajes son los del MMIM (grupo de `mario_big` que elige PowerupState).
		if PortModAssets.json("mmim_animator.json") != null and PortModAssets.tex("mmim_body_6.png") and PortModAssets.tex("mmim_body_2.png"):
			forms[HAMMER] = "mmim_body_6.png"
			forms[PROPELLER] = "mmim_body_2.png"
		# Mario grande/pequeño/fuego/martillo/hélice con las mallas y texturas propias del MMIM
		# (`mario_model_mg.001` y `small_model.001`); la flor de hielo usa esa malla con su textura de MvL (sin pingüino).
		var mmb := mmim_body_available()
		if mmb:
			forms[PortMario.Size.BIG] = "mmim_body_0.png"
			forms[PortMario.Size.SMALL] = "mmim_body_0.png"
			forms[FIRE] = "mmim_body_1.png"
			# Texturas de cada forma desde el catálogo unificado (data/catalogo.json).
			for fname in {"grande": PortMario.Size.BIG, "fuego": FIRE, "hielo": ICE, "martillo": HAMMER, "hélice": PROPELLER}:
				var fk = {"grande": PortMario.Size.BIG, "fuego": FIRE, "hielo": ICE, "martillo": HAMMER, "hélice": PROPELLER}[fname]
				if forms.has(fk):
					var tx := PortCatalog.textura(fname, forms[fk])
					if PortModAssets.tex(tx) != null:
						forms[fk] = tx
		var mm_json := {PortMario.Size.BIG: PortModAssets.json("mmim_large.json"), PortMario.Size.SMALL: PortModAssets.json("mmim_small.json")}
		for k in forms:
			if _models.has(k):
				if k != LEAF:
					var use_mm: bool = mmb  # la flor de hielo también: mismo UV que el MMIM, textura de hielo de MvL
					var body_d = mm_json[PortMario.Size.SMALL] if k == PortMario.Size.SMALL else mm_json[PortMario.Size.BIG]
					var pts = {"body": body_d} if use_mm else mvl_models.get("small" if k == PortMario.Size.SMALL else "large", {})
					if char_mesh and not pts.is_empty() and (body_d != null or not use_mm):   # Luigi sin sus recursos: el de la ROM
						_use_mvl(_models[k], pts, forms[k], false, k == PortMario.Size.SMALL, use_mm)
		# Luigi con la Super Hoja (kitsune del MMIM): su cuerpo con gorro y orejas de zorro.
		if character == "luigi" and mmb and _models.has(LEAF) and mm_json[PortMario.Size.BIG] != null \
				and PortModAssets.json("luigi/kitsune_hat.json") != null:
			# Traje entero de Luigi (malla del MMIM que cambia el cuerpo, como el tanuki de Mario) si está.
			# Traje kitsune del MMIM (mat_luigi_kitsune, textura `kitsune`) sobre su cuerpo, con el gorro.
			var kb = PortModAssets.json("luigi/kitsune_body.json")
			var ktex := "luigi/kitsune_body.png" if PortModAssets.tex("luigi/kitsune_body.png") != null else "mmim_body_0.png"
			_use_mvl(_models[LEAF], {"body": kb if kb != null else mm_json[PortMario.Size.BIG]}, ktex, false, false, true)
			_mod_mesh("luigi/kitsune_hat", _models[LEAF].skel)
			_mod_mesh("luigi/kitsune_ears", _models[LEAF].skel)
		# Super Hoja: el traje de tanuki de MMIM es otra malla entera (`mario_model`, con capucha y orejas)
		# con su textura; así lo hace el propio mod (tanookiMesh + mat_mario_tanooki).
		var tan = PortModAssets.json("tanooki.json")
		if tan != null and _models.has(LEAF) and character == "mario":
			_use_mvl(_models[LEAF], {"body": tan}, "mmim_tanooki.png", true)
		_spin_yaw = mvl.anims.get("tail_spin_yaw", [])
		_mvl_anim = PortUnityAnim.new()
		_mvl_anim.setup(mvl.anims.large, _models[PortMario.Size.BIG].skel)
		# Mario pequeño con sus propios clips de MvL (small_model|…), en su esqueleto.
		_mvl_anim_small = PortUnityAnim.new()
		_mvl_anim_small.setup(mvl.anims.get("small", {}), _models[PortMario.Size.SMALL].skel)
		# Animator `LargeMario` de MvL (estados y transiciones tal cual) para los poderes de MvL.
		var ac = PortModAssets.json("mvl_animator.json")
		if ac != null:
			_mvl_ctrl = PortUnityAnimator.new()
			_mvl_ctrl.setup(ac)
		var mc = PortModAssets.json("mmim_animator.json")
		if mc != null and mvl.anims.has("mmim"):
			_mmim_ctrl = PortUnityAnimator.new()
			_mmim_ctrl.setup(mc)
			# Sustituciones de clips del catálogo (p. ej. el `jump2` homónimo que cogía el importador antiguo).
			var mm_src: Dictionary = PortCatalog.sustituir_clips(mvl.anims.mmim, mvl.anims)
			_mmim_anim = PortUnityAnim.new()
			_mmim_anim.setup(mm_src, _models[PortMario.Size.BIG].skel)
			_mmim_anim_small = PortUnityAnim.new()
			_mmim_anim_small.setup(mvl.anims.get("mmim_small", {}), _models[PortMario.Size.SMALL].skel)
			_mmim_anim.add_short_names()
			_mmim_anim_small.add_short_names()
		if ac == null:
			push_warning("Falta mvl_animator.json en los recursos de los mods: vuelve a ejecutar GENERAR.bat; sin él los poderes de MvL no usan sus animaciones.")
		for a in _anims:
			for ua in [_mvl_anim, _mvl_anim_small, _mmim_anim, _mmim_anim_small]:
				if ua == null:
					continue
				for nm in ua._src:
					if a.has(nm) and not ua.rom_frames.has(nm):
						ua.rom_frames[nm] = a.frames(nm)
	# Las animaciones están hechas para el esqueleto grande: el pequeño conserva sus huesos.
	var big_m: Dictionary = _models[PortMario.Size.BIG]
	var small_m: Dictionary = _models[PortMario.Size.SMALL]
	for k in [FIRE, ICE, LEAF]:
		if _models.has(k):
			_models[k].refs = big_m.refs
	small_m.refs = big_m.rests
	var by: float = (big_m.rests[1] as Transform3D).origin.length()
	var sy: float = (small_m.rests[1] as Transform3D).origin.length()
	small_m.ratio = sy / by if by > 0.0 else 1.0
	_sprite.texture = _viewport.get_texture()
	# Al entrar al castillo la DS deja de dibujar a Mario a la derecha del borde de la puerta.
	var sh := Shader.new()
	sh.code = "shader_type canvas_item;\nuniform float clip_x = 1e9;\nvarying float wx;\nvoid vertex() { wx = (MODEL_MATRIX * vec4(VERTEX, 0.0, 1.0)).x; }\nvoid fragment() { if (wx > clip_x) { discard; } }\n"
	_clip_mat = ShaderMaterial.new()
	_clip_mat.shader = sh
	_sprite.material = _clip_mat
	_sprite.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	add_child(_sprite)
	_ok = true


func is_active() -> bool:
	return _ok


var _cap_anim: NitroAnim
var _goal_yaw := 0x3000
const IMMEDIATE := ["turn", "trned", "jump", "jump_b", "2jump1", "2jmp_b_1", "2jmp_c_1", "roll_jump", "firejmp", "fire_at", "dead_pose", "goal_puton_cap", "goal_jump_ed"]
var _pending := ""
var _prev_x := 0.0
var _was_dj := false
var _dj_anim := "2jmp_c_1"
var _last_phys := -1
var _last_speed := 1.0
var _xf := {}
var _shell_spin := 0.0
var _prop_ang := 0.0  # grados
const SHELL_ANIMS := {"walk": "shell_walk", "run": "shell_run", "b_dash": "shell_b_dush", "b_dash2": "shell_b_dush2"}  # fundido en curso (animación anterior)


## Duración del fundido (s) según las transiciones del Animator de Mario en MMIM: caer → planear 0,1;
## doble salto → planear 0,26; triple → 0,46; con estrella → 0,16; planear → caer 0,14; al aterrizar, 0.
static func _xfade_time(from: String, to: String) -> float:
	if to == "tanookifly":
		if from == "roll_jump":
			return 0.46
		if from.begins_with("2jmp") or from.begins_with("2jump"):
			return 0.26
		if from.begins_with("star"):
			return 0.16
		return 0.1
	if from == "tanookifly" and to in ["jump2", "jump", "jump_b"]:
		return 0.14
	return 0.0
var _last_loop := true
var _clip_mat: ShaderMaterial
## Borde izquierdo de la puerta del castillo respecto al mástil (melonDS: a x = mástil + 198 Mario
## sale medio tapado; a +213 ya no se ve).
static var LEAD := float(OS.get_environment("LEAD")) if OS.get_environment("LEAD") != "" else 3.0  # medido en el triple salto contra melonDS
const DOOR_CLIP := 192.0  # borde derecho de la puerta: columnas oscuras 4203–4223 en melonDS
const SMALL_CAP_K := 1.0
const SMALL_CAP_Y := 1.15  # medido contra melonDS (Mario pequeño en la meta)
const SMALL_CAP_PITCH := -60.0  # giro en Y para que se vea de perfil, como en melonDS


static func _ds_angle(a: int) -> float:
	var v := a & 0xFFFF
	if v >= 0x8000:
		v -= 0x10000
	return v * TAU / 65536.0


static func _turn(cur: int, target: int) -> int:
	var r := (target - cur) & 0xFFFF
	if r >= 0x8000:
		r -= 0x10000
	var st := maxi(absi(r) / 10, 0x400)
	if absi(r) <= st:
		return target & 0xFFFF
	return (cur + signi(r) * st) & 0xFFFF


func _make(body: NitroModel, head_model: NitroModel, dead_model: NitroModel = null, cap_pair: Array = []) -> Dictionary:
	var skel := body.build()
	var root := Node3D.new()
	root.add_child(skel)
	var face := -1
	var head_node: Node3D
	var dead_node: Node3D
	var nocap_node: Node3D
	var cap_node: Node3D
	for i in body.bones.size():
		if body.bones[i].name == "face_1":
			face = i
	if face >= 0:
		var att := BoneAttachment3D.new()
		skel.add_child(att)
		att.bone_name = "face_1"
		head_node = head_model.build()
		att.add_child(head_node)
		if dead_model:
			dead_node = dead_model.build()
			dead_node.visible = false
			att.add_child(dead_node)
		if cap_pair.size() == 2 and cap_pair[0] and cap_pair[1]:
			nocap_node = cap_pair[0].build()
			if body == RomStore.get_model(_p("model"), 1):
				# La cabeza sin gorra del pequeño (índice 1) es un 16 % más grande que su cabeza con
				# gorra, al revés que en el grande (sin gorra un 5 % menor): se iguala esa proporción.
				nocap_node.scale = Vector3.ONE * 0.817
			nocap_node.visible = false
			att.add_child(nocap_node)
			cap_node = cap_pair[1].build()
			cap_node.visible = false
			skel.add_child(cap_node)  # la animación de la gorra va en el espacio del modelo
	root.visible = false
	_pivot.add_child(root)
	# Altura en reposo (cuerpo + cabeza) para encuadrar la cámara.
	var aabb: AABB = (skel.get_child(0) as MeshInstance3D).get_aabb()
	var hb := head_model.surfaces
	if face >= 0 and not hb.is_empty():
		var fw := Transform3D.IDENTITY
		var b := face
		while b >= 0:
			fw = body.bones[b].rest * fw
			b = body.bones[b].parent
		for s in hb:
			for v in s.verts:
				aabb = aabb.expand(fw * v)
	var rests := []
	for bn in body.bones:
		rests.append(bn.rest)
	return {"root": root, "skel": skel, "rests": rests, "height": aabb.size.y, "min_y": aabb.position.y, "refs": [], "ratio": 1.0,
		"head": head_node, "dead_head": dead_node, "nocap": nocap_node, "cap": cap_node,
		"cap_rest": (cap_pair[1].bones[0].rest if cap_pair.size() == 2 and cap_pair[1] else Transform3D.IDENTITY)}


var _mvl_anim: PortUnityAnim
var _mvl_anim_small: PortUnityAnim
var _mvl_ctrl: PortUnityAnimator
var _mmim_ctrl: PortUnityAnimator   # Animator LargeMario del MMIM (referencia elegida para sus poderes)
var _mmim_anim: PortUnityAnim
var _mmim_anim_small: PortUnityAnim
## Formas cuyas transiciones (fundidos entre animaciones) manda el Animator del MMIM. Mario normal y de fuego
## también: la selección de animación sigue siendo la de la ROM, pero entre una y otra se funde con las
## duraciones del Animator (0–0,15 s) en vez de cortar. ROM_EXACT=1 vuelve a los cortes secos del original.
## Además, las poses de TODAS las formas salen del Animator del MMIM (_mmim_poses), no del selector de la ROM
## (salvo muerte y meta, que el MMIM no tiene). ROM_EXACT=1 o MMIM_DRIVE=0 devuelve el selector de la ROM.
static var MMIM_POWERS: Array = ["ice", "shell", "hammer", "propeller", "mini"] + ([] if OS.get_environment("ROM_EXACT") == "1" else ["", "fire"])
var _pv := -300.0   # propellerVelocity del MMIM (°/s)
var _mvl_last_throw := 0
var _prop_speed := 0.0   # grados/s de las aspas (PropellerSpinner)
const MVL_POWERS := ["ice", "shell", "hammer", "propeller", "mini"]
var _eye_mats: Array = []
var _blink_t := 240
var _spin_yaw: Array = []
var _cur_small := false


func _find(name: String):
	if OS.get_environment("ROM_ANIMS") == "":
		# Las animaciones del MMIM van primero (referencia elegida); lo que no tenga, de MvL y luego la ROM.
		var mu: PortUnityAnim = _mmim_anim_small if _cur_small else _mmim_anim
		if mu and mu.has(name):
			return mu
		var ua: PortUnityAnim = _mvl_anim_small if _cur_small else _mvl_anim
		if ua and ua.has(name):
			return ua
	for a in _anims:
		if a.has(name):
			return a
	return null


var _missing_last := ""
var _was_floor := true
var _land_t := 0
var _land_anim := "jumped"
var _crouch_t := 0
var _pound_land_t := 0
var _was_pound := false


## Animación según el estado, con las reglas medidas en el juego original (campo de animación
## de Mario en RAM): quieto `wait`, caminar `walk`, correr `run` y `b_dash` (ver abajo), saltar `jump` y caer `jump2` (a 0,5 fotogramas por tick),
## aterrizar parado `jumped`, agacharse `squat_start` + `stoop`.
## Devuelve [nombre, fotogramas de animación por tick de 60 Hz, en bucle].
func _pick_animation() -> Array:
	var m := mario
	if m.state == PortMario.State.PIPE:
		return ["walk", 2.0, true] if m.pipe_walk else ["wait", 1.0, true]
	var on_floor := m.is_on_floor()
	var speed := absf(m.velocity.x) / PortMario.F
	# Al aterrizar el original solo pone `jumped` si Mario no avanza (medido: aterrizando con
	# velocidad sigue con andar/correr). La velocidad del cuerpo puede quedar a 0 en el fotograma
	# del choque con el suelo: se mira también lo que avanzó.
	var moved := absf(m.global_position.x - _prev_x)
	_prev_x = m.global_position.x
	if on_floor and not _was_floor and maxf(speed, moved) < 0.1 and (m.input_axis == 0.0 or (speed < 0.01 and m.is_on_wall() and signf(m.get_wall_normal().x) == -signf(m.input_axis))) and m.state == PortMario.State.NORMAL:
		_land_t = 12
		if OS.get_environment("ANIMLOG") != "": print("LAND ", Engine.get_physics_frames() - 9, " spd ", speed, " moved ", moved, " in ", m.input_axis, " wall ", m.is_on_wall())
		# Medido (campo de animación en RAM): pequeño `small_jumped`; tras un doble salto `2jumped`.
		_land_anim = "small_jumped" if m.size == PortMario.Size.SMALL else ("2jumped" if _was_dj else "jumped")
	if _was_pound and on_floor:
		_pound_land_t = 6
	_was_pound = m.state == PortMario.State.POUND_FALL
	_was_floor = on_floor
	if on_floor:
		_was_dj = false
	else:
		_land_t = 0  # un salto corta el aterrizaje (no queda pendiente para el siguiente)
	if m.crouching:
		_crouch_t += 1
	else:
		_crouch_t = 0
	if m.is_mega():
		if not on_floor:
			return ["big_jump_st", 1.0, false]
		if speed < 0.05:
			return ["big_wait", 1.0, true]
		return ["big_walk", maxf(1.0, 2.0 * speed), true]
	if m.throw_t > _last_throw:
		_anim_name = ""  # nuevo lanzamiento: la animación empieza de cero
	_last_throw = m.throw_t
	if m.throw_t > 0 and m.state == PortMario.State.NORMAL:
		return ["firejmp", 1.0, false] if m.throw_air else ["fire_at", 1.0, false]
	if m.in_shell and _mvl_anim and _mvl_anim.has("shell_run"):
		return ["shell_in", 1.0, false]  # metido en el caparazón (animación del DS)
	# Hélice (estados del Animator del MMIM): taladro = spin_jump2; subiendo o girando = propeller_up;
	# cayendo = propellerflail a ×2,5.
	if m.propeller and m.prop_flying and m.state == PortMario.State.NORMAL:
		if m.prop_drill and _find("spin_jump2") != null:
			return ["spin_jump2", 1.0, true]
		if (m.prop_timer > 0.0 or m.prop_spin > 0.0 or m.velocity.y < 0.0) and _find("mmim:propeller_up") != null:
			return ["mmim:propeller_up", 1.0, true]
		if _find("mmim:propellerflail") != null:
			return ["mmim:propellerflail", 2.5, true]
	# Mini cayendo: estado `mini-falling` (zero_g_jump2).
	if m.mini and m.state == PortMario.State.NORMAL and not m.is_on_floor() and m.velocity.y >= 0.0 and m.throw_t == 0 \
			and _find("zero_g_jump2") != null:
		return ["zero_g_jump2", 1.0, false]
	# Traje de tanuki: animaciones de Mario de MMIM (coletazo y vuelo/planeo).
	if m.leaf and m.state == PortMario.State.NORMAL and _mvl_anim:
		# Como su Animator: planeo `tanookifly` a ×1,3 (el coletazo solo gira el modelo: ver _process).
		if not m.is_on_floor() and _mvl_anim.has("tanookifly") and Input.is_action_pressed("jump") and m.velocity.y > 0.0:
			return ["tanookifly", 1.3, true]
	match m.state:
		PortMario.State.DEAD:
			# Original: `dead_pose` en bucle (1/tick) mientras está quieto, luego `dead` a 1,5/tick.
			return ["dead_pose", 1.0, true] if m._state_t * PortMario.F <= 30.5 else ["dead", 1.5, false]
		PortMario.State.POUND_SPIN: return ["hipsr", 1.0, false]
		PortMario.State.POUND_FALL: return ["hipat", 1.0, false]
		PortMario.State.WALL_SLIDE: return ["wsld", 1.0, true]
		PortMario.State.GOAL:
			match m.goal_phase:
				0: return ["tree_start", 1.0, false] if m.goal_t < 19 else (["tree_pose", 1.0, false] if m.goal_t < 32 else ["tree_wait", 0.5, true])
				1: return ["goal_jump", 0.5, false]  # medido: 0,5
				2: return ["goal_jump_ed", 1.0, false] if m.goal_t < 52 else ["goal_puton_cap", 1.0, false]
				3: return ["run", 2.25, true]  # medido: empieza en el fotograma 11 y avanza 2,25
				_: return ["wait", 1.0, true]
	if _pound_land_t > 0:
		_pound_land_t -= 1
		return ["hiped", 1.0, false]
	if m.crouching:
		return ["squat_start", 1.0, false] if _crouch_t <= 2 else ["stoop", 1.0, false]
	if not on_floor:
		if m.triple_jump:
			return ["roll_jump", 0.5, false]  # medido: el contador de animación avanza 0,5 por fotograma
		if m.double_jump:
			# El original elige al azar la animación del doble salto (en la partida 2 salen 2jmp_b_1, con
			# el puño, y 2jmp_c_1, girando de frente); dura todo el salto, sin pasar a otra al caer.
			if not _was_dj:
				_dj_anim = "2jmp_b_1" if randf() < 0.5 else "2jmp_c_1"
			_was_dj = true
			# Medido: al acabar `2jmp_x_1` sigue `2jmp_x_2` hasta aterrizar.
			var a1 = _find(_dj_anim)
			if _anim_name == _dj_anim.replace("_1", "_2") or (_anim_name == _dj_anim and a1 and _frame >= a1.frames(_dj_anim) - 1):
				return [_dj_anim.replace("_1", "_2"), 0.5, false]
			return [_dj_anim, 0.5, false]
		_was_dj = false
		if m.velocity.y < 0.0:
			return ["jump_b", 0.5, false] if m.bounced else ["jump", 0.5, false]  # medido: tras pisar, `jump_b`
		return ["jump2", 0.5, false]
	# Derrape (medido en melonDS): `turn` a 1 (se queda en su último fotograma) mientras frena y
	# está parado; `trned` a 4 mientras arranca hacia el otro lado.
	if m.skid_state == 1 or m.skid_state == 2:
		return ["turn", 1.0, false]
	if m.skid_state == 3:
		return ["trned", 4.0, false]
	if _land_t > 0:
		_land_t -= 1
		return [_land_anim, 1.0, false]
	if speed < 0.01:
		return ["wait", 1.0, true]  # comparado con melonDS: el pequeño quieto no usa small_wait (gira la cabeza)
	# Medido en el original: b_dash a velocidad máxima (3,0 px/f) a 4,5 fotogramas/tick;
	# run por encima de 1,5 px/f a 1,5·v; walk a máx(2; 2,5·v − 0,105).
	if speed >= 2.999:
		return ["b_dash2", 4.5, true]
	if speed > 1.5:
		return ["b_dash", 1.5 * speed - 0.045, true]
	return ["run", maxf(2.0, 2.5 * speed - 0.105), true]


func _process(delta: float) -> void:
	if not _ok or mario == null:
		return
	var size := mario.size
	if mario.state == PortMario.State.GROWING:
		size = PortMario.Size.BIG if int(mario._state_t * 12.0) % 2 == 0 else PortMario.Size.SMALL
	_cur_small = size == PortMario.Size.SMALL  # clips del esqueleto que se ve
	var key = size
	if mario.fire_flash >= 0:
		delta = 0.0  # pausa: pose quieta, solo parpadean los colores
	var pw := mario.shown_power()
	if size == PortMario.Size.BIG and pw == "fire" and _models.has(FIRE):
		key = FIRE
	elif size == PortMario.Size.BIG and pw == "ice" and _models.has(ICE):
		key = ICE
	elif size == PortMario.Size.BIG and pw == "leaf" and _models.has(LEAF):
		key = LEAF
	elif size == PortMario.Size.BIG and pw == "hammer" and _models.has(HAMMER):
		key = HAMMER
	elif size == PortMario.Size.BIG and pw == "propeller" and _models.has(PROPELLER):
		key = PROPELLER
	_blink()
	if OS.get_environment("VPSHOTS") != "" and Engine.get_physics_frames() % int(OS.get_environment("VPSTEP") if OS.get_environment("VPSTEP") != "" else "6") == 0:
		_viewport.get_texture().get_image().save_png("%s/vp_%05d.png" % [OS.get_environment("VPSHOTS"), Engine.get_physics_frames()])
	if _tail:
		_tail.visible = size == PortMario.Size.BIG and pw == "leaf"
		# Guantes: los de puño (A), como las manos del Mario de MvL en estas animaciones; los B son
		# manos abiertas enormes que no encajan en ellas.
		for h in _hands:
			_hands[h].visible = h.begins_with("handA") and not (OS.get_environment("NOHAND") != "" and h.ends_with(OS.get_environment("NOHAND")))

		_tail_pose()
	if OS.get_environment("TAILSHOT") != "" and str(Engine.get_physics_frames()) in OS.get_environment("TAILSHOT").split(","):
		_viewport.get_texture().get_image().save_png("/tmp/tailshot.png" if not "," in OS.get_environment("TAILSHOT") else "/tmp/tailshot_%d.png" % Engine.get_physics_frames())

	var model: Dictionary = _models[key]
	for k in _models:
		_models[k].root.visible = _models[k] == model
	if _clip_mat:
		var door := mario.state == PortMario.State.GOAL and mario.goal_phase >= 3
		_clip_mat.set_shader_parameter("clip_x", mario._goal_x + DOOR_CLIP if door else 1e9)
	# La animación avanza por fotogramas de física (60 por segundo, como la DS), no por tiempo de
	# pantalla: así va a la misma velocidad con cualquier tasa de refresco.
	var phys := Engine.get_physics_frames()
	var ticks := clampi(phys - _last_phys, 0, 4) if _last_phys >= 0 else 1
	_last_phys = phys
	var pick: Array = _pick_animation() if ticks > 0 or _anim_name == "" else [_anim_name, _last_speed, _last_loop]
	# Con el caparazón azul el DS corre con sus propias animaciones (shell_run de MvL, el resto de la ROM).
	if mario.blue and SHELL_ANIMS.has(pick[0]) and _find(SHELL_ANIMS[pick[0]]) != null:
		pick = [SHELL_ANIMS[pick[0]], pick[1], pick[2]]
	# Cambios de animación como en el original (contador en RAM 0x21B6CCC, partida 2 entera):
	# los saltos cambian en el mismo fotograma y muestran 0 primero; el resto (andar, correr,
	# aterrizar, quieto, caer…) cambia un fotograma después y el primer valor ya es la velocidad.
	if ticks > 0 and pick[0] != _anim_name and _anim_name != "" and not pick[0] in IMMEDIATE and _pending != pick[0]:
		_pending = pick[0]
		pick = [_anim_name, _last_speed, _last_loop]
	elif ticks > 0:
		_pending = ""
	var anim = _find(pick[0])
	if anim == null:
		if OS.get_environment("MISSLOG") != "" and pick[0] != _missing_last:
			print("MISSING_ANIM ", pick[0], " power=", pw, " small=", _cur_small)
			_missing_last = pick[0]
		anim = _find("wait")
	if pick[0] != _anim_name:
		# Traje de tanuki: fundido entre animaciones con los tiempos del Animator de MMIM.
		var xd := _xfade_time(_anim_name, pick[0]) if key == LEAF and _anim_name != "" else 0.0
		if key != LEAF and _anim_name != "" and _mmim_ctrl and pw in MMIM_POWERS:
			xd = _mmim_ctrl.xfade(_anim_name, pick[0])  # fundidos del Animator del MMIM
		elif key == LEAF and xd == 0.0 and _anim_name != "" and _mmim_ctrl:
			xd = _mmim_ctrl.xfade(_anim_name, pick[0])  # el tanuki también usa los fundidos del MMIM
		if OS.get_environment("MISSLOG") != "" and _anim_name != "":
			print("XFADE ", pw, " ", _anim_name, " -> ", pick[0], " ", snappedf(xd, 0.001))
		_xf = {"anim": _find(_anim_name), "name": _anim_name, "frame": _frame, "speed": _last_speed,
			"loop": _last_loop, "t": 0.0, "dur": xd} if xd > 0.0 else {}
		_anim_name = pick[0]
		_frame = -float(pick[1]) if pick[0] in IMMEDIATE and pick[0] != "trned" else 0.0
		if pick[0] == "run" and mario.state == PortMario.State.GOAL:
			_frame += 11.0
	_last_speed = pick[1]
	_last_loop = pick[2]
	_frame += pick[1] * ticks
	var total: int = anim.frames(_anim_name) if anim and anim.has(_anim_name) else 1
	# La imagen del modelo sale con retraso respecto a la física (pose → esqueleto → SubViewport →
	# pantalla): se muestra la pose de LEAD fotogramas después para que coincida con el original.
	var fr := _frame + float(pick[1]) * LEAD
	var f := int(fr) % total if pick[2] else mini(int(fr), total - 1)
	var skel: Skeleton3D = model.skel
	var an_name: String = _anim_name if anim and anim.has(_anim_name) else "wait"
	# Fotograma fraccionario: la animación se interpola entre muestras (como el original, sin saltos).
	var ff := fmod(fr, float(total)) if pick[2] else minf(fr, float(total - 1))
	if OS.get_environment("ANIMLOG") != "": print("ANIM ", Engine.get_physics_frames() - 9, " ", _anim_name, " ", _frame, " ", pick[1])
	var poses: Array = anim.sample(an_name, ff, model.rests, model.refs, model.ratio) if anim else model.rests
	if not _xf.is_empty() and key != LEAF and not (_mmim_ctrl and pw in MMIM_POWERS):
		_xf = {}
	if not _xf.is_empty() and _xf.anim != null:
		_xf.frame += _xf.speed * ticks
		_xf.t += ticks / 60.0
		var w: float = clampf(_xf.t / _xf.dur, 0.0, 1.0)
		var ot: int = _xf.anim.frames(_xf.name)
		var of: float = fmod(_xf.frame, float(ot)) if _xf.loop else minf(_xf.frame, float(ot - 1))
		var old: Array = _xf.anim.sample(_xf.name, of, model.rests, model.refs, model.ratio)
		var mixed := []
		for i in poses.size():
			var a: Transform3D = old[i]
			var b: Transform3D = poses[i]
			var q := a.basis.get_rotation_quaternion().slerp(b.basis.get_rotation_quaternion(), w)
			mixed.append(Transform3D(Basis(q).scaled(a.basis.get_scale().lerp(b.basis.get_scale(), w)), a.origin.lerp(b.origin, w)))
		poses = mixed
		if w >= 1.0:
			_xf = {}
	if OS.get_environment("MMIM_CMP") != "" and _mmim_ctrl and ticks > 0 and key != LEAF and not mario.state in [PortMario.State.DEAD, PortMario.State.GOAL]:
		var mp: Array = _mmim_poses(model, ticks, _cur_small)
		var err := 0.0
		var n := mini(mp.size(), poses.size())
		for i in n:
			err += rad_to_deg((mp[i] as Transform3D).basis.get_rotation_quaternion().angle_to((poses[i] as Transform3D).basis.get_rotation_quaternion()))
		print("CMP ", pw, " ", _anim_name, " | ", _mmim_ctrl.state_name(), " ", snappedf(err / maxf(n, 1), 0.1))
	# Muerte: HandleDeathAnimation del MMIM hace Animator.Play("deadstart") (dead_pose → a 1,55 → deadtwist).
	var mm_dead: bool = mario.state == PortMario.State.DEAD and _mmim_ctrl != null and OS.get_environment("MMIM_DEATH") != "0"
	if mm_dead and not _mm_dead_was:
		_mmim_ctrl.play("deadstart")
	_mm_dead_was = mm_dead
	_mm_shear = []
	if OS.get_environment("ROM_EXACT") != "1" and OS.get_environment("MMIM_DRIVE") != "0" and _mmim_ctrl and (mm_dead or not mario.state in [PortMario.State.DEAD, PortMario.State.GOAL]):
		poses = _mmim_poses(model, ticks, _cur_small)
	# Las poses salen del mismo selector que el resto de poderes (como la flor de hielo y la Super Hoja);
	# los poderes del MMIM solo añaden sus animaciones propias y los fundidos de su Animator.
	if model.has("joff"):
		var jo: Array = model.joff
		for i in mini(poses.size(), jo.size()):
			var t0: Transform3D = poses[i]
			poses[i] = Transform3D(t0.basis, t0.origin + (jo[i] as Vector3))
	poses = _smooth_switch(poses, key, ticks)
	for i in poses.size():
		var t: Transform3D = poses[i]
		skel.set_bone_pose_position(i, t.origin)
		skel.set_bone_pose_rotation(i, t.basis.get_rotation_quaternion())
		skel.set_bone_pose_scale(i, t.basis.get_scale())
	_apply_shear(model)
	var dead := mario.state == PortMario.State.DEAD
	# Gorra en la mano solo mientras la animación de la gorra la mueve: antes (transformación nula)
	# y al quedar quieta otra vez sobre la cabeza (fotograma 108) se ve la cabeza con gorra.
	var cap_off := false
	var cp: Array = []
	if _anim_name == "goal_puton_cap" and model.cap != null and _cap_anim != null and not dead and f < 108:
		var cname := "s_goal_puton_cap" if size == PortMario.Size.SMALL else "goal_puton_cap"
		cp = _cap_anim.sample(cname, f, [model.cap_rest])
		cap_off = (cp[0] as Transform3D).origin.length() > 0.01
	if model.dead_head:
		# Con el modelo de MvL no hay cabeza de muerte aparte: sus ojos pasan al estado de muerte.
		var mvl_head: bool = model.has("mvl_head")
		model.dead_head.visible = dead and not mvl_head
		model.head.visible = (not dead or mvl_head) and not cap_off
	if _mmim_ctrl:
		_mmim_props(model, pw, ticks)
	else:
		_mvl_props(model, pw, ticks)
	if model.has("mvl_shell"):
		model.mvl_shell.visible = pw == "shell" and size == PortMario.Size.BIG
	if model.has("mvl_cap"):
		# Modelo de MvL: cabeza sin gorra y la gorra en la mano mientras está quitada.
		model.mvl_cap.visible = cap_off
		model.nocap.visible = cap_off
		if model.cap:
			model.cap.visible = false
	elif model.cap:
		model.nocap.visible = cap_off
		model.cap.visible = cap_off
		if cap_off:
			var ct: Transform3D = cp[0]
			if size == PortMario.Size.SMALL:
				# La gorra es el mismo modelo para los dos tamaños; en el pequeño (otra escala de
				# unidades) el original la dibuja más grande y más arriba: se escala todo su transform.
				var k := SMALL_CAP_K
				ct = Transform3D(ct.basis * Basis(Vector3.UP, deg_to_rad(SMALL_CAP_PITCH)).scaled(Vector3.ONE * k), ct.origin * Vector3(1.0, SMALL_CAP_Y, 1.0))
			(model.cap as Skeleton3D).set_bone_pose(0, ct)
	# Orientación: de perfil, algo girado hacia la cámara (0x3000 en la RAM del original); al morir
	# mira de frente. En la meta, giros medidos en melonDS (ángulo Y de Mario):
	# - agarrado al mástil, 29 fotogramas antes de saltar rodea el mástil hasta 0xC000;
	# - salta en 0x4000; ya en el suelo, al fotograma 31 gira de frente (0);
	# - al echar a andar: 0x2000 y luego 0x3000.
	# Los giros de la meta avanzan max(resto/10, 0x400) por fotograma.
	if dead:
		_pivot.rotation.y = 0.0
	elif mario.state == PortMario.State.GOAL:
		if delta > 0.0:
			match mario.goal_phase:
				0:
					if mario.goal_t >= PortMario.GOAL_HOLD - 29 and is_equal_approx(mario.global_position.y, mario._goal_bottom):
						_goal_yaw = _turn(_goal_yaw, 0xC000)
				1:
					_goal_yaw = 0x4000
				2:
					if mario.goal_t >= 31:
						_goal_yaw = _turn(_goal_yaw, 0)
				_:
					_goal_yaw = mini(_goal_yaw + 0x2000, 0x3000) if _goal_yaw < 0x3000 else 0x3000
		_pivot.rotation.y = _ds_angle(_goal_yaw)
	else:
		_goal_yaw = 0x3000
		var yaw := _ds_angle(0x3000) * mario.facing
		var mm_face := _mmim_drive_on()
		if mm_face:
			# HandleAnimations del MMIM (orientación del modelo en todos los estados que lleva el Animator).
			_mmim_facing(pw, ticks / 60.0)
			yaw = _pivot.rotation.y
		else:
			_mm_was = false
			_pivot.rotation.y = lerp_angle(_pivot.rotation.y, yaw, clampf(delta * 18.0, 0.0, 1.0))
		if not (mario.leaf and mario.tail_t > 0) and _slash:
			_slash.visible = false
		if mario.leaf and mario.tail_t > 0:
			# Coletazo: el giro de `3dLand-tail_attack` de MMIM (×1,5); sin él, una vuelta lineal.
			var k := float(PortMario.TAIL_TIME - mario.tail_t) * 1.5
			var turn := TAU * k / (PortMario.TAIL_TIME * 1.5)
			if _spin_yaw.size() > 1:
				var i := clampi(int(k), 0, _spin_yaw.size() - 1)
				var j := mini(i + 1, _spin_yaw.size() - 1)
				turn = deg_to_rad(lerpf(float(_spin_yaw[i]), float(_spin_yaw[j]), k - float(i)))
			_pivot.rotation.y = yaw + turn * mario.facing
			_slash_update(turn)
		if mario.in_shell and not mm_face:
			# HandleAnimations del MMIM: 2010,9 °/s × |vx| / velocidad máxima de carrera.
			_shell_spin += deg_to_rad(2010.9 * absf(mario.velocity.x) / 32.0 / 5.625 * ticks / 60.0)
			_pivot.rotation.y = yaw + _shell_spin * mario.facing
	_smooth_flush(model)
	if OS.get_environment("POPLOG") != "" and ticks > 0:
		# Salto entre fotogramas de la pose MOSTRADA (tras el suavizado): mayor giro de un hueso, en grados,
		# con el giro del modelo incluido.
		var skp: Skeleton3D = model.skel
		var gl := []
		for i in skp.get_bone_count():
			gl.append(_pivot.global_transform * skp.get_bone_global_pose(i))
		if _pop_prev.size() == gl.size() and _pop_key == key:
			var mx := 0.0
			var mb := 0
			for i in gl.size():
				var a := rad_to_deg((_pop_prev[i] as Transform3D).basis.get_rotation_quaternion().angle_to((gl[i] as Transform3D).basis.get_rotation_quaternion()))
				if a > mx:
					mx = a
					mb = i
			print("POP ", Engine.get_physics_frames(), " ", snappedf(mx, 0.1), " ", skp.get_bone_name(mb), " ", _mmim_ctrl.state_name() if _mmim_ctrl else _anim_name, " ", mario.state)
		_pop_prev = gl
		_pop_key = key
	if OS.get_environment("YAWLOG") != "":
		var si := skel.find_bone("spin")
		var fwd := (_pivot.global_transform.basis * skel.get_bone_global_pose(si).basis * Vector3(0, 0, 1))
		print("YAW ", Engine.get_physics_frames(), " ", snappedf(rad_to_deg(atan2(fwd.x, fwd.z)), 1.0), " pivot ", snappedf(rad_to_deg(_pivot.rotation.y), 1.0), " ", _mmim_ctrl.state_name() if _mmim_ctrl else "")
	# Encuadre: pies cerca del borde inferior.
	var h: float = model.height
	# Encuadre centrado en el modelo y con margen de sobra: en el triple salto (gira entero) o con
	# la gorra en la mano el modelo se salía del cuadro y salía recortado. El tamaño en pantalla no
	# cambia (lo compensa el factor de escala).
	var s := h * 2.2
	var cy: float = model.min_y + h * 0.5
	_camera.size = s
	_camera.position = Vector3(0, cy, 50)
	var target := (BIG_PX if size == PortMario.Size.BIG else SMALL_PX) * mario.mega_scale()
	var px_per_unit := float(V) / s
	var scale_f := target / (h * px_per_unit)
	# Se renderiza a la resolución final (como el 3D nativo de la DS): reducir 128 px con filtrado
	# lineal perdía detalle y los guantes salían como manchas blancas.
	# Con el zoom de la meta la DS dibuja a Mario más grande (más píxeles): igual aquí.
	var cam2d := get_viewport().get_camera_2d()
	var zk := cam2d.zoom.x if cam2d else 1.0
	# Vista ancha (CANVAS_ITEMS): se dibuja a la resolución real de la ventana (alta calidad);
	# en la vista DS, a la resolución de la DS.
	var win := get_window()
	var hq := 1.0
	if win and win.content_scale_mode == Window.CONTENT_SCALE_MODE_CANVAS_ITEMS and win.content_scale_size.y > 0:
		hq = maxf(1.0, float(win.size.y) / win.content_scale_size.y)
	if OS.get_environment("TAILSHOT") != "":  # pruebas: render grande del modelo
		hq = 6.0
	_sprite.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR if hq > 1.0 else CanvasItem.TEXTURE_FILTER_NEAREST
	var px := clampi(roundi(V * scale_f * zk * hq), 8, V * 8)
	if _viewport.size.x != px:
		_viewport.size = Vector2i(px, px)
	_sprite.scale = Vector2.ONE * (scale_f * V / px)
	_sprite.position = Vector2(0, -(cy - model.min_y) * px_per_unit * scale_f)  # pies en el origen
	# Medido en la ROM (b2, golpe a 635): 125 fotogramas tras la pausa; oculto 3, luego alterna de 4 en 4
	# (visible primero) durante 92 fotogramas y por último de 2 en 2 (oculto primero) hasta el fotograma 125.
	var blink := false
	if mario.invulnerable > 0.0:
		var e := int(round(PortMario.INVULN_FRAMES - mario.invulnerable * 60.0)) - 3
		if e < 0:
			blink = false
		elif e < 3:
			blink = true
		elif e < 95:
			blink = ((e - 3) / 4) % 2 == 1
		else:
			blink = ((e - 95) / 2) % 2 == 0
	visible = not blink
	# Estrella: arcoíris (`RainbowEnabled` del MMIM); en los últimos 2 s parpadea entre arcoíris y normal.
	if mario.star_t > 0.0 and (mario.star_t > 2.0 or int(mario.star_t * 8.0) % 2 == 0):
		_sprite.self_modulate = Color.from_hsv(fposmod(Time.get_ticks_msec() / 400.0, 1.0), 0.6, 1.0) * 1.35
	else:
		_sprite.self_modulate = Color(1, 1, 1)


## Super Hoja: traje de tanuki de MiiBumm's Mega Item Mod (capucha en la cabeza y cola en `spin`, con
## las animaciones de cola del mod). El giro del coletazo hace girar a todo Mario.
var _tail: Node3D
var _tail_mesh: MeshInstance3D


func _make_tail(m: Dictionary) -> Node3D:
	var skel: Skeleton3D = m.skel
	# Cola del traje de tanuki de MMIM, colocada por el importador respecto a su hueso.
	var cd := PortModAssets.character_dir
	PortModAssets.character_dir = "luigi/" if character == "luigi" else ""
	_mod_mesh("scarf", skel)  # pañuelo del mod (el de Luigi si está)
	PortModAssets.character_dir = cd
	# Luigi con la Super Hoja es kitsune en el MMIM: su cola de zorro (su cuerpo ya trae manos).
	if character == "luigi" and PortModAssets.json("luigi/kitsune_tail.json") != null:
		var kt := _mod_mesh("luigi/kitsune_tail", skel)
		if kt:
			_tail_mesh = kt.get_child(0)
			_tail_data = PortModAssets.json("luigi/kitsune_tail.json")
		return kt
	# Guantes del traje (MMIM): puños (A) y manos abiertas (B); el mod cambia entre ellos por script.
	for h in ["handA_l", "handA_r", "handB_l", "handB_r"]:
		var n := _mod_mesh(h, skel)
		if n:
			_hands[h] = n
	var tail := _mod_mesh("tail", skel)
	if tail:
		_tail_mesh = tail.get_child(0)
		_tail_data = PortModAssets.json("tail.json")
	return tail


## Malla de MMIM (`<name>.json` + `<name>.png`, vértices en el espacio del modelo de la DS relativos al
## hueso) colgada de ese hueso: se deshace el giro de reposo del hueso para que los ejes sean los del modelo.
func _mod_mesh(name: String, skel: Skeleton3D, tex_name := "") -> Node3D:
	var d = PortModAssets.json(name + ".json")
	if d == null or skel.find_bone(String(d.bone)) < 0:
		return null
	var mat := StandardMaterial3D.new()
	mat.albedo_texture = PortModAssets.tex(tex_name if tex_name != "" else name + ".png")
	mat.albedo_color = Color(MOD_GAIN, MOD_GAIN, MOD_GAIN)
	mat.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	mat.cull_mode = BaseMaterial3D.CULL_DISABLED
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR
	var mi := MeshInstance3D.new()
	mi.mesh = _mod_arrays(d, d.v)
	mi.material_override = mat
	var holder := Node3D.new()
	holder.add_child(mi)
	var bi := skel.find_bone(String(d.bone))
	if d.get("space", "") == "model":  # vértices en el espacio del modelo en reposo
		holder.transform = skel.get_bone_global_rest(bi).affine_inverse()
	else:
		holder.basis = skel.get_bone_global_rest(bi).basis.orthonormalized().inverse()
	var att := BoneAttachment3D.new()
	att.bone_name = String(d.bone)
	skel.add_child(att)
	att.add_child(holder)
	return holder


static func _mod_arrays(d: Dictionary, verts: Array) -> ArrayMesh:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for f in d.f:
		for k in [0, 2, 1]:
			var i: int = f[k]
			var uv: Array = d.uv[i] if i < d.uv.size() else [0, 0]
			st.set_uv(Vector2(uv[0], 1.0 - uv[1]))
			var v: Array = verts[i]
			st.add_vertex(Vector3(v[0], v[1], v[2]))
	st.generate_normals()
	return st.commit()


var _tail_data = null
var _hands := {}
var _tail_anim := ""
var _tail_f := 0


## Cola: animaciones del propio mod (`tailwait` en reposo, `tailattack` en el coletazo, `tailfly` al
## planear o volar), a 60 fotogramas por segundo como en el mod.
var _tail_xf := {}


func _tail_pose() -> void:
	if not _tail or not _tail.visible or _tail_data == null or not _tail_data.has("anims"):
		return
	var name := "tailwait"
	if mario.tail_t > 0:
		name = "tailattack"
	elif not mario.is_on_floor() and Input.is_action_pressed("jump") and mario.velocity.y > 0.0:
		name = "tailfly"
	if not _tail_data.anims.has(name):
		return
	if name != _tail_anim:
		# Fundidos de la capa de la cola en MMIM: → planear 0,1 s; planear → caer 0,21; coletazo → 0,1.
		var dur: float = {"tailfly": 0.1}.get(name, 0.21 if _tail_anim == "tailfly" else (0.1 if _tail_anim == "tailattack" else 0.0))
		_tail_xf = {"name": _tail_anim, "f": _tail_f, "t": 0.0, "dur": dur} if dur > 0.0 and _tail_anim != "" else {}
		_tail_anim = name
		_tail_f = 0
	var frames: Array = _tail_data.anims[name]
	var verts: Array = frames[_tail_f % frames.size()]
	if not _tail_xf.is_empty():
		_tail_xf.t += 1.0 / 60.0
		var w: float = clampf(_tail_xf.t / _tail_xf.dur, 0.0, 1.0)
		var of: Array = _tail_data.anims[_tail_xf.name]
		var ov: Array = of[_tail_xf.f % of.size()]
		_tail_xf.f += 1
		var mix := []
		for i in verts.size():
			var a: Array = ov[i]
			var b: Array = verts[i]
			mix.append([lerpf(a[0], b[0], w), lerpf(a[1], b[1], w), lerpf(a[2], b[2], w)])
		verts = mix
		if w >= 1.0:
			_tail_xf = {}
	_tail_mesh.mesh = _mod_arrays(_tail_data, verts)
	_tail_f += 1



## Mario de Mario vs Luigi: cuerpo, cabeza con gorra y cabeza sin gorra, con los pesos de sus huesos
## sobre el esqueleto de la DS (sus poses de enlace son el reposo de la DS). `atlas` es la textura de la
## forma (normal, fuego, hielo o el traje de tanuki de MMIM, que usa el mismo mapa de texturas).
## Ojos del MMIM (`mario_eyes`, 5 capas de 16×32): se apilan las 4 primeras (abiertos, entornados,
## cerrados, boca abierta/muerto) en el mismo formato que los ojos de MvL.
static var _mm_eyes: Texture2D


static func _mm_eyes_tex() -> Texture2D:
	if _mm_eyes == null:
		var st := Image.create(16, 128, false, Image.FORMAT_RGBA8)
		for k in 4:
			var t: Texture2D = PortModAssets.tex("mmim_large_mat_mario_eyes_%d.png" % k)
			if t:
				st.blit_rect(t.get_image(), Rect2i(0, 0, 16, 32), Vector2i(0, 32 * k))
		_mm_eyes = ImageTexture.create_from_image(st)
	return _mm_eyes


## True si están los recursos del Mario grande y pequeño propios del MMIM (mmim_large/small.json y texturas).
static func mmim_body_available() -> bool:
	if PortModAssets.character_dir != "":   # Luigi: su pequeño usa la textura del grande
		return OS.get_environment("ROM_EXACT") != "1" and PortModAssets.json("mmim_large.json") != null \
			and PortModAssets.json("mmim_small.json") != null and PortModAssets.tex("mmim_large_mat_mario_eyes_0.png") != null
	return OS.get_environment("ROM_EXACT") != "1" and OS.get_environment("MMIM_BODY") != "0" \
		and PortModAssets.json("mmim_large.json") != null and PortModAssets.json("mmim_small.json") != null \
		and PortModAssets.tex("mmim_large_mat_mario_eyes_0.png") != null and PortModAssets.tex("mmim_small_mat_mario_small_body_0.png") != null


## Proporciones propias (Luigi del MMIM, más alto que Mario): cuánto hay que mover la posición local de
## cada hueso para que en reposo quede en la articulación de su malla. Se suma a la pose de la animación,
## así las animaciones son las mismas pero con sus piernas, cuerpo y cabeza a su altura.
func _joint_offsets(skel: Skeleton3D, bones: Array, joints: Array) -> Array:
	var jm := {}
	for bi in mini(bones.size(), joints.size()):
		var idx := skel.find_bone(String(bones[bi]))
		if idx >= 0 and joints[bi] is Array and not jm.has(idx):
			jm[idx] = Vector3(joints[bi][0], joints[bi][1], joints[bi][2])
	var n := skel.get_bone_count()
	var g := []
	g.resize(n)
	var off := []
	off.resize(n)
	for _pass in n:   # en orden de padres (sin suponer el orden de los índices)
		var done := true
		for i in n:
			if g[i] != null:
				continue
			var p := skel.get_bone_parent(i)
			if p >= 0 and g[p] == null:
				done = false
				continue
			var pr := skel.get_bone_global_rest(p) if p >= 0 else Transform3D()
			var gp: Vector3 = g[p] if p >= 0 else Vector3.ZERO
			var rl := skel.get_bone_rest(i).origin
			g[i] = jm[i] if jm.has(i) else gp + pr.basis * rl
			var want: Vector3 = pr.basis.inverse() * ((g[i] as Vector3) - gp) if p >= 0 else g[i]
			off[i] = want - rl
		if done:
			break
	for i in n:
		if off[i] == null:
			off[i] = Vector3.ZERO
	return off


func _use_mvl(m: Dictionary, parts: Dictionary, atlas: String, hood := false, small := false, mm := false) -> void:
	var skel: Skeleton3D = m.skel
	var made := {}
	for part in ["body", "head_cap", "head_nocap"]:
		if not parts.has(part):
			continue
		var d: Dictionary = parts[part]
		var skin := Skin.new()
		var joints: Array = d.get("joints", [])
		for bi in d.bones.size():
			var b := String(d.bones[bi])
			var rest := skel.get_bone_global_rest(maxi(skel.find_bone(b), 0))
			# Malla con sus propias articulaciones (Luigi del MMIM): cada trozo se lleva a la articulación
			# del esqueleto del juego (mismo giro de reposo), así dobla donde dobla el esqueleto.
			if bi < joints.size() and joints[bi] is Array:
				var j: Array = joints[bi]
				rest = Transform3D(rest.basis, Vector3(j[0], j[1], j[2]))
			skin.add_named_bind(b, rest.affine_inverse())
		if not joints.is_empty():
			m["joff"] = _joint_offsets(skel, d.bones, joints)
		var mesh := ArrayMesh.new()
		for si in d.subs.size():
			var st := SurfaceTool.new()
			st.set_skin_weight_count(SurfaceTool.SKIN_4_WEIGHTS)
			st.begin(Mesh.PRIMITIVE_TRIANGLES)
			for t in d.subs[si]:
				for k in [0, 2, 1]:
					var i: int = t[k]
					var uv: Array = d.uv[i]
					st.set_uv(Vector2(uv[0], 1.0 - uv[1]))
					st.set_bones(PackedInt32Array([int(d.i[i][0]), int(d.i[i][1]), int(d.i[i][2]), int(d.i[i][3])]))
					st.set_weights(PackedFloat32Array([d.w[i][0], d.w[i][1], d.w[i][2], d.w[i][3]]))
					var v: Array = d.v[i]
					st.add_vertex(Vector3(v[0], v[1], v[2]))
			st.generate_normals()
			st.commit(mesh)
			var mname := String(d.mats[si][0]) if d.has("mats") else ("mat_mario_eyes" if si == 0 and d.subs.size() > 1 else "body")
			var tex: Texture2D = PortModAssets.tex(atlas)
			if mm:
				if mname == "mat_mario_small_body":
					tex = PortModAssets.tex("mmim_small_mat_mario_small_body_0.png")
				elif mname == "mat_mario_small_head":
					tex = PortModAssets.tex("mmim_small_mat_mario_small_head_0.png")
				elif mname == "mat_mario_eyes":
					tex = _mm_eyes_tex()
			elif mname == "mat_mario_eyes":
				tex = PortModAssets.tex("mvl_eyes.png")
			elif mname == "mat_mario_eyes_nocap":
				tex = PortModAssets.tex("mvl_eyes_nocap.png")
			elif mname == "mat_mario_head_nocap":
				tex = PortModAssets.tex("mvl_head.png")
			if mname.begins_with("mat_mario_eyes"):
				# Ojos de MvL: 4 estados apilados (abiertos, entornados, cerrados, enfadados) y repetición
				# en espejo en horizontal: se muestran los abiertos.
				var sm := ShaderMaterial.new()
				sm.shader = _eyes_shader()
				sm.set_shader_parameter("tex", tex)
				sm.set_shader_parameter("gain", MOD_GAIN)
				mesh.surface_set_material(si, sm)
				_eye_mats.append(sm)
				continue
			if mname == "mat_mario_head_nocap":
				# La cabeza sin gorra repite su textura en espejo (como la DS): sus UV van de 0,6 a 4,4.
				var hm := ShaderMaterial.new()
				hm.shader = _mirror_shader()
				hm.set_shader_parameter("tex", tex)
				hm.set_shader_parameter("gain", MOD_GAIN)
				mesh.surface_set_material(si, hm)
				continue
			var mat := StandardMaterial3D.new()
			mat.cull_mode = BaseMaterial3D.CULL_DISABLED
			mat.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
			mat.shading_mode = BaseMaterial3D.SHADING_MODE_PER_VERTEX
			mat.albedo_color = Color(MOD_GAIN, MOD_GAIN, MOD_GAIN)
			mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR
			mat.albedo_texture = tex
			mesh.surface_set_material(si, mat)
		var mi := MeshInstance3D.new()
		mi.mesh = mesh
		mi.skin = skin
		skel.add_child(mi)
		mi.skeleton = NodePath("..")
		made[part] = mi
		if not m.has("skins"):
			m["skins"] = []
		var orig := []
		var idx := []
		for j in skin.get_bind_count():
			orig.append(skin.get_bind_pose(j))
			idx.append(skel.find_bone(String(skin.get_bind_name(j))))
		m.skins.append({"skin": skin, "orig": orig, "idx": idx})
	if not made.has("body"):
		return
	m["mvl_head"] = true
	# Fuera la malla y las cabezas de la ROM (la cabeza al morir y la gorra suelta de la meta se quedan).
	(skel.get_child(0) as MeshInstance3D).visible = false
	if m.head:
		m.head.visible = false
	if hood or mm:
		# Malla entera con cabeza (traje de tanuki y cuerpo propio del MMIM): sin cabezas aparte; la de morir sigue siendo la de la ROM.
		var dummy := Node3D.new()
		skel.add_child(dummy)
		m.head = dummy
		if m.nocap:
			m.nocap.visible = false
			m.nocap = Node3D.new()
			skel.add_child(m.nocap)
		if hood:
			return
	# Gorra en la mano de MvL para la meta (con la textura de gorra de cada forma).
	var capn := _mod_mesh("mvl_cap_in_hand", skel, atlas.replace("_all", "_cap")) if not small and not mm else null
	if capn:
		capn.visible = false
		m["mvl_cap"] = capn
	# Caparazón azul de MvL (hueso `spin`): solo con el Mario grande normal.
	var shn := _mod_mesh("mvl_blue_shell", skel, "blue_shell.png") if not small and not hood and (atlas == "mvl_all.png" or (mm and atlas == "mmim_body_0.png")) else null
	if shn:
		shn.visible = false
		m["mvl_shell"] = shn
	# Traje de Martillo: casco (cabeza) y caparazón (espalda); hélice: sombrero con hélice (cabeza).
	if not small and atlas == "mmim_body_6.png":
		# Traje de martillo del MMIM: hammerHelmet = hammer_helmet, hammerChestplate = hammer_shell.
		var mh := _mod_mesh("mmim_hammer_helmet", skel)
		var ms := _mod_mesh("mmim_hammer_shell", skel)
		if mh:
			m["mvl_helmet"] = mh
		if ms:
			m["mvl_hshell"] = ms
	if not small and atlas == "mmim_body_2.png":
		# Hélice del MMIM: propellerHelmet = PropellerHat (polygon0.001), propeller = polygon3.001.
		var mph := _mod_mesh("mmim_polygon0_001", skel)
		if mph:
			m["mvl_prop_hat"] = mph
		var mpr := _mod_mesh("mmim_polygon3_001", skel)
		if mpr:
			m["mvl_prop"] = mpr
			var d2 = PortModAssets.json("mmim_polygon3_001.json")
			mpr.set_meta("pivot", Vector3(d2.pivot[0], d2.pivot[1], d2.pivot[2]))
			mpr.set_meta("axis", Vector3(d2.axis[0], d2.axis[1], d2.axis[2]).normalized())
	if not small and atlas == "mvl_all_hammersuit.png":
		var hh := _mod_mesh("mvl_hammer_helmet", skel, "hammer_helmet.png")
		var hs := _mod_mesh("mvl_hammer_shell", skel, "hammer_shell.png")
		var ht := _mod_mesh("mvl_hammer_tuck", skel, "hammer_shell.png")
		if ht:
			m["mvl_htuck"] = ht
		if hh:
			m["mvl_helmet"] = hh
		if hs:
			m["mvl_hshell"] = hs
	if not small and atlas == "mvl_all_propellersuit.png":
		var ph := _mod_mesh("mvl_propeller_hat", skel, "propeller_hat.png")  # PropellerHat/polygon0 (sobre head_cap, como en MvL)
		if ph:
			m["mvl_prop_hat"] = ph
		var pr := _mod_mesh("mvl_propeller", skel, "propeller_hat.png")
		if pr:
			m["mvl_prop"] = pr
			var d = PortModAssets.json("mvl_propeller.json")
			pr.set_meta("pivot", Vector3(d.pivot[0], d.pivot[1], d.pivot[2]))
			pr.set_meta("axis", Vector3(d.axis[0], d.axis[1], d.axis[2]).normalized())
	if made.has("head_cap"):
		m.head = made.head_cap
	if m.nocap and made.has("head_nocap"):
		m.nocap.visible = false
		m.nocap = made.head_nocap
		m.nocap.visible = false


static var _eyes_sh: Shader


static func _eyes_shader() -> Shader:
	if _eyes_sh == null:
		_eyes_sh = Shader.new()
		_eyes_sh.code = """shader_type spatial;
render_mode cull_disabled, vertex_lighting;
uniform sampler2D tex : filter_nearest, repeat_disable;
uniform float gain = 1.0;
uniform float state = 0.0;
void fragment() {
	float u = UV.x;
	u = mod(u, 2.0);
	if (u > 1.0) { u = 2.0 - u; }
	vec4 c = texture(tex, vec2(u, (clamp(UV.y, 0.0, 1.0) + state) * 0.25));
	if (c.a < 0.5) { discard; }
	ALBEDO = c.rgb * gain;
}
"""
	return _eyes_sh


## Parpadeo como en MvL (MarioPlayerAnimator): cada 3–9 s, entornados, cerrados y entornados 0,1 s
## (6 fotogramas) cada uno. Muerto o golpeado: ojos de muerte (cuarto estado).
func _blink() -> void:
	if _eye_mats.is_empty() or Engine.get_physics_frames() == _last_blink_frame:
		return
	_last_blink_frame = Engine.get_physics_frames()
	_blink_t -= 1
	var st := 0.0
	if _blink_t <= 18 and _blink_t > 0:
		st = 1.0 if (_blink_t > 12 or _blink_t <= 6) else 2.0
	elif _blink_t <= 0:
		_blinks += 1
		_blink_t = 180 + (_blinks * 157) % 360  # 3–9 s, sin azar: las repeticiones salen iguales
	if mario.state == PortMario.State.DEAD:
		st = 3.0
	for sm in _eye_mats:
		(sm as ShaderMaterial).set_shader_parameter("state", st)


var _last_blink_frame := -1
var _blinks := 0


static var _mirror_sh: Shader


static func _mirror_shader() -> Shader:
	if _mirror_sh == null:
		_mirror_sh = Shader.new()
		_mirror_sh.code = """shader_type spatial;
render_mode cull_disabled, vertex_lighting;
uniform sampler2D tex : filter_nearest, repeat_disable;
uniform float gain = 1.0;
vec2 mirror(vec2 uv) {
	vec2 m = mod(uv, 2.0);
	return vec2(m.x > 1.0 ? 2.0 - m.x : m.x, m.y > 1.0 ? 2.0 - m.y : m.y);
}
void fragment() {
	vec4 c = texture(tex, mirror(UV));
	if (c.a < 0.5) { discard; }
	ALBEDO = c.rgb * gain;
}
"""
	return _mirror_sh


## Destello del coletazo (`tailslash` de MMIM): un arco en un anillo aplanado a la altura de la cintura
## que sigue a la cola mientras Mario gira (la cola va detrás: ángulo del giro + 180°).
var _slash: Node2D
var _slash_spr: Sprite2D


func _slash_update(turn: float) -> void:
	if _slash == null:
		var t := PortModAssets.tex("tailslash.png")
		if t == null:
			return
		_slash = Node2D.new()
		_slash.scale = Vector2(1.0, 0.35)
		_slash_spr = Sprite2D.new()
		_slash_spr.texture = t
		_slash_spr.scale = Vector2(0.6, 0.6)
		var sh := Shader.new()
		sh.code = "shader_type canvas_item;\nvoid fragment() { vec4 c = texture(TEXTURE, UV); COLOR = vec4(vec3(1.0), c.a * smoothstep(0.2, 0.9, max(c.r, max(c.g, c.b))) * COLOR.a); }\n"
		var mat := ShaderMaterial.new()
		mat.shader = sh
		_slash_spr.material = mat
		_slash.add_child(_slash_spr)
		_slash.z_index = 1
		add_child(_slash)
	_slash.visible = true
	_slash.position = Vector2(0, -10)
	# Cola detrás de Mario: en pantalla x = −facing·cos(giro), profundidad = sin(giro).
	var a := atan2(sin(turn), -cos(turn) * mario.facing)
	_slash_spr.rotation = a + PI / 2.0
	_slash.modulate.a = clampf(float(mario.tail_t) / 6.0, 0.0, 1.0)


## Parámetros del Animator como los pone MarioPlayerAnimator.UpdateAnimatorVariables (MvL), a partir
## del estado del port. Velocidades en unidades de MvL por segundo (1 u = 32 px).
func _mvl_params(m: PortMario) -> void:
	var c := _mvl_ctrl
	var on_floor := m.is_on_floor() or m._coyote > 0.0
	var right := Input.is_action_pressed("move_right") and m.input_enabled
	var left := Input.is_action_pressed("move_left") and m.input_enabled
	var flying: bool = m.propeller and m._prop_used and not m.is_on_floor()
	c.params["dead"] = m.state == PortMario.State.DEAD
	c.params["onLeft"] = m.state == PortMario.State.WALL_SLIDE and m._wall_dir < 0
	c.params["onRight"] = m.state == PortMario.State.WALL_SLIDE and m._wall_dir > 0
	c.params["onGround"] = on_floor
	c.params["invincible"] = m.star_t > 0.0
	c.params["skidding"] = m.skid_state == 1
	c.params["propeller"] = flying
	c.params["propellerSpin"] = flying and m.prop_spin > 0.0
	c.params["propellerStart"] = flying and m.prop_timer > 0.0
	c.params["crouching"] = m.crouching
	c.params["groundpound"] = m.state == PortMario.State.POUND_SPIN or m.state == PortMario.State.POUND_FALL
	c.params["sliding"] = false
	c.params["knockback"] = m.knockback
	c.params["facingRight"] = _mm_facing_right(m)
	c.params["flying"] = false
	c.params["drill"] = m.prop_drill
	c.params["doublejump"] = m.double_jump
	c.params["triplejump"] = m.triple_jump
	c.params["holding"] = false
	c.params["pipe"] = m.state == PortMario.State.PIPE
	c.params["blueshell"] = m.blue
	c.params["mini"] = m.mini
	c.params["mega"] = m.mega_frames > 0
	# inShell || (BlueShell && (crouching || groundpound || sliding) && groundpoundCounter <= 0,15). El
	# agachado del MMIM se evalúa en el mismo fotograma en que aterriza (aquí, un fotograma después).
	var crouch_now := m.crouching or (on_floor and m.input_enabled and Input.is_action_pressed("move_down") and m.state == PortMario.State.NORMAL)
	c.params["inShell"] = m.in_shell or (m.blue and (crouch_now or c.params["groundpound"]))
	c.params["turnaround"] = c_turn(m)
	c.params["swimming"] = false
	c.params["a_held"] = m._jump_held
	c.params["pushing"] = false
	c.params["frozen"] = false
	c.params["taunt"] = false
	var vx := absf(m.velocity.x) / 32.0
	if flying:
		vx = 2.0
	elif m.mega_frames > 0 and (left or right):
		vx = 4.5
	elif left != right and not m.is_on_wall():
		vx = maxf(vx, 2.0)
	if vx < 0.03:
		vx = 0.0
	c.params["velocityX"] = vx
	c.params["velocityY"] = -m.velocity.y / 32.0
	c.params["velocityMagnitude"] = m.velocity.length() / 32.0
	if m.throw_t > _mvl_last_throw:
		c.set_trigger("fireball")
	_mvl_last_throw = m.throw_t


var _mvl_pose: Array = []

func _mvl_poses(model: Dictionary, ticks: int, small: bool) -> Array:
	var ua: PortUnityAnim = _mvl_anim_small if small else _mvl_anim
	_mvl_ctrl.use_size(small)
	if ticks > 0:
		_mvl_params(mario)
		for _i in ticks:
			_mvl_ctrl.update(1.0 / 60.0, func(): return _mvl_pose)
	var d := _mvl_ctrl.layers_to_draw()
	var cur: Array = _mvl_sample(ua, d.cur, model)
	if d.has("src"):
		var src: Array = d.src if d.src is Array else _mvl_sample(ua, d.src, model)
		var w: float = d.w
		var mixed := []
		for i in cur.size():
			var a: Transform3D = src[i] if i < src.size() else cur[i]
			var b: Transform3D = cur[i]
			var q := a.basis.get_rotation_quaternion().slerp(b.basis.get_rotation_quaternion(), w)
			mixed.append(Transform3D(Basis(q).scaled(a.basis.get_scale().lerp(b.basis.get_scale(), w)), a.origin.lerp(b.origin, w)))
		cur = mixed
	_mvl_pose = cur
	if OS.get_environment("ANIMLOG") != "":
		print("MVL ", Engine.get_physics_frames(), " ", _mvl_ctrl.state_name(), " ", d.cur.get("key", ""), " ", snappedf(d.cur.get("frame", 0.0), 0.01), " w=", snappedf(d.w, 0.01))
	return cur


func _mvl_sample(ua: PortUnityAnim, info: Dictionary, model: Dictionary) -> Array:
	if info.is_empty() or ua == null or not ua.has(info.key):
		return model.rests
	var p := ua.sample_native(info.key, info.frame)
	return p if not p.is_empty() else model.rests


## Objetos de cada poder (AdditionalGameObjects de PowerupVisuals en MvL) y la capa "Additional Object
## Toggles" del Animator; las aspas giran como PropellerSpinner (−300 °/s, −2500 °/s al usar la hélice,
## aceleración 1200 °/s²) sobre su eje Z local.
func _mvl_props(model: Dictionary, pw: String, ticks: int) -> void:
	var tg := {}
	if _mvl_ctrl and pw in MVL_POWERS:
		tg = _mvl_ctrl.toggles()
	var hammer := pw == "hammer"
	if model.has("mvl_helmet"):
		model.mvl_helmet.visible = hammer and tg.get("HammerHelmet", true)
	if model.has("mvl_hshell"):
		model.mvl_hshell.visible = hammer and tg.get("HammerShell", true)
	if model.has("mvl_htuck"):
		model.mvl_htuck.visible = hammer and tg.get("HammerTuckShell", false)
	if model.has("mvl_prop"):
		var dt := ticks / 60.0
		if mario._prop_used:
			_prop_speed = -2500.0
		else:
			_prop_speed = move_toward(_prop_speed, -300.0, 1200.0 * dt)
		_prop_ang += _prop_speed * dt
		var piv: Vector3 = model.mvl_prop.get_meta("pivot")
		var ax: Vector3 = model.mvl_prop.get_meta("axis")
		var r := Basis(ax, -deg_to_rad(_prop_ang))  # Unity es de mano izquierda: el giro cambia de signo al pasar al espacio de la DS
		model.mvl_prop.get_child(0).transform = Transform3D(r, piv - r * piv)


## Orientación del modelo como MarioPlayerAnimator.SetFacingDirection + InterpolateFacingDirection de MvL.
## En MvL 180° es de frente y el ángulo crece al revés que aquí: giro del port = 180° − ángulo de MvL.
var _mvl_yaw := 0.0  # grados de MvL

var _mvl_was := false

func _mvl_facing(pw: String, dt: float) -> void:
	var m := mario
	if not _mvl_was:
		_mvl_yaw = 180.0 - rad_to_deg(_pivot.rotation.y)
		_mvl_was = true
	var ang := 90.0 if pw == "shell" else (78.75 if m.mega_frames > 0 else 67.5)
	var ar := 180.0 - ang
	var al := 180.0 + ang
	var target := _mvl_yaw
	var instant := false
	var st := _mvl_ctrl.state_name()
	if m.state == PortMario.State.PIPE:
		target = ar if m.facing > 0 else al
		instant = true
	elif m.in_shell:
		var pct := absf(m.velocity.x) / 32.0 / 5.625 * dt  # WalkMaxVelocity[RunSpeedStage]
		target = _mvl_yaw + pct * 2010.9 * (-1.0 if m.facing > 0 else 1.0)
		instant = true
	elif m.skid_state == 1 or m.skid_state == 3 or st == "turnaround":
		var flip := (m.facing > 0) != (st == "turnaround" or m.skid_state == 1)
		target = al if flip else ar
		instant = true
	elif m.prop_flying:
		var r := -1200.0 - m.prop_timer * 1400.0 - (900.0 if m.prop_drill else 0.0) \
			+ (700.0 if m.prop_spin == 0 and m.velocity.y > 0.0 else 0.0)
		target = _mvl_yaw + r * dt
		instant = true
	elif m.state == PortMario.State.WALL_SLIDE:
		target = ar if m._wall_dir > 0 else al
	else:
		target = ar if m.facing > 0 else al
	if instant:
		_mvl_yaw = target
	else:
		var d := wrapf(target - _mvl_yaw, -180.0, 180.0)
		_mvl_yaw += clampf(d, -2000.0 * dt, 2000.0 * dt)  # Quaternion.RotateTowards a 2000 °/s
	_mvl_yaw = wrapf(_mvl_yaw, 0.0, 360.0)
	_pivot.rotation.y = deg_to_rad(180.0 - _mvl_yaw)


# ---------------------------------------------------------------------------------------------
# MMIM (MiiBumm's Mega Item Mod, base MvL 1.7): Animator `LargeMario` del MMIM y
# PlayerAnimationController (UpdateAnimatorStates / HandleAnimations) leídos de su Assembly-CSharp.
# Velocidades en unidades de Unity por segundo (1 u = 32 px).

var _mmim_last_throw := 0
var _mmim_last_carry_throw := 0
var _mmim_last_prop := 0.0
var _mmim_last_paddle := 0
var _mmim_last_tail := 0
var _mm_dead_was := false
var _mmim_last_walljump := 0
var _gp_latch := false
var _pop_prev: Array = []
# Fundido de seguridad (SMOOTH_SEC): el Animator del MMIM cambia casi siempre de estado sin fundido
# (duración 0). Al cambiar de estado se congela la última pose mostrada y se mezcla hacia la nueva.
const SMOOTH_SEC := 0.18
const SMOOTH_FAST_SEC := 0.08  # acciones que deben responder al instante
const SMOOTH_FAST := ["jump", "doublejump-rising", "triplejump", "walljump", "fireball", "tail", "throw", "Paddle",
	"groundpound-start", "knockback-start", "propeller_up", "drill", "jump-invincible", "spinattack", "carry-throw", "mega-jump"]
var _sm_dur := SMOOTH_SEC
const TRIPLE_ROLL_MUL := (34.0 / 60.0 / 0.6) / (44.0 * 0.85 / 60.0)
var _sm_last: Array = []
var _sm_from: Array = []
var _sm_t := 1.0
var _sm_sig := ""
var _sm_key = null
var _pop_key = null
var _mmim_pose: Array = []

func _mmim_params(m: PortMario) -> void:
	var c := _mmim_ctrl
	var right := m.input_enabled and Input.get_axis("move_left", "move_right") > 0.35
	var left := m.input_enabled and Input.get_axis("move_left", "move_right") < -0.35
	# En el MMIM el salto pone onGround = false en el mismo fotograma; aquí is_on_floor() sigue verdadero
	# hasta el siguiente move_and_slide: subiendo no se cuenta como suelo (sin fogonazo idle/running).
	var on_floor := m.is_on_floor() and m.velocity.y >= 0.0
	c.params["onLeft"] = m.state == PortMario.State.WALL_SLIDE and m._wall_dir < 0
	c.params["onRight"] = m.state == PortMario.State.WALL_SLIDE and m._wall_dir > 0
	c.params["onGround"] = on_floor
	c.params["invincible"] = m.star_t > 0.0
	c.params["skidding"] = m.skid_state == 1
	c.params["propeller"] = m.prop_flying
	c.params["propellerSpin"] = m.prop_spin > 0.0
	c.params["crouching"] = m.crouching and not m.belly_slide  # el MMIM no agacha al deslizarse de barriga
	# MMIM: `groundpound` no se apaga al tocar suelo llano; el Animator pasa groundpound → sliding (al
	# acabar la vuelta de `hipat`, 4 f) → groundpound-getup. Aquí el machaque acaba al aterrizar, así que se
	# mantiene hasta que el Animator entra en `sliding` (o Mario salta).
	var pounding := m.state == PortMario.State.POUND_SPIN or m.state == PortMario.State.POUND_FALL
	if pounding:
		_gp_latch = true
	elif _gp_latch and (c.state_name() != "groundpound" or m.velocity.y < 0.0 or not on_floor):
		_gp_latch = false
	c.params["groundpound"] = pounding or _gp_latch
	c.params["sliding"] = false
	c.params["knockback"] = m.knockback
	c.params["facingRight"] = _mm_facing_right(m)
	c.params["flying"] = false
	c.params["drill"] = m.prop_drill
	# `hovering` del MMIM: tanuki, en el aire, A pulsada, cayendo (vy < −0,3 u/s), sin volar ni machacar.
	# UpdateAnimatorStates: state == Tanooki && !onGround && jumpHeld && !flying && !sliding && !dead &&
	# !UnderWater && !inQuicksand && !groundpound && !knockback && !Climbing (sin condición de velocidad:
	# la caída la piden las transiciones del Animator, velocityY < 0,3).
	c.params["hovering"] = m.leaf and not on_floor and m._jump_held and m.state == PortMario.State.NORMAL \
		and not m.prop_flying and not m.knockback and not m.in_water
	c.params["bellySlide"] = m.belly_slide
	c.params["Underwater"] = m.in_water
	c.params["HoldPaddle"] = m.paddle_hold
	if m.paddle_count > _mmim_last_paddle:
		c.set_trigger("Paddle")
	_mmim_last_paddle = m.paddle_count
	c.params["climbing"] = m.state == PortMario.State.CLIMB
	c.params["climb-moving"] = m.state == PortMario.State.CLIMB and m.climb_moving
	# `head carry` = holding != null && holding es un bloque de hielo (FrozenCube). En el port solo se
	# cargan caparazones: siempre en las manos, como en el MMIM.
	c.params["head carry"] = false
	c.params["turnaround"] = c_turn(m)
	var vx := absf(m.velocity.x) / 32.0
	if m.prop_flying:
		vx = 2.5
	elif m.mega_frames > 0 and (left or right):
		vx = 4.5
	elif left != right and not m.is_on_wall():
		vx = maxf(3.5, vx)
	c.params["velocityX"] = vx
	c.params["velocityY"] = -m.velocity.y / 32.0
	c.params["doublejump"] = m.double_jump
	c.params["triplejump"] = m.triple_jump
	# Voltereta del triple salto: `roll_jump` (34 f a 60) a la velocidad del estado (0,6) dura 0,94 s y en
	# el MMIM termina en el aire (salida a `falling` con tiempo de salida 1). Con la física de la DS el
	# triple salto a carrera máxima dura 44 f: se acelera para que la voltereta acabe al 85 % del vuelo.
	c.speed_mul["triplejump"] = TRIPLE_ROLL_MUL
	c.params["holding"] = m.holding
	c.params["pipe"] = m.state == PortMario.State.PIPE
	c.params["blueshell"] = m.blue
	c.params["tanooki"] = m.leaf
	# Coletazo: el MMIM lanza el trigger `tail` al empezarlo (PlayerController: animator.SetTrigger("tail")).
	if m.leaf and m.tail_t > 0 and _mmim_last_tail == 0:
		c.set_trigger("tail")
	_mmim_last_tail = m.tail_t
	c.params["mini"] = m.mini
	c.params["mega"] = m.mega_frames > 0
	# inShell || (BlueShell && (crouching || groundpound || sliding) && groundpoundCounter <= 0,15). El
	# agachado del MMIM se evalúa en el mismo fotograma en que aterriza (aquí, un fotograma después).
	var crouch_now := m.crouching or (on_floor and m.input_enabled and Input.is_action_pressed("move_down") and m.state == PortMario.State.NORMAL)
	c.params["inShell"] = m.in_shell or (m.blue and (crouch_now or c.params["groundpound"]))
	c.params["jumpheld"] = m._jump_held
	if m.throw_t > _mmim_last_throw:
		c.set_trigger("fireball")
	_mmim_last_throw = m.throw_t
	if m.throw_n != _mmim_last_carry_throw:
		c.set_trigger("throw")
		_mmim_last_carry_throw = m.throw_n
	if m.walljump_n != _mmim_last_walljump:
		c.set_trigger("walljump")  # HandleWallslide: animator.SetTrigger("walljump")
		_mmim_last_walljump = m.walljump_n
	if m.prop_timer > _mmim_last_prop:
		c.set_trigger("propeller_start")  # StartPropeller
	_mmim_last_prop = m.prop_timer


func _mmim_poses(model: Dictionary, ticks: int, small: bool) -> Array:
	_mmim_ctrl.use_size(small)
	if ticks > 0:
		_mmim_params(mario)
		for _i in ticks:
			_mmim_ctrl.update(1.0 / 60.0, func(): return _mmim_pose)
	var d := _mmim_ctrl.layers_to_draw()
	var cur: Array = _mmim_sample(d.cur, model, small)
	var kcur := _mmim_shear(d.cur, small)
	_mm_shear = kcur
	if d.has("src") and not (d.src is Array):
		_mm_shear = PortUnityAnim.lerp_k(_mmim_shear(d.src, small), kcur, d.w)
	if d.has("src"):
		var src: Array = d.src if d.src is Array else _mmim_sample(d.src, model, small)
		var w: float = d.w
		var mixed := []
		for i in cur.size():
			var a: Transform3D = src[i] if i < src.size() else cur[i]
			var b: Transform3D = cur[i]
			var q := a.basis.get_rotation_quaternion().slerp(b.basis.get_rotation_quaternion(), w)
			mixed.append(Transform3D(Basis(q).scaled(a.basis.get_scale().lerp(b.basis.get_scale(), w)), a.origin.lerp(b.origin, w)))
		cur = mixed
	_mmim_pose = cur
	if OS.get_environment("ANIMLOG") != "":
		print("MMIM ", Engine.get_physics_frames(), " ", _mmim_ctrl.state_name(), " ", d.cur.get("key", ""), " ", snappedf(d.cur.get("frame", 0.0), 0.01), " w=", snappedf(d.w, 0.01))
	return cur


var _mm_shear: Array = []
var _shear_on := false


func _mmim_shear(info: Dictionary, small: bool) -> Array:
	if info.is_empty() or OS.get_environment("NOSHEAR") != "":
		return []
	var ua: PortUnityAnim = _mmim_anim_small if small else _mmim_anim
	if ua == null or not ua.has(info.key):
		return []
	return ua.shear_native(info.key, info.frame)


## Aplica la cizalla de la pose (K por hueso) en las pieles del modelo: piel = K · global · rest⁻¹, que es
## exactamente la deformación de Unity aunque los huesos de Godot no puedan representarla.
func _apply_shear(model: Dictionary) -> void:
	if not model.has("skins"):
		return
	var skel: Skeleton3D = model.skel
	var on := not _mm_shear.is_empty()
	if not on and not _shear_on:
		return
	for e in model.skins:
		var sk: Skin = e.skin
		for j in sk.get_bind_count():
			var i: int = e.idx[j]
			if on and i >= 0 and i < _mm_shear.size():
				var gs := skel.get_bone_global_pose(i)
				sk.set_bind_pose(j, gs.affine_inverse() * (_mm_shear[i] as Transform3D) * gs * (e.orig[j] as Transform3D))
			else:
				sk.set_bind_pose(j, e.orig[j])
	_shear_on = on


func _mmim_sample(info: Dictionary, model: Dictionary, small: bool) -> Array:
	if info.is_empty():
		return model.rests
	var ua: PortUnityAnim = _mmim_anim_small if small else _mmim_anim
	if ua == null or not ua.has(info.key):
		return model.rests
	var p := ua.sample_native(info.key, info.frame)
	return p if not p.is_empty() else model.rests


## HandleAnimations del MMIM: ángulos 113°/247°, giro con la hélice
## −1200 − 2000·propellerTimer − 1100 (taladro) + 800 (cae sin girar) °/s, caparazón 2010,9·|vx|/RunningMaxSpeed,
## giro máximo 2000 °/s por eje en el resto.
var _mm_yaw := 0.0
const YAW_SMOOTH_SEC := 0.12
var _vis_deg := 0.0
var _vis_init := false
var _yaw_off := 0.0
var _yaw_off_t := 0.0
var _want_prev := 0.0
var _mm_was := false
var _mm_was_turn := false

func _mmim_facing(pw: String, dt: float) -> void:
	# Traducción de PlayerAnimationController.HandleAnimations del MMIM (ángulos Y del modelo en grados;
	# Unity: 180 = de frente a la cámara). `instant` = sin el límite de 2000 °/s.
	var m := mario
	if not _mm_was:
		_mm_yaw = wrapf(180.0 - rad_to_deg(_pivot.rotation.y), 0.0, 360.0)
		_mm_was = true
		_mm_was_turn = false
	var fr := _mm_facing_right(m)
	var target := _mm_yaw
	var instant := false
	var st := _mmim_ctrl.state_name()
	var in_shell_anim: bool = _mmim_ctrl.params.get("inShell", false)
	if m.knockback:
		target = 110.0 if fr else 250.0
		instant = true
	elif m.state == PortMario.State.PIPE:
		target = 180.0  # de frente a la cámara
		instant = true
	elif m.blue and not m.in_shell and not m.crouching and not m.prop_flying and m.state != PortMario.State.CLIMB:
		target = 90.0 if fr else 270.0  # HandleAnimations: state 10 && !inShell && !crouching → de perfil exacto
		instant = true
	elif m.mega_frames > 0 and not m.prop_flying and m.state != PortMario.State.CLIMB:
		target = 88.5 if fr else 271.5
		instant = true
	elif m.state == PortMario.State.CLIMB:
		target = 0.0  # `Climbing`: (0, 0, 0), de espaldas, agarrado a la planta
		instant = true
	elif in_shell_anim:  # inShell && (!onSpinner || |vx| > 0,3); el port no tiene giradores
		target = _mm_yaw + absf(m.velocity.x) / 32.0 / 5.625 * dt * 2010.9 * (-1.0 if fr else 1.0)
		instant = true
	elif _mm_was_turn or c_skid(m) or c_turn(m) or st == "turnaround":
		var flip := fr != (st == "turnaround" or c_skid(m))
		if OS.get_environment("TURNFLIP") != "":
			flip = not flip
		target = 247.0 if flip else 113.0
		instant = true
	elif m.twirl_t > 0.0:
		# Giro en el aire al estilo NSMB Wii: una vuelta completa (360°) en lo que dura el giro, rápida al
		# principio y frenando al final. (El MMIM solo gira 216° mientras twirlbuffer ≥ 0,25.)
		var k := clampf(1.0 - m.twirl_t / PortMario.TWIRL_TIME, 0.0, 1.0)
		k = 1.0 - (1.0 - k) * (1.0 - k)
		target = (113.0 if fr else 247.0) + (360.0 * k if fr else -360.0 * k)
		instant = true
	elif m.prop_flying:
		var r := -1200.0 - m.prop_timer * 2000.0 - (1100.0 if m.prop_drill else 0.0) \
			+ (800.0 if m.prop_spin <= 0 and m.velocity.y > 0.0 else 0.0)
		target = _mm_yaw + r * dt
		instant = true
	else:
		target = 113.0 if fr else 247.0
	if instant or _mm_was_turn:
		_mm_yaw = target
	else:
		_mm_yaw += clampf(target - _mm_yaw, -2000.0 * dt, 2000.0 * dt)
	_mm_yaw = wrapf(_mm_yaw, 0.0, 360.0)
	_mm_was_turn = st == "turnaround"
	_pivot.rotation.y = deg_to_rad(180.0 - _mm_yaw)


## `skidding` / `turnaround` del PlayerController del MMIM sobre el derrape del port (física de la DS):
## 1 = derrapando; 2 (parado) y 3 (arrancando hacia el otro lado) = `turnaround` (el MMIM pasa del
## derrape directamente al giro, sin la pausa de la DS).
static func c_skid(m: PortMario) -> bool:
	return m.skid_state == 1


static func c_turn(m: PortMario) -> bool:
	return m.skid_state == 2 or m.skid_state == 3


## `facingRight` del MMIM. Al derrapar y durante el giro sigue mirando hacia el sentido antiguo: el clip
## `trned` gira el cuerpo (raíz de +71,5° a +145°) desde ahí hacia el nuevo, y al acabar el estado
## `turnaround` (wasTurnaround) el modelo salta a 247°/113° del sentido nuevo sin corte. El port gira
## `facing` al acabar su arranque (antes de que acabe el clip): se conserva el sentido antiguo mientras
## dure el estado `turnaround` del Animator.
var _mm_turn_fr := true
var _mm_turn_latched := false


func _mm_facing_right(m: PortMario) -> bool:
	var in_turn: bool = c_skid(m) or c_turn(m) or (_mmim_ctrl != null and _mmim_ctrl.state_name() == "turnaround")
	if in_turn:
		if not _mm_turn_latched:
			_mm_turn_fr = m.facing > 0
			_mm_turn_latched = true
		return _mm_turn_fr
	if _mm_was_turn and _mm_turn_latched:
		return _mm_turn_fr
	_mm_turn_latched = false
	if m.state == PortMario.State.WALL_SLIDE:
		return m._wall_dir < 0  # HandleWallslide: facingRight = wallSlideLeft (de espaldas a la pared)
	return m.facing > 0


func _mmim_drive_on() -> bool:
	return OS.get_environment("ROM_EXACT") != "1" and OS.get_environment("MMIM_DRIVE") != "0" and _mmim_ctrl != null \
		and not mario.state in [PortMario.State.DEAD, PortMario.State.GOAL]


## Objetos por estado (UpdateAnimatorStates del MMIM) y aspas: propellerVelocity =
## clamp(v ± 1800·dt, −2500, −300), negativo mientras vuela o ya la usó en este salto.
func _mmim_props(model: Dictionary, pw: String, ticks: int) -> void:
	var hammer := pw == "hammer"
	for k in ["mvl_helmet", "mvl_hshell"]:
		if model.has(k):
			model[k].visible = hammer
	if model.has("mvl_htuck"):
		model.mvl_htuck.visible = false
	if model.has("mvl_prop"):
		var dt := ticks / 60.0
		var neg: bool = mario.prop_flying or mario._prop_used
		_pv = clampf(_pv + 1800.0 * (-1.0 if neg else 1.0) * dt, -2500.0, -300.0)
		_prop_ang += _pv * dt
		var piv: Vector3 = model.mvl_prop.get_meta("pivot")
		var ax: Vector3 = model.mvl_prop.get_meta("axis")
		var r := Basis(ax, -deg_to_rad(_prop_ang))
		model.mvl_prop.get_child(0).transform = Transform3D(r, piv - r * piv)


## Suaviza los cambios bruscos de animación y de orientación: al cambiar el estado (Animator del MMIM,
## animación elegida o estado de Mario) se guarda la última pose mostrada en el espacio del mundo (con el giro
## del modelo incluido) y se mezcla hacia la nueva en SMOOTH_SEC, hueso a hueso y por el camino corto.
## La mezcla se aplica en _smooth_flush, después de calcular la orientación del modelo de ese fotograma.
var _sm_from_w: Array = []
var _sm_cur: Array = []
var _sm_model = null


static func _compose(skel: Skeleton3D, locals: Array) -> Array:
	var g := []
	for i in locals.size():
		var p := skel.get_bone_parent(i)
		g.append((g[p] as Transform3D) * (locals[i] as Transform3D) if p >= 0 else locals[i])
	return g


func _smooth_switch(poses: Array, key, ticks: int) -> Array:
	_sm_cur = poses
	if OS.get_environment("NOSMOOTH") != "" or mario == null:
		_sm_t = 1.0
		return poses
	var sig := "%s|%s|%s" % [_mmim_ctrl.state_name() if _mmim_ctrl else "", _anim_name, mario.state]
	var skel: Skeleton3D = _models[key].skel if _models.has(key) else null
	if ticks > 0 and sig != _sm_sig and _sm_last.size() == poses.size() and _sm_key == key and skel:
		var gw := skel.global_transform
		_sm_from_w = []
		for g in _compose(skel, _sm_last):
			_sm_from_w.append(gw * (g as Transform3D))
		_sm_t = 0.0
		var stn: String = _mmim_ctrl.state_name() if _mmim_ctrl else ""
		_sm_dur = SMOOTH_FAST_SEC if stn in SMOOTH_FAST else SMOOTH_SEC
	_sm_sig = sig
	_sm_key = key
	if _sm_t >= 1.0:
		_sm_last = poses
	_sm_ticks = ticks
	return poses


var _sm_ticks := 0


func _smooth_flush(model: Dictionary) -> void:
	if _sm_t >= 1.0 or _sm_from_w.size() != _sm_cur.size():
		return
	var skel: Skeleton3D = model.skel
	_sm_t = minf(1.0, _sm_t + _sm_ticks / 60.0 / _sm_dur)
	var w := _sm_t * _sm_t * _sm_t * (_sm_t * (_sm_t * 6.0 - 15.0) + 10.0)  # curva suave (smootherstep)
	var gw := skel.global_transform
	var gwi := gw.affine_inverse()
	var tg := _compose(skel, _sm_cur)
	var gl := []
	for i in tg.size():
		var a: Transform3D = _sm_from_w[i]
		var b: Transform3D = gw * (tg[i] as Transform3D)
		var q := a.basis.get_rotation_quaternion().slerp(b.basis.get_rotation_quaternion(), w)
		var bw := Transform3D(Basis(q).scaled(a.basis.get_scale().lerp(b.basis.get_scale(), w)), a.origin.lerp(b.origin, w))
		gl.append(gwi * bw)
	var out := []
	for i in gl.size():
		var p := skel.get_bone_parent(i)
		var l: Transform3D = (gl[p] as Transform3D).affine_inverse() * (gl[i] as Transform3D) if p >= 0 else gl[i]
		out.append(l)
		skel.set_bone_pose_position(i, l.origin)
		skel.set_bone_pose_rotation(i, l.basis.get_rotation_quaternion())
		skel.set_bone_pose_scale(i, l.basis.get_scale())
	_sm_last = out if _sm_t < 1.0 else _sm_cur
	_apply_shear(model)
