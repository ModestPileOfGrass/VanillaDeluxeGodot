class_name WiiFiles
## The player's own New Super Mario Bros. Wii files (folder DATA/files, extracted with Dolphin). scripts/port/wii_assets.gd
## reads them; this class finds and remembers the folder. Everything works without them too.

## What the menu and the HUD read, and for what.
const LIST := {
	"Layout/gameScene/gameScene.arc": "heads, coins, Star Coins and clock (im_marioIcon_01, im_luijiIcon_01, im_coin_01, im_collectionCoin_01, im_collectionOff_00, im_timer_00)",
	"Layout/stockItem/stockItem.arc": "item pictures (im_kinoko_02, im_fireFlower_02, im_mameKinoko_02, im_star_02)",
	"US/EngUS/Font/mj2d01_marioFont_64_IA4.brfnt": "letters and numbers"}


## The folder that holds the files: the chosen one, one inside it, or one above it. "" when there is none.
static func find(path: String) -> String:
	for p in [path, path.path_join("files"), path.path_join("DATA/files"), path.get_base_dir(), path.get_base_dir().get_base_dir()]:
		if FileAccess.file_exists(p.path_join("Layout/gameScene/gameScene.arc")):
			return p
	return ""


static func use(root: String) -> void:
	var f := FileAccess.open("user://wii_dir.txt", FileAccess.WRITE)
	if f:
		f.store_string(root)
		f.close()
	forget()


## Drops what was already read, so another folder takes effect at once.
static func forget() -> void:
	for d: Dictionary in [PortWiiAssets._arcs, PortWiiAssets._tex, PortWiiAssets._font, PortWiiAssets._fonts]:
		d.clear()
	MenuDraw.refresh()
