shader_type spatial;
// Clay earth: rolls of clay in warm tones laid on top of each other and pressed flat, some with a pebble pushed in.
// UV = level position, COLOR as in StyleGround.
#include "style_kit.gdshaderinc"
#include "style_I_clay.gdshaderinc"
uniform vec4 tone_a : source_color = vec4(0.93, 0.62, 0.22, 1.0);
uniform vec4 tone_b : source_color = vec4(0.88, 0.42, 0.16, 1.0);
uniform vec4 tone_c : source_color = vec4(0.70, 0.28, 0.12, 1.0);
uniform vec4 pebble : source_color = vec4(0.95, 0.82, 0.60, 1.0);
uniform float roll = 8.0;        // thickness of a roll
varying vec3 along_view;
varying vec3 down_view;

void vertex() {
	vec3 along = abs(NORMAL.x) > 0.95 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
	along_view = normalize((MODELVIEW_MATRIX * vec4(along, 0.0)).xyz);
	down_view = normalize((MODELVIEW_MATRIX * vec4(0.0, -1.0, 0.0, 0.0)).xyz);
}

// height of the rolls, id = which roll, s = pebble 0..1
float rolls(vec2 p, out float id, out float s) {
	p.y += (texture(noise, p / vec2(520.0, 700.0)).r - 0.5) * 16.0 + sin(p.x * 0.055) * 1.2;
	float row = floor(p.y / roll);
	float y = fract(p.y / roll) - 0.5;
	float long_ = 34.0 + 26.0 * rnd1(row + 2.0);
	float x = p.x + rnd1(row + 11.0) * 90.0;
	float col = floor(x / long_);
	id = rnd(vec2(col, row));
	float end = (0.5 - abs(fract(x / long_) - 0.5)) * long_ / roll;   // distance to the end of the roll, in rolls
	vec2 q = vec2(max(0.5 - end, 0.0), y);
	float h = sqrt(max(0.0, 1.0 - dot(q, q) * 4.0)) * 2.6;
	vec2 b = rnd2(vec2(col, row) + 21.0);
	vec2 d = vec2((fract(x / long_) - 0.25 - 0.5 * b.x) * long_, y * roll) / vec2(2.9, 2.3);
	s = b.y > 0.62 ? sqrt(max(0.0, 1.0 - dot(d, d))) : 0.0;
	return h + s * 1.3;
}

float height(vec2 p, float frame, out float id, out float s) { return rolls(p, id, s) + clay(p, frame); }

void fragment() {
	float frame = floor(TIME * 7.0) * alive;
	vec2 p = UV;
	float e = 0.28, id, s, x, y;
	float h = height(p, frame, id, s);
	vec2 g = vec2(height(p + vec2(e, 0.0), frame, x, y) - h, height(p + vec2(0.0, e), frame, x, y) - h) / e;
	g /= max(1.0, length(g) / 2.0);
	NORMAL = normalize(NORMAL - (along_view * g.x + down_view * g.y) * 0.62);
	vec3 c = id < 0.42 ? tone_a.rgb : (id < 0.78 ? tone_b.rgb : tone_c.rgb);
	c *= 0.92 + 0.2 * fract(id * 17.0);
	float m = texture(noise, p * vec2(0.4, 1.8) / 230.0 + id * 3.0).r;
	c = mix(c, tone_a.rgb, smoothstep(0.55, 0.62, m) * 0.6 * marble);
	c = mix(c, pebble.rgb * (0.85 + 0.3 * fract(id * 31.0)), smoothstep(0.02, 0.2, s));
	float base = rolls(p, x, y) - s * 1.3;
	float low = smoothstep(1.5, 0.0, base);
	float under = COLOR.r * 128.0;
	c *= mix(vec3(1.0), vec3(0.42, 0.26, 0.24), max(low * 0.75, 0.75 * exp(-max(under - 7.0, 0.0) / 4.5)));
	c *= mix(1.0, 0.45, COLOR.b);
	ALBEDO = c;
	ROUGHNESS = rough;
	SPECULAR = 0.0;
	AO = 1.0 - 0.6 * low;
	AO_LIGHT_AFFECT = 0.4;
}
