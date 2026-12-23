extends RefCounted
## Which model of the newer games stands for what the DS game shows, and which animation for which.
##
## MODELS   things the DS game draws with a 3D model. Key = name of the DS model (gfx3d_model.name of the draw list).
## SPRITES  things it draws with pictures. Key = class number (WideObject.kind, include/autoload_2/process_kinds.h).
## ITEMS    the same for class 0x1f (items), key = what is inside the block.
## PLAYER   animation of the players: DS name -> names in the newer games. PLAYER_NUMBERS: number -> DS name.
##
## Entry: "what" for people, "class" of the decompilation, "find": names of the model or its archive, best first; the first
## one that exists in the player's files is used (library.gd looks through all archives, upper and lower case do not
## matter). "clips": DS animation -> names, best first; what is not listed is matched by the same name, then by kind of
## movement (match_clip). "part_of": drawn by the model of another entry, so this DS model is only hidden.
## "pack": archive it is in, when that has another name. "seen" 1: the name is confirmed (files of the Wii U game, the NSMBW-Decomp project or published mods), 0: expected from the DS
## name, because both games were made by the same people with the same names. Missing names do no harm: then the DS model
## with smooth shading is drawn. tools/wii/check_table.gd prints what fits as soon as the files are there.
## "none": the newer game does not have it (reason).

