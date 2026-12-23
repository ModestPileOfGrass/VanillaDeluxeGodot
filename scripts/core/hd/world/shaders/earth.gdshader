shader_type spatial;
// Earth of the level: folded clay layers with stones in it. UV = level position in pixels (y down).
// COLOR.r = pixels below the surface / 128, COLOR.g = distance to the outline / 16, COLOR.b = 1 at the back.
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"

uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec4 light : source_color = vec4(0.97, 0.75, 0.32, 1.0);
uniform vec4 band : source_color = vec4(0.95, 0.40, 0.16, 1.0);
uniform vec4 deep : source_color = vec4(0.55, 0.25, 0.10, 1.0);
uniform vec4 stone : source_color = vec4(0.93, 0.80, 0.58, 1.0);
uniform float layer = 16.0;       // height of one layer
uniform float fold = 4.0;         // how far the layers hang down in the middle of a tile
uniform float fold_width = 16.0;
uniform float wander = 2.0;       // uneven layers
uniform float band_size = 0.34;   // part of a layer with the second colour
uniform float relief = 1.0;       // depth of the layer steps
uniform float stones = 0.5;       // 0..1
uniform float stone_scale = 1.0;
uniform float grain = 0.25;       // height of the fine grain
uniform float grain_colour = 0.10;
uniform float rough = 0.85;
uniform float gloss = 0.3;
uniform float shade_edge = 0.35;  // darker towards the sides
uniform float shade_grass = 0.6;  // shadow below the grass
uniform float cracks = 0.0;

varying vec3 tangent_view;
varying vec3 down_view;

void vertex() {
	vec3 along = abs(NORMAL.x) > 0.95 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
	tangent_view = (MODELVIEW_MATRIX * vec4(along, 0.0)).xyz;
	down_view = (MODELVIEW_MATRIX * vec4(0.0, -1.0, 0.0, 0.0)).xyz;
}

float layer_pos(vec2 p) {
	float bend = 1.0 - abs(sin(p.x / fold_width * 3.14159265));
	bend = 1.0 - bend * bend;
	float w = (texture(noise, p / 300.0).r - 0.5) * 2.0 * wander * 2.0;
	return (p.y - fold * bend + w) / layer + 0.18;
}

vec2 rnd2(vec2 p) {
	return fract(sin(vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)))) * 43758.5453);
}

// Round stones, at most one in each field of a loose grid. Height 0..1.
float dome(vec2 p, out float id) {
	float field = 9.0 / stone_scale;
	vec2 g = p / field;
	vec2 c = floor(g);
	float best = 0.0;
	id = 0.0;
	p += (texture(noise, p / 40.0).rb - 0.5) * 1.8;
	g = p / field;
	for (int y = -1; y <= 1; y++) {
		for (int x = -1; x <= 1; x++) {
			vec2 q = c + vec2(float(x), float(y));
			vec2 a = rnd2(q);
			vec2 b = rnd2(q + 17.0);
			if (b.x > stones * 0.6) continue;
			vec2 d = g - q - 0.2 - 0.6 * a;
			float t = (b.y - 0.5) * 1.6;
			d = mat2(vec2(cos(t), sin(t)), vec2(-sin(t), cos(t))) * d;
			float r = 0.20 + 0.26 * a.y;
			float h = 1.0 - dot(d / vec2(1.25, 0.85), d / vec2(1.25, 0.85)) / (r * r);
			if (h > best) { best = h; id = a.x; }
		}
	}
	return sqrt(best);
}

float height(vec2 p) {
	float f = fract(layer_pos(p));
	float h = relief * (pow(f, 1.6) * 1.6 - smoothstep(0.955, 1.0, f) * 1.6);
	float id = 0.0;
	if (stones > 0.0) h += dome(p, id) * 1.6;
	h += (texture(noise, p / 64.0).b - 0.5) * grain * 2.0;
	h -= cracks * smoothstep(0.80, 1.0, texture(noise, p / 90.0).g) * 1.5;
	return h;
}

void fragment() {
	vec2 p = UV;
	float e = 0.35;
	float h = height(p);
	vec2 slope = vec2(height(p + vec2(e, 0.0)) - h, height(p + vec2(0.0, e)) - h) / e;
	NORMAL = normalize(NORMAL - normalize(tangent_view) * slope.x - normalize(down_view) * slope.y);

	float l = layer_pos(p);
	float f = fract(l);
	float row = floor(l);
	float soft = 0.05;
	float in_band = smoothstep(1.0 - band_size - soft, 1.0 - band_size + soft, f);
	vec3 c = mix(light.rgb, band.rgb, in_band);
	c *= 0.94 + 0.12 * fract(sin(row * 91.7) * 437.5);
	vec4 big = texture(noise, p / 200.0);
	c *= 1.0 + (big.r - 0.5) * 0.35;
	c *= 1.0 + (texture(noise, p / 48.0).b - 0.5) * grain_colour * 2.0;
	float id = 0.0;
	float d = stones > 0.0 ? dome(p, id) : 0.0;
	c = mix(c, stone.rgb * (0.75 + 0.45 * fract(id * 13.7)) * (0.85 + 0.3 * big.r), smoothstep(0.05, 0.30, d));
	c *= 1.0 - 0.5 * smoothstep(0.0, 0.05, d) * (1.0 - smoothstep(0.10, 0.45, d));
	c = mix(c, deep.rgb, cracks * 0.6 * smoothstep(0.86, 1.0, texture(noise, p / 90.0).g));
	// the step under a layer lies in shadow
	float under = (1.0 - smoothstep(0.0, 0.16, f)) * clamp(relief, 0.0, 1.0);
	c = mix(c, deep.rgb, under * 0.45);
	c = mix(c, deep.rgb * 0.9, shade_grass * exp(-COLOR.r * 128.0 / 7.0));
	c = mix(c, deep.rgb, shade_edge * (1.0 - smoothstep(0.0, 0.5, COLOR.g)));
	c *= mix(1.0, 0.35, COLOR.b);
	ALBEDO = c;
	ROUGHNESS = rough;
	SPECULAR = gloss;
	AO = 1.0 - 0.6 * exp(-COLOR.r * 128.0 / 9.0) - 0.25 * under;
	AO_LIGHT_AFFECT = 0.5;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);  // no reflections of the scene, see mirror.gdshaderinc
	STYLE(ALBEDO)
}
