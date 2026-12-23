shader_type spatial;
// The round striped hills of the background: soft layers like cake, with wavy bands. Model space: y = 0 at the top.
// Instance colour r = random.
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"
uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec4 colour : source_color = vec4(1.0, 0.85, 0.15, 1.0);
uniform vec4 colour_low : source_color = vec4(1.0, 0.72, 0.10, 1.0);
uniform vec4 band : source_color = vec4(1.0, 0.50, 0.12, 1.0);
uniform float period = 15.0;
uniform float first = 0.3;
uniform float thick = 4.0;
uniform float wave = 1.6;
uniform float wave_length = 5.6;
uniform float relief = 0.8;
uniform float radius = 24.0;
uniform float grain = 0.12;
uniform float rough = 0.75;
uniform float haze = 0.12;
uniform vec4 haze_colour : source_color = vec4(0.80, 0.93, 1.0, 1.0);
uniform float fill = 0.08;
uniform float shade = 0.35;     // darker towards the sides
uniform float foot = 60.0;      // haze gets thicker down to this depth
varying vec3 at;
varying mat3 to_view;

void vertex() {
	at = VERTEX * vec3(1.0, 1.0, 4.0);  // the mesh is flat in depth (HdBackground.SQUASH)
	to_view = mat3(MODELVIEW_MATRIX);
}

float band_pos(vec2 p) {
	float w = abs(sin(p.x / wave_length * 3.14159));
	w = 1.0 - w * w * w;
	float n = texture(noise, p / 260.0).r - 0.5;
	return p.y + w * wave * 1.5 * smoothstep(0.1, 0.75, length(at.xz) / radius) + n * 4.0;
}

float height(vec2 p) {
	float y = band_pos(p) / period + first;
	float f = fract(y);
	float t = thick / period;
	float on = smoothstep(1.0 - t - 0.04, 1.0 - t + 0.04, f);
	return on * relief * (1.0 - smoothstep(0.96, 1.0, f)) + (texture(noise, p / 60.0).b - 0.5) * grain * 2.0;
}

void fragment() {
	vec2 p = vec2(atan(at.x, at.z) * radius, -at.y);
	float e = 0.3;
	float h = height(p);
	vec2 g = vec2(height(p + vec2(e, 0.0)) - h, height(p + vec2(0.0, e)) - h) / e;
	vec3 right = normalize(vec3(at.z, 0.0, -at.x) + vec3(1e-4, 0.0, 0.0));
	NORMAL = normalize(NORMAL - to_view * (right * g.x + vec3(0.0, -1.0, 0.0) * g.y) / length(to_view[0]));
	float f = fract(band_pos(p) / period + first);
	float t = thick / period;
	float on = smoothstep(1.0 - t - 0.03, 1.0 - t + 0.03, f);
	vec3 c = mix(colour.rgb, colour_low.rgb, clamp(f / (1.0 - t), 0.0, 1.0));
	c *= 0.95 + 0.1 * texture(noise, p / 140.0).r;
	c = mix(c, band.rgb, on);
	c *= 1.0 - 0.18 * (1.0 - smoothstep(0.0, 0.18, f)) * step(period * 0.6, p.y);
	c *= 1.0 - shade * smoothstep(0.85, 0.15, normalize(at.xz + vec2(0.0, 0.001)).y) * smoothstep(0.0, 0.5, length(at.xz) / radius);
	float k = clamp(haze + (1.0 - haze) * 0.45 * smoothstep(foot * 0.3, foot, -at.y), 0.0, 1.0);
	ALBEDO = mix(c, haze_colour.rgb, k);
	ROUGHNESS = rough;
	SPECULAR = 0.25;
	EMISSION = ALBEDO * fill;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);  // no reflections of the scene, see mirror.gdshaderinc
	STYLE(ALBEDO)
}
