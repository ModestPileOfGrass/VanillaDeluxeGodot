shader_type spatial;
// Storybook: one stroke of the brush (grass, leaves). Instance colour (sRGB), a = random. UV.y = 0 root .. 1 tip.
render_mode cull_disabled, specular_disabled, diffuse_lambert_wrap;
#include "style_kit.gdshaderinc"
uniform float wind = 0.6;
uniform float own_light = 0.25;  // 1: every stroke has its own light, 0: only paint
uniform float haze = 0.0;
uniform vec4 paper : source_color = vec4(0.98, 0.95, 0.87, 1.0);
varying vec3 tone;
varying float chance;

void vertex() {
	tone = paint(COLOR.rgb);
	chance = COLOR.a;
	vec3 o = MODEL_MATRIX[3].xyz;
	vec3 world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	world.x += (sin(TIME * 1.5 + o.x * 0.045) + 0.5 * sin(TIME * 2.9 + o.x * 0.2 + chance * 6.0)) * wind * UV.y * UV.y;
	VERTEX = (inverse(MODEL_MATRIX) * vec4(world, 1.0)).xyz;
	NORMAL = normalize(inverse(mat3(MODEL_MATRIX)) * normalize(mix(vec3(-0.25, 0.60, 0.75), normalize(mat3(MODEL_MATRIX) * NORMAL), own_light)));
}

void fragment() {
	float hair = texture(noise, vec2(UV.x * 0.16 + chance, UV.y * 0.03 + chance * 0.7)).b;   // bristles
	float edge = smoothstep(0.30, 0.5, abs(UV.x - 0.5));
	float thick = 1.0 + (0.5 - hair) * 1.1 + edge * 0.40 + (0.5 - UV.y) * 0.5;
	vec3 c = pow(max(tone, vec3(0.004)), vec3(max(thick, 0.4)));
	c = mix(c, paper.rgb, smoothstep(0.64, 0.80, hair) * 0.35 * UV.y);
	ALBEDO = mix(c, paper.rgb, haze);
	EMISSION = ALBEDO * 0.42;
	ROUGHNESS = 1.0;
	if (!FRONT_FACING) NORMAL = -NORMAL;
}
