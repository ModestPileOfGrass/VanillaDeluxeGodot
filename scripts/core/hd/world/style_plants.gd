class_name StylePlants
extends RefCounted
## Spreads leaves, brush dabs or yarn over a group of balls. Used by the bushes of several styles.


## balls: [centre, radius] each. size: leaf length, dense: leaves per pixel of surface, messy: random direction, lift: how far the tips
## stand off. Gives [Transform3D (y = along the leaf, z = outwards), direction of the round body, random 0..1] per leaf.
static func spread(balls: Array, seed: int, size: float, dense: float, messy: float, lift: float, depth := 1.0) -> Array:
	var rng := RandomNumberGenerator.new()
	rng.seed = seed
	var out := []
	for b in balls:
		var r: float = b[1]
		var count := int(4 * PI * r * r * dense)
		for i in count:
			var y := 1.0 - 2.0 * (i + 0.5) / count
			var a := i * 2.399963 + rng.randf() * 0.5
			var s := sqrt(1.0 - y * y)
			var d := Vector3(cos(a) * s, y, sin(a) * s)
			if d.z < -0.3: continue
			var p: Vector3 = b[0] + d * Vector3(1, 1, depth) * r * 0.95
			if p.y < 0.3: continue
			var inside := false
			for o in balls:
				if o != b and ((p - o[0]) / Vector3(1, 1, depth)).length() < o[1] * 0.90: inside = true
			if inside: continue
			var down := (Vector3.DOWN - d * d.dot(Vector3.DOWN) + Vector3(rng.randf() - 0.5, rng.randf() - 0.5, rng.randf() - 0.5) * messy).normalized()
			var dir := (down + d * lift).normalized()
			var x := dir.cross(d).normalized()
			var k := size * rng.randf_range(0.75, 1.25) * clampf(r / 11.0, 0.75, 1.25)
			out.append([Transform3D(Basis(x * k, dir * k, x.cross(dir) * k), p - dir * k * 0.45), d, rng.randf()])
	return out


## Tone of a palette (dark to light) for a direction, with the light from the upper left.
static func tone(palette: Array, d: Vector3, chance: float, noisy := 0.25) -> Color:
	var l := d.dot(Vector3(-0.42, 0.78, 0.46)) * 0.55 + 0.45 + (chance - 0.5) * noisy
	return Color.html(palette[clampi(int(l * palette.size()), 0, palette.size() - 1)])


## The dark round bodies below the leaves.
static func core(balls: Array, colour: Color, shrink := 0.86, depth := 1.0) -> ArrayMesh:
	var m := HdMesh.new()
	m.tint = colour
	for b in balls:
		m.xf.origin = b[0]
		m.add_blob(Vector3(b[1], b[1], b[1] * depth) * shrink, 18)
	return m.build()


## One flat stroke or leaf, 1 high, 1 wide: root at 0, tip at y = 1. point 0: round like a dab, 1: long and pointed.
static func stroke(point := 1.0, bow := 0.12, steps := 5) -> ArrayMesh:
	var m := HdMesh.new()
	for i in steps + 1:
		var t := float(i) / steps
		var pointed := pow(1.0 - pow(t, 1.6), 0.8) * (0.55 + 0.45 * minf(t * 4.0, 1.0))
		var round_ := sqrt(maxf(0.0, 1.0 - pow(absf(t * 2.0 - 1.0), 2.6)))
		var w := 0.5 * lerpf(round_, pointed, point)
		for s in [-1.0, 0.0, 1.0]:
			m.vert(Vector3(s * w, t, bow * sin(PI * t) - absf(s) * w * 0.18), Vector3(s * 0.4, 0.1, 1), Vector2(s * 0.5 + 0.5, t))
	m.grid(0, steps + 1, 3, true)
	return m.build()
