shader_type spatial;
// Clay parts: vertex or instance colour (sRGB). kind 0: plain, 1: striped round hill, 2: meadow with a path pressed into it.
#include "style_kit.gdshaderinc"
#include "style_I_clay.gdshaderinc"
uniform int kind = 0;
uniform vec4 colour : source_color = vec4(0.5, 0.7, 0.3, 1.0);
uniform vec4 second : source_color = vec4(0.8, 0.5, 0.3, 1.0);
uniform float period = 15.0;
uniform float thick = 5.0;
uniform float radius = 24.0;
uniform float lumps = 0.35;      // uneven shape, pixels
uniform float coils = 0.0;       // built from rolls of this height
uniform float haze = 0.0;
uniform vec4 haze_colour : source_color = vec4(0.6, 0.8, 0.95, 1.0);
uniform vec3 points[10];
uniform int point_count = 0;
varying vec3 at;
varying vec3 place;
varying vec3 face;
varying vec3 tone;
varying mat3 to_view;

varying vec3 spot;

void vertex() {
	tone = COLOR.rgb;
	at = VERTEX;
	face = NORMAL;
	float frame = floor(TIME * 7.0) * alive;
	place = own_place(VERTEX, MODEL_MATRIX);
	vec3 q = place * 0.22;
	float wave = sin(q.x * 1.7 + q.y * 1.1) + sin(q.y * 2.3 - q.z * 1.3 + 2.0) + sin(q.z * 1.9 + q.x * 0.7 + 4.0 + rnd1(frame) * 0.25);
	vec3 size = vec3(length(MODEL_MATRIX[0].xyz), length(MODEL_MATRIX[1].xyz), length(MODEL_MATRIX[2].xyz));
	VERTEX += NORMAL * wave * lumps / size;
	spot = VERTEX;
	spin_thing(VERTEX, NORMAL);
	mat3 turned = mat3(MODELVIEW_MATRIX[0].xyz / size.x, MODELVIEW_MATRIX[1].xyz / size.y, MODELVIEW_MATRIX[2].xyz / size.z);
	to_view = turned;
}

float stripe(vec2 p, out float f) {
	float w = abs(sin(p.x / 7.2 * 3.14159));
	float y = p.y + (1.0 - w * w) * 3.0 * smoothstep(0.1, 0.75, length(at.xz) / radius) + (texture(noise, p / 260.0).r - 0.5) * 4.0;
	f = fract(y / period + 0.32);
	float t = thick / period;
	float q = abs(f - (1.0 - t * 0.5)) / (t * 0.5);
	return sqrt(max(0.0, 1.0 - q * q));       // a roll laid on the hill
}

float way(vec2 p) {
	float d = 99.0;
	for (int i = 0; i < point_count - 1; i++) {
		vec2 s = points[i].xy, e = points[i + 1].xy;
		float t = clamp(dot(p - s, e - s) / dot(e - s, e - s), 0.0, 1.0);
		vec2 l = p - mix(s, e, t);
		l.y *= 1.5;
		d = min(d, length(l) - mix(points[i].z, points[i + 1].z, t));
	}
	return d;
}

float height(vec2 p, float frame) {
	float h = clay(p, frame);
	float f;
	if (kind == 1) h += stripe(p, f) * 1.5;
	if (kind == 2) h += 0.9 * smoothstep(-0.6, 0.8, way(p));
	if (coils > 0.0) { float q = fract(p.y / coils + texture(noise, p / 400.0).r) * 2.0 - 1.0; h += sqrt(1.0 - q * q) * 0.9; }
	return h;
}

void fragment() {
	float frame = floor(TIME * 7.0) * alive;
	vec3 n = normalize(face);
	vec2 p = kind == 1 ? vec2(atan(at.x, at.z) * radius, -at.y) : (kind == 2 ? at.xy : (coils > 0.0 ? vec2(atan(at.x, at.z) * 15.0, place.y) : flat_place(place, n)));
	float e = 0.28;
	float h = height(p, frame);
	vec2 g = vec2(height(p + vec2(e, 0.0), frame) - h, height(p + vec2(0.0, e), frame) - h) / e;
	g /= max(1.0, length(g) / (kind == 0 && coils == 0.0 ? 0.55 : 2.0));  // no black holes where a print has a steep border
	vec3 a = abs(n);
	vec3 right, up;
	if (kind == 1 || coils > 0.0) { right = normalize(vec3(at.z, 0.0, -at.x) + vec3(1e-4, 0.0, 0.0)); up = vec3(0.0, kind == 1 ? -1.0 : 1.0, 0.0); }
	else if (kind == 2) { right = vec3(1.0, 0.0, 0.0); up = vec3(0.0, 1.0, 0.0); }
	else if (a.z > a.x && a.z > a.y) { right = vec3(1.0, 0.0, 0.0); up = vec3(0.0, 1.0, 0.0); }
	else if (a.x > a.y) { right = vec3(0.0, 0.0, 1.0); up = vec3(0.0, 1.0, 0.0); }
	else { right = vec3(1.0, 0.0, 0.0); up = vec3(0.0, 0.0, 1.0); }
	NORMAL = normalize(NORMAL - to_view * (right * g.x + up * g.y) * 0.75);

	vec3 c = paint(tone);
	float f;
	if (kind == 1) c = mix(colour.rgb, second.rgb, smoothstep(0.02, 0.12, stripe(p, f)));
	if (kind == 2) c = mix(second.rgb, colour.rgb, smoothstep(-0.2, 0.2, way(p)));
	float m = texture(noise, p * vec2(0.6, 1.6) / 210.0 + texture(noise, p / 300.0).r * 0.35).r;
	c *= 1.0 + (smoothstep(0.35, 0.65, m) - 0.5) * 0.30 * marble;
	c = mix(c, c * vec3(1.10, 0.98, 0.86), smoothstep(0.5, 0.7, m) * marble);
	c *= 1.0 + clamp(h, -1.0, 0.4) * 0.10;
	ALBEDO = mix(c, haze_colour.rgb, haze);
	ROUGHNESS = rough + (texture(noise, p / 80.0).r - 0.5) * 0.25;
	SPECULAR = 0.0;
	EMISSION += glint(spot);
}