const MODELS := {
	# ---------------------------------------------------------------- players
	"mario_model": {"pack": ["MarioMdl"], "what": "Mario, body, big", "class": "SlotPlayer", "find": ["MB_model"], "player": 1, "seen": 1},
	"small_model": {"pack": ["MarioMdl"], "what": "Mario, body, small", "class": "SlotPlayer", "find": ["SMB_model"], "player": 1, "seen": 1},
	"luigi_model": {"pack": ["LuigiMdl"], "what": "Luigi, body, big", "class": "SlotPlayer", "find": ["LB_model"], "player": 1, "seen": 1},
	"s_luigi_model": {"pack": ["LuigiMdl"], "what": "Luigi, body, small", "class": "SlotPlayer", "find": ["SLB_model"], "player": 1, "seen": 1},
	"mario_head_cap": {"pack": ["MarioMdl"], "what": "Mario, head with cap", "class": "SlotPlayer", "find": ["MH_model"], "bone": "face_1", "seen": 1},
	"small_head_cap": {"pack": ["MarioMdl"], "what": "small Mario, head with cap", "class": "SlotPlayer", "find": ["SMH_model"], "bone": "face_1", "seen": 1},
	"mario_head_nocap": {"pack": ["MarioMdl"], "what": "Mario, head without cap", "class": "SlotPlayer", "find": ["MH_model"], "bone": "face_1", "bare": 1, "seen": 1},
	"small_head_nocap": {"pack": ["MarioMdl"], "what": "small Mario, head without cap", "class": "SlotPlayer", "find": ["SMH_model"], "bone": "face_1", "bare": 1, "seen": 1},
	"luigi_head_cap": {"pack": ["LuigiMdl"], "what": "Luigi, head with cap", "class": "SlotPlayer", "find": ["LH_model"], "bone": "face_1", "seen": 1},
	"s_luigi_head_c": {"pack": ["LuigiMdl"], "what": "small Luigi, head with cap", "class": "SlotPlayer", "find": ["SLH_model"], "bone": "face_1", "seen": 1},
	"luigi_head_nocap": {"pack": ["LuigiMdl"], "what": "Luigi, head without cap", "class": "SlotPlayer", "find": ["LH_model"], "bone": "face_1", "bare": 1, "seen": 1},
	"s_luigi_head_noc": {"pack": ["LuigiMdl"], "what": "small Luigi, head without cap", "class": "SlotPlayer", "find": ["SLH_model"], "bone": "face_1", "bare": 1, "seen": 1},
	"m_dead_head": {"pack": ["MarioMdl"], "what": "Mario, head when he loses a life", "class": "SlotPlayer", "find": ["MH_model"], "bone": "face_1", "face": "dead", "seen": 1},
	"s_m_dead_head": {"pack": ["MarioMdl"], "what": "the same, small", "class": "SlotPlayer", "find": ["SMH_model"], "bone": "face_1", "face": "dead", "seen": 1},
	"m_dead_head_n": {"pack": ["MarioMdl"], "what": "the same, no cap", "class": "SlotPlayer", "find": ["MH_model"], "bone": "face_1", "face": "dead", "bare": 1, "seen": 1},
	"l_dead_head": {"pack": ["LuigiMdl"], "what": "Luigi, head when he loses a life", "class": "SlotPlayer", "find": ["LH_model"], "bone": "face_1", "face": "dead", "seen": 1},
	"s_l_dead_head": {"pack": ["LuigiMdl"], "what": "the same, small", "class": "SlotPlayer", "find": ["SLH_model"], "bone": "face_1", "face": "dead", "seen": 1},
	"l_dead_head_n": {"pack": ["LuigiMdl"], "what": "the same, no cap", "class": "SlotPlayer", "find": ["LH_model"], "bone": "face_1", "face": "dead", "bare": 1, "seen": 1},
	"mario_cap": {"pack": ["MarioMdl"], "what": "Mario's cap by itself (goal, big jumps)", "class": "CapModel", "find": ["MC_model"], "seen": 1},
	"luigi_cap": {"pack": ["LuigiMdl"], "what": "Luigi's cap by itself", "class": "CapModel", "find": ["LC_model"], "seen": 1},
	"mario_shell": {"what": "blue shell on the player", "class": "ShellModel", "none": "no shell suit. The blue Koopa shell is the nearest", "find": ["nokonoko_shell"], "seen": 1},
	"obj_warp": {"what": "light column when a level is left", "class": "SlotPlayer", "none": "an effect, made by the renderer"},

	# ---------------------------------------------------------------- walking enemies
	"kuribo_model": {"what": "Mega Goomba, boss of world 4", "class": "Kuribo", "find": ["kuribo"], "seen": 1,
		"clips": {"walk": ["walk"], "wait": ["wait", "walk"], "damage": ["damage", "fumu", "damageA"], "damage2": ["damage2", "damage"], "damage_ed": ["damage_ed", "recover", "wait"], "scale_up": ["scale_up", "wait", "walk"], "dead": ["dead", "damage"], "dead2": ["dead2", "dead", "damage"]}},
	"nokonoko": {"what": "Koopa Troopa that swims or walks near", "class": "KoopaTroopa", "find": ["nokonokoA", "nokonoko"], "seen": 1,
		"clips": {"walk": ["walkA", "walk"], "walk_st": ["revival", "walkA"], "dive": ["dive", "swim", "walkA"], "dive_st": ["dive_st", "walkA"], "dive_ed": ["dive_ed", "walkA"]}, "values": "nokonokoA"},
	"noko_shell_red": {"picture": {"mat_nokonoko_shell": "nokonoko_shell.2"}, "pack": ["nokonokoA"], "what": "red Koopa shell", "class": "KoopaTroopa", "find": ["nokonoko_shell"], "color": "red", "values": "Tnokonoko_shell", "seen": 1},
	"shell_green_b": {"picture": {"mat_nokonoko_shell": "nokonoko_shell.1"}, "pack": ["nokonokoA"], "what": "green shell on the title screen", "class": "ShellGreenB", "find": ["nokonoko_shell"], "color": "green", "values": "Tnokonoko_shell", "seen": 1},
	"net_nokonoko": {"what": "Koopa on a net", "class": "NetNokonoko", "find": ["nokonoko_net", "net_nokonoko", "nokonokoB", "nokonokoA"], "seen": 0,
		"clips": {"net_walk_1": ["net_walk_1", "net_walk1", "net_walk"], "net_walk_2": ["net_walk_2", "net_walk2", "net_walk"], "turn_st": ["turn_st", "net_turn"], "turn_ed": ["turn_ed", "net_turn"]}},
	"togezo": {"what": "Spiny", "class": "Togezo, CeilingTogezo", "find": ["togezo"], "clips": {"walk": ["walk"]}, "seen": 1},
	"togezo_shell": {"what": "Spiny, turned over", "class": "Togezo", "find": ["togezo_shell"], "seen": 1},
	"paipo": {"what": "Spiny egg", "class": "Togezo", "find": ["paipo"], "seen": 1},
	"met_body": {"what": "Buzzy Beetle", "class": "Met", "find": ["met", "met_body"], "clips": {"walk": ["walk"]}, "seen": 0},
	"met_shell": {"what": "Buzzy Beetle shell", "class": "Met", "pack": ["met"], "find": ["met_shell"], "seen": 0},
	"toge_met_body": {"what": "Spike Top", "class": "TogeMetBody", "find": ["met_toge"], "clips": {"walk": ["walk"]}, "pack": ["met_toge"], "seen": 0},
	"karon_body": {"what": "Dry Bones, large Dry Bones", "class": "Karon, LargeKaron", "find": ["karon", "karonA"], "clips": {"karon_walk": ["walk", "walkA"], "karon_down": ["collapse", "down", "damage"], "karon_revive": ["revival", "recover", "revive"]}, "seen": 0},
	"karon_head": {"what": "head of Dry Bones", "class": "Karon", "pack": ["karon"], "part_of": "karon_body", "find": ["karon_head"], "seen": 0},
	"bombhei": {"what": "Bob-omb", "class": "Bombhei", "find": ["bombhei"], "clips": {"walk": ["walk"], "stop": ["stop", "wait", "down"], "carry": ["carry", "swim", "stop"]}, "seen": 0},
	"bakudan": {"what": "Kab-omb", "class": "Bakudan", "none": "not in the game: the Bob-omb is another shape", "find": []},
	"hammer_bros": {"what": "Hammer, Fire and Boomerang Bro", "class": "ThrowingBros", "pack": ["bros"], "find": ["bros"], "by_class": {0x44: "hammer", 0x58: "fire", 0x59: "boomerang"}, "clips": {"walk": ["walk"], "at_walk": ["throw"]}, "seen": 0},
	"mega_bros": {"what": "Sledge Bro", "class": "SledgeBros", "find": ["bros_mega"], "clips": {"walk": ["walk"], "throw": ["throw_R"], "walk_throw": ["throw_R"], "walk_throw2": ["throw_L"], "wait": ["walk"], "jump_start": ["jump_st"], "jump_end": ["jump_ed"]}, "pack": ["bros_mega"], "seen": 0},
	"I_hanmmer": {"what": "hammer that is thrown", "class": "ModelProjectile", "find": ["bros_hammer"], "pack": ["bros"], "seen": 0},
	"m_hammer": {"what": "hammer of the Sledge Bro", "class": "ModelProjectile", "find": ["mega_hammer"], "pack": ["bros_mega"], "seen": 0},
	"boomerang": {"what": "boomerang", "class": "ModelProjectile", "find": ["bros_boomerang"], "pack": ["bros"], "seen": 0},
	"new_donketsu": {"what": "Manky Kong", "class": "Donketu", "none": "not in the game"},
	"choropu": {"what": "Monty Mole", "class": "Chorotank", "find": ["choropoo", "choropu"], "clips": {"throw": ["throw_1", "throw"], "wait": ["wait"], "damage": ["damage"]}, "seen": 1},
	"battan": {"what": "Whomp", "class": "Battan", "none": "not in the game"},
	"crasher": {"what": "Snailicorn", "class": "Crasher", "none": "not in the game"},
	"new_body": {"what": "Blockhopper", "class": "Gorem", "none": "not in the game"},
	"new_head": {"what": "Blockhopper, head", "class": "Gorem", "none": "not in the game"},
	"head1": {"what": "Blockhopper, head", "class": "Gorem", "none": "not in the game"},
	"gasagoso": {"what": "Scuttlebug", "class": "Gasagoso", "find": ["gasagoso"], "clips": {"walk": ["walk"], "hang_down": ["hang_down", "down", "wait"]}, "seen": 0},
	"gamaguchi": {"what": "Moneybag", "class": "Gamaguchi", "none": "not in the game"},
	"kabochan": {"what": "Splunkin", "class": "Kabochan", "find": ["kabochan", "kabocha", "pumpkin"], "clips": {"walk": ["walk"]}, "seen": 0},
	"hanabi": {"what": "Kab-omb with a fuse", "class": "Hanabi", "none": "not in the game"},
	"gabon": {"what": "Snow Spike", "class": "Gabon", "none": "not in the game (its Spike is another shape)", "find": ["gabon"]},
	"I_yukidama": {"what": "snowball", "class": "IYukidama", "none": "plain ball, the DS shape is made round"},
	"head": {"what": "Wiggler, head", "class": "Wiggler", "find": ["hanachan_head"], "clips": {"walk": ["walk_normal_head"], "head_damage": ["walk_angly_head"], "walk_damage": ["walk_angly_head"]}, "pack": ["hanachan"], "seen": 0},
	"body01": {"what": "Wiggler, body", "class": "Wiggler", "part_of": "head", "find": ["hanachan_body"], "pack": ["hanachan"], "seen": 0},
	"body02": {"what": "Wiggler, body", "class": "Wiggler", "part_of": "head", "find": ["hanachan_body"], "pack": ["hanachan"], "seen": 0},
	"body03": {"what": "Wiggler, body", "class": "Wiggler", "part_of": "head", "find": ["hanachan_body"], "pack": ["hanachan"], "seen": 0},
	"body04": {"what": "Wiggler, body", "class": "Wiggler", "part_of": "head", "find": ["hanachan_body"], "pack": ["hanachan"], "seen": 0},
	"t_head": {"what": "Squiggler, head", "class": "PathWiggler", "none": "small Wiggler", "find": ["hanachan", "hanachan_head"], "clips": {"head": ["walk"]}, "seen": 0},
	"t_body01": {"what": "Squiggler, body", "class": "PathWiggler", "none": "small Wiggler", "find": ["hanachan_body", "hanachan_b1"], "seen": 0},
	"t_body02": {"what": "Squiggler, body", "class": "PathWiggler", "none": "small Wiggler", "find": ["hanachan_body", "hanachan_b2"], "seen": 0},
	"t_body03": {"what": "Squiggler, body", "class": "PathWiggler", "none": "small Wiggler", "find": ["hanachan_body", "hanachan_b3"], "seen": 0},
	"t_body04": {"what": "Squiggler, body", "class": "PathWiggler", "none": "small Wiggler", "find": ["hanachan_body", "hanachan_b4"], "seen": 0},
	"sanbo_head": {"what": "Pokey, head", "class": "Sanbo", "pack": ["sanbo"], "find": ["sanbo_head"], "seen": 0},
	"sanbo_body": {"what": "Pokey, body", "class": "Sanbo", "pack": ["sanbo"], "find": ["sanbo_body"], "seen": 0},
	"wanwan": {"what": "Chain Chomp", "class": "Wanwan", "find": ["wanwan"], "clips": {"wait": ["wait"], "attack": ["attack"]}, "seen": 0},
	"chain": {"what": "chain of the Chain Chomp", "class": "WanwanChain", "find": ["wanwan_chain", "chain"], "seen": 0},

	# ---------------------------------------------------------------- plants, ghosts, castle
	"pakkun": {"what": "Piranha Plant, Fire Piranha Plant, small and large", "class": "SmallPakkun, LargePakkun", "find": ["pakkun", "pakkun_f"], "clips": {"attack": ["attack", "wait"], "fire": ["fire", "attack"], "fire_ed": ["fire_ed", "attack"], "dead": ["dead", "damage"]}, "seen": 1},
	"bubble": {"what": "bubble around a plant", "class": "PakkunWithBubble", "find": ["waterbubble"], "seen": 1},
	"v_pakkun": {"what": "plant that comes out of a pipe", "class": "VPakkun", "find": ["pakkun", "pakkun_f"], "clips": {"wait": ["attack", "wait"], "start": ["attack", "wait"], "f_pakkun_wait": ["fire", "attack"], "f_pakkun_start": ["fire", "attack"]}, "seen": 1},
	"keronpa": {"what": "Flame Chomp", "class": "Keronpa", "find": ["keronpa"], "clips": {"wait": ["wait"], "attack": ["attack_md"]}, "seen": 0},
	"keronpa_body": {"what": "fireballs behind the Flame Chomp", "class": "KeronpaBody", "find": ["keronpa_body"], "seen": 0},
	"f_snake": {"what": "Fire Snake, head", "class": "FSnake", "find": ["fire_snake", "hebi", "f_snake"], "seen": 0},
	"f_body": {"what": "Fire Snake, tail", "class": "FSnake", "find": ["fire_snake_body", "f_body"], "seen": 0},
	"bilikyu": {"what": "Amp", "class": "Bilikyu", "find": ["bilikyu", "birikyu"], "clips": {"body_wait": ["wait", "body_wait"], "body_stop": ["shot", "body_stop", "wait"]}, "seen": 0},
	"elec": {"what": "sparks of the Amp", "class": "Bilikyu", "none": "an effect, made by the renderer"},
	"balloon_teresa": {"what": "Balloon Boo", "class": "BalloonTeresa", "none": "not in the game. The big Boo is the nearest", "find": ["teresaB", "teresa"], "clips": {"wait": ["wait"], "move": ["move", "move_wait"], "expand": ["expand", "wait2"]}, "seen": 1},
	"finger": {"what": "hand of a ghost that points the way", "class": "Finger", "none": "not in the game"},
	"I_obake_yubi": {"what": "hand of a ghost", "class": "Finger", "none": "not in the game"},
	"dossun": {"what": "Thwomp, big Thwomp", "class": "Dossun, DossunBig", "find": ["dossun"], "large": ["dossun_big"], "seen": 1},
	"iron_ball": {"what": "ball on a chain", "class": "IronBall", "find": ["iron_ball", "ironball"], "seen": 0},
	"big_iron_ball": {"what": "wrecking ball", "class": "BigIronBall", "find": ["iron_ball_big", "big_iron_ball"], "seen": 0},
	"I_tekkyu": {"what": "swinging spiked ball", "class": "ITekkyu", "find": ["iron_ball", "tekkyu"], "seen": 0},
	"firebar1": {"what": "Fire Bar", "class": "Firebar1", "none": "an effect: balls of fire, made by the renderer"},
	"fire_cannon": {"what": "burner", "class": "Burner1x3, Burner1x6", "find": ["obj_burner", "burner", "fire_cannon"], "seen": 0},
	"burner1x3_right": {"what": "flame of the burner, short", "class": "Burner1x3", "none": "an effect, made by the renderer"},
	"burner1x6_right": {"what": "flame of the burner, long", "class": "Burner1x6", "none": "an effect, made by the renderer"},
	"W_yougan": {"what": "Lava Bubble", "class": "WYougan", "find": ["bubble"], "seen": 1},
	"crow": {"what": "Crowber", "class": "Crow", "find": ["crow", "karasu"], "clips": {"fly": ["fly"], "search1": ["search1", "search", "wait"], "attack": ["attack"], "new_attack1": ["attack1", "attack"]}, "seen": 0},
	"basabasa": {"what": "Swooper, flying", "class": "Basabasa", "find": ["basabasa_fly"], "clips": {"fly": ["fly"]}, "pack": ["basabasa"], "seen": 0},
	"wait_model": {"what": "Swooper, hanging", "class": "Basabasa", "find": ["basabasa_wait"], "clips": {"wait": ["wait", "hang"]}, "pack": ["basabasa"], "seen": 0},
	"killer": {"what": "Bullet Bill", "class": "Killer", "find": ["killer"], "seen": 0},
	"mag_killer": {"what": "Banzai Bill", "class": "MagKiller", "find": ["magnum_killer", "killer_big", "big_killer"], "seen": 0},
	"I_killer_houdai": {"what": "Bill Blaster", "class": "KillerCannon", "find": ["killerhoudai", "obj_killer_houdai", "houdai"], "seen": 0},
	"I_killer_ashiba": {"what": "foot of the Bill Blaster", "class": "KillerCannon", "part_of": "I_killer_houdai"},
	"I_killer_black": {"what": "inside of the Bill Blaster", "class": "KillerCannon", "part_of": "I_killer_houdai"},
	"magnum_battery": {"what": "Banzai Bill cannon", "class": "MagnumBattery", "find": ["magnum_houdai", "killer_houdai_big"], "seen": 0},
	"magnum_battery2": {"what": "Banzai Bill cannon, foot", "class": "MagnumBattery", "part_of": "magnum_battery"},
	"obj_rot_cannon_a": {"what": "barrel cannon", "class": "ObjRotCannon", "find": ["obj_rot_cannon", "rot_cannon"], "seen": 0},
	"obj_rot_cannon_b": {"what": "barrel cannon, foot", "class": "ObjRotCannon", "find": ["obj_rot_cannon_b", "rot_cannon_b"], "seen": 0},
	"w_cannon": {"what": "warp cannon", "class": "WCannon", "find": ["obj_cannon", "cannon", "w_cannon"], "clips": {"launch": ["launch", "shoot"]}, "seen": 0},
	"jugem_body": {"what": "Lakitu", "class": "Jugem", "find": ["jugem"], "clips": {"jugem_wait": ["wait"], "jugem_throw": ["throw", "attack"], "down": ["damage", "down"]}, "seen": 0},
	"jugem_cloud": {"what": "Lakitu's cloud", "class": "Jugem", "pack": ["jugem"], "find": ["cloud"], "clips": {"cloud_wait": ["cloud_wait", "wait"]}, "seen": 0},

	# ---------------------------------------------------------------- water
	"pukupuku": {"what": "Cheep Cheep, Deep-Cheep", "class": "Pukupuku, CoinTrailPukupuku", "find": ["pukupuku"], "clips": {"swim": ["swim", "wait"]}, "seen": 0},
	"big_pukupuku": {"what": "big Cheep Cheep", "class": "BigPukupuku", "find": ["pukupuku"], "clips": {"swim": ["swim", "wait"]}, "pack": ["pukupuku"], "seen": 0},
	"togepuku": {"what": "Spiny Cheep Cheep", "class": "Togepuku", "find": ["togepuku", "togepukupuku"], "clips": {"swim": ["swim", "wait"]}, "seen": 0},
	"bakubaku": {"what": "Cheep Chomp", "class": "Bakubaku", "find": ["bakubaku"], "clips": {"swim": ["swim"], "attack": ["attack"]}, "seen": 0},
	"gesso": {"what": "Blooper, Blooper Nanny and babies", "class": "Gesso, GessoChild", "find": ["gesso"], "clips": {"swim1": ["swim1", "swim", "start"], "swim2": ["swim2", "down", "wait"], "break": ["break", "damage", "wait"]}, "seen": 0},
	"moray": {"what": "Unagi (eel)", "class": "Moray", "find": ["unagi", "moray"], "clips": {"wait": ["wait"], "search": ["search", "wait"], "attack_l": ["attack"], "attack_r": ["attack"], "swim": ["swim"]}, "seen": 0},
	"moray_big": {"what": "Mega Unagi", "class": "MorayBig", "find": ["unagi_big", "unagi"], "clips": {"swim_big": ["swim", "move"]}, "seen": 0},
	"hojiro": {"what": "Bub-ber? big fish of the reefs", "class": "Hojiro", "none": "not in the game"},
	"dossy": {"what": "Dorrie", "class": "Dossy", "none": "not in the game"},
	"bomb_menbo": {"what": "Skeeter", "class": "BombMenbo", "none": "not in the game"},
	"obj_wakame": {"what": "sea plant", "class": "ObjWakame", "find": ["obj_wakame", "wakame"], "clips": {"wait": ["wait"]}, "seen": 0},

	# ---------------------------------------------------------------- bosses, story
	"koopa": {"what": "Bowser", "class": "KoopaNew", "pack": ["koopa_model"], "more": ["koopa"], "find": ["koopa"], "seen": 1, "clips": {"kp_dush": ["kp_walk"], "kp_dush_st": ["kp_walk"], "kp_dush_ed": ["kp_walk"], "kp_fire3": ["kp_fire2"], "kp_death3": ["kp_death2"], "kp_knock": ["kp_damage"], "kp_roar": ["kp_roar3"], "kp_roar2": ["kp_roar3"]}},
	"end_koopa": {"what": "Bowser in the ending", "class": "StaffrollAndEnd", "find": ["koopa"], "clips": {"kp_complain": ["kp_complain", "kp_wait"], "kp_drag": ["kp_drag", "kp_walk"]}, "seen": 1},
	"bonekoopa": {"what": "Dry Bowser", "class": "KoopaNew", "none": "not in the game: the DS model is made round"},
	"koopa_jr": {"what": "Bowser Jr.", "class": "KoopaJr", "find": ["koopaJr"], "without": ["mask"], "seen": 1, "clips": {"wait": ["lkp_wait"], "ready": ["lkp_wait"], "run": ["lkp_run"], "damage": ["lkp_damage"], "down": ["lkp_down"], "hit": ["lkp_damage_s"], "fire": ["lkp_fire"], "lose_1": ["lkp_damage"], "lose_2": ["lkp_down"], "jump_st": ["lkp_jump_st"], "jump_1": ["lkp_jump_st"], "jump_2": ["lkp_jumpA"], "jump_ed": ["lkp_jump_ed"], "guard": ["lkp_shell_in"], "throw1_start": ["lkp_fire"], "throw1_wait": ["lkp_wait"], "throw1_end": ["lkp_wait"], "throw2_start": ["lkp_fire"], "throw2_wait": ["lkp_wait"], "throw2_end": ["lkp_wait"], "jr_wait": ["lkp_wait"], "boss_demo": ["lkp_wait"], "demo_wait": ["lkp_wait"], "jr_s_wait": ["lkp_wait"]}},
	"cursor_koopa_jr": {"what": "Bowser Jr. on the map", "class": "ScriptedCursor", "find": ["koopaJr", "koopa_jr"], "clips": {"cjr_carry_run": ["run", "jr_carry_run"]}, "seen": 0},
	"peach": {"what": "Peach", "class": "PeachAndSign, Peach", "find": ["peach"], "seen": 1, "clips": {"p_wait": ["p_wait", "wait", "fly_wmap_B1"], "p_surprise": ["p_surprise", "surprise"], "p_carry": ["p_carry", "carry"], "p_kiss1": ["p_kiss1", "kiss"], "opp_walk": ["walk", "opp_walk"]}},
	"cursor_peach": {"what": "Peach on the map", "class": "ScriptedCursor", "find": ["peach"], "clips": {"cp_carry": ["p_carry", "carry"]}, "seen": 1},
	"kinoji": {"what": "Toadsworth in the Toad House", "class": "Kinoji", "none": "not in the game: the DS model is made round"},
	"boss_packun": {"what": "Petey Piranha", "class": "BossPackun", "none": "not in the game"},
	"bosspuku": {"what": "Cheepskipper", "class": "Bosspuku", "none": "not in the game"},
	"sand_worm": {"what": "Mummipokey", "class": "SandWorm", "none": "not in the game"},
	"thunder_jugem": {"what": "Lakithunder", "class": "ThunderJugem", "none": "not in the game. Lakitu in dark colours is the nearest", "find": []},
	"body_1": {"what": "Monty Tank", "class": "Chorotank", "none": "not in the game"},
	"body_2": {"what": "Monty Tank", "class": "Chorotank", "none": "not in the game"},
	"body_3": {"what": "Monty Tank", "class": "Chorotank", "none": "not in the game"},
	"tire": {"what": "Monty Tank, wheels", "class": "Chorotank", "none": "not in the game"},
	"pot": {"what": "pot of the last fight", "class": "PotKoopaJr", "none": "not in the game"},
	"koopa_key": {"what": "boss key", "class": "KoopaKey", "none": "not in the game, plain shape, made round"},
	"bone0": {"what": "bone", "class": "ModelProjectile", "find": ["bone"], "seen": 0},
	"bone1": {"what": "bones of Dry Bowser", "class": "KoopaNew, PotKoopaJr", "none": "not in the game"},
	"bone2": {"what": "bones of Dry Bowser", "class": "KoopaNew, PotKoopaJr", "none": "not in the game"},
	"bone3": {"what": "bones of Dry Bowser", "class": "KoopaNew, PotKoopaJr", "none": "not in the game"},
	"bone4": {"what": "bones of Dry Bowser", "class": "KoopaNew, PotKoopaJr", "none": "not in the game"},
	"bone5": {"what": "bones of Dry Bowser", "class": "KoopaNew, PotKoopaJr", "none": "not in the game"},
	"koopafire1": {"what": "Bowser's fire", "class": "Koopafire", "none": "an effect, made by the renderer"},
	"koopafire2": {"what": "Bowser's fire", "class": "Koopafire", "none": "an effect, made by the renderer"},
	"hana1": {"what": "flowers of the title screen", "class": "SHana", "none": "made by the world part"},
	"hana2": {"what": "flowers of the title screen", "class": "SHana", "none": "made by the world part"},
	"s_logo_U_EU": {"what": "title logo", "class": "SLogo", "none": "drawn by the menu part"},
	"staff_roll": {"what": "page of the credits", "class": "StaffrollAndEnd", "none": "drawn by the menu part"},
	"staff_back": {"what": "page of the credits, back", "class": "StaffrollAndEnd", "none": "drawn by the menu part"},
	"bird": {"what": "birds of the title screen", "class": "TtlBird", "none": "small, made round"},

	# ---------------------------------------------------------------- items, coins, flags, switches
	"coin": {"what": "Star Coin", "class": "StarCoin", "solo": 1, "pack": ["star_coin"], "find": ["star_coinA"], "seen": 1},
	"blie_coin": {"what": "Star Coin already taken", "class": "StarCoin", "solo": 1, "pack": ["star_coin"], "find": ["star_coinB"], "seen": 1},
	"obj_e3_ring": {"what": "red ring", "class": "ObjE3Ring", "find": ["redring", "obj_redring", "ring"], "seen": 0},
	"obj_big_kinoko": {"what": "Mega Mushroom", "class": "ContentObject", "none": "not in the game. The mushroom in the DS colours, drawn large", "find": ["I_kinoko"], "seen": 0},
	"obj_goal_flag": {"what": "goal flag", "class": "GoalFlag", "find": ["goal_flag", "obj_goal_flag", "flag"], "clips": {"wait": ["wait", "flag_wait"]}, "seen": 0},
	"obj_goal_flagR": {"what": "goal flag, secret exit", "class": "GoalFlag", "find": ["goal_flag", "obj_goal_flag", "flag"], "color": "red", "clips": {"wait": ["wait", "flag_wait"]}, "seen": 0},
	"all_goal_flag": {"what": "goal pole", "class": "GoalFlag", "find": ["goal_pole", "obj_goal_pole"], "seen": 0},
	"all_goal_flagR": {"what": "goal pole, secret exit", "class": "GoalFlag", "find": ["goal_pole", "obj_goal_pole"], "color": "red", "seen": 0},
	"s_flag": {"what": "checkpoint flag", "class": "CheckpointFlag, SFlag", "find": ["cyuukan_flag", "obj_cyukan", "middle_flag"], "clips": {"s_flag": ["wait", "flag"]}, "seen": 0},
	"obj_box_switch": {"what": "P switch, ! switch", "class": "FlagToggleBlock", "find": ["p_switch", "obj_p_switch", "switch"], "seen": 0},
	"obj_star_switch": {"what": "star switch", "class": "FlagToggleBlock", "find": ["obj_star_switch"], "seen": 0},
	"hatena_switch": {"what": "? switch", "class": "FlagToggleBlock", "find": ["q_switch", "hatena_switch", "obj_q_switch"], "clips": {"hatena_switch": ["switch", "push"]}, "seen": 0},
	"I_hatena_block": {"what": "? block that turns or hangs", "class": "Block", "none": "blocks are made by the world part"},
	"I_hatena_normal": {"what": "? block, used", "class": "Block", "none": "blocks are made by the world part"},
	"I_hatena_normal2": {"what": "? block", "class": "Block", "none": "blocks are made by the world part"},
	"I_hatena_pata": {"what": "flying ? block", "class": "FlyingRandomBlock", "find": ["patapata_block", "block_fly", "hatena_pata"], "seen": 0},
	"pata_block": {"what": "wings of the flying ? block", "class": "FlyingBlock", "find": ["patapata_block", "block_fly", "wing"], "clips": {"swing": ["wing", "fly"]}, "seen": 0},
	"t_box": {"what": "treasure chest", "class": "MultiPlayer", "none": "not in the game"},
	"jump_step": {"what": "springboard", "class": "JumpStep", "find": ["obj_jumpdai", "jumpdai", "jump_step"], "seen": 0},
	"spin_obj": {"what": "spinning post", "class": "SpinObject", "none": "not in the game"},
	"yajirusi_l": {"what": "arrow sign", "class": "Yajirusi", "find": ["arrow_board", "yajirushi", "kanban"], "seen": 0},
	"yajirusi_r": {"what": "arrow sign", "class": "Yajirusi", "find": ["arrow_board", "yajirushi", "kanban"], "seen": 0},
	"W_tobira": {"what": "door", "class": "Tobira", "find": ["obj_door"], "clips": {"W_tobiraA": ["open", "obj_door_open"], "W_tobiraB": ["open", "obj_door_open"]}, "seen": 1},
	"W_tobira_o": {"what": "ghost house door", "class": "Tobira", "find": ["obj_door_obake"], "clips": {"W_tobira_o_A": ["open", "obj_door_obake_open"]}, "seen": 1},
	"W_tobira_b": {"what": "door to a tower boss", "class": "Tobira", "find": ["obj_door_torideboss"], "clips": {"W_tobira_b_A": ["open"]}, "seen": 1},
	"W_tobira_k": {"what": "door to a castle boss", "class": "Tobira", "find": ["obj_door_shiroboss"], "clips": {"W_tobira_k_A": ["open"]}, "seen": 1},
	"w3_sign": {"what": "boss sign", "class": "PeachAndSign", "none": "not in the game"},
	"w6_sign": {"what": "boss sign", "class": "PeachAndSign", "none": "not in the game"},

	# ---------------------------------------------------------------- platforms and machines
	"W_awa": {"what": "giant bubble", "class": "WAwa", "find": ["waterbubble"], "seen": 1},
	"W_maruta": {"what": "log in the water", "class": "WMaruta", "find": ["maruta", "lift_maruta"], "seen": 0},
	"barrel": {"what": "barrel", "class": "Barrel", "find": ["barrel", "taru"], "seen": 0},
	"normal_lift": {"what": "platform", "class": "HorizontalMover", "find": ["lift_han", "lift"], "seen": 0},
	"rect_lift": {"what": "platform on a line", "class": "RectLift", "find": ["lift_rect", "rail_lift"], "seen": 0},
	"square_lift": {"what": "square platform", "class": "SquareLift", "find": ["lift_square"], "seen": 0},
	"tri_lift": {"what": "triangle platform", "class": "TriLift", "find": ["lift_tri"], "seen": 0},
	"r_lift_L": {"what": "roller lift, large", "class": "RLift", "find": ["lift_rail_L"], "seen": 0},
	"r_lift_S": {"what": "roller lift, small", "class": "RLift", "find": ["lift_rail_S"], "seen": 0},
	"savage_lift": {"what": "fast lift", "class": "SavageLift", "find": ["lift_torokko"], "seen": 1},
	"seesaw_lift": {"what": "seesaw", "class": "Seesaw", "find": ["lift_seesaw", "seesaw"], "seen": 0},
	"swing": {"what": "swing", "class": "Swing", "find": ["lift_swing"], "seen": 0},
	"balanceA": {"what": "scale platform", "class": "BalanceA", "find": ["lift_balance", "balance"], "seen": 0},
	"s_pulley": {"what": "pulley", "class": "SPulley", "find": ["pulley"], "seen": 0},
	"W_turntable": {"what": "turntable to steer the platform", "class": "WTurntable", "none": "not in the game"},
	"W_rift": {"what": "swinging platform on a chain", "class": "WRift", "none": "not in the game"},
	"W_kusari": {"what": "chain link", "class": "WRift", "find": ["chain"], "seen": 0},
	"W_ben": {"what": "valve wheel", "class": "WBen", "none": "not in the game"},
	"W_ben_01": {"what": "valve pipe", "class": "WBen", "none": "not in the game"},
	"W_negi": {"what": "leek platform", "class": "WNegi", "none": "not in the game"},
	"W_daikonbou": {"what": "spiked pillar", "class": "ITestKui", "find": ["big_toge", "kui"], "seen": 0},
	"I_kaiten_ami": {"what": "turning net", "class": "KaitenAmi", "find": ["kanaami_kaiten", "kaiten_ami"], "seen": 0},
	"I_kaiten_waku": {"what": "frame of the turning net", "class": "KaitenWaku", "part_of": "I_kaiten_ami"},
	"I_kurowaku": {"what": "frame of the turning net", "class": "KaitenWaku", "part_of": "I_kaiten_ami"},
	"I_waku_s": {"what": "frame of the turning net", "class": "KaitenWaku", "part_of": "I_kaiten_ami"},
	"I_mominoki_eda": {"what": "fir branch", "class": "Mominoki", "none": "made by the world part"},
	"I_mominoki_eda2": {"what": "fir branch", "class": "Mominoki", "none": "made by the world part"},
	"I_mominoki_yuki2": {"what": "snow on a branch", "class": "Mominoki", "none": "made by the world part"},
	"I_mominoki_yuki3": {"what": "snow on a branch", "class": "Mominoki", "none": "made by the world part"},
	"I_wakaba": {"what": "young leaf", "class": "Wakaba", "none": "made by the world part"},
	"wakaba_yoko": {"what": "young leaf", "class": "Wakaba", "none": "made by the world part"},
	"A_jiku": {"what": "axle", "class": "AJiku", "none": "plain shape, made round"},
	"kuruma3_L": {"what": "wheel platform", "class": "WheelLift", "none": "plain shape, made round"},
	"kuruma3_S": {"what": "wheel platform", "class": "WheelLift", "none": "plain shape, made round"},
	"kuruma4": {"what": "wheel platform", "class": "Kuruma4", "none": "plain shape, made round"},
	"rope_end": {"what": "end of a rope", "class": "SaggingRope", "none": "plain shape, made round"},
	"rc_buranko": {"what": "swing", "class": "Swing", "none": "plain shape, made round"},
	"m_hole": {"what": "manhole", "class": "MHole", "none": "not in the game"},
	"obj_bellows": {"what": "bellows", "class": "ObjBellows", "none": "not in the game"},
	"obj_cork": {"what": "cork", "class": "ObjCork", "none": "not in the game"},
	"I_sandobossjimen": {"what": "sand floor of the boss", "class": "SandWorm", "none": "not in the game"},
	"I_sandoboss_ishi": {"what": "stone of the boss", "class": "SandWorm", "none": "not in the game"},
	"sand_tornado": {"what": "sand geyser, tornado", "class": "SandTornado", "none": "an effect, made by the renderer"},
	"waterland_uzu": {"what": "whirlpool", "class": "WaterlandUzu", "none": "an effect, made by the renderer"},
	"ef_water": {"what": "water spray", "class": "EfWater", "none": "an effect, made by the renderer"},
}

