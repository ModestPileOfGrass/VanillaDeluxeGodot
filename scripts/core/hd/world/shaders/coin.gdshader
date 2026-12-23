shader_type spatial;
// Coins and the mark on question blocks, both in the rhythm of the original. clock = game time in seconds (HdWorld sets it),
// so they stand still when the game does.
//   turn 1  coins: half a turn in 32 frames, like the four pictures of the original with 8 frames each
//   turn 0  the mark: stands still, whole and centred, and a soft shine crosses it
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"
#include "mirror.gdshaderinc"
uniform vec4 tint : source_color = vec4(1.0);
uniform float rough = 0.25;
uniform float gloss = 0.7;
uniform float metal = 0.0;
uniform float half_turn = 0.53333;
uniform float glow = 0.12;
uniform float edge_dark = 0.0;    // darker outline, so that coins stand out
uniform float turn = 1.0;
#include "shine.gdshaderinc"

void vertex() {
	shine_at = VERTEX;
	if (turn > 0.5) {
		float a = clock / half_turn * 3.14159265;
		mat2 r = mat2(vec2(cos(a), -sin(a)), vec2(sin(a), cos(a)));
		VERTEX.xz = r * VERTEX.xz;
		NORMAL.xz = r * NORMAL.xz;
	}
}

void fragment() {
	vec3 c = pow(max(COLOR.rgb, vec3(0.0)), vec3(2.2)) * tint.rgb;
	float n = clamp(dot(NORMAL, VIEW), 0.0, 1.0);
	c = mix(c, c * vec3(0.55, 0.30, 0.12), edge_dark * smoothstep(0.62, 0.12, n));
	ALBEDO = c;
	METALLIC = metal;
	ROUGHNESS = rough;
	SPECULAR = gloss;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
	EMISSION = c * glow + mirror_light(NORMAL, VIEW, INV_VIEW_MATRIX, c) + c * shine_band();
	STYLE(ALBEDO)
}
