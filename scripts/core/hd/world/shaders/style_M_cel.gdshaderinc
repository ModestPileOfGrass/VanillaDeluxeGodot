// Anime: light and shadow with a clear border, the shadow is a colour of its own, a bright rim towards the sun.
uniform vec4 shadow_tint : source_color = vec4(0.40, 0.52, 0.86, 1.0);
uniform float gloss = 0.0;       // hard shine
uniform float rim = 0.5;
uniform vec4 rim_colour : source_color = vec4(1.0, 0.97, 0.86, 1.0);
uniform float haze = 0.0;
uniform vec4 haze_colour : source_color = vec4(0.62, 0.82, 0.98, 1.0);

vec3 sun_rim(vec3 n, vec3 v, vec3 c, vec3 sun_side) {
	float e = 1.0 - clamp(dot(n, v), 0.0, 1.0);
	return mix(c, rim_colour.rgb, 0.5) * rim * smoothstep(0.52, 0.60, e) * smoothstep(0.15, 0.45, dot(n, sun_side));
}

uniform float distant = 0.0;      // 1: far away. The shadows of the level do not reach it
void light() {
	float n = dot(NORMAL, LIGHT);
	float e = 0.02 + fwidth(n);
	float lit = smoothstep(0.12 - e, 0.12 + e, n) * max(smoothstep(0.42, 0.58, ATTENUATION), distant);
	DIFFUSE_LIGHT += mix(mix(shadow_tint.rgb, vec3(0.86, 0.93, 1.0), haze), vec3(1.0), lit) * LIGHT_COLOR / PI;
	float s = dot(NORMAL, normalize(LIGHT + VIEW));
	SPECULAR_LIGHT += LIGHT_COLOR / PI * gloss * smoothstep(0.955, 0.965, s) * lit;
}