## Pictures of the DS game. "pictures": number of the picture in the class's own list -> [clip, place in it 0..1]. The
## number is the draw index of the class (Goomba: mDrawIndex; KoopaTroopa: row and step of mEntryTable).
const SPRITES := {
	0x53: {"what": "Goomba", "class": "Goomba", "find": ["kuribo"], "height": 16.0, "seen": 1,
		"pictures": {0: ["walk", 0.0], 1: ["walk", 0.125], 2: ["walk", 0.25], 3: ["walk", 0.375], 4: ["walk", 0.5], 5: ["walk", 0.625], 6: ["walk", 0.75], 7: ["walk", 0.875],
			8: ["damage", 0.5], 9: ["damage", 1.0], 10: ["turn", 0.33], 11: ["turn", 0.66], 12: ["walk", 0.0], 13: ["fly", 0.0]}},
	0x54: {"what": "Paragoomba", "class": "Paragoomba", "find": ["patakuri", "kuribo_wing", "kuribo"], "height": 16.0, "wings": 1, "like": 0x53, "seen": 0},
	0x55: {"what": "Mini Goomba", "class": "SmallGoomba", "find": ["mame_kuribo", "kuribo"], "height": 8.5, "like": 0x53, "seen": 0},
	0x5e: {"what": "Koopa Troopa, param & 3: 0 green, 1 red, 2 blue", "class": "KoopaTroopa", "find": ["nokonokoA"], "height": 27.0, "values": "nokonokoA", "seen": 1,
		"rows": {0: "walkA", 1: "shell", 2: "turn", 3: "turn", 4: "fly", 5: "turn", 6: "walkA"}, "shell": ["nokonoko_shell"]},
	0x5f: {"what": "Koopa Paratroopa", "class": "Paratroopa", "find": ["patapata", "nokonokoA"], "height": 27.0, "wings": 1, "like": 0x5e, "values": "nokonokoA", "seen": 0},
	0x21: {"what": "coin that lies or falls", "class": "PickupCoin", "find": ["obj_coin", "coin"], "height": 14.0, "seen": 0},
	0x22: {"what": "coin that lies or falls", "class": "PickupCoin", "find": ["obj_coin", "coin"], "height": 14.0, "seen": 0},
	0x42: {"what": "coin out of a block", "class": "Coin", "find": ["obj_coin", "coin"], "height": 14.0, "seen": 0},
	0x50: {"what": "red coin", "class": "RedCoin", "find": ["obj_coin_red", "obj_coin", "coin"], "color": "red", "height": 14.0, "seen": 0},
}

