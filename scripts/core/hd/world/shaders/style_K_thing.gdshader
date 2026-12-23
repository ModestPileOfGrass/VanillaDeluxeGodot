shader_type spatial;
// Storybook: painted things. kind 0: vertex or instance colour, 1: striped round hill, 2: meadow with a path.
render_mode specular_disabled;
#include "style_kit.gdshaderinc"
#include "style_K_wash.gdshaderinc"
uniform int kind = 0;
uniform vec4 colour : source_color = vec4(0.5, 0.7, 0.3, 1.0);
uniform vec4 second : source_color = vec4(0.8, 0.5, 0.3, 1.0);
uniform float period = 15.0;
uniform float thick = 5.0;
uniform float radius = 24.0;
uniform float light_side = 0.0;  // shine of polished things: a strip left without paint
uniform vec2 joints = vec2(0.0);
uniform vec3 points[10];
uniform int point_count = 0;
varying vec3 at;
varying vec3 place;
varying vec3 face;

varying vec3 spot;

void vertex() {
	at = VERTEX;
	face = NORMAL;
	place = own_place(VERTEX, MODEL_MATRIX);
	spot = VERTEX;
	spin_thing(VERTEX, NORMAL);
}

void fragment() {
	vec3 a = abs(normalize(face));
	vec2 p = a.z > 0.5 ? place.xy : (a.x > a.y ? place.zy : place.xz);
	vec3 c = paint(COLOR.rgb);
	float turned = smoothstep(0.75, 0.15, dot(NORMAL, VIEW));
	if (kind == 1) {
		p = vec2(atan(at.x, at.z) * radius, -at.y) + vec2(radius * 7.0, 0.0);
		vec2 q = p + (vec2(texture(noise, p / 90.0).r, texture(noise, p / 90.0 + 0.4).r) - 0.5) * 5.0;
		float w = abs(sin(q.x / 6.6 * 3.14159));
		float f = fract((q.y + (1.0 - w * w) * 2.8 * smoothstep(0.1, 0.75, length(at.xz) / radius)) / period + 0.3);
		float t = thick / period;
		float on = smoothstep(1.0 - t - 0.03, 1.0 - t + 0.03, f) * smoothstep(1.0, 0.95, f);
		float rim = on * (1.0 - smoothstep(0.0, 0.10, min(f - (1.0 - t), 1.0 - f)));
		c = mix(colour.rgb, second.rgb, on) * (1.0 - 0.20 * rim);
	} else if (kind == 2) {
		p = at.xy;
		float d = 99.0;
		for (int i = 0; i < point_count - 1; i++) {
			vec2 s = points[i].xy, e = points[i + 1].xy;
			float t = clamp(dot(p - s, e - s) / dot(e - s, e - s), 0.0, 1.0);
			vec2 l = p - mix(s, e, t);
			l.y *= 1.5;
			d = min(d, length(l) - mix(points[i].z, points[i + 1].z, t));
		}
		d += (texture(noise, p / 60.0).r - 0.5) * 3.0;
		c = mix(second.rgb, colour.rgb, smoothstep(-0.3, 0.3, d)) * (1.0 - 0.22 * smoothstep(0.9, 0.2, abs(d)));
	}
	if (joints.x > 0.0) {
		vec2 id;
		float d = wall_joint(UV, joints, id);
		c *= 1.0 + (rnd(id) - 0.5) * 0.4 * COLOR.a;
		c = mix(c, c * 0.35, smoothstep(0.7, 0.3, d) * COLOR.a);
	}
	float border;
	c = wash(c, p, turned, border);
	wet = border;
	if (light_side > 0.0) {
		float x = dot(NORMAL, (VIEW_MATRIX * vec4(1.0, 0.0, 0.0, 0.0)).xyz) + border * 0.10;
		c = mix(c, paper.rgb, light_side * smoothstep(0.10, 0.04, abs(x + 0.55)) * step(a.y, 0.6));
	}
	ALBEDO = c;
	EMISSION += glint(spot);
}
