shader_type spatial;
// Drawn outline: the thing once more, a little bigger, inside out. Used as next pass of a material ("ink" in a style file).
render_mode unshaded, cull_front, shadows_disabled, fog_disabled;
#include "style_kit.gdshaderinc"
uniform vec4 ink : source_color = vec4(0.20, 0.13, 0.12, 1.0);
uniform float own = 0.35;        // part of the thing's own dark colour
uniform float width = 0.55;      // pixels of the level
uniform float hand = 0.5;        // uneven like a pencil line
varying vec3 tone;

void vertex() {
	tone = COLOR.rgb;
	vec3 size = vec3(length(MODEL_MATRIX[0].xyz), length(MODEL_MATRIX[1].xyz), length(MODEL_MATRIX[2].xyz));
	vec3 p = own_place(VERTEX, MODEL_MATRIX);
	float n = sin(p.x * 0.9 + p.y * 0.6) + sin(p.y * 1.3 - p.x * 0.45 + 2.0) + sin(p.z * 0.8 + p.y * 0.4);
	VERTEX += NORMAL / size * width * (1.0 + n * 0.30 * hand);
	spin_thing(VERTEX, NORMAL);
}

void fragment() {
	ALBEDO = mix(ink.rgb, paint(tone) * 0.28, own);
}
