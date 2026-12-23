shader_type spatial;
// Miniature: hills covered with coloured scatter material. kind 0: round hill with sewn bands, 1: meadow with a sand path,
// 2: mat below the fibres (UV as in StyleGround.cover).
render_mode diffuse_lambert_wrap, specular_disabled;
#include "style_kit.gdshaderinc"
uniform int kind = 0;
uniform vec4 colour : source_color = vec4(0.5, 0.7, 0.3, 1.0);
uniform vec4 second : source_color = vec4(0.8, 0.5, 0.3, 1.0);
uniform float period = 15.0;
uniform float thick = 5.0;
uniform float radius = 24.0;
uniform float crumbs = 1.3;       // per pixel
uniform float pile = 1.0;         // how rough it looks
uniform vec4 haze_colour : source_color = vec4(0.75, 0.85, 0.95, 1.0);
uniform float haze = 0.0;
uniform vec3 points[10];
uniform int point_count = 0;
varying vec3 at;

void vertex() { at = VERTEX; }

void fragment() {
	vec2 p = kind == 0 ? vec2(atan(at.x, at.z) * radius, -at.y) : (kind == 1 ? at.xy : UV * vec2(1.0, 40.0));
	vec2 q = p * crumbs + texture(noise, p / 40.0).rb * 4.0;
	vec2 cell = floor(q);
	vec2 a = rnd2(cell);
	vec2 b = rnd2(floor(q * 0.47 + 9.0));
	vec3 c = colour.rgb;
	float way = 0.0;
	if (kind == 0) {
		float w = abs(sin(p.x / 5.6 * 3.14159));
		float y = p.y + (1.0 - w * w * w) * 2.6 * smoothstep(0.1, 0.75, length(at.xz) / radius) + (a.x - 0.5) * 1.0;
		float f = fract(y / period + 0.3);
		float on = step(1.0 - thick / period, f);
		c = mix(c, second.rgb, on);
	} else if (kind == 1) {
		float d = 99.0;
		for (int i = 0; i < point_count - 1; i++) {
			vec2 s = points[i].xy, e = points[i + 1].xy;
			float t = clamp(dot(p - s, e - s) / dot(e - s, e - s), 0.0, 1.0);
			vec2 l = p - mix(s, e, t);
			l.y *= 1.5;
			d = min(d, length(l) - mix(points[i].z, points[i + 1].z, t));
		}
		way = step(d + (a.x - 0.5) * 1.2, 0.0);
		c = mix(c, second.rgb, way);
	}
	c *= 0.72 + 0.50 * a.x + 0.18 * b.y;
	c *= 0.80 + 0.4 * texture(noise, p / 70.0).r;
	vec3 lean = vec3(a - 0.5, 0.0) * 0.9 * pile * (1.0 - 0.6 * way);
	NORMAL = normalize(NORMAL + lean);
	ALBEDO = mix(c, haze_colour.rgb, haze);
	ROUGHNESS = 1.0;
}
