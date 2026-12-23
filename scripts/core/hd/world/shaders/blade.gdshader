shader_type spatial;
// Single blades on the grass cover. UV.y = 0 root .. 1 tip. Instance colour: r = place on the cover (0 back, 1 lip),
// g and b random, a = 0 between two cushions.
render_mode cull_disabled, diffuse_lambert_wrap;
#include "style.gdshaderinc"

uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform vec4 top : source_color = vec4(0.72, 0.95, 0.25, 1.0);
uniform vec4 mid : source_color = vec4(0.20, 0.78, 0.12, 1.0);
uniform vec4 low : source_color = vec4(0.03, 0.42, 0.08, 1.0);
uniform float rough = 0.55;
uniform float gloss = 0.35;
uniform float wind = 0.5;        // pixels at the tip
uniform float round_light = 0.6; // 1: lit like the cover below, 0: like single blades
uniform float tip = 0.35;
uniform float root_dark = 0.45;

varying vec4 info;

void vertex() {
	info = COLOR;
	vec3 at = (MODEL_MATRIX * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
	float sway = sin(TIME * 1.7 + at.x * 0.05) * 0.6 + sin(TIME * 3.1 + at.x * 0.21 + info.g * 6.0) * 0.4;
	vec3 world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz + vec3(sway * wind * UV.y * UV.y, 0.0, 0.0);
	vec3 own = normalize(mat3(MODEL_MATRIX) * NORMAL);
	vec3 cover = normalize(vec3(0.0, mix(1.0, -0.12, smoothstep(0.25, 0.75, info.r)), 0.25 + info.r));
	vec3 nor = normalize(mix(own, cover, round_light));
	VERTEX = (inverse(MODEL_MATRIX) * vec4(world, 1.0)).xyz;
	NORMAL = normalize(inverse(mat3(MODEL_MATRIX)) * nor);
}

void fragment() {
	float d = clamp((info.r - 0.24) * 1.75, 0.0, 1.0);
	vec3 c = mix(top.rgb, mid.rgb, smoothstep(0.0, 0.55, d));
	c = mix(c, low.rgb, smoothstep(0.55, 1.15, d));
	vec3 root = mix(mid.rgb, low.rgb, smoothstep(0.1, 0.8, d));
	root = mix(c, root * 0.8, root_dark * (info.r < 0.3 ? 0.3 : 1.0));
	c = mix(root, mix(c, top.rgb, tip), smoothstep(0.05, 0.85, UV.y));
	c *= 0.88 + 0.24 * info.g;
	c *= 0.80 + 0.20 * info.a;
	c *= 1.0 - 0.16 * (1.0 - smoothstep(0.0, 0.16, abs(UV.x - 0.5)));
	ALBEDO = c;
	ROUGHNESS = rough;
	SPECULAR = gloss;
	if (!FRONT_FACING) NORMAL = -NORMAL;
	NORMAL = normalize(mix(NORMAL, normalize((VIEW_MATRIX * vec4(0.0, 0.3, 1.0, 0.0)).xyz), 0.2));
	BACKLIGHT = c * 0.35;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);  // no reflections of the scene, see mirror.gdshaderinc
	STYLE(ALBEDO)
}

#ifndef STYLED
// Like the engine's own light, but shadows are softer: hard ones make dark crumbs between the blades.
void light() {
	float r = 1.0 + ROUGHNESS;
	DIFFUSE_LIGHT += max(0.0, (dot(NORMAL, LIGHT) + ROUGHNESS) / (r * r)) * mix(0.62, 1.0, ATTENUATION) * LIGHT_COLOR / PI;
	DIFFUSE_LIGHT += BACKLIGHT * max(0.0, -dot(NORMAL, LIGHT)) * ATTENUATION * LIGHT_COLOR / PI;
}
#endif
