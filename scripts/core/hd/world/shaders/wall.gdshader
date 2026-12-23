shader_type spatial;
// Rock and stone walls. UV = place in pixels (y down).
// On the level's own ground: COLOR.r = pixels below the surface / 128, g = distance to the outline / 16, b = 1 at the back.
// far = 1 (background walls): COLOR is not used.
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"
uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform int kind : hint_range(0, 2) = 0;        // 0 rock, 1 mixed blocks, 2 even bricks
uniform vec4 colour : source_color = vec4(0.30, 0.36, 0.50, 1.0);
uniform vec4 colour_b : source_color = vec4(0.22, 0.26, 0.40, 1.0);   // other stones, veins
uniform vec4 joint_colour : source_color = vec4(0.08, 0.09, 0.14, 1.0);
uniform vec4 trim_colour : source_color = vec4(0.8, 0.8, 0.75, 1.0);
uniform float trim = 0.0;          // height of the lighter stones along the surface
uniform float trim_width = 16.0;
uniform vec2 block = vec2(16.0, 8.0);
uniform float joint = 0.8;
uniform float soft = 1.4;
uniform float relief = 1.0;
uniform float grain = 0.4;
uniform float vary = 0.25;
uniform float blotch = 0.25;
uniform float rough = 0.85;
uniform float gloss = 0.25;
uniform float facet = 22.0;        // size of the rock faces
uniform float far = 0.0;
uniform float shade_top = 0.0;     // darker right under the surface
uniform float shade_edge = 0.25;
uniform float inside = 0.0;        // darker inside, so that the outline stands out
uniform float haze = 0.0;
uniform vec4 haze_colour : source_color = vec4(0.5, 0.6, 0.8, 1.0);
uniform float fill = 0.0;
uniform float caustic = 0.0;       // moving light under water
uniform vec4 caustic_colour : source_color = vec4(1.0, 0.92, 0.65, 1.0);
varying mat3 frame;
varying vec3 world;

void vertex() {
	vec3 along = abs(NORMAL.x) > 0.95 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
	frame = mat3(normalize((MODELVIEW_MATRIX * vec4(along, 0.0)).xyz), normalize((MODELVIEW_MATRIX * vec4(0.0, -1.0, 0.0, 0.0)).xyz), NORMAL);
	world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

vec2 rnd2(vec2 p) { return fract(sin(vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)))) * 43758.5453); }

// Block at p: distance to its edge, and a number for it.
float blocks(vec2 p, float depth, out float id) {
	vec2 a, size;
	if (trim > 0.0 && depth < trim) {
		a = vec2(floor(p.x / trim_width) * trim_width, 0.0);
		id = 2.0 + rnd2(a).x;
		vec2 t = vec2(p.x - a.x, depth);
		vec2 u = min(t, vec2(trim_width, trim) - t);
		return min(u.x, u.y) - joint * 0.5;
	}
	if (kind == 2) {
		float row = floor(p.y / block.y);
		float shift = mod(row, 2.0) * 0.5 * block.x;
		a = vec2(floor((p.x + shift) / block.x) * block.x - shift, row * block.y);
		size = block;
	} else {  // squares of two by two tiles, cut in one of five ways
		vec2 big = floor(p / 32.0) * 32.0;
		float way = rnd2(big).x;
		size = way < 0.22 ? vec2(32.0) : way < 0.45 ? vec2(32.0, 16.0) : way < 0.62 ? vec2(16.0, 32.0) : way < 0.85 ? vec2(16.0) : vec2(16.0, 8.0);
		a = big + floor((p - big) / size) * size;
	}
	id = rnd2(a + 0.5).x;
	vec2 f = p - a;
	vec2 d = min(f, size - f);
	vec2 q = max(vec2(soft * 1.4) - d, vec2(0.0));
	return min(soft * 1.4 - length(q), min(d.x, d.y)) - joint * 0.5;
}

