// Moving light net under water. Needs "noise".
uniform float caustic = 0.0;
uniform vec4 caustic_colour : source_color = vec4(1.0, 0.92, 0.62, 1.0);
vec3 caustics(vec2 p, vec3 c, float up) {
	float a = texture(noise, p / 84.0 + vec2(TIME * 0.020, TIME * 0.012)).r + texture(noise, p / 61.0 - vec2(TIME * 0.016, 0.4)).r - 1.0;
	return caustic_colour.rgb * (0.12 + c) * (1.0 - smoothstep(0.0, 0.10, abs(a))) * caustic * smoothstep(-0.5, 0.7, up);
}
