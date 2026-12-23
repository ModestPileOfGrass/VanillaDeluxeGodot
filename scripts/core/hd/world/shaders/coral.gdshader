shader_type spatial;
// Corals, sponges, sea bed: vertex colour with pores, ribs and growth, light patterns of the water on top.
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"
uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform float pores = 0.5;
uniform float bumps = 0.7;
uniform float scale = 1.0;
uniform vec4 moss : source_color = vec4(0.30, 0.55, 0.30, 1.0);  // grows on upper sides
uniform float moss_amount = 0.0;
uniform float ripples = 0.0;      // sand waves
uniform float haze = 0.3;
uniform vec4 haze_colour : source_color = vec4(0.10, 0.45, 0.55, 1.0);
uniform float haze_low = 0.0;     // more haze further down (background pixels)
uniform float rough = 0.8;
uniform float caustic = 0.35;
uniform vec4 caustic_colour : source_color = vec4(1.0, 0.92, 0.62, 1.0);
varying vec3 at;
varying vec3 face;
varying mat3 to_view;

void vertex() {
	at = VERTEX;
	face = NORMAL;
	to_view = mat3(MODELVIEW_MATRIX);
	to_view = mat3(normalize(to_view[0]), normalize(to_view[1]), normalize(to_view[2]));
}

vec4 look(vec2 p) { return texture(noise, p / 74.0 * scale); }

float height(vec2 p) {
	vec4 t = look(p);
	float h = (t.r - 0.5) * 5.0 * bumps + (t.b - 0.5) * 1.0 * bumps;
	h -= pores * 1.3 * smoothstep(0.42, 0.10, texture(noise, p / 31.0 * scale).g);
	h += ripples * sin(p.y * 1.5 + (texture(noise, p / 190.0).r - 0.5) * 26.0);
	return h;
}

void fragment() {
	vec2 p = vec2(at.x + at.z * 1.7, at.y);
	float e = 0.35;
	float h = height(p);
	vec2 g = clamp(vec2(height(p + vec2(e, 0.0)) - h, height(p + vec2(0.0, e)) - h) / e, vec2(-2.0), vec2(2.0));
	NORMAL = normalize(NORMAL - to_view * vec3(g, 0.0));
	vec4 t = look(p);
	vec3 c = pow(max(COLOR.rgb, vec3(0.0)), vec3(2.2));
	c *= 1.0 + (t.r - 0.5) * 0.7 + (t.b - 0.5) * 0.35;
	c *= 1.0 - 0.45 * pores * smoothstep(0.40, 0.08, texture(noise, p / 31.0 * scale).g);
	c = mix(c, moss.rgb * (0.7 + t.r * 0.7), moss_amount * smoothstep(0.15, 0.7, face.y + (t.r - 0.5) * 1.1));
	float a = texture(noise, p / 84.0 + vec2(TIME * 0.020, TIME * 0.012)).r + texture(noise, p / 61.0 - vec2(TIME * 0.016, 0.4)).r - 1.0;
	float net = 1.0 - smoothstep(0.0, 0.10, abs(a));
	c += caustic_colour.rgb * (0.25 + c) * net * caustic * smoothstep(-0.35, 0.7, face.y);
	ALBEDO = mix(c, haze_colour.rgb, clamp(haze + haze_low * smoothstep(20.0, -60.0, at.y), 0.0, 1.0));
	ROUGHNESS = rough;
	SPECULAR = 0.25 * (1.0 - haze);
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
	STYLE(ALBEDO)
}
