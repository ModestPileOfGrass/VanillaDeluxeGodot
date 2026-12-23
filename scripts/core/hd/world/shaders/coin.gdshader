shader_type spatial;
// Turning gold. All coins turn together, like in the original (one half turn in 32 frames of 1/60 s by default).
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform vec4 tint : source_color = vec4(1.0);
uniform float rough = 0.25;
uniform float gloss = 0.7;
uniform float metal = 0.55;
uniform float half_turn = 0.5333;  // seconds
uniform float glow = 0.12;
#include "mirror.gdshaderinc"
uniform float turn = 1.0;          // 1 coins, 0: the mark on a block (turns flat and rests)
uniform float rest = 0.55;         // part of the time the mark stands still

void vertex() {
	float a = TIME / half_turn * 3.14159265;
	if (turn > 0.5) {
		mat2 r = mat2(vec2(cos(a), -sin(a)), vec2(sin(a), cos(a)));
		VERTEX.xz = r * VERTEX.xz;
		NORMAL.xz = r * NORMAL.xz;
	} else {
		float t = clamp((fract(TIME / half_turn / 2.0) - rest) / (1.0 - rest), 0.0, 1.0);
		float c = cos(smoothstep(0.0, 1.0, t) * 6.2831853);
		VERTEX.x *= max(abs(c), 0.06);
	}
}

void fragment() {
	vec3 c = pow(COLOR.rgb, vec3(2.2)) * tint.rgb;
	ALBEDO = c;
	METALLIC = metal;
	ROUGHNESS = rough;
	SPECULAR = gloss;
	EMISSION = c * glow + c * pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.0) * 0.35 + mirror_light(NORMAL, VIEW, INV_VIEW_MATRIX, c);
	STYLE(ALBEDO)
}