## Items, by the kind the running item has (mKind of ContentObject).
const ITEMS := {
	0: {"what": "Super Mushroom", "find": ["I_kinoko"], "height": 16.0, "seen": 0},
	1: {"what": "Fire Flower", "find": ["I_fireflower"], "height": 16.0, "seen": 0},
	2: {"what": "Super Star", "find": ["I_star"], "height": 16.0, "seen": 1},
	3: {"what": "coin", "find": ["obj_coin", "coin"], "height": 14.0, "seen": 0},
	4: {"what": "Mega Mushroom", "like_model": "obj_big_kinoko", "height": 32.0, "seen": 0},
	6: {"what": "1-Up Mushroom", "find": ["I_life_kinoko", "I_1up_kinoko"], "height": 16.0, "seen": 0},
	7: {"what": "vine that grows", "none": "made by the world part"},
	8: {"what": "Blue Shell", "find": ["nokonoko_shell"], "color": "blue", "height": 14.0, "seen": 1},
	13: {"what": "Mini Mushroom", "find": ["I_mini_kinoko", "I_mame_kinoko"], "height": 8.0, "seen": 0},
}

## DS animation of the players -> animation of the newer games. Both games use the same names for most of them (the
## Wii names are those of AnmID_e in the NSMBW-Decomp project). "@" in front: only the DS game has it, the poses of the DS
## animation are carried over bone by bone (retarget.gd); the names after it are the emergency choice.
const PLAYER := {
	"wait": ["wait"], "small_wait": ["wait"], "L_wait": ["wait"], "walk": ["walk"], "L_walk": ["walk"], "run": ["run"], "L_run": ["run"],
	"b_dash": ["b_dash"], "b_dash2": ["b_dash2", "b_dash"], "turn": ["turn"], "trned": ["turned"], "pipe_pose": ["wait"], "course_in": ["course_in"],
	"coin_comp": ["coin_comp"], "door_walk": ["door_walk", "walk"], "low_walk": ["low_walk"], "push": ["@", "walk"],
	"jump": ["jump"], "jump2": ["jump2"], "jumped": ["jumped"], "small_jumped": ["jumped"], "2jump1": ["2jmp_c_1"], "2jump2": ["2jump2"], "2jumped": ["2jumped"],
	"jump_b": ["jump"], "jump_c": ["jump"], "jump_d": ["jump"], "jump_e": ["jump"], "2jmp_b_1": ["2jmp_c_1"], "2jmp_b_2": ["2jmp_c_2"], "2jmp_c_1": ["2jmp_c_1"],
	"2jmp_c_2": ["2jmp_c_2"], "2jmp_d_1": ["2jmp_c_1"], "2jmp_d_2": ["2jmp_c_2"], "2jmp_e_1": ["2jmp_c_1"], "2jmp_e_2": ["2jmp_c_2"], "roll_jump": ["roll_jump"],
	"wsld": ["wsld"], "wjmp": ["w_jump1", "jump"], "w_jump1": ["w_jump1"], "w_jump2": ["w_jump2"], "w_jump_ed": ["2jumped", "jumped"], "jump_hang": ["jump_hang"],
	"spin_jump": ["spin_jump2"], "spin_jump2": ["spin_jump2"], "spin_jump_st": ["spin_st", "spin_jump2"], "spin_jump_end": ["spin_jump_end"], "spin_jump_off": ["spin_end", "spin_jump_end"],
	"hipsr": ["hipsr"], "hipat": ["hipat"], "hiped": ["hiped"], "stoop": ["stoop"], "squat_start": ["stoop_start"], "slip": ["slip"], "sliped": ["sliped"],
	"slpla": ["slip"], "sldct": ["slip"], "slpbk": ["ice_slip_b", "slip"], "fire_at": ["fire_at"], "shoot": ["shoot"], "star_roll": ["star_roll"], "roll": ["roll_jump"],
	"carry_start": ["carry_wait"], "carry_wait": ["carry_wait"], "carry_walk": ["carry_walk"], "carry_pose": ["carry_wait"], "carry_throw": ["carry_throw"],
	"swim_in": ["swim"], "swim_wait": ["swim_wait"], "swim": ["swim"], "paddle_1": ["paddle_1"], "paddle_2": ["paddle_2"], "paddle_end": ["swim_wait"],
	"swim_carry": ["paddle_carry"], "paddle_carry": ["paddle_carry"], "swim_throw": ["swim_throw"], "swim_walk": ["swim_walk"], "swim_standing": ["swim_standing"],
	"swim_dead": ["dead"], "dead": ["dead"], "dead_pose": ["dead_pose"], "lost": ["get_down", "dow_b"], "sdown": ["dow_b", "dam_b"], "shfdn": ["dam_f"],
	"sfbdn": ["dam_b"], "sffdn": ["dam_f"], "firejmp": ["firejmp"], "e_shock": ["e_shock"], "e_down": ["dow_b", "e_shock"], "e_damage1": ["e_shock"], "e_damage2": ["dow_b"],
	"tree_start": ["tree_start"], "tree_wait": ["tree_wait"], "tree_climb": ["tree_climb"], "tree_pose": ["tree_pose"], "monkey_start": ["monkey_start"],
	"monkey_wait_r": ["monkey_wait_r"], "monkey_wait_l": ["monkey_wait_l"], "monkey_r_to_l": ["monkey_r_to_l"], "monkey_l_to_r": ["monkey_l_to_r"],
	"net_wait": ["net_wait"], "net_walk1": ["net_walk1"], "net_walk2": ["net_walk2"], "net_attack": ["net_attack"], "pea_plant": ["pea_plant"], "pea_plant_st": ["pea_plant_st"],
	"pea_plant_wait": ["pea_plant_wait"], "wall_wait": ["wall_wait"], "wall_walk_l": ["wall_walk_l"], "wall_walk_r": ["wall_walk_r"], "hang_start": ["hang_start"],
	"hang_up": ["hang_up"], "hang_wait": ["hang_wait"], "hang_walk_l": ["hang_walk_l"], "hang_walk_r": ["hang_walk_r"], "rope_swing": ["rope_swing"],
	"goal_jump": ["goal_jump"], "goal_jump_ed": ["goal_jump_ed"], "goal_puton_cap": ["goal_puton_cap"], "boss_key_get": ["boss_key_get"],
	# only in the DS game
	"scale_up": ["@", "wait"], "big_wait": ["@", "wait"], "big_walk": ["@", "walk"], "big_jump_st": ["@", "jump"], "big_jump_ed": ["@", "jumped"], "big_jmp_2": ["@", "jump2"],
	"big_hip_st": ["@", "hipsr"], "big_hip_at": ["@", "hipat"], "big_hip_ed": ["@", "hiped"], "big_hip_squat": ["@", "stoop"], "big_goal": ["@", "goal_puton_cap"],
	"shell_in": ["@", "stoop"], "shell_run": ["@", "run"], "shell_walk": ["@", "walk"], "shell_b_dush": ["@", "b_dash"], "shell_b_dush2": ["@", "b_dash2"], "shell_puton_cap": ["@", "goal_puton_cap"],
	"zero_g_jump": ["@", "jump"], "zero_g_jump2": ["@", "jump2"], "zero_g_walk": ["@", "walk"], "zero_g_jump_ed": ["@", "jumped"],
	"rope_walk": ["@", "carry_walk"], "rope_wait": ["@", "wait"], "rope_wait2": ["@", "wait"], "rope_jump_ed": ["@", "jumped"],
	"buried": ["@", "stoop"], "buried_st": ["@", "stoop"], "buried_ed": ["@", "jump"], "buried_damage": ["@", "stoop"],
	"find": ["@", "dm_notice"], "find_loop": ["@", "dm_noti_wait"], "find_surprise": ["@", "dm_surprise"], "bt_goal_jmp": ["@", "goal_jump"], "bt_goal_out": ["@", "goal_jump_ed"],
	"bt_wait": ["@", "wait"], "bt_surprise": ["@", "dm_surprise"], "jr_crear": ["@", "coin_comp"], "m_kiss": ["@", "dm_glad"], "m_fall_wait": ["@", "wait"], "m_escort": ["@", "dm_escort"],
	"m_shy": ["@", "dm_glad"], "opm_brake": ["@", "turn"], "opm_notice": ["@", "dm_notice"], "opm_noti_wait": ["@", "dm_noti_wait"], "opm_surprise1": ["@", "dm_surprise"],
	"opm_surprise2": ["@", "dm_surprise"], "opm_person": ["@", "wait"], "opm_jr_notice": ["@", "dm_notice"], "opm_look_up": ["@", "dm_surp_wait"],
}