// Rock faces: each has its own tilt.
float rock(vec2 p, out float id, out float gap) {
	p += (vec2(texture(noise, p / 170.0).r, texture(noise, p / 170.0 + 0.43).r) - 0.5) * 14.0;
	vec2 g = p / facet;
	vec2 c = floor(g);
	float first = 9.0, second = 9.0;
	vec2 cell = vec2(0.0), off = vec2(0.0);
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		vec2 q = c + vec2(float(x), float(y));
		vec2 d = g - q - rnd2(q);
		float l = dot(d, d);
		if (l < first) { second = first; first = l; cell = q; off = d; }
		else if (l < second) second = l;
	}
	id = rnd2(cell + 3.7).x;
	gap = sqrt(second) - sqrt(first);
	return dot(off, rnd2(cell + 9.1) - 0.5) * facet * 0.42 + smoothstep(0.0, 0.10, gap) * 1.2;
}

float height(vec2 p, float depth, out float id, out float gap) {
	float h;
	if (kind == 0) h = rock(p, id, gap) * relief;
	else {
		gap = smoothstep(0.0, soft, blocks(p, depth, id));
		h = gap * relief + (texture(noise, p / 70.0).r - 0.5) * 1.6 * relief;
	}
	return h + (texture(noise, p / 58.0).b - 0.5) * grain * 2.0;
}

float light_net(vec2 p) {
	float a = texture(noise, p / 90.0 + vec2(TIME * 0.018, TIME * 0.011)).g;
	float b = texture(noise, p / 74.0 - vec2(TIME * 0.015, -TIME * 0.013) + 0.4).g;
	return smoothstep(0.55, 1.25, a + b * 0.85);
}

void fragment() {
	vec2 p = UV;
	float depth = far > 0.5 ? 999.0 : COLOR.r * 128.0;
	float id = 0.0, gap = 1.0, x1 = 0.0, x2 = 0.0;
	float e = 0.35;
	float h = height(p, depth, id, gap);
	vec2 g = vec2(height(p + vec2(e, 0.0), depth, x1, x2) - h, height(p + vec2(0.0, e), depth + e, x1, x2) - h) / e;
	g = clamp(g, vec2(-2.5), vec2(2.5));
	NORMAL = normalize(NORMAL - frame[0] * g.x - frame[1] * g.y);
	float n = texture(noise, p / 210.0).r;
	vec3 c = mix(colour.rgb, colour_b.rgb, kind == 0 ? smoothstep(0.35, 0.75, fract(id * 7.0) * 0.6 + n * 0.6) : step(0.62, fract(id * 5.3)));
	if (id >= 2.0) c = trim_colour.rgb;
	c *= 1.0 + (fract(id * 13.7) - 0.5) * 2.0 * vary + (n - 0.5) * 2.0 * blotch + (texture(noise, p / 37.0).b - 0.5) * 0.3;
	float crack = kind == 0 ? 1.0 - smoothstep(0.0, 0.09, gap) : 1.0 - gap;
	c = mix(c, joint_colour.rgb, crack * 0.85);
	if (far < 0.5) {
		c *= 1.0 - shade_edge * (1.0 - smoothstep(0.0, 0.4, COLOR.g)) * step(trim, depth);
		c *= 1.0 - shade_top * exp(-max(depth - trim, 0.0) / 6.0) * step(trim, depth);
		c *= 1.0 - inside * smoothstep(0.35, 1.0, COLOR.g);
		c *= mix(1.0, 0.4, COLOR.b);
	}
	ALBEDO = mix(c, haze_colour.rgb, haze);
	AO = 1.0 - 0.5 * crack;
	AO_LIGHT_AFFECT = 0.4;
	ROUGHNESS = rough;
	SPECULAR = gloss * (1.0 - haze);
	EMISSION = ALBEDO * fill;
	if (caustic > 0.0) EMISSION += caustic_colour.rgb * (0.3 + c) * light_net(world.xy) * caustic * clamp(0.35 + (INV_VIEW_MATRIX * vec4(NORMAL, 0.0)).y, 0.0, 1.0);
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
	STYLE(ALBEDO)
}
