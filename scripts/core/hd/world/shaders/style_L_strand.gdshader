shader_type spatial;
// A thick strand of yarn: fringes, ropes and pompoms. Instance colour (sRGB), a = random. UV.x around, UV.y 0 root .. 1 end.
render_mode specular_disabled, cull_disabled;
#include "style_kit.gdshaderinc"
#include "style_L_yarn.gdshaderinc"
uniform float turns = 3.0;       // twist along the strand
uniform float sway = 0.35;
uniform float ends = 0.55;       // darker at the root
uniform float haze = 0.0;
uniform vec4 haze_colour : source_color = vec4(0.70, 0.86, 0.98, 1.0);
varying vec3 tone;
varying float chance;

void vertex() {
	tone = paint(COLOR.rgb);
	chance = COLOR.a;
	vec3 o = MODEL_MATRIX[3].xyz;
	vec3 world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	world.x += sin(TIME * 1.6 + o.x * 0.06 + chance * 2.0) * sway * UV.y;
	VERTEX = (inverse(MODEL_MATRIX) * vec4(world, 1.0)).xyz;
}

void fragment() {
	float t = fract(UV.x * 2.0 + UV.y * turns + chance);
	float ply = sqrt(max(0.0, 1.0 - pow(t * 2.0 - 1.0, 2.0)));
	float hair = texture(noise, vec2(UV.x * 0.6 + UV.y * 0.5, UV.y * 0.25 - UV.x * 0.12) + chance).b;
	vec3 c = tone * mix(0.50, 1.08, ply) * (0.80 + 0.45 * hair) * mix(ends, 1.0, smoothstep(0.0, 0.5, UV.y));
	NORMAL = normalize((FRONT_FACING ? NORMAL : -NORMAL) + vec3((t - 0.5) * 0.7, 0.0, 0.0));
	ALBEDO = mix(c, haze_colour.rgb, haze);
	ROUGHNESS = 1.0;
}
