shader_type spatial;
// Coins and the mark on question blocks, both in the rhythm of the original. clock = game time in seconds (HdWorld sets it),
// so they stand still when the game does.
//   turn 1  coins: half a turn in 32 frames, like the four pictures of the original with 8 frames each
//   turn 0  the mark: runs around the block to the right and comes back from the left, once in 36 frames, with a rest in front.
//           UV.x of the mesh = place of the copy on the drum (-1, 0, 1).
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
uniform float clock = 0.0;
uniform float period = 0.6;       // seconds between two rests of the mark
uniform float rest = 0.62;        // part of that time the mark stands in front
const float DRUM = 8.5;           // radius the mark runs on
const float STEP = 1.75;          // angle between two marks
varying float side;

void vertex() {
	side = 0.0;
	if (turn > 0.5) {
		float a = clock / half_turn * 3.14159265;
		mat2 r = mat2(vec2(cos(a), -sin(a)), vec2(sin(a), cos(a)));
		VERTEX.xz = r * VERTEX.xz;
		NORMAL.xz = r * NORMAL.xz;
	} else {
		float t = clamp((fract(clock / period) - rest) / (1.0 - rest), 0.0, 1.0);
		float a = (UV.x + smoothstep(0.0, 1.0, t)) * STEP + VERTEX.x / DRUM;
		if (abs(a) > 1.5) a = sign(a) * 1.5;
		VERTEX.x = sin(a) * DRUM;
		side = VERTEX.x;
	}
}

void fragment() {
	if (turn < 0.5 && abs(side) > 5.7) discard;
	vec3 c = pow(COLOR.rgb, vec3(2.2)) * tint.rgb;
	float n = clamp(dot(NORMAL, VIEW), 0.0, 1.0);
	c = mix(c, c * vec3(0.55, 0.30, 0.12), edge_dark * smoothstep(0.62, 0.12, n));
	ALBEDO = c;
	METALLIC = metal;
	ROUGHNESS = rough;
	SPECULAR = gloss;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
	EMISSION = c * glow + mirror_light(NORMAL, VIEW, INV_VIEW_MATRIX, c);
	STYLE(ALBEDO)
}
