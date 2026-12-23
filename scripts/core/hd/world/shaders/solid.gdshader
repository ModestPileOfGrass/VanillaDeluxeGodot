shader_type spatial;
// Blocks, pipes, wood, stone, metal: vertex colour with a little life in it. COLOR.rgb is the colour (sRGB).
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"

uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec4 tint : source_color = vec4(1.0);
uniform float rough = 0.4;
uniform float gloss = 0.5;
uniform float metal = 0.0;
uniform float coat = 0.0;        // clear lacquer
uniform float coat_rough = 0.1;
uniform float grain = 0.0;       // bumps
uniform float grain_scale = 1.0;
uniform float blotch = 0.08;     // uneven colour
uniform float wood = 0.0;        // stretches the grain along y
uniform float rim = 0.15;
uniform float edge_dark = 0.0;   // darker where the surface turns away
#include "mirror.gdshaderinc"
#include "shine.gdshaderinc"
uniform float haze = 0.0;        // 0..1 fades to the haze colour (far things)
uniform vec4 haze_colour : source_color = vec4(0.7, 0.88, 1.0, 1.0);
uniform float fill = 0.0;        // own light, keeps far things bright

varying vec3 place;
varying vec3 face;
varying mat3 to_view;

void vertex() {
	shine_at = VERTEX;
	vec3 o = (MODEL_MATRIX * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
	vec3 size = vec3(length(MODEL_MATRIX[0].xyz), length(MODEL_MATRIX[1].xyz), length(MODEL_MATRIX[2].xyz));
	place = VERTEX * size + fract(o * 0.0137) * 91.0;
	face = NORMAL;
	to_view = mat3(MODELVIEW_MATRIX);
	to_view = mat3(normalize(to_view[0]), normalize(to_view[1]), normalize(to_view[2]));
}

vec4 look(vec3 p, vec3 n) {
	p.y *= mix(1.0, 0.18, wood);
	vec3 w = pow(abs(n), vec3(4.0));
	w /= w.x + w.y + w.z;
	return texture(noise, p.zy / 80.0 * grain_scale) * w.x + texture(noise, p.xz / 80.0 * grain_scale) * w.y + texture(noise, p.xy / 80.0 * grain_scale) * w.z;
}

void fragment() {
	vec3 c = pow(max(COLOR.rgb, vec3(0.0)), vec3(2.2)) * tint.rgb;
	vec4 a = look(place, face);
	if (grain > 0.0) {
		float e = 0.3;
		float h = a.b;
		vec3 g = vec3(look(place + vec3(e, 0.0, 0.0), face).b, look(place + vec3(0.0, e, 0.0), face).b, look(place + vec3(0.0, 0.0, e), face).b) - h;
		g -= face * dot(g, face);
		NORMAL = normalize(NORMAL - to_view * g * grain / e);
	}
	c *= 1.0 + (a.r - 0.5) * blotch * 2.0 + (a.b - 0.5) * min(grain, 1.0) * 0.5;
	c *= 1.0 - edge_dark * smoothstep(0.75, 0.1, dot(NORMAL, VIEW));
	float edge = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.0);
	ALBEDO = mix(c, haze_colour.rgb, haze);
	METALLIC = metal;
	ROUGHNESS = clamp(rough + (a.r - 0.5) * 0.15, 0.03, 1.0);
	SPECULAR = gloss * (1.0 - haze);
	CLEARCOAT = coat;
	CLEARCOAT_ROUGHNESS = coat_rough;
	EMISSION = c * edge * rim * (1.0 - haze) + ALBEDO * fill;
	if (shine > 0.0) EMISSION += c * shine_band();
	if (mirror > 0.0) EMISSION += mirror_light(NORMAL, VIEW, INV_VIEW_MATRIX, c);
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);  // no reflections of the scene, see mirror.gdshaderinc
	STYLE(ALBEDO)
}