## Forms of the players (WideObject.power): size, colours, extra parts.
const FORMS := {
	0: {"what": "small", "body": "small"}, 1: {"what": "Super", "body": "big"}, 2: {"what": "Fire", "body": "big", "color": "fire"},
	3: {"what": "Mega", "body": "big"}, 4: {"what": "Mini", "body": "small"}, 5: {"what": "Shell", "body": "big", "extra": "mario_shell"},
}

## Things without a 3D model in the DS game. Without files of the player that have them, the DS picture stays.
## "picture": material -> its colour picture, for variants of one model.
## "ds": the DS game has this shape under another name, "ds_red": its green parts become red.
const EXTRA := {
	"x:koopa_red": {"what": "red Koopa Troopa", "pack": ["nokonokoA"], "find": ["nokonokoA"], "clips": {"walk": ["walkA"], "fly": ["flyA", "walk"]}, "ds": "nokonoko", "ds_red": 1, "picture": {"mat_nokonokoA": "nokonoko.2"}, "seen": 1},
	"x:koopa_fly": {"what": "green Koopa with wings", "pack": ["nokonokoA"], "find": ["nokonokoA"], "clips": {"walk": ["walkA"], "fly": ["flyA", "walk"]}, "ds": "nokonoko", "picture": {"mat_nokonokoA": "nokonoko.1"}, "seen": 1},
	"x:wing": {"what": "wings", "find": ["wing"], "seen": 1},
	"x:mushroom": {"what": "Super Mushroom", "find": ["I_kinoko"], "picture": {"mat_kinoko": "I_kinoko.0"}, "seen": 1},
	"x:mushroom_1up": {"what": "1-Up Mushroom", "find": ["I_kinoko"], "picture": {"mat_kinoko": "I_kinoko.1"}, "seen": 1},
	"x:mushroom_mini": {"what": "Mini Mushroom", "find": ["I_kinoko"], "picture": {"mat_kinoko": "I_kinoko.2"}, "seen": 1},
	"x:flower": {"what": "Fire Flower", "find": ["I_fireflower"], "seen": 1},
	"x:flower_ice": {"what": "Ice Flower", "find": ["I_iceflower"], "seen": 0},
	"x:propeller": {"what": "Propeller Mushroom", "pack": ["I_propeller"], "find": ["I_propeller_model"], "seen": 0},
	"x:acorn": {"what": "Super Acorn", "find": ["I_musasabi"], "seen": 0},
	"x:star": {"what": "Super Star", "find": ["I_star"], "seen": 1},
	"x:coin": {"what": "coin", "find": ["obj_coin"], "seen": 1},
	"x:piece": {"what": "piece of a broken brick", "find": ["block_broken"], "tiles": 1, "seen": 1},
	"x:pipe_mouth": {"what": "upper end of a pipe", "pack": ["obj_dokan"], "find": ["obj_dokan_A"], "seen": 1},
	"x:pipe_body": {"what": "pipe", "pack": ["obj_dokan"], "find": ["obj_dokan_B"], "seen": 1},
}

