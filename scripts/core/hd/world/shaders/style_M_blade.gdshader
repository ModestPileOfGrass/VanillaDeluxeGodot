shader_type spatial;
// Anime grass and leaves: flat tones that follow the body, waves of wind with a bright front. Instance colour = tone (sRGB),
// a = random. UV.y = 0 root .. 1 tip.
render_mode cull_disabled;
#include "style_kit.gdshaderinc"
#include "style_M_cel.gdshaderinc"
uniform float wind = 1.6;        // pixels at the tip in a gust
uniform float flash = 0.35;      // brighter in the front of a gust
uniform float root = 0.72;
varying vec3 tone;
varying float gust;

void vertex() {
	tone = paint(COLOR.rgb);
	vec3 o = MODEL_MATRIX[3].xyz;
	float wave = sin(o.x * 0.030 - TIME * 2.3 + sin(o.x * 0.011) * 2.0);
	gust = smoothstep(0.35, 0.95, wave);
	vec3 world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float bend = 0.35 * sin(TIME * 2.6 + o.x * 0.19 + COLOR.a * 5.0) + 0.55 + wave * 0.75;
	world.x += bend * wind * UV.y * UV.y;
	world.y -= bend * wind * UV.y * UV.y * 0.22;
	VERTEX = (inverse(MODEL_MATRIX) * vec4(world, 1.0)).xyz;
	NORMAL = normalize(inverse(mat3(MODEL_MATRIX)) * vec3(-0.2, 0.7, 0.7));
}

void fragment() {
	vec3 c = tone * mix(root, 1.06, smoothstep(0.0, 0.7, UV.y));
	c = mix(c, c * vec3(1.35, 1.25, 1.0) + vec3(0.05, 0.05, 0.0), flash * gust * smoothstep(0.25, 0.45, UV.y));
	ALBEDO = mix(c, haze_colour.rgb, haze);
	ROUGHNESS = 1.0;
	SPECULAR = 0.0;
	NORMAL = normalize((VIEW_MATRIX * vec4(-0.2, 0.7, 0.7, 0.0)).xyz);
}
