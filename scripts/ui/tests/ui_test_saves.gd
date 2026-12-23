class_name UiTestSaves
## Save data made up for tests, written with the original layout and checksum.

static func sample() -> PackedByteArray:
	var b := SaveVault.blank()
	put(b, 2, _file(2, 5, 27, 41350, 21, 7))
	put(b, 7, _file(6, 32, 80, 904200, 130, 40))
	put(b, 12, _file(0, 5, 0, 0, 0, 0, false))
	return b


static func _file(world: int, lives: int, coins: int, score: int, stars: int, spent: int, used := true) -> PackedByteArray:
	var d := PackedByteArray()
	d.resize(584)
	d.encode_u32(0, SaveVault.VERSION_FILE)
	d.encode_u32(4, 1 if used else 0)
	for v in [[0x0C, lives], [0x10, coins], [0x14, score], [0x18, stars], [0x1C, spent], [0x20, world]]:
		d.encode_u32(v[0], v[1])
	return d


static func put(b: PackedByteArray, number: int, data: PackedByteArray) -> void:
	for half in [0, SaveVault.HALF]:
		var at: int = half + number * 0x80
		b.encode_u16(at, SaveVault.checksum(data))
		for i in 8:
			b[at + 2 + i] = SaveVault.MAGIC[i]
		for i in data.size():
			b[at + 10 + i] = data[i]