## Enemies whose Wii U model has the skeleton of the DS model (compared bone by bone): they take their bones from the
## running game like the players. "size": model units per DS unit, left out = from the length of the bones. "names": bones that
## are called differently in the DS game. "by_param": colours, [mask, {number in the level data: {material: picture}}].
const SAME_BONES := {
	"karon_body": {}, "karon_head": {"size": 1.0}, "togezo": {},
	"pukupuku": {"size": 1.0, "names": {"armR": "arm_R", "mouth": "skl_root"}, "by_param": [15, {1: {"mat_pukupuku": "pukupuku.1"}, 7: {"mat_pukupuku": "pukupuku.1"}}]}, "gesso": {}, "paipo": {}, "jump_step": {"size": 1.0},
	"pakkun": {}, "v_pakkun": {},
	"bombhei": {"names": {"spring": "", "ef_bombhei": "ef_fire", "root_parachute": ""}},
}

## Enemies with another skeleton than on the DS: they play their own animation of the same name at the same share of its
## length ("clips" and "more" of the entry), or stand still if they have none. Value: size compared with what the DS
## draws, 0 = as tall as the DS model.
const BY_CLIPS := {
	"koopa": 0.89, "koopa_jr": 1.36, "met_body": 1.0, "met_shell": 0.0, "wanwan": 1.0, "dossun": 0.0, "killer": 1.0, "bilikyu": 0.68, "hammer_bros": 0.82,
	"jugem_body": 1.0, "jugem_cloud": 1.0, "keronpa": 1.0, "bakubaku": 0.0, "sanbo_head": 0.0, "sanbo_body": 0.0,
	"toge_met_body": 1.0, "wait_model": 0.0, "basabasa": 0.0, "mega_bros": 0.74, "m_hammer": 0.6, "I_hanmmer": 0.75, "boomerang": 0.0,
	"big_pukupuku": 0.0, "head": 0.0, "body01": 0.0, "body02": 0.0, "body03": 0.0, "body04": 0.0,
}
## Colours of these by the class of the game's object: {class number: {material: picture}}.
const BY_KIND := {"hammer_bros": {0x58: {"mat_bros_all": "bros_all.1"}, 0x59: {"mat_bros_all": "bros_all.2"}}}
## Built around another point or another way round than the DS model: [turn around the upright axis in degrees, shift].
const PLACED := {"I_hanmmer": [90.0, Vector3(0, -7, 0)], "boomerang": [0.0, Vector3(0, 10, -6)]}
## These hop while they walk, on the DS one foot stays on the ground: the lower one of these bones is kept there.
const FEET := {"hammer_bros": ["ankle_l1", "ankle_r1"], "mega_bros": ["ankle_l1", "ankle_r1"]}
## Not "gabon": the Spike of the snow levels has another shape in the DS game.
## Parts of the DS that are already in the better model of the body they belong to.
const INSIDE := {"met_shell": "met_body"}

