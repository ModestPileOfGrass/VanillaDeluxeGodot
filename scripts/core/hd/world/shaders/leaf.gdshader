shader_type spatial;
// Leaves of bushes and trees. UV.y = 0 stem .. 1 tip, UV.x across. Instance colour: rgb = direction of the round body
// (0..1), a = random.
render_mode cull_disabled, diffuse_lambert_wrap;
#include "style.gdshaderinc"
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform vec4 light : source_color = vec4(0.60, 0.92, 0.22, 1.0);
uniform vec4 mid : source_color = vec4(0.16, 0.66, 0.12, 1.0);
uniform vec4 dark : source_color = vec4(0.03, 0.30, 0.10, 1.0);
uniform float rough = 0.5;
uniform float gloss = 0.4;
uniform float wind = 0.35;
uniform float body_light = 0.7;   // 1: lit as one round body
uniform float haze = 0.0;
uniform vec4 haze_colour : source_color = vec4(0.7, 0.88, 1.0, 1.0);
uniform float fill = 0.0;

varying vec3 body;
varying float chance;

void vertex() {
	body = COLOR.rgb * 2.0 - 1.0;
	chance = COLOR.a;
	vec3 at = (MODEL_MATRIX * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
	vec3 world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	world.x += (sin(TIME * 1.4 + at.x * 0.04) + sin(TIME * 2.7 + at.x * 0.3 + at.y * 0.4) * 0.6) * wind * (0.3 + UV.y);
	vec3 own = normalize(mat3(MODEL_MATRIX) * NORMAL);
	vec3 nor = normalize(mix(own, normalize(body), body_light));
	VERTEX = (inverse(MODEL_MATRIX) * vec4(world, 1.0)).xyz;
	NORMAL = normalize(inverse(mat3(MODEL_MATRIX)) * nor);
}

void fragment() {
	float up = body.y * 0.5 + 0.5;
	float k = clamp(up * 0.8 + (chance - 0.5) * 0.45 + UV.y * 0.28 - 0.08, 0.0, 1.0);
	vec3 c = mix(dark.rgb, mid.rgb, smoothstep(0.05, 0.5, k));
	c = mix(c, light.rgb, smoothstep(0.5, 1.0, k));
	c *= 1.0 - 0.22 * (1.0 - smoothstep(0.0, 0.12, abs(UV.x - 0.5))) * (1.0 - UV.y);
	c *= mix(0.62, 1.05, smoothstep(0.0, 0.7, UV.y));
	ALBEDO = mix(c, haze_colour.rgb, haze);
	ROUGHNESS = rough;
	SPECULAR = gloss * (1.0 - haze);
	BACKLIGHT = c * 0.3 * (1.0 - haze);
	EMISSION = ALBEDO * fill;
	if (!FRONT_FACING) NORMAL = -NORMAL;
	NORMAL = normalize(mix(NORMAL, normalize((VIEW_MATRIX * vec4(body, 0.0)).xyz), body_light));
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);  // no reflections of the scene, see mirror.gdshaderinc
	STYLE(ALBEDO)
}
