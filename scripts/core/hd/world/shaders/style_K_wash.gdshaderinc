// Watercolour: thin paint of uneven muchness on rough paper, and light and shadow laid on as washes with a wet border.
uniform float loose = 1.0;       // unevenness of the paint
uniform float pool = 0.5;        // more paint where the shape turns away
uniform vec4 shadow_wash : source_color = vec4(0.36, 0.34, 0.60, 1.0);
uniform float haze = 0.0;
uniform vec4 paper : source_color = vec4(0.98, 0.95, 0.87, 1.0);
varying float wet;               // moves the border of the light

vec3 wash(vec3 c, vec2 p, float turned, out float border) {
	float big = texture(noise, p / 330.0).r + (texture(noise, p / 120.0 + 0.3).r - 0.5) * 0.5;
	float grain = texture(noise, p / 62.0).b;
	float dry = texture(noise, vec2(p.x * 0.10 + p.y * 0.05, p.y * 0.9 - p.x * 0.22) / 26.0).b;
	float much = 1.0 + ((0.5 - big) * 1.5 + (0.5 - grain) * 0.35) * loose + turned * pool;
	c = pow(max(c, vec3(0.004)), vec3(max(much, 0.35)));
	c = mix(c, c * vec3(1.10, 0.97, 0.84), smoothstep(0.45, 0.70, big) * 0.6 * loose);
	c = mix(c, c * vec3(0.86, 0.98, 1.12), smoothstep(0.50, 0.28, big) * 0.6 * loose);
	c = mix(c, paper.rgb, smoothstep(0.66, 0.78, dry) * 0.20 * loose);
	border = (big - 0.5) * 0.9 + (texture(noise, p / 48.0).r - 0.5) * 0.35;
	return mix(c, paper.rgb, haze);
}

void light() {
	float lit = dot(NORMAL, LIGHT) * mix(1.0, ATTENUATION, 0.9) + wet * 0.30;
	float half_ = smoothstep(0.20, 0.30, lit);
	float full = smoothstep(0.44, 0.60, lit);
	float tide = half_ * (1.0 - smoothstep(0.30, 0.42, lit));   // paint gathers at the tide of a wash
	vec3 tint = mix(shadow_wash.rgb, vec3(0.90, 0.88, 0.94), half_);
	tint = mix(tint, vec3(1.05, 1.02, 0.96), full) * (1.0 - 0.10 * tide);
	DIFFUSE_LIGHT += mix(tint, vec3(1.0), haze * 0.5) * LIGHT_COLOR / PI;
}