## For the import of the player's files (scripts/ui/data/wiiu_files.gd): what is shown with them -> its archives.
const NEEDS := {
	"Mario": ["MarioMdl"],
	"Luigi": ["LuigiMdl"],
	"Goomba": ["kuribo"],
	"Koopa Troopa": ["nokonokoA"],
	"Winged Koopa Troopa": ["nokonokoA", "wing"],
	"mushrooms": ["I_kinoko"],
	"Fire Flower": ["I_fireflower"],
	"Super Star": ["I_star"],
	"coins": ["obj_coin"],
	"Star Coins": ["star_coin"],
	"brick pieces": ["block_broken", "1-1"],
	"springboard": ["jump_step"],
	"Dry Bones": ["karon"],
	"Cheep Cheep": ["pukupuku"],
	"Cheep Chomp": ["bakubaku"],
	"Blooper": ["gesso"],
	"Spiny": ["togezo"],
	"Buzzy Beetle": ["met"],
	"Bob-omb": ["bombhei"],
	"Piranha Plant": ["pakkun"],
	"Chain Chomp": ["wanwan"],
	"Thwomp": ["dossun"],
	"Bullet Bill": ["killer"],
	"Amp": ["bilikyu"],
	"Hammer Bro": ["bros"],
	"Lakitu": ["jugem"],
	"Swooper": ["basabasa"],
	"Spike Top": ["met_toge"],
	"Sledge Bro": ["bros_mega"],
	"Wiggler": ["hanachan"],
	"Flame Chomp": ["keronpa"],
	"Pokey": ["sanbo"],
	"Bowser Jr.": ["koopaJr"],
	"Bowser": ["koopa_model", "koopa"],
}
## Copied too when they are there, for later versions.
const NICE := ["I_iceflower", "I_propeller", "I_musasabi", "P_rcha", "obj_dokan", "obj_block", "teresa", "paipo", "kuriboMini", "kuriboBig", "nokonokoBig", "bros_mega", "hanachan", "peach", "fire_cannon", "middle_flag", "goal_set", "KinopioMdl"]

