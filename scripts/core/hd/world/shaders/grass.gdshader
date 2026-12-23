shader_type spatial;
// The grass cover. UV = (level x, 0 back .. 1 tip of the lip). COLOR.r = 0 between two cushions, 1 in the middle of one,
// COLOR.g = depth below the edge / 12, COLOR.b = random per cushion.
render_mode diffuse_lambert_wrap, specular_schlick_ggx;
#include "style.gdshaderinc"

uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec4 top : source_color = vec4(0.72, 0.95, 0.25, 1.0);
uniform vec4 mid : source_color = vec4(0.20, 0.78, 0.12, 1.0);
uniform vec4 low : source_color = vec4(0.03, 0.42, 0.08, 1.0);
uniform float edge = 0.35;       // where the light top ends, 0..1 of the depth
uniform float rough = 0.6;
uniform float gloss = 0.4;
uniform float groove = 0.5;      // dark lines between the cushions
uniform float strands = 0.5;     // fine lines like combed grass
uniform float vary = 0.15;
uniform float shine = 0.25;      // light through the edge

void fragment() {
	float d = COLOR.g;
	vec4 n = texture(noise, vec2(UV.x / 170.0, UV.y * 0.3));
	float lines = texture(noise, vec2(UV.x / 28.0, UV.y * 0.12)).b - 0.5;
	float k = d + (n.r - 0.5) * 0.25 + lines * 0.22 * strands;
	vec3 c = mix(top.rgb, mid.rgb, smoothstep(edge - 0.22, edge + 0.22, k));
	c = mix(c, low.rgb, smoothstep(edge + 0.18, 1.02, k));
	c *= 1.0 + (COLOR.b - 0.5) * vary + lines * 0.35 * strands;
	c = mix(c, low.rgb * 0.8, groove * pow(clamp(1.0 - COLOR.r, 0.0, 1.0), 2.0) * smoothstep(0.1, 0.5, d));
	float rim = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.0);
	ALBEDO = c;
	NORMAL = normalize(NORMAL + (INV_VIEW_MATRIX * vec4(0.0)).xyz + vec3(lines * 0.5 * strands, 0.0, 0.0));
	ROUGHNESS = rough;
	SPECULAR = gloss;
	EMISSION = top.rgb * rim * shine * (1.0 - d);
	AO = mix(1.0, 0.55, (1.0 - COLOR.r) * smoothstep(0.1, 0.6, d));
	AO_LIGHT_AFFECT = 0.4;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);  // no reflections of the scene, see mirror.gdshaderinc
	STYLE(ALBEDO)
}