## Suits of the Deluxe game mode, by ExtraPower (core/deluxe/deluxe.h): 2 propeller, 3 acorn. Same bones as the usual body.
## 1 (ice) is the usual body with the third set of colours. "name@2" is the model in that suit.
const SUITS := {
	2: {"mario_model": "PLMB_model", "mario_head_cap": "PLMH_model", "mario_head_nocap": "PLMH_model", "luigi_model": "PLLB_model", "luigi_head_cap": "PLLH_model", "luigi_head_nocap": "PLLH_model"},
	3: {"mario_model": "MMB_model", "mario_head_cap": "MMH_model", "mario_head_nocap": "MMH_model", "luigi_model": "MLB_model", "luigi_head_cap": "MLH_model", "luigi_head_nocap": "MLH_model"},
}
const ICE := 1

const KIND_WORDS := [["dead", "damage", "down", "dow", "dam"], ["walk", "run", "move", "dash"], ["fly", "wing", "swim"], ["attack", "throw", "fire", "shoot"],
	["jump", "jmp"], ["open"], ["wait", "stop", "idle"]]


## Best clip of a model for a DS animation. have: names the model has. player: use PLAYER instead of the entry.
static func match_clip(ds: String, entry: Dictionary, have: Array) -> String:
	if have.is_empty(): return ""
	var low := {}
	for h in have: low[String(h).to_lower()] = h
	var wanted: Array = PLAYER.get(ds, []) if entry.get("player", 0) else entry.get("clips", {}).get(ds, [])
	for n in wanted:
		if low.has(String(n).to_lower()): return low[String(n).to_lower()]
	var d := ds.to_lower()
	if low.has(d): return low[d]
	for h in low:                         # "kuribo_walk", "walkA"
		if h.ends_with("_" + d) or h.begins_with(d): return low[h]
	for words in KIND_WORDS:
		for x in words:
			if not d.contains(x): continue
			for y in words:
				for h in low:
					if h.contains(y): return low[h]
	for y in KIND_WORDS[-1]:
		for h in low:
			if h.contains(y): return low[h]
	return have[0]
